Name:           libdnf5-plugin-sysext
Version:        0.0.1
Release:        %autorelease
Summary:        DNF5 plugin for systemd system and configuration extensions

License:        LGPL-2.1-or-later
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake >= 3.24
BuildRequires:  gcc-c++
BuildRequires:  pkgconf-pkg-config
BuildRequires:  pkgconfig(libdnf5)
BuildRequires:  pkgconfig(libsystemd) >= 257
BuildRequires:  python3
Requires:       systemd >= 257

%description
This libdnf5 plugin temporarily unmerges system and configuration extensions
for privileged operations on the host. It refreshes both classes when the
last participating libdnf5 session finishes.

%prep
%autosetup

%build
%cmake -DCMAKE_INSTALL_LIBDIR=%{_libdir} -DCMAKE_INSTALL_SYSCONFDIR=%{_sysconfdir}
%cmake_build

%install
%cmake_install

%check
%ctest

%files
%license LICENSE
%doc README.rst
%{_libdir}/libdnf5/plugins/systemd-sysext.so
%config(noreplace) %{_sysconfdir}/dnf/libdnf5-plugins/00-systemd-sysext.conf

%changelog
%autochangelog
