# PicoGPU_LVGL_Demo

A small [LVGL](https://lvgl.io) desktop with sound, controlled with a single button. It
runs on an ESP32-S3 and shows its picture on an HDMI monitor through a
[PicoGPU](https://github.com/misaalanshori/PicoGPU).

It is a port of the `LVGL_HDMI` branch of PicoGPU, where the same program ran on the
Pico 2 itself and LVGL computed every pixel. Here the ESP32 only sends drawing
commands, through `PicoGPU_LVGL_Driver`. Screens, controls,
melodies and behaviour are the same.

## What is in it

| Tab | |
|---|---|
| Dashboard | Clock and Pomodoro timer. The clock can be set over USB |
| Controls | Theme, music (Tetris, white noise, rain, silence), a slider |
| Editor | Shows what you type in the serial monitor, with cursor keys |
| Demo | Water, pipes, a 3D landscape, a raytracer |
| System | Memory and counters |
| Game | Flappy bird |

The **BOOT** button does everything:

| | |
|---|---|
| Hold (0.8 s) | Next tab |
| Click | Press the selected button; in the game: flap; in the demos: splash, restart, beep |
| Double-click | Select the next button; in the demos: back to the menu |

Setting the clock: send a line like `{"time": "07:08:09", "date": "2027-01-02"}` while
the dashboard is open.

## Run it

You need the [boards and wires of PicoGPU](https://github.com/misaalanshori/PicoGPU/blob/main/RUNNING.md#3-run-it-on-the-boards)
with firmware 1.3.0 or newer, [PlatformIO](https://platformio.org), and
`PicoGPU_LVGL_Driver` next to this folder.

```powershell
pio run -e esp32s3 -t upload --upload-port COM3
pio device monitor -b 115200
```

`COM3` stands for the port of the ESP32-S3; `pio device list` shows it as
`VID:PID=303A:...`. The log should say:

```
[main] PicoGPU ready, SPI at 40.0 MHz
[main] LVGL display and input drivers registered
```

A lower clock means long or loose wires; it works, but pictures change more slowly.
`ERROR: no PicoGPU found!` means that the GPU does not answer or its firmware is too old.

## What changed in the port

| Original | Here |
|---|---|
| `lv_port_disp.c` renders strips, converts them to 8 bits and copies them | The driver sends commands. Same 640x360 picture in the middle of 640x480 |
| Sound packets are made on the second core | Samples go to the GPU's buffer from a small task (`platform_esp32.cpp`) |
| Button on GPIO 23, looked at once per loop | BOOT button, looked at every millisecond, so that clicks also count while a slow picture is drawn |
| The raytracer and the landscape run on one core | On both cores, with identical pictures |

Everything that depends on the board is in `src/platform_esp32.cpp`.

Pictures per second in the graphic demos (original: calculated by the PicoGPU simulator
for a Pico 2 at 384 MHz; port: measured on the board at 40 MHz SPI):

| | Original | Port |
|---|---|---|
| Water | 21 | 38 |
| Pipes | 12 | 46 |
| Landscape | 9 | 20 |
| Raytracer | 4 | 7 |

## Tests

**On the PC**, without hardware: takes a tour through all tabs with a fake button, once
with the PicoGPU driver and once with LVGL's own renderer, and compares the pictures.

```powershell
python test/run.py
```

**On the board**: the PC presses the button over USB and watches the log.

```powershell
pio run -e board_test -t upload --upload-port COM3
python test/board.py
```

Flash `esp32s3` again afterwards. The first test needs what
the test in `PicoGPU_LVGL_Driver` needs and one build of this
project, the second one `pip install pyserial`.
