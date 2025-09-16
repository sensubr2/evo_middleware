@echo off
FOR /F %%G IN ('dir /b *.c') DO (
echo Converting %%G
copy %%G %%G.orig > NUL
ccperl -p -i -e "s/XDEBUG_..._LOG_([0-9])[[:space:]]*\([[:space:]]*([^,]*)?\|?[[:space:]]*XDEBUG_LEVEL_([A-Z_]+)[[:space:]]*\|?[[:space:]]*([^,]*)?/XDEBUG_\3_\1(\2\4/" < %%G.orig  | ccperl -p -i -e "s/XDEBUG_..._TEXT[[:space:]]*\([[:space:]]*([^,]*)?\|?[[:space:]]*XDEBUG_LEVEL_([A-Z_]+)[[:space:]]*\|?[[:space:]]*([^,]*)?, [0-9]+u?/XDEBUG_\2_0(\1\3/" |  ccperl -p -i -e "s/\|[[:space:]]*,/,/" | ccperl -p -i -e "s/(XDEBUG_[A-Z]+_[0-9]+\([[:space:]]*),/\1 0u,/"  > %%G.1.xdebug_api.calls
ccperl -p -i -e "s/XDEBUG_ERR._([0-9]+)[[:space:]]*\(/XDEBUG_ERROR_\1(0u, /" < %%G.1.xdebug_api.calls | ccperl -p -i -e "s/XDEBUG_WARN1_([0-9]+)[[:space:]]*\(/XDEBUG_WARNING_\1(0u, /" | ccperl -p -i -e "s/XDEBUG_WARN2_([0-9]+)[[:space:]]*\(/XDEBUG_CAUTION_\1(0u, /" | ccperl -p -i -e "s/XDEBUG_TRACE1_([0-9]+)[[:space:]]*\(/XDEBUG_LOW_REPORT_\1(0u, /" | ccperl -p -i -e "s/XDEBUG_TRACE._([0-9]+)[[:space:]]*\(/XDEBUG_HIGH_REPORT_\1(0u, /" > %%G.2.xdebug.calls
ccperl -p -i -e "s/XDEBUG_DEFINE_FUNC_INFO[[:space:]]*\([[:space:]]*""([^\""]+)""[[:space:]]*\)[[:space:]]*;?/XDEBUG_DEFINE_FUNC(\1)/" < %%G.2.xdebug.calls > %%G.3.xdebug_func
copy %%G.3.xdebug_func %%G > NUL
)
echo.
echo Done!
echo.
echo Please add a definition in one place in your component of the form XDEBUG_DEFINE_VAR(COMP)
echo Please add a definition to each file of the form XDEBUG_DEFINE_FILE("foo.c", COMP)
echo Please add a call the registeration macro: XDEBUG_REGISTER(COMP,^<enabled^>,XDEBUG_LEVEL,^<VersionString^>,^<UnitTestFunc^>);
echo Please make sure that all functions that used to use the xdebug_api.h functions have XDEBUG_DEFINE_FUNC
echo Enjoy!
