// Wi-Fi, the web page, and the WebSocket behind it. See remote.h.
//
//   GET  /            the page (web/index.html)
//   GET  /api/apps    the list of apps
//   GET  /api/state   what is going on
//   POST /api/command one command per line, for scripts
//   WS   /ws          commands from the page; the state whenever it changes
#include "remote.h"
#include "clock.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <esp_sntp.h>
#include <lwip/sockets.h>

#if __has_include("wifi_config.h")
#include "wifi_config.h"
#else
#define WIFI_SSID     ""
#define WIFI_PASSWORD ""
#define WIFI_HOSTNAME "picogpu"
#define TIME_ZONE     "UTC0"
#endif

extern const char page_start[] asm("_binary_web_index_html_start");
extern const char page_end[] asm("_binary_web_index_html_end");

#define MAX_COMMAND 256 // bytes, with the 0 at the end
#define MAX_STATE 320

static httpd_handle_t s_server;
static QueueHandle_t s_commands;
static SemaphoreHandle_t s_state_lock;
static char s_state[MAX_STATE];
static const char *s_apps;
static volatile int s_visitors;
static volatile bool s_time_arrived;

// ---------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------
static void add_commands(char *text) {
    for (char *rest, *line = strtok_r(text, "\r\n", &rest); line; line = strtok_r(nullptr, "\r\n", &rest)) {
        char command[MAX_COMMAND];
        strlcpy(command, line, sizeof command);
        xQueueSend(s_commands, command, 0); // full: somebody is faster than the program
    }
}

// The library connects again only after some reasons for a disconnection and gives up
// for good after the others. A router that restarts must not end the remote.
#define TRY_AGAIN_MS 15000u
static void stay_connected(void) {
    static uint32_t since; // the last time it was connected, or the last attempt
    const uint32_t now = millis();
    if (WiFi.status() == WL_CONNECTED) { since = now; return; }
    if (now - since < TRY_AGAIN_MS) return;
    since = now;
    printf("[wifi] connecting again\r\n");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

bool remote_poll(char *line, size_t size) {
    if (!s_commands) return false;
    stay_connected();
    if (s_time_arrived) { // from the internet
        s_time_arrived = false;
        const time_t now = time(nullptr);
        struct tm t;
        localtime_r(&now, &t);
        clock_set(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    }
    char command[MAX_COMMAND];
    if (!xQueueReceive(s_commands, command, 0)) return false;
#ifdef BOARD_TEST
    if (strcmp(command, "wifi drop") == 0) WiFi.disconnect(); // for test/remote.py: the library does not come back from this
#endif
    strlcpy(line, command, size);
    return true;
}

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------
static int open_pages(int *fds, int most) {
    size_t n = CONFIG_LWIP_MAX_SOCKETS;
    int all[CONFIG_LWIP_MAX_SOCKETS], found = 0;
    if (httpd_get_client_list(s_server, &n, all) != ESP_OK) return 0;
    for (size_t i = 0; i < n && found < most; i++) {
        if (httpd_ws_get_fd_info(s_server, all[i]) == HTTPD_WS_CLIENT_WEBSOCKET) fds[found++] = all[i];
    }
    return found;
}

static void copy_state(char *to) {
    xSemaphoreTake(s_state_lock, portMAX_DELAY);
    strcpy(to, s_state);
    xSemaphoreGive(s_state_lock);
}

// In the server's task, which is the only one: while it waited for a phone that sleeps or
// has left the Wi-Fi, nobody else got an answer. So nothing here waits. A page that has not
// even room for this is not listening; it connects again by itself once it does.
static void send_state(void *) {
    uint8_t frame[4 + MAX_STATE] = { 0x81 }; // text, in one piece
    char *const state = (char *)frame + 4;
    copy_state(state);
    const size_t len = strlen(state);
    size_t header = 2;
    if (len < 126) {
        frame[1] = (uint8_t)len;
        memmove(frame + 2, state, len);
    } else {
        header = 4;
        frame[1] = 126;
        frame[2] = (uint8_t)(len >> 8);
        frame[3] = (uint8_t)len;
    }
    const ssize_t total = (ssize_t)(header + len);
    int fds[CONFIG_LWIP_MAX_SOCKETS];
    const int n = open_pages(fds, CONFIG_LWIP_MAX_SOCKETS);
    int listening = 0;
    for (int i = 0; i < n; i++) {
        if (send(fds[i], frame, (size_t)total, MSG_DONTWAIT) == total) listening++;
        else httpd_sess_trigger_close(s_server, fds[i]);
    }
    s_visitors = listening;
}

void remote_publish(const char *state) {
    if (!s_state_lock) return;
    xSemaphoreTake(s_state_lock, portMAX_DELAY);
    strlcpy(s_state, state, sizeof s_state);
    xSemaphoreGive(s_state_lock);
    if (s_server) httpd_queue_work(s_server, send_state, nullptr);
}

// ---------------------------------------------------------------------------
// The server
// ---------------------------------------------------------------------------
static esp_err_t get_page(httpd_req_t *r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-cache");
    return httpd_resp_send(r, page_start, page_end - page_start - 1); // a 0 follows the file
}

static esp_err_t get_apps(httpd_req_t *r) {
    httpd_resp_set_type(r, "application/json");
    return httpd_resp_sendstr(r, s_apps);
}

static esp_err_t get_state(httpd_req_t *r) {
    char state[MAX_STATE];
    copy_state(state);
    httpd_resp_set_type(r, "application/json");
    return httpd_resp_sendstr(r, state);
}

static esp_err_t post_command(httpd_req_t *r) {
    char text[MAX_COMMAND * 2];
    if (r->content_len >= sizeof text) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "too long");
    size_t used = 0;
    while (used < r->content_len) {
        const int n = httpd_req_recv(r, text + used, r->content_len - used);
        if (n <= 0) return ESP_FAIL;
        used += (size_t)n;
    }
    text[used] = 0;
    add_commands(text);
    return httpd_resp_sendstr(r, "ok\n");
}

static esp_err_t web_socket(httpd_req_t *r) {
    if (r->method == HTTP_GET) { // a page has been opened
        const int fd = httpd_req_to_sockfd(r), yes = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
        return httpd_queue_work(s_server, send_state, nullptr);
    }
    httpd_ws_frame_t frame = {};
    if (httpd_ws_recv_frame(r, &frame, 0) != ESP_OK) return ESP_FAIL;
    if (frame.len >= MAX_COMMAND) return ESP_FAIL; // closes the connection
    char text[MAX_COMMAND];
    frame.payload = (uint8_t *)text;
    if (frame.len && httpd_ws_recv_frame(r, &frame, frame.len) != ESP_OK) return ESP_FAIL;
    text[frame.len] = 0;
    if (frame.type == HTTPD_WS_TYPE_TEXT) add_commands(text);
    return ESP_OK;
}

static void start_server(void) {
    if (s_server) return;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8 * 1024;
    config.core_id = 0;
    config.max_open_sockets = 10;
    config.lru_purge_enable = true;
    if (httpd_start(&s_server, &config) != ESP_OK) { s_server = nullptr; return; }
    const httpd_uri_t uris[] = {
        { .uri = "/", .method = HTTP_GET, .handler = get_page },
        { .uri = "/api/apps", .method = HTTP_GET, .handler = get_apps },
        { .uri = "/api/state", .method = HTTP_GET, .handler = get_state },
        { .uri = "/api/command", .method = HTTP_POST, .handler = post_command },
        { .uri = "/ws", .method = HTTP_GET, .handler = web_socket, .user_ctx = nullptr, .is_websocket = true },
    };
    for (const auto &u : uris) httpd_register_uri_handler(s_server, &u);
}

// ---------------------------------------------------------------------------
// Wi-Fi
// ---------------------------------------------------------------------------
void remote_start(const char *apps_json) {
    s_apps = apps_json;
    if (!WIFI_SSID[0]) return;
    s_commands = xQueueCreate(16, MAX_COMMAND);
    s_state_lock = xSemaphoreCreateMutex();
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) {
        printf("[wifi] http://%s\r\n", WiFi.localIP().toString().c_str());
        start_server();
        MDNS.begin(WIFI_HOSTNAME);
        MDNS.addService("http", "tcp", 80);
    }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
    WiFi.persistent(false);
    WiFi.setHostname(WIFI_HOSTNAME);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false); // otherwise every key press waits for the next beacon
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    sntp_set_time_sync_notification_cb([](struct timeval *) { s_time_arrived = true; });
    configTzTime(TIME_ZONE, "pool.ntp.org", "time.cloudflare.com", "time.google.com"); // the next one if one does not answer
}

void remote_info(remote_info_t *info) {
    *info = {};
    if (!WIFI_SSID[0]) return;
    info->state = WiFi.status() == WL_CONNECTED ? REMOTE_ONLINE : REMOTE_CONNECTING;
    strlcpy(info->network, WIFI_SSID, sizeof info->network);
    snprintf(info->name, sizeof info->name, "%s.local", WIFI_HOSTNAME);
    if (info->state != REMOTE_ONLINE) return;
    strlcpy(info->ip, WiFi.localIP().toString().c_str(), sizeof info->ip);
    info->signal = WiFi.RSSI();
    info->visitors = s_visitors;
}
