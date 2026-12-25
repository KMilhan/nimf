FROM docker.io/library/archlinux:latest AS builder

RUN pacman -Syu --noconfirm \
    base-devel \
    git \
    sudo \
    glib2 \
    glib2-devel \
    gettext \
    gtk3 \
    gtk4 \
    qt5-base \
    qt6-base \
    libibus \
    librsvg \
    noto-fonts-cjk \
    libhangul \
    librime \
    libxkbcommon \
    libxkbfile \
    wayland \
    wayland-protocols \
    gtk-doc

RUN useradd -m builduser && echo "builduser ALL=(ALL) NOPASSWD: ALL" >> /etc/sudoers

COPY . /home/builduser/src
RUN chown -R builduser:builduser /home/builduser/src

WORKDIR /home/builduser/src

RUN make clean 2>/dev/null || true && \
    find . -name "*.moc" -delete 2>/dev/null || true && \
    find . -name "moc_*.cpp" -delete 2>/dev/null || true && \
    NOCONFIGURE=1 ./autogen.sh && \
    ./configure --prefix=/usr --enable-gtk-doc && \
    make -j "$(nproc)"

ENTRYPOINT ["bash"]
