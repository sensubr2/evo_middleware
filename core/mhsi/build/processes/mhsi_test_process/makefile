#############################################################################
#  Copyright (c) 2013  : CISCO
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
#  Description  :  Script to compile common middleware MHSI library component C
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

COMPONENT_NAME:=mhsi_test_process
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk

# workaround for automated gcov test scenarios
#ifeq ($(NDS_GCOV_mhsi),YES)
#COMPONENT_CC_DEFINES+=GCOV_TEST_WORKAROUND
#endif

#*********************************************************
# Profile selection
#*********************************************************
PROFILE_TEST :=


COMPONENT_OUTPUT_PATH=../processes
COMPONENT_SOURCE_LIBRARIES :=
COMPONENT_SOURCE_LIBRARIES += mhsi
COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += memman
COMPONENT_SOURCE_LIBRARIES += systemlang
COMPONENT_SOURCE_LIBRARIES += systemtime
#COMPONENT_SOURCE_LIBRARIES += systemobject
COMPONENT_SOURCE_LIBRARIES += systemstring
COMPONENT_SOURCE_LIBRARIES += systemconfig
COMPONENT_SOURCE_LIBRARIES += systemalarm
COMPONENT_SOURCE_LIBRARIES += systemutil
COMPONENT_SOURCE_LIBRARIES += systemitc
COMPONENT_SOURCE_LIBRARIES += diag_log
COMPONENT_SOURCE_LIBRARIES += zlib
COMPONENT_SOURCE_LIBRARIES += binxml
COMPONENT_SOURCE_LIBRARIES += dbengine

ifneq (NDS_INTEL_X86_WIN_STBS_02, $(NDS_PLATFORM))
COMPONENT_SOURCE_LIBRARIES += usb
endif

COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/dbengine/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/mhsi/test/mhc_mock
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemalarm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemtime/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/zlib/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/binxml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/mhc/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/mhsi/test/mhsi_test

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers

COMPONENT_HELPER_LIBS=utilities_helper_osi_api

include $(NDS_ROOT)/process.mk
