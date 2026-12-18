#!/usr/bin/env bash
# Native glibc package. Keep the Void udev rules and use XBPS to replace libfprint.
set -euo pipefail
version=$1
root="$PWD/pkg"
lib=stage/usr/lib/libfprint-2.so.2.0.0
mapfile -t libs < <(readelf -d "$lib" | awk -F'[][]' '/NEEDED/{print $2}')
(( ${#libs[@]} > 0 ))
# Let XBPS enforce both package and SONAME dependencies, including OpenCV.
declare -A deps=( [libfprint-udev-rules]=1 )
for soname in "${libs[@]}"; do
    filepath=$(readlink -e "/usr/lib/$soname")
    owner=$(xbps-query -o "$filepath")
    pkgver=${owner%%:*}
    [[ $pkgver == *-*_?* ]]
    deps[${pkgver%-*}]=1
done
mkdir -p "$root/usr/lib"
cp -a stage/usr/lib/libfprint-2.so.2* "$root/usr/lib/"
strip --strip-unneeded "$root/usr/lib/libfprint-2.so.2.0.0"
install -Dm644 /src/COPYING "$root/usr/share/licenses/libfprint/COPYING"
cd /out
xbps-create -A x86_64 -n "libfprint-${version}_1" -l LGPL-2.1-or-later \
    -s "Fingerprint reader library with FPC A921 support" \
    -H https://github.com/KLERZ/libfprint \
    -D "$(printf '%s>=0 ' "${!deps[@]}")" \
    --shlib-provides libfprint-2.so.2 --shlib-requires "${libs[*]}" "$root"
xbps-rindex -a "/out/libfprint-${version}_1.x86_64.xbps"
xbps-install -fy -R /out "libfprint-${version}_1"
test "$(xbps-query -p pkgver libfprint)" = "libfprint-${version}_1"
