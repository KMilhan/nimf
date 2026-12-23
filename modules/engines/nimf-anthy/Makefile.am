moduledir = $(libdir)/nimf/modules
module_LTLIBRARIES = libnimf-anthy.la

gsettings_SCHEMAS = org.nimf.engines.nimf-anthy.gschema.xml
@GSETTINGS_RULES@

libnimf_anthy_la_SOURCES = nimf-anthy.c
libnimf_anthy_la_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_ANTHY_DEPS_CFLAGS)

libnimf_anthy_la_LDFLAGS = -avoid-version -module $(NIMF_ANTHY_DEPS_LIBS)
libnimf_anthy_la_LIBADD  = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-nimf-anthy
TESTS = $(check_PROGRAMS)
test_nimf_anthy_SOURCES = \
	test-nimf-anthy.c \
	nimf-anthy.c \
	$(top_srcdir)/libnimf/nimf-types.c \
	$(top_srcdir)/libnimf/nimf-events.c \
	$(top_srcdir)/libnimf/nimf-utils.c
nodist_test_nimf_anthy_SOURCES = \
	$(top_builddir)/libnimf/nimf-enum-types.c
test_nimf_anthy_CFLAGS  = \
	$(EXTRA_CFLAGS) \
	-DNIMF_COMPILATION \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	-DSCHEMA_SRCDIR=\"$(abs_srcdir)\" \
	$(NIMF_ANTHY_DEPS_CFLAGS)
test_nimf_anthy_LDADD   = $(NIMF_ANTHY_DEPS_LIBS)

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-anthy.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-anthy.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-anthy.so
	-rmdir -p $(DESTDIR)$(moduledir)

DISTCLEANFILES = Makefile.in
