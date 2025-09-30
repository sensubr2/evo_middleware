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
#  Description  :  builder of RMF Server library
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
#  Symbols used for configuration must be defined to "yes" in order to take effect
#  -------------------------------------------------------------------------------
#  Name                                 Description
#  ----                                 -----------
#  PAN_MK_CFG_RPA_069			TR-069 RPA functionality
#
##############################################################################

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := panorama_gen

# This include must be right after the component name.
# note: changed to support non-fusion build systems
include ../pan_build_options.mk

NDS_CODE_ORIGIN=TI

#**********************************************************
# src.mk contains a list of .c source files for a component
#**********************************************************
include src.mk

#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

ifeq ($(PAN_MK_CFG_RPA_069),yes)
COMPONENT_SOURCE_LIBRARIES += panorama_tr069
COMPONENT_SOURCE_LIBRARIES += jungo_pkg
COMPONENT_CC_DEFINES += PAN_TR069
endif

ifeq ($(PAN_MK_CFG_RPA_SNMP),yes)
COMPONENT_SOURCE_LIBRARIES += panorama_snmp
COMPONENT_CC_DEFINES += PAN_SNMP
COMPONENT_CC_DEFINES += _INTEGRATION_
endif

ifeq ($(PAN_MK_CFG_MHA),yes)
COMPONENT_CC_DEFINES += PAN_MHA
endif

ifdef PAN_BUILD_VER
COMPONENT_CC_DEFINES += PAN_BUILD_VER=\"$(PAN_BUILD_VER)\"
endif

ifndef PAN_USE_SSL
export PAN_USE_SSL := NO
endif
ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/libraries.mk
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/gen/libraries.mk
endif


include common_defs.mk
COMPONENT_CC_DEFINES+=PAN_CFG_DB_DS
COMPONENT_CC_DEFINES+=PAN_DB_DS=YES
COMPONENT_CC_DEFINES+=MW_CORE

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xdiag
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xdiag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xdiag/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/PANORAMA_AGENT/inc/evo
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/LPS/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/msp/msp_core/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/AppEngine/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/common_utils/comn_util/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


