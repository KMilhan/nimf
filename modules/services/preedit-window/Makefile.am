moduledir = $(libdir)/nimfx/modules/services
module_LTLIBRARIES = libnimfx-preedit-window.la

noinst_HEADERS = nimfx-preedit-position.h

libnimfx_preedit_window_la_SOURCES = \
	nimfx-preedit-window.c \
	nimfx-preedit-position.h \
	$(NULL)

libnimfx_preedit_window_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_PREEDIT_WINDOW_DEPS_CFLAGS)

libnimfx_preedit_window_la_LDFLAGS = -avoid-version -module $(NIMFX_PREEDIT_WINDOW_DEPS_LIBS)
libnimfx_preedit_window_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-preedit-position
TESTS = $(check_PROGRAMS)
test_preedit_position_SOURCES = test-preedit-position.c nimfx-preedit-position.h
test_preedit_position_CFLAGS  = $(libnimfx_preedit_window_la_CFLAGS)
test_preedit_position_LDADD   = $(top_builddir)/libnimfx/libnimfx.la $(NIMFX_PREEDIT_WINDOW_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-preedit-window.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-preedit-window.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-preedit-window.so
	-rmdir -p $(DESTDIR)$(moduledir)
