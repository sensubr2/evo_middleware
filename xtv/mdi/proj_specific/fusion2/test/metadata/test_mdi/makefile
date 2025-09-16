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
#  Description  :  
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

COMPONENT_NAME:=test_mdi

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=

COMPONENT_CC_DEFINES += $(CC_DEF) MSM_XDEBUG

ifeq ($(DUMMY_BUILD_OPTION), YES)
COMPONENT_CC_DEFINES+= DUMMY_BUILD_OPTION
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
# main comp
COMPONENT_SOURCE_LIBRARIES:=msm #msm library includes metadata and this is what other test application will add to their stream when they use metadata

# stubs
#COMPONENT_SOURCE_LIBRARIES+=diag_log
#COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
#COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=systemconfig
#COMPONENT_SOURCE_LIBRARIES+=memman



#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
	$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
	$(COMPONENTS_DIR)/system_libraries/diag/inc \
	$(COMPONENTS_DIR)/media_services/mcm/inc \
	$(COMPONENTS_DIR)/media_services/msm/inc



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

PLATFORM_PROCESS_LIBRARIES := \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/toto$(PLATFORM_LIB_SUFFIX) \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/libc$(PLATFORM_LIB_SUFFIX) \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/atol$(PLATFORM_LIB_SUFFIX)

COMPONENT_OUTPUT_PATH:=media_services/msm/tests/

ifeq ($(findstring bcm, $(NDS_PLATFORM)), bcm)
ifdef NFS_BUILD_DIR

# The epilogue does not seem to be working in the fusion 2 build system, 
# so this install rule is a workaround
install: all
	@echo "copying NDS dir to NFS build dir"
	cp -rf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS $(NFS_BUILD_DIR)/. 

else
$(error Could not copy $(COMPONENT_NAME) to the NFS build dir. To do so, please define NFS_BUILD_DIR)
endif
endif

include $(NDS_ROOT)/process.mk

ifeq ($(findstring bcm, $(NDS_PLATFORM)), bcm)
LOCAL_PLATFORM_LD += -Xlinker -static
endif

###################
# End of makefile #
###################
