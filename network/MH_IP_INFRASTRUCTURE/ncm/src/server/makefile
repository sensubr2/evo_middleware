#############################################################################
#  Copyright (c) 2007-2011  : NDS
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
#  Description  :  Script to compile information_services SIM library component C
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

-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR := ../..

include src.mk

COMPONENT_NAME := ncm_server

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

ifeq ($(FEATURE_IPV6_SUPPORT),used)
COMPONENT_CC_DEFINES+=NCM_IPv6
endif


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

COMPONENT_SOURCE_LIBRARIES:= ncm_common


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/src/server/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/src/server/ngi
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/src/server/igd
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/src/server/xnet
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/pppd/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ipc_fw/ipc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ssm/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/SSM_UPNP/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/api_4_0/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FOS_INC
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)

COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/FOS_INC/nds


#include $(COMPONENTS_DIR)/ncm/ncm_libraries.mk

include $(NDS_ROOT)/library.mk

