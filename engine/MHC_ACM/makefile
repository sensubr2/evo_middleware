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
#  Type of file :  makefile
#  Description  :  Script to compile MHC_ACM library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: ravishankars $$Date: 2006/05/10 10:04:17 $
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

#This is to get the feature specific macros from customer specific folder
#-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk


COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_MHC_ACM)
SOURCE_OFFSET:=appstore/code/

include src.mk

MY_DEBUG_DEFINE_FILE:=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/my_debug_defines.mk
MY_DEBUG_DEFINE_FILE_EXISTS:= $(shell if [ -f $(MY_DEBUG_DEFINE_FILE) ]; then echo exists; fi;)
ifeq ($(MY_DEBUG_DEFINE_FILE_EXISTS),exists)
include $(MY_DEBUG_DEFINE_FILE)
else
include $(NDS_ROOT)/debug_defines.mk
endif

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := MHC_ACM

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=

# Defines for MHC_ACM Java Feature Diversity.
#*********************************************************

COMPONENT_CC_DEFINES+=MHC_ACM_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""

COMPONENT_CC_DEFINES+=MHC_ACM_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=$(CUSTOMER)
COMPONENT_CC_DEFINES+=$(MHC_ACM_CONFIGURATION_DEFINES)
COMPONENT_CC_DEFINES+=COMP_ID="g_epge_comp_id"

#droid defines
ifeq ($(APP), droid)
COMPONENT_CC_DEFINES+=DROID_DEBUG
ifeq ($(DRIVERS_API), cdi)
COMPONENT_CC_DEFINES+=DROID_RUN_TIME_CONFIG
endif
endif


# Define Specific to platform for this component
#*********************************************************
ifeq ($(strip $(PLATFORM_API)), 40)
COMPONENT_CC_DEFINES+=API=40
endif
# Defines Generic to all platform (Like Appengine makefile)
#*********************************************************
COMPONENT_CC_DEFINES+= MW_CORE
ifeq ($(strip $(PLATFORM_HDI)), 40)
COMPONENT_CC_DEFINES+=HDI=40
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=_DEBUG
COMPONENT_CC_DEFINES+=NAME_TREES
COMPONENT_CC_DEFINES+=ENG_APPSTORE_DBG

endif

#The FEATURE_ALL is used only for the CI.This is not specfic to any project

ifeq ($(FEATURE_ALL), on)

COMPONENT_CC_DEFINES+=FEATURE_ALL

ifeq ($(PLATFORM_BOX), dncu)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif

ifeq ($(PLATFORM_BOX), BCM7401)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), BCM7402)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUAC01ZC)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUA02ZC)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUAC04MS)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUA05MS)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUA06MS)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUBD01MS)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), KAZ03ZC)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), KAE01ZC)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif

endif

ifeq ($(BOX_TYPE), xtv)
ifeq ($(BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+= FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
else
ifeq ($(NDS_BUILD_TYPE), debug)
ifeq ($(BUILD_TYPE), debug_selected)
ifneq ($(DEBUG_LEVEL_xtv), release)
ifneq ($(DEBUG_LEVEL_appengine), release)
COMPONENT_CC_DEFINES+= FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
endif
endif
endif
endif
endif
endif

# FEATURE_ALL started
ifeq ($(FEATURE_ALL), on)

COMPONENT_CC_DEFINES+= FEATURE_APPSTORE
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE_HTTPDOWNLOAD
COMPONENT_CC_DEFINES+=FEATURE_CMAF
ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

## Need to be added when this FETAURE is available in CI
#COMPONENT_CC_DEFINES+= FEATURE_RICH_METADATA
# Else of Feature All
else
#/TN
ifeq ($(FEATURE_CMAF),used)
COMPONENT_CC_DEFINES+= FEATURE_CMAF
endif

ifeq ($(FEATURE_APPSTORE), used)
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE

ifeq ($(FEATURE_APPSTORE_HTTPDOWNLOAD), used)
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE_HTTPDOWNLOAD
endif

endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

#NGB-H Feature
ifeq (used, $(strip $(FEATURE_NGBH_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_NGBH_SUPPORT
endif
ifeq (BROWSER_PROCESS, $(strip $(EVOLUTION_PROCESS_TYPE)))
COMPONENT_CC_DEFINES+= PROCESS_CLIENT
endif

endif

ifeq (used, $(strip $(FEATURE_OPEN_APP_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_OPEN_APP_SUPPORT
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_storage_util)/src/nvram/code/nvmapper/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_storage_util)/src/nvram/code/nvmapper/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_epgengine)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_VM_CMN)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_VM_MCHAI)
#application catalog manager include path
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_MHC_ACM)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_msp)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mdm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/../src/common/systemutil/libcomponents/zlib/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/../src/common/systemutil/libcomponents/cjson/inc

COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_iengine)/../code/ixml/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_iengine)

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq ($(APP), droid)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_iengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/droid/include
endif

### This is added to resolve the compilation error on HDI builds.
ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif

ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif

ifeq (cdi, $(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_platform_header)
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+=SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ciscosafec)
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

