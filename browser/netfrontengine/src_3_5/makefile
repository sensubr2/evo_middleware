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
#  Author       :  Manmohan D
#  Type of file :  makefile
#  Description  :  Script to compile NetFront browser library component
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
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_netfrontengine)

SOURCE_OFFSET:=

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
COMPONENT_NAME := netfrontengine

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=


COMPONENT_CC_DEFINES+=$(CUSTOMER)

COMPONENT_CC_DEFINES+=NETFRONT_BROWSER_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=NETFRONT_BROWSER_BUILD_TARGET="\"$(NDS_PLATFORM)\""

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
COMPONENT_CC_DEFINES+=ENABLE_NETFRONT_ENGINE_DEBUG
endif

ifeq (used, $(strip $(FEATURE_OVERLAY_APP)))
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
endif

ifeq (used, $(strip $(FEATURE_IP_HTTP_TS_PLAYBACK)))
COMPONENT_CC_DEFINES+= FEATURE_IP_HTTP_TS_PLAYBACK
endif

##### Feature Specific Defines for this component #######
#*********************************************************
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

ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
endif

#For Backward Compatibility
ifeq (used, $(strip $(FEATURE_IP)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_LONG_REPEAT_KEY_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_LONG_REPEAT_KEY_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_NETFRONT_BROWSER)))
COMPONENT_CC_DEFINES+= FEATURE_NETFRONT_BROWSER
endif

ifeq ($(CUSTOMER), WenzhouZapper)
#COMPONENT_CC_DEFINES+= EBL_USE_DRAWATONCE
#COMPONENT_CC_DEFINES+= SLIM_CONFIG_USE_DRAWATONCE
ifeq ($(DRIVERS_API), hdi)
COMPONENT_CC_DEFINES+= SLIM_WWWPIXMAP_SCANLINEALIGN=2
endif
endif

ifeq ($(CUSTOMER), WENZHOU)
#COMPONENT_CC_DEFINES+= EBL_USE_DRAWATONCE
#COMPONENT_CC_DEFINES+= SLIM_CONFIG_USE_DRAWATONCE
ifeq ($(DRIVERS_API), hdi)
COMPONENT_CC_DEFINES+= SLIM_WWWPIXMAP_SCANLINEALIGN=2
COMPONENT_CC_DEFINES+= NETFRONT_PEER_NET_PATCH
endif
endif

COMPONENT_CC_DEFINES+=$(NETFRONT_BROWSER_CONFIGURATION_DEFINES)
COMPONENT_CC_DEFINES+=STB_PATCHES_NDS_PROFILE
COMPONENT_CC_DEFINES+=SLIM_CONFIG_MEMORY_ALTERNATIVE
COMPONENT_CC_DEFINES+=SLIM_CONFIG_USE_ALT_MEMORY_PEER
COMPONENT_CC_DEFINES+=SII_CCCONFIG_32BIT
COMPONENT_CC_DEFINES+=SLIM_BUILDING_PEER
COMPONENT_CC_DEFINES+=SLIM_BUILDING_LIBRARIES
COMPONENT_CC_DEFINES+=SLIM_CONFIG_SUPPORT_ALPHA_PEER
COMPONENT_CC_DEFINES+=SLIM_CONFIG_USE_DNSPEER


#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)/../xtvser/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/application/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/navigation/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/peer/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/ui/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/plugin/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/Plate/src

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/src/browserlib/common/

#************************************************************************************************
# Following includes are need, only if we are using netfront library instead of compiling source
#************************************************************************************************
# NetFront 4.1
ifeq ($(NF4_1), on)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserconfig/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/package/slim


COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/ezfrontsrc/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/ezfrontsrc/private
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/merge
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/merge/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/merge/slim/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/merge/slim/slim/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/merge/slim/package/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/merge/slim/package/slim/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/jsb/jsbinding/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/base_headers/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/ccconfig_predefined/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/js/js/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/clib/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/unicode/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/encode/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/string/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/coll/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/regexp/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/tick/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/vocab/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/js/jsutil/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/js/jsparser_y/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/uri/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/datetime/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/peer/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/source_string/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/memory/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/global_vars_static/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/sii/global_env/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/browserlib/src/nf4libs/js/jsexec/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/eblsrc/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include_4_1/eblsrc/private
else
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/ebl/config
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/src
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/src/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/src/package/slim


COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/ezfrontsrc/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/ezfrontsrc/private
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/merge
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/merge/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/merge/slim/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/merge/slim/slim/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/merge/slim/package/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/merge/slim/package/slim/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/browserlib/merge/slim/package/slim/slim/package/wave
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/eblsrc/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontengine/include/eblsrc/private
endif
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_TI_NDS_Middleware)/MHW_IPStack/NET/MHWNETWORK/librairies/zappeur/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_TI_NDS_Middleware)/MHW_IPStack/NET/MHWNETWORK/librairies/zappeur

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
    
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

