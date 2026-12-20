#!/bin/bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd -- "${script_dir}/.." && pwd)"
source "${script_dir}/venv.sh"

usage() {
    echo "Usage: $0 IMAGE_FILE KERNEL_DIRECTORY DECONKIT_EXECUTABLE OUTPUT_FILE [WIENER_K]" >&2
}

if [[ "$#" -lt 4 || "$#" -gt 5 ]]; then
    usage
    exit 2
fi

image_filename="$1"
kernel_directory="$2"
deconkit_filename="$3"
output_filename="$4"
wiener_k="${5:-0.01}"

image_filepath="$(realpath -- "$image_filename")"
kernel_directorypath="$(realpath -- "$kernel_directory")"
deconkit_executable="$(realpath -- "$deconkit_filename")"
output_filepath="$(realpath -- "$output_filename")"

if [[ ! -f "$image_filepath" ]]; then
    echo "Image file not found: $image_filepath" >&2
    exit 1
fi
if [[ ! -d "$kernel_directorypath" ]]; then
    echo "Kernel directory not found: $kernel_directorypath" >&2
    exit 1
fi
if [[ ! -x "$deconkit_executable" || -d "$deconkit_executable" ]]; then
    echo "DeconKit executable is not executable: $deconkit_executable" >&2
    exit 1
fi

shopt -s nullglob nocaseglob
kernel_paths=("$kernel_directorypath"/*.h5 "$kernel_directorypath"/*.hdf5)
kernels=()
for kernel_path in "${kernel_paths[@]}"; do
    if [[ -f "$kernel_path" ]]; then
        kernels+=("$kernel_path")
    fi
done

if [[ "${#kernels[@]}" -eq 0 ]]; then
    echo "No .h5 or .hdf5 kernel files found in: $kernel_directorypath" >&2
    exit 1
fi

ensure_venv "${repo_dir}/.venv"
output_directory="$(mktemp -d)"
cleanup() {
    rm -rf -- "$output_directory"
    deactivate_venv
}
trap cleanup EXIT
rm -f -- "$output_filepath"

echo -e "Image: ${image_filename}"
echo -e "DeconKit: ${deconkit_filename}"
echo -e "Output: ${output_filename}"
echo -e ""

start_time=$SECONDS
reference_filepath="${output_directory}/reference.png"
"$deconkit_executable" \
    --input "$image_filepath" \
    --kernel "${kernels[0]}" \
    --output "$reference_filepath" \
    --action pass \
    -v >> "$output_filepath"

for index in "${!kernels[@]}"; do
    kernel_path="${kernels[$index]}"
    blurred_filepath="${output_directory}/kernel_${index}_blurred.png"
    deconvolved_filepath="${output_directory}/kernel_${index}_deconvolved.png"

    echo "Kernel: ${kernels[$index]}"
    "$deconkit_executable" \
        --input "$image_filepath" \
        --kernel "$kernel_path" \
        --output "$blurred_filepath" \
        --action conv \
        -v >> "$output_filepath"
    "$deconkit_executable" \
        --input "$blurred_filepath" \
        --kernel "$kernel_path" \
        --output "$deconvolved_filepath" \
        --action deconv \
        --deconvolution tikhonov \
        -v >> "$output_filepath"
    echo "" >> "$output_filepath"
    python3 "${script_dir}/compare.py" "$reference_filepath" "$blurred_filepath"
    echo -e "---"
    python3 "${script_dir}/compare.py" "$reference_filepath" "$deconvolved_filepath"
    echo -e ""
done

elapsed_seconds=$((SECONDS - start_time))
printf "Evaluation time: %d seconds\n" "$elapsed_seconds" | tee -a "$output_filepath"
