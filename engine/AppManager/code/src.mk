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
#  Author       :  Vinod Kumar Mishra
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

ifeq ($(strip $(FEATURE_MULTI_PROC_SYSTEM)), used)

#compile RPC client for application processes
ifneq ($(filter $(EVOLUTION_PROCESS_TYPE),BROWSER_PROCESS QT_PROCESS NETFLIX_PROCESS COBALT_PROCESS),)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/appmgr_rpc/appmgr_rpc_client.c
ifeq ($(strip $(FEATURE_CMAF)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/appmgr_rpc/appmgr_rpc_client_storage.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgr_cmaf_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/appmgr_rpc/appmgr_rpc_client_cmaf.c
endif
endif

ifeq (MW_PROCESS, $(strip $(EVOLUTION_PROCESS_TYPE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appbook.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appcomm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appfont.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)apphour.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appkeybd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appip.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appurl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appams.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrevent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgranim.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgr_mutex.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/appmgr_rpc/appmgr_rpc_server.c
ifeq ($(strip $(FEATURE_CMAF)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/appmgr_rpc/appmgr_rpc_server_storage.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)applist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrintent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgr_cmaf.c

ifeq ($(strip $(FEATURE_VWS_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgr_cmaf_common.c
endif

endif

ifeq ($(strip $(FEATURE_OVERLAY_APP)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appevent.c
endif

endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/appmgr_rpc/appmgr_rpc_utils.c

else

COMPONENT_C_FILES+=$(SOURCE_OFFSET)appbook.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appcomm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appfont.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)apphour.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appkeybd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appip.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appurl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appams.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrevent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgranim.c

ifeq ($(strip $(FEATURE_OVERLAY_APP)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appevent.c
endif
ifeq ($(strip $(FEATURE_CMAF)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgr_cmaf_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgr_cmaf_spf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)applist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrintent.c
endif

endif

###################
# End of Makefile #
###################
