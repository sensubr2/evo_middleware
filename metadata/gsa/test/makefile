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
#  Description  :  Script to compile media_services FEM library component C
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

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

COMPONENT_NAME:=gsa_test
COMPONENTS_DIR:=$(NDS_ROOT)/components

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

COMPONENT_CC_OPTIONS_ADD+=-D__NDS_CODE_BEGIN=""
COMPONENT_CC_OPTIONS_ADD+=-D__NDS_CODE_END=""

ifeq ($(filter-out  SAM_BCM_MIPS4K_LNUX_DARWIN_%, $(NDS_PLATFORM)),)
#COMPONENT_CC_OPTIONS_ADD+=-Wall -pedantic
endif

ifneq (,$(NDS_LINT_fdm_svr))
#override LINT_DEFINES+=-D__NDS_CODE_BEGIN="/*lint -save -e818 -e415 -e416 -e960 -e961 -e641 -e801 -e506 -e586 -e613 -e611 -e829*/"
override LINT_DEFINES+=-D__NDS_CODE_BEGIN="/*lint -save -e960 -e961 -e641 -e801 -e506 -e586 -e613 -e611 -e829*/"
override LINT_DEFINES+=-D__NDS_CODE_END="/*lint -restore*/"
else
override LINT_DEFINES+=-D__NDS_CODE_BEGIN=""
override LINT_DEFINES+=-D__NDS_CODE_END=""
endif

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=

ifneq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_CC_DEFINES+=EVOLUTION_GSA_CONFIG
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

COMPONENT_SOURCE_LIBRARIES:=diag_log
COMPONENT_SOURCE_LIBRARIES+=tools_cunit
#COMPONENT_SOURCE_LIBRARIES+=systemobject
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemlocator
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES +=gsa

#*********************************************************
# Set the NDS_CODE_ORIGIN variable
#*********************************************************

NDS_CODE_ORIGIN:=TF

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= \
$(COMPONENTS_DIR)/system_libraries/diag/inc \
$(COMPONENTS_DIR)/system_libraries/memman/inc \
$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
$(COMPONENTS_DIR)/system_libraries/systemalarm/inc \
$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
$(COMPONENTS_DIR)/system_libraries/systemconfig/inc \
$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
$(COMPONENTS_DIR)/common_middleware/mh_gsa/inc \
$(COMPONENTS_DIR)/common_middleware/mh_gsa/test/inc \
$(COMPONENTS_DIR)/common_middleware/mh_gsa/test/plugin/inc \
$(COMPONENTS_DIR)/information_services/pcat/inc \
$(COMPONENTS_DIR)/darwin_platform_components/darwin_pcatp/inc \
$(COMPONENTS_DIR)/information_services/dbengine/inc \
$(COMPONENTS_DIR)/darwin_platform_components/darwin_prefs/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

COMPONENT_OUTPUT_PATH:=common_middleware/mh_gsa/test

include $(NDS_ROOT)/process.mk

###################
# End of makefile #
###################

