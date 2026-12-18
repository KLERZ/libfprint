#!/usr/bin/env bash
# Internal entry point. Package installation happens only inside the container.
set -euo pipefail
[[ -f /src/packaging/version && -d /out && $(id -u) == 0 && $(uname -m) == x86_64 ]]
target=$1
version=$(cat /src/packaging/version)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$ ]]
export LC_ALL=C
case "$target" in
    arch)
        pacman -Syu --noconfirm --needed base-devel meson ninja glib2-devel libgusb \
            libgudev opencv openssl pixman systemd cairo
        useradd --create-home builder
        cp -R /src /home/builder/project
        cd /home/builder/project
        mkdir -p _build/arch
        cp packaging/arch/PKGBUILD _build/arch/
        chown -R builder:builder .
        cd _build/arch
        runuser -u builder -- env HOME=/home/builder makepkg --cleanbuild
        pkg="libfprint-fpc-a921-local-$version-1-x86_64.pkg.tar.zst"
        pacman -U --noconfirm "./$pkg"
        pacman -S --needed --noconfirm fprintd
        cp "$pkg" /out/
        ;;
    debian*|ubuntu*)
        export DEBIAN_FRONTEND=noninteractive
        apt-get update
        apt-get install -y --no-install-recommends build-essential dpkg-dev meson \
            ninja-build pkg-config libglib2.0-dev libgusb-dev libgudev-1.0-dev \
            libopencv-dev libssl-dev libpixman-1-dev libcairo2-dev fprintd
        ;;
    fedora44)
        dnf install -y gcc gcc-c++ meson ninja-build rpm-build redhat-rpm-config \
            pkgconf-pkg-config glib2-devel libgusb-devel libgudev-devel \
            opencv-devel openssl-devel pixman-devel cairo-devel fprintd
        ;;
    void)
        # gobject-2.0 requires libffi.pc when resolving gio-unix-2.0.
        xbps-install -y base-devel meson ninja pkg-config glib-devel libffi-devel \
            libgusb-devel libgudev-devel libopencv-devel openssl-devel pixman-devel \
            cairo-devel fprintd
        pkg-config --print-errors --cflags gio-unix-2.0
        ;;
    *) exit 2 ;;
esac

if [[ $target != arch ]]; then
    cd "$(mktemp -d)"
    meson setup build /src --prefix=/usr --libdir=lib --buildtype=release --wrap-mode=nodownload \
        -Ddrivers=default -Ddoc=false -Dintrospection=false -Dinstalled-tests=false \
        -Dudev_rules=disabled -Dudev_hwdb=disabled
    meson compile -C build -j 4
    meson test -C build --suite unit-tests --print-errorlogs
    grep -qi 'usb:v10a5pa921' build/libfprint/org.freedesktop.libfprint.metainfo.xml
    meson install -C build --no-rebuild --destdir "$PWD/stage"
    case "$target" in
        debian*|ubuntu*) bash /src/packaging/deb/package.sh "$target" "$version" ;;
        fedora44) bash /src/packaging/rpm/package.sh "$version" ;;
        void) bash /src/packaging/void/package.sh "$version" ;;
    esac
fi

# Check the actual daemon against the installed package without starting a service.
case "$target" in
    debian*|ubuntu*|fedora*)
        dropin=/usr/lib/systemd/system/fprintd.service.d/50-a921.conf
        libdir=$(sed -n 's/^Environment=LD_LIBRARY_PATH=//p' "$dropin")
        [[ $libdir == /usr/lib/fpc-a921 || $libdir == /usr/lib64/fpc-a921 ]]
        export LD_LIBRARY_PATH="$libdir"
        ;;
    *) libdir=/usr/lib ;;
esac
for daemon in /usr/libexec/fprintd /usr/lib/fprintd /usr/lib/fprintd/fprintd /usr/bin/fprintd; do
    [[ -f $daemon && -x $daemon ]] && break
done
[[ -f $daemon && -x $daemon ]]
ldd -r "$daemon" > /tmp/linked.txt 2>&1
cat /tmp/linked.txt
if grep -Eq 'not found|undefined symbol' /tmp/linked.txt; then exit 1; fi
resolved=$(awk '$1 == "libfprint-2.so.2" {print $3}' /tmp/linked.txt)
[[ $resolved -ef "$libdir/libfprint-2.so.2" ]]
grep -aFq 'fpc_a921' "$libdir/libfprint-2.so.2"
