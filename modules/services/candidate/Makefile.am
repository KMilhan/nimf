moduledir = $(libdir)/nimfx/modules/services
module_LTLIBRARIES = libnimfx-candidate.la

noinst_HEADERS = nimfx-candidate-position.h

libnimfx_candidate_la_SOURCES = \
	nimfx-candidate.c \
	nimfx-candidate-position.h \
	$(NULL)

libnimfx_candidate_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_CANDIDATE_DEPS_CFLAGS)

libnimfx_candidate_la_LDFLAGS = -avoid-version -module $(NIMFX_CANDIDATE_DEPS_LIBS)
libnimfx_candidate_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-candidate-position test-popup
TESTS = $(check_PROGRAMS)
test_candidate_position_SOURCES = test-candidate-position.c nimfx-candidate-position.h
test_candidate_position_CFLAGS  = $(libnimfx_candidate_la_CFLAGS)
test_candidate_position_LDADD   = $(top_builddir)/libnimfx/libnimfx.la $(NIMFX_CANDIDATE_DEPS_LIBS)

# Covers the preedit-window module too, because both share one GTK instance.
test_popup_SOURCES = test-popup.c
test_popup_CFLAGS  = \
	$(libnimfx_candidate_la_CFLAGS) \
	-DNIMFX_COMPILATION \
	-DLIBNIMFX_SCHEMA_SRCDIR=\"$(top_srcdir)/libnimfx\" \
	-DCANDIDATE_MODULE_PATH=\"$(abs_builddir)/.libs/libnimfx-candidate.so\" \
	-DPREEDIT_WINDOW_MODULE_PATH=\"$(abs_builddir)/../preedit-window/.libs/libnimfx-preedit-window.so\"
test_popup_LDADD   = $(top_builddir)/libnimfx/libnimfx.la $(NIMFX_CANDIDATE_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-candidate.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-candidate.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-candidate.so
	-rmdir -p $(DESTDIR)$(moduledir)
