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
#  Description  :  Script to compile smp component C sources
#                  and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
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
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  NDS_BUILD_TYPE_TMP_INITAL            Initial of build type
#  NDS_BUILD_TYPE_TMP                   Type of build
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#  RCS_ID_STR
#
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_BUILD_TYPE                       Type of build
#  PLATFORM_IDENTIFIER                  What chipset is being compiled
#  NDS_ROOT                             Root of cygwin drive
#
##############################################################################

#This is to get the directory path listing for the different components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_binxml)/../test
else ifeq ($(NDS_BUILD_SYSTEM), FUSION)
SOURCE_LOCATION:=$(COMPONENTS_DIR)/misc_libraries/binxml/test
endif

SOURCE_OFFSET:=.

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := binxml_test

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_OUTPUT_PATH=misc_libraries/binxml/test

COMPONENT_SOURCE_LIBRARIES:=tools_cunit
COMPONENT_SOURCE_LIBRARIES+=binxml
COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemconfig
endif

#*********************************************************
# Compiler defines for this component - common
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=BINXML_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=BINXML_BUILD_TARGET="\"$(NDS_PLATFORM)\""
#COMPONENT_CC_DEFINES+=VERSION_STR="\"$(BINXML_VERSION)\""

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_CC_DEFINES+=ENABLE_FUSION_BINXML_TEST
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_CC_DEFINES+=ENABLE_EVOLUTION_BINXML_TEST
endif

#########################
# BINXML SUB MODULES  #
#########################
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_sysinc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_binxml)/../test/cunit/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_binxml)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_binxml)/binxml_src/Sources/decoder-c/core/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_binxml)/inc
else ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/binxml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/binxml/src/binxml_src/Sources/decoder-c/core/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/binxml/src/inc
endif

#*********************************************************
# List of libraries required by this component:
#*********************************************************

#*********************************************************
# If component is build in debug mode then enable debug
# level for BinXML. maximum levels 12
#*********************************************************
BINXML_DEBUG_LEVEL:=12
DIAG_DEBUG_LEVEL:=12

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=BINXML_DEBUG_LEVEL=$(BINXML_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
endif

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/process.mk
else ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/library.mk
endif

###################
# End of Makefile #
###################

