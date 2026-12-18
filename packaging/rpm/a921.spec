Name:           libfprint-fpc-a921
Version:        %{a921_version}
Release:        1%{?dist}
Summary:        FPC A921 support for the systemd fprintd service
License:        LGPL-2.1-or-later
URL:            https://github.com/KLERZ/libfprint
Source0:        libfprint-2.so.2.0.0
Source1:        COPYING
Requires:       fprintd
ExclusiveArch:  x86_64
%global debug_package %{nil}
%global __provides_exclude_from ^%{_libdir}/fpc-a921/.*$

%description
Private libfprint build for fingerprint readers with USB ID 10a5:a921.

%install
install -Dm755 %{SOURCE0} %{buildroot}%{_libdir}/fpc-a921/libfprint-2.so.2.0.0
ln -s libfprint-2.so.2.0.0 %{buildroot}%{_libdir}/fpc-a921/libfprint-2.so.2
install -Dm644 %{SOURCE1} %{buildroot}%{_licensedir}/%{name}/COPYING
mkdir -p %{buildroot}/usr/lib/systemd/system/fprintd.service.d
cat > %{buildroot}/usr/lib/systemd/system/fprintd.service.d/50-a921.conf <<DROPIN
[Service]
Environment=LD_LIBRARY_PATH=%{_libdir}/fpc-a921
DROPIN

%files
%license %{_licensedir}/%{name}/COPYING
%{_libdir}/fpc-a921/
%dir /usr/lib/systemd/system/fprintd.service.d
/usr/lib/systemd/system/fprintd.service.d/50-a921.conf
