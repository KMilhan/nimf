moduledir = $(libdir)/nimf/modules/services
module_LTLIBRARIES = libnimf-preedit-window.la

noinst_HEADERS = nimf-preedit-position.h

libnimf_preedit_window_la_SOURCES = \
	nimf-preedit-window.c \
	nimf-preedit-position.h \
	$(NULL)

libnimf_preedit_window_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_PREEDIT_WINDOW_DEPS_CFLAGS)

libnimf_preedit_window_la_LDFLAGS = -avoid-version -module $(NIMF_PREEDIT_WINDOW_DEPS_LIBS)
libnimf_preedit_window_la_LIBADD  = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-preedit-position
TESTS = $(check_PROGRAMS)
test_preedit_position_SOURCES = test-preedit-position.c nimf-preedit-position.h
test_preedit_position_CFLAGS  = $(libnimf_preedit_window_la_CFLAGS)
test_preedit_position_LDADD   = $(top_builddir)/libnimf/libnimf.la $(NIMF_PREEDIT_WINDOW_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-preedit-window.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-preedit-window.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-preedit-window.so
	-rmdir -p $(DESTDIR)$(moduledir)
