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
#                   Compiler defines for this component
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
BUILD_SYSTEM := XTV6

ifeq ($(findstring DARWIN, $(NDS_PLATFORM)), DARWIN)
BUILD_SYSTEM := FUSION
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
BUILD_SYSTEM := FUSION
endif

export BUILD_SYSTEM INCLUDE_DIR COMPONENT_CC_DEFINES

$(warning WARNING NDS_PLATFORM = $(NDS_PLATFORM))
$(warning WARNING BUILD_SYSTEM = $(BUILD_SYSTEM))

COMPONENTS_DIR:=$(NDS_ROOT)/components

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=
#
# include list of source files
#
COMPONENT_NAME:=urcm_unittest

COMPONENT_OUTPUT_PATH=../processes/urcm
include src.mk

POSIX_SUBSET:=NO

COMPONENT_CC_DEFINES := 
COMPONENT_CC_DEFINES_DEBUG := 

#*********************************************************
# More Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/tools/CUnit-2.1-0/CUnit/Headers

COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DIRECT_PRINTF=printf

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif

ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif

ifeq ($(OS), posix)
  COMPONENT_CC_DEFINES += URCM_CUNIT_POSIX_OS
endif


COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += urcm

include $(NDS_ROOT)/process.mk

###################
# End of makefile #
###################

