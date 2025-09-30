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
COMPONENT_NAME := usb_helper
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

#MSCQ1839669 : Support building with separate platforms tree
# Ensure PLATFORMS_TOOLS_ROOT exists (set to VOB_ROOT if it doesn't already exist)
ifeq (,$(PLATFORMS_TOOLS_ROOT))
   PLATFORMS_TOOLS_ROOT:=$(VOB_ROOT)
endif

ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk ] && echo exists))
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
endif



#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#check if this make should build the usb_helper lib for supported platform
#ifeq (HOTPLUG, $(filter HOTPLUG, $(FUSION_PROFILE_OPTIONS)))
#	ifneq ($(NDS_PLATFORM), SAM_BCM_MIPS4K_LNUX_DARWIN_02)
#		ifneq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
#			$(error ERROR: Platform not supported)
#		endif
#	endif
#endif

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := PATH_MAX=256


HELPERS_CONFIG_PATH := 

ifeq ($(MIDDLEWARE), core)
HELPERS_CONFIG_PATH += $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/helpers_config.mk
else
HELPERS_CONFIG_PATH += $(PLATFORMS_TOOLS_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/helpers_config.mk
endif

#check for the presence of helpers_config.mk
LOCAL_MSG := Looking for the helpers_config.mk in the path $(HELPERS_CONFIG_PATH)
$(call WARNING,LOCAL_MSG) 


LOCAL_MSG :=FUSION_PROFILE_DEFINES in the path $(FUSION_PROFILE_DEFINES)
$(call WARNING,LOCAL_MSG)
  
ifneq (,$(wildcard $(HELPERS_CONFIG_PATH)))
  include $(HELPERS_CONFIG_PATH)  
  LOCAL_MSG := helpers_config.mk found in the path $(HELPERS_CONFIG_PATH)
  $(call WARNING,LOCAL_MSG)  
else	
	HELPER_CUSTOMIZATION_DEFINES := 	
	ifneq (, $(FUSION_PROFILE_DEFINES))	 
	ifneq (,$(filter HOTPLUG_SUPPORT, $(FUSION_PROFILE_DEFINES)))
    ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
	ifneq (FLIP, $(findstring FLIP, $(NDS_PLATFORM)))
		HELPER_CUSTOMIZATION_DEFINES += USB_SUPPORTED
		
	ifeq ($(MIDDLEWARE), core)	
		HELPER_CUSTOMIZATION_DEFINES += SKIP_UNBIND_OF_USB_MSD_DEVICES
	endif
	endif
	endif
	endif
	
	ifneq (,$(filter USB_SUPPORT, $(FUSION_PROFILE_DEFINES)))
    ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
	ifneq (FLIP, $(findstring FLIP, $(NDS_PLATFORM)))
		HELPER_CUSTOMIZATION_DEFINES += USB_SUPPORTED
	ifeq ($(MIDDLEWARE), core)	
		HELPER_CUSTOMIZATION_DEFINES += SKIP_UNBIND_OF_USB_MSD_DEVICES
	endif
	endif
	endif
	endif
	else	
	ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
	ifneq (FLIP, $(findstring FLIP, $(NDS_PLATFORM)))
	HELPER_CUSTOMIZATION_DEFINES += USB_SUPPORTED
	endif
	endif
	endif
	LOCAL_MSG := helpers_config.mk not found : default HELPER_CUSTOMIZATION_DEFINES = $(HELPER_CUSTOMIZATION_DEFINES)
    $(call WARNING,LOCAL_MSG) 
endif  	



ifeq ($(MIDDLEWARE), core)
HELPER_CUSTOMIZATION_DEFINES += SKIP_UNBIND_OF_USB_MSD_DEVICES
endif

LOCAL_MSG := HELPER_CUSTOMIZATION_DEFINES = $(HELPER_CUSTOMIZATION_DEFINES)
$(call WARNING,LOCAL_MSG)

COMPONENT_CC_DEFINES += $(HELPER_CUSTOMIZATION_DEFINES)
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
	COMPONENT_CC_DEFINES += USB_HELPER_DEBUG
    COMPONENT_CC_DEFINES += ENABLE_LOGGING
    COMPONENT_CC_DEFINES += ENABLE_DEBUG_LOGGING
endif

ifeq ($(NDS_BUILD_TYPE), debug)
    COMPONENT_CC_DEFINES += USB_HELPER_DEBUG
    COMPONENT_CC_DEFINES += ENABLE_LOGGING
    COMPONENT_CC_DEFINES += ENABLE_DEBUG_LOGGING
endif

#include the src.mk now
include src.mk

#MSCQ1956898 : WP3127-SKYD : Removing the workaround to control the external disk driver LED.
#ifeq ($(filter-out HMX_BCM_MIPS4K_LNUX_EPVRCAB_01 SKYD_PACE_ST7405_LNUX_01  SKYD_PACE866S_BCM7335_LNUX_01 \
#HMX_BCM_MIPS4K_LNUX_EPVRSAT_01, $(NDS_PLATFORM)),)
#	COMPONENT_CC_DEFINES += SKYD_HDD_LED_MANAGEMENT	
#endif

#MSCQ1486636 - Invoke libusb Makefile to compile libusb when USB Helper is compiled (only for Fusion builds)
ifneq ($(MIDDLEWARE), core)
#we do not want libusb to be compiled for STBS and FLIP
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
ifneq (FLIP, $(findstring FLIP, $(NDS_PLATFORM)))
install:: run_libusb
all:: run_libusb
endif
endif
endif
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= .
COMPONENT_INCLUDE_PATHS+= libusb
COMPONENT_INCLUDE_PATHS+= libusb/os
COMPONENT_INCLUDE_PATHS+= ../inc
COMPONENT_INCLUDE_PATHS+= inc

#MSCQ1724723: Enhance the USB Helper makefile to add the CDI_INC  include path for Evo projects
ifeq ($(MIDDLEWARE), core)	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
endif


#*********************************************************************************
# Build dependent open source library libusb
# will be dynamically linked to the process in addition to usb_helper library
#*********************************************************************************
ifneq ($(MIDDLEWARE), core)
#we do not want libusb to be compiled for STBS and FLIP
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
ifneq (FLIP, $(findstring FLIP, $(NDS_PLATFORM)))
run_libusb:
	$(MAKE) -$(CCASE_MAKEFLAGS) NDS_LINK_TYPE_usb=shared  PROJECT_SHARED_LIBS=usb --directory=$(NDS_ROOT)/components/$(LIBRARIES_DIR_usb) $(MAKE_ARGS)

COMPONENT_SOURCE_LIBRARIES += $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/dyn/components/$(LIBRARIES_DIR_usb)/libusb.so
COMPONENT_PREBUILT_OBJECTS += $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/dyn/components/$(LIBRARIES_DIR_usb)/libusb.so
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
