#############################################################################
#  Copyright (c) 2007  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  build_options.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the component $(NDS_PROJECT) build_option.mk.
#
#                  In the makefile for a process or library, the required
#                  'input' libraries are identified by the variable
#                  'COMPONENT_SOURCE_LIBRARIES'. This file
#                  (libraries.mk) is used to build the libraries if
#                  required.
#
# RULE:
# 
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: pthomas $$Date: 2007/10/26 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_BUILD_TYPE_$(COMPONENT_NAME):     build mode of a component
#
#  Symbols exported from this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  GLOBAL_DEFINES:                      General defines for Fusion builds
#                                       
##############################################################################

GLOBAL_DEFINES:=

##################################################################
#
# Set each component build type
# If NDS_BUILD_TYPE is defined, it overrides all 
# NDS_BUILD_TYPE_$(COMPONENT_NAME) values
# If NDS_BUILD_TYPE_$(COMPONENT_NAME) is not defined 
# it takes NDS_BUILD_TYPE_DEFAULT value
#
##################################################################

ifneq (,$(strip $(NDS_BUILD_TYPE)))
  NDS_BUILD_TYPE_$(COMPONENT_NAME) := $(NDS_BUILD_TYPE)
  NDS_BUILD_TYPE_DEFAULT := $(NDS_BUILD_TYPE)
endif

ifeq (,$(strip $(NDS_BUILD_TYPE_$(COMPONENT_NAME))))
  NDS_BUILD_TYPE_$(COMPONENT_NAME) := $(NDS_BUILD_TYPE_DEFAULT)
endif

##################################################################
#
# Set helper libraries BUILD_TYPE
#
##################################################################
$(foreach lib, $(PLATFORM_HELPER_LIBS), $(if $(NDS_BUILD_TYPE_$(lib)),,$(eval NDS_BUILD_TYPE_$(lib):=$(NDS_BUILD_TYPE_DEFAULT))))
$(foreach lib, $(COMPONENT_HELPER_LIBS), $(if $(NDS_BUILD_TYPE_$(lib)),,$(eval NDS_BUILD_TYPE_$(lib):=$(NDS_BUILD_TYPE_DEFAULT))))
$(foreach sublib, $(COMPONENT_SHARED_SUBLIBS), $(eval NDS_LINK_TYPE_$(sublib):="SHARED") )

##################################################################
#
# Set GLOBAL_DEFINES that depend on the component BUILD_TYPE
#
##################################################################
GLOBAL_DEFINES += $(FUSION_PROFILE_DEFINES)

ifneq ($(DIAG_TRACE_LEVEL_$(COMPONENT_NAME)),)
  GLOBAL_DEFINES =+ DIAG_TRACE_LEVEL=$(DIAG_TRACE_LEVEL_$(COMPONENT_NAME))
else
ifeq ($(strip $(NDS_BUILD_TYPE_$(COMPONENT_NAME))),debug)
  GLOBAL_DEFINES += DEBUG
  GLOBAL_DEFINES += DIAG_DEBUG
endif
ifeq ($(strip $(NDS_BUILD_TYPE_$(COMPONENT_NAME))),release)
  GLOBAL_DEFINES += RELEASE
  ifeq (YES,$(DIAG_RELEASE_MIL))
    GLOBAL_DEFINES += DIAG_RELEASE_MIL
  else
    GLOBAL_DEFINES += DIAG_RELEASE
  endif
endif
ifeq ($(strip $(NDS_BUILD_TYPE_$(COMPONENT_NAME))),release_dbg)
  ifeq (YES,$(DIAG_ENABLE_ALL_LEVELS))
    GLOBAL_DEFINES += RELEASE_DBG
    GLOBAL_DEFINES += DIAG_DEBUG
  else
    GLOBAL_DEFINES += RELEASE_DBG
    GLOBAL_DEFINES += DIAG_RELEASE_DBG
  endif
endif
endif

# In "symbolic" build type mode, we do no want any DIAG output
ifeq ($(strip $(NDS_BUILD_TYPE_$(COMPONENT_NAME))),symbolic)
  GLOBAL_DEFINES += DEBUG
  GLOBAL_DEFINES += DIAG_RELEASE
  NDS_CHECK_DEF:=NO
endif

ifeq (YES,$(DIAG_BINARY_MODE))
  GLOBAL_DEFINES += DIAG_BINARY_MODE
  ifeq (YES,$(DIAG_PERFORMANCE_MODE))	
    GLOBAL_DEFINES += DIAG_PERFORMANCE_MODE
  endif	
  ifeq (YES,$(DIAG_CI_MIXED_MODE))	
    GLOBAL_DEFINES += DIAG_CI_MIXED_MODE
  endif	
endif

ifeq (YES,$(NDS_PERFORMANCE_MILESTONE))
  GLOBAL_DEFINES += MW_DETAILED_MILESTONE_DEBUG
endif

ifeq (YES,$(DIAG_MIN_FOOTPRINT))
  GLOBAL_DEFINES +=DIAG_MIN_FOOTPRINT
endif

##################################################################
#
# Generalize the GCOV, OPROF and LINT options if necessary.
#
##################################################################
ifneq (,$(NDS_GCOV))
  ifneq (NO,$(NDS_GCOV_$(COMPONENT_NAME)))
    override NDS_GCOV_$(COMPONENT_NAME) := $(NDS_GCOV)
  endif
endif

ifneq (,$(NDS_OPROF))
  ifneq (NO,$(NDS_ORPOF_$(COMPONENT_NAME)))
    override NDS_OPROF_$(COMPONENT_NAME) := $(NDS_OPROF)
  endif
endif

ifneq (,$(NDS_LINT))
  ifneq (NO,$(NDS_LINT_$(COMPONENT_NAME)))
    override NDS_LINT_$(COMPONENT_NAME) := $(NDS_LINT)
  endif
endif

##################################################################
#
# Set different GLOBAL_DEFINES
#
##################################################################
ifeq ($(NDS_PVR),YES)
  GLOBAL_DEFINES += PVR_SUPPORTED
endif

ifeq ($(NDS_CAROUSEL),OTV)
  GLOBAL_DEFINES += OTV_CAROUSEL_SUPPORTED
else
  ifeq ($(NDS_CAROUSEL),DSMCC)
    GLOBAL_DEFINES += DSMCC_CAROUSEL_SUPPORTED
  endif
endif

ifeq ($(NDS_PROFILE),DVB)
  GLOBAL_DEFINES += DVB_SUPPORTED
else
  ifeq ($(NDS_PROFILE),XSI)
    GLOBAL_DEFINES += XSI_SUPPORTED
  endif
endif

# Set specific Lint defines to nothing
# so it doesn't create an error when Lint is not used
GLOBAL_DEFINES += LINT_ERRORS_ONLY=
GLOBAL_DEFINES += LINT_RESTORE=

##################################################################
#
# GLOBAL_INCLUDE_PATHS lists the include paths of all 
# system libraries and CUnit
# Not to be used when building file_systems or helper libraries
# 
##################################################################

GLOBAL_INCLUDE_PATHS :=
ifneq ($(NDS_KERNEL_BUILD),YES)
  ifneq ($(NDS_HELPER_BUILD),YES)
    ifeq (YES,$(NDS_USE_SHORT_INCLUDE_PATH))
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers
	else
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/ipc/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemalarm/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemitc/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlang/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemobject/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemstring/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemtime/inc
      GLOBAL_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/inc
    endif
  endif
endif

BUILD_OPT_INCLUDED:=YES

