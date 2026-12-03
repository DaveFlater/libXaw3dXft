AC_INIT([Examples], [1.0], [dave@flaterco.com])
AC_CONFIG_SRCDIR([Makefile.am])
AC_CONFIG_MACRO_DIR([m4])
AC_CONFIG_HEADERS([config.h])
AM_INIT_AUTOMAKE([foreign dist-xz no-dist-gzip subdir-objects -Wall -Werror])
AC_LANG([C])
AC_PROG_CC
AC_REQUIRE_CPP

AC_ARG_WITH([widgets],
            [AS_HELP_STRING([--with-widgets=xaw|xaw3d|xaw3dxft],
              [select Athena widgets library [default=xaw3dxft]])],
            [widgets=$withval],
            [widgets=xaw3dxft])

AS_CASE("$widgets",
  ["xaw"], [
    PKG_CHECK_MODULES(WIDGETS, [xpm xaw7])
    AC_DEFINE([WIDGETS], [0], [Identify widgets library])
    AS_VAR_SET([INCLUDEPATH], ["X11/Xaw"])
  ],
  ["xaw3d"], [
    PKG_CHECK_MODULES(WIDGETS, [xpm xaw3d])
    AC_DEFINE([WIDGETS], [1], [Identify widgets library])
    AS_VAR_SET([INCLUDEPATH], ["X11/Xaw3d"])
  ],
  ["xaw3dxft"], [
    PKG_CHECK_MODULES(WIDGETS, [xpm xaw3dxft])
    AC_DEFINE([WIDGETS], [2], [Identify widgets library])
    AS_VAR_SET([INCLUDEPATH], ["X11/Xaw3dXft"])
  ],
  AC_MSG_ERROR([Unrecognized --with-widgets choice])
)

AC_SUBST([INCLUDEPATH])
m4_include([configure_files.m4])
AC_OUTPUT
