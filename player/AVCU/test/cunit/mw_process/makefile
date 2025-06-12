#############################################################################
#  Copyright (c) 2006  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
COMPONENTS_DIR := ../../../../
COMPONENT_NAME:=avcu_server_cunit
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk

ifeq ($(NDS_BUILD_SYSTEM),FUSION)
AVCU_COMPONENT_PATH:=misc_libraries/avcu
else
ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
AVCU_COMPONENT_PATH:=AVCU
endif
endif

# For some platforms (native, or with CDI versions that don't
# support CM regions) we want to use shared memory for 
# frame injection and decryption,
# And AVCU metadata structure version 2.
TARGETS_NOT_SUPPORTING_CM_REGIONS = FUSION_PACE865_BCM7335_LNUX_01 NDS_INTEL_X86_NATIVE
ifneq (,$(findstring $(NDS_PLATFORM),$(TARGETS_NOT_SUPPORTING_CM_REGIONS)))
COMPONENT_CC_DEFINES += FRAME_INJECTION_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
else
# Component tests running on MRFUSION profile (e.g. VSTB) do not have
# access to CDI CM regions so use Shared Memory there too.
ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_LNUX_MRFUSION_01)
ifeq ($(NDS_BUILD_PROJECT), avcu_proj)
COMPONENT_CC_DEFINES += FRAME_INJECTION_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
endif
endif
endif

#COMPONENT_INCLUDE_PATHS := ./cdm/mocks to be added later for use of ipc mocks
COMPONENT_INCLUDE_PATHS += ../include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/inc/cdm
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/common/cdm
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/common
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/inc/cdm
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgdrm/$(NDS_VGDRM_PROJECT)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgdrm/$(NDS_VGDRM_PROJECT)/inc/external_inc
COMPONENT_INCLUDE_PATHS += ./cdm
COMPONENT_INCLUDE_PATHS += ./cdm/mocks



# TODO: see what is needed here

#COMPONENT_SOURCE_LIBRARIES = avcu
COMPONENT_SOURCE_LIBRARIES += systemstring
COMPONENT_SOURCE_LIBRARIES += systemlang
COMPONENT_SOURCE_LIBRARIES += systemobject

include $(NDS_ROOT)/library.mk

