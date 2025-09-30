#############################################################################
#  Copyright (c) 2010  : NDS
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
#  Description  :  Script to compile information_services WIFI_HELPER library component C
#                  sources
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

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=wifi_helper

ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk ] && echo exists))
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
endif

include src.mk
#include config/src.mk
#include config/wext/src.mk
#include config/nl80211/src.mk
#include enc/src.mk
#include eap/src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := PATH_MAX=256

ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
	COMPONENT_CC_DEFINES += WIFI_HELPER_DEBUG
    COMPONENT_CC_DEFINES += ENABLE_LOGGING
    COMPONENT_CC_DEFINES += ENABLE_DEBUG_LOGGING
endif

#todo: this should be automaticly defined by system composite, remove this when this is done by systemcomposite
ifneq (,$(filter WIFI_SUPPORT, $(FUSION_PROFILE_DEFINES)))
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
	COMPONENT_CC_DEFINES += FUSION_WIFI_SUPPORTED
endif
endif

ifneq (,$(filter WIFI_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
	COMPONENT_CC_DEFINES += FUSION_WIFI_SUPPORTED
endif
endif

ifeq (FLIP,$(findstring FLIP, $(NDS_PLATFORM)))
	COMPONENT_CC_DEFINES += WIFI_PLATFORM_FLIP
endif

ifneq (,$(filter WIFI_HELPER_SCAN_ITERATIONS, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_CC_DEFINES += WIFI_HELPER_SCAN_ITERATIONS
endif

# If the scan results are inconsistent or 5GHz APs are not listed between scan iterations, then include 
# -DWIFI_HELPER_SCAN_DELAY flag to add additional sleep before extracting the APs scan detils from the driver
ifneq (,$(filter WIFI_HELPER_SCAN_DELAY, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_CC_DEFINES += WIFI_HELPER_SCAN_DELAY
endif

ifeq (OPENSSL_SUPPORT,$(findstring OPENSSL_SUPPORT, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_CC_DEFINES += WIFI_OPENSSL_SUPPORT
else
	COMPONENT_CC_DEFINES += WIFI_ENC_FN_STUBS
endif

ifneq (,$(filter WIFI_COUNTRY_REGION_CODE, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_CC_DEFINES += WIFI_COUNTRY_REGION_CODE="\"$(WIFI_COUNTRY_REGION_CODE)\""
endif

ifneq (,$(filter WIFI_DONGLE, $(FUSION_PROFILE_DEFINES)))
    $(warning "WIFI_DONGLE=$(WIFI_DONGLE)")
    ifeq (CELENO, $(findstring CELENO, $(FUSION_PROFILE_DEFINES)))
        $(warning "WIFI_DONGLE_CELENO -> Enabled")    
        COMPONENT_CC_DEFINES += WIFI_DONGLE_CELENO
    endif

    ifeq (BROADCOM, $(findstring BROADCOM, $(FUSION_PROFILE_DEFINES)))
        $(warning "WIFI_DONGLE_BROADCOM -> Enabled")
        COMPONENT_CC_DEFINES += WIFI_DONGLE_BROADCOM
        COMPONENT_CC_DEFINES += WIFI_WPS_SUPPORT
    endif
else
    $(warning WIFI_DONGLE not defined -> Both WIFI_DONGLE_CELENO,WIFI_DONGLE_BROADCOM enabled!!)
    COMPONENT_CC_DEFINES += WIFI_DONGLE_CELENO
    COMPONENT_CC_DEFINES += WIFI_DONGLE_BROADCOM
    COMPONENT_CC_DEFINES += WIFI_WPS_SUPPORT
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= inc/
COMPONENT_INCLUDE_PATHS+= ../inc/

ifeq (OPENSSL_SUPPORT,$(findstring OPENSSL_SUPPORT, $(FUSION_PROFILE_DEFINES)))
COMPONENT_INCLUDE_PATHS+= thirdparty/openssl
COMPONENT_INCLUDE_PATHS+= thirdparty/openssl/include/openssl
endif

COMPONENT_INCLUDE_PATHS+= config/wext_brcm/include

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################



