#!/usr/bin/env bash
# Reject a partial build or a mismatched release tag before making a draft.
set -euo pipefail
cd "$(dirname "$0")/.."
version=$(cat packaging/version)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$ ]]
if [[ ${GITHUB_REF_TYPE:-} == tag && ${GITHUB_REF_NAME:-} != "v$version" ]]; then
    echo "Expected tag v$version" >&2
    exit 1
fi
root="$PWD/_build/packages"
out="$PWD/_build/release"
mkdir "$out"
assets=(
    "arch/libfprint-fpc-a921-local-$version-1-x86_64.pkg.tar.zst"
    "fedora44/libfprint-fpc-a921-$version-1.fc44.x86_64.rpm"
    "void/libfprint-${version}_1.x86_64.xbps"
    "nix/libfprint-a921-$version-x86_64-linux.nix-export.zst"
    "nix/libfprint-a921-$version-source.tar.gz"
)
for target in debian12 debian13 ubuntu24.04 ubuntu26.04; do
    assets+=("$target/libfprint-fpc-a921_${version}-1+${target}_amd64.deb")
done
for file in "${assets[@]}"; do
    [[ -s $root/$file && ! -L $root/$file ]] || { echo "Missing $file" >&2; exit 1; }
    cp "$root/$file" "$out/"
done
git rev-parse HEAD > "$out/SOURCE_COMMIT"
cd "$out"
LC_ALL=C sha256sum -- * > ../SHA256SUMS
mv ../SHA256SUMS .
sha256sum --check SHA256SUMS
