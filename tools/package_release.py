"""Package an already-built XIAO ESP32-S3 image; do not generate or publish keys."""
import argparse
import hashlib
import pathlib
import re
import shutil
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
def version():
    h = (ROOT / "include/version.h").read_text()
    v = re.search(r'FW_VERSION="(\d+\.\d+\.\d+(?:-[a-zA-Z0-9.-]+)?)";', h)
    b = re.search(r"FW_BUILD=(\d+);", h)
    if not v or not b or int(b[1]) < 1:
        raise ValueError("Invalid version header")
    return "v" + v[1], int(b[1])

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", action="store_true")
    parser.add_argument("--boot-app", type=pathlib.Path)
    parser.add_argument("--commit", default="local")
    args = parser.parse_args()
    tag, build = version()
    if args.version:
        print(tag)
        return
    if not args.boot_app:
        parser.error("--boot-app is required")
    pio = ROOT / ".pio/build/xiao_esp32s3"
    files = {"bootloader.bin": pio / "bootloader.bin",
             "partitions.bin": pio / "partitions.bin",
             "boot_app0.bin": args.boot_app,
             "firmware.bin": pio / "firmware.bin"}
    for name, p in files.items():
        if not p.is_file() or not p.stat().st_size:
            raise ValueError(f"Missing/empty {name}: {p}")
    if files["firmware.bin"].stat().st_size > 0x300000:
        raise ValueError("Firmware exceeds OTA slot")
    if files["bootloader.bin"].stat().st_size > 0x8000 or files["partitions.bin"].stat().st_size > 0x1000 or files["boot_app0.bin"].stat().st_size > 0x2000:
        raise ValueError("Flash segment overlap")
    if any(files[f].read_bytes()[0] != 0xe9 for f in ("firmware.bin", "bootloader.bin")):
        raise ValueError("Not an ESP image")
    out = ROOT / "dist"
    out.mkdir(exist_ok=True)
    prefix = f"ZoleeSofarDataInterface-{tag}-xiao-esp32s3"
    ota = out / (prefix + "-ota.bin")
    first = out / (prefix + "-first-flash.zip")
    shutil.copyfile(files["firmware.bin"], ota)
    instructions = f"""Zolee Sofar Data Interface {tag} (build {build})
Commit: {args.commit}
XIAO ESP32-S3, 8 MB, CH343P UART1; keep inverter disconnected during installation.
FIRST INSTALL ONLY. This writes the partition table and initializes OTA data.
For already configured devices use the separate OTA .bin, not this ZIP.
Extract all files, verify their SHA256, install Python esptool (pip install esptool==4.8.1).
Enter ROM download mode: hold BOOT, press RESET, release RESET, then BOOT.
Find the new COM port; replace COMx below (Linux/macOS: /dev/tty...).
python -m esptool --chip esp32s3 --port COMx write_flash 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin
Reset after flashing. Do not attach the PC and inverter at the same time.
Do not install this firmware on the inverter itself, only the XIAO.
After verified wiring, PC-only test: pip install pyserial; python ch343_probe.py simulate COMx.
Use the manual two-request web probe; do not enable commissioning on synthetic values.
"""
    with zipfile.ZipFile(first, "w", compression=zipfile.ZIP_DEFLATED) as z:
        for name, p in files.items():
            z.write(p, name)
        z.write(ROOT / "partitions.csv", "partitions.csv")
        z.write(ROOT / "tools/ch343_probe.py", "ch343_probe.py")
        z.writestr("FLASH.txt", instructions)
        z.writestr("SHA256SUMS.txt", "".join(f"{digest(p)}  {name}\n" for name, p in files.items()))
    sums = out / "SHA256SUMS.txt"
    sums.write_text("".join(f"{digest(p)}  {p.name}\n" for p in (ota, first)), encoding="utf-8")
    (out / "build-info.txt").write_text(f"version={tag}\nbuild={build}\ncommit={args.commit}\nboard=seeed_xiao_esp32s3\n", encoding="utf-8")
    with zipfile.ZipFile(first) as z:
        if z.testzip() is not None or z.read("firmware.bin") != ota.read_bytes():
            raise ValueError("Package integrity failure")

if __name__ == "__main__":
    main()
