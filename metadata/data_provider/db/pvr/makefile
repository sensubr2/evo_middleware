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

#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS :=

ifeq ($(BUILD_UNIT_TEST), yes)
COMPONENT_SOURCE_LIBRARIES += pvr_test
endif
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/db/db_libraries.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

ifeq (debug, $(NDS_BUILD_TYPE))
  ifneq (1, $(PVR_DEBUG_LEVEL))
    ifneq (2, $(PVR_DEBUG_LEVEL))
      ifneq (3, $(PVR_DEBUG_LEVEL))
        ifneq (4, $(PVR_DEBUG_LEVEL))
          ifneq (5, $(PVR_DEBUG_LEVEL))
            ifneq (6, $(PVR_DEBUG_LEVEL))
              ifneq (7, $(PVR_DEBUG_LEVEL))
                ifneq (8, $(PVR_DEBUG_LEVEL))
                  ifneq (9, $(PVR_DEBUG_LEVEL))
                    PVR_DEBUG_LEVEL:=0
                  endif
                endif
              endif
            endif
          endif
        endif
      endif
    endif
  endif
else
  PVR_DEBUG_LEVEL:=0
endif

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=pvr

#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES :=
COMPONENT_CC_DEFINES+=PVR_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
ifneq ($(PVR_DEBUG_LEVEL), 0)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
endif

ifeq ($(FEATURE_USB_XTVLITE), used)
COMPONENT_CC_DEFINES+= FEATURE_USB_XTVLITE
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
COMPONENT_CC_DEFINES+= EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
endif

ifeq (used, $(strip $(FEATURE_IP_PDL)))
COMPONENT_CC_DEFINES+= FEATURE_IP_PDL
endif

#########################
# SAM SUPPORT #
#########################
ifeq ($(FEATURE_SAM),used)
COMPONENT_CC_DEFINES+=SAM_USED
endif

ifeq ($(FEATURE_ENC), used)
COMPONENT_CC_DEFINES+=ENABLE_FEATURE_ENC
endif

ifeq ($(BOX_TYPE), zapper)
COMPONENT_CC_DEFINES+=STB_ZAPPER
COMPONENT_CC_DEFINES+=BROWSER_RSCID_STUBS
COMPONENT_CC_DEFINES+=FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_SYNC_AND_GO)))
COMPONENT_CC_DEFINES+= ENABLE_SYNC_AND_GO
endif

ifeq (used, $(strip $(FEATURE_VWS_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_VWS_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_REF_API_SUPPORT
endif

# DP_MEM_TRACE should be enabled only in debug build
# to trace memory usage of data_provider component
ifeq ($(DP_MEM_TRACE),used)
COMPONENT_CC_DEFINES+=DP_MEM_TRACE
endif

#Operator initiated remote booking
ifeq (used, $(strip $(FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)))
COMPONENT_CC_DEFINES+= FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
endif

ifeq ($(FEATURE_EXTENDED_MHSI_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_EXTENDED_MHSI_SUPPORT
endif

#**********************************************************************
# Enable DP_JSON_D to measure the performance of PPM planner db loading
#**********************************************************************
ifeq ($(DP_JSON_D), ON)
COMPONENT_CC_DEFINES+=DP_JSON_PERFORMANCE_DEBUG
endif

ifeq ($(FEATURE_INFINITE_UX_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_INFINITE_UX_SUPPORT
endif

ifeq ($(FEATURE_PROCESS_PRIVILEGE),used)
COMPONENT_CC_DEFINES+=ENABLE_PROCESS_PRIVILEGE
endif

ifeq ($(FEATURE_VOD_DLD_SUPPORT),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_http_client)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/nwm/inc
endif

ifeq ($(FEATURE_VOD_DLD_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_VOD_DLD_SUPPORT
COMPONENT_CC_DEFINES+=RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


