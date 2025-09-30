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
#  Description  :  Script to compile IRIS-EVO implementation using
#                  'pc' standalone build system for unit testing.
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
#  IRIS_IMPL_DIR                        Absolute path to iris-impl directory
#  LIBRARY_MK_FILE_PATH                 Absolute path to library.mk of the build system
#  LIBRARY_DIR_MKFILE_PATH              Path to .mk file which specifies path to
#                                       makefile of all component sub-libraries.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  DAI_ROOT                             Root directory
#
##############################################################################

# Below are build system specific paths so we export it from the top level
# build system specific makefile. sub-library makefiles use these variables
# to access these files so that those sub-library makefiles can be build
# system independent.
# These paths must be absolute since the build system directories could be
# in different locations depending on build system.
export IRIS_IMPL_DIR := $(DAI_ROOT)
export LIBRARY_MK_FILE_PATH := $(DAI_BUILD_SYSTEM_DIR)/library.mk
export LIBRARY_DIR_MKFILE_PATH := $(IRIS_IMPL_DIR)/build/pc/iris-impl-libraries-path.mk
# export PROJECT_DEFINES_MK_PATH := $(IRIS_IMPL_DIR)/projects/$(NDS_PROJECT)/libraries.mk

#*********************************************************
# List of make files to be included.
#*********************************************************
# Get the path for all the IRIS-IMPL sub-libraries
include $(LIBRARY_DIR_MKFILE_PATH)

include $(IRIS_IMPL_DIR)/build/iris-impl-ems-flags.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=iris-wrapper-evo

#*********************************************************
# Compiler defines for this component
#*********************************************************

#*********************************************************
# List of libraries required by this component:
#*********************************************************
# iris-impl-libraries-list.mk sets 'COMPONENT_SOURCE_LIBRARIES'
include $(IRIS_IMPL_DIR)/build/iris-impl-libraries-list.mk

#*********************************************************
# Include paths for this component
#*********************************************************

#*********************************************************
# Build options
#*********************************************************

#*********************************************************
# List of files to be compiled.
#*********************************************************


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(DAI_BUILD_SYSTEM_DIR)/library.mk

##################################################################
# End of File.
##################################################################
