{ lib, stdenv, meson, ninja, pkg-config, python3, glib, gusb, libgudev
, openssl, opencv4, pixman, cairo }:
stdenv.mkDerivation {
  pname = "libfprint-fpc-a921";
  version = lib.removeSuffix "\n" (builtins.readFile ../version);
  src = ../..;
  nativeBuildInputs = [ meson ninja pkg-config python3 glib ];
  buildInputs = [
    glib gusb libgudev openssl pixman cairo opencv4
    (opencv4.cxxdev or (lib.getDev opencv4))
  ];
  mesonFlags = [
    "-Ddrivers=default" "-Ddoc=false" "-Dintrospection=false"
    "-Dinstalled-tests=false" "-Dudev_hwdb=disabled"
    "-Dudev_rules_dir=${placeholder "out"}/lib/udev/rules.d"
  ];
  doCheck = true;
  mesonCheckFlags = [ "--suite" "unit-tests" ];
  postInstall = ''
    grep -qi 'usb:v10a5pa921' "$out/share/metainfo/org.freedesktop.libfprint.metainfo.xml"
    install -Dm644 "$src/COPYING" "$out/share/licenses/libfprint-fpc-a921/COPYING"
  '';
  meta = {
    description = "Fingerprint reader library with FPC A921 support";
    homepage = "https://github.com/KLERZ/libfprint";
    license = lib.licenses.lgpl21Plus;
    platforms = [ "x86_64-linux" ];
  };
}
