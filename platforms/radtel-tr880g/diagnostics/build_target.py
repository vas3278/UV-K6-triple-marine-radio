"""Cross-link diagnostic modules without an executable diagnostic startup."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[3]
src=Path(__file__).resolve().parent
out=root/"build/rt880g/diagnostic-link"
out.mkdir(parents=True,exist_ok=True)
flags=["-mcpu=cortex-m4","-mthumb","-mfloat-abi=soft"]
def run(*args):
    subprocess.run(args,check=True,cwd=root)
names=["diag_core","diag_events","diag_stream","diag_learn","diag_gsv","diag_ident","diag_probe","diag_app","diag_ui","diag_tft","bsp_guard","bsp_mmio","bsp_uart","bsp_startup","bsp_target","bsp_clock","bsp_rf","bsp_boot","bsp_target_boot"]
objs=[]
for name in names:
    obj=out/(name+".o")
    run("arm-none-eabi-gcc",*flags,"-std=c11","-Os","-Wall","-Wextra","-Werror","-c",src/(name+".c"),"-o",obj)
    objs.append(obj)
entry=out/"entry.o"
run("arm-none-eabi-gcc",*flags,"-c",src/"target_entry.S","-o",entry)
elf=out/"RT880G-DIAG-LINK-NOT-FLASHABLE.elf"
run("arm-none-eabi-gcc",*flags,"-nostartfiles","--specs=nosys.specs","-T",src.parent/"link-check.ld","-Wl,-Map="+str(out/"diagnostic.map"),entry,*objs,"-o",elf)
with (out/"size.log").open("w") as f:
    subprocess.run(["arm-none-eabi-size","-A",elf],check=True,stdout=f)
(out/"NOT-FLASHABLE.txt").write_text("Inert reset vector. No actual hardware startup. No BIN or HEX.\n")
