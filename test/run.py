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
sources = [f for f in sorted((ROOT / "src").glob("*.c")) if f.name != "lv_port_disp.c"] + [HERE / "platform_pc.c"]
exe = harness.build("demo", a.lvgl, a.picogpu, ROOT / "include", sources, flags=[f"-I{ROOT / 'src'}"])
# The four graphic demos are stretched to five times their size. LVGL's result
# depends a little on the size of its buffer there.
ok = harness.compare(exe, {k: (2000, 60) for k in ("water", "landscape", "raytracer", "pipes")}, shots=a.shots)
sys.exit(not ok)
