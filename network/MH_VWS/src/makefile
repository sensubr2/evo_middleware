#############################################################################
#  Copyright (c) 2013  : Cisco Systems, Inc.
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Systems, Inc. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile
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
#  Name                                Description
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

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
# Fusion Source
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_NAME:=darwin_vws
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
COMPONENT_NAME:=vws
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
endif

COMPONENTS_DIR:=$(NDS_ROOT)/components

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include src.mk
export VWS_ROOT = darwin_platform_components/darwin_vws/src
else
export VWS_ROOT = $(LIBRARIES_MAKEDIR_vws)
endif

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

COMPONENT_SOURCE_LIBRARIES :=

ifneq ($(BUILD_UNIT_TEST), yes)
COMPONENT_SOURCE_LIBRARIES += vws_core
endif

COMPONENT_SOURCE_LIBRARIES += vws_platform

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_vws/inc
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwsc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwsc)/../src/inc
ifeq ($(USE_EMAKE), YES)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_vws)/libraries.mk
endif

ifeq (used, $(strip $(FEATURE_CLOUD_LOGGER)))
COMPONENT_CC_DEFINES+=ENABLE_CLOUD_LOGGING
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cloudlogger_client)
endif

endif

ifeq ($(USE_ATG_MEMCHECK),YES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/src/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/src/hlp
endif

ifeq (used, $(strip $(FEATURE_SESSION_GUARD)))
COMPONENT_CC_DEFINES+= SESSION_GUARD_ENABLED
ifeq (used, $(strip $(FEATURE_CSDS_SUPPORT)))
COMPONENT_CC_DEFINES+= CSDS_SUPPORT_ENABLED
endif
endif

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

