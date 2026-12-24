gsettings_SCHEMAS = org.nimfx.clients.qt6.gschema.xml
@GSETTINGS_RULES@

# Use the QT6_CFLAGS and QT6_LIBS variables from configure.ac
AM_CPPFLAGS = $(QT6_CFLAGS)
LDADD = $(QT6_LIBS)

qt6_im_moduledir = $(QT6_IM_MODULE_DIR)
qt6_im_module_LTLIBRARIES = libqt6im-nimfx.la

BUILT_SOURCES = im-nimfx-qt6.moc
libqt6im_nimfx_la_SOURCES = im-nimfx-qt6.cpp $(BUILT_SOURCES)

libqt6im_nimfx_la_CXXFLAGS = \
	$(EXTRA_CFLAGS) \
	$(LIBNIMFX_DEPS_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_srcdir)/modules/clients \
	-DG_LOG_DOMAIN=\"nimfx\" \
	-DNIMFX_COMPILATION \
	$(IM_NIMFX_QT6_DEPS_CFLAGS) \
	-I$(QT6_CORE_PRIVATE_INCLUDE_PATH) \
	-I$(QT6_GUI_PRIVATE_INCLUDE_PATH) \
	-DQT_NO_KEYWORDS \
	-fPIC \
	-std=c++17

libqt6im_nimfx_la_LDFLAGS = -avoid-version -module
libqt6im_nimfx_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la $(IM_NIMFX_QT6_DEPS_LIBS) \
                            -lgio-2.0 -lgobject-2.0 -lglib-2.0

im-nimfx-qt6.moc: im-nimfx-qt6.cpp
	$(AM_V_GEN) $(QT6_MOC) -I $(QT6_CORE_PRIVATE_INCLUDE_PATH) \
	                       -I $(QT6_GUI_PRIVATE_INCLUDE_PATH) \
	                       im-nimfx-qt6.cpp \
	                       -o im-nimfx-qt6.moc

install-data-hook:
	chmod -x $(DESTDIR)$(qt6_im_moduledir)/libqt6im-nimfx.so
	rm -f    $(DESTDIR)$(qt6_im_moduledir)/libqt6im-nimfx.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(qt6_im_moduledir)/libqt6im-nimfx.so
	-rmdir -p $(DESTDIR)$(qt6_im_moduledir)

check_PROGRAMS = test-qt6-text
TESTS = $(check_PROGRAMS)

test_qt6_text_SOURCES = test-qt6-text.cpp
test_qt6_text_CXXFLAGS = \
	$(EXTRA_CFLAGS) \
	$(LIBNIMFX_DEPS_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-I$(top_srcdir)/modules/clients \
	$(IM_NIMFX_QT6_DEPS_CFLAGS) \
	-DQT_NO_KEYWORDS \
	-fPIC \
	-std=c++17
test_qt6_text_LDADD = $(IM_NIMFX_QT6_DEPS_LIBS) $(LIBNIMFX_DEPS_LIBS)

DISTCLEANFILES = Makefile.in $(BUILT_SOURCES)
