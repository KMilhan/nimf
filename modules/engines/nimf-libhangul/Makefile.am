moduledir = $(libdir)/nimf/modules
module_LTLIBRARIES = libnimf-libhangul.la

gsettings_SCHEMAS = org.nimf.engines.nimf-libhangul.gschema.xml
@GSETTINGS_RULES@

mssymboldir = $(libdir)/nimf
mssymbol_DATA = mssymbol.txt

libnimf_libhangul_la_SOURCES = nimf-libhangul.c
libnimf_libhangul_la_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	-DMSSYMBOL_PATH=\"$(mssymboldir)/$(mssymbol_DATA)\" \
	$(NIMF_LIBHANGUL_DEPS_CFLAGS)

libnimf_libhangul_la_LDFLAGS = -avoid-version -module $(NIMF_LIBHANGUL_DEPS_LIBS)
libnimf_libhangul_la_LIBADD  = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-nimf-libhangul
TESTS = $(check_PROGRAMS)
test_nimf_libhangul_SOURCES = \
	test-nimf-libhangul.c \
	nimf-libhangul.c \
	$(top_srcdir)/libnimf/nimf-types.c \
	$(top_srcdir)/libnimf/nimf-events.c \
	$(top_srcdir)/libnimf/nimf-utils.c
nodist_test_nimf_libhangul_SOURCES = \
	$(top_builddir)/libnimf/nimf-enum-types.c
test_nimf_libhangul_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-DNIMF_COMPILATION \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	-DMSSYMBOL_PATH=\"$(abs_srcdir)/mssymbol.txt\" \
	-DSCHEMA_SRCDIR=\"$(abs_srcdir)\" \
	$(NIMF_LIBHANGUL_DEPS_CFLAGS)
test_nimf_libhangul_LDADD   = $(NIMF_LIBHANGUL_DEPS_LIBS)

EXTRA_DIST = $(mssymbol_DATA)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-libhangul.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-libhangul.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-libhangul.so
	-rmdir -p $(DESTDIR)$(moduledir)
