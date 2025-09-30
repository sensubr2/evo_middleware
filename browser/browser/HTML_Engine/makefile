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
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_html_engine)
SOURCE_OFFSET:=code/

include src.mk

COMPONENT_TREAT_C_EXTENSION_AS_c:=YES
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME :=  html_engine

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=HTMLENGINE_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=HTMLENGINE_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=$(ENGINE_CONFIGURATION_DEFINES)

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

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


##### Feature Specific Defines for this component #######
#*********************************************************

#*********************************************************
# XML DOM Parser Support
#*************************************************

ifeq ($(FEATURE_XMLDOM_PARSER), used)
COMPONENT_CC_DEFINES+= FEATURE_XMLDOM_PARSER
endif

# FEATURE_ALL started
ifeq ($(FEATURE_ALL), on)

COMPONENT_CC_DEFINES+= HD_GRAPHICS
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_RCU_LOW_BATTERY
COMPONENT_CC_DEFINES+= FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT

# Else of Feature All
else

# New blitter support
#*************************************************
ifeq (used, $(strip $(FEATURE_HD_OSD)))
COMPONENT_CC_DEFINES+=HD_GRAPHICS
endif

#*********************************************************
# Application Signing support
#*************************************************
ifeq (used, $(strip $(FEATURE_APPLICATION_SIGNING)))
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
endif

ifeq (used, $(strip $(FEATURE_OVERLAY_APP)))
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
endif



#*********************************************************
# Socket support
#*************************************************
ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif

ifeq (used, $(strip $(FEATURE_PSTN_CALLBACK)))
COMPONENT_CC_DEFINES+= FEATURE_PSTN_CALLBACK
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif

#*********************************************************
# RCU Low Battery support
#*************************************************
ifeq (used, $(strip $(FEATURE_RCU_LOW_BATTERY)))
COMPONENT_CC_DEFINES+= FEATURE_RCU_LOW_BATTERY
endif

#*********************************************************
# Legacy and advanced browser support
#*************************************************
ifeq (used, $(strip $(FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT
endif

endif

ifeq (used, $(strip $(FEATURE_LEGACY_BROWSER)))
COMPONENT_CC_DEFINES+= FEATURE_LEGACY_BROWSER
else
COMPONENT_CC_DEFINES+= ENABLE_BROWSER_STUBS
endif

ifneq ($(strip $(FEATURE_BDOM)), unused)
COMPONENT_CC_DEFINES+=FEATURE_BDOM
endif

ifneq ($(strip $(FEATURE_IVG)), unused)
COMPONENT_CC_DEFINES+=FEATURE_IVG
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif
ifeq (used, $(strip $(FEATURE_CMAF_2_0)))
COMPONENT_CC_DEFINES+= FEATURE_CMAF_2_0
endif
ifeq (used, $(strip $(FEATURE_JVM_FOR_CMAF)))
COMPONENT_CC_DEFINES+= FEATURE_JVM_FOR_CMAF
ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)))
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_GATEWAY_CLIENT
endif
endif
#MULTIPROCESS FEATURE Support Related
#**************************************************
ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+= FEATURE_MULTI_PROC_SYSTEM
COMPONENT_CC_DEFINES+= ENABLE_MULTI_PROCESS_FRAMEWORK
endif

#HTML ENGINE Support in case of CMAF usecase
#**************************************************
ifeq (used, $(strip $(FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0)))
COMPONENT_CC_DEFINES+= FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)/../xtvser/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_javascript)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_html_engine)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
ifeq (used, $(strip $(FEATURE_XMLDOM_PARSER)))
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_iengine)/../code/ixml/include
endif
ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

