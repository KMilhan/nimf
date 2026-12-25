# detect os_id 
%define os_id %(source /etc/os-release && echo $ID | tr - _)
# Only Qt5 programs load the Qt5 module, and they bring Qt5 with them.
%global __requires_exclude_from ^%{_libdir}/qt5/.*$

Name:     nimfx
Summary:  An input method framework
Version:  1.4.19
Release:  2%{?dist}.%{?os_id}
License:  LGPLv3+
Group:    User Interface/Desktops
URL:      https://github.com/KMilhan/nimfx
Source0:  %{name}-%{version}.tar.gz

BuildRequires: gcc-c++
BuildRequires: libtool
BuildRequires: glib2-devel >= 2.72
BuildRequires: pkgconfig
BuildRequires: gettext-devel >= 0.21
BuildRequires: gtk3-devel
BuildRequires: gtk4-devel >= 4.6
BuildRequires: ibus-devel
BuildRequires: libX11-devel
BuildRequires: libxkbfile-devel
BuildRequires: git
%if 0%{?suse_version}
BuildRequires: libexpat-devel
BuildRequires: libxkbcommon-devel >= 1.0.0
BuildRequires: libxkbregistry-devel >= 1.0.0
BuildRequires: rsvg-convert
BuildRequires: librsvg-devel
BuildRequires: google-noto-sans-cjk-fonts
BuildRequires: libqt5-qtbase-devel
BuildRequires: libqt5-qtbase-private-headers-devel
BuildRequires: qt6-base-devel
BuildRequires: qt6-base-private-devel
%else
BuildRequires: expat-devel
BuildRequires: libxkbcommon-devel >= 1.0.0
BuildRequires: im-chooser
BuildRequires: qt5-qtbase-devel
BuildRequires: qt5-qtbase-private-devel
BuildRequires: qt6-qtbase-devel
BuildRequires: qt6-qtbase-private-devel
BuildRequires: qt6-qttools-devel
BuildRequires: librsvg2-tools
BuildRequires: google-noto-cjk-fonts
%endif
BuildRequires: libhangul-devel >= 0.1.0
BuildRequires: wayland-devel
BuildRequires: wayland-protocols-devel
BuildRequires: gtk-doc
%if 0%{?fedora} || 0%{?suse_version}
BuildRequires: librime-devel >= 1.7.0
%endif

Requires: glib2
Requires: gtk3
Requires: gtk4
Requires: mozc
%if 0%{?suse_version}
Requires: libhangul1
Requires: libxkbcommon0
Requires: libQt6Gui6
Requires: librime1
%else
Requires: im-chooser
Requires: libhangul
Requires: libxkbcommon
Requires: qt6-qtbase
Requires: librime
%endif

# nimf is the old name of nimfx. Obsoletes removes every version of nimf when
# nimfx is installed. "rpm -i" ignores Obsoletes, so Conflicts stops it.
Obsoletes: nimf
Obsoletes: nimf-devel
Conflicts: nimf
Conflicts: nimf-devel

Requires(post):   %{_sbindir}/alternatives
Requires(postun): %{_sbindir}/alternatives

%define _xinputconf %{_sysconfdir}/X11/xinit/xinput.d/nimfx.conf

%description
Nimfx is a lightweight, fast and extensible input method framework.

%package devel
Summary:  Development files for nimfx
Group:    Development/Libraries
Requires: %{name}%{?_isa} = %{version}-%{release}
Requires: glib2-devel
Requires: gtk4-devel

%description devel
This package contains development files.

%prep
%setup -q -n nimfx-%{version}
find . \( -name '*.la' -o -name '*.lo' -o -name '*.o' -o -name '*.moc' \) -delete
find . -name '.libs' -type d -prune -exec rm -rf {} +
NOCONFIGURE=1 ./autogen.sh

%build
./configure --prefix=/usr --libdir=%{_libdir} --libexecdir=%{_libexecdir} \
  --with-imsettings-data --enable-gtk-doc --enable-gtk3 --enable-gtk4 \
  --enable-qt5 --enable-qt6 --enable-ibus --disable-nimfx-m17n
make %{?_smp_mflags}

%install
rm -rf $RPM_BUILD_ROOT
%make_install

%clean

%post
/sbin/ldconfig
/bin/touch --no-create %{_datadir}/icons/hicolor &>/dev/null || :
if [ -x %{_bindir}/update-gtk-immodules ]; then
  %{_bindir}/update-gtk-immodules %{_host} || :
fi
%{_bindir}/gtk-query-immodules-3.0-%{__isa_bits} --update-cache || :
%{_sbindir}/alternatives --install %{_sysconfdir}/X11/xinit/xinputrc xinputrc %{_xinputconf} 99 || :

# OpenSUSE와 Fedora 모두에 환경변수 추가
%if 0%{?suse_version} || 0%{?fedora}
echo "Add environment variables ..."
for dir in /home/*; do
  if [ -d "$dir" ]; then
    # .xprofile 파일에 환경변수 추가
    echo -e "\n# Nimfx environment variables\nexport GTK_IM_MODULE=nimfx\nexport QT_IM_MODULE=nimfx\nexport XMODIFIERS=@im=nimfx" >> "$dir/.xprofile"
    # 파일 권한 설정
    chown $(basename $dir):$(basename $dir) "$dir/.xprofile"
  fi
done
%endif

%postun
/sbin/ldconfig
if [ $1 -eq 0 ]; then
    /bin/touch --no-create %{_datadir}/icons/hicolor &>/dev/null
    /usr/bin/gtk-update-icon-cache %{_datadir}/icons/hicolor &>/dev/null || :
fi
if [ -x %{_bindir}/update-gtk-immodules ]; then
  %{_bindir}/update-gtk-immodules %{_host} || :
fi
%{_bindir}/gtk-query-immodules-3.0-%{__isa_bits} --update-cache || :
if [ "$1" = "0" ]; then
  %{_sbindir}/alternatives --remove xinputrc %{_xinputconf} || :
  # if alternative was set to manual, reset to auto
  [ -L %{_sysconfdir}/alternatives/xinputrc -a "`readlink %{_sysconfdir}/alternatives/xinputrc`" = "%{_xinputconf}" ] && %{_sbindir}/alternatives --auto xinputrc || :
fi

# OpenSUSE와 Fedora 모두에서 환경변수 제거
%if 0%{?suse_version} || 0%{?fedora}
echo "Remove environment variables ..."
for dir in /home/*; do
  if [ -d "$dir" ]; then
    if [ -f "$dir/.xprofile" ]; then
      sed -i '/# Nimfx environment variables/,+3d' "$dir/.xprofile"
    fi
  fi
done
%endif

%posttrans
/usr/bin/gtk-update-icon-cache %{_datadir}/icons/hicolor &>/dev/null || :
/usr/bin/glib-compile-schemas %{_datadir}/glib-2.0/schemas &> /dev/null || :

%files
%config %{_xinputconf}
%config %{_sysconfdir}/apparmor.d/abstractions/nimfx
%{_bindir}/*
%{_libexecdir}/nimfx-ibus
%{_libdir}/gtk-3.0/*
%{_libdir}/gtk-4.0/*
%{_libdir}/libnimfx.so.*
%{_libdir}/nimfx/*
%{_libdir}/qt5/*
%{_libdir}/qt6/*
%{_datadir}/applications/*
%{_datadir}/glib-2.0/*
%{_datadir}/ibus/component/nimfx.xml
%{_datadir}/icons/*
%{_datadir}/locale/*
%{_datadir}/man/*
%{_sysconfdir}/input.d/nimfx.conf
%{_sysconfdir}/xdg/autostart/*

%files devel
%{_datadir}/gtk-doc/*
%{_includedir}/*
%{_libdir}/libnimfx.so
%{_libdir}/pkgconfig/*

%changelog
* Thu Dec 24 2026 Milhan Kim <milhan.kim@umed.jp> - 1.4.19-2
- Rename the package from nimf to nimfx
- Remove nimf when nimfx is installed

* Fri Jul 26 2024 Kevin Kim <chaeya@gmail.com> - 1.3.8-2
- Fixed dependancy for opensuse-leap

* Mon Jul 08 2024 HamoniKR <pkg@hamonikr.org> - 1.3.8-1
- See https://github.com/hamonikr/nimf/blob/master/debian/changelog
