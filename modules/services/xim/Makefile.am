moduledir = $(libdir)/nimfx/modules/services
module_LTLIBRARIES = libnimfx-xim.la
noinst_LTLIBRARIES = libimdkit.la

IMdkit_SOURCES = \
	IMdkit/FrameMgr.h \
	IMdkit/Xi18n.h \
	IMdkit/XimFunc.h \
	IMdkit/XimProto.h \
	IMdkit/FrameMgr.c \
	IMdkit/i18nAttr.c \
	IMdkit/i18nClbk.c \
	IMdkit/i18nIc.c \
	IMdkit/i18nIMProto.c \
	IMdkit/i18nMethod.c \
	IMdkit/i18nMethod.h \
	IMdkit/i18nOffsetCache.c \
	IMdkit/i18nPtHdr.c \
	IMdkit/i18nUtil.c \
	IMdkit/i18nX.c \
	IMdkit/i18nX.h \
	$(NULL)

# Xi18n is vendored X.Org code, so keep it unpatched and relax our own
# warning flags for this convenience library only.
libimdkit_la_SOURCES = $(IMdkit_SOURCES)
libimdkit_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-Wno-sign-compare \
	-Wno-unused-parameter \
	-I$(top_srcdir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_XIM_DEPS_CFLAGS)

noinst_HEADERS = nimfx-xim-feedback.h

libnimfx_xim_la_SOURCES = \
	nimfx-xim.c \
	nimfx-xim.h \
	nimfx-xim-feedback.h \
	nimfx-xim-ic.c \
	nimfx-xim-ic.h \
	$(NULL)

libnimfx_xim_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_XIM_DEPS_CFLAGS)

libnimfx_xim_la_LDFLAGS = -avoid-version -module $(NIMFX_XIM_DEPS_LIBS)
libnimfx_xim_la_LIBADD  = libimdkit.la $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-xim-feedback test-xim-imdkit
TESTS = $(check_PROGRAMS)
test_xim_feedback_SOURCES = test-xim-feedback.c nimfx-xim-feedback.h
test_xim_feedback_CFLAGS  = $(libnimfx_xim_la_CFLAGS)
test_xim_feedback_LDADD   = $(top_builddir)/libnimfx/libnimfx.la $(NIMFX_XIM_DEPS_LIBS)

test_xim_imdkit_SOURCES = \
	test-xim-imdkit.c \
	IMdkit/FrameMgr.c \
	IMdkit/i18nIMProto.c \
	IMdkit/i18nAttr.c \
	$(NULL)
test_xim_imdkit_CFLAGS  = $(libimdkit_la_CFLAGS) -I$(top_builddir)/libnimfx -I$(srcdir)
test_xim_imdkit_LDADD   = $(top_builddir)/libnimfx/libnimfx.la $(NIMFX_XIM_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-xim.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-xim.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-xim.so
	-rmdir -p $(DESTDIR)$(moduledir)
