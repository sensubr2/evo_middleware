# Preliminary version
# 
# #############################################################################
# 
#   Symbols appearing in this script
#   --------------------------------
#   Name                 Description
#   ----                 -----------
#   COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                        including relative path
# 
# #############################################################################

COMPONENT_C_FILES := avcu_client_api.c
COMPONENT_C_FILES += avcu_client_ipc.c
COMPONENT_C_FILES += ../common/avcu_common.c
COMPONENT_C_FILES += ../common/avcu_ipc_common.c
COMPONENT_C_FILES += ../common/cdm/avcu_cdm_ipc_common.c
COMPONENT_C_FILES += ../common/cdm/avcu_cdm_common.c
COMPONENT_C_FILES += cdm_client/avcu_cdm_client_api.c
COMPONENT_C_FILES += cdm_client/avcu_cdm_client_ipc.c

ifeq ($(STANDALONE), YES)
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
    COMPONENT_C_FILES += wrappers/avcu_wrapper.c
endif
endif

###################
# End of Makefile #
###################


