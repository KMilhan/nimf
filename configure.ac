dnl Process this file with autoconf to produce a configure script.

AC_INIT([nimf], [1.4.19])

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
  [AC_DEFINE([NIMF_ENABLE_PROFILING], [1], [Enable input-path profiling])])

dnl ***************************************************************************
dnl Internationalization (GNU gettext)
dnl ***************************************************************************

AM_GNU_GETTEXT([external])
AM_GNU_GETTEXT_VERSION([0.21])
GETTEXT_PACKAGE=nimf
AC_DEFINE_UNQUOTED([GETTEXT_PACKAGE], ["$GETTEXT_PACKAGE"], [gettext package name])
AC_SUBST([GETTEXT_PACKAGE])

AS_IF([test "x$MSGFMT" = "x:" -o "x$MSGFMT" = "x"],
      [AC_MSG_ERROR([msgfmt (gettext) is required to build desktop entries and catalogs.])])

LT_INIT([disable-static])

dnl ***************************************************************************
dnl libnimf
dnl ***************************************************************************

LIBNIMF_LT_VERSION=1:0:0
AC_SUBST([LIBNIMF_LT_VERSION])

LIBNIMF_REQUIRES="glib-2.0 >= 2.72 gio-2.0 gio-unix-2.0 gmodule-2.0"
AC_SUBST([LIBNIMF_REQUIRES])
PKG_CHECK_MODULES([LIBNIMF_DEPS], [$LIBNIMF_REQUIRES])

dnl ***************************************************************************
dnl nimf-libhangul  nimf-system-keyboard
dnl ***************************************************************************

AC_ARG_ENABLE([nimf-libhangul],
  [AS_HELP_STRING([--disable-nimf-libhangul], [Disable nimf-libhangul])])

AS_IF([test "x$enable_nimf_libhangul" != "xno"],
      [PKG_CHECK_MODULES([NIMF_LIBHANGUL_DEPS], [libhangul >= 0.1.0 $LIBNIMF_REQUIRES])])

AM_CONDITIONAL([ENABLE_NIMF_LIBHANGUL], [test "x$enable_nimf_libhangul" != "xno"])

PKG_CHECK_MODULES([NIMF_SYSTEM_KEYBOARD_DEPS],
                  [xkbcommon >= 1.0.0 $LIBNIMF_REQUIRES])

dnl ***************************************************************************
dnl nimf-m17n
dnl ***************************************************************************

AC_ARG_ENABLE([nimf-m17n],
  [AS_HELP_STRING([--enable-nimf-m17n], [Build the legacy m17n engine (default: no)])],
  [], [enable_nimf_m17n=no])

AS_IF([test "x$enable_nimf_m17n" = "xyes"],
      [PKG_CHECK_MODULES([NIMF_M17N_DEPS], [m17n-shell >= 1.7.0 m17n-db >= 1.7.0 $LIBNIMF_REQUIRES])
       PKG_CHECK_EXISTS([m17n-db >= 1.8.0], [m17n_1_8_0_available=yes])])

AM_CONDITIONAL([ENABLE_NIMF_M17N], [test "x$enable_nimf_m17n" = "xyes"])
AM_CONDITIONAL([M17N_1_8_0_AVAILABLE], [test "x$m17n_1_8_0_available" = "xyes"])

dnl ***************************************************************************
dnl nimf-rime
dnl ***************************************************************************

AC_ARG_ENABLE([nimf-rime],
  [AS_HELP_STRING([--disable-nimf-rime], [Disable nimf-rime])])

AS_IF([test "x$enable_nimf_rime" != "xno"],
      [PKG_CHECK_MODULES([NIMF_RIME_DEPS], [rime >= 1.7.0 $LIBNIMF_REQUIRES])
       saved_CPPFLAGS="$CPPFLAGS"
       CPPFLAGS="$CPPFLAGS $NIMF_RIME_DEPS_CFLAGS"
       AC_CHECK_MEMBER([RimeApi.set_log_handler],
         [AC_DEFINE([HAVE_RIME_SET_LOG_HANDLER], [1],
                    [Define if RimeApi provides set_log_handler])],
         [], [[#include <rime_api.h>]])
       CPPFLAGS="$saved_CPPFLAGS"])

AM_CONDITIONAL([ENABLE_NIMF_RIME], [test "x$enable_nimf_rime" != "xno"])

dnl ***************************************************************************
dnl nimf-mozc
dnl ***************************************************************************

AC_ARG_ENABLE([nimf-mozc],
  [AS_HELP_STRING([--disable-nimf-mozc], [Disable nimf-mozc])])

AS_IF([test "x$enable_nimf_mozc" != "xno"],
      [PKG_CHECK_MODULES([NIMF_MOZC_DEPS], [$LIBNIMF_REQUIRES])])

AM_CONDITIONAL([ENABLE_NIMF_MOZC], [test "x$enable_nimf_mozc" != "xno"])

dnl ***************************************************************************
dnl nimf-anthy (prefers anthy-unicode, falls back to legacy anthy)
dnl ***************************************************************************

AC_ARG_ENABLE([nimf-anthy],
  [AS_HELP_STRING([--disable-nimf-anthy], [Disable nimf-anthy])])

AS_IF([test "x$enable_nimf_anthy" != "xno"],
      [PKG_CHECK_MODULES([NIMF_ANTHY_DEPS], [anthy-unicode $LIBNIMF_REQUIRES],
         [AC_MSG_NOTICE([Using anthy-unicode for nimf-anthy])],
         [PKG_CHECK_MODULES([NIMF_ANTHY_DEPS], [anthy $LIBNIMF_REQUIRES])])
       AC_CHECK_FILE([/usr/share/anthy-unicode/anthy.dic], [HAVE_ANTHY_DIC="yes"])
       AC_CHECK_FILE([/var/lib/anthy/anthy.dic], [HAVE_ANTHY_DIC="yes"])
       AC_CHECK_FILE([/usr/share/anthy/anthy.dic], [HAVE_ANTHY_DIC="yes"])
       AS_IF([test "x$HAVE_ANTHY_DIC" != "xyes"],
             [AC_MSG_ERROR([anthy.dic is not found.])])])

AM_CONDITIONAL([ENABLE_NIMF_ANTHY], [test "x$enable_nimf_anthy" != "xno"])

dnl ***************************************************************************
dnl im-nimf-qt6
dnl ***************************************************************************

AC_ARG_ENABLE([qt6],
  [AS_HELP_STRING([--disable-qt6], [Disable Qt6 support (default: auto)])],
  [enable_qt6=$enableval],
  [enable_qt6=auto])

has_qt6=no
AS_IF([test "x$enable_qt6" != "xno"], [
  PKG_CHECK_MODULES([IM_NIMF_QT6_DEPS], [Qt6Core Qt6Gui Qt6Widgets], [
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
        IM_NIMF_QT6_DEPS_CFLAGS="-DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB -I$QT6_INCLUDE_DIR -I$QT6_INCLUDE_DIR/QtWidgets -I$QT6_INCLUDE_DIR/QtGui -I$QT6_INCLUDE_DIR/QtCore"
        IM_NIMF_QT6_DEPS_LIBS="-L$QT6_LIB_DIR -lQt6Widgets -lQt6Gui -lQt6Core"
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
  QT6_CFLAGS=$IM_NIMF_QT6_DEPS_CFLAGS
  QT6_LIBS=$IM_NIMF_QT6_DEPS_LIBS

  AC_CHECK_FILES(
     [$QT6_GUI_PRIVATE_INCLUDE_PATH/QtGui/qpa/qplatforminputcontext.h
      $QT6_GUI_PRIVATE_INCLUDE_PATH/QtGui/qpa/qplatforminputcontextplugin_p.h], [],
      [AC_MSG_ERROR([Qt 6 base private development files are not found.])])

  AC_SUBST([QT6_CORE_PRIVATE_INCLUDE_PATH])
  AC_SUBST([QT6_GUI_PRIVATE_INCLUDE_PATH])
  AC_SUBST([QT6_CFLAGS])
  AC_SUBST([QT6_LIBS])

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
dnl im-nimf-ibus / im-nimf-gtk3 / im-nimf-gtk4
dnl ***************************************************************************

AC_ARG_ENABLE([ibus],
  [AS_HELP_STRING([--disable-ibus], [Disable the IBus engine (default: auto)])],
  [enable_ibus=$enableval],
  [enable_ibus=auto])

have_ibus=no
AS_IF([test "x$enable_ibus" != "xno"], [
  PKG_CHECK_MODULES([IM_NIMF_IBUS_DEPS], [ibus-1.0],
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
      [PKG_CHECK_MODULES([IM_NIMF_GTK3_DEPS], [gtk+-3.0 gdk-x11-3.0],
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
      [PKG_CHECK_MODULES([IM_NIMF_GTK4_DEPS], [gtk4 >= 4.6], [have_gtk4=yes], [have_gtk4=no])],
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
  IM_NIMF_GTK4_X11_DEPS_CFLAGS="$GTK4_X11_DEPS_CFLAGS"
  IM_NIMF_GTK4_X11_DEPS_LIBS="$GTK4_X11_DEPS_LIBS"
  AC_SUBST([IM_NIMF_GTK4_X11_DEPS_CFLAGS])
  AC_SUBST([IM_NIMF_GTK4_X11_DEPS_LIBS])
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
  PKG_CHECK_MODULES([NIMF_X11_XKB_DEPS], [x11 xkbfile], [have_x11_xkb=yes], [have_x11_xkb=no])
  AS_IF([test "x$have_x11_xkb" = "xyes"], [
    AC_DEFINE([HAVE_X11_XKB], [1], [Define if X11 and libxkbfile are available])
  ])
])
AM_CONDITIONAL([HAVE_X11_XKB], [test "x$have_x11_xkb" = "xyes"])

dnl ***************************************************************************
dnl nimf-wayland
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMF_WAYLAND_DEPS],
                  [$LIBNIMF_REQUIRES wayland-client wayland-protocols xkbcommon >= 1.0.0])
PKG_CHECK_MODULES([NIMF_WAYLAND_TEST_DEPS], [wayland-server],
                  [have_wayland_server=yes], [have_wayland_server=no])
AM_CONDITIONAL([HAVE_WAYLAND_SERVER], [test "x$have_wayland_server" = "xyes"])

AC_PATH_PROG([WAYLAND_SCANNER], [wayland-scanner], [no])
AS_IF([test "x$WAYLAND_SCANNER" = "xno"],
      [AC_MSG_ERROR([wayland-scanner is required to build nimf-wayland.])])

dnl ***************************************************************************
dnl nimf-xim
dnl ***************************************************************************

AS_IF([test "x$enable_x11" != "xno"],
      [PKG_CHECK_MODULES([NIMF_XIM_DEPS], [$LIBNIMF_REQUIRES x11])])

dnl ***************************************************************************
dnl nimf-nim
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMF_NIM_DEPS], [$LIBNIMF_REQUIRES])

dnl ***************************************************************************
dnl nimf server
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMF_DEPS], [$LIBNIMF_REQUIRES gobject-2.0])

dnl ***************************************************************************
dnl nimf-indicator (pure GIO D-Bus StatusNotifierItem + com.canonical.dbusmenu)
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMF_INDICATOR_DEPS], [$LIBNIMF_REQUIRES])
AS_IF([test "x$have_x11_xkb" = "xyes"], [
  NIMF_INDICATOR_DEPS_CFLAGS="$NIMF_INDICATOR_DEPS_CFLAGS $NIMF_X11_XKB_DEPS_CFLAGS"
  NIMF_INDICATOR_DEPS_LIBS="$NIMF_INDICATOR_DEPS_LIBS $NIMF_X11_XKB_DEPS_LIBS"
])

dnl ***************************************************************************
dnl nimf-preedit-window  nimf-candidate (GTK4)
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMF_PREEDIT_WINDOW_DEPS], [glib-2.0 >= 2.72 gtk4 >= 4.6])
PKG_CHECK_MODULES([NIMF_CANDIDATE_DEPS],      [glib-2.0 >= 2.72 gtk4 >= 4.6])
AS_IF([test "x$have_gtk4_x11" = "xyes"], [
  NIMF_PREEDIT_WINDOW_DEPS_CFLAGS="$NIMF_PREEDIT_WINDOW_DEPS_CFLAGS $GTK4_X11_DEPS_CFLAGS"
  NIMF_PREEDIT_WINDOW_DEPS_LIBS="$NIMF_PREEDIT_WINDOW_DEPS_LIBS $GTK4_X11_DEPS_LIBS"
  NIMF_CANDIDATE_DEPS_CFLAGS="$NIMF_CANDIDATE_DEPS_CFLAGS $GTK4_X11_DEPS_CFLAGS"
  NIMF_CANDIDATE_DEPS_LIBS="$NIMF_CANDIDATE_DEPS_LIBS $GTK4_X11_DEPS_LIBS"
])

dnl ***************************************************************************
dnl nimf-settings (GTK4 + libxkbregistry)
dnl ***************************************************************************

PKG_CHECK_MODULES([NIMF_SETTINGS_DEPS],
                  [gtk4 >= 4.6 glib-2.0 >= 2.72 gio-2.0 gmodule-2.0 xkbregistry >= 1.0.0])
AS_IF([test "x$have_x11_xkb" = "xyes"], [
  NIMF_SETTINGS_DEPS_CFLAGS="$NIMF_SETTINGS_DEPS_CFLAGS $NIMF_X11_XKB_DEPS_CFLAGS"
  NIMF_SETTINGS_DEPS_LIBS="$NIMF_SETTINGS_DEPS_LIBS $NIMF_X11_XKB_DEPS_LIBS"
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
  bin/nimf/Makefile
  bin/nimf-settings/Makefile
  data/Makefile
  data/apparmor-abstractions/Makefile
  data/icons/Makefile
  data/im-config/Makefile
  data/imsettings/Makefile
  docs/Makefile
  libnimf/Makefile
  libnimf/nimf.pc
  modules/Makefile
  modules/clients/Makefile
  modules/clients/ibus/Makefile
  modules/clients/gtk/Makefile
  modules/clients/qt6/Makefile
  modules/engines/Makefile
  modules/engines/nimf-anthy/Makefile
  modules/engines/nimf-libhangul/Makefile
  modules/engines/nimf-m17n/Makefile
  modules/engines/nimf-m17n/icons/Makefile
  modules/engines/nimf-mozc/Makefile
  modules/engines/nimf-rime/Makefile
  modules/engines/nimf-system-keyboard/Makefile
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
