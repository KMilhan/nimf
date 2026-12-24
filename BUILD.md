# Building Nimfx Packages

## Debian Package
To build a Debian package for Nimfx, follow these steps:

### Install Dependencies:

```bash
sudo apt-get update
sudo apt-get install build-essential devscripts debhelper autoconf automake libtool \
    gettext autopoint pkg-config gtk-doc-tools \
    libglib2.0-dev libgtk-3-dev libgtk-3-bin libgtk-4-dev libgtk-4-bin libibus-1.0-dev \
    qt6-base-dev qt6-base-private-dev qt6-tools-dev qt6-tools-dev-tools \
    librsvg2-bin fonts-noto-cjk libhangul-dev librime-dev \
    libxkbcommon-dev libxkbregistry-dev libx11-dev libxkbfile-dev \
    libwayland-dev wayland-protocols
```

### Clone the Repository:

```bash
git clone https://github.com/KMilhan/nimfx.git
cd nimfx
```

Build the Package:
```bash
debuild -us -uc
```
Install the Package:
```bash
sudo apt install ../nimfx_*.deb
```

## RPM Package
To build an RPM package for Nimfx, follow these steps:

### Install Dependencies:

```bash
# Fedora
sudo dnf install autoconf automake libtool pkgconf-pkg-config gcc gcc-c++ make \
    gettext-devel glib2-devel gtk-doc gtk3-devel gtk4-devel ibus-devel \
    libhangul-devel librime-devel \
    librsvg2-tools google-noto-cjk-fonts expat-devel im-chooser \
    libxkbcommon-devel libX11-devel libxkbfile-devel \
    wayland-devel wayland-protocols-devel \
    qt6-qtbase-devel qt6-qtbase-private-devel qt6-qttools-devel \
    rpm-build rpmdevtools

# openSUSE Leap 16.1
sudo zypper install -y rpm-build rpmdevtools autoconf automake libtool make \
    pkgconf-pkg-config gettext-tools gcc gcc-c++ glib2-devel gtk-doc \
    gtk3-devel gtk4-devel ibus-devel libhangul-devel librime-devel \
    libexpat-devel libxkbcommon-devel libxkbregistry-devel libX11-devel \
    libxkbfile-devel wayland-devel wayland-protocols-devel \
    google-noto-sans-cjk-fonts librsvg-devel rsvg-convert \
    qt6-base-devel qt6-base-private-devel
```

### Create RPM and Install:
```bash
rpmdev-setuptree
tar czf ~/rpmbuild/SOURCES/nimfx-1.4.19.tar.gz --transform 'flags=r;s,^,nimfx-1.4.19/,' --exclude=.git --exclude=dist .
cp nimfx.spec ~/rpmbuild/SPECS/
rpmbuild -ba ~/rpmbuild/SPECS/nimfx.spec
# Fedora
sudo dnf install ~/rpmbuild/RPMS/$(uname -m)/nimfx-*.rpm
# openSUSE
sudo zypper install ~/rpmbuild/RPMS/$(uname -m)/nimfx-*.rpm
```

## Arch Linux Package
To build an Arch Linux package for Nimfx, follow these steps:

### Install Dependencies:

```bash
sudo pacman -S --needed base-devel git glib2 glib2-devel gettext \
    gtk3 gtk4 qt6-base libibus librsvg noto-fonts-cjk libhangul librime \
    libxkbcommon libxkbfile wayland wayland-protocols gtk-doc
```

### Clone and Build:

```bash
git clone https://github.com/KMilhan/nimfx.git
cd nimfx
makepkg -si
```

## openSUSE Package

```bash
sudo zypper install -y rpm-build rpmdevtools autoconf automake libtool make \
    pkgconf-pkg-config gettext-tools gcc gcc-c++ glib2-devel gtk-doc \
    gtk3-devel gtk4-devel ibus-devel libhangul-devel librime-devel \
    libexpat-devel libxkbcommon-devel libxkbregistry-devel libX11-devel \
    libxkbfile-devel wayland-devel wayland-protocols-devel \
    google-noto-sans-cjk-fonts librsvg-devel rsvg-convert \
    qt6-base-devel qt6-base-private-devel

git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh opensuse
sudo zypper install ./dist/opensuse/nimfx-*.rpm

printf '\nexport GTK_IM_MODULE=nimfx\nexport QT_IM_MODULE=nimfx\nexport XMODIFIERS=@im=nimfx\n' >> ~/.bashrc
printf '\nexport GTK_IM_MODULE=nimfx\nexport QT_IM_MODULE=nimfx\nexport XMODIFIERS=@im=nimfx\n' >> ~/.zshrc
```

### Sign an RPM Package
```bash
echo "%_signature gpg" >> ~/.rpmmacros
echo "%_gpg_name HamoniKR Team <pkg@hamonikr.org>" >> ~/.rpmmacros
rpm --addsign ./dist/opensuse/nimfx-*.rpm
rpm -Kv ./dist/opensuse/nimfx-*.rpm
```

## Build from Source
Open a terminal and run the steps below for your distribution.

### Install Dependencies:
```bash
# Debian, Ubuntu, Linux Mint
sudo apt-get install build-essential devscripts debhelper autoconf automake libtool \
    gettext autopoint pkg-config gtk-doc-tools \
    libglib2.0-dev libgtk-3-dev libgtk-3-bin libgtk-4-dev libgtk-4-bin libibus-1.0-dev \
    qt6-base-dev qt6-base-private-dev qt6-tools-dev qt6-tools-dev-tools \
    librsvg2-bin fonts-noto-cjk libhangul-dev librime-dev \
    libxkbcommon-dev libxkbregistry-dev libx11-dev libxkbfile-dev \
    libwayland-dev wayland-protocols

# Fedora
sudo dnf install autoconf automake libtool pkgconf-pkg-config gcc gcc-c++ make \
    gettext-devel glib2-devel gtk-doc gtk3-devel gtk4-devel ibus-devel \
    libhangul-devel librime-devel \
    librsvg2-tools google-noto-cjk-fonts expat-devel im-chooser \
    libxkbcommon-devel libX11-devel libxkbfile-devel \
    wayland-devel wayland-protocols-devel \
    qt6-qtbase-devel qt6-qtbase-private-devel qt6-qttools-devel

# openSUSE Leap 16.1
sudo zypper install autoconf automake libtool make pkgconf-pkg-config \
    gettext-tools gcc gcc-c++ glib2-devel gtk-doc gtk3-devel gtk4-devel ibus-devel \
    libhangul-devel librime-devel libexpat-devel \
    libxkbcommon-devel libxkbregistry-devel libX11-devel libxkbfile-devel \
    wayland-devel wayland-protocols-devel google-noto-sans-cjk-fonts \
    librsvg-devel rsvg-convert qt6-base-devel qt6-base-private-devel
```

### Compile and Install:
```bash
git clone https://github.com/KMilhan/nimfx
cd nimfx
NOCONFIGURE=1 ./autogen.sh
./configure --prefix=/usr/local
make -j "$(nproc)"
sudo make install    # Stops if nimf is installed. Uninstall nimf first.

printf '\nexport GTK_IM_MODULE=nimfx\nexport QT_IM_MODULE=nimfx\nexport XMODIFIERS=@im=nimfx\n' >> ~/.bashrc
printf '\nexport GTK_IM_MODULE=nimfx\nexport QT_IM_MODULE=nimfx\nexport XMODIFIERS=@im=nimfx\n' >> ~/.zshrc
```

`make install` does not install Mozc. For Japanese input, install
`mozc_emacs_helper`: `emacs-mozc-bin` on Debian and Ubuntu, `mozc` on Fedora and
openSUSE, or `emacs-mozc` from the AUR on Arch.

Builds use `-Wall -Wextra` and the tree is expected to stay warning free. The
vendored Xi18n sources under `modules/services/xim/IMdkit` keep their own flags.

m17n is excluded from default builds, packages, support, and validation.
Its existing source can still be selected with `--enable-nimfx-m17n` after
installing the m17n development libraries. Debian's legacy `nimfx-i18n` binary
and its build dependencies require the explicit `pkg.nimfx.m17n` build profile.
This profile is outside the default validation scope.

Configure options:
```
--disable-hardening      Disable hardening flags
--disable-gtk3           Disable GTK3 client IM module (default: auto)
--disable-gtk4           Disable GTK4 client IM module (default: enabled)
--disable-qt6            Disable Qt6 client IM module (default: auto)
--disable-ibus           Disable the IBus engine (default: auto)
--disable-x11            Disable X11 support (Wayland-only build)
--disable-nimfx-libhangul Disable nimfx-libhangul
--disable-nimfx-mozc      Disable nimfx-mozc
--disable-nimfx-rime      Disable nimfx-rime
--enable-nimfx-m17n       Build legacy m17n support (disabled by default)
--with-im-config-data    Install im-config data
--with-imsettings-data   Install imsettings data
```

If you are using `im-config`:
```bash
./autogen.sh --with-im-config-data
```
If you are using `im-chooser`:
```bash
./autogen.sh --with-imsettings-data
```

### Uninstall:
To uninstall nimfx, run the following command.
```bash
sudo make uninstall
```

## Debugging
```bash
nimfx --debug

# for nimfx-settings service
nimfx-settings --gapplication-service &

tail -f /var/log/syslog

export GTK_IM_MODULE="nimfx"
export QT_IM_MODULE="nimfx"
export CLUTTER_IM_MODULE="xim"
export XMODIFIERS="@im=nimfx"
export G_MESSAGES_DEBUG=nimfx

# run application
gedit or kate # for Qt
```

## How to remove completely?
```bash
sudo apt purge '*nimfx*'
```

## Memory checks

See [memory ownership and validation](docs/memory-safety.md) for the ownership
rules and isolated Ubuntu/Arch sanitizer and static-analysis commands.

## Regression tests

`bash tests/regression/run.sh fedora.latest` builds and installs the package of a
distribution in a container and types into real programs in sway and KWin. See
[tests/regression](tests/regression/README.md) for the other distributions.

## Input latency

See the [input-to-screen microbenchmark](tests/latency/README.md) for isolated
GTK3/GTK4 measurements on Ubuntu and Arch, including raw samples and timing bounds.
