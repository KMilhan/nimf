DOC_MODULE = nimfx

DOC_MAIN_SGML_FILE = $(DOC_MODULE)-docs.xml

DOC_SOURCE_DIR = \
	$(top_srcdir)/libnimfx \
	$(top_srcdir)/bin

MKDB_OPTIONS = --xml-mode --output-format=xml --name-space=nimfx

SCAN_OPTIONS = --rebuild-types

HFILE_GLOB = \
	$(top_srcdir)/libnimfx/*.h \
	$(top_builddir)/libnimfx/*.h

CFILE_GLOB = \
	$(top_srcdir)/libnimfx/*.c \
	$(top_srcdir)/bin/nimfx/nimfx.c \
	$(top_srcdir)/bin/nimfx-settings/nimfx-settings.c

IGNORE_HFILES = \
	nimfx-enum-types-private.h \
	nimfx-marshalers-private.h \
	nimfx-message-enum-types-private.h \
	nimfx-message-private.h \
	nimfx-module-private.h \
	nimfx-profile-private.h \
	nimfx-server-private.h \
	nimfx-utils-private.h \
	nimfx-xkb-private.h

GTKDOC_LIBS = $(top_builddir)/libnimfx/libnimfx.la

include $(top_srcdir)/gtk-doc.make

EXTRA_DIST += memory-safety.md

DISTCLEANFILES = Makefile.in
