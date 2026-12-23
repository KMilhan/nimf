moduledir = $(libdir)/nimf/modules/services
module_LTLIBRARIES = libnimf-candidate.la

noinst_HEADERS = nimf-candidate-position.h

libnimf_candidate_la_SOURCES = \
	nimf-candidate.c \
	nimf-candidate-position.h \
	$(NULL)

libnimf_candidate_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_CANDIDATE_DEPS_CFLAGS)

libnimf_candidate_la_LDFLAGS = -avoid-version -module $(NIMF_CANDIDATE_DEPS_LIBS)
libnimf_candidate_la_LIBADD  = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-candidate-position test-popup
TESTS = $(check_PROGRAMS)
test_candidate_position_SOURCES = test-candidate-position.c nimf-candidate-position.h
test_candidate_position_CFLAGS  = $(libnimf_candidate_la_CFLAGS)
test_candidate_position_LDADD   = $(top_builddir)/libnimf/libnimf.la $(NIMF_CANDIDATE_DEPS_LIBS)

# Covers the preedit-window module too, because both share one GTK instance.
test_popup_SOURCES = test-popup.c
test_popup_CFLAGS  = \
	$(libnimf_candidate_la_CFLAGS) \
	-DNIMF_COMPILATION \
	-DLIBNIMF_SCHEMA_SRCDIR=\"$(top_srcdir)/libnimf\" \
	-DCANDIDATE_MODULE_PATH=\"$(abs_builddir)/.libs/libnimf-candidate.so\" \
	-DPREEDIT_WINDOW_MODULE_PATH=\"$(abs_builddir)/../preedit-window/.libs/libnimf-preedit-window.so\"
test_popup_LDADD   = $(top_builddir)/libnimf/libnimf.la $(NIMF_CANDIDATE_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-candidate.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-candidate.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-candidate.so
	-rmdir -p $(DESTDIR)$(moduledir)
