#############################################################################
#  Copyright (c) 2006  : NDS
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
#  Description  :  Script to compile control_process SIM library component C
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
COMPONENTS_DIR := ../../../../../
include src.mk

COMPONENT_OUTPUT_PATH = ctm_ft/test/labrat/test_processes/control_process
COMPONENT_NAME := control_process

COMPONENT_SOURCE_LIBRARIES := lrt_target_engine
#COMPONENT_SOURCE_LIBRARIES += flm
COMPONENT_SOURCE_LIBRARIES += ctm
COMPONENT_SOURCE_LIBRARIES += ctm_ft_labrat_simulators
COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)
#*********************************************************
# Include paths for this component
#*********************************************************

include $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/ctm_ft_libraries.mk
COMPONENT_INCLUDE_PATHS +=  $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/test/labrat/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/labrat/src/target/engine
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/labrat/src/inc

# end of pcat temp
# COMPONENT_CC_DEFINES := _MSC_VER XTVSER_CONFIG_PLATFORM_PC

include $(NDS_ROOT)/process.mk
