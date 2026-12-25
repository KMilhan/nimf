FROM --platform=linux/arm64 ubuntu:26.04 AS builder

RUN export DEBIAN_FRONTEND=noninteractive \
 && apt-get -qq update \
 && apt-get -qq upgrade

RUN apt-get install --no-install-recommends -y \
        g++ \
        make \
        pkg-config \
        devscripts \
        equivs \
        sudo \
        apt-utils \
        git \
        autotools-dev \
        autoconf \
        automake \
        libtool \
        gettext \
        autopoint \
        debhelper \
        build-essential \
        libglib2.0-dev \
        libgtk-3-dev \
        libgtk-3-bin \
        libgtk-4-dev \
        libgtk-4-bin \
        libibus-1.0-dev \
        qtbase5-dev \
        qtbase5-private-dev \
        qt6-base-dev \
        qt6-base-private-dev \
        qt6-tools-dev \
        qt6-tools-dev-tools \
        libwayland-dev \
        wayland-protocols \
        libxkbcommon-dev \
        libxkbregistry-dev \
        libx11-dev \
        libxkbfile-dev \
        libhangul-dev \
        libhangul-data \
        librime-dev \
        librsvg2-bin \
        fonts-noto-cjk \
        gtk-doc-tools

COPY . /src
WORKDIR /src

RUN yes | mk-build-deps --install --root-cmd sudo --remove /src/debian/control

ENV DEB_BUILD_ARCH=arm64
ENV DEB_HOST_ARCH=arm64

RUN NOCONFIGURE=1 ./autogen.sh \
 && ./configure --prefix=/usr \
 && make -j "$(nproc)"

ENTRYPOINT ["bash"]
