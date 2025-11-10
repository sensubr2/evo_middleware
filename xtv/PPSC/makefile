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
#  Author       :  
#  Type of file :  makefile
#  Description  :  Makefile to compile Containers, METADATA SERVICES component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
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

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_OFFSET:=src

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := ppsc

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_dupm)
include src.mk

#*********************************************************
# If component is build in debug mode then enable debug
# level for MHC.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************
COMPONENT_CC_DEFINES:=LINT_ERRORS_ONLY=";"
COMPONENT_CC_DEFINES+=ENABLE_NPVR_SUPPORT
COMPONENT_CC_DEFINES+=LINT_RESTORE=";"
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
endif

#**********************************************************************
# Enable PPSC_ERROR_MOCK_ENABLED to error scenario
#**********************************************************************
ifeq ($(PPSC_ERROR_MOCK_ENABLED), ON)
COMPONENT_CC_DEFINES+=PPSC_ERROR_MOCK_ENABLED
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

