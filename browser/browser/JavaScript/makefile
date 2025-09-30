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
#  Description  :  Script to compile iEngine library component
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
#  ----------------------------------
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
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_javascript)
SOURCE_OFFSET:=code/
 
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
              
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
COMPONENT_NAME :=  javascript

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=

# Defines Generic to platform for this component
#*********************************************************
COMPONENT_CC_DEFINES+=malloc=STB_malloc
COMPONENT_CC_DEFINES+=realloc=STB_realloc
COMPONENT_CC_DEFINES+=free=STB_free

# Define Specific to platform for this component
#*********************************************************
ifeq ($(strip $(PLATFORM_API)), 40)
COMPONENT_CC_DEFINES+=API=40
endif
ifeq ($(strip $(PLATFORM_HDI)), 40)
COMPONENT_CC_DEFINES+=HDI=40
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(strip $(PLATFORM_API_MIPS)), 40 MIPS)
COMPONENT_CC_DEFINES+=API=40 MIPS
endif

ifeq ($(strip $(PLATFORM_API_BROADCOM)), 40 BROADCOM)
COMPONENT_CC_DEFINES+=API=40 BROADCOM
endif

ifeq ($(strip $(PLATFORM_EXCLUDE_DEPRECATED_API)), EXCLUDE_DEPRECATED_API)
COMPONENT_CC_DEFINES+=EXCLUDE_DEPRECATED_API
endif

ifeq ($(strip $(PLATFORM_signed-char)), signed-char)
COMPONENT_CC_DEFINES+=signed-char
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=_DEBUG
COMPONENT_CC_DEFINES+=OUTPUT_DEBUG_INFO
COMPONENT_CC_DEFINES+=REPORT_WARNINGS
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

#The FEATURE_ALL is used only for the CI.This is not specfic to any project
#*********************************************************

ifeq ($(FEATURE_ALL), on)

COMPONENT_CC_DEFINES+=FEATURE_ALL

# FEATURE_ALL is used only for CI. "40 BROADCOM/40 MIPS" definition is needed by HTMLEngine and JavaScript
# But due to space character it is not possible to pass "40 BROADCOM/40 MIPS" as command line argument.
# Hence only BROADCOM or MIPS will be passed as command line argument and we shall manipulate it accordingly.
# Please donot use FEATURE_ALL for any project. It is only for CI.

ifeq ($(PLATFORM_API_BROADCOM), BROADCOM)
COMPONENT_CC_DEFINES+=API=40 BROADCOM
endif

ifeq ($(PLATFORM_API_MIPS), MIPS)
COMPONENT_CC_DEFINES+=API=40 MIPS
endif

endif

ifeq (used, $(strip $(FEATURE_LEGACY_BROWSER)))
COMPONENT_CC_DEFINES+= FEATURE_LEGACY_BROWSER
endif

##### Feature Specific Defines for this component #######
#*********************************************************

# Support Releated
#*************************************************

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)/../xtvser/inc
ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_javascript)
ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
    
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

