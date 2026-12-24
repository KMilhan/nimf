SUBDIRS = libnimfx modules bin po data docs

ACLOCAL_AMFLAGS = -I m4

DISTCLEANFILES = \
	Makefile.in \
	po/Makefile.in.in \
	INSTALL \
	aclocal.m4 \
	config.h.in \
	config.h.in~ \
	configure \
	gtk-doc.make

clean-local:
	@debian/rules clean || true
	rm -rf $(STAMP_DIR) $(SOURCE_DIR) debian/tmp config.log config.status

distclean-local:
	rm -rf autom4te.cache build-aux m4

update-gtk-im-cache:
if HAVE_GTK3
	if test "x$(GTK_QUERY_IMMODULES3)" != "xno"; then \
		$(GTK_QUERY_IMMODULES3) --update-cache; \
	fi
endif

update-gtk-icon-cache:
	(cd data/icons; make update-gtk-icon-cache)

ChangeLog:

.PHONY: ChangeLog
