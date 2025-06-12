AC_PREREQ([2.67])

AC_INIT([ml_avcu],[0:1],[raytaylo@cisco.com])

AC_PROG_CC
AC_PROG_CXX
AC_PROG_LIBTOOL
AM_INIT_AUTOMAKE([foreign])

AC_CONFIG_MACRO_DIR([m4])

AC_CHECK_LIB(c, malloc)

PKG_CHECK_EXISTS([cisco_m4_macros])

AC_ARG_ENABLE(api_only,
[  --enable-api_only    Only install API],
[case "${enableval}" in
  yes) api_only=true ;;
  no)  api_only=false ;;
  *) AC_MSG_ERROR(bad value ${enableval} for --enable-api_only) ;;
esac],[api_only=false])
AM_CONDITIONAL(API_ONLY, test x$api_only = xtrue)

AC_ARG_ENABLE(buildtype,
[  --enable-buildtype=<release|release_dbg|debuf>    specify buildtype],
[case "${enableval}" in
  release) buildtype=release;;
  release_dbg)  buildtype=release_dbg;;
  debug)  buildtype=debug;;
  *) AC_MSG_ERROR(bad value ${enableval} for --enable-buildtype should be release, release_dbg or debug) ;;
esac],[buildtype=release_dbg])
AM_CONDITIONAL(RELEASE, test x$buildtype = xrelease)
AM_CONDITIONAL(RELEASE_DBG, test x$buildtype = xrelease_dbg)
AM_CONDITIONAL(DEBUG, test x$buildtype = xdebug)

AC_ARG_ENABLE(cmdc_server_location,
[--enable-cmdc_server_location="<location>" specify cmdc_server_location],
[cmdc_server_location=${enableval}],
[cmdc_server_location=""])
AC_ARG_VAR(cmdc_server_location, PROJECT_DEFINED_CMDC_SERVER_LOCATION)
AM_CONDITIONAL(PROJECT_DEFINED_CMDC_SERVER_LOCATION, test x$cmdc_server_location != x)

AC_ARG_ENABLE(diag_all_levels,
[  --enable-diag_all_levels    Turn on diag all levels],
[case "${enableval}" in
  yes) diag_all_levels=true ;;
  no)  diag_all_levels=false ;;
  *) AC_MSG_ERROR(bad value ${enableval} for --enable-diag_all_levels) ;;
esac],[diag_all_levels=false])
AM_CONDITIONAL(DIAG_ALL_LEVELS, test x$diag_all_levels = xtrue)

M4_ENABLE_OPTION(cmdc_filter_info, CMDC_FILTER_INFO)
M4_ENABLE_OPTION(cmdc_support_new_prop_or_object, CMDC_SUPPORT_NEW_PROP_OR_OBJECT)

M4_ENABLE_OPTION(headend_metadata_cmdc_cmc, HEADEND_METADATA_CMDC_CMC)
M4_ENABLE_OPTION(headend_metadata_cmdc_legacy, HEADEND_METADATA_CMDC_LEGACY)
M4_ENABLE_OPTION(hep, HEP)
M4_ENABLE_OPTION(ip_secure_sockets, IP_SECURE_SOCKETS)

headend_metadata_cmdc=false
if test x$headend_metadata_cmdc_cmc = xtrue; then
headend_metadata_cmdc=true
fi
if test x$headend_metadata_cmdc_legacy = xtrue; then
headend_metadata_cmdc=true
fi
AM_CONDITIONAL(HEADEND_METADATA_CMDC, test x$headend_metadata_cmdc = xtrue)

if test x$api_only = xfalse; then
M4_PKG_CHECK_MODULES([CDI], , [cdi])
M4_PKG_CHECK_MODULES([FOS_INC], , [fos_inc])
M4_PKG_CHECK_MODULES([CMS_SYSTEM_LIBRARIES_API], , [cms_system_libraries_api])
M4_PKG_CHECK_MODULES([ML_AVCU_FFMPEG], , [ml_avcu_ffmpeg])
if test x$ip_secure_sockets = xtrue; then
M4_PKG_CHECK_MODULES([LIBSSL], , [libssl])
fi
fi
M4_PKG_CHECK_MODULES([CM_ABR_API], , [cm_abr_api])
M4_PKG_CHECK_MODULES([ML_HTTP_API], , [ml_http_api])

AC_CONFIG_FILES([ml_avcu_api.pc ml_avcu_client.pc ml_avcu_server.pc])
AC_OUTPUT(Makefile)

