FROM --platform=linux/arm64 opensuse/leap:16.1 AS builder

RUN zypper --non-interactive install \
    rpm-build \
    rpmdevtools \
    autoconf \
    automake \
    libtool \
    make \
    pkgconf-pkg-config \
    gettext-tools \
    libexpat-devel \
    gcc \
    gcc-c++ \
    glib2-devel \
    gtk-doc \
    gtk3-devel \
    gtk4-devel \
    ibus-devel \
    libhangul-devel \
    libxkbcommon-devel \
    libxkbregistry-devel \
    libX11-devel \
    libxkbfile-devel \
    wayland-devel \
    wayland-protocols-devel \
    google-noto-sans-cjk-fonts \
    librsvg-devel \
    libqt5-qtbase-devel \
    libqt5-qtbase-private-headers-devel \
    qt6-base-devel \
    qt6-base-private-devel \
    rsvg-convert \
    librime-devel \
    git

COPY . /src
WORKDIR /src

RUN find . -name "*.moc" -delete && \
    find . -name "*.lo" -delete && \
    find . -name "*.la" -delete && \
    make clean 2>/dev/null || true

RUN NOCONFIGURE=1 ./autogen.sh \
 && ./configure --prefix=/usr/local \
 && make -j "$(nproc)" \
 && make install

ENTRYPOINT ["bash"]
