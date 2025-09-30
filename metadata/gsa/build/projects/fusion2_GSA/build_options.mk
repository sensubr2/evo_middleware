#################################################################################
#################################################################################
#################################################################################

# Set components build types

# DEBUG #

NDS_BUILD_TYPE_fdm_application_test_process:=debug
NDS_BUILD_TYPE_fdm_automated_tests:=debug
NDS_BUILD_TYPE_fdm_fs:=debug
NDS_BUILD_TYPE_fdm_svr:=debug
NDS_BUILD_TYPE_is_fdm_mock:=debug
NDS_BUILD_TYPE_fdm_test_dbug_mt:=debug
NDS_BUILD_TYPE_diag_log:=debug
NDS_BUILD_TYPE_diag_svr:=debug
NDS_BUILD_TYPE_memman:=debug
#NDS_BUILD_TYPE_sfm:=debug
#NDS_BUILD_TYPE_systemitc:=debug
NDS_BUILD_TYPE_systemutil:=debug
#NDS_BUILD_TYPE_systemobject:=debug
#NDS_BUILD_TYPE_systemlocator:=debug
#
## RELEASE #
#
#NDS_BUILD_TYPE_dbengine:=release 
#NDS_BUILD_TYPE_IPC_CLIENT:=release
#NDS_BUILD_TYPE_IPC_SERVER:=release
#NDS_BUILD_TYPE_iphelper_lib:=release
#NDS_BUILD_TYPE_ms_mcm_src:=release
#NDS_BUILD_TYPE_ms_mdm_src:=release
#NDS_BUILD_TYPE_ms_mpm_src:=release
#NDS_BUILD_TYPE_ms_msm_mock:=release 
#NDS_BUILD_TYPE_pdm_cli:=release
#NDS_BUILD_TYPE_pdm_srv:=release
#NDS_BUILD_TYPE_sim_co_client_src:=release 
#NDS_BUILD_TYPE_sim_co_server_src:=release 
#NDS_BUILD_TYPE_SSM_CLIENT:=release
#NDS_BUILD_TYPE_SSM_COMMON:=release
#NDS_BUILD_TYPE_SSM_SERVER:=release
#NDS_BUILD_TYPE_SYSINIT_CLIENT:=release
#NDS_BUILD_TYPE_SYSINIT_SERVER:=release
#NDS_BUILD_TYPE_systemalarm:=release
#NDS_BUILD_TYPE_systemconfig:=release
#NDS_BUILD_TYPE_systemlang:=release
#NDS_BUILD_TYPE_systemstring:=release
#NDS_BUILD_TYPE_systemtime:=release
#NDS_BUILD_TYPE_systemutil:=release
#NDS_BUILD_TYPE_tools_cunit:=release
NDS_BUILD_TYPE_zlib:=release

# DO NOT REMOVE THE FOLLOWING INLCUDE
include $(NDS_ROOT)/projects/fusion2/build_options.mk

#################################################################################
#################################################################################
#################################################################################

# Set different options for different components
# Some of these options were set in 
# $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
# and should now be defined here because they could have 
# impacts on the component makefile

NDS_LINT_fdm_svr=xml
NDS_LINT_fdm_fs=xml
NDS_LINT_fdm_application_test_process:=xml
