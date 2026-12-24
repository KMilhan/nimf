libexec_PROGRAMS = nimfx-ibus
nimfx_ibus_SOURCES = nimfx-ibus.c nimfx-ibus-preedit.h
nimfx_ibus_CPPFLAGS = $(IM_NIMFX_IBUS_DEPS_CFLAGS) -I$(top_srcdir)/libnimfx -I$(top_builddir)/libnimfx
nimfx_ibus_LDADD = $(top_builddir)/libnimfx/libnimfx.la $(IM_NIMFX_IBUS_DEPS_LIBS)

check_PROGRAMS = test-ibus-preedit
TESTS = $(check_PROGRAMS)
test_ibus_preedit_SOURCES = test-ibus-preedit.c nimfx-ibus-preedit.h
test_ibus_preedit_CFLAGS = $(EXTRA_CFLAGS)
test_ibus_preedit_CPPFLAGS = $(IM_NIMFX_IBUS_DEPS_CFLAGS) -I$(top_srcdir)/libnimfx -I$(top_builddir)/libnimfx
test_ibus_preedit_LDADD = $(top_builddir)/libnimfx/libnimfx.la $(IM_NIMFX_IBUS_DEPS_LIBS)

componentdir = $(datadir)/ibus/component
nodist_component_DATA = nimfx.xml
EXTRA_DIST = nimfx.xml.in
CLEANFILES = nimfx.xml

nimfx.xml: $(srcdir)/nimfx.xml.in Makefile
	$(AM_V_GEN)sed 's|@NIMFX_IBUS_EXEC@|$(libexecdir)/nimfx-ibus|g' $< > $@
