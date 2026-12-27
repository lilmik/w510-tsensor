#!/bin/bash
# Run real dpkg and DKMS in a disposable mount namespace. No system bus or module loading.
set -euo pipefail
cd "$(dirname "$0")/.."
[[ $EUID != 0 ]] || exit 1
source ./w510-tsensor
./packaging/build-deb.sh
./packaging/build-deb.sh 2
bwrap --unshare-all --die-with-parent --uid 0 --gid 0 --ro-bind / / \
    --proc /proc --dev /dev --tmpfs /tmp --ro-bind /var/lib/dpkg/status /tmp/host-status --tmpfs /run --tmpfs /var --tmpfs /var/lib/dkms \
    --tmpfs /usr/local --tmpfs /usr/lib/systemd/system --tmpfs /usr/share/doc \
    --tmpfs /etc/systemd/system --tmpfs /etc/dpkg/dpkg.cfg.d \
    --ro-bind /usr/bin /tmp/realbin --tmpfs /usr/bin --tmpfs /usr/src \
    --ro-bind /usr/src /tmp/headers --tmpfs /usr/lib/modules \
    --ro-bind /usr/lib/systemd/system/multi-user.target /usr/lib/systemd/system/multi-user.target \
    --ro-bind "$PWD/dist/w510-tsensor-dkms_${version}-1_arm64.deb" /tmp/one.deb \
    --ro-bind "$PWD/dist/w510-tsensor-dkms_${version}-2_arm64.deb" /tmp/two.deb --chdir /tmp -- /tmp/realbin/bash -seu <<'INNER'
/tmp/realbin/ln -s /tmp/realbin/* /usr/bin/
ln -s /usr/lib /tmp/lib
ln -s /usr/libexec /tmp/libexec
mkdir -p /var/lib/{dkms,dpkg/{info,updates,triggers,parts}} /var/log /var/cache /run/lock
touch /var/lib/dpkg/available /run/ostree-booted
# Retain host dependency versions and register shared directories in the test database.
awk 'BEGIN {RS="";ORS="\n\n"} !/^Package: w510-tsensor-dkms\n/' /tmp/host-status > /var/lib/dpkg/status
awk '/^Package: /{print $2}' /var/lib/dpkg/status | while read -r f; do : > "/var/lib/dpkg/info/$f.list"; done
printf '%s\n' /usr /usr/bin /usr/lib /usr/lib/systemd /usr/lib/systemd/system /usr/src /usr/share /usr/share/doc > /var/lib/dpkg/info/base-files.list
for d in /tmp/headers/*; do ln -s "$d" /usr/src/; done
k=$(uname -r)
mkdir -p /lib/modules/"$k"
touch "/lib/modules/$k"/{modules.order,modules.builtin,modules.builtin.modinfo,modules.dep}
ln -s "/usr/src/linux-headers-$k" /lib/modules/"$k"/build
dpkgcmd=dpkg
if command -v dpkg.real >/dev/null; then dpkgcmd=dpkg.real; fi
pkg=w510-tsensor-dkms
one=/tmp/one.deb
two=/tmp/two.deb
dp() { "$dpkgcmd" "$@"; }
mkdir -p /usr/local/sbin
touch /usr/local/sbin/w510-tsensor
if dp -i "$one"; then exit 1; fi
test -e /usr/local/sbin/w510-tsensor
unlink /usr/local/sbin/w510-tsensor
dp -i "$one" || { tail -20 /var/lib/w510-tsensor/state/w510-tsensor/*/build/make.log; exit 1; }
test -L /etc/systemd/system/multi-user.target.wants/w510-tsensor.service
test "$(cat /var/lib/w510-tsensor/mode)" = private
test -f /var/lib/w510-tsensor/state/w510-tsensor/*/"$k"/*/module/w510_tsensor.ko
if /usr/bin/w510-tsensor uninstall; then exit 1; fi
test -x /usr/bin/w510-tsensor
systemctl --root=/ disable w510-tsensor.service
dp -i "$two"
test ! -L /etc/systemd/system/multi-user.target.wants/w510-tsensor.service
dp -r "$pkg"
test ! -e /usr/bin/w510-tsensor
test ! -e /var/lib/w510-tsensor/state
dp --purge "$pkg"
test ! -e /var/lib/w510-tsensor
test ! -L /etc/systemd/system/multi-user.target.wants/w510-tsensor.service
echo "PASS: legacy conflict, private install, disabled-state upgrade, removal and purge"
unlink /run/ostree-booted
dp -i "$one"
test "$(cat /var/lib/w510-tsensor/mode)" = system
test -L /etc/systemd/system/multi-user.target.wants/w510-tsensor.service
test "$(modinfo -k "$k" -F version w510_tsensor)" = "$(cat /var/lib/w510-tsensor/version)"
dp --purge "$pkg"
test ! -e /var/lib/dkms/w510-tsensor
echo "PASS: system DKMS install and purge"
INNER
