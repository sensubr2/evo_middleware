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
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_iengine)
SOURCE_OFFSET:=code/
 
include src.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
              
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
COMPONENT_NAME :=  iengine

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=IENGINE_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=IENGINE_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=$(ENGINE_CONFIGURATION_DEFINES)
COMPONENT_CC_DEFINES+=COMP_ID="g_iengine_comp_id"

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=_DEBUG
endif

#Define droid flag if application is droid
ifeq ($(APP), droid)
COMPONENT_CC_DEFINES+=DROID_DEBUG
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

# Defines Generic to platform for this component
#*********************************************************
COMPONENT_CC_DEFINES+=TRECK_USED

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

ifeq ($(DEBUG_LEVEL_channel_change_analysis), level1)
COMPONENT_CC_DEFINES+=BOOT_UP_PERFORMANCE_LEVEL1
endif

ifeq ($(LS_MLS_D), on)
COMPONENT_CC_DEFINES+=LIVESTREAMING_MILESTONE_DEBUG
endif

##### Feature Specific Defines for this component #######
#*********************************************************

# FEATURE_ALL started
ifeq ($(FEATURE_ALL), on)

COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_XMLDOM_PARSER

# Else of Feature All
else

# IVG Support Releated
#*************************************************
ifeq ($(strip $(FEATURE_IVG_BMAIL_STUBS)), used)
COMPONENT_CC_DEFINES+=IVG_BMAIL_STUBS
endif
ifeq ($(strip $(FEATURE_IVG_CHECK_PIN)), used)
COMPONENT_CC_DEFINES+=CHECK_PIN
endif
ifeq ($(strip $(FEATURE_IVG_GETCAPABILITIES_SUPPORT)), used)
COMPONENT_CC_DEFINES+=IVG_GETCAPABILITIES_SUPPORT
endif
ifeq ($(strip $(FEATURE_IVG_PHASE5)), used)
COMPONENT_CC_DEFINES+=PHASE5
endif
ifeq ($(strip $(FEATURE_IVG_CAQUERY)), used)
COMPONENT_CC_DEFINES+=CAQUERY
endif
ifeq ($(strip $(FEATURE_IVG_GETUSERPROFILE_SUPPORT)), used)
COMPONENT_CC_DEFINES+=IVG_GETUSERPROFILE_SUPPORT
endif
ifeq ($(strip $(FEATURE_IVG_CA4ITV_STUBS)), used)
COMPONENT_CC_DEFINES+=IVG_CA4ITV_STUBS
endif
ifeq ($(strip $(FEATURE_IVG_GETURIDATA)), used)
COMPONENT_CC_DEFINES+=GETURIDATA
endif
ifeq ($(strip $(FEATURE_IVG_SSF_STUBS)), used)
COMPONENT_CC_DEFINES+=IVG_SSF_STUBS
endif

######## ENG_IEX_LOGS : START
ifeq ($(DEBUG_LOG_IEX_LOGGER), used)
COMPONENT_CC_DEFINES+=ENG_IEX_LOGS
endif
########### ENG_IEX_LOGS : END


#Offline Communication related
#*************************************************

# defining the max number of offline messages that can be accomodated in the cmm heap...
ifdef CUSTOM_MAX_NUMBER_OFFLINE_MESSAGES
COMPONENT_CC_DEFINES+=CUSTOM_MAX_NUMBER_OFFLINE_MESSAGES=$(strip $(PLATFORM_CUSTOM_MAX_NUMBER_OFFLINE_MESSAGES))
endif

# defining the max cmm memory that can be allocated for offline messages..
ifdef CUSTOM_MAX_OFFLINE_MSG_MEMORY_SIZE
COMPONENT_CC_DEFINES+=CUSTOM_MAX_OFFLINE_MSG_MEMORY_SIZE=$(strip $(PLATFORM_CUSTOM_MAX_OFFLINE_MSG_MEMORY_SIZE))
endif


# APP_SIGNING Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_APPLICATION_SIGNING)))
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
endif

#If the switch is enabled then , Graphics will not close down completley
ifeq ($(strip $(FEATURE_EPG_FREEZE_ON_ITV_TRANSITION)),used)
COMPONENT_CC_DEFINES+=GRAPHICS_ALWAYS_ACTIVE
endif

#*********************************************************
# Socket Support
#*************************************************
ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif

ifeq (used, $(strip $(FEATURE_PSTN_CALLBACK)))
COMPONENT_CC_DEFINES+= FEATURE_PSTN_CALLBACK
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif

ifeq (used, $(strip $(FEATURE_XMLDOM_PARSER)))
COMPONENT_CC_DEFINES+= FEATURE_XMLDOM_PARSER
endif

endif 

ifneq ($(strip $(FEATURE_BDOM)), unused)
COMPONENT_CC_DEFINES+= FEATURE_BDOM
endif



ifneq ($(strip $(FEATURE_IVG)), unused)
COMPONENT_CC_DEFINES+=FEATURE_IVG
endif

ifeq (used, $(strip $(FEATURE_SERVERSOCKET_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_SERVERSOCKET_SUPPORT
endif


#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../system/code
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_iengine)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
ifeq ($(strip $(FEATURE_XMLDOM_PARSER)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_iengine)/../code/ixml/code/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_iengine)/../code/ixml/include
endif

ifeq ($(strip $(FEATURE_GRAPHICS_DV2)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../gfx/code
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../gui/code
endif
ifeq ($(strip $(FEATURE_GRAPHICS_DV3)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/../zlib/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/../libpng/include
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq ($(XDEBUG), ON)
ifeq ($(BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+= FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
else
ifeq ($(NDS_BUILD_TYPE), debug)
ifeq ($(BUILD_TYPE), debug_selected)
COMPONENT_CC_DEFINES+= FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
endif
endif
endif
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
    
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


