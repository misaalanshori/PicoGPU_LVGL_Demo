# PicoGPU_LVGL_Demo

A small desktop with apps, sound and a web remote. It runs on an ESP32-S3 and shows its
picture on an HDMI monitor through a [PicoGPU](https://github.com/misaalanshori/PicoGPU).
The user interface is made with [LVGL](https://lvgl.io); [PicoGPU_LVGL_Driver](https://github.com/misaalanshori/PicoGPU_LVGL_Driver) turns its
drawing into commands for the GPU.

![The home screen: time, a QR code for the web remote, and the apps](docs/home.png)

## What is in it

| App | |
|---|---|
| Clock | Time and date, and a timer for work, breaks, or as a stopwatch. It goes on when you leave |
| Notes | Shows what you type on the web page or in the serial monitor |
| Settings | Dark or light, music, volume, dithering. They are remembered |
| System | Speed, memory, Wi-Fi |
| Flappy | One button is enough |
| Water, Pipes, Landscape, Raytracer | Moving pictures that the ESP32 computes and the GPU enlarges |
| Screens | A landscape in all 28 resolutions of PicoGPU, up to 1920x1080 at 60 Hz and 2560x1440 at 30 Hz. Click, left and right: the next one. Up and down: other colors |
| GPU Lab | All 18 demos of [PicoGPU_Demo](https://github.com/misaalanshori/PicoGPU_Demo), each as an app |
| Slideshow | The 18 demos in turn |
| Help | Button and remote |

![Four of the 28 resolutions: 65,536, 16, 4 and 2 colors](docs/screens.jpg)

*Screens, recorded from the HDMI output: 320x240 with 65,536 colors, 1280x720 with 16, 1600x900 with 4, and 1920x1080 in black and white.*

## One button

The **BOOT** button does everything. The bottom line of the screen says what is possible.

| | |
|---|---|
| Click | Selects the next thing. In a game or demo: its action, like flap, splash, next demo |
| Hold | Opens or presses what is selected, or goes back if there is nothing to select |
| Keep holding | Home |

## The web remote

![The web remote](docs/remote.jpg)

Scan the code on the home screen or open the address below it. Phone or computer must be
in the same network. On a computer the arrow keys, Enter, Esc, Home, + and - work too, and
in the notes you can simply type.

Everybody in your network can use it: there is no password. It can do nothing but operate
this program.

For scripts there is one more way, with the commands that the page uses, one per line:

```powershell
curl.exe -d "app water" http://picogpu.local/api/command
```

| Command | |
|---|---|
| `key up` | Also `down`, `left`, `right`, `ok`, `back`, `home`, and `click` for the button |
| `app water` | Opens an app. `http://picogpu.local/api/apps` lists them |
| `text Hello\n` | Types; `\n` is a new line, `\b` deletes |
| `volume 60`, `music 1`, `dark 0`, `dither 1` | Settings. Music: 0 Tetris, 1 rain, 2 noise, 3 off |
| `auto 1` | Slideshow in the lab |
| `time 2026-12-26 20:51:49` | Sets the clock, which otherwise comes from the internet |

`http://picogpu.local/api/state` tells what is going on. The serial port understands the
same commands, except while the notes are open.

## Run it

You need the [boards and wires of PicoGPU](https://github.com/misaalanshori/PicoGPU/blob/main/RUNNING.md#3-run-it-on-the-boards)
with firmware 1.4.0 or newer, [PlatformIO](https://platformio.org), and
[PicoGPU_LVGL_Driver](https://github.com/misaalanshori/PicoGPU_LVGL_Driver) next to this folder.

For the web remote, tell it your Wi-Fi (2.4 GHz). Git ignores the new file, so your
password stays with you:

```powershell
Copy-Item include\wifi_config.example.h include\wifi_config.h
notepad include\wifi_config.h
```

Then:

```powershell
pio run -e esp32s3 -t upload --upload-port COM3
```

`COM3` stands for the port of the ESP32-S3; `pio device list` shows it as
`VID:PID=303A:...`. In the serial monitor (`pio device monitor -b 115200`):

```
[main] PicoGPU ready, SPI at 80.0 MHz
[main] ready
[wifi] http://192.168.1.50
```

| What you see | Reason |
|---|---|
| `ERROR: no PicoGPU found!` | The GPU does not answer, or its firmware is too old |
| Less than 40 MHz | Long or loose wires. It works, but pictures change more slowly |
| `Connecting...` on the home screen | Name or password of the Wi-Fi, or it has only 5 GHz |

## How it works

LVGL draws everything except the demos of the lab. For those it hands over the GPU:
`lv_picogpu_suspend()`, then the demo sets its own video profile and draws with the host
SDK, then `lv_picogpu_resume()`. That is why the monitor goes dark for a moment when you
enter or leave the lab. Sound goes on, except in the script demo, which needs the memory
for itself.

LVGL's most used functions run from RAM instead of flash, which makes it about twice as fast.
`custom_fast_code` in `platformio.ini` says how many KB of them. More than 24 would leave too
little for the Wi-Fi.

| Folder | Contents |
|---|---|
| `src/apps.c` | The list of apps, what keys do, the commands |
| `src/ui.c` | The look, and what is selected |
| `src/button.c` | Click, hold, keep holding |
| `src/apps/` | One file for each app |
| `src/scenes/` | The demos of PicoGPU_Demo and the app that runs them |
| `src/visuals/` | What computes water, pipes, landscape, raytracer |
| `src/platform_esp32.cpp`, `src/remote_esp32.cpp` | All that depends on the board: GPU, sound, button; Wi-Fi and web server |
| `web/index.html` | The remote. It becomes part of the program |

**A new app** is a line in `src/apps.c` with the functions to open and close it. It shows
up on the home screen and on the web page.

This program began as an exact port of the [`LVGL_HDMI` branch of PicoGPU](https://github.com/misaalanshori/PicoGPU/tree/LVGL_HDMI), where LVGL ran
on the Pico 2 itself. The history still has that version.

## Tests

**On the PC**, without hardware: a tour through all apps with button, remote and serial
port, once with the PicoGPU driver and once with LVGL's own renderer. The pictures have to
be the same.

```powershell
python test/run.py
```

**On the board**: the PC presses the button over USB, opens every app and every demo, and
watches the log.

```powershell
pio run -e board_test -t upload --upload-port COM3
python test/board.py
```

Flash `esp32s3` again afterwards. Keep your hands off the button and the web page
meanwhile, or the PC loses count.

**The web remote**: one page that no longer listens, like a phone that has gone to sleep,
must not hold up the others.

```powershell
python test/remote.py
```

With the `board_test` program, `--drop` also cuts the Wi-Fi: the board has to come back
by itself.

The first test needs what the test in [PicoGPU_LVGL_Driver](https://github.com/misaalanshori/PicoGPU_LVGL_Driver#test) needs and one build of this
project, the second one `pip install pyserial`, the last one nothing.

## Related Repositories

| Repository | Description |
|---|---|
| [PicoGPU](https://github.com/misaalanshori/PicoGPU) | RP2350 GPU coprocessor firmware, host SDK, and PC timing simulator |
| [PicoGPU_LVGL_Driver](https://github.com/misaalanshori/PicoGPU_LVGL_Driver) | LVGL 9.5 display and draw driver backed by PicoGPU |
| [PicoGPU_Demo](https://github.com/misaalanshori/PicoGPU_Demo) | Standalone ESP32-S3 demo of all 18 GPU Lab scenes and command benchmarks |
| [pico_hdmi](https://github.com/misaalanshori/pico_hdmi) | RP2350 HSTX DVI/HDMI output library used by PicoGPU |
