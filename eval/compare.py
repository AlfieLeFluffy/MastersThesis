#!/usr/bin/env python3
"""Compare two images by their mean squared RGB pixel error."""

import argparse
from pathlib import Path

from PIL import Image


def mean_squared_error(first_path: Path, second_path: Path) -> tuple[float, tuple[int, int], tuple[int, int]]:
    with Image.open(first_path) as first_file, Image.open(second_path) as second_file:
        first = first_file.convert("RGB")
        second = second_file.convert("RGB")

    if first.size != second.size:
        raise ValueError(
            f"image dimensions differ: {first.size[0]}x{first.size[1]} vs "
            f"{second.size[0]}x{second.size[1]}"
        )

    squared_error = sum(
        (first_channel - second_channel) ** 2
        for first_pixel, second_pixel in zip(first.get_flattened_data(), second.get_flattened_data())
        for first_channel, second_channel in zip(first_pixel, second_pixel)
    )
    return (squared_error / (first.width * first.height * 3), first.size, second.size)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first_image", type=Path, help="first image")
    parser.add_argument("second_image", type=Path, help="second image")
    args = parser.parse_args()

    try:
        mse, size_first, size_second = mean_squared_error(args.first_image, args.second_image)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    #print(f"Original image: {args.first_image} with size {size_first}")
    #print(f"Altered image: {args.second_image} with size {size_second}")
    print(f"MSE: {mse}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())