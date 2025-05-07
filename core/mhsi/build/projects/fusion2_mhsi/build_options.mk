#################################################################################
#################################################################################
#################################################################################

# Set components build types

# DEBUG #

NDS_BUILD_TYPE_diag_log:=debug
NDS_BUILD_TYPE_diag_svr:=debug
NDS_BUILD_TYPE_memman:=debug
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

