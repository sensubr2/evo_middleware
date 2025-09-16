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
#  Description  :  Script to compile rcm component C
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
COMPONENT_NAME := impexp
COMPONENT_CC_DEFINES :=

COMPONENT_INCLUDE_PATHS :=

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES


COMPONENT_SOURCE_LIBRARIES := 
ifeq ($(PDL), on)
COMPONENT_SOURCE_LIBRARIES += impexp_import
endif

COMPONENT_SOURCE_LIBRARIES += impexp_ic_parsers
COMPONENT_SOURCE_LIBRARIES += impexp_ic_mdi_logic
COMPONENT_SOURCE_LIBRARIES += impexp_ic_converter

ifneq ($(findstring XTVSER_FEATURE_HDD_EXTENDER,${PROJECT_DEFINES}),)
COMPONENT_SOURCE_LIBRARIES += impexp_ehddmgr
endif

ifneq ($(findstring XTVSER_CONFIG_IMPEXP_MONITOR_ON,${PROJECT_DEFINES}),)
COMPONENT_SOURCE_LIBRARIES += impexp_import_monitor
endif

include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/impexp/impexp_libraries.mk
include $(NDS_ROOT)/library.mk

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/include