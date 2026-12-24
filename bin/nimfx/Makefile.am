bin_PROGRAMS = nimfx

man_MANS = nimfx.1

AM_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-DNIMFX_COMPILATION \
	-DNIMFX_LOCALE_DIR=\"$(localedir)\" \
	-DG_LOG_DOMAIN=\"nimfx\"

nimfx_SOURCES = nimfx.c
nimfx_CFLAGS = \
	$(LIBNIMFX_DEPS_CFLAGS) \
	$(NIMFX_DEPS_CFLAGS) \
	$(AM_CFLAGS)

nimfx_LDFLAGS = $(NIMFX_DEPS_LIBS)
nimfx_LDADD   = $(top_builddir)/libnimfx/libnimfx.la

DISTCLEANFILES = Makefile.in
