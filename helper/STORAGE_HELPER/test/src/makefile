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
#  Description  :  Script to compile TH for STORAGE_HELPER library component C sources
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

include src.mk
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
COMPONENT_NAME:=storage_helper_test

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=

ifeq ($(NDS_PLATFORM), SAM_BCM_MIPS4K_LNUX_DARWIN_01)
	COMPONENT_CC_DEFINES += _LARGEFILE64_SOURCE      # to use 64-bit integer under linux
	COMPONENT_CC_DEFINES += _HAVE_LONG_LONG
	COMPONENT_CC_DEFINES += _STORAGE_LINUX
	# COMPONENT_CC_DEFINES += MODE_DEBUG              # To activate traces
endif

ifeq ($(NDS_PLATFORM), SAM_BCM_MIPS4K_LNUX_DARWIN_02)
	COMPONENT_CC_DEFINES += _LARGEFILE64_SOURCE      # to use 64-bit integer under linux
	COMPONENT_CC_DEFINES += _HAVE_LONG_LONG
	COMPONENT_CC_DEFINES += _STORAGE_LINUX
endif

ifeq ($(NDS_PLATFORM), p_int_x86_lnux)
	COMPONENT_CC_DEFINES += _LARGEFILE64_SOURCE      # to use 64-bit integer under linux
	COMPONENT_CC_DEFINES += _HAVE_LONG_LONG
	COMPONENT_CC_DEFINES += _STORAGE_LINUX
endif

ifeq ($(NDS_PLATFORM), PHI_STM_ST20_OS20_GNS_01)
	COMPONENT_CC_DEFINES += _STORAGE_BSD
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_01)
	COMPONENT_CC_DEFINES += _STORAGE_WIN32
	COMPONENT_CC_DEFINES += _HAVE_LONG_LONG
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
COMPONENT_SOURCE_LIBRARIES:=storage_helper_api

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/helper_libraries/storage_helper/inc \
	$(COMPONENTS_DIR)/helper_libraries/storage_helper/test/inc

ifeq ($(STORAGE_HELPER_USE_GCOV), YES)
ifeq ($(NDS_PLATFORM), p_int_x86_lnux)
    override LOCAL_PLATFORM_TOOLSET_LIBRARIES+=-lgcov -lpthread -lrt
endif
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
COMPONENT_OUTPUT_PATH:=helper_libraries/storage_helper/test
include $(NDS_ROOT)/process.mk

###################
# End of makefile #
###################

