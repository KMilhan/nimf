moduledir = $(libdir)/nimfx/modules
module_LTLIBRARIES = libnimfx-mozc.la

gsettings_SCHEMAS = org.nimfx.engines.nimfx-mozc.gschema.xml
@GSETTINGS_RULES@

NIMFX_MOZC_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_MOZC_DEPS_CFLAGS)

NIMFX_MOZC_SOURCES = \
	nimfx-mozc-helper.c \
	nimfx-mozc-helper.h \
	nimfx-mozc-key.c \
	nimfx-mozc-key.h \
	nimfx-mozc-protocol.h \
	nimfx-mozc-sexp.c \
	nimfx-mozc-sexp.h \
	$(NULL)

libnimfx_mozc_la_SOURCES = nimfx-mozc.c $(NIMFX_MOZC_SOURCES)
libnimfx_mozc_la_CFLAGS  = $(NIMFX_MOZC_CFLAGS)
libnimfx_mozc_la_LDFLAGS = -avoid-version -module $(NIMFX_MOZC_DEPS_LIBS)
libnimfx_mozc_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-nimfx-mozc
TESTS = $(check_PROGRAMS)
test_nimfx_mozc_SOURCES = \
	test-nimfx-mozc.c \
	nimfx-mozc.c \
	$(NIMFX_MOZC_SOURCES) \
	$(top_srcdir)/libnimfx/nimfx-types.c \
	$(top_srcdir)/libnimfx/nimfx-events.c \
	$(top_srcdir)/libnimfx/nimfx-utils.c
nodist_test_nimfx_mozc_SOURCES = \
	$(top_builddir)/libnimfx/nimfx-enum-types.c
test_nimfx_mozc_CFLAGS  = \
	$(NIMFX_MOZC_CFLAGS) \
	-DNIMFX_COMPILATION \
	-I$(top_builddir)/libnimfx \
	-DFAKE_HELPER=\"$(abs_srcdir)/test-fake-helper.sh\"
test_nimfx_mozc_LDADD   = $(NIMFX_MOZC_DEPS_LIBS)

EXTRA_DIST = \
	$(gsettings_SCHEMAS) \
	test-fake-helper.sh \
	$(NULL)

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-mozc.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-mozc.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-mozc.so
	-rmdir -p $(DESTDIR)$(moduledir)

DISTCLEANFILES = Makefile.in
