#!/usr/bin/env python3
"""Genera app-icon.png/app.ico/app-icon.icns a partir de resources/icons/app-icon-master.png
(el logo real, recortado/centrado). Se corre en CI antes de cmake porque AUTORCC/CMake
necesitan que estos archivos ya existan en disco al momento del build."""
import os
import subprocess

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MASTER_PATH = os.path.join(ROOT, "resources", "icons", "app-icon-master.png")
PNG_PATH = os.path.join(ROOT, "resources", "icons", "app-icon.png")
ICO_PATH = os.path.join(ROOT, "packaging", "windows", "app.ico")
ICONSET_DIR = "/tmp/VoxelixAppIcon.iconset"
ICNS_PATH = os.path.join(ROOT, "packaging", "macos", "app-icon.icns")


def main():
    os.makedirs(os.path.dirname(PNG_PATH), exist_ok=True)
    os.makedirs(os.path.dirname(ICO_PATH), exist_ok=True)
    os.makedirs(os.path.dirname(ICNS_PATH), exist_ok=True)

    icon = Image.open(MASTER_PATH).convert("RGBA")

    icon.resize((256, 256), Image.LANCZOS).save(PNG_PATH)

    sizes = [(16, 16), (32, 32), (48, 48), (128, 128), (256, 256)]
    icon.save(ICO_PATH, sizes=sizes)
    print(f"OK -> {PNG_PATH}")
    print(f"OK -> {ICO_PATH}")

    if os.path.exists("/usr/bin/iconutil"):
        os.makedirs(ICONSET_DIR, exist_ok=True)
        for s in (16, 32, 64, 128, 256, 512, 1024):
            icon.resize((s, s), Image.LANCZOS).save(f"{ICONSET_DIR}/icon_{s}x{s}.png")
            if s <= 512:
                icon.resize((s * 2, s * 2), Image.LANCZOS).save(f"{ICONSET_DIR}/icon_{s}x{s}@2x.png")
        subprocess.run(["iconutil", "-c", "icns", ICONSET_DIR, "-o", ICNS_PATH], check=True)
        print(f"OK -> {ICNS_PATH}")


if __name__ == "__main__":
    main()
