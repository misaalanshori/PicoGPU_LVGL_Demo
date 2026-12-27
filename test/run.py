#!/usr/bin/env python3
"""Tour the demo with the PicoGPU driver and with the original's renderer, on this
PC, and compare every picture. No hardware needed.

    python test/run.py [--shots]

LVGL comes from .pio/libdeps, so build the project once first. Needs the
repositories PicoGPU and PicoGPU_LVGL_Driver next to this one, the Zig compiler,
and Python with Pillow.
"""
import argparse, pathlib, sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT.parent / "PicoGPU_LVGL_Driver/test"))
import harness

ap = argparse.ArgumentParser()
ap.add_argument("--lvgl", type=pathlib.Path, default=ROOT / ".pio/libdeps/esp32s3/lvgl")
ap.add_argument("--picogpu", type=pathlib.Path, default=ROOT.parent / "PicoGPU")
ap.add_argument("--shots", action="store_true", help="also save all pictures")
a = ap.parse_args()

harness.OUT = HERE / "out"
src = ROOT / "src"
sources = [*src.glob("*.c"), *src.glob("apps/*.c"), *src.glob("visuals/*.c"), *src.glob("scenes/*.cpp"), HERE / "platform_pc.c"]
exe = harness.build("demo", a.lvgl, a.picogpu, ROOT / "include", sorted(sources),
                    flags=[f"-I{src}", "-DHOST_WIDTH=848", "-DHOST_HEIGHT=480", "-DHOST_PROFILE=GPU_PROFILE_848x480_SINGLE"],
                    cpp=["-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics"])
# The moving pictures are stretched to fill the screen. LVGL's result depends a
# little on the size of its buffer there.
limits = {k: (3500, 120) for k in ("water", "landscape", "raytracer", "pipes")}
limits["system"] = (60, 400)  # shows how much memory LVGL has left, which can be 1 KB more or less
ok = harness.compare(exe, limits, shots=a.shots, W=848, H=480)
sys.exit(not ok)
