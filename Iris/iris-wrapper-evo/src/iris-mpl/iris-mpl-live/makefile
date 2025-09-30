#############################################################################
#  Copyright (c) 2022  : Synamedia Ltd
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
#  ##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile this submodule
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version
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
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_ROOT                             Root directory
#
##############################################################################

# This is to get all defines from project defines.mk
-include $(PROJECT_DEFINES_MK_PATH)

ifeq (,$(strip $(COMPONENTS_DIR)))
  $(error "COMPONENTS_DIR must be set")
else
  $(warning INFO: COMPONENTS_DIR is '$(COMPONENTS_DIR)')
endif

ifeq (,$(strip $(IRIS_IMPL_DIR)))
  $(error ERROR: IRIS_IMPL_DIR is not defined)
else
  $(warning INFO: IRIS_IMPL_DIR is $(IRIS_IMPL_DIR))
endif

# Derive other paths based on IRIS_IMPL_DIR directory path
IRIS_MPL_LIVE_IMPL_DIR := $(IRIS_IMPL_DIR)/src/iris-mpl/iris-mpl-live

#*********************************************************
# List of make files to be included.
#*********************************************************
include $(LIBRARY_DIR_MKFILE_PATH)

include $(IRIS_IMPL_DIR)/build/iris-impl-cc-defines.mk
include $(IRIS_IMPL_DIR)/build/iris-impl-inc-paths.mk
include $(IRIS_IMPL_DIR)/build/iris-impl-compiler-options.mk

# Include the MPL build config
include $(IRIS_IMPL_DIR)/build/config/mpl-stubsim-build-config.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=iris-mpl-live

#*********************************************************
# Compiler defines for this component
#*********************************************************


#*********************************************************
# List of libraries required by this component:
#*********************************************************


#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += $(IRIS_MPL_LIVE_IMPL_DIR)/inc
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/iris-mpl/inc
# included mpl-data inc path to query the SCD service availability in tuned carrier.
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/iris-mpl/iris-mpl-data/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/demux/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cdi_proxy)

#Include CDI include path after core_4_0 to avoid conflicting of rtc.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)

# Unit testing defines MPL_TEST_ONLY_INCLUDE_PATHS to provide path to some platform
# header files and auto-generated middleware includes so include them if defined.
ifdef MPL_TEST_ONLY_INCLUDE_PATHS
COMPONENT_INCLUDE_PATHS+=$(MPL_TEST_ONLY_INCLUDE_PATHS)
endif

# EMS includes
ifeq (used, $(strip $(FEATURE_EMS_TEST_FRAME_WORK)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/EMS/inc
endif

#*********************************************************
# Build options
#*********************************************************

#*********************************************************
# List of files to be compiled.
#*********************************************************
include src.mk


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(LIBRARY_MK_FILE_PATH)

##################################################################
# End of File.
##################################################################
