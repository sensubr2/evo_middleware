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
SOURCE_OFFSET:=.

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_binxml)
else ifeq ($(NDS_BUILD_SYSTEM), FUSION)
SOURCE_LOCATION:=$(COMPONENTS_DIR)/misc_libraries/binxml/src
endif

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := binxml

#*********************************************************
# Compiler defines for this component - common
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=BINXML_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=BINXML_BUILD_TARGET="\"$(NDS_PLATFORM)\""
#COMPONENT_CC_DEFINES+=VERSION_STR="\"$(BINXML_VERSION)\""

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
COMPONENT_CC_DEFINES+=BINXML_DEBUG_LEVEL=0
endif

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_CC_DEFINES+=BUILD_FUSION_SPECIFIC_CHANGES
COMPONENT_CC_DEFINES+=BINXML_ENABLE_SYSTEMUTIL
else ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_CC_DEFINES+=CMC_MEMAPI_DEFINED
endif

#########################
# BINXML SUB MODULES  #
#########################
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
##### EVOLUTION Specific Includes #####
ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_binxml)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_binxml)/binxml_src/Sources/decoder-c/core/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_binxml)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif
ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif
##### FUSION Specific Includes #####
else ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/binxml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/binxml/src/binxml_src/Sources/decoder-c/core/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/binxml/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemutil/inc
endif

include $(SOURCE_OFFSET)/src.mk


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################

