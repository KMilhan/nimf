gsettings_SCHEMAS = org.nimf.clients.gtk.gschema.xml
@GSETTINGS_RULES@

AM_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimf \
	-I$(top_builddir)/libnimf \
	-DNIMF_LOCALE_DIR=\"$(localedir)\" \
	-DG_LOG_DOMAIN=\"nimf\"

noinst_HEADERS = nimf-gtk-preedit.h

check_PROGRAMS =
TESTS = $(check_PROGRAMS)

# for gtk3

if HAVE_GTK3
gtk3_im_moduledir = $(GTK3_LIBDIR)/gtk-3.0/$(GTK3_BINARY_VERSION)/immodules
gtk3_im_module_LTLIBRARIES = im-nimf-gtk3.la

im_nimf_gtk3_la_SOURCES  = im-nimf.c
im_nimf_gtk3_la_CFLAGS   = $(IM_NIMF_GTK3_DEPS_CFLAGS) $(AM_CFLAGS)
im_nimf_gtk3_la_LDFLAGS  = $(IM_NIMF_GTK3_DEPS_LIBS) -avoid-version -module
im_nimf_gtk3_la_LIBADD   = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS += test-gtk-preedit
test_gtk_preedit_SOURCES = test-gtk-preedit.c nimf-gtk-preedit.h
test_gtk_preedit_CFLAGS  = $(IM_NIMF_GTK3_DEPS_CFLAGS) $(AM_CFLAGS)
test_gtk_preedit_LDADD   = $(top_builddir)/libnimf/libnimf.la $(IM_NIMF_GTK3_DEPS_LIBS)
endif

# for gtk4

if HAVE_GTK4
gtk4_im_moduledir = $(GTK4_LIBDIR)/gtk-4.0/$(GTK4_BINARY_VERSION)/immodules
gtk4_im_module_LTLIBRARIES = libim-nimf-gtk4.la

libim_nimf_gtk4_la_SOURCES  = im-nimf-gtk4.c
libim_nimf_gtk4_la_CFLAGS   = $(IM_NIMF_GTK4_DEPS_CFLAGS) $(IM_NIMF_GTK4_X11_DEPS_CFLAGS) $(AM_CFLAGS)
libim_nimf_gtk4_la_LDFLAGS  = $(IM_NIMF_GTK4_DEPS_LIBS) $(IM_NIMF_GTK4_X11_DEPS_LIBS) -avoid-version -module
libim_nimf_gtk4_la_LIBADD   = $(top_builddir)/libnimf/libnimf.la

check_PROGRAMS += test-gtk4-im
test_gtk4_im_SOURCES = test-gtk4-im.c nimf-gtk-preedit.h
test_gtk4_im_CFLAGS  = $(IM_NIMF_GTK4_DEPS_CFLAGS) $(IM_NIMF_GTK4_X11_DEPS_CFLAGS) $(AM_CFLAGS)
test_gtk4_im_LDADD   = $(top_builddir)/libnimf/libnimf.la $(IM_NIMF_GTK4_DEPS_LIBS) $(IM_NIMF_GTK4_X11_DEPS_LIBS)
endif

DISTCLEANFILES = Makefile.in

install-data-hook:
if HAVE_GTK3
	chmod -x $(DESTDIR)$(gtk3_im_moduledir)/im-nimf-gtk3.so
	rm -f $(DESTDIR)$(gtk3_im_moduledir)/im-nimf-gtk3.la
endif
if HAVE_GTK4
	chmod -x $(DESTDIR)$(gtk4_im_moduledir)/libim-nimf-gtk4.so
	rm -f $(DESTDIR)$(gtk4_im_moduledir)/libim-nimf-gtk4.la
endif

uninstall-hook:
if HAVE_GTK3
	rm -f $(DESTDIR)$(gtk3_im_moduledir)/im-nimf-gtk3.so
	if test -z "$(DESTDIR)" && test "x$(GTK_QUERY_IMMODULES3)" != "xno"; then \
		$(GTK_QUERY_IMMODULES3) --update-cache; \
	fi
endif
if HAVE_GTK4
	rm -f $(DESTDIR)$(gtk4_im_moduledir)/libim-nimf-gtk4.so
endif
