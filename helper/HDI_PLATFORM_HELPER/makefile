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
#  Description  :  Script to compile catalog component C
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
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

#**************************************************************************
# Check for middleware type and perform action. This should be given as
# command line parameter or provide in the parent make file of the project.
#
# Note: This value shall be available to MHC as well as to all the clients
# of MHC during compilation because will affect the include path.
#**************************************************************************
ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)

SOURCE_OFFSET:=./

#************************************************************************
# This is to get the directory path listing for the different components
#************************************************************************
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
COMPONENTS_DIR:=$(NDS_ROOT)/components

#************************************************************************
# include projects file
#************************************************************************
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

LIBRARIES_INCDIR_platform_header_inc:=./src/inc

#*********************************************************
# Include paths for this component.
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_platform_header)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_platform_header)/src/inc

#*********************************************************
# Component defines, this defines are used by evolution to
# build version string. This are not required by MHC.
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=MHC_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=MHC_BUILD_TARGET="\"$(NDS_PLATFORM)\""

#**************************
# Include Platform_header source files
#**************************
include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated.
#*********************************************************
COMPONENT_NAME:=platform_header

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

endif

###################
# End of makefile #
###################
