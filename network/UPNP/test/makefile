#############################################################################
#  Copyright (c) 2009  : NDS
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
#  Description  :  Script to compile information_services UPNP library component C 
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


COMPONENT_NAME:=SCD_Process
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk
NDS_CODE_ORIGIN=TF


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=

#COMPONENT_CC_DEFINES += _MEMORY_USAGE_FULL         # To logs of UPNP tests allocs/free
#COMPONENT_CC_DEFINES += BSKYB_USERAGENT_FILTERING_MANUAL_TEST # To add a unit test in order to test the user agent filtering 

ifeq ($(filter-out NDS_INTEL_X86_WIN_STBS_01 NDS_INTEL_X86_WIN_STBS_02, $(NDS_PLATFORM)),)
    COMPONENT_CC_DEFINES += STBS
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

COMPONENT_SOURCE_LIBRARIES:=
COMPONENT_SOURCE_LIBRARIES+=upnp
COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=diag_svr
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=tools_cunit
COMPONENT_SOURCE_LIBRARIES+=zlib

#COMPONENT_SOURCE_LIBRARIES+=ml_upnp_mock
COMPONENT_SOURCE_LIBRARIES+=upnp_mock


#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/misc_libraries/upnp/inc           \
	$(COMPONENTS_DIR)/misc_libraries/upnp/src/common/inc         \
	$(COMPONENTS_DIR)/misc_libraries/upnp/src/upnp/inc         \
	$(COMPONENTS_DIR)/misc_libraries/upnp/test/use_case_2       \
    $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers \
    $(COMPONENTS_DIR)/misc_libraries/upnp/test/stubbed_tests       
	
#misc_libraries/upnp/src/common/inc was kept in the include path to improve gcov in the component.

OLD_PROJECT_DEFINES:=$(PROJECT_DEFINES)
override PROJECT_DEFINES:=$(filter-out DEBUG,$(PROJECT_DEFINES))

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
COMPONENT_OUTPUT_PATH:=misc_libraries/upnp/test

include $(NDS_ROOT)/process.mk
override PROJECT_DEFINES:=$(OLD_PROJECT_DEFINES)

###################
# End of Makefile #
###################
