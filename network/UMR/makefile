#############################################################################
#  Copyright (c) 2011  : NDS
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
#  Description  :  Script to compile  Global Search Aggregator library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: Sujit P $$Date: 26/11/2011 13:02:17 $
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
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
        UMR_MIDDLEWARE:=fusion
else
        COMPONENTS_DIR:= $(NDS_ROOT)/components
	SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_UMR)
	UMR_MIDDLEWARE:=evolution
endif

SOURCE_OFFSET:=src
TEST_OFFSET:=test/src

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#**************************************************************************
# If component is build in debug mode then enable default
# debug level for MHC. This needs to exported while
# compiling MHC source files in debug mode.
# Default value for this is '0'.
# Debug levels for MHC are
#       0. No severity is required.
#       1. Anything from which the STB cannot recover.
#       2. Critical errors from which there is no recovery code.
#       3. Intended for errors from which the component can recover.
#       4. Should be used for any unexpected flow.
#       5. To report major events in normal flow.
#       6. Exit level.
#       7. Entry level.
#       8. For return status.
#       9. For checking parameters.
#
#For setting the debug level at debug mode, DIAG_DEBUG_LEVEL value has
#to set at compilation time.
#**************************************************************************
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

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := umr

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=

# This configuration defines will be used only in Evolution.
ifneq ($(NDS_BUILD_SYSTEM), FUSION)

endif

#*********************************************************
# If component is build in debug mode then enable debug
# level for MHC.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
#COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
COMPONENT_CC_DEFINES+=ENABLE_UMR_DEBUG
COMPONENT_CC_DEFINES+=ENABLE_CORE_DBG
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_umr)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_umr)/test/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_umr)/cunit/code
#Below umr mock is used only for unit testing
#COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/UMR/mock/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_network_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_treck)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_upnp)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_SSM_UPNP)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/src/upnp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=
COMPONENT_CC_DEFINES+=LINT_RESTORE=
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

