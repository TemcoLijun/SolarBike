"""V67 host-only fault injection. Switches select tests, never alter firmware."""
from pathlib import Path
import os, shutil, subprocess, tempfile

def main():
    root = Path(__file__).resolve().parents[1]
    zig = shutil.which("zig") or str(Path(os.environ["TEMP"])/"mppt-zig16/ziglang/zig.exe")
    flags = ["-D"+d for d in "SOFT54 BENCH55 BENCH56 CONTROL57 BENCH58 BENCH60 BENCH61 BENCH62 BENCH64 BENCH65 BENCH66 BENCH67".split()]
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp)/"checks.exe"
        subprocess.run([zig,"cc","-std=c11","-Icontrol",*flags,"control/direct66.c",
                        "tests/protection_checks.c","-o",str(exe)],cwd=root,check=True)
        subprocess.run([str(exe)], check=True)

if __name__=="__main__":
    main()
