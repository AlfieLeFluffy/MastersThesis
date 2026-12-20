#!/usr/bin/env python3
"""Create a normalized blur kernel in an HDF5 file."""

import argparse
import math
from pathlib import Path

import h5py
import numpy as np


def validate_size(size: int) -> None:
    if size < 1:
        raise ValueError("kernel size must be a positive integer")


def gaussian_kernel(size: int, sigma: float) -> np.ndarray:
    """Return a normalized size-by-size Gaussian kernel."""
    validate_size(size)
    if not math.isfinite(sigma) or sigma <= 0:
        raise ValueError("Gaussian sigma must be finite and positive")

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


def motion_blur_kernel(size: int, angle: float = 0.0) -> np.ndarray:
    """Return a normalized size-by-size line kernel at angle degrees."""
    validate_size(size)
    if not math.isfinite(angle):
        raise ValueError("motion angle must be finite")

    center = (size - 1) / 2
    positions = np.linspace(-center, center, max(size * 16, 1))
    angle_radians = math.radians(angle)
    x = np.rint(center + positions * math.cos(angle_radians)).astype(np.intp)
    y = np.rint(center + positions * math.sin(angle_radians)).astype(np.intp)

    kernel = np.zeros((size, size), dtype=np.float64)
    np.add.at(kernel, (y, x), 1.0)
    kernel /= kernel.sum()
    return kernel.astype(np.float32)


def out_of_focus_kernel(size: int) -> np.ndarray:
    """Return a normalized disk-shaped out-of-focus blur kernel."""
    validate_size(size)

    coordinates = np.arange(size, dtype=np.float64) - (size - 1) / 2
    x, y = np.meshgrid(coordinates, coordinates)
    radius = size // 2
    kernel = (x * x + y * y <= radius * radius).astype(np.float64)
    kernel /= kernel.sum()
    return kernel.astype(np.float32)


def main() -> int:
    default_output = Path(__file__).resolve().parents[1] / "data/kernel/test.hdf5"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--type",
        choices=("gaussian", "motion", "out-of-focus"),
        default="gaussian",
        help="blur kernel type (default: gaussian)",
    )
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
        "--angle",
        type=float,
        help="motion direction in degrees (default: 0, horizontal)",
    )
    parser.add_argument(
        "output",
        nargs="?",
        type=Path,
        default=default_output,
        help=f"output HDF5 file (default: {default_output})",
    )
    args = parser.parse_args()

    try:
        validate_size(args.size)
        if args.type == "gaussian":
            if args.angle is not None:
                parser.error("--angle is only valid for --type motion")
            sigma = args.sigma if args.sigma is not None else args.size / 6
            kernel = gaussian_kernel(args.size, sigma)
            parameters = f"sigma={sigma:g}"
        elif args.type == "motion":
            if args.sigma is not None:
                parser.error("--sigma is only valid for --type gaussian")
            angle = args.angle if args.angle is not None else 0.0
            kernel = motion_blur_kernel(args.size, angle)
            parameters = f"angle={angle:g} degrees"
        else:
            if args.sigma is not None or args.angle is not None:
                parser.error("--sigma and --angle are not valid for --type out-of-focus")
            kernel = out_of_focus_kernel(args.size)
            parameters = f"disk radius={args.size // 2}"
    except ValueError as error:
        parser.error(str(error))

    try:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with h5py.File(args.output, "w") as hdf_file:
            hdf_file.create_dataset("/kernel", data=kernel, dtype=np.float32)
    except OSError as error:
        parser.error(f"could not write {args.output}: {error}")

    print(
        f"Created {args.output} with /kernel dataset "
        f"({args.size}x{args.size} float32, type={args.type}, {parameters})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
