moduledir = $(libdir)/nimfx/modules/services
module_LTLIBRARIES = libnimfx-indicator.la

noinst_HEADERS = nimfx-indicator-menu.h

libnimfx_indicator_la_SOURCES = \
	nimfx-indicator.c \
	nimfx-indicator-menu.h \
	$(NULL)

libnimfx_indicator_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	-DNIMFX_MODULE_DIR=\"$(libdir)/nimfx/modules\" \
	$(NIMFX_INDICATOR_DEPS_CFLAGS)

libnimfx_indicator_la_LDFLAGS = -avoid-version -module $(NIMFX_INDICATOR_DEPS_LIBS)
libnimfx_indicator_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-indicator-menu
TESTS = $(check_PROGRAMS)
test_indicator_menu_SOURCES = test-indicator-menu.c nimfx-indicator-menu.h
test_indicator_menu_CFLAGS  = $(libnimfx_indicator_la_CFLAGS)
test_indicator_menu_LDADD   = $(top_builddir)/libnimfx/libnimfx.la $(NIMFX_INDICATOR_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-indicator.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-indicator.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-indicator.so
	-rmdir -p $(DESTDIR)$(moduledir)
