#!/usr/bin/env python3
"""Create a normalized square Gaussian kernel in an HDF5 file."""

import argparse
import math
from pathlib import Path

import h5py
import numpy as np


def gaussian_kernel(size: int, sigma: float) -> np.ndarray:
    """Return a normalized size-by-size Gaussian kernel."""
    coordinates = np.arange(size, dtype=np.float64) - (size - 1) / 2
    x, y = np.meshgrid(coordinates, coordinates)
    minimum_axis_distance_squared = np.min(coordinates * coordinates)
    distance_from_peak = (
        x * x
        - minimum_axis_distance_squared
        + y * y
        - minimum_axis_distance_squared
    )
    scaled_distance = distance_from_peak / sigma / sigma
    kernel = np.exp(-0.5 * scaled_distance)
    kernel /= kernel.sum()
    return kernel.astype(np.float32)


def main() -> int:
    default_output = Path(__file__).resolve().parents[1] / "data/kernel/test.hdf5"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--size",
        type=int,
        default=3,
        help="width and height of the square kernel (default: 3)",
    )
    parser.add_argument(
        "--sigma",
        type=float,
        help="Gaussian standard deviation (default: size / 6)",
    )
    parser.add_argument(
        "output",
        nargs="?",
        type=Path,
        default=default_output,
        help=f"output HDF5 file (default: {default_output})",
    )
    args = parser.parse_args()

    if args.size < 1:
        parser.error("--size must be a positive integer")
    sigma = args.sigma if args.sigma is not None else args.size / 6
    if not math.isfinite(sigma) or sigma <= 0:
        parser.error("--sigma must be a finite positive number")

    kernel = gaussian_kernel(args.size, sigma)

    try:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with h5py.File(args.output, "w") as hdf_file:
            hdf_file.create_dataset("/kernel", data=kernel, dtype=np.float32)
    except OSError as error:
        parser.error(f"could not write {args.output}: {error}")

    print(
        f"Created {args.output} with /kernel dataset "
        f"({args.size}x{args.size} float32, sigma={sigma:g})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
