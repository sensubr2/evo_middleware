#############################################################################
#  Copyright (c) 2011  : NDS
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
#  Author       :  Venkata G
#  Type of file :  makefile
#  Description  :  Script to compile DynamicLite library component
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
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_dynamiclite)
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
COMPONENT_NAME := dynamiclite

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=COMP_ID="g_dl_comp_id"
COMPONENT_CC_DEFINES+=DYNAMICLITE_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=DYNAMICLITE_BUILD_TARGET="\"$(NDS_PLATFORM)\""

ifeq (used, $(strip $(FEATURE_EPG_ADS)))
COMPONENT_CC_DEFINES+= FEATURE_EPG_ADS
endif

# FEATURE_TMPFS_PARTITIONS_SUPPORT needs to be enabled only for Astro
ifeq (used, $(strip $(FEATURE_TMPFS_SUPPORT)))
ifeq (used, $(strip $(FEATURE_TMPFS_PARTITIONS_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_TMPFS_SUPPORT
endif
endif

ifeq (used, $(strip $(FEATURE_HDSUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_HDSUPPORT
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=_DEBUG
endif

ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif

ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq (used, $(strip $(FEATURE_MHC_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_MHC_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_NGBH_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_NGBH_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_PERSIST_ADS_IN_AV_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_PERSIST_ADS_IN_AV_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

# The FD FEATURE_UNIFIED_CONTENT_IDENTIFIER has been introduced
# in order to address a part of memory increase crisis for the low end HDI boxes.
# Hence the content_utility/content_identifier changes will be enabled only if
# globalsearch or richmetadata or thumbnail_caching feature is enabled in a project.
ifeq (used, $(strip $(FEATURE_GLOBAL_SEARCH)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_RICH_METADATA)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_METADATA_IMAGE_CACHING)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (IP, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (BROADCAST, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_WISHLIST)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
endif
endif
endif
endif
endif
endif

ifeq (used, $(strip $(FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST)))
COMPONENT_CC_DEFINES+= FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
endif

ifeq (used, $(strip $(FEATURE_ADS_DIRECTORY_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_ADS_DIRECTORY_SUPPORT
endif

ifeq ($(DYNAMIC_LITE_D), ON)
COMPONENT_CC_DEFINES+=_DEBUG
endif

ifeq (used, $(strip $(ENABLE_LP64_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../content_util/code/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_epgengine)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_VM_CMN)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_VM_MCHAI)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_dynamiclite)/code/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_dynamiclite)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)/inc
#Added as part of TMPFS implemetation
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+= $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif
ifeq ($(DRIVERS_API), hdi)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_platform_header)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

