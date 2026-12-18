#!/usr/bin/env bash
set -euo pipefail
mkdir -p rpm/SOURCES
cp stage/usr/lib/libfprint-2.so.2.0.0 /src/COPYING rpm/SOURCES/
rpmbuild -bb --define "_topdir $PWD/rpm" --define "a921_version $1" /src/packaging/rpm/a921.spec
pkg=(rpm/RPMS/x86_64/libfprint-fpc-a921-[0-9]*.rpm)
[[ ${#pkg[@]} == 1 && -f ${pkg[0]} ]]
rpm -qpl "${pkg[0]}"
dnf install -y "./${pkg[0]}"
cp "${pkg[0]}" /out/
