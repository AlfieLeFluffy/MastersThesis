#!/bin/bash

_eval_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
_repo_dir="$(cd -- "${_eval_dir}/.." && pwd)"

create_venv() {
    if [[ "$#" -gt 1 ]]; then
        echo "Usage: create_venv [directory]" >&2
        return 2
    fi

    local venv_dir="${1:-${_repo_dir}/.venv}"
    if ! command -v python3 >/dev/null 2>&1; then
        echo "python3 is required to create the virtual environment" >&2
        return 1
    fi

    python3 -m venv "$venv_dir" || return $?
    "$venv_dir/bin/python" -m pip install -r "${_eval_dir}/requirements.txt"
}

activate_venv() {
    if [[ "$#" -gt 1 ]]; then
        echo "Usage: activate_venv [directory]" >&2
        return 2
    fi

    local venv_dir="${1:-${_repo_dir}/.venv}"
    local activate_script="${venv_dir}/bin/activate"
    if [[ ! -f "$activate_script" ]]; then
        echo "Virtual environment activation script not found: $activate_script" >&2
        return 1
    fi

    source "$activate_script"
}

deactivate_venv() {
    if ! declare -F deactivate >/dev/null 2>&1; then
        echo "No active Python virtual environment to deactivate" >&2
        return 1
    fi

    deactivate
}

ensure_venv() {
    if [[ "$#" -gt 1 ]]; then
        echo "Usage: ensure_venv [directory]" >&2
        return 2
    fi

    local venv_dir="${1:-${_repo_dir}/.venv}"
    if [[ ! -f "${venv_dir}/bin/activate" ]]; then
        create_venv "$venv_dir" || return $?
    fi
    activate_venv "$venv_dir"
}
