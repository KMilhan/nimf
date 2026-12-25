gsettings_SCHEMAS = org.nimfx.clients.gtk.gschema.xml
@GSETTINGS_RULES@

AM_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-I$(top_builddir)/libnimfx \
	-DNIMFX_LOCALE_DIR=\"$(localedir)\" \
	-DG_LOG_DOMAIN=\"nimfx\"

noinst_HEADERS = nimfx-gtk-preedit.h nimfx-gtk-terminal.h

check_PROGRAMS = test-gtk-terminal
test_gtk_terminal_SOURCES = test-gtk-terminal.c nimfx-gtk-terminal.h
test_gtk_terminal_CFLAGS  = $(LIBNIMFX_DEPS_CFLAGS) $(AM_CFLAGS)
test_gtk_terminal_LDADD   = $(LIBNIMFX_DEPS_LIBS)
TESTS = $(check_PROGRAMS)

# for gtk3

if HAVE_GTK3
gtk3_im_moduledir = $(GTK3_LIBDIR)/gtk-3.0/$(GTK3_BINARY_VERSION)/immodules
gtk3_im_module_LTLIBRARIES = im-nimfx-gtk3.la

im_nimfx_gtk3_la_SOURCES  = im-nimfx.c
im_nimfx_gtk3_la_CFLAGS   = $(IM_NIMFX_GTK3_DEPS_CFLAGS) $(AM_CFLAGS)
im_nimfx_gtk3_la_LDFLAGS  = $(IM_NIMFX_GTK3_DEPS_LIBS) -avoid-version -module
im_nimfx_gtk3_la_LIBADD   = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS += test-gtk-preedit
test_gtk_preedit_SOURCES = test-gtk-preedit.c nimfx-gtk-preedit.h
test_gtk_preedit_CFLAGS  = $(IM_NIMFX_GTK3_DEPS_CFLAGS) $(AM_CFLAGS)
test_gtk_preedit_LDADD   = $(top_builddir)/libnimfx/libnimfx.la $(IM_NIMFX_GTK3_DEPS_LIBS)
endif

# for gtk4

if HAVE_GTK4
gtk4_im_moduledir = $(GTK4_LIBDIR)/gtk-4.0/$(GTK4_BINARY_VERSION)/immodules
gtk4_im_module_LTLIBRARIES = libim-nimfx-gtk4.la

libim_nimfx_gtk4_la_SOURCES  = im-nimfx-gtk4.c
libim_nimfx_gtk4_la_CFLAGS   = $(IM_NIMFX_GTK4_DEPS_CFLAGS) $(IM_NIMFX_GTK4_X11_DEPS_CFLAGS) $(AM_CFLAGS)
libim_nimfx_gtk4_la_LDFLAGS  = $(IM_NIMFX_GTK4_DEPS_LIBS) $(IM_NIMFX_GTK4_X11_DEPS_LIBS) -avoid-version -module
libim_nimfx_gtk4_la_LIBADD   = $(top_builddir)/libnimfx/libnimfx.la

check_PROGRAMS += test-gtk4-im
test_gtk4_im_SOURCES = test-gtk4-im.c nimfx-gtk-preedit.h
test_gtk4_im_CFLAGS  = $(IM_NIMFX_GTK4_DEPS_CFLAGS) $(IM_NIMFX_GTK4_X11_DEPS_CFLAGS) $(AM_CFLAGS)
test_gtk4_im_LDADD   = $(top_builddir)/libnimfx/libnimfx.la $(IM_NIMFX_GTK4_DEPS_LIBS) $(IM_NIMFX_GTK4_X11_DEPS_LIBS)
endif

DISTCLEANFILES = Makefile.in

install-data-hook:
if HAVE_GTK3
	chmod -x $(DESTDIR)$(gtk3_im_moduledir)/im-nimfx-gtk3.so
	rm -f $(DESTDIR)$(gtk3_im_moduledir)/im-nimfx-gtk3.la
endif
if HAVE_GTK4
	chmod -x $(DESTDIR)$(gtk4_im_moduledir)/libim-nimfx-gtk4.so
	rm -f $(DESTDIR)$(gtk4_im_moduledir)/libim-nimfx-gtk4.la
endif

uninstall-hook:
if HAVE_GTK3
	rm -f $(DESTDIR)$(gtk3_im_moduledir)/im-nimfx-gtk3.so
	if test -z "$(DESTDIR)" && test "x$(GTK_QUERY_IMMODULES3)" != "xno"; then \
		$(GTK_QUERY_IMMODULES3) --update-cache; \
	fi
endif
if HAVE_GTK4
	rm -f $(DESTDIR)$(gtk4_im_moduledir)/libim-nimfx-gtk4.so
endif
