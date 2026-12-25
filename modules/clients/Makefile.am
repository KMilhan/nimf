SUBDIRS = gtk

if HAVE_IBUS
SUBDIRS += ibus
endif

if HAVE_QT5
SUBDIRS += qt
else
if HAVE_QT6
SUBDIRS += qt
endif
endif

DISTCLEANFILES = Makefile.in
