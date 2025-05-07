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
#  File Name    :  xp_tests_include.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling xp tests
#
##############################################################################
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

$(warning NOVA-WARNING:1:COMPONENT_INCLUDE_PATHS=$(COMPONENT_INCLUDE_PATHS))

-include $(COMPONENTS_DIR)/core_4_0/core_4_0_defines.mk
-include $(COMPONENTS_DIR)/core_4_0/core_4_0_include_paths.mk

ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/core_4_0/xp_tests/mock/hnsm/server
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/core_4_0/dvbsi/code


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/core_4_0/dbman/code

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../servmon/code

# Include all mock path within core and outside dependencies also
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock/mw_cfg/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock/servmon/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock/dvbsi/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock/dbman/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock/treck/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock/include

ifeq ($(FEATURE_VOICE_RECOGNITION),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock/asr/code/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/voice_recognition/xp_tests/mock/src
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ucos_wrap/xp_tests/mock/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/xp_tests/mock/code/common/src
###################
# End of Makefile #
###################


