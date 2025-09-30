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
#  Description  :  Script to compile information_services SIM library component C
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
COMPONENTS_DIR:=$(NDS_ROOT)/components

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=cmdc_test

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

include src.mk

#*********************************************************
# Set the NDS_CODE_ORIGIN variable
#*********************************************************
NDS_CODE_ORIGIN:=IN

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
COMPONENT_SOURCE_LIBRARIES:=cmdc
#ifeq (, $(findstring MEMMAN_USE_PRINTF, $(PROJECT_DEFINES)))
COMPONENT_SOURCE_LIBRARIES+=diag_log
#COMPONENT_SOURCE_LIBRARIES+=diag_svr
#endif
ifneq (,$(filter  HEP ,$(FUSION_PROFILE_DEFINES)))
COMPONENT_SOURCE_LIBRARIES+=test_cmdc_hep
endif
COMPONENT_SOURCE_LIBRARIES+=http
COMPONENT_SOURCE_LIBRARIES+=ssl
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemlocator
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=tools_cunit
ifneq (,$(filter  HEADEND_METADATA_CMDC_CMC ,$(FUSION_PROFILE_DEFINES)))
COMPONENT_SOURCE_LIBRARIES+=test_cmdc_v2
endif



#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:= \
$(COMPONENTS_DIR)/misc_libraries/cmdc/test/inc \
$(COMPONENTS_DIR)/misc_libraries/cmdc/inc \
$(COMPONENTS_DIR)/security_services/vgv/upc/inc \
$(COMPONENTS_DIR)/misc_libraries/http/inc \
$(COMPONENTS_DIR)/system_libraries/diag/inc         \
$(COMPONENTS_DIR)/system_libraries/memman/inc \
$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
$(COMPONENTS_DIR)/system_libraries/systemconfig/inc \
$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
$(COMPONENTS_DIR)/system_libraries/systemitc/inc \
$(COMPONENTS_DIR)/misc_libraries/cmdc/src/cmdc_hep/inc \
$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers \

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
COMPONENT_OUTPUT_PATH:=misc_libraries/cmdc/test/
include $(NDS_ROOT)/process.mk

###################
# End of makefile #
###################

