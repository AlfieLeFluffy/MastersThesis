#!/usr/bin/env python3
"""Crop the same rectangular region from every image in a directory."""

import argparse
from pathlib import Path
import sys

from PIL import Image


SUPPORTED_EXTENSIONS = {
    ".bmp",
    ".jpeg",
    ".jpg",
    ".png",
    ".tif",
    ".tiff",
    ".webp",
}


def crop_image(
    image_path: Path,
    output_path: Path,
    x: int,
    y: int,
    width: int,
    height: int,
) -> None:
    """Crop one image using a top-left origin and pixel dimensions."""
    with Image.open(image_path) as image:
        image_width, image_height = image.size
        if x + width > image_width or y + height > image_height:
            raise ValueError(
                f"crop ({x}, {y}, {width}, {height}) exceeds image size "
                f"({image_width}, {image_height})"
            )

        image.crop((x, y, x + width, y + height)).save(output_path)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input_directory", type=Path, help="directory of source images")
    parser.add_argument("output_directory", type=Path, help="directory for cropped images")
    parser.add_argument(
        "--box",
        nargs=4,
        type=int,
        required=True,
        metavar=("X", "Y", "WIDTH", "HEIGHT"),
        help="crop rectangle in pixels, measured from the top-left corner",
    )
    args = parser.parse_args()

    x, y, width, height = args.box
    if x < 0 or y < 0:
        parser.error("X and Y must be non-negative")
    if width <= 0 or height <= 0:
        parser.error("WIDTH and HEIGHT must be positive")

    input_directory = args.input_directory.resolve()
    if not input_directory.is_dir():
        parser.error(f"input directory not found: {input_directory}")

    output_directory = args.output_directory.resolve()
    if output_directory == input_directory:
        parser.error("output directory must be different from input directory")
    try:
        output_directory.mkdir(parents=True, exist_ok=True)
    except OSError as error:
        parser.error(f"could not create output directory: {error}")

    image_paths = sorted(
        path
        for path in input_directory.iterdir()
        if path.is_file()
        and path.suffix.lower() in SUPPORTED_EXTENSIONS
        and path.parent != output_directory
    )
    if not image_paths:
        parser.error(f"no supported images found in: {input_directory}")

    failed = False
    for image_path in image_paths:
        output_path = output_directory / f"{image_path.stem}_crop{image_path.suffix.lower()}"
        try:
            crop_image(image_path, output_path, x, y, width, height)
        except (OSError, ValueError) as error:
            print(f"Could not crop {image_path}: {error}", file=sys.stderr)
            failed = True
        else:
            print(f"Saved {output_path}")

    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
