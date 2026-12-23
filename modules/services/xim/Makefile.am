moduledir = $(libdir)/nimf/modules/services
module_LTLIBRARIES = libnimf-xim.la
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
	-I$(top_srcdir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_XIM_DEPS_CFLAGS)

noinst_HEADERS = nimf-xim-feedback.h

libnimf_xim_la_SOURCES = \
	nimf-xim.c \
	nimf-xim.h \
	nimf-xim-feedback.h \
	nimf-xim-ic.c \
	nimf-xim-ic.h \
	$(NULL)

libnimf_xim_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_XIM_DEPS_CFLAGS)

libnimf_xim_la_LDFLAGS = -avoid-version -module $(NIMF_XIM_DEPS_LIBS)
libnimf_xim_la_LIBADD  = libimdkit.la $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-xim-feedback test-xim-imdkit
TESTS = $(check_PROGRAMS)
test_xim_feedback_SOURCES = test-xim-feedback.c nimf-xim-feedback.h
test_xim_feedback_CFLAGS  = $(libnimf_xim_la_CFLAGS)
test_xim_feedback_LDADD   = $(top_builddir)/libnimf/libnimf.la $(NIMF_XIM_DEPS_LIBS)

test_xim_imdkit_SOURCES = \
	test-xim-imdkit.c \
	IMdkit/FrameMgr.c \
	IMdkit/i18nIMProto.c \
	IMdkit/i18nAttr.c \
	$(NULL)
test_xim_imdkit_CFLAGS  = $(libimdkit_la_CFLAGS) -I$(top_builddir)/libnimf -I$(srcdir)
test_xim_imdkit_LDADD   = $(top_builddir)/libnimf/libnimf.la $(NIMF_XIM_DEPS_LIBS)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-xim.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-xim.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-xim.so
	-rmdir -p $(DESTDIR)$(moduledir)
