#############################################################################
#  Copyright (c) 2009  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile USB_HELPER library component C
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
COMPONENT_NAME := hotplug_helper
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk ] && echo exists))
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
endif



#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# Compiler defines for this component
#*********************************************************

# Ensure PLATFORMS_TOOLS_ROOT exists (set to VOB_ROOT if it doesn't already exist)
ifeq (,$(PLATFORMS_TOOLS_ROOT))
   PLATFORMS_TOOLS_ROOT:=$(VOB_ROOT)
endif

HELPERS_CONFIG_PATH := 

ifeq ($(MIDDLEWARE), core)
HELPERS_CONFIG_PATH += $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/helpers_config.mk
else
HELPERS_CONFIG_PATH += $(PLATFORMS_TOOLS_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/helpers_config.mk
endif

LOCAL_MSG :=FUSION_PROFILE_DEFINES in the path $(FUSION_PROFILE_DEFINES)
$(call WARNING,LOCAL_MSG)


#check for the presence of helpers_config.mk
LOCAL_MSG := Looking for the helpers_config.mk in the path $(HELPERS_CONFIG_PATH)
$(call WARNING,LOCAL_MSG) 

ifneq (,$(wildcard $(HELPERS_CONFIG_PATH)))
  include $(HELPERS_CONFIG_PATH)  
  LOCAL_MSG := helpers_config.mk found in the path $(HELPERS_CONFIG_PATH)
  $(call WARNING,LOCAL_MSG)  
  LOCAL_MSG := HELPER_CUSTOMIZATION_DEFINES defined in the helpers_config.mk is : $(HELPER_CUSTOMIZATION_DEFINES)
  $(call WARNING,LOCAL_MSG) 
else
	HELPER_CUSTOMIZATION_DEFINES := 
	ifneq (, $(FUSION_PROFILE_DEFINES))
	ifneq (,$(filter HOTPLUG_SUPPORT, $(FUSION_PROFILE_DEFINES)))
    	ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
	ifneq (FLIP, $(findstring FLIP, $(NDS_PLATFORM)))
		HELPER_CUSTOMIZATION_DEFINES += HOTPLUG_SUPPORTED
	endif
	endif
	endif
	else
	ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
	ifneq (FLIP, $(findstring FLIP, $(NDS_PLATFORM)))
	        HELPER_CUSTOMIZATION_DEFINES += HOTPLUG_SUPPORTED
	endif
	endif
	endif
	LOCAL_MSG := helpers_config.mk not found : default HELPER_CUSTOMIZATION_DEFINES = $(HELPER_CUSTOMIZATION_DEFINES)
        $(call WARNING,LOCAL_MSG) 
endif 

COMPONENT_CC_DEFINES :=
COMPONENT_CC_DEFINES += $(HELPER_CUSTOMIZATION_DEFINES)
COMPONENT_CC_DEFINES += AUTO_UNBIND_SUPPORT

ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
	COMPONENT_CC_DEFINES += HOTPLUG_HELPER_DEBUG
endif

#For evolution projects
ifeq ($(strip $(NDS_BUILD_TYPE)),debug)
    COMPONENT_CC_DEFINES += HOTPLUG_HELPER_DEBUG      # to activate traces
endif

ifeq ($(MIDDLEWARE), core)	
	COMPONENT_CC_DEFINES += COLD_UNPLUG_DEVICES_SUPPORT
endif

#Support for PACE Y-Cable HDD 
ifeq ($(NDS_PLATFORM),SKYD_PACE866S_BCM7335_LNUX_01)
	COMPONENT_CC_DEFINES += HOTPLUG_PACE_HID_CUSTOMIZATION
	COMPONENT_CC_DEFINES += PACE_Y_CABLE_HDD_SUPPORT
endif

ifeq ($(NDS_PLATFORM),SKYD_PACE_ST7405_LNUX_01)
	COMPONENT_CC_DEFINES += HOTPLUG_PACE_HID_CUSTOMIZATION
	COMPONENT_CC_DEFINES += PACE_Y_CABLE_HDD_SUPPORT
endif

ifeq ($(NDS_PLATFORM),HMX_BCM_MIPS4K_LNUX_EPVRSAT_01)
	COMPONENT_CC_DEFINES += HOTPLUG_PACE_HID_CUSTOMIZATION
	COMPONENT_CC_DEFINES += PACE_Y_CABLE_HDD_SUPPORT
endif

ifeq ($(NDS_PLATFORM),HMX_BCM_MIPS4K_LNUX_EPVRCAB_01)
	COMPONENT_CC_DEFINES += HOTPLUG_PACE_HID_CUSTOMIZATION
	COMPONENT_CC_DEFINES += PACE_Y_CABLE_HDD_SUPPORT
endif

COMPONENT_CC_DEFINES += _HOTPLUG_PLATFORM=\"$(NDS_PLATFORM)\"
COMPONENT_CC_DEFINES += _HOTPLUG_HELPER_DEBUG=\"$(findstring HOTPLUG_HELPER_DEBUG,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _HOTPLUG_PACE_HID_CUSTOMIZATION=\"$(findstring HOTPLUG_PACE_HID_CUSTOMIZATION,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _PACE_Y_CABLE_HDD_SUPPORT=\"$(findstring PACE_Y_CABLE_HDD_SUPPORT,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _HOTPLUG_COLD_UNPLUG_DEVICES_SUPPORT=\"$(findstring COLD_UNPLUG_DEVICES_SUPPORT,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _HOTPLUG_AUTO_UNBIND_SUPPORT=\"$(findstring AUTO_UNBIND_SUPPORT,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _HOTPLUG_FUSION_HOTPLUG_SUPPORTED=\"$(findstring FUSION_HOTPLUG_SUPPORTED,$(COMPONENT_CC_DEFINES))\"

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=

COMPONENT_INCLUDE_PATHS+= .
COMPONENT_INCLUDE_PATHS+= ../inc
COMPONENT_INCLUDE_PATHS+= inc

#MSCQ1724721: Enhance the Hotplug Helper makefile to add the CDI_INC  include path for Evo projects
ifeq ($(MIDDLEWARE), core)	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
endif

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
