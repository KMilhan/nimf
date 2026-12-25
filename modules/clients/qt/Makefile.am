AM_CXXFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	-DNIMFX_COMPILATION \
	-DQT_NO_KEYWORDS \
	-fPIC \
	-std=c++17

noinst_HEADERS = nimfx-qt-text.h
EXTRA_DIST = nimfx.json

gsettings_SCHEMAS =
@GSETTINGS_RULES@

check_PROGRAMS =
TESTS = $(check_PROGRAMS)

# Qt5 and Qt6 share the sources, but each needs the output of its own moc.
BUILT_SOURCES =

# for qt5

if HAVE_QT5
gsettings_SCHEMAS += org.nimfx.clients.qt5.gschema.xml

qt5_private_includes = \
	-I$(QT5_CORE_PRIVATE_INCLUDE_PATH) \
	-I$(QT5_GUI_PRIVATE_INCLUDE_PATH)

qt5_im_moduledir = $(QT5_IM_MODULE_DIR)
qt5_im_module_LTLIBRARIES = libqt5im-nimfx.la

BUILT_SOURCES += qt5-moc/im-nimfx-qt.moc
libqt5im_nimfx_la_SOURCES = im-nimfx-qt.cpp
nodist_libqt5im_nimfx_la_SOURCES = qt5-moc/im-nimfx-qt.moc
libqt5im_nimfx_la_CXXFLAGS = -Iqt5-moc $(AM_CXXFLAGS) $(LIBNIMFX_DEPS_CFLAGS) \
                             $(IM_NIMFX_QT5_DEPS_CFLAGS) $(qt5_private_includes)
libqt5im_nimfx_la_LDFLAGS = -avoid-version -module
libqt5im_nimfx_la_LIBADD = $(top_builddir)/libnimfx/libnimfx.la \
                           $(IM_NIMFX_QT5_DEPS_LIBS) $(LIBNIMFX_DEPS_LIBS)

qt5-moc/im-nimfx-qt.moc: im-nimfx-qt.cpp nimfx.json
	$(AM_V_at)$(MKDIR_P) qt5-moc
	$(AM_V_GEN)$(QT5_MOC) $(qt5_private_includes) $(srcdir)/im-nimfx-qt.cpp -o $@

check_PROGRAMS += test-qt5-text
test_qt5_text_SOURCES = test-qt-text.cpp
test_qt5_text_CXXFLAGS = $(AM_CXXFLAGS) $(LIBNIMFX_DEPS_CFLAGS) $(IM_NIMFX_QT5_DEPS_CFLAGS)
test_qt5_text_LDADD = $(IM_NIMFX_QT5_DEPS_LIBS) $(LIBNIMFX_DEPS_LIBS)
endif

# for qt6

if HAVE_QT6
gsettings_SCHEMAS += org.nimfx.clients.qt6.gschema.xml

qt6_private_includes = \
	-I$(QT6_CORE_PRIVATE_INCLUDE_PATH) \
	-I$(QT6_GUI_PRIVATE_INCLUDE_PATH)

qt6_im_moduledir = $(QT6_IM_MODULE_DIR)
qt6_im_module_LTLIBRARIES = libqt6im-nimfx.la

BUILT_SOURCES += qt6-moc/im-nimfx-qt.moc
libqt6im_nimfx_la_SOURCES = im-nimfx-qt.cpp
nodist_libqt6im_nimfx_la_SOURCES = qt6-moc/im-nimfx-qt.moc
libqt6im_nimfx_la_CXXFLAGS = -Iqt6-moc $(AM_CXXFLAGS) $(LIBNIMFX_DEPS_CFLAGS) \
                             $(IM_NIMFX_QT6_DEPS_CFLAGS) $(qt6_private_includes)
libqt6im_nimfx_la_LDFLAGS = -avoid-version -module
libqt6im_nimfx_la_LIBADD = $(top_builddir)/libnimfx/libnimfx.la \
                           $(IM_NIMFX_QT6_DEPS_LIBS) $(LIBNIMFX_DEPS_LIBS)

qt6-moc/im-nimfx-qt.moc: im-nimfx-qt.cpp nimfx.json
	$(AM_V_at)$(MKDIR_P) qt6-moc
	$(AM_V_GEN)$(QT6_MOC) $(qt6_private_includes) $(srcdir)/im-nimfx-qt.cpp -o $@

check_PROGRAMS += test-qt6-text
test_qt6_text_SOURCES = test-qt-text.cpp
test_qt6_text_CXXFLAGS = $(AM_CXXFLAGS) $(LIBNIMFX_DEPS_CFLAGS) $(IM_NIMFX_QT6_DEPS_CFLAGS)
test_qt6_text_LDADD = $(IM_NIMFX_QT6_DEPS_LIBS) $(LIBNIMFX_DEPS_LIBS)
endif

install-data-hook:
if HAVE_QT5
	chmod -x $(DESTDIR)$(qt5_im_moduledir)/libqt5im-nimfx.so
	rm -f $(DESTDIR)$(qt5_im_moduledir)/libqt5im-nimfx.la
endif
if HAVE_QT6
	chmod -x $(DESTDIR)$(qt6_im_moduledir)/libqt6im-nimfx.so
	rm -f $(DESTDIR)$(qt6_im_moduledir)/libqt6im-nimfx.la
endif

uninstall-hook:
if HAVE_QT5
	rm -f $(DESTDIR)$(qt5_im_moduledir)/libqt5im-nimfx.so
	-rmdir -p $(DESTDIR)$(qt5_im_moduledir)
endif
if HAVE_QT6
	rm -f $(DESTDIR)$(qt6_im_moduledir)/libqt6im-nimfx.so
	-rmdir -p $(DESTDIR)$(qt6_im_moduledir)
endif

DISTCLEANFILES = Makefile.in $(BUILT_SOURCES)
