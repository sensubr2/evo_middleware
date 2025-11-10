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
#  Description  :  Script to compile App Proc library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: Nitin Soni $$Date: 2012/03/21 18:08:00 $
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
$(warning ============ *****************=<$(LIBRARIES_MAKEDIR_VoiceInputManager)> *********************** =============)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_VoiceInputManager)
SOURCE_OFFSET:=src/
FFV_SOURCE_OFFSET:=ffvmanager/src/


#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := VoiceInputManager

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=XFFV_DEBUG
endif

ifeq (debug_selected, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=XFFV_DEBUG
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_systemcommon)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ffv_process)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_utilities_helper_osi_api)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_VoiceInputManager)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_VoiceInputManager)/ffvmanager/lib/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_VoiceInputManager)/ffvmanager/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_VoiceInputManager)/ffvmanager/src/audiohelper/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_VoiceInputManager)/ffvmanager/src/echohelper/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_VoiceInputManager)/ffvmanager/src/ffvipc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_VoiceInputManager)/ffvmanager/src/debug/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)

COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+=SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
endif
include src.mk
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

