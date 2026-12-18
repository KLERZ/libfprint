#!/usr/bin/env bash
# Build committed source in a disposable, distribution-native environment.
set -euo pipefail
cd "$(dirname "$0")/.."
case "${1:-}" in
    arch)        image=archlinux:base-devel ;;
    debian12)    image=debian:bookworm-slim ;;
    debian13)    image=debian:trixie-slim ;;
    ubuntu24.04) image=ubuntu:24.04 ;;
    ubuntu26.04) image=ubuntu:26.04 ;;
    fedora44)    image=fedora:44 ;;
    void)        image=ghcr.io/void-linux/void-glibc-full:latest ;;
    *) echo "Usage: $0 arch|debian12|debian13|ubuntu24.04|ubuntu26.04|fedora44|void" >&2; exit 2 ;;
esac
out="$PWD/_build/packages/$1"
mkdir -p "$out"
# Do not expose the Git metadata, build cache or untracked files to the container.
source_dir=$(mktemp -d)
trap 'rm -rf -- "$source_dir"' EXIT
git archive HEAD | tar -xf - -C "$source_dir"
epoch=$(git log -1 --format=%ct)
docker run --rm --platform linux/amd64 \
    -v "$source_dir:/src:ro" -v "$out:/out" \
    -e "SOURCE_DATE_EPOCH=$epoch" \
    --entrypoint /bin/sh "$image" -ec '
        # Void ships dash in the full image. Install Bash before parsing native.sh.
        if [ "$1" = void ]; then
            xbps-install -Syu xbps
            xbps-install -yu
            xbps-install -y bash
        fi
        exec /bin/bash /src/packaging/native.sh "$1"
    ' sh "$1"
