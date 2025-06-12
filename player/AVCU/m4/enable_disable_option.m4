
AC_DEFUN([M4_ENABLE_DISABLE_OPTION],
[
AC_ARG_ENABLE([$1],
[  --enable-[$1]    Turn on [$1]],
[case "${enableval}" in
  yes) [$1]=true ;;
  no)  [$1]=false ;;
  *) AC_MSG_ERROR(bad value ${enableval} for --enable-[$1]) ;;
esac],[[$1]=false])
AM_CONDITIONAL([$2], test x$[$1] = xtrue)
if test x$[$1] = xtrue; then
	AC_SUBST(CPPFLAGS, "$CPPFLAGS -D[$2]")
else
	AC_SUBST(CPPFLAGS, "$CPPFLAGS -D[$3]")
fi
]
)
