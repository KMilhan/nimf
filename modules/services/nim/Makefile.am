moduledir = $(libdir)/nimfx/modules/services
module_LTLIBRARIES = libnimfx-nim.la

libnimfx_nim_la_SOURCES = \
	nimfx-nim.c \
	nimfx-nim.h \
	nimfx-nim-ic.c \
	nimfx-nim-ic.h \
	nimfx-connection.c \
	nimfx-connection.h \
	$(NULL)

libnimfx_nim_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_NIM_DEPS_CFLAGS)

libnimfx_nim_la_LDFLAGS = -avoid-version -module $(NIMFX_NIM_DEPS_LIBS)
libnimfx_nim_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-nim-ic
TESTS = $(check_PROGRAMS)
test_nim_ic_SOURCES = test-nim-ic.c nimfx-nim-ic.c nimfx-connection.c
test_nim_ic_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_NIM_DEPS_CFLAGS)
test_nim_ic_LDADD = $(top_builddir)/libnimfx/libnimfx.la $(NIMFX_NIM_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-nim.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-nim.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-nim.so
	-rmdir -p $(DESTDIR)$(moduledir)
