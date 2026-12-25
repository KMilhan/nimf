bin_PROGRAMS = nimfx-settings

bin_SCRIPTS = nimfx-settings-wrapper

noinst_HEADERS = nimfx-settings-helpers.h nimfx-settings-login.h

EXTRA_DIST = \
	nimfx-settings-wrapper \
	nimfx-settings.desktop.in \
	nimfx-settings-autostart.desktop.in

man_MANS = nimfx-settings.1

applicationsdir   = $(datadir)/applications
applications_DATA = nimfx-settings.desktop

autostartdir   = /etc/xdg/autostart
autostart_DATA = nimfx-settings-autostart.desktop

nimfx-settings.desktop: nimfx-settings.desktop.in $(top_srcdir)/po/LINGUAS
	$(AM_V_GEN) $(MSGFMT) --desktop --template $(srcdir)/nimfx-settings.desktop.in -d $(top_srcdir)/po -o $@

nimfx-settings-autostart.desktop: nimfx-settings-autostart.desktop.in $(top_srcdir)/po/LINGUAS
	$(AM_V_GEN) $(MSGFMT) --desktop --template $(srcdir)/nimfx-settings-autostart.desktop.in -d $(top_srcdir)/po -o $@

gsettings_SCHEMAS = org.nimfx.settings.gschema.xml
@GSETTINGS_RULES@

AM_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DNIMFX_COMPILATION \
	-DNIMFX_LOCALE_DIR=\"$(localedir)\" \
	-DNIMFX_MODULE_DIR=\"$(libdir)/nimfx/modules\" \
	-DG_LOG_DOMAIN=\"nimfx\"

nimfx_settings_SOURCES = nimfx-settings.c nimfx-settings-helpers.h \
                         nimfx-settings-login.c nimfx-settings-login.h
nimfx_settings_CFLAGS = \
	$(NIMFX_SETTINGS_DEPS_CFLAGS) \
	$(AM_CFLAGS)

nimfx_settings_LDFLAGS = $(NIMFX_SETTINGS_DEPS_LIBS)
nimfx_settings_LDADD   = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-nimfx-settings
TESTS = $(check_PROGRAMS)
AM_TESTS_ENVIRONMENT = NIMFX_SETTINGS_WRAPPER='$(srcdir)/nimfx-settings-wrapper'; export NIMFX_SETTINGS_WRAPPER;

test_nimfx_settings_SOURCES = test-nimfx-settings.c nimfx-settings-helpers.h \
                              nimfx-settings-login.c nimfx-settings-login.h
test_nimfx_settings_CFLAGS = \
	$(LIBNIMFX_DEPS_CFLAGS) \
	$(AM_CFLAGS)
test_nimfx_settings_LDADD = $(LIBNIMFX_DEPS_LIBS)

DISTCLEANFILES = \
		Makefile.in \
		nimfx-settings.desktop \
		nimfx-settings-autostart.desktop
