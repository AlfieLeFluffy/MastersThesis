#!/usr/bin/env python3
"""Compare images using pixel, histogram, and structural similarity metrics."""

import argparse
import math
from pathlib import Path

import numpy as np
from PIL import Image
from skimage.metrics import structural_similarity


def load_image_pair(
    first_path: Path,
    second_path: Path,
) -> tuple[np.ndarray, np.ndarray]:
    with Image.open(first_path) as first_file, Image.open(second_path) as second_file:
        first = np.asarray(first_file.convert("RGB"), dtype=np.uint8)
        second = np.asarray(second_file.convert("RGB"), dtype=np.uint8)

    if first.shape != second.shape:
        raise ValueError(
            f"image dimensions differ: {first.shape[1]}x{first.shape[0]} vs "
            f"{second.shape[1]}x{second.shape[0]}"
        )
    return first, second


def pixel_difference(first: np.ndarray, second: np.ndarray) -> np.ndarray:
    """Return signed per-channel pixel differences."""
    return np.subtract(first, second, dtype=np.int32)


def mean_squared_error(first: np.ndarray, second: np.ndarray) -> float:
    """Return the mean squared difference between corresponding RGB pixels."""
    difference = pixel_difference(first, second)
    np.square(difference, out=difference)
    return float(np.mean(difference, dtype=np.float64))


def mean_absolute_error(first: np.ndarray, second: np.ndarray) -> float:
    """Return the mean absolute difference between corresponding RGB pixels."""
    return float(np.mean(np.abs(pixel_difference(first, second)), dtype=np.float64))


def root_mean_squared_error(first: np.ndarray, second: np.ndarray) -> float:
    """Return the root mean squared difference between corresponding RGB pixels."""
    return math.sqrt(mean_squared_error(first, second))


def peak_signal_to_noise_ratio(first: np.ndarray, second: np.ndarray) -> float:
    """Return PSNR in dB for 8-bit RGB images."""
    mse = mean_squared_error(first, second)
    if mse == 0:
        return math.inf
    return 20.0 * math.log10(255.0 / math.sqrt(mse))


def histogram_mean_squared_error(first: np.ndarray, second: np.ndarray) -> float:
    """Return the MSE between normalized per-channel RGB histograms."""
    first_histograms = np.stack(
        [np.bincount(first[:, :, index].ravel(), minlength=256) for index in range(3)]
    )
    second_histograms = np.stack(
        [np.bincount(second[:, :, index].ravel(), minlength=256) for index in range(3)]
    )
    pixel_count = first.shape[0] * first.shape[1]
    histogram_difference = (first_histograms - second_histograms) / pixel_count
    return float(np.mean(np.square(histogram_difference)))


def structural_similarity_index(first: np.ndarray, second: np.ndarray) -> float:
    """Return the structural similarity index for two RGB images."""
    win_size = min(7, first.shape[0], first.shape[1])
    if win_size % 2 == 0:
        win_size -= 1
    if win_size < 3:
        raise ValueError("SSIM requires images with width and height of at least 3 pixels")

    result = structural_similarity(
        first,
        second,
        channel_axis=-1,
        data_range=255,
        win_size=win_size,
    )
    if isinstance(result, tuple):
        result = result[0]
    return float(result)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first_image", type=Path, help="first image")
    parser.add_argument("second_image", type=Path, help="second image")
    parser.add_argument(
        "--mse",
        action=argparse.BooleanOptionalAction,
        default=False,
        help="calculate pixel mean squared error (default: enabled)",
    )
    parser.add_argument(
        "--histogram-mse",
        action=argparse.BooleanOptionalAction,
        default=False,
        help="calculate normalized RGB histogram MSE (default: enabled)",
    )
    parser.add_argument(
        "--mae",
        action=argparse.BooleanOptionalAction,
        default=False,
        help="calculate mean absolute error (default: enabled)",
    )
    parser.add_argument(
        "--rmse",
        action=argparse.BooleanOptionalAction,
        default=False,
        help="calculate root mean squared error (default: enabled)",
    )
    parser.add_argument(
        "--psnr",
        action=argparse.BooleanOptionalAction,
        default=True,
        help="calculate peak signal-to-noise ratio in dB (default: enabled)",
    )
    parser.add_argument(
        "--ssim",
        action=argparse.BooleanOptionalAction,
        default=True,
        help="calculate structural similarity index (default: enabled)",
    )
    args = parser.parse_args()

    if not (args.mse or args.histogram_mse or args.mae or args.rmse or args.psnr or args.ssim):
        parser.error("at least one metric must be enabled")

    try:
        first, second = load_image_pair(args.first_image, args.second_image)
        if args.mse:
            print(f"MSE: {mean_squared_error(first, second)}")
        if args.mae:
            print(f"MAE: {mean_absolute_error(first, second)}")
        if args.rmse:
            print(f"RMSE: {root_mean_squared_error(first, second)}")
        if args.psnr:
            print(f"PSNR: {peak_signal_to_noise_ratio(first, second)} dB")
        if args.histogram_mse:
            print(f"Histogram MSE: {histogram_mean_squared_error(first, second)}")
        if args.ssim:
            print(f"SSIM: {structural_similarity_index(first, second)}")
    except (OSError, ValueError) as error:
        parser.error(str(error))

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
