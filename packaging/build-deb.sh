#!/bin/bash
# Build an arm64 package containing source only. No root or host DKMS writes.
set -euo pipefail
umask 022
cd "$(dirname "$0")/.."
source ./w510-tsensor
export SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git log -1 --format=%ct 2>/dev/null || echo 1704067200)}
rev=${1:-1}
[[ $rev =~ ^[1-9][0-9]*$ ]] || fail 'Expected a positive Debian revision'
pkg=$name-dkms
stage=$(mktemp -d)
trap 'find "$stage" -depth -delete' EXIT
doc=$stage/usr/share/doc/$pkg
mkdir -p "$stage"/{DEBIAN,usr/bin,usr/lib/systemd/system,usr/src/"$name-$version"} "$doc" dist
install -m644 src/{Makefile,dkms.conf,hip08.c,hip08_temp.h,w510_hwmon.c,w510_hwmon.h} "$stage/usr/src/$name-$version/"
sed 's/^packaged=0$/packaged=1/' w510-tsensor > "$stage/usr/bin/$name"
chmod 755 "$stage/usr/bin/$name"
sed -e 's|/usr/local/sbin/|/usr/bin/|g' -e 's| /usr/local | /usr |' w510-tsensor.service > "$stage/usr/lib/systemd/system/$name.service"
install -m644 README.md "$doc/README.md"
install -m644 LICENSE "$doc/copyright"
{
    echo '#!/bin/bash'
    declare -f fail check_board
    tail -n +2 packaging/preinst
} > "$stage/DEBIAN/preinst"
chmod 755 "$stage/DEBIAN/preinst"
install -m755 packaging/{prerm,postinst,postrm} "$stage/DEBIAN/"
cat > "$stage/DEBIAN/control" <<CONTROL
Package: $pkg
Version: $version-$rev
Architecture: arm64
Maintainer: lilmik <24759191+lilmik@users.noreply.github.com>
Section: kernel
Priority: optional
Installed-Size: $(du -sk "$stage/usr" | cut -f1)
Depends: dkms (>= 3.0), gcc, make, kmod, util-linux, systemd, init-system-helpers (>= 1.56)
Homepage: https://github.com/lilmik/w510-tsensor
Description: Huawei W510 HIP08 CPU temperature sensor (DKMS)
 Read-only hwmon driver for HUAWEIPGU-WBY0 D1070 BIOS 1.11.
 Builds for the running kernel with its matching kernel headers.
 Includes systemd startup and a private DKMS cache for immutable systems.
CONTROL
(cd "$stage"; find usr -type f -print0 | LC_ALL=C sort -z | xargs -0 md5sum > DEBIAN/md5sums)
chmod 755 "$stage"
out=${pkg}_${version}-${rev}_arm64.deb
dpkg-deb --root-owner-group -Zxz --build "$stage" "dist/$out"
(cd dist && sha256sum "$out" > "$out.sha256")
