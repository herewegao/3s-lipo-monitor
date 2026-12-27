"""Compile the checked-in C tests on the host, without changing the C51 sources."""
import argparse
from pathlib import Path
import os
import re
import shutil
import subprocess
import tempfile

TESTS = Path(__file__).resolve().parent
SRC = TESTS.parent / "src"


def prepare(folder):
    # Keil extensions and register addresses have no equivalents on a PC.
    for source in SRC.iterdir():
        if source.suffix in (".c", ".h"):
            shutil.copyfile(source, folder / source.name)
    (folder / "REG52.H").write_text(
        "#define code\n#define idata\n#define xdata\n#define bit unsigned char\n"
        "extern unsigned char EA, TF2, TMOD, PCON, TH1, TL1, SCON, TR1, T2CON,\n"
        "    RCAP2H, RCAP2L, TH2, TL2, ET2, TR2, SBUF, TI, RI, ES;\n", encoding="ascii")
    (folder / "INTRINS.H").write_text("#define _nop_() ((void)0)\n", encoding="ascii")
    hardware = folder / "hardware.c"
    body = hardware.read_text(encoding="utf-8")
    body, pins = re.subn(r"(?m)^sbit (\w+) = P\d\^\d;", r"unsigned char \1 = 1;", body)
    body, isrs = re.subn(r"\) interrupt \d+ using \d+", ")", body)
    if (pins, isrs) != (5, 2):
        raise RuntimeError("Check the C51 pin/ISR declarations in hardware.c")
    hardware.write_text(body, encoding="utf-8")
    # Only display.c uses the OLED hooks. The test itself keeps the host stdio.
    display = folder / "display.c"
    body = display.read_text(encoding="utf-8").replace(
        "#include <stdio.h>",
        "int oled_test_printf(const char *, ...);\nchar oled_test_putchar(char);\n"
        "#define printf oled_test_printf\n#define putchar oled_test_putchar")
    display.write_text(body, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default=os.environ.get("CC"), help="C compiler executable")
    args = parser.parse_args()
    names = [args.cc] if args.cc else ["cc", "gcc", "clang", "tcc"]
    compiler = next((shutil.which(c) for c in names if shutil.which(c)), None)
    if not compiler:
        parser.error("Install a C compiler or specify its path with --cc.")
    compiler = str(Path(compiler).resolve())
    with tempfile.TemporaryDirectory(prefix="lipo-tests-") as name:
        folder = Path(name)
        prepare(folder)
        for test, impl in [("battery", "battery.c"), ("auto_save", "battery.c"),
                           ("click", "hardware.c"), ("display", "display.c")]:
            source = "test_" + test + ".c"
            shutil.copyfile(TESTS / source, folder / source)
            exe = folder / (source[:-2] + (".exe" if os.name == "nt" else ""))
            subprocess.run([compiler, "-I.", "-Dcode=", "-o", exe.name, source, impl],
                           cwd=folder, check=True)
            subprocess.run([str(exe)], cwd=folder, check=True, timeout=30)


if __name__ == "__main__":
    main()

