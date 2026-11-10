#!/bin/bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd -- "${script_dir}/.." && pwd)"
source "${script_dir}/venv.sh"

usage() {
    echo "Usage: $0 IMAGE_FILE KERNEL_DIRECTORY DECONKIT_EXECUTABLE OUTPUT_FILE" >&2
}

if [[ "$#" -ne 4 ]]; then
    usage
    exit 2
fi

image_filename="$1"
kernel_directory="$2"
deconkit_filename="$3"
output_filename="$4"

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
rm -f -- $output_filepath

echo -e "Image: ${image_filename}"
echo -e "DeconKit: ${deconkit_filename}"
echo -e "Output: ${output_filename}"

for index in "${!kernels[@]}"; do
    kernel_path="${kernels[$index]}"
    image_output_filepath="${output_directory}/kernel_${index}_output.png"

    echo "Kernel: ${kernels[$index]}"
    "$deconkit_executable" \
        --input "$image_filepath" \
        --kernel "$kernel_path" \
        --output "$image_output_filepath" \
        --action conv \
        -v >> $output_filepath
    python3 "${script_dir}/compare.py" "$image_filepath" "$image_output_filepath"
    echo -e "" >> $output_filepath
done