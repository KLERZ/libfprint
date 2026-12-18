# FPC A921 release guide

[English README](../README.md) · [Инструкция на русском](../README.ru.md)

## Build a candidate

The [Linux packages workflow](../.github/workflows/release.yml) runs on
pushes to `master`, on version tags and on manual runs. Branch builds upload
artifacts to the workflow run. They do not create a release. If Actions is
disabled for your fork, enable it in the **Actions** tab and run **Linux
packages** on `master`.

Each target uses x86_64 Linux. The build jobs run without a USB device.
They exercise the libfprint unit suite, including a round trip through the
OpenCV matcher, a repeated texture and crops from two other readers. The container jobs then install their
packages inside the disposable build environment and check which library
the distribution's `fprintd` resolves. These checks do not test enrollment
on physical hardware.

| Target | Build environment | Result |
| --- | --- | --- |
| `arch` | Arch Linux base-devel | pacman package with the default driver set |
| `debian12`, `debian13` | Bookworm, Trixie | One DEB per Debian release |
| `ubuntu24.04`, `ubuntu26.04` | Ubuntu LTS images | One DEB per Ubuntu release |
| `fedora44` | Fedora 44 | RPM |
| `void` | Void glibc | XBPS package |
| Nix | Nixpkgs 26.05 branch | Store export with dependencies and source archive with the generated lock |

The [DEB](deb/package.sh) and [RPM](rpm/a921.spec) use a private library
directory and a systemd drop-in limited to `fprintd.service`. Arch and Void
replace the system library. The [NixOS module](../flake.nix) selects a
custom daemon linked to the fork. Do not copy a binary from one distro
into another distro's package.

## Local builds

From a clean checkout, run one or more targets with Docker on Linux.
[build.sh](build.sh) exports committed files from `HEAD` into a temporary
directory and mounts them read-only. Only the output directory is writable
on the host. The scripts it calls install packages inside the container.

```bash
./packaging/build.sh debian13
./packaging/build.sh void
```

On Arch Linux you can also build from the working tree without Docker.
Use the normal user account and review [PKGBUILD](arch/PKGBUILD) first.

```bash
sudo pacman -S --needed base-devel
mkdir -p _build/arch
cp packaging/arch/PKGBUILD _build/arch/
(cd _build/arch && makepkg --syncdeps --cleanbuild --force)
```

For Nix with flakes and the Nix CLI enabled, the export script also uses
committed source. It locks Nixpkgs in the exported source tree, checks
that the custom daemon refers to this libfprint, then exports all runtime
dependencies. Keep the matching source archive and binary together.

```bash
./packaging/nix/export.sh
```

Container and Nix outputs go under `_build/packages/<target>/`.
The native makepkg shortcut writes its package to `_build/arch/`.

## Create a draft

1. Set the fork version in [version](version) and `pkgver` in the
   [Arch recipe](arch/PKGBUILD). The first three numbers track the
   libfprint base. The last number is the fork revision. Update the example
   source directory in both READMEs when changing the version.
2. Push the commit to `master`. Inspect the workflow results and the
   `release-assets` artifact. Extract it and run `sha256sum --check SHA256SUMS`
   in the extracted directory. Check `SOURCE_COMMIT` against `git rev-parse HEAD`.
3. Tag that same commit only after reviewing the candidate. A matching
   tag starts a fresh build. The draft job requires permission to write
   repository contents and will not replace an existing release.

```bash
tag="v$(cat packaging/version)"
git tag "$tag"
git push origin "$tag"
```

4. Review the [draft](https://github.com/KLERZ/libfprint/releases) and
   its checksums before publishing. Rolling distributions may have changed
   between the branch and tag builds. Record actual hardware tests in the
   release notes. The workflow never publishes a draft automatically.

The [collector](collect.sh) requires all nine deliverables. Missing or empty
files and mismatched tags fail the job. A successful bundle also contains
`SOURCE_COMMIT` and `SHA256SUMS`. These checksums do not serve as signatures.
The source archive includes the license and the build scripts.
