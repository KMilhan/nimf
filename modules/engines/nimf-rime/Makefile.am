moduledir = $(libdir)/nimf/modules
module_LTLIBRARIES = libnimf-rime.la

gsettings_SCHEMAS = org.nimf.engines.nimf-rime.gschema.xml
@GSETTINGS_RULES@

libnimf_rime_la_SOURCES = nimf-rime.c
libnimf_rime_la_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_RIME_DEPS_CFLAGS)

libnimf_rime_la_LDFLAGS = -avoid-version -module $(NIMF_RIME_DEPS_LIBS)
libnimf_rime_la_LIBADD  = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-nimf-rime
TESTS = $(check_PROGRAMS)
test_nimf_rime_SOURCES = \
	test-nimf-rime.c \
	$(top_srcdir)/libnimf/nimf-types.c \
	$(top_srcdir)/libnimf/nimf-events.c \
	$(top_srcdir)/libnimf/nimf-utils.c
nodist_test_nimf_rime_SOURCES = \
	$(top_builddir)/libnimf/nimf-enum-types.c
test_nimf_rime_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-DNIMF_COMPILATION \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	-DSCHEMA_SRCDIR=\"$(abs_srcdir)\" \
	$(NIMF_RIME_DEPS_CFLAGS)
test_nimf_rime_LDADD   = $(NIMF_RIME_DEPS_LIBS)

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-rime.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-rime.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-rime.so
	-rmdir -p $(DESTDIR)$(moduledir)

DISTCLEANFILES = Makefile.in
