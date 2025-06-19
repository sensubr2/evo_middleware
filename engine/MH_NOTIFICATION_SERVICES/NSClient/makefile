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
#  Description  :  Script to compile NS library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: NAGENDRA K $$Date: 2018/09/17  $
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
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********Main source include file***************************************
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_notification_services)/ns_libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rnc_server)/common_defs.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := NSClient

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

ifeq (debug, $(NDS_BUILD_TYPE))
  ifneq (1, $(DIAG_DEBUG_LEVEL))
    ifneq (2, $(DIAG_DEBUG_LEVEL))
      ifneq (3, $(DIAG_DEBUG_LEVEL))
        ifneq (4, $(DIAG_DEBUG_LEVEL))
          ifneq (5, $(DIAG_DEBUG_LEVEL))
            ifneq (6, $(DIAG_DEBUG_LEVEL))
              ifneq (7, $(DIAG_DEBUG_LEVEL))
                ifneq (8, $(DIAG_DEBUG_LEVEL))
                  ifneq (9, $(DIAG_DEBUG_LEVEL))
                    DIAG_DEBUG_LEVEL:=0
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
  DIAG_DEBUG_LEVEL:=0
endif

ifeq (debug, $(NDS_BUILD_TYPE))
DIAG_DEBUG_LEVEL=9
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif
ifeq (used, $(strip $(FEATURE_THERMAL_SHUTDOWN)))
COMPONENT_CC_DEFINES+= ENABLE_THERMAL_SHUTDOWN
endif

ifeq (used, $(strip $(FEATURE_HMC_NWMGR_SUPPORTED)))
COMPONENT_CC_DEFINES+= FEATURE_HMC_NWMGR_SUPPORTED
endif

ifeq ($(FEATURE_XTV_TWO_STEP_INIT), used)
COMPONENT_CC_DEFINES+= FEATURE_XTV_TWO_STEP_INIT
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
endif

ifeq (used, $(strip $(FEATURE_PLUGGABLE_DEVICE)))
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq (used, $(strip $(FEATURE_USB_XTVLITE)))
COMPONENT_CC_DEFINES+= FEATURE_USB_XTVLITE
endif
ifeq (used, $(strip $(FEATURE_BMAIL)))
COMPONENT_CC_DEFINES+= FEATURE_BMAIL
endif

ifeq (used, $(strip $(FEATURE_DCSS_REPROGRAMMING)))
COMPONENT_CC_DEFINES+= FEATURE_DCSS_REPROGRAMMING
endif

ifeq (used, $(strip $(FEATURE_NETWORK_SCAN)))
COMPONENT_CC_DEFINES+= FEATURE_NETWORK_SCAN
endif

ifeq (used, $(strip $(FEATURE_GENERIC_QR_CODE_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_GENERIC_QR_CODE_ENCODE
endif

ifeq (used, $(strip $(FEATURE_CMAF_2_0)))
COMPONENT_CC_DEFINES+= FEATURE_CMAF_2_0
endif

##############################################################
#FEATURE_WATER_MARKING_SUPPORT FEATURE Support Related       #
# To support FEATURE_CIVOLUTION_ONE_STEP_WATERMARKING,       #
# make FEATURE_WATER_MARKING_SUPPORT=CIVOL_used in defines.mk#
##############################################################
ifeq (used, $(findstring used, $(FEATURE_WATER_MARKING_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_watermark)
COMPONENT_CC_DEFINES+=ENABLED_WATER_MARKING_SUPPORT
ifeq ($(strip $(FEATURE_WATER_MARKING_SUPPORT)),CIVOL_used)
COMPONENT_CC_DEFINES+=CIVOL_WATER_MARKING_USED
else
ifeq ($(strip $(FEATURE_WATER_MARKING_SUPPORT)),RWM_used)
COMPONENT_CC_DEFINES+=RWM_WATER_MARKING_USED
endif
endif
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/NS/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/NSClient/inc

ifeq (used, $(strip $(FEATURE_ANDROID_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_ANDROID_SUPPORT
endif

#************************************************************************
# Include Source makefile
#************************************************************************
ifeq (used, $(strip $(FEATURE_ANDROID_SUPPORT)))
ifneq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_SOURCE_LIBRARIES += Android
endif
endif

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
