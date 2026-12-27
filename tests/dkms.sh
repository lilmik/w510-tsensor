#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
source ./w510-tsensor
[[ $EUID != 0 ]] || fail 'Run isolated tests as a normal user'
root=$(mktemp -d)
trap 'find "$root" -depth -delete' EXIT
mode=private
for kernel in "$@"; do
    configure
    mkdir -p "$source_dir"
    cp src/* "$source_dir/"
    build
    first=$ko
    build
    [[ $ko == "$first" ]]
    run_dkms status
done
