moduledir = $(libdir)/nimfx/modules
module_LTLIBRARIES = libnimfx-libhangul.la

gsettings_SCHEMAS = org.nimfx.engines.nimfx-libhangul.gschema.xml
@GSETTINGS_RULES@

mssymboldir = $(libdir)/nimfx
mssymbol_DATA = mssymbol.txt

libnimfx_libhangul_la_SOURCES = nimfx-libhangul.c
libnimfx_libhangul_la_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	-DMSSYMBOL_PATH=\"$(mssymboldir)/$(mssymbol_DATA)\" \
	$(NIMFX_LIBHANGUL_DEPS_CFLAGS)

libnimfx_libhangul_la_LDFLAGS = -avoid-version -module $(NIMFX_LIBHANGUL_DEPS_LIBS)
libnimfx_libhangul_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-nimfx-libhangul
TESTS = $(check_PROGRAMS)
test_nimfx_libhangul_SOURCES = \
	test-nimfx-libhangul.c \
	nimfx-libhangul.c \
	$(top_srcdir)/libnimfx/nimfx-types.c \
	$(top_srcdir)/libnimfx/nimfx-events.c \
	$(top_srcdir)/libnimfx/nimfx-utils.c
nodist_test_nimfx_libhangul_SOURCES = \
	$(top_builddir)/libnimfx/nimfx-enum-types.c
test_nimfx_libhangul_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-DNIMFX_COMPILATION \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	-DMSSYMBOL_PATH=\"$(abs_srcdir)/mssymbol.txt\" \
	-DSCHEMA_SRCDIR=\"$(abs_srcdir)\" \
	$(NIMFX_LIBHANGUL_DEPS_CFLAGS)
test_nimfx_libhangul_LDADD   = $(NIMFX_LIBHANGUL_DEPS_LIBS)

EXTRA_DIST = $(mssymbol_DATA)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-libhangul.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-libhangul.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-libhangul.so
	-rmdir -p $(DESTDIR)$(moduledir)
