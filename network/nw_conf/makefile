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
#COMPONENTS_DIR := ../../..

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
-include $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/defines.mk
COMPONENTS_DIR:= $(NDS_ROOT)/components
#NDS_BUILD_ROOT:=./Lib


include src.mk


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := nw_conf
COMPONENT_CC_DEFINES:=
#*********************************************************
# Compiler defines for this component
#*********************************************************
ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES += NWC_PRINTF
COMPONENT_CC_DEFINES += PRINTF_SUPPORTED
endif


COMPONENT_CC_DEFINES+=NW_CONF_BUILD_TARGET="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=NW_CONF_BUILD_TYPE="\"$(NDS_PLATFORM)\""
#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_SOURCE_LIBRARIES:=
COMPONENT_INCLUDE_PATHS := $(COMPONENTS_DIR)/nw_conf/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ncm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/api_4_0/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ipc_fw/ipc/inc
#COMPONENT_INCLUDE_PATHS +=$(NDS_ROOT)/

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


