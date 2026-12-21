#!/usr/bin/env python3
"""Add Gaussian noise to an image."""

import argparse
import math
from pathlib import Path

import numpy as np
from PIL import Image


def add_gaussian_noise(
    image: Image.Image,
    sigma: float,
    seed: int | None = None,
) -> Image.Image:
    """Return an RGB copy of image with Gaussian noise (sigma in 8-bit values)."""
    if not math.isfinite(sigma) or sigma < 0:
        raise ValueError("noise sigma must be finite and non-negative")

    pixels = np.asarray(image.convert("RGB"), dtype=np.float32)
    noise = np.random.default_rng(seed).normal(0, sigma, pixels.shape)
    noisy_pixels = np.clip(pixels + noise, 0, 255).astype(np.uint8)
    return Image.fromarray(noisy_pixels)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="input image")
    parser.add_argument("output", type=Path, help="output image")
    parser.add_argument(
        "--sigma",
        type=float,
        default=25.0,
        help="noise standard deviation in 8-bit pixel values (default: 25)",
    )
    parser.add_argument(
        "--seed",
        type=int,
        help="optional random seed for reproducible noise",
    )
    args = parser.parse_args()

    try:
        with Image.open(args.input) as image:
            noisy_image = add_gaussian_noise(image, args.sigma, args.seed)
        noisy_image.save(args.output)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    print(f"Saved noisy image to {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())