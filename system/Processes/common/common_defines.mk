##############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  common_defines.mk
#  Version      :
#  Type of file :  defines
#  Description  :  Script to create component definations.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#
##############################################################################
#COMPONENTS_DIR:= $(NDS_ROOT)/components
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

LOCAL_MSG:= "************ update common definations *************"
$(call WARNING, LOCAL_MSG)

######################
### COMMON DEFINES ###
######################
#COMPONENT_CC_DEFINES:=

ifeq ($(FEATURE_SMP_AFFINITY_MODEL),used)
    COMPONENT_CC_DEFINES+=SMP_AFFINITY_MODEL_SUPPORTED
endif

ifeq (used, $(strip $(FEATURE_CLOUD_LOGGER)))
COMPONENT_CC_DEFINES+=ENABLE_CLOUD_LOGGING
endif

ifeq (used, $(strip $(FEATURE_ANALYTICS_LOGGER_CLARISSA)))
COMPONENT_CC_DEFINES+=ENABLE_CLARISSA
endif

ifdef PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH
COMPONENT_CC_DEFINES+=ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH=$(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH)
endif
ifdef PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_SIZE_IN_BYTES
COMPONENT_CC_DEFINES+=ANALYTICS_LOGGER_CRASH_REPORT_MAX_SIZE_IN_BYTES=$(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_SIZE_IN_BYTES)
endif
ifdef PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_NO_OF_FRAMES
COMPONENT_CC_DEFINES+=ANALYTICS_LOGGER_CRASH_REPORT_MAX_NO_OF_FRAMESS=$(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_NO_OF_FRAMES)
endif
