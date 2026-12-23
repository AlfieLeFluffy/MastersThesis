#!/bin/bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd -- "${script_dir}/.." && pwd)"
source "${script_dir}/venv.sh"

usage() {
    echo "Usage: $0 [--no-noise] IMAGE_FILE DECONKIT_EXECUTABLE OUTPUT_DIRECTORY" >&2
}

add_noise=true
positional_args=()
while [[ "$#" -gt 0 ]]; do
    case "$1" in
        --no-noise)
            add_noise=false
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        --)
            shift
            positional_args+=("$@")
            break
            ;;
        -*)
            usage
            exit 2
            ;;
        *)
            positional_args+=("$1")
            ;;
    esac
    shift
done

if [[ "${#positional_args[@]}" -ne 3 ]]; then
    usage
    exit 2
fi

image_filepath="${positional_args[0]}"
deconkit_filepath="${positional_args[1]}"
output_directory="${positional_args[2]}"

if [[ ! -f "$image_filepath" ]]; then
    echo "Image file not found: $image_filepath" >&2
    exit 1
fi
if [[ ! -x "$deconkit_filepath" || -d "$deconkit_filepath" ]]; then
    echo "DeconKit executable is not executable: $deconkit_filepath" >&2
    exit 1
fi

image_filepath="$(realpath -- "$image_filepath")"
deconkit_filepath="$(realpath -- "$deconkit_filepath")"
mkdir -p -- "$output_directory"
output_directory="$(realpath -- "$output_directory")"

image_filename="$(basename -- "$image_filepath")"
image_name="${image_filename%.*}"
if [[ -z "$image_name" ]]; then
    image_name="$image_filename"
fi

ensure_venv "${repo_dir}/.venv"
temp_directory="$(mktemp -d)"
cleanup() {
    rm -rf -- "$temp_directory"
    deactivate_venv
}
trap cleanup EXIT

kernel_filepath="${temp_directory}/gaussian.hdf5"
reference_filepath="${temp_directory}/reference.png"
blurred_filepath="${output_directory}/${image_name}_blurred.png"
noisy_filepath="${output_directory}/${image_name}_blurred_noisy.png"
deconvolution_input_filepath="$blurred_filepath"
result_mode_suffix=""
preprocessing_log="${output_directory}/${image_name}_blurred.txt"
if [[ "$add_noise" == true ]]; then
    deconvolution_input_filepath="$noisy_filepath"
    preprocessing_log="${output_directory}/${image_name}_blurred_noisy.txt"
else
    result_mode_suffix="_no-noise"
fi

{
    printf 'Command:'
    printf ' %q' python3 "${script_dir}/create_kernel.py" --size 31 --sigma 1.5 "$kernel_filepath"
    printf '\n'
    python3 "${script_dir}/create_kernel.py" --size 31 --sigma 1.5 "$kernel_filepath"

    printf '\nCommand:'
    printf ' %q' "$deconkit_filepath" --input "$image_filepath" --kernel "$kernel_filepath" \
        --output "$blurred_filepath" --action conv --verbose
    printf '\n'
    "$deconkit_filepath" \
        --input "$image_filepath" \
        --kernel "$kernel_filepath" \
        --output "$blurred_filepath" \
        --action conv \
        --verbose

    if [[ "$add_noise" == true ]]; then
        printf '\nCommand:'
        printf ' %q' python3 "${script_dir}/add_noise.py" "$blurred_filepath" "$noisy_filepath" \
            --sigma 15 --seed 0
        printf '\n'
        python3 "${script_dir}/add_noise.py" \
            "$blurred_filepath" "$noisy_filepath" --sigma 15 --seed 0
    else
        printf '\nSkipping noise addition (--no-noise); using the blurred image for deconvolution.\n'
    fi

    printf '\nCommand:'
    printf ' %q' "$deconkit_filepath" --input "$image_filepath" \
        --kernel "$kernel_filepath" --output "$reference_filepath" \
        --action pass --verbose
    printf '\n'
    "$deconkit_filepath" \
        --input "$image_filepath" \
        --kernel "$kernel_filepath" \
        --output "$reference_filepath" \
        --action pass \
        --verbose
} 2>&1 | tee "$preprocessing_log"

run_method() {
    local method="$1"
    local argument_slug="$2"
    shift 2

    local output_basename="${image_name}_${method}_${argument_slug}${result_mode_suffix}"
    local output_filepath="${output_directory}/${output_basename}.png"
    local log_filepath="${output_directory}/${output_basename}.txt"

    {
        printf 'Command:'
        printf ' %q' "$deconkit_filepath" --input "$deconvolution_input_filepath" \
            --kernel "$kernel_filepath" --output "$output_filepath" \
            --action deconv --deconvolution "$method" "$@" --verbose
        printf '\n'
        "$deconkit_filepath" \
            --input "$deconvolution_input_filepath" \
            --kernel "$kernel_filepath" \
            --output "$output_filepath" \
            --action deconv \
            --deconvolution "$method" \
            "$@" \
            --verbose

        printf '\nEvaluation against grayscale reference image:\n'
        python3 "${script_dir}/compare.py" "$reference_filepath" "$output_filepath" \
            --mse --mae --rmse --histogram-mse --psnr --ssim
    } 2>&1 | tee "$log_filepath"
}

if [[ "$add_noise" == true ]]; then
    run_method wiener "k0.4" --wiener-k 0.4
    run_method tikhonov "lambda4_order-first-derivative" \
        --tik-lambda 4 --tik-order first-derivative
    run_method richardson-lucy "iterations1" --rl-i 1
    run_method wavelet-richardson-lucy "iterations1_threshold0.04_levels6" \
        --rl-i 1 --wrl-t 0.04 --wrl-l 6
    run_method split-bregman "lambda0.025_mu1_iterations100" \
        --sb-lambda 0.025 --sb-mu 1 --sb-i 100
    run_method stochastic "regularization-first-derivative_lambda0.2_step0.1_iterations500_batch128" \
        --stoch-regularization first-derivative \
        --stoch-lambda 0.2 --stoch-step 0.1 --stoch-i 500 --stoch-batch 128
else
    run_method wiener "k0.015" --wiener-k 0.015
    run_method tikhonov "lambda0.1_order-first-derivative" \
        --tik-lambda 0.1 --tik-order first-derivative
    run_method richardson-lucy "iterations55" --rl-i 55
    run_method wavelet-richardson-lucy "iterations55_threshold0_levels6" \
        --rl-i 55 --wrl-t 0 --wrl-l 6
    run_method split-bregman "lambda0.0001_mu1_iterations200" \
        --sb-lambda 0.0001 --sb-mu 1 --sb-i 200
    run_method stochastic "regularization-first-derivative_lambda0.001_step0.03_iterations300_batch128" \
        --stoch-regularization first-derivative \
        --stoch-lambda 0.001 --stoch-step 0.03 --stoch-i 300 --stoch-batch 128
fi
