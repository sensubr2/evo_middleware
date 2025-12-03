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
#  Description  :  Script to compile IRIS-MPL-BASEINFRA module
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
IRIS_MPL_BASEINFRA_IMPL_DIR := $(IRIS_IMPL_DIR)/src/iris-mpl/iris-mpl-baseinfra
XTV_PATH:= xtv

#*********************************************************
# List of make files to be included.
#*********************************************************
include $(LIBRARY_DIR_MKFILE_PATH)

include $(IRIS_IMPL_DIR)/build/iris-impl-cc-defines.mk
include $(IRIS_IMPL_DIR)/build/iris-impl-inc-paths.mk
include $(IRIS_IMPL_DIR)/build/iris-impl-compiler-options.mk
include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/xtvfs_libraries.mk


# Include the MPL build config
include $(IRIS_IMPL_DIR)/build/config/mpl-stubsim-build-config.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=iris-mpl-baseinfra

#*********************************************************
# Compiler defines for this component
#*********************************************************


#*********************************************************
# List of libraries required by this component:
#*********************************************************


#*********************************************************
# Include paths for this component
#*********************************************************
# For IRIS_DATA_IMPL_GetTunedServiceProbeInfo() from iris-data-impl.h
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/iris-mpl/iris-mpl-data/inc
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/inc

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
