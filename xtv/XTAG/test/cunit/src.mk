#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################
COMPONENT_C_FILES := ./src/Dbport_stub.c
COMPONENT_C_FILES += ./src/Xutils_stubs.c
COMPONENT_C_FILES += ./src/xutil_low_stub.c
COMPONENT_C_FILES += ./src/xstring_stub.c
COMPONENT_C_FILES += ./src/Xwchar_stub.c
COMPONENT_C_FILES += ./src/xclient_stubs.c
COMPONENT_C_FILES += ./src/record_stub.c
COMPONENT_C_FILES += ./src/rb_stub.c
COMPONENT_C_FILES += ./src/pvr_stub.c
COMPONENT_C_FILES += ./src/pscca_stub.c
COMPONENT_C_FILES += ./src/psc_rcm_stub.c
COMPONENT_C_FILES += ./src/play_stub.c
COMPONENT_C_FILES += ./src/panel_stub.c
COMPONENT_C_FILES += ./src/expiry_stub.c
COMPONENT_C_FILES += ./src/xinit_xsems_stub.c
COMPONENT_C_FILES += ./src/sched_quota_stub.c
COMPONENT_C_FILES += ./src/xsetup_stub.c
COMPONENT_C_FILES += ./src/xmw_stub.c
COMPONENT_C_FILES += ./src/rcm_stub.c
COMPONENT_C_FILES += ./src/pvrtype2str_stub.c
COMPONENT_C_FILES += ./src/xdevman_stub.c
COMPONENT_C_FILES += ./src/xtag_test_cunit.c
COMPONENT_C_FILES += ./src/xtag_test_init_tests.c
COMPONENT_C_FILES += ../../../xutils/src/xmalloc.c 
COMPONENT_C_FILES += ../../../xutils/src/alarm.c
COMPONENT_C_FILES += ../../../xutils/src/tdate.c 
COMPONENT_C_FILES += ./src/xsignup_stub_new.c
###################
# End of Makefile #
###################
