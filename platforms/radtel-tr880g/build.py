"""Cross-build the production Triple core for the RT-880G port.
No startup, pinout or flash addresses are assumed. No firmware BIN is emitted.
"""
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parents[2]
out = root / "build" / "rt880g"
out.mkdir(parents=True, exist_ok=True)
manifest = (root / "triple/core.mk").read_text()
sources = re.findall(r"triple/[a-z_]+\.o", manifest)
assert sources and len(sources) == len(set(sources))
flags = ["-mcpu=cortex-m4", "-mthumb", "-mfloat-abi=soft",
         "-std=c2x", "-Os", "-Wall", "-Wextra", "-Werror",
         "-fshort-enums", "-ffunction-sections", "-fdata-sections"]
def run(*args):
    print("+", *map(str, args), flush=True)
    subprocess.run(args, cwd=root, check=True)
objects = []
for obj in sources:
    src = root / Path(obj).with_suffix(".c")
    dest = out / Path(obj).name
    run("arm-none-eabi-gcc", *flags, "-c", src, "-o", dest)
    objects.append(dest)
linked = out / "triple-rt880g-core.o"
run("arm-none-eabi-gcc", *flags[:3], "-nostdlib", "-r", *objects, "-o", linked)
for tool, args, filename in [
    ("size", ["-A"], "size.log"),
    ("nm", ["-u"], "unresolved.log"),
    ("readelf", ["-h", "-A"], "elf.log"),
]:
    with (out / filename).open("w") as f:
        subprocess.run(["arm-none-eabi-" + tool, *args, linked],
                       stdout=f, check=True)
(out / "NOT-FLASHABLE.txt").write_text(
    "AT32F423 Cortex-M4 soft ABI core only. No startup or hardware drivers. "
    "Not a firmware image. Do not flash.\n")
