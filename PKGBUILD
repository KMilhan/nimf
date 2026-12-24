# Maintainer: Kevin Kim <root@hamonikr.org>

pkgname=nimfx
pkgver=1.4.19
pkgrel=1
pkgdesc="Nimfx is an input method framework."
arch=('x86_64' 'aarch64')
url="https://github.com/KMilhan/nimfx"
license=('LGPL-3.0-or-later')
makedepends=('base-devel' 'git' 'glib2' 'glib2-devel' 'gettext'
             'gtk3' 'gtk4' 'qt6-base' 'libibus' 'librsvg'
             'noto-fonts-cjk' 'libhangul' 'librime'
             'libxkbcommon' 'libxkbfile' 'wayland' 'wayland-protocols' 'gtk-doc')
depends=('glib2' 'gtk3' 'gtk4' 'qt6-base' 'libibus'
         'libhangul' 'librime' 'libxkbcommon' 'libxkbfile' 'wayland')
provides=('nimfx-git')
conflicts=('nimfx-git')         
optdepends=('emacs-mozc: Japanese input (AUR)'
            'brise: Rime schema repository'
            'noto-fonts-cjk: Google Noto CJK fonts')
source=("git+https://github.com/KMilhan/nimfx.git#tag=v${pkgver}")
md5sums=('SKIP')

build() {
	cd nimfx
	./autogen.sh --prefix=/usr --libexecdir=/usr/lib/nimfx --enable-gtk-doc \
		--enable-gtk3 --enable-gtk4 --enable-qt6 --enable-ibus --disable-nimfx-m17n
	make -j $(nproc)
}

package() {
	cd nimfx
	make DESTDIR="${pkgdir}/" install
}

post_install() {
	cat <<EOF
To use Nimfx as your input method framework, add the following lines to your ~/.xprofile:

export GTK_IM_MODULE=nimfx
export QT_IM_MODULE=nimfx
export XMODIFIERS="@im=nimfx"

EOF
}
