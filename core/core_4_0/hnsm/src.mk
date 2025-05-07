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
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES+=common/hnsm_init.c
COMPONENT_C_FILES+=common/hnsm_mem.c
COMPONENT_C_FILES+=common/hnsm_task.c
COMPONENT_C_FILES+=common/hnsm_xml_util.c
COMPONENT_C_FILES+=common/hnsm_xml.c
COMPONENT_C_FILES+=common/hnsm_diag.c

ifeq ($(FEATURE_MEDIA_GATEWAY), used)
COMPONENT_C_FILES+=server/hnsm_srv.c
COMPONENT_C_FILES+=server/hnsm_srv_player.c
COMPONENT_C_FILES+=server/hnsm_srv_api.c
COMPONENT_C_FILES+=server/hnsm_srv_list.c
COMPONENT_C_FILES+=server/hnsm_srv_session.c
COMPONENT_C_FILES+=server/hnsm_srv_avt.c
COMPONENT_C_FILES+=server/hnsm_srv_cm.c
COMPONENT_C_FILES+=server/hnsm_srv_horizontal_dev.c
COMPONENT_C_FILES+=server/hnsm_srv_util.c
COMPONENT_C_FILES+=server/hnsm_srv_horizontal_dev_request_validator.c
ifeq ($(FEATURE_REF_API_SUPPORT), used)
COMPONENT_C_FILES+=server/hnsm_srv_play_session.c
COMPONENT_C_FILES+=server/hnsm_srv_xcatalog.c
endif
ifeq ($(ENABLE_UPNP_BMS_SERVICE), used)
COMPONENT_C_FILES+=server/hnsm_srv_bms.c
endif
ifeq ($(ENABLE_SYNC_AND_GO), used)
COMPONENT_C_FILES+=server/hnsm_srv_transfer.c
endif
else
COMPONENT_C_FILES+=client/hnsm_clnt.c
COMPONENT_C_FILES+=client/hnsm_clnt_avt.c
COMPONENT_C_FILES+=client/hnsm_clnt_cm.c
COMPONENT_C_FILES+=client/hnsm_clnt_api.c
COMPONENT_C_FILES+=client/hnsm_clnt_session.c
COMPONENT_C_FILES+=client/hnsm_clnt_util.c
ifeq ($(ENABLE_UPNP_BMS_SERVICE), used)
COMPONENT_C_FILES+=client/hnsm_clnt_bms.c
endif
COMPONENT_C_FILES+=common/hnsm_common.c
#COMPONENT_C_FILES+=test/hnsm_test.c
endif


ifeq ($(BUILD_UNIT_TEST),used)
#COMPONENT_C_FILES+=test/ut/runner.c
#COMPONENT_C_FILES+=test/ut/hnsm_test.c
endif
###################
# End of Makefile #
###################
