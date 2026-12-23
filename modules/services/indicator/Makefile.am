moduledir = $(libdir)/nimf/modules/services
module_LTLIBRARIES = libnimf-indicator.la

noinst_HEADERS = nimf-indicator-menu.h

libnimf_indicator_la_SOURCES = \
	nimf-indicator.c \
	nimf-indicator-menu.h \
	$(NULL)

libnimf_indicator_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	-DNIMF_MODULE_DIR=\"$(libdir)/nimf/modules\" \
	$(NIMF_INDICATOR_DEPS_CFLAGS)

libnimf_indicator_la_LDFLAGS = -avoid-version -module $(NIMF_INDICATOR_DEPS_LIBS)
libnimf_indicator_la_LIBADD  = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-indicator-menu
TESTS = $(check_PROGRAMS)
test_indicator_menu_SOURCES = test-indicator-menu.c nimf-indicator-menu.h
test_indicator_menu_CFLAGS  = $(libnimf_indicator_la_CFLAGS)
test_indicator_menu_LDADD   = $(top_builddir)/libnimf/libnimf.la $(NIMF_INDICATOR_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-indicator.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-indicator.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-indicator.so
	-rmdir -p $(DESTDIR)$(moduledir)
