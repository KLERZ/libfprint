#!/usr/bin/env bash
# Produce a Nix store export and matching source with locked inputs.
set -euo pipefail
cd "$(dirname "$0")/../.."
version=$(cat packaging/version)
out="$PWD/_build/packages/nix"
mkdir -p "$out"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
base="libfprint-a921-$version"
git archive --prefix="$base/" HEAD | tar -xf - -C "$work"
cd "$work/$base"
nix flake lock
lib=$(nix build --print-out-paths --no-link .#libfprint)
daemon=$(nix build --print-out-paths --no-link .#fprintd)
test -e "$lib/lib/libfprint-2.so.2"
test -x "$daemon/bin/fprintd-verify"
nix-store --query --requisites "$daemon" > "$work/closure"
grep -Fx "$lib" "$work/closure"
mapfile -t closure < "$work/closure"
archive="$out/$base-x86_64-linux.nix-export.zst"
nix-store --export "${closure[@]}" | zstd -T2 -f -6 -o "$archive"
zstd -t "$archive"
tar -C "$work" -czf "$out/$base-source.tar.gz" "$base"
