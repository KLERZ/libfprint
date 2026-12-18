#!/usr/bin/env bash
# Run in the disposable Debian/Ubuntu build directory.
set -euo pipefail
target=$1
version=$2
name=libfprint-fpc-a921
root="$PWD/pkg"
libdir=/usr/lib/fpc-a921
mkdir -p debian "$root/DEBIAN" "$root$libdir" "$root/usr/lib/systemd/system/fprintd.service.d"
cp -a stage/usr/lib/libfprint-2.so.2* "$root$libdir/"
strip --strip-unneeded "$root$libdir/libfprint-2.so.2.0.0"
printf '[Service]\nEnvironment=LD_LIBRARY_PATH=%s\n' "$libdir" \
    > "$root/usr/lib/systemd/system/fprintd.service.d/50-a921.conf"
install -Dm644 /src/COPYING "$root/usr/share/doc/$name/copyright"
cat > debian/control <<CONTROL
Source: $name
Section: libs
Priority: optional
Maintainer: KLERZ <KLERZ@users.noreply.github.com>

Package: $name
Architecture: any
Description: FPC 10a5:a921 driver for the fprintd service
CONTROL
deps=$(dpkg-shlibdeps -O -e"$root$libdir/libfprint-2.so.2.0.0")
[[ $deps == shlibs:Depends=?* ]]
cat > "$root/DEBIAN/control" <<CONTROL
Package: $name
Version: $version-1+$target
Architecture: amd64
Section: libs
Priority: optional
Maintainer: KLERZ <KLERZ@users.noreply.github.com>
Homepage: https://github.com/KLERZ/libfprint
Depends: fprintd, ${deps#shlibs:Depends=}
Description: FPC A921 support for the systemd fprintd service
 Private libfprint build for fingerprint readers with USB ID 10a5:a921.
CONTROL
file="/out/${name}_${version}-1+${target}_amd64.deb"
dpkg-deb --root-owner-group --build "$root" "$file"
dpkg-deb --info "$file"
apt-get install -y --no-install-recommends "$file"
