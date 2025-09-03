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
#  Description  :  Script to compile cnpmon component C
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
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
COMPONENTS_DIR := ../..
COMPONENT_NAME := cnpmon
COMPONENT_CC_DEFINES :=

COMPONENT_INCLUDE_PATHS :=

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

COMPONENT_SOURCE_LIBRARIES :=
COMPONENT_SOURCE_LIBRARIES += cnpmon_cnpmon
COMPONENT_SOURCE_LIBRARIES += cnpmon_chunk_stat


ifeq ($(findstring XTVSER_DAI_BDL_DELIVERY, $(PROJECT_DEFINES)), XTVSER_DAI_BDL_DELIVERY)
ifneq ($(NDS_BUILD_TYPE), release)
COMPONENT_CC_DEFINES+=DIAG_PMON_OPT_TO_DIAG
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=4
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
ifeq ($(FEATURE_MULTI_PROC_SYSTEM),used)
  COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_FRAMEWORK
endif
endif

#######################################
#ENABLE or DISABLE BDL TIME PROBE LOGS#
#######################################
ifeq ($(strip $(ENABLE_BDL_PROBE_LOGS)),on)
COMPONENT_CC_DEFINES+=ENABLE_DIAG_BDL_PROBE
endif
endif

include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/cnpmon/cnpmon_libraries.mk
include $(NDS_ROOT)/library.mk
