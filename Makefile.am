## Makefile.am -- Process this file with automake to produce Makefile.in

SUBDIRS = \
    src \
    doc

## We want these in the dist tarball
EXTRA_DIST = yocto

ACLOCAL_AMFLAGS = -I m4

LIBTOOL_MACROS = \
    m4/libtool.m4 \
    m4/ltoptions.m4 \
    m4/ltsugar.m4 \
    m4/ltversion.m4 \
    m4/lt~obsolete.m4

CLEANFILES = *~

DISTCLEANFILES = .deps/*.P

MAINTAINERCLEANFILES = \
    Makefile.in \
    aclocal.m4 \
    configure \
    config-h.in \
    stamp-h.in \
    $(ac_aux_dir)/depcomp \
    $(ac_aux_dir)/install-sh \
    $(ac_aux_dir)/missing \
    $(ac_aux_dir)/mkinstalldirs \
    $(ac_aux_dir)/config.guess \
    $(ac_aux_dir)/config.sub \
    $(ac_aux_dir)/ltmain.sh \
    $(ac_aux_dir)/compile \
    $(ac_aux_dir)/test-driver \
    $(ac_aux_dir)/ar-lib \
    $(ac_aux_dir)/ylwrap \
    $(LIBTOOL_MACROS)
