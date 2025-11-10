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
#  Description  :  builder of RMF Server library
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
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_DIR  := $(NDS_ROOT)/components
COMPONENT_NAME := rnc_gen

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
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

# This include must be right after the component name
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
endif

include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/$(RNC_MK_MW)/rnc_cfg.mk

ifeq (true, $(strip $(ENABLE_XCL_SSL_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_XCL_SSL_SUPPORT
endif

ifeq ($(FEATURE_LINEAR_DAI), used)
COMPONENT_CC_DEFINES+=RNC_WITH_CLEAR_PAM_MESSAGE_ONLY
endif

ifeq ($(FEATURE_DAI_SDK), used)
COMPONENT_CC_DEFINES+=RNC_WITH_CLEAR_PAM_MESSAGE_ONLY
endif

### BEGIN_IRIS_DATA_TMS_PAM
### PURPOSE: To configure RNC with clear PAM message only define for IRIS.
ifeq ($(IRIS_DATA_TMS_PAM), used)
COMPONENT_CC_DEFINES+=RNC_WITH_CLEAR_PAM_MESSAGE_ONLY
endif
### END_IRIS_DATA_TMS_PAM

NDS_CODE_ORIGIN=TI

#*********************************************************
# List of make config flags
#*********************************************************


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************
include common_defs.mk

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_REF_API_SUPPORT
endif

#By default JSPA schema is used in RNC component for notifications.
#Below feature should be used to enable REF schema and this is being supported for signal status and CA errors.
ifeq ($(FEATURE_RNC_REF_SCHEMA_SUPPORT),used)
COMPONENT_CC_DEFINES+= ENABLE_RNC_REF_SCHEMA_SUPPORT
endif

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/xcl/
COMPONENT_INCLUDE_PATHS += $(SPESHIAL_4_TEST_INCLUDE_PATH)
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/xcl/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/evo/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_network_wrap)
ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)/../src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
endif
ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/ns_libraries.mk
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/libraries.mk

endif
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ATM/inc

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


