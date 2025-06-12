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

include src.mk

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
#TODO remove this

ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
	COMPONENT_CC_DEFINES += USB_HELPER_DEBUG
    COMPONENT_CC_DEFINES += ENABLE_LOGGING
    COMPONENT_CC_DEFINES += ENABLE_DEBUG_LOGGING
endif

#todo: this should be automaticly defined by system composite, remove this when this is done by systemcomposite


ifneq (,$(filter HOTPLUG_SUPPORT, $(FUSION_PROFILE_DEFINES)))
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
    COMPONENT_CC_DEFINES += FUSION_HOTPLUG_SUPPORTED
ifneq ($(MIDDLEWARE), core)	
	COMPONENT_CC_DEFINES += AUTO_UNBIND_SUPPORT
endif
endif
endif


ifneq (,$(filter USB_SUPPORT, $(FUSION_PROFILE_DEFINES)))
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
	COMPONENT_CC_DEFINES += FUSION_HOTPLUG_SUPPORTED
ifneq ($(MIDDLEWARE), core)	
	COMPONENT_CC_DEFINES += AUTO_UNBIND_SUPPORT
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

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
