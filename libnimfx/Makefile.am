lib_LTLIBRARIES = libnimfx.la

BUILT_SOURCES = \
	nimfx-enum-types.c \
	nimfx-enum-types-private.h \
	nimfx-marshalers.c \
	nimfx-marshalers-private.h \
	nimfx-message-enum-types-private.h \
	nimfx-message-enum-types.c \
	$(NULL)

libnimfx_la_SOURCES = \
	nimfx.h \
	nimfx-candidatable.c \
	nimfx-candidatable.h \
	nimfx-engine.c \
	nimfx-engine.h \
	nimfx-events.c \
	nimfx-events.h \
	nimfx-im.c \
	nimfx-im.h \
	nimfx-key-syms.h \
	nimfx-message.c \
	nimfx-message-private.h \
	nimfx-module.c \
	nimfx-module-private.h \
	nimfx-preeditable.c \
	nimfx-preeditable.h \
	nimfx-profile.c \
	nimfx-profile-private.h \
	nimfx-server.c \
	nimfx-server.h \
	nimfx-server-private.h \
	nimfx-service.c \
	nimfx-service.h \
	nimfx-service-ic.c \
	nimfx-service-ic.h \
	nimfx-service-ic-private.h \
	nimfx-types.c \
	nimfx-types.h \
	nimfx-utils.c \
	nimfx-utils.h \
	nimfx-utils-private.h \
	nimfx-xkb-private.h \
	$(BUILT_SOURCES) \
	$(NULL)

libnimfx_la_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-DNIMFX_COMPILATION \
	-DG_LOG_DOMAIN=\"nimfx\" \
	-DNIMFX_MODULE_DIR=\"$(libdir)/nimfx/modules\" \
	-DNIMFX_SERVICE_MODULE_DIR=\"$(libdir)/nimfx/modules/services\" \
	$(LIBNIMFX_DEPS_CFLAGS)

libnimfx_la_LDFLAGS = -version-info $(LIBNIMFX_LT_VERSION) $(LIBNIMFX_DEPS_LIBS)

nimfxincludedir = $(includedir)/nimfx
nimfxinclude_HEADERS = \
	nimfx.h \
	nimfx-candidatable.h \
	nimfx-engine.h \
	nimfx-events.h \
	nimfx-im.h \
	nimfx-key-syms.h \
	nimfx-preeditable.h \
	nimfx-server.h \
	nimfx-service.h \
	nimfx-service-ic.h \
	nimfx-types.h \
	nimfx-utils.h \
	$(NULL)

nimfx-marshalers-private.h: nimfx-marshalers.list
	$(AM_V_GEN) glib-genmarshal --prefix=nimfx_cclosure_marshal \
	                            --header nimfx-marshalers.list \
	                            > nimfx-marshalers-private.h

nimfx-marshalers.c: nimfx-marshalers.list
	$(AM_V_GEN) glib-genmarshal --prefix=nimfx_cclosure_marshal \
	                            --body nimfx-marshalers.list \
	                            > nimfx-marshalers.c

nimfx-enum-types-private.h: nimfx-key-syms.h \
	                          nimfx-types.h \
	                          nimfx-enum-types-private.h.template
	$(AM_V_GEN) glib-mkenums --identifier-prefix Nimfx \
	                         --template nimfx-enum-types-private.h.template \
	                           nimfx-key-syms.h nimfx-types.h \
	                         > nimfx-enum-types-private.h

nimfx-enum-types.c: nimfx-key-syms.h \
	                  nimfx-types.h \
	                  nimfx-enum-types.c.template
	$(AM_V_GEN) glib-mkenums --identifier-prefix Nimfx \
	                         --template nimfx-enum-types.c.template \
	                           nimfx-key-syms.h nimfx-types.h \
	                         > nimfx-enum-types.c

nimfx-message-enum-types-private.h: \
	nimfx-message-private.h \
	nimfx-message-enum-types-private.h.template
	$(AM_V_GEN) glib-mkenums \
		--identifier-prefix Nimfx \
		--template nimfx-message-enum-types-private.h.template \
		nimfx-message-private.h > nimfx-message-enum-types-private.h

nimfx-message-enum-types.c: nimfx-message.c nimfx-enum-types.c.template
	$(AM_V_GEN) glib-mkenums \
		--identifier-prefix Nimfx \
		--template nimfx-message-enum-types.c.template \
		nimfx-message-private.h > nimfx-message-enum-types.c

pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = nimfx.pc

gsettings_SCHEMAS = org.nimfx.gschema.xml
@GSETTINGS_RULES@

EXTRA_DIST = nimfx.pc.in

check_PROGRAMS = test-memory test-im test-engine
TESTS = $(check_PROGRAMS)
test_memory_SOURCES = test-memory.c
test_memory_CFLAGS = $(libnimfx_la_CFLAGS) -I$(top_builddir)/libnimfx
test_memory_LDADD = libnimfx.la $(LIBNIMFX_DEPS_LIBS)
test_im_SOURCES = test-im.c
test_im_CFLAGS = $(libnimfx_la_CFLAGS) -I$(top_builddir)/libnimfx
test_im_LDADD = libnimfx.la $(LIBNIMFX_DEPS_LIBS)
test_engine_SOURCES = test-engine.c
test_engine_CFLAGS = $(libnimfx_la_CFLAGS) -I$(top_builddir)/libnimfx
test_engine_LDADD = libnimfx.la $(LIBNIMFX_DEPS_LIBS)

install-data-hook:
	rm -f $(DESTDIR)$(libdir)/libnimfx.la

uninstall-hook:
	-rm    -f $(DESTDIR)$(libdir)/libnimfx.so*
	-rmdir -p $(DESTDIR)$(libdir)/nimfx
	-rmdir -p $(DESTDIR)$(nimfxincludedir)

CLEANFILES = $(BUILT_SOURCES)

DISTCLEANFILES = Makefile.in
