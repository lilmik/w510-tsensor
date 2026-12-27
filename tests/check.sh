#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'find "$tmp" -depth -delete' EXIT
bash -n w510-tsensor
gcc -Isrc -Wall -Wextra -Werror tests/temperature.c -o "$tmp/temperature"
"$tmp/temperature"
source ./w510-tsensor
dkms_tree=$tmp
kernelver=$(uname -r)
source src/dkms.conf
[[ $PACKAGE_VERSION == "$version" && $PACKAGE_NAME == "$name" &&
   $AUTOINSTALL == yes && ${BUILT_MODULE_NAME[0]} == "$module" ]]
grep -Fq "MODULE_VERSION(\"$version\")" src/hip08.c
sed "s|/usr/local/sbin/w510-tsensor|$PWD/w510-tsensor|g" w510-tsensor.service > "$tmp/w510-tsensor.service"
systemd-analyze verify "$tmp/w510-tsensor.service"
