#############################################################################
#  Copyright (c) 2006  : NDS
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
#  Description  :  Script to compile SSM SCD Process Component C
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

COMPONENTS_DIR:=../../components
include src.mk

# workaround for automated gcov test scenarios
ifeq ($(NDS_GCOV),YES)
COMPONENT_CC_DEFINES+=GCOV_TEST_WORKAROUND
endif

COMPONENT_OUTPUT_PATH=../processes
COMPONENT_NAME:=SCD_Process

COMPONENT_SOURCE_LIBRARIES:=diag_log
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=tools_cunit
COMPONENT_SOURCE_LIBRARIES+=SSM_UPNP
COMPONENT_SOURCE_LIBRARIES+=SSM_UPNP_TEST
COMPONENT_SOURCE_LIBRARIES+=upnp_mock
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=power_helper

COMPONENT_INCLUDE_PATHS:=$(COMPONENTS_DIR)/system_libraries/ipc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/ssm/test
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ssm_upnp/test/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/upnp/mock/upnp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/upnp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/upnp/src/upnp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/upnp/src/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers


include $(NDS_ROOT)/process.mk
