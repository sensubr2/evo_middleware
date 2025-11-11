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
#  Description  :  Script to compile catalog component C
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


#**************************************************************************
# Check for middleware type and perform action. This should be given as
# command line parameter or provide in the parent make file of the project.
#
# Note: This value shall be available to MHC as well as to all the clients
# of MHC during compilation because will affect the include path.
#**************************************************************************
#This is to get the directory path listing for the different components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#************************************************************************
# This is to get the directory path listing for the different components
#************************************************************************

COMPONENTS_DIR:= $(NDS_ROOT)/components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_metadata_aggregator)/libraries.mk
include src.mk

#*********************************************************
# Include paths for this component.
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_metadata_aggregator)/metadata_db_manager/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_metadata_aggregator)/metadata_util/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_metadata_db_manager)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_metadata_aggregator)/metadata_agent/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/
#*********************************************************
# Component definess
#*********************************************************
COMPONENT_CC_DEFINES:=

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
# If component is build in debug mode then enable debug
# level for MHC.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
#COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=8
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

ifeq ($(FEATURE_MRDVR_SRS_CLIENT), used)
COMPONENT_CC_DEFINES+=MRDVR_ZAPPER_CLIENT
COMPONENT_CC_DEFINES+=RESTRICT_AGGREGATOR_TO_SINGLE_SERVER
COMPONENT_CC_DEFINES+=MA_DB_ENABLE_TMPFS_MOUNT
endif

#safec lib include path
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ciscosafec)

#**************************
# Include MHC source files
#**************************
include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated.
#*********************************************************
COMPONENT_NAME:= metadata_db_manager

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
