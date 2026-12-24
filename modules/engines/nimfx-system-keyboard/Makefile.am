moduledir = $(libdir)/nimfx/modules
module_LTLIBRARIES = libnimfx-system-keyboard.la

gsettings_SCHEMAS = org.nimfx.engines.nimfx-system-keyboard.gschema.xml
@GSETTINGS_RULES@

libnimfx_system_keyboard_la_SOURCES = nimfx-system-keyboard.c
libnimfx_system_keyboard_la_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_SYSTEM_KEYBOARD_DEPS_CFLAGS)

libnimfx_system_keyboard_la_LDFLAGS = -avoid-version -module -no-undefined \
	                                $(NIMFX_SYSTEM_KEYBOARD_DEPS_LIBS)
libnimfx_system_keyboard_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-nimfx-system-keyboard
TESTS = $(check_PROGRAMS)
test_nimfx_system_keyboard_SOURCES = \
	test-nimfx-system-keyboard.c \
	nimfx-system-keyboard.c \
	$(top_srcdir)/libnimfx/nimfx-types.c \
	$(top_srcdir)/libnimfx/nimfx-events.c \
	$(top_srcdir)/libnimfx/nimfx-utils.c
nodist_test_nimfx_system_keyboard_SOURCES = \
	$(top_builddir)/libnimfx/nimfx-enum-types.c
test_nimfx_system_keyboard_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-DNIMFX_COMPILATION \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_SYSTEM_KEYBOARD_DEPS_CFLAGS)
test_nimfx_system_keyboard_LDADD   = $(NIMFX_SYSTEM_KEYBOARD_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-system-keyboard.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-system-keyboard.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-system-keyboard.so
	-rmdir -p $(DESTDIR)$(moduledir)
