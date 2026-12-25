dnl Process this file with autoconf to produce a configure script.

AC_INIT([nimfx], [1.4.19])

AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIR([m4])
AC_CONFIG_AUX_DIR([build-aux])

AM_INIT_AUTOMAKE([subdir-objects -Wall -Werror])
AM_MAINTAINER_MODE([disable])
AM_SILENT_RULES([yes])

AM_PROG_AR
AC_PROG_CC
AC_PROG_CXX

AS_IF([test "$CXX" = "g++"],
      [AS_IF([test "$GXX" != "yes"],
      [AC_MSG_ERROR([C++ compiler is not found.])])])

AC_ARG_ENABLE([hardening],
  [AS_HELP_STRING([--disable-hardening], [Disable hardening])])

EXTRA_CFLAGS="-Wall -Wextra"
AS_IF([test "x$enable_hardening" != "xno"],
      [AS_IF([echo "$EXTRA_CFLAGS $CPPFLAGS $CFLAGS" | grep -vq '\-D_FORTIFY_SOURCE'],
             [EXTRA_CFLAGS="$EXTRA_CFLAGS -D_FORTIFY_SOURCE=2"])])

AC_SUBST([EXTRA_CFLAGS])

AC_ARG_ENABLE([profiling],
  [AS_HELP_STRING([--enable-profiling], [Enable private input-path profiling])],
  [], [enable_profiling=no])
AS_IF([test "x$enable_profiling" = "xyes"],
  [AC_DEFINE([NIMFX_ENABLE_PROFILING], [1], [Enable input-path profiling])])

dnl ***************************************************************************
dnl Internationalization (GNU gettext)
dnl ***************************************************************************

AM_GNU_GETTEXT([external])
AM_GNU_GETTEXT_VERSION([0.21])
GETTEXT_PACKAGE=nimfx
AC_DEFINE_UNQUOTED([GETTEXT_PACKAGE], ["$GETTEXT_PACKAGE"], [gettext package name])
AC_SUBST([GETTEXT_PACKAGE])

AS_IF([test "x$MSGFMT" = "x:" -o "x$MSGFMT" = "x"],
      [AC_MSG_ERROR([msgfmt (gettext) is required to build desktop entries and catalogs.])])

LT_INIT([disable-static])

dnl ***************************************************************************
dnl libnimfx
dnl ***************************************************************************

LIBNIMFX_LT_VERSION=1:0:0
AC_SUBST([LIBNIMFX_LT_VERSION])

LIBNIMFX_REQUIRES="glib-2.0 >= 2.72 gio-2.0 gio-unix-2.0 gmodule-2.0"
AC_SUBST([LIBNIMFX_REQUIRES])
PKG_CHECK_MODULES([LIBNIMFX_DEPS], [$LIBNIMFX_REQUIRES])

dnl ***************************************************************************
dnl nimfx-libhangul  nimfx-system-keyboard
dnl ***************************************************************************

AC_ARG_ENABLE([nimfx-libhangul],
  [AS_HELP_STRING([--disable-nimfx-libhangul], [Disable nimfx-libhangul])])

AS_IF([test "x$enable_nimfx_libhangul" != "xno"],
      [PKG_CHECK_MODULES([NIMFX_LIBHANGUL_DEPS], [libhangul >= 0.1.0 $LIBNIMFX_REQUIRES])])

AM_CONDITIONAL([ENABLE_NIMFX_LIBHANGUL], [test "x$enable_nimfx_libhangul" != "xno"])

PKG_CHECK_MODULES([NIMFX_SYSTEM_KEYBOARD_DEPS],
                  [xkbcommon >= 1.0.0 $LIBNIMFX_REQUIRES])

dnl ***************************************************************************
dnl nimfx-m17n
dnl ***************************************************************************

AC_ARG_ENABLE([nimfx-m17n],
  [AS_HELP_STRING([--enable-nimfx-m17n], [Build the legacy m17n engine (default: no)])],
  [], [enable_nimfx_m17n=no])

AS_IF([test "x$enable_nimfx_m17n" = "xyes"],
      [PKG_CHECK_MODULES([NIMFX_M17N_DEPS], [m17n-shell >= 1.7.0 m17n-db >= 1.7.0 $LIBNIMFX_REQUIRES])
       PKG_CHECK_EXISTS([m17n-db >= 1.8.0], [m17n_1_8_0_available=yes])])

AM_CONDITIONAL([ENABLE_NIMFX_M17N], [test "x$enable_nimfx_m17n" = "xyes"])
AM_CONDITIONAL([M17N_1_8_0_AVAILABLE], [test "x$m17n_1_8_0_available" = "xyes"])

dnl ***************************************************************************
dnl nimfx-rime
dnl ***************************************************************************

AC_ARG_ENABLE([nimfx-rime],
  [AS_HELP_STRING([--disable-nimfx-rime], [Disable nimfx-rime])])

AS_IF([test "x$enable_nimfx_rime" != "xno"],
      [PKG_CHECK_MODULES([NIMFX_RIME_DEPS], [rime >= 1.7.0 $LIBNIMFX_REQUIRES])
       saved_CPPFLAGS="$CPPFLAGS"
       CPPFLAGS="$CPPFLAGS $NIMFX_RIME_DEPS_CFLAGS"
       AC_CHECK_MEMBER([RimeApi.set_log_handler],
         [AC_DEFINE([HAVE_RIME_SET_LOG_HANDLER], [1],
                    [Define if RimeApi provides set_log_handler])],
         [], [[#include <rime_api.h>]])
       CPPFLAGS="$saved_CPPFLAGS"])

AM_CONDITIONAL([ENABLE_NIMFX_RIME], [test "x$enable_nimfx_rime" != "xno"])

dnl ***************************************************************************
dnl nimfx-mozc
dnl ***************************************************************************

AC_ARG_ENABLE([nimfx-mozc],
  [AS_HELP_STRING([--disable-nimfx-mozc], [Disable nimfx-mozc])])

AS_IF([test "x$enable_nimfx_mozc" != "xno"],
      [PKG_CHECK_MODULES([NIMFX_MOZC_DEPS], [$LIBNIMFX_REQUIRES])])

AM_CONDITIONAL([ENABLE_NIMFX_MOZC], [test "x$enable_nimfx_mozc" != "xno"])

dnl ***************************************************************************
dnl im-nimfx-qt5
dnl ***************************************************************************

AC_ARG_ENABLE([qt5],
  [AS_HELP_STRING([--disable-qt5], [Disable Qt5 support (default: auto)])],
  [enable_qt5=$enableval],
  [enable_qt5=auto])

has_qt5=no
AS_IF([test "x$enable_qt5" != "xno"], [
  PKG_CHECK_MODULES([IM_NIMFX_QT5_DEPS], [Qt5Core Qt5Gui Qt5Widgets], [
    QT5_VERSION=`$PKG_CONFIG --modversion Qt5Core`
    QT5_INCLUDE_DIR=`$PKG_CONFIG --variable=includedir Qt5Core`
    QT5_CORE_PRIVATE_INCLUDE_PATH=$QT5_INCLUDE_DIR/QtCore/$QT5_VERSION
    QT5_GUI_PRIVATE_INCLUDE_PATH=$QT5_INCLUDE_DIR/QtGui/$QT5_VERSION
    AC_CHECK_FILE([$QT5_GUI_PRIVATE_INCLUDE_PATH/QtGui/qpa/qplatforminputcontextplugin_p.h],
                  [has_qt5=yes])
  ], [:])
  AS_IF([test "x$enable_qt5" = "xyes" -a "x$has_qt5" = "xno"],
        [AC_MSG_ERROR([Qt5 support requested, but the Qt 5 base development files or their private headers are not found])])
])

AM_CONDITIONAL([HAVE_QT5], [test "x$has_qt5" = "xyes"])
AS_IF([test "x$has_qt5" = "xyes"], [
  AC_PATH_PROGS([QT5_MOC], [moc-qt5 moc], [no],
                [`$PKG_CONFIG --variable=host_bins Qt5Core`])
  AS_IF([test "x$QT5_MOC" = "xno"], [AC_MSG_ERROR([moc for Qt 5 not found])])

  dnl Distributions call the directory qt5 or qt, for headers and for plugins.
  QT5_IM_MODULE_DIR=`$PKG_CONFIG --variable=libdir Qt5Core`/`basename "$QT5_INCLUDE_DIR"`/plugins/platforminputcontexts

  AC_SUBST([QT5_CORE_PRIVATE_INCLUDE_PATH])
  AC_SUBST([QT5_GUI_PRIVATE_INCLUDE_PATH])
  AC_SUBST([QT5_IM_MODULE_DIR])
])

dnl ***************************************************************************
dnl im-nimfx-qt6
dnl ***************************************************************************

AC_ARG_ENABLE([qt6],
  [AS_HELP_STRING([--disable-qt6], [Disable Qt6 support (default: auto)])],
  [enable_qt6=$enableval],
  [enable_qt6=auto])

has_qt6=no
AS_IF([test "x$enable_qt6" != "xno"], [
  PKG_CHECK_MODULES([IM_NIMFX_QT6_DEPS], [Qt6Core Qt6Gui Qt6Widgets], [
    has_qt6=yes
    QT6_VERSION=`$PKG_CONFIG --modversion Qt6Core`
    QT6_INCLUDE_DIR=`$PKG_CONFIG --variable=includedir Qt6Core`
    QT6_LIB_DIR=`$PKG_CONFIG --variable=libdir Qt6Core`
    QT6_HOST_BINS=`$PKG_CONFIG --variable=host_bins Qt6Core`
  ], [
    dnl Qt 6.2 on Ubuntu 22.04 has no pkg-config files, so ask qmake instead.
    AC_PATH_PROGS([QMAKE6], [qmake6 qmake-qt6], [no], [$PATH:/usr/lib/qt6/bin])
    AS_IF([test "x$QMAKE6" != "xno"], [
      QT6_VERSION=`$QMAKE6 -query QT_VERSION`
      QT6_INCLUDE_DIR=`$QMAKE6 -query QT_INSTALL_HEADERS`
      QT6_LIB_DIR=`$QMAKE6 -query QT_INSTALL_LIBS`
      QT6_HOST_BINS=`$QMAKE6 -query QT_HOST_LIBEXECS`
      AC_CHECK_FILE([$QT6_INCLUDE_DIR/QtWidgets/qwidget.h], [
        has_qt6=yes
        IM_NIMFX_QT6_DEPS_CFLAGS="-DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB -I$QT6_INCLUDE_DIR -I$QT6_INCLUDE_DIR/QtWidgets -I$QT6_INCLUDE_DIR/QtGui -I$QT6_INCLUDE_DIR/QtCore"
        IM_NIMFX_QT6_DEPS_LIBS="-L$QT6_LIB_DIR -lQt6Widgets -lQt6Gui -lQt6Core"
      ])
    ])
  ])
  AS_IF([test "x$enable_qt6" = "xyes" -a "x$has_qt6" = "xno"],
        [AC_MSG_ERROR([Qt6 support requested but not found])])
])

AM_CONDITIONAL([HAVE_QT6], [test "x$has_qt6" = "xyes"])
AS_IF([test "x$has_qt6" = "xyes"], [
  QT6_CORE_PRIVATE_INCLUDE_PATH=$QT6_INCLUDE_DIR/QtCore/$QT6_VERSION
  QT6_GUI_PRIVATE_INCLUDE_PATH=$QT6_INCLUDE_DIR/QtGui/$QT6_VERSION

  AC_CHECK_FILES(
     [$QT6_GUI_PRIVATE_INCLUDE_PATH/QtGui/qpa/qplatforminputcontext.h
      $QT6_GUI_PRIVATE_INCLUDE_PATH/QtGui/qpa/qplatforminputcontextplugin_p.h], [],
      [AC_MSG_ERROR([Qt 6 base private development files are not found.])])

  AC_SUBST([QT6_CORE_PRIVATE_INCLUDE_PATH])
  AC_SUBST([QT6_GUI_PRIVATE_INCLUDE_PATH])

  AC_PATH_PROGS([QT6_MOC], [moc-qt6 moc], [no],
                [$QT6_HOST_BINS:/usr/lib/qt6/libexec:/usr/libexec/qt6])
  AS_IF([test "x$QT6_MOC" = "xno"], [
    AC_MSG_CHECKING([for moc-qt6 using find])
    QT6_MOC=`find /usr/ -name moc -type f 2>/dev/null | grep qt6 | head -n1`
    AS_IF([test "x$QT6_MOC" = "x"],
          [AC_MSG_ERROR([moc for qt6 not found])],
          [AC_MSG_RESULT([$QT6_MOC])])
  ])

  case $QT6_INCLUDE_DIR in
    */qt6)
      QT6_IM_MODULE_DIR=$QT6_LIB_DIR/qt6/plugins/platforminputcontexts
      ;;
    */qt)
      QT6_IM_MODULE_DIR=$QT6_LIB_DIR/qt/plugins/platforminputcontexts
      ;;
    *)
      AC_MSG_ERROR([Can not determine Qt6 plugins/platforminputcontexts directory])
      ;;
  esac

  AC_SUBST([QT6_IM_MODULE_DIR])
])

dnl ***************************************************************************
dnl im-nimfx-ibus / im-nimfx-gtk3 / im-nimfx-gtk4
dnl ***************************************************************************

AC_ARG_ENABLE([ibus],
  [AS_HELP_STRING([--disable-ibus], [Disable the IBus engine (default: auto)])],
  [enable_ibus=$enableval],
  [enable_ibus=auto])

have_ibus=no
AS_IF([test "x$enable_ibus" != "xno"], [
  PKG_CHECK_MODULES([IM_NIMFX_IBUS_DEPS], [ibus-1.0],
                    [have_ibus=yes], [have_ibus=no])
  AS_IF([test "x$enable_ibus" = "xyes" -a "x$have_ibus" = "xno"],
        [AC_MSG_ERROR([IBus support requested but not found])])
])
AM_CONDITIONAL([HAVE_IBUS], [test "x$have_ibus" = "xyes"])

AC_ARG_ENABLE([gtk3],
  [AS_HELP_STRING([--disable-gtk3], [Disable GTK3 client IM module (default: auto)])],
  [enable_gtk3=$enableval],
  [enable_gtk3=auto])

AS_IF([test "x$enable_gtk3" != "xno"],
      [PKG_CHECK_MODULES([IM_NIMFX_GTK3_DEPS], [gtk+-3.0 gdk-x11-3.0],
                         [have_gtk3=yes], [have_gtk3=no])
       AS_IF([test "x$enable_gtk3" = "xyes" -a "x$have_gtk3" = "xno"],
             [AC_MSG_ERROR([GTK3 client support requested but not found])])],
      [have_gtk3=no])

AM_CONDITIONAL([HAVE_GTK3], [test "x$have_gtk3" = "xyes"])

AC_ARG_ENABLE([gtk4],
  [AS_HELP_STRING([--disable-gtk4], [Disable GTK4 client IM module (default: yes)])],
  [enable_gtk4=$enableval],
  [enable_gtk4=yes])

PKG_CHECK_MODULES([GTK4_DEPS], [gtk4 >= 4.6])

AS_IF([test "x$enable_gtk4" != "xno"],
      [PKG_CHECK_MODULES([IM_NIMFX_GTK4_DEPS], [gtk4 >= 4.6], [have_gtk4=yes], [have_gtk4=no])],
      [have_gtk4=no])

AM_CONDITIONAL([HAVE_GTK4], [test "x$have_gtk4" = "xyes"])

AC_ARG_ENABLE([x11],
  [AS_HELP_STRING([--disable-x11], [Disable X11 support (for Wayland-only systems)])])

AM_CONDITIONAL([ENABLE_X11], [test "x$enable_x11" != "xno"])

have_gtk4_x11=no
AS_IF([test "x$enable_x11" != "xno"], [
  PKG_CHECK_EXISTS([gtk4-x11], [
    PKG_CHECK_MODULES([GTK4_X11_DEPS], [x11], [have_gtk4_x11=yes], [have_gtk4_x11=no])
  ])
])
AS_IF([test "x$have_gtk4_x11" = "xyes"], [
  AC_DEFINE([HAVE_GTK4_X11], [1], [Define if GTK4 X11 backend and libX11 are enabled])
  IM_NIMFX_GTK4_X11_DEPS_CFLAGS="$GTK4_X11_DEPS_CFLAGS"
  IM_NIMFX_GTK4_X11_DEPS_LIBS="$GTK4_X11_DEPS_LIBS"
  AC_SUBST([IM_NIMFX_GTK4_X11_DEPS_CFLAGS])
  AC_SUBST([IM_NIMFX_GTK4_X11_DEPS_LIBS])
])

case `uname -m` in
  x86_64|aarch64|ppc64le|s390x|riscv64)
    BITS=64
    ;;
  *)
    BITS=32
    ;;
esac

AS_IF([test "x$have_gtk3" = "xyes"], [
  GTK3_LIBDIR=`$PKG_CONFIG --variable=libdir gtk+-3.0`
  GTK3_BINARY_VERSION=`$PKG_CONFIG --variable=gtk_binary_version gtk+-3.0`
  AC_SUBST([GTK3_LIBDIR])
  AC_SUBST([GTK3_BINARY_VERSION])
  AC_PATH_PROGS([GTK_QUERY_IMMODULES3],
                [gtk-query-immodules-3.0 gtk-query-immodules-3.0-$BITS], [no],
                [/usr/bin:/usr/lib/x86_64-linux-gnu/libgtk-3-0t64:/usr/lib/x86_64-linux-gnu/libgtk-3-0:/usr/lib/aarch64-linux-gnu/libgtk-3-0t64:/usr/lib/aarch64-linux-gnu/libgtk-3-0])
  AS_IF([test "x$GTK_QUERY_IMMODULES3" = "xno"],
        [AC_MSG_WARN([gtk-query-immodules-3.0 not found, GTK3 IM module cache will not be updated])])
])

AS_IF([test "x$have_gtk4" = "xyes"], [
  GTK4_LIBDIR=`$PKG_CONFIG --variable=libdir gtk4`
  GTK4_BINARY_VERSION=`$PKG_CONFIG --variable=gtk_binary_version gtk4`
  AC_SUBST([GTK4_LIBDIR])
  AC_SUBST([GTK4_BINARY_VERSION])
])

dnl ***************************************************************************
dnl icon cache & SVG rasterizer
dnl ***************************************************************************

AC_PATH_PROGS([GTK_UPDATE_ICON_CACHE],
              [gtk4-update-icon-cache gtk-update-icon-cache-3.0 gtk-update-icon-cache], [no],
              [/usr/bin:$GTK4_LIBDIR/libgtk-4-1:$GTK3_LIBDIR/libgtk-3-0])
AS_IF([test "x$GTK_UPDATE_ICON_CACHE" = "xno"],
      [AC_MSG_WARN([gtk-update-icon-cache not found, icon cache will not be updated])])

AC_PATH_PROGS([RSVG_CONVERT], [rsvg-convert rsvg], [no])
AS_IF([test "x$RSVG_CONVERT" = "xno"],
      [AC_MSG_ERROR([rsvg-convert or rsvg is not found, please install librsvg2-bin])])

dnl ***************************************************************************
dnl X11 XKB support
dnl ***************************************************************************

have_x11_xkb=no
AS_IF([test "x$enable_x11" != "xno"], [
  PKG_CHECK_MODULES([NIMFX_X11_XKB_DEPS], [x11 xkbfile], [have_x11_xkb=yes], [have_x11_xkb=no])
  AS_IF([test "x$have_x11_xkb" = "xyes"], [
    AC_DEFINE([HAVE_X11_XKB], [1], [Define if X11 and libxkbfile are available])
  ])
])
AM_CONDITIONAL([HAVE_X11_XKB], [test "x$have_x11_xkb" = "xyes"])

dnl ***************************************************************************
dnl nimfx-wayland
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMFX_WAYLAND_DEPS],
                  [$LIBNIMFX_REQUIRES wayland-client wayland-protocols xkbcommon >= 1.0.0])
PKG_CHECK_MODULES([NIMFX_WAYLAND_TEST_DEPS], [wayland-server],
                  [have_wayland_server=yes], [have_wayland_server=no])
AM_CONDITIONAL([HAVE_WAYLAND_SERVER], [test "x$have_wayland_server" = "xyes"])

AC_PATH_PROG([WAYLAND_SCANNER], [wayland-scanner], [no])
AS_IF([test "x$WAYLAND_SCANNER" = "xno"],
      [AC_MSG_ERROR([wayland-scanner is required to build nimfx-wayland.])])

dnl ***************************************************************************
dnl nimfx-xim
dnl ***************************************************************************

AS_IF([test "x$enable_x11" != "xno"],
      [PKG_CHECK_MODULES([NIMFX_XIM_DEPS], [$LIBNIMFX_REQUIRES x11])])

dnl ***************************************************************************
dnl nimfx-nim
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMFX_NIM_DEPS], [$LIBNIMFX_REQUIRES])

dnl ***************************************************************************
dnl nimfx server
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMFX_DEPS], [$LIBNIMFX_REQUIRES gobject-2.0])

dnl ***************************************************************************
dnl nimfx-indicator (pure GIO D-Bus StatusNotifierItem + com.canonical.dbusmenu)
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMFX_INDICATOR_DEPS], [$LIBNIMFX_REQUIRES])
AS_IF([test "x$have_x11_xkb" = "xyes"], [
  NIMFX_INDICATOR_DEPS_CFLAGS="$NIMFX_INDICATOR_DEPS_CFLAGS $NIMFX_X11_XKB_DEPS_CFLAGS"
  NIMFX_INDICATOR_DEPS_LIBS="$NIMFX_INDICATOR_DEPS_LIBS $NIMFX_X11_XKB_DEPS_LIBS"
])

dnl ***************************************************************************
dnl nimfx-preedit-window  nimfx-candidate (GTK4)
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMFX_PREEDIT_WINDOW_DEPS], [glib-2.0 >= 2.72 gtk4 >= 4.6])
PKG_CHECK_MODULES([NIMFX_CANDIDATE_DEPS],      [glib-2.0 >= 2.72 gtk4 >= 4.6])
AS_IF([test "x$have_gtk4_x11" = "xyes"], [
  NIMFX_PREEDIT_WINDOW_DEPS_CFLAGS="$NIMFX_PREEDIT_WINDOW_DEPS_CFLAGS $GTK4_X11_DEPS_CFLAGS"
  NIMFX_PREEDIT_WINDOW_DEPS_LIBS="$NIMFX_PREEDIT_WINDOW_DEPS_LIBS $GTK4_X11_DEPS_LIBS"
  NIMFX_CANDIDATE_DEPS_CFLAGS="$NIMFX_CANDIDATE_DEPS_CFLAGS $GTK4_X11_DEPS_CFLAGS"
  NIMFX_CANDIDATE_DEPS_LIBS="$NIMFX_CANDIDATE_DEPS_LIBS $GTK4_X11_DEPS_LIBS"
])

dnl ***************************************************************************
dnl nimfx-settings (GTK4 + libxkbregistry)
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMFX_SETTINGS_DEPS],
                  [gtk4 >= 4.6 glib-2.0 >= 2.72 gio-2.0 gmodule-2.0 xkbregistry >= 1.0.0])
AS_IF([test "x$have_x11_xkb" = "xyes"], [
  NIMFX_SETTINGS_DEPS_CFLAGS="$NIMFX_SETTINGS_DEPS_CFLAGS $NIMFX_X11_XKB_DEPS_CFLAGS"
  NIMFX_SETTINGS_DEPS_LIBS="$NIMFX_SETTINGS_DEPS_LIBS $NIMFX_X11_XKB_DEPS_LIBS"
])

dnl ***************************************************************************
dnl im-config data
dnl ***************************************************************************

AC_ARG_WITH([im-config-data],
  [AS_HELP_STRING([--with-im-config-data], [Install im-config data])],
  [with_im_config_data=yes])

AM_CONDITIONAL([WITH_IM_CONFIG_DATA],
               [test "$with_im_config_data" = "yes"])

dnl ***************************************************************************
dnl imsettings data
dnl ***************************************************************************

AC_ARG_WITH([imsettings-data],
  [AS_HELP_STRING([--with-imsettings-data], [Install imsettings data])],
  [with_imsettings_data=yes])

AM_CONDITIONAL([WITH_IMSETTINGS_DATA],
               [test "$with_imsettings_data" = "yes"])

dnl ***************************************************************************
dnl Check for gtk-doc
dnl ***************************************************************************

GTK_DOC_CHECK([1.26], [--flavour no-tmpl])

dnl ***************************************************************************

GLIB_GSETTINGS

AC_CONFIG_FILES([
  Makefile
  bin/Makefile
  bin/nimfx/Makefile
  bin/nimfx-settings/Makefile
  data/Makefile
  data/apparmor-abstractions/Makefile
  data/icons/Makefile
  data/im-config/Makefile
  data/imsettings/Makefile
  docs/Makefile
  libnimfx/Makefile
  libnimfx/nimfx.pc
  modules/Makefile
  modules/clients/Makefile
  modules/clients/ibus/Makefile
  modules/clients/gtk/Makefile
  modules/clients/qt/Makefile
  modules/engines/Makefile
  modules/engines/nimfx-libhangul/Makefile
  modules/engines/nimfx-m17n/Makefile
  modules/engines/nimfx-m17n/icons/Makefile
  modules/engines/nimfx-mozc/Makefile
  modules/engines/nimfx-rime/Makefile
  modules/engines/nimfx-system-keyboard/Makefile
  modules/services/Makefile
  modules/services/candidate/Makefile
  modules/services/indicator/Makefile
  modules/services/nim/Makefile
  modules/services/preedit-window/Makefile
  modules/services/wayland/Makefile
  modules/services/xim/Makefile
  po/Makefile.in
])

AC_OUTPUT
