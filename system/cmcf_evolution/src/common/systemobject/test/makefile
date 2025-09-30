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
#  Description  :  Script to compile component C sources and libraries int
#                  an executable.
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
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_SOURCE_LIBRARIES           Libraries to be linked in when building
#                                       this component
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root
#  NDS_PLATFORM                         Platform name
#  NDS_PROJECT                          Project name
#  NDS_STB                              Set top box identifier
#
##############################################################################
COMPONENTS_DIR:=../../..

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=system_object_test_process

#*********************************************************
# Compiler defines for this component
#*********************************************************
ifeq ($(NDS_BUILD_TYPE), debug)
    COMPONENT_CC_DEFINES:=SYSTEMOBJECT_DEBUG_TEST2
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
COMPONENT_INCLUDE_SOURCE_LIBRARIES := YES

COMPONENT_SOURCE_LIBRARIES := systemobject
COMPONENT_SOURCE_LIBRARIES += diag_log
COMPONENT_SOURCE_LIBRARIES += memman
COMPONENT_SOURCE_LIBRARIES += systemlocator
COMPONENT_SOURCE_LIBRARIES += systemconfig
COMPONENT_SOURCE_LIBRARIES += systemstring
COMPONENT_SOURCE_LIBRARIES += systemlang
COMPONENT_SOURCE_LIBRARIES += systemutil
COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += IPC_CLIENT
COMPONENT_SOURCE_LIBRARIES += SSM_CLIENT
COMPONENT_SOURCE_LIBRARIES += SSM_COMMON

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemobject/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemobject/src
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

COMPONENT_OUTPUT_PATH:=information_services

include $(NDS_ROOT)/process.mk

###################
# End of makefile #
###################


