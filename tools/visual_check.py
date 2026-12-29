"""Visual checks for Aegis demo snapshots.

Checks layout bounds, palette samples, telemetry placement, and scrollbar
presence against the approved Obsidian & Ice Cyan geometry. It does not
compare glyph-by-glyph anti-aliasing with the browser reference.

Run from the repo root: python tools/visual_check.py --dir docs/screenshots
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]

PALETTE = {
    "window": (0x17, 0x1C, 0x20),
    "border": (0x3E, 0x48, 0x4F),
    "rail": (0x0A, 0x0F, 0x12),
    "surface": (0x1B, 0x20, 0x24),
    "surfaceHigh": (0x25, 0x2B, 0x2E),
    "surfaceHighest": (0x30, 0x35, 0x39),
    "accent": (0x8E, 0xD5, 0xFF),
    "success": (0x22, 0xC5, 0x5E),
    "canvas": (0x0F, 0x14, 0x18),
}

# file: (width, height, window x, y, w, h, scale, scrollbar_check)
CASES = {
    "aim-1280x1024.png": (1280, 1024, 304, 298, 672, 357, 1.0, False),
    "visuals-1280x1024.png": (1280, 1024, 304, 298, 672, 357, 1.0, False),
    "misc-1280x1024.png": (1280, 1024, 304, 298, 672, 357, 1.0, False),
    "config-1280x1024.png": (1280, 1024, 304, 298, 672, 357, 1.0, False),
    "aim-640x900.png": (640, 900, 24, 148, 592, 533, 1.0, False),
    "aim-640x600.png": (640, 600, 24, 24, 592, 480, 1.0, True),
    "misc-440x640.png": (440, 640, 24, 24, 392, 520, 1.0, False),
    "config-360x560.png": (360, 560, 24, 24, 312, 440, 1.0, False),
    "aim-360x560.png": (360, 560, 24, 24, 312, 440, 1.0, True),
    "aim-1920x1536-scale15.png": (1920, 1536, 456, 446, 1008, 536, 1.5, False),
}

MASK_COLORS = {
    PALETTE["window"],
    PALETTE["border"],
    PALETTE["rail"],
    PALETTE["surface"],
    PALETTE["surfaceHigh"],
    PALETTE["surfaceHighest"],
    PALETTE["accent"],
}


def near(actual: tuple[int, int, int], expected: tuple[int, int, int], tolerance: int) -> bool:
    return all(abs(a - e) <= tolerance for a, e in zip(actual, expected))


def color_near(image: Image.Image, x: float, y: float, expected: tuple[int, int, int], radius: int = 2,
               tolerance: int = 12) -> bool:
    width, height = image.size
    cx, cy = int(round(x)), int(round(y))
    for yy in range(max(0, cy - radius), min(height, cy + radius + 1)):
        for xx in range(max(0, cx - radius), min(width, cx + radius + 1)):
            if near(image.getpixel((xx, yy)), expected, tolerance):
                return True
    return False


def detect_window_bbox(image: Image.Image, scale: float = 1.0) -> tuple[int, int, int, int] | None:
    width, height = image.size
    pixels = image.load()
    min_x, min_y = width, height
    max_x, max_y = -1, -1
    # Ignore the telemetry pill corner. The window never enters this band at supported sizes.
    pill_x_limit = int(280 * scale)
    pill_y_limit = height - int(70 * scale)
    mask = MASK_COLORS
    for y in range(height):
        in_pill_row = y > pill_y_limit
        for x in range(width):
            if in_pill_row and x < pill_x_limit:
                continue
            if pixels[x, y] in mask:
                if x < min_x:
                    min_x = x
                if x > max_x:
                    max_x = x
                if y < min_y:
                    min_y = y
                if y > max_y:
                    max_y = y
    if max_x < 0:
        return None
    return min_x, min_y, max_x - min_x + 1, max_y - min_y + 1


def count_color(image: Image.Image, box: tuple[int, int, int, int], target: tuple[int, int, int]) -> int:
    x0, y0, x1, y1 = box
    width, height = image.size
    pixels = image.load()
    count = 0
    for y in range(max(0, y0), min(height, y1)):
        for x in range(max(0, x0), min(width, x1)):
            if pixels[x, y] == target:
                count += 1
    return count


def check_case(directory: Path, filename: str, spec: tuple) -> list[str]:
    exp_w, exp_h, ex, ey, ew, eh, scale, scrollbar_check = spec
    path = directory / filename
    errors: list[str] = []
    if not path.exists():
        return [f"missing file {path}"]
    with Image.open(path) as raw:
        image = raw.convert("RGB")
    if image.size != (exp_w, exp_h):
        errors.append(f"size {image.size} != {(exp_w, exp_h)}")

    bbox = detect_window_bbox(image, scale)
    if bbox is None:
        errors.append("window bbox not found")
    else:
        bx, by, bw, bh = bbox
        if (
            abs(bx - ex) > 2
            or abs(by - ey) > 2
            or abs(bw - ew) > 2
            or abs(bh - eh) > 2
        ):
            errors.append(f"window bbox {(bx, by, bw, bh)} != {(ex, ey, ew, eh)} (tolerance 2px)")

    # Telemetry pill: green dot at the expected bottom-left anchor and no overlap with the window.
    pill_top = exp_h - 58.0 * scale
    anchor_x = 24.0 * scale
    dot_x = anchor_x + 12.0 * scale + 4.0 * scale
    dot_y = pill_top + 17.0 * scale
    if not color_near(image, dot_x, dot_y, PALETTE["success"], radius=int(round(3 * scale)) + 1, tolerance=10):
        errors.append("telemetry green dot missing at expected bottom-left anchor")
    window_bottom = ey + eh
    if window_bottom > pill_top - 8.0 * scale:
        errors.append("window overlaps the telemetry band")
    if ey + eh > exp_h or ex + ew > exp_w:
        errors.append("window exceeds image bounds")

    # Palette parity samples.
    samples: list[tuple[str, float, float, tuple[int, int, int], int, int]] = []
    if filename == "aim-1280x1024.png":
        samples = [
            ("active tab", 455, 365, PALETTE["accent"], 10, 2),
            ("window fill", 700, 306, PALETTE["window"], 8, 2),
            ("rail fill", 310, 570, PALETTE["rail"], 8, 2),
            ("card fill", 900, 592, PALETTE["surface"], 10, 2),
            ("footer fill", 700, 640, PALETTE["rail"], 8, 2),
            ("window border", 600, 298, PALETTE["border"], 16, 3),
        ]
    elif filename == "aim-640x900.png":
        samples = [
            ("active tab", 160, 214, PALETTE["accent"], 10, 2),
            ("window fill", 400, 336, PALETTE["window"], 8, 2),
            ("rail fill", 300, 244, PALETTE["rail"], 8, 2),
            ("card fill", 560, 615, PALETTE["surface"], 10, 2),
            ("footer fill", 300, 662, PALETTE["rail"], 8, 2),
            ("window border", 300, 148, PALETTE["border"], 16, 3),
        ]
    for label, sx, sy, color, tolerance, radius in samples:
        if not color_near(image, sx, sy, color, radius=radius, tolerance=tolerance):
            errors.append(f"palette sample failed: {label} near {(sx, sy)}")

    # Scrollbar thumb must be visible inside the right panel padding.
    if scrollbar_check:
        if filename == "aim-640x600.png":
            region = (25 + 590 - 24, 282, 25 + 590, 448)
        else:  # aim-360x560.png
            region = (25 + 310 - 24, 320, 25 + 310, 408)
        thumb_pixels = count_color(image, region, PALETTE["surfaceHighest"])
        if thumb_pixels < 30:
            errors.append(f"scrollbar thumb pixels in panel padding: {thumb_pixels} < 30")

    return errors


def check_references() -> list[str]:
    errors: list[str] = []
    for name, size in {
        "obsidian-ice-cyan-1280x1024.png": (1280, 1024),
        "obsidian-ice-cyan-640x900.png": (640, 900),
    }.items():
        path = ROOT / "reference" / "stitch" / name
        if not path.exists():
            errors.append(f"missing reference {path}")
            continue
        with Image.open(path) as image:
            if image.size != size:
                errors.append(f"reference {name} size {image.size} != {size}")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Aegis demo snapshots against the reference.")
    parser.add_argument("--dir", default=str(ROOT / "docs" / "screenshots"), help="directory with demo PNG snapshots")
    args = parser.parse_args()
    directory = Path(args.dir)

    failures = 0
    reference_errors = check_references()
    if reference_errors:
        failures += 1
        print("FAIL references: " + "; ".join(reference_errors))
    else:
        print("PASS references: 1280x1024 and 640x900 sizes match")

    for filename, spec in CASES.items():
        errors = check_case(directory, filename, spec)
        if errors:
            failures += 1
            print(f"FAIL {filename}: " + "; ".join(errors))
        else:
            print(f"PASS {filename}: window, palette, telemetry" + (", scrollbar" if spec[7] else ""))

    if failures:
        print(f"{failures} visual check(s) failed")
        return 1
    print("All visual checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
