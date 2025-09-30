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

#$(shell echo Netfront 4.1)

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_netfrontengine)
#SOURCE_OFFSET:=$(SOURCE_LOCATION)
#SOURCE_OFFSET:=Navigation/src
#SOURCE_OFFSET+:=NetfrontApplication
#SOURCE_OFFSET+:=NetfrontPeer/src
#SOURCE_OFFSET+:=Plate/src
 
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

#COMPONENT_CC_DEFINES+=ALTERNATIVE_MEMORY
#COMPONENT_CC_DEFINES+=SLIM_CONFIG_MEMORY_EXTERNAL
COMPONENT_CC_DEFINES+=SLIM_BUILDING_PEER
COMPONENT_CC_DEFINES+=TEMP_TIME_STUFF
COMPONENT_CC_DEFINES+=NO_INADDR_ANY
COMPONENT_CC_DEFINES+=NO_STRNCAT
COMPONENT_CC_DEFINES+=IPC_ENABLE_SOCKETS
#COMPONENT_CC_DEFINES+=SLIM_CONFIG_HTTP_STREAM_DEBUG
COMPONENT_CC_DEFINES+=SII_CCCONFIG_32BIT
COMPONENT_CC_DEFINES+=STB_PATCHES_NDS_PROFILE
#COMPONENT_CC_DEFINES+=
#COMPONENT_CC_DEFINES+=
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
#COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)/../xtvser/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserconfig/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/eblsrc/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/browserlib/common
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/package/svg
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/merge/slim/package/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/package/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/eblsrc/private
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/merge/slim/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/merge/agw
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/merge/slim/slim
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/merge/slim/package/slim/slim/package/wave
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/slim/noredist/wmlscript/iiiwmls/wmls
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/slim/noredist/wmlscript/iiiwmls/adapt
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/slim/noredist/wmlscript/iiiwmls/utils
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/slim/noredist/wmlscript/iiiwmls/wmls/compiler
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/eblsrc/private/x509cert
 

#Netfront 4.1
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/jsb/jsbinding/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/jsb/jsbinding/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/ccconfig_predefined/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/base_headers/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/js/js/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/clib/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/unicode/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/encode/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/string/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/coll/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/regexp/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/tick/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/vocab/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/js/jsutil/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/js/jsparser_y/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/uri/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/datetime/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/peer/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/source_string/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/memory/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/global_vars_static/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/sii/global_env/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontengine)/browserlib/src/nf4libs/js/jsexec/include/

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
    
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

