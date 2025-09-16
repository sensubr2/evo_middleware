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
#  Description  :  Script to compile Rasp High component C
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
COMPONENTS_DIR := ../..
include src.mk
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := rhl
#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := RASP_BUILD_INC_XTVSERV RASP_BUILD_LEGACY STBS 
COMPONENT_CC_DEFINES_DEBUG := 

#In case rasp mock should be used - remove the comment from the next line
#COMPONENT_CC_DEFINES += MOCK_RASP_DEFINED

#(syntax: checking if found string is NOT equal to empty string)
#define RASP_STUB_ES_PES_INDEXING only if XTVSER_FEATURE_MDI_ES_PES_INDEXING is present in project_defines
ifneq ($(findstring XTVSER_FEATURE_MDI_ES_PES_INDEXING,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += RASP_STUB_ES_PES_INDEXING
endif
# Note : Since below api is not required to called as siuggested by verifier team as 
# RASP OS call routed now through Ucos rather than verifier 
#(syntax: checking if found string is NOT equal to empty string)
#define RASP_INIT_PORTING_LAYER  only if XTVSER_ENABLE_PORTING_LAYER  is present in project_defines
#ifneq ($(findstring XTVSER_ENABLE_INIT_PORTING_LAYER,${PROJECT_DEFINES}),)
#COMPONENT_CC_DEFINES += RASP_INIT_PORTING_LAYER
#endif


ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif

ifeq ($(NDS_PLATFORM),mbot)
COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS := ../inc . $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += ${COMPONENTS_DIR}/$(LIBRARIES_INCDIR_CDI)
ifeq ($(LABRAT),TRUE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rhl/test/labrat/rasp_lrt/export
endif

#For FOSH - overriding COMPONENT_INCLUDE_PATHS
ifneq ($(findstring PROJECT_FOSH_APP_IDENTIFIER,${PROJECT_DEFINES}),)
COMPONENT_INCLUDE_PATHS := ${COMPONENTS_DIR}/xtvfs/inc
COMPONENT_INCLUDE_PATHS += ${COMPONENTS_DIR}/FOSH/FUSIONOS_XTV_TESTS/inc
COMPONENT_INCLUDE_PATHS += ${COMPONENTS_DIR}/FOSH/FUSIONOS_XTV_TESTS/xtvser/inc
COMPONENT_INCLUDE_PATHS += ${COMPONENTS_DIR}/FOSH/FUSIONOS_XTV_TESTS/xtvser/rasphigh/inc
COMPONENT_INCLUDE_PATHS += ${COMPONENTS_DIR}/FOSH/FUSIONOS_XTV_TESTS/xtvser/rasphigh/export
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


