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
#  Description  :  Script to compile xpush component C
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

COMPONENTS_DIR := ../..
COMPONENT_NAME := xpush
COMPONENT_CC_DEFINES :=

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES :=  xpushcommon

ifeq ($(findstring XTVSER_CONFIG_XPUSH_SKY_FLAVOR, $(PROJECT_DEFINES)), XTVSER_CONFIG_XPUSH_SKY_FLAVOR)
COMPONENT_SOURCE_LIBRARIES +=  xpushproject_pvod
endif

ifeq ($(findstring XTVSER_CONFIG_XPUSH_MOR_FLAVOR, $(PROJECT_DEFINES)), XTVSER_CONFIG_XPUSH_MOR_FLAVOR)
COMPONENT_SOURCE_LIBRARIES +=  xpushproject_mor
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpush/xpush_libraries.mk
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
