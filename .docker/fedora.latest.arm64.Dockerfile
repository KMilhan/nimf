FROM --platform=linux/arm64 fedora:latest AS builder

RUN dnf install -y \
    autoconf \
    automake \
    libtool \
    pkgconf-pkg-config \
    make \
    gcc \
    gcc-c++ \
    sudo \
    rpm-build \
    redhat-rpm-config \
    glib2-devel \
    gtk3-devel \
    gtk3-immodules \
    gtk4-devel \
    ibus-devel \
    wayland-devel \
    wayland-protocols-devel \
    libxkbcommon-devel \
    libX11-devel \
    libxkbfile-devel \
    librsvg2-tools \
    google-noto-cjk-fonts \
    qt5-qtbase-devel \
    qt5-qtbase-private-devel \
    qt6-qtbase-devel \
    qt6-qttools-devel \
    qt6-qtbase-private-devel \
    librime-devel \
    gtk-doc \
    gettext-devel \
    git \
    expat-devel \
    im-chooser \
    libhangul-devel

COPY . /src
WORKDIR /src

RUN find . -name "*.moc" -delete && \
    find . -name "*.lo" -delete && \
    find . -name "*.la" -delete && \
    make clean 2>/dev/null || true

RUN NOCONFIGURE=1 ./autogen.sh \
 && ./configure --prefix=/usr \
 && make -j "$(nproc)"

ENTRYPOINT ["bash"]
