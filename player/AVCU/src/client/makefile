#############################################################################
#  Copyright (c) 2015  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version 	:
#  Type of file :  makefile
#  Description  :  Script to compile section_filter_manager client component C
#                  sources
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
# Common to Fusion and Evolution 
CFLAGS=-D AVCU_CLIENT
include src.mk
COMPONENT_CC_DEFINES:=
COMPONENT_INCLUDE_PATHS:=
FFMPEG_CONFIGURE_COMMAND:=

# If debug/release_dbg add shim parser log prints
ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)),release)
COMPONENT_CC_DEFINES += SHIM_PARSER_BUILTYPE_DEBUG
else
COMPONENT_CC_DEFINES += AVCU_RELEASE_BUILD
endif

ifeq ($(NDS_BUILD_SYSTEM),FUSION)
COMPONENT_NAME := avcu_client

COMPONENTS_DIR := ../../../..

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

AVCU_COMPONENT_PATH:=misc_libraries/avcu

COMPONENT_CC_DEFINES += FUSION_BUILD
COMPONENT_CC_DEFINES += DEBUG_BASED_ON_DIAG_API

# BSKYB derivatives use Clearkey/Playready with 
# contiguous memory device for frame injection and decryption.
ifneq (,$(filter $(BSKYB_DERIVATIVES), $(NDS_MW_PROJECT)))

ifeq ($(NDS_PLATFORM), ETHAN_SKY97445_BCM7445_LNUX_01)
# Use CM device for decryption buffer
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
endif

ifeq ($(NDS_PLATFORM), ETHAN_SKYH412_XWING_LNUX_01)
# Use CM device for decryption buffer
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
endif

ifeq ($(NDS_PLATFORM), ETHAN_SKYH412_MRBOX_LNUX_01)
# Use CM device for decryption buffer
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
endif

ifeq ($(NDS_PLATFORM), ETHAN_SKYH419_FALCONV2_LNUX_01)
# Currently disabled in ETHANUK FalconV2 platform and 
# will be enabled only when CM device is added in the platform
# Use CM device for decryption buffer
#COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
endif

endif


# For some platforms (native, or with CDI versions that don't
# support CM regions) we want to use shared memory for
# frame injection and decryption
TARGETS_NOT_SUPPORTING_CM_REGIONS = FUSION_PACE865_BCM7335_LNUX_01 NDS_INTEL_X86_NATIVE
ifneq (,$(findstring $(NDS_PLATFORM),$(TARGETS_NOT_SUPPORTING_CM_REGIONS)))
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_SHARED_MEMORY
else
# Component tests running on MRFUSION profile (e.g. VSTB) do not have
# access to CDI CM regions so use Shared Memory there too.
ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_LNUX_MRFUSION_01)
ifeq ($(NDS_BUILD_PROJECT), avcu_proj)
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_SHARED_MEMORY
endif
endif
endif
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
copy_cfg:
ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/avcu.cfg ] && echo exists))
        @echo copying project specific avcu.cfg to config dir
        cp -f $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/avcu.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/avcu.cfg
endif
endif
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/client
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/common
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/cdm_client
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/common/cdm
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
else
ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
COMPONENT_NAME := avcu
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_avcu)
NDS_BUILD_TYPE_$(COMPONENT_NAME):=$(NDS_BUILD_TYPE)
AVCU_COMPONENT_PATH:=SOURCE_LOCATION
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_avcu)
COMPONENT_INCLUDE_PATHS += $(SOURCE_LOCATION)/client
COMPONENT_INCLUDE_PATHS += $(SOURCE_LOCATION)/common
COMPONENT_INCLUDE_PATHS += $(SOURCE_LOCATION)/client/cdm_client
COMPONENT_INCLUDE_PATHS += $(SOURCE_LOCATION)/common/cdm
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_thumbnail_handler)
endif
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

 include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################



