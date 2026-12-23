moduledir = $(libdir)/nimf/modules
module_LTLIBRARIES = libnimf-system-keyboard.la

gsettings_SCHEMAS = org.nimf.engines.nimf-system-keyboard.gschema.xml
@GSETTINGS_RULES@

libnimf_system_keyboard_la_SOURCES = nimf-system-keyboard.c
libnimf_system_keyboard_la_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_SYSTEM_KEYBOARD_DEPS_CFLAGS)

libnimf_system_keyboard_la_LDFLAGS = -avoid-version -module -no-undefined \
	                                $(NIMF_SYSTEM_KEYBOARD_DEPS_LIBS)
libnimf_system_keyboard_la_LIBADD  = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-nimf-system-keyboard
TESTS = $(check_PROGRAMS)
test_nimf_system_keyboard_SOURCES = \
	test-nimf-system-keyboard.c \
	nimf-system-keyboard.c \
	$(top_srcdir)/libnimf/nimf-types.c \
	$(top_srcdir)/libnimf/nimf-events.c \
	$(top_srcdir)/libnimf/nimf-utils.c
nodist_test_nimf_system_keyboard_SOURCES = \
	$(top_builddir)/libnimf/nimf-enum-types.c
test_nimf_system_keyboard_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-DNIMF_COMPILATION \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_SYSTEM_KEYBOARD_DEPS_CFLAGS)
test_nimf_system_keyboard_LDADD   = $(NIMF_SYSTEM_KEYBOARD_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-system-keyboard.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-system-keyboard.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-system-keyboard.so
	-rmdir -p $(DESTDIR)$(moduledir)
