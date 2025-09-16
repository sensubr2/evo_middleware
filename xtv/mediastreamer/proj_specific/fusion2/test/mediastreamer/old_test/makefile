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

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

include src.mk
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
COMPONENT_NAME:=msm_test

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES +:= STBS
COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
COMPONENT_SOURCE_LIBRARIES:=tools_cunit

COMPONENT_SOURCE_LIBRARIES+=mediastreamer
# ext lib
COMPONENT_SOURCE_LIBRARIES+=metadata
COMPONENT_SOURCE_LIBRARIES+=rasphigh
COMPONENT_SOURCE_LIBRARIES+=xdebug
# COMPONENT_SOURCE_LIBRARIES+=xnsp
COMPONENT_SOURCE_LIBRARIES+=xosglue
COMPONENT_SOURCE_LIBRARIES+=xutils
# stubs
COMPONENT_SOURCE_LIBRARIES+=hnr_stub
COMPONENT_SOURCE_LIBRARIES+=nsl_stub
COMPONENT_SOURCE_LIBRARIES+=osglue
COMPONENT_SOURCE_LIBRARIES+=sml_stub
COMPONENT_SOURCE_LIBRARIES+=smp_stub
COMPONENT_SOURCE_LIBRARIES+=verif_stub
COMPONENT_SOURCE_LIBRARIES+=xtt448_stub
COMPONENT_SOURCE_LIBRARIES+=xtvfs_stub
COMPONENT_SOURCE_LIBRARIES+=xi64_stub

ifeq ($(findstring stbs, $(NDS_PLATFORM)), stbs)
COMPONENT_SOURCE_LIBRARIES+=stbs_stubs
endif


#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:= \
$(COMPONENTS_DIR)/media_services/msm/xtv_temp/inc \
$(COMPONENTS_DIR)/media_services/msm/xtv_temp/xtvser/inc \
$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc \
$(COMPONENTS_DIR)/media_services/msm/test/inc \
$(COMPONENTS_DIR)/media_services/msm/inc \
$(COMPONENTS_DIR)/media_services/msm/mediastreamer_internal/simulators/stbs_stubs\inc \
$(COMPONENTS_DIR)/system_libraries/memman/inc \
$(COMPONENTS_DIR)/system_libraries/system/inc \
$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers \
#$(COMPONENTS_DIR)/system/inc 

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
PLATFORM_PROCESS_LIBRARIES := \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/toto$(PLATFORM_LIB_SUFFIX) \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/libc$(PLATFORM_LIB_SUFFIX) \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/atol$(PLATFORM_LIB_SUFFIX)


COMPONENT_OUTPUT_PATH:=media_services/msm/src/tests/
include $(NDS_ROOT)/process.mk


###################
# End of makefile #
###################
