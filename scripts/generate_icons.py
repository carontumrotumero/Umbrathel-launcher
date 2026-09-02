#!/usr/bin/env python3
"""Genera app-icon.png/app.ico/app-icon.icns a partir de resources/icons/app-icon-master.png
(el logo real, recortado/centrado, con nitidez/contraste ya aplicados). Se corre en CI
antes de cmake porque AUTORCC/CMake necesitan que estos archivos ya existan en disco al
momento del build."""
import os
import subprocess

from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MASTER_PATH = os.path.join(ROOT, "resources", "icons", "app-icon-master.png")
PNG_PATH = os.path.join(ROOT, "resources", "icons", "app-icon.png")
ICO_PATH = os.path.join(ROOT, "packaging", "windows", "app.ico")
ICONSET_DIR = "/tmp/VoxelixAppIcon.iconset"
ICNS_PATH = os.path.join(ROOT, "packaging", "macos", "app-icon.icns")


def resize_sharp(icon: Image.Image, size: int) -> Image.Image:
    """Downscale de alta calidad + un toque de nitidez extra: a tamanos chicos
    (sidebar/dock/taskbar) el downscale solo deja el logo un poco blando."""
    out = icon.resize((size, size), Image.LANCZOS)
    if size <= 128:
        out = out.filter(ImageFilter.UnsharpMask(radius=1, percent=70, threshold=1))
    return out


def main():
    os.makedirs(os.path.dirname(PNG_PATH), exist_ok=True)
    os.makedirs(os.path.dirname(ICO_PATH), exist_ok=True)
    os.makedirs(os.path.dirname(ICNS_PATH), exist_ok=True)

    icon = Image.open(MASTER_PATH).convert("RGBA")

    # 512 (no 256): mas margen para downscale nitido en pantallas retina/hidpi.
    resize_sharp(icon, 512).save(PNG_PATH)

    sharpened_master = resize_sharp(icon, 256)
    sharpened_master.save(ICO_PATH, sizes=[(16, 16), (32, 32), (48, 48), (128, 128), (256, 256)])
    print(f"OK -> {PNG_PATH}")
    print(f"OK -> {ICO_PATH}")

    if os.path.exists("/usr/bin/iconutil"):
        os.makedirs(ICONSET_DIR, exist_ok=True)
        for s in (16, 32, 64, 128, 256, 512, 1024):
            resize_sharp(icon, s).save(f"{ICONSET_DIR}/icon_{s}x{s}.png")
            if s <= 512:
                resize_sharp(icon, s * 2).save(f"{ICONSET_DIR}/icon_{s}x{s}@2x.png")
        subprocess.run(["iconutil", "-c", "icns", ICONSET_DIR, "-o", ICNS_PATH], check=True)
        print(f"OK -> {ICNS_PATH}")


if __name__ == "__main__":
    main()
