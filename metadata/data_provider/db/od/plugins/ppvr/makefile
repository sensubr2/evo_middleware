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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile PVR component of EMD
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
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
#COMPONENTS_DIR := ../../..
COMPONENTS_DIR:= $(NDS_ROOT)/components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/db/db_libraries.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=ppvr_plugin

ifeq ($(FEATURE_USB_XTVLITE), used)
COMPONENT_CC_DEFINES+= FEATURE_USB_XTVLITE
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
COMPONENT_CC_DEFINES+= EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
endif

ifeq ($(BOX_TYPE), zapper)
COMPONENT_CC_DEFINES+=STB_ZAPPER
COMPONENT_CC_DEFINES+=BROWSER_RSCID_STUBS
COMPONENT_CC_DEFINES+=FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (debug, $(NDS_BUILD_TYPE))
ifndef $(PVR_DEBUG_LEVEL)
PVR_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=PVR_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
endif

ifeq (debug_selected, $(NDS_BUILD_TYPE))
ifndef $(PVR_DEBUG_LEVEL)
PVR_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=PVR_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
endif

ifeq ($(IGNORE_UNSUPPORTED_GSA_PARAMS), used)
COMPONENT_CC_DEFINES+=GSA_DVR_PLUGIN_IGNORE_UNSUPPORTED_GSA_PARAMS
endif

# DP_MEM_TRACE should be enabled only in debug build
# to trace memory usage of data_provider component
ifeq ($(DP_MEM_TRACE),used)
COMPONENT_CC_DEFINES+=DP_MEM_TRACE
endif
ifeq ($(FEATURE_MEDIA_URI_STORAGE_IN_DISK),used)
COMPONENT_CC_DEFINES+=MEDIA_URI_STORAGE_IN_DISK
endif

#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES :=

#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS :=

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


