bin_PROGRAMS = nimf-settings

bin_SCRIPTS = nimf-settings-wrapper

noinst_HEADERS = nimf-settings-helpers.h

EXTRA_DIST = \
	nimf-settings-wrapper \
	nimf-settings.desktop.in \
	nimf-settings-autostart.desktop.in

man_MANS = nimf-settings.1

applicationsdir   = $(datadir)/applications
applications_DATA = nimf-settings.desktop

autostartdir   = /etc/xdg/autostart
autostart_DATA = nimf-settings-autostart.desktop

nimf-settings.desktop: nimf-settings.desktop.in $(top_srcdir)/po/LINGUAS
	$(AM_V_GEN) $(MSGFMT) --desktop --template $(srcdir)/nimf-settings.desktop.in -d $(top_srcdir)/po -o $@

nimf-settings-autostart.desktop: nimf-settings-autostart.desktop.in $(top_srcdir)/po/LINGUAS
	$(AM_V_GEN) $(MSGFMT) --desktop --template $(srcdir)/nimf-settings-autostart.desktop.in -d $(top_srcdir)/po -o $@

gsettings_SCHEMAS = org.nimf.settings.gschema.xml
@GSETTINGS_RULES@

AM_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DNIMF_COMPILATION \
	-DNIMF_LOCALE_DIR=\"$(localedir)\" \
	-DNIMF_MODULE_DIR=\"$(libdir)/nimf/modules\" \
	-DG_LOG_DOMAIN=\"nimf\"

nimf_settings_SOURCES = nimf-settings.c nimf-settings-helpers.h
nimf_settings_CFLAGS = \
	$(NIMF_SETTINGS_DEPS_CFLAGS) \
	$(AM_CFLAGS)

nimf_settings_LDFLAGS = $(NIMF_SETTINGS_DEPS_LIBS)
nimf_settings_LDADD   = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-nimf-settings
TESTS = $(check_PROGRAMS)
AM_TESTS_ENVIRONMENT = NIMF_SETTINGS_WRAPPER='$(srcdir)/nimf-settings-wrapper'; export NIMF_SETTINGS_WRAPPER;

test_nimf_settings_SOURCES = test-nimf-settings.c nimf-settings-helpers.h
test_nimf_settings_CFLAGS = \
	$(LIBNIMF_DEPS_CFLAGS) \
	$(AM_CFLAGS)
test_nimf_settings_LDADD = $(LIBNIMF_DEPS_LIBS)

DISTCLEANFILES = \
		Makefile.in \
		nimf-settings.desktop \
		nimf-settings-autostart.desktop
