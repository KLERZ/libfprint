# libfprint for FPC A921

**English** · [Русский](README.ru.md) · [Releases](https://github.com/KLERZ/libfprint/releases) · [Builds](https://github.com/KLERZ/libfprint/actions/workflows/release.yml)

Use the **Fingerprint Cards `10a5:a921`** reader on Linux with `fprintd`.
The driver establishes TLS with the sensor and uses OpenCV to compare fingerprints
on the host. It runs without Windows, Wine or vendor DLLs.

This fork builds on the [A921 driver](libfprint/drivers/fpc_a921.c) from
[vasilews/libfprint at 35af2e2](https://github.com/vasilews/libfprint/tree/35af2e2e5db1c86e2d6b2a06b36046b5e0ddfcad).
The original library is [libfprint](https://gitlab.freedesktop.org/libfprint/libfprint).
Changes here include packaging, OpenCV 5 detection alongside OpenCV 4,
an in-memory verification tool and a [matcher test](tests/test-a921-match.c).
The driver checks session ID generation and omits session IDs and outgoing
USB payloads from its debug messages.

A921 accepts a match when the score reaches 10 and at least 6 mutually
matched features survive geometric verification. The template format remains
compatible. The in-memory check below lets you compare two fingers before
updating your system.

## Check your reader

```bash
lsusb -d 10a5:a921
```

If there is no output, run `lsusb` to check the actual USB ID. The command
is part of `usbutils`. Other IDs and firmware revisions have not been tested here.

| Hardware test | Configuration |
| --- | --- |
| Laptop | HONOR DRA-XX, Arch Linux x86_64 |
| Sensor | FPC1260 family, HWID `0x0331`, firmware `024.26.0.39` |
| Software | libfprint 1.94.9, OpenCV 5.1.0, OpenSSL 4.1.1, fprintd 1.94.5 |
| Observed | TLS, ten enrollment scans, a matching scan and a rejected scan |

In one in-memory run, the check accepted all three touches by the enrolled
finger and rejected all three touches by a different finger. This run used
one reader and two fingers. It does not establish a false acceptance rate.

Only Arch Linux has been tested on this reader. The package checks for
other distributions run without a fingerprint reader.

## Install a release

Download the file for **your distribution and version** from
[Releases](https://github.com/KLERZ/libfprint/releases) together with
`SHA256SUMS`. The table lists build targets. A file is available only
when attached to a published release. All binaries target x86_64.

| System | File in the release | Installation |
| --- | --- | --- |
| Arch Linux | `*.pkg.tar.zst` | [pacman](#arch-linux) |
| Debian 12 / 13 | `*+debian12_amd64.deb` or `*+debian13_amd64.deb` | [APT](#debian-ubuntu-and-fedora) |
| Ubuntu 24.04 / 26.04 | `*+ubuntu24.04_amd64.deb` or `*+ubuntu26.04_amd64.deb` | [APT](#debian-ubuntu-and-fedora) |
| Fedora 44 | `*.fc44.x86_64.rpm` | [DNF](#debian-ubuntu-and-fedora) |
| Void Linux, glibc | `*.x86_64.xbps` | [XBPS](#void-linux) |
| Nix / NixOS | `*.nix-export.zst` and `*-source.tar.gz` | [Nix](#nix-and-nixos) |
| Other Linux systems | `*-source.tar.gz` | [Build from source](#build-from-source) |

Use a separate download directory for each release. Run the following
command there. Check that **each file you intend to use** is listed as
`OK`. Checksums detect damaged downloads. Only install packages from a
source you trust.

```bash
sha256sum --check --ignore-missing SHA256SUMS
```

### Arch Linux

The [Arch package](packaging/arch/PKGBUILD) replaces the system `libfprint`
with this fork's default driver set. Review the pacman transaction.

```bash
sudo pacman -U ./libfprint-fpc-a921-local-*.pkg.tar.zst
sudo pacman -S --needed fprintd
sudo systemctl restart fprintd.service
```

To switch back, run `sudo pacman -S libfprint` and restart the service.
The local package may need a rebuild after an OpenCV or OpenSSL ABI change.

### Debian, Ubuntu and Fedora

These packages install a private library and a systemd drop-in for
`fprintd.service`. Other applications keep using the distribution library.
The service uses this fork's driver set, which may affect other readers.
Run **one** installation command.

```bash
# Debian or Ubuntu
sudo apt install ./libfprint-fpc-a921_*_amd64.deb
```

```bash
# Fedora
sudo dnf install ./libfprint-fpc-a921-*.fc44.x86_64.rpm
```

After installing or removing the package, reload systemd and restart
the service. To remove it, use `sudo apt remove libfprint-fpc-a921`
or `sudo dnf remove libfprint-fpc-a921`.

```bash
sudo systemctl daemon-reload
sudo systemctl restart fprintd.service
```

### Void Linux

Use the glibc variant only. This package replaces Void's `libfprint`.
Build a local index in an empty directory containing just the downloaded
XBPS package. Install `fprintd` first and review the proposed transaction.

```bash
sudo xbps-install -S fprintd
xbps-rindex -a "$PWD"/libfprint-*.x86_64.xbps
sudo xbps-install -R "$PWD" libfprint
```

Allow any running `fprintd` process to exit before testing. To return to
the repository version, run `sudo xbps-install -Sf libfprint` without
the local repository. A distribution update can replace the custom build.

### Nix and NixOS

The [flake](flake.nix) exports `libfprint`, a matching `fprintd` and a NixOS
module. For the prebuilt version, use the matching source archive, which
includes the build's `flake.lock`. Importing a complete store closure
requires trust in its publisher. Skip the first command for a source build.

```bash
zstd -dc libfprint-a921-*-x86_64-linux.nix-export.zst | sudo nix-store --import
tar -xzf libfprint-a921-*-source.tar.gz
cd libfprint-a921-1.94.9.3
nix build .#fprintd
```

For a flake-based NixOS configuration, add this source as an input named
`a921` and include `a921.nixosModules.default` in the system's modules.
The module selects the service package. It leaves service activation and
PAM policy to your configuration. Review your NixOS authentication settings
before enabling `services.fprintd`. Remove the module and rebuild to revert.

## Enroll and verify

Run these commands as your normal user. [fprintd](https://man.archlinux.org/man/fprintd.1)
stores the template in `/var/lib/fprint/` by default. The default enrollment
finger is the right index finger. Lift the finger fully between scans and
vary its position slightly.

```bash
fprintd-enroll
fprintd-list "$USER"
fprintd-verify
```

Repeat `fprintd-verify` with an unenrolled finger. In the
[verification result](https://fprint.freedesktop.org/fprintd-dev/Device.html),
`verify-match` means a match and `verify-no-match` means rejection.
`(done)` means the check ended in either case.

> [!IMPORTANT]
> A single hardware test does not measure false acceptance rates.
> If an unenrolled finger returns `verify-match`, keep fingerprint login
> and fingerprint authorization for sudo disabled. Retain password access.

## Build from source

Clone the project or use the extracted source archive. Install Meson,
Ninja, pkg-config, C and C++ compilers and the development files for GLib,
GUsb, OpenSSL 3+ and OpenCV 4 or 5. The [build scripts](packaging/native.sh)
list distribution-specific dependencies.

```bash
git clone https://github.com/KLERZ/libfprint.git libfprint-a921
cd libfprint-a921
```

For a local test without installing the library or storing an enrolled print,
run the following commands at the project root.

```bash
meson setup _build/a921 -Ddrivers=fpc_a921 -Ddoc=false -Dintrospection=false -Dinstalled-tests=false
meson compile -C _build/a921
meson test -C _build/a921 --suite unit-tests
./check-a921.sh --compare
```

With `--compare`, enroll one finger in ten touches. Lift it fully and wait
for each prompt. Use a different finger for `OTHER` and the original finger
for `ENROLLED`. Three checks per finger should give
`Enrolled accepted 3/3, other rejected 3/3`. A quality retry counts toward
neither total. This small check cannot estimate false acceptance rates.

Run the script without sudo. It can request temporary USB access with
`sudo setfacl` from the `acl` package. Opening the reader performs a USB
reset and sends a session key. Use `--open` for TLS alone. With `--verify`,
touch ten times with one finger, then once more after `Enroll OK`.
The expected final messages are `Verify MATCH` and `CLOSE OK`. Use `--cancel`
to start and cancel verification twice without touching the reader; it
should report two cancellations and `CLOSE OK`.

## Packaging and support

See the [release guide](packaging/README.md) for native builds and GitHub
Actions. Include the distribution, USB ID, firmware, command and error
text in [issues](https://github.com/KLERZ/libfprint/issues). Do not share
fingerprint images, templates, keys or USB captures.

[GNU LGPL 2.1 or later](COPYING) · [Authors](AUTHORS) · [fprint documentation](https://fprint.freedesktop.org/)
