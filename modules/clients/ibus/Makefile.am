libexec_PROGRAMS = nimf-ibus
nimf_ibus_SOURCES = nimf-ibus.c nimf-ibus-preedit.h
nimf_ibus_CPPFLAGS = $(IM_NIMF_IBUS_DEPS_CFLAGS) -I$(top_srcdir)/libnimf -I$(top_builddir)/libnimf
nimf_ibus_LDADD = $(top_builddir)/libnimf/libnimf.la $(IM_NIMF_IBUS_DEPS_LIBS)

check_PROGRAMS = test-ibus-preedit
TESTS = $(check_PROGRAMS)
test_ibus_preedit_SOURCES = test-ibus-preedit.c nimf-ibus-preedit.h
test_ibus_preedit_CFLAGS = $(EXTRA_CFLAGS)
test_ibus_preedit_CPPFLAGS = $(IM_NIMF_IBUS_DEPS_CFLAGS) -I$(top_srcdir)/libnimf -I$(top_builddir)/libnimf
test_ibus_preedit_LDADD = $(top_builddir)/libnimf/libnimf.la $(IM_NIMF_IBUS_DEPS_LIBS)

componentdir = $(datadir)/ibus/component
nodist_component_DATA = nimf.xml
EXTRA_DIST = nimf.xml.in
CLEANFILES = nimf.xml

nimf.xml: $(srcdir)/nimf.xml.in Makefile
	$(AM_V_GEN)sed 's|@NIMF_IBUS_EXEC@|$(libexecdir)/nimf-ibus|g' $< > $@
