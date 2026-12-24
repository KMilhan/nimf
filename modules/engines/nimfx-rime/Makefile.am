moduledir = $(libdir)/nimfx/modules
module_LTLIBRARIES = libnimfx-rime.la

gsettings_SCHEMAS = org.nimfx.engines.nimfx-rime.gschema.xml
@GSETTINGS_RULES@

libnimfx_rime_la_SOURCES = nimfx-rime.c
libnimfx_rime_la_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_RIME_DEPS_CFLAGS)

libnimfx_rime_la_LDFLAGS = -avoid-version -module $(NIMFX_RIME_DEPS_LIBS)
libnimfx_rime_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-nimfx-rime
TESTS = $(check_PROGRAMS)
test_nimfx_rime_SOURCES = \
	test-nimfx-rime.c \
	$(top_srcdir)/libnimfx/nimfx-types.c \
	$(top_srcdir)/libnimfx/nimfx-events.c \
	$(top_srcdir)/libnimfx/nimfx-utils.c
nodist_test_nimfx_rime_SOURCES = \
	$(top_builddir)/libnimfx/nimfx-enum-types.c
test_nimfx_rime_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-DNIMFX_COMPILATION \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	-DSCHEMA_SRCDIR=\"$(abs_srcdir)\" \
	$(NIMFX_RIME_DEPS_CFLAGS)
test_nimfx_rime_LDADD   = $(NIMFX_RIME_DEPS_LIBS)

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-rime.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-rime.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-rime.so
	-rmdir -p $(DESTDIR)$(moduledir)

DISTCLEANFILES = Makefile.in
