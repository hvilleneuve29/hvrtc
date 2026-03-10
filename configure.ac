# configure.ac -- Process this file with autoconf to produce configure

dnl Initialization stuff.
AC_INIT([hvrtc],[2.0.0],[hugo@hugovil.com],[hvrtc],[http://www.hugovil.com/hvrtc/])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_MACRO_DIR([m4])
AC_CONFIG_SRCDIR(src/options.c)
AC_CONFIG_HEADERS(config.h:config-h.in)

dnl -Wno-extra-portability:
dnl   To get rid of message:
dnl     linking libraries using a non-POSIX archiver requires 'AM_PROG_AR'...
dnl -Wall:
dnl   Ask automake to turn on all warnings (not a gcc flag)
AM_INIT_AUTOMAKE([no-define gnits dist-bzip2 color-tests
                  -Wall -Wno-extra-portability])
AM_SILENT_RULES([yes])

dnl Testing the C compiler.
AC_LANG([C])

dnl Testing for libtool support.
LT_INIT

dnl Checking for typedefs, structures, and compiler characteristics.
AC_C_CONST
AC_TYPE_PID_T
AC_TYPE_SIZE_T

dnl Basic warning CFLAGS values
WARNINGCFLAGS="-Wall -Wextra -Wformat -Wformat-security"

AC_SUBST(WARNINGCFLAGS)
AC_SUBST(ac_aux_dir)

dnl Creating output file(s)
AC_CONFIG_FILES([Makefile
    src/Makefile
    doc/Makefile])

AC_OUTPUT
