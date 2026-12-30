"""Render every OLED screen on the PC, with the same code that runs on the ESP32-S3.

Runs the native UI tests and writes enlarged PNGs plus an overview sheet.
Usage: python scripts/preview_screens.py [output_dir]   (needs PlatformIO and Pillow)
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SCALE = 4
LIT, DARK = (180, 225, 255), (4, 8, 14)


def main() -> int:
    target = Path(sys.argv[1] if len(sys.argv) > 1 else ROOT / "hardware/mockups/oled").resolve()
    target.mkdir(parents=True, exist_ok=True)
    pio = shutil.which("pio")
    if pio is None:
        sys.exit("pio not found in PATH")
    with tempfile.TemporaryDirectory() as raw:
        result = subprocess.run(
            [pio, "test", "-e", "native", "-f", "test_ui"],
            cwd=ROOT / "firmware/trip-computer",
            env={**os.environ, "SCREEN_PREVIEW_DIR": raw},
        )
        if result.returncode != 0:
            return result.returncode
        screens = []
        for path in sorted(Path(raw).glob("*.pbm")):
            # PBM stores 1 as black; on the OLED 1 is a lit pixel.
            lit = Image.open(path).convert("L").point(lambda value: 255 - value)
            image = Image.new("RGB", lit.size, DARK)
            image.paste(LIT, mask=lit)
            image = image.resize((128 * SCALE, 64 * SCALE), Image.NEAREST)
            if path.stem.count("_") == 1:
                image.save(target / f"{path.stem}.png")
                screens.append(image)
    columns, gap = 4, 16
    rows = -(-len(screens) // columns)
    width, height = 128 * SCALE + gap, 64 * SCALE + gap
    sheet = Image.new("RGB", (columns * width + gap, rows * height + gap), (70, 74, 80))
    for index, image in enumerate(screens):
        sheet.paste(image, (gap + index % columns * width, gap + index // columns * height))
    sheet.save(target / "todas.png")
    print(target / "todas.png")
    return 0


if __name__ == "__main__":
    sys.exit(main())
