# Maintainer: Kevin Kim <root@hamonikr.org>

pkgname=nimf
pkgver=1.4.19
pkgrel=1
pkgdesc="Nimf is an input method framework."
arch=('x86_64' 'aarch64')
url="https://github.com/hamonikr/nimf"
license=('LGPL-3.0-or-later')
makedepends=('base-devel' 'git' 'glib2' 'glib2-devel' 'gettext'
             'gtk3' 'gtk4' 'qt6-base' 'libibus' 'librsvg'
             'noto-fonts-cjk' 'libhangul' 'librime'
             'libxkbcommon' 'libxkbfile' 'wayland' 'wayland-protocols' 'gtk-doc')
depends=('glib2' 'gtk3' 'gtk4' 'qt6-base' 'libibus'
         'libhangul' 'librime' 'libxkbcommon' 'libxkbfile' 'wayland')
provides=('nimf-git')
conflicts=('nimf-git')         
optdepends=('emacs-mozc: Japanese input (AUR)'
            'brise: Rime schema repository'
            'noto-fonts-cjk: Google Noto CJK fonts')
source=("git+https://github.com/hamonikr/nimf.git#tag=v${pkgver}")
md5sums=('SKIP')

build() {
	cd nimf
	./autogen.sh --prefix=/usr --libexecdir=/usr/lib/nimf --enable-gtk-doc \
		--enable-gtk3 --enable-gtk4 --enable-qt6 --enable-ibus --disable-nimf-m17n
	make -j $(nproc)
}

package() {
	cd nimf
	make DESTDIR="${pkgdir}/" install
}

post_install() {
	cat <<EOF
To use Nimf as your input method framework, add the following lines to your ~/.xprofile:

export GTK_IM_MODULE=nimf
export QT_IM_MODULE=nimf
export XMODIFIERS="@im=nimf"

EOF
}
