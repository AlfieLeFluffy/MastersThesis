#!/bin/bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd -- "${script_dir}/.." && pwd)"
source "${script_dir}/venv.sh"

usage() {
    echo "Usage: $0 IMAGE_FILE KERNEL_DIRECTORY DECONKIT_EXECUTABLE" >&2
}

if [[ "$#" -ne 3 ]]; then
    usage
    exit 2
fi

image_filepath="$(realpath -- "$1")"
kernel_directorypath="$(realpath -- "$2")"
deconkit_executable="$(realpath -- "$3")"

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
rm -f -- out.tmp

for index in "${!kernels[@]}"; do
    kernel_path="${kernels[$index]}"
    output_filepath="${output_directory}/kernel_${index}_output.png"

    echo "${kernels[$index]}"
    "$deconkit_executable" \
        --input "$image_filepath" \
        --kernel "$kernel_path" \
        --output "$output_filepath" \
        --action conv \
        -v >> out.tmp
    python3 "${script_dir}/compare.py" "$image_filepath" "$output_filepath"
    echo -e "" >> out.tmp
done