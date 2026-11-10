#!/bin/bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd -- "${script_dir}/.." && pwd)"

source "${script_dir}/venv.sh"

ensure_venv "${repo_dir}/.venv"
trap deactivate_venv EXIT

python3 "${script_dir}/create_kernel.py" "$@"
