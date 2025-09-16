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

COMPONENT_C_FILES := ./stubs/rcm_stubs.c 
COMPONENT_C_FILES += ./stubs/xsetup_stubs.c 
COMPONENT_C_FILES += ./stubs/meta_stubs.c 
COMPONENT_C_FILES += ./stubs/xdevman_stubs.c  
#COMPONENT_C_FILES += ./stubs/pdm_stubs.c  
#COMPONENT_C_FILES += ./stubs/xmw_stubs.c  
COMPONENT_C_FILES += ./stubs/xutils_stubs.c  
COMPONENT_C_FILES += ./stubs/psched_stubs.c  
COMPONENT_C_FILES += ./stubs/catalog_stubs.c 
COMPONENT_C_FILES += ./stubs/xclient_stubs.c 
COMPONENT_C_FILES += ./stubs/xtv_xinit_xsems_stubs.c 
#COMPONENT_C_FILES += $(NDS_ROOT)/$(NDS_PLATFORM)/$(XTV_PATH)/xtvser/xutils/src/fsm.c
COMPONENT_C_FILES += ../../../xutils/src/fsm.c
COMPONENT_C_FILES += ../../../xutils/src/xmalloc.c 
COMPONENT_C_FILES += ../../../xutils/src/alarm.c 
COMPONENT_C_FILES += ../../../xutils/src/tdate.c 
#COMPONENT_C_FILES += ../../../xutils/src/type2str.c 
COMPONENT_C_FILES += ./src/xpvr_test_xclient_simulation.c 
COMPONENT_C_FILES += ./src/xpvr_test_mw_simulation.c  
COMPONENT_C_FILES += ./src/xpvr_test_xtv_simulation.c  
COMPONENT_C_FILES += ./src/xpvr_test_catalog_simulation.c  
COMPONENT_C_FILES += ./src/xpvr_test_xconn_db.c  
COMPONENT_C_FILES += ./src/xpvr_test_basic_tests.c
COMPONENT_C_FILES += ./src/xpvr_test_live_tests.c
COMPONENT_C_FILES += ./src/xpvr_test_play_tests.c
COMPONENT_C_FILES += ./src/xpvr_test_record_tests.c 

ifneq (,$(findstring XTVSER_FEATURE_TRANSCODE_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += ./stubs/Uplayer_stubs.c 
COMPONENT_C_FILES += ./src/xpvr_test_transcode_tests.c
endif

COMPONENT_C_FILES += ./src/xpvr_test_cunit.c 
COMPONENT_C_FILES += ./src/xpvr_test_rb_tests.c 
					 
###################
# End of Makefile #
###################
