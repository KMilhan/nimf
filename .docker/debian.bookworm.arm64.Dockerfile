FROM --platform=linux/arm64 debian:bookworm AS builder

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
        libglib2.0-dev \
        libgtk-3-dev \
        libgtk-4-dev \
        libibus-1.0-dev \
        qtbase5-dev \
        qtbase5-private-dev \
        qt6-base-dev \
        qt6-base-dev-tools \
        libwayland-dev \
        libxkbcommon-dev \
        libxkbregistry-dev \
        libx11-dev \
        libxkbfile-dev \
        libhangul-dev \
        libhangul-data

COPY . /src
WORKDIR /build

RUN yes | mk-build-deps --install --root-cmd sudo --remove /src/debian/control

ENV DEB_BUILD_ARCH=arm64
ENV DEB_HOST_ARCH=arm64

RUN cd /src \
 && NOCONFIGURE=1 ./autogen.sh \
 && ./configure --prefix=/usr/local \
 && make -j "$(nproc)" \
 && make install

ENTRYPOINT ["bash"]
