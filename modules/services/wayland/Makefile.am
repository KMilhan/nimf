moduledir = $(libdir)/nimf/modules/services
module_LTLIBRARIES = libnimf-wayland.la

WAYLAND_PROTOCOLS_DIR = `pkg-config --variable=pkgdatadir wayland-protocols`
WAYLAND_IM_V1_XML_PATH = $(WAYLAND_PROTOCOLS_DIR)/unstable/input-method/input-method-unstable-v1.xml
# Only the preedit style enum is used from text-input v1.
WAYLAND_TI_V1_XML_PATH = $(WAYLAND_PROTOCOLS_DIR)/unstable/text-input/text-input-unstable-v1.xml
WAYLAND_IM_V2_XML_PATH = $(srcdir)/protocols/input-method-unstable-v2.xml
WAYLAND_VK_V1_XML_PATH = $(srcdir)/protocols/virtual-keyboard-unstable-v1.xml

EXTRA_DIST = \
	protocols/input-method-unstable-v2.xml \
	protocols/virtual-keyboard-unstable-v1.xml

BUILT_SOURCES = \
	input-method-unstable-v1-client-protocol.h \
	input-method-unstable-v1-protocol.c \
	text-input-unstable-v1-client-protocol.h \
	input-method-unstable-v2-client-protocol.h \
	input-method-unstable-v2-protocol.c \
	virtual-keyboard-unstable-v1-client-protocol.h \
	virtual-keyboard-unstable-v1-protocol.c \
	$(NULL)

if HAVE_WAYLAND_SERVER
BUILT_SOURCES += \
	input-method-unstable-v1-server-protocol.h \
	input-method-unstable-v2-server-protocol.h \
	virtual-keyboard-unstable-v1-server-protocol.h
endif

noinst_HEADERS = nimf-wayland-helpers.h

libnimf_wayland_la_SOURCES = \
	nimf-wayland.c \
	nimf-wayland-helpers.h \
	nimf-wayland-ic.c \
	nimf-wayland-ic.h \
	input-method-unstable-v1-client-protocol.h \
	input-method-unstable-v1-protocol.c \
	text-input-unstable-v1-client-protocol.h \
	input-method-unstable-v2-client-protocol.h \
	input-method-unstable-v2-protocol.c \
	virtual-keyboard-unstable-v1-client-protocol.h \
	virtual-keyboard-unstable-v1-protocol.c \
	$(NULL)

libnimf_wayland_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DG_LOG_DOMAIN=\"nimf\" \
	$(NIMF_WAYLAND_DEPS_CFLAGS)

libnimf_wayland_la_LDFLAGS = -avoid-version -module $(NIMF_WAYLAND_DEPS_LIBS)
libnimf_wayland_la_LIBADD  = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS = test-wayland-ic
TESTS = $(check_PROGRAMS)
test_wayland_ic_SOURCES = \
	test-wayland-ic.c \
	nimf-wayland-helpers.h \
	$(NULL)
test_wayland_ic_CFLAGS = $(libnimf_wayland_la_CFLAGS) -DNIMF_COMPILATION
test_wayland_ic_LDADD  = $(top_builddir)/libnimf/libnimf.la $(NIMF_WAYLAND_DEPS_LIBS)

if HAVE_WAYLAND_SERVER
test_wayland_ic_SOURCES += \
	input-method-unstable-v1-protocol.c \
	input-method-unstable-v2-protocol.c \
	virtual-keyboard-unstable-v1-protocol.c
test_wayland_ic_CFLAGS += \
	$(NIMF_WAYLAND_TEST_DEPS_CFLAGS) \
	-DHAVE_WAYLAND_SERVER_TESTS \
	-DLIBNIMF_SCHEMA_SRCDIR=\"$(top_srcdir)/libnimf\" \
	-DNIMF_WAYLAND_MODULE_PATH=\"$(abs_builddir)/.libs/libnimf-wayland.so\"
test_wayland_ic_LDADD += $(NIMF_WAYLAND_TEST_DEPS_LIBS)
endif

input-method-unstable-v1-client-protocol.h:
	$(AM_V_GEN) $(WAYLAND_SCANNER) client-header < $(WAYLAND_IM_V1_XML_PATH) > $@

input-method-unstable-v1-server-protocol.h:
	$(AM_V_GEN) $(WAYLAND_SCANNER) server-header < $(WAYLAND_IM_V1_XML_PATH) > $@

input-method-unstable-v1-protocol.c:
	$(AM_V_GEN) $(WAYLAND_SCANNER) private-code < $(WAYLAND_IM_V1_XML_PATH) > $@

text-input-unstable-v1-client-protocol.h:
	$(AM_V_GEN) $(WAYLAND_SCANNER) client-header < $(WAYLAND_TI_V1_XML_PATH) > $@

input-method-unstable-v2-client-protocol.h: $(WAYLAND_IM_V2_XML_PATH)
	$(AM_V_GEN) $(WAYLAND_SCANNER) client-header < $(WAYLAND_IM_V2_XML_PATH) > $@

input-method-unstable-v2-server-protocol.h: $(WAYLAND_IM_V2_XML_PATH)
	$(AM_V_GEN) $(WAYLAND_SCANNER) server-header < $(WAYLAND_IM_V2_XML_PATH) > $@

input-method-unstable-v2-protocol.c: $(WAYLAND_IM_V2_XML_PATH)
	$(AM_V_GEN) $(WAYLAND_SCANNER) private-code < $(WAYLAND_IM_V2_XML_PATH) > $@

virtual-keyboard-unstable-v1-client-protocol.h: $(WAYLAND_VK_V1_XML_PATH)
	$(AM_V_GEN) $(WAYLAND_SCANNER) client-header < $(WAYLAND_VK_V1_XML_PATH) > $@

virtual-keyboard-unstable-v1-server-protocol.h: $(WAYLAND_VK_V1_XML_PATH)
	$(AM_V_GEN) $(WAYLAND_SCANNER) server-header < $(WAYLAND_VK_V1_XML_PATH) > $@

virtual-keyboard-unstable-v1-protocol.c: $(WAYLAND_VK_V1_XML_PATH)
	$(AM_V_GEN) $(WAYLAND_SCANNER) private-code < $(WAYLAND_VK_V1_XML_PATH) > $@

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimf-wayland.so
	rm    -f $(DESTDIR)$(moduledir)/libnimf-wayland.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimf-wayland.so
	-rmdir -p $(DESTDIR)$(moduledir)

CLEANFILES = $(BUILT_SOURCES)

DISTCLEANFILES = Makefile.in
