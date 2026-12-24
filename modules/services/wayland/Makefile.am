moduledir = $(libdir)/nimfx/modules/services
module_LTLIBRARIES = libnimfx-wayland.la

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

noinst_HEADERS = nimfx-wayland-helpers.h

libnimfx_wayland_la_SOURCES = \
	nimfx-wayland.c \
	nimfx-wayland-helpers.h \
	nimfx-wayland-ic.c \
	nimfx-wayland-ic.h \
	input-method-unstable-v1-client-protocol.h \
	input-method-unstable-v1-protocol.c \
	text-input-unstable-v1-client-protocol.h \
	input-method-unstable-v2-client-protocol.h \
	input-method-unstable-v2-protocol.c \
	virtual-keyboard-unstable-v1-client-protocol.h \
	virtual-keyboard-unstable-v1-protocol.c \
	$(NULL)

libnimfx_wayland_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_WAYLAND_DEPS_CFLAGS)

libnimfx_wayland_la_LDFLAGS = -avoid-version -module $(NIMFX_WAYLAND_DEPS_LIBS)
libnimfx_wayland_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS = test-wayland-ic
TESTS = $(check_PROGRAMS)
test_wayland_ic_SOURCES = \
	test-wayland-ic.c \
	nimfx-wayland-helpers.h \
	$(NULL)
test_wayland_ic_CFLAGS = $(libnimfx_wayland_la_CFLAGS) -DNIMFX_COMPILATION
test_wayland_ic_LDADD  = $(top_builddir)/libnimfx/libnimfx.la $(NIMFX_WAYLAND_DEPS_LIBS)

if HAVE_WAYLAND_SERVER
test_wayland_ic_SOURCES += \
	input-method-unstable-v1-protocol.c \
	input-method-unstable-v2-protocol.c \
	virtual-keyboard-unstable-v1-protocol.c
test_wayland_ic_CFLAGS += \
	$(NIMFX_WAYLAND_TEST_DEPS_CFLAGS) \
	-DHAVE_WAYLAND_SERVER_TESTS \
	-DLIBNIMFX_SCHEMA_SRCDIR=\"$(top_srcdir)/libnimfx\" \
	-DNIMFX_WAYLAND_MODULE_PATH=\"$(abs_builddir)/.libs/libnimfx-wayland.so\"
test_wayland_ic_LDADD += $(NIMFX_WAYLAND_TEST_DEPS_LIBS)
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
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-wayland.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-wayland.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-wayland.so
	-rmdir -p $(DESTDIR)$(moduledir)

CLEANFILES = $(BUILT_SOURCES)

DISTCLEANFILES = Makefile.in
