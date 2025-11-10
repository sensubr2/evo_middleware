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
#  File Name    :  Makefile
#  Version      :
#  Author       :  Vinod Kumar Mishra
#  Type of file :  makefile
#  Description  :  Script to compile psclite library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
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

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_psclite)
SOURCE_OFFSET:=

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME :=  psclite

COMPONENT_LINT_CONFIG :=nds_cpp.lnt
#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES:=API=40
#COMPONENT_CC_DEFINES+=DHDI=40
#COMPONENT_CC_DEFINES+=DAPI=40
#COMPONENT_CC_DEFINES+=DCORE=40
#COMPONENT_CC_DEFINES+=DHDI_ISS=40
#COMPONENT_CC_DEFINES+=DCOREOPTIONS_D
#COMPONENT_CC_DEFINES+=DXTVSER_CONFIG_PROJECT_NCU
#COMPONENT_CC_DEFINES+=DNVRAM_MANAGER_SUPPORTED
#COMPONENT_CC_DEFINES+=DST20ICC -DXTV_6_0_SUPPORTED

#COMPONENT_CC_DEFINES:=API=40
#COMPONENT_CC_DEFINES+=HDI=40
#COMPONENT_CC_DEFINES+=API=40
#COMPONENT_CC_DEFINES+=CORE=40
#COMPONENT_CC_DEFINES+=HDI_ISS=40

COMPONENT_CC_DEFINES:=XTVSER_CONFIG_PROJECT_DIRECTV
COMPONENT_CC_DEFINES+=XTVSER_CONFIG_PROJECT_NCU
COMPONENT_CC_DEFINES+=NVRAM_MANAGER_SUPPORTED
COMPONENT_CC_DEFINES+=BCM_MIPS32
COMPONENT_CC_DEFINES+=$(ENGINE_CONFIGURATION_DEFINES)

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_CC_DEFINES+=bool=int
endif

ifeq ($(findstring debug, $(NDS_BUILD_TYPE)), debug)
COMPONENT_CC_DEFINES+=PSC_SERIAL_DEBUG
endif

ifeq (used, $(strip $(FEATURE_HYBRID_TUNING_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_HYBRID_TUNING_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_XTV_TWO_STEP_INIT)))
COMPONENT_CC_DEFINES+= FEATURE_XTV_TWO_STEP_INIT
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq (used, $(strip $(FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT)))
COMPONENT_CC_DEFINES+=PSCLITE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
COMPONENT_CC_DEFINES+=ENABLE_XDEBUG_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_NGBH_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_ADV_REMIND_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_LIVE_DB_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_LIVE_DB_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_KAROKE_ZERO_TOLERANCE_FIX)))
COMPONENT_CC_DEFINES+= FEATURE_KAROKE_ZERO_TOLERANCE_FIX
endif

ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONFLICT_HANDLING
endif

# 64 bit flag to enable
ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

#COMPONENT_CC_DEFINES+=COREOPTIONS_D
COMPONENT_CC_DEFINES+=XTV_6_0_SUPPORTED
COMPONENT_CC_DEFINES+=PSCLITE_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=PSCLITE_BUILD_TARGET="\"$(NDS_PLATFORM)\""

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_psclite)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_psclite)/client/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_psclite)/dblayer/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_psclite)/epgserutils/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_psclite)/psclitecwrapper/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_psclite)/pvr/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+= $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/include/

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

