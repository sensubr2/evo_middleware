#############################################################################
#  Copyright (c) 2010  : NDS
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
#  Description  :  makefile for compilation of mediastreamer cunit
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
#                   Compiler defines for this component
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

$(warning NDS_PLATFORM = $(NDS_PLATFORM))
$(warning BUILD_SYSTEM = $(BUILD_SYSTEM))

COMPONENTS_DIR := ../..
$(warning COMPONENTS_DIR = $(COMPONENTS_DIR))

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#*********************************************************
# Compiler defines for this component
#*********************************************************

#
# include list of source files
#

COMPONENT_NAME:=ms_test_mor

include src.mk


#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/xtv/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/xtv/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/tools/CUnit-2.0-2/CUnit/Headers
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += inc
COMPONENT_INCLUDE_PATHS += src/interactive
COMPONENT_INCLUDE_PATHS += src/interactive/msl
COMPONENT_INCLUDE_PATHS += src/interactive/gsoap
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../../../CMS_SYSTEM_INFRASTRUCTURE/SYSTEMSTRING/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../../../CMS_SYSTEM_INFRASTRUCTURE/SYSTEMLANG/inc

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/interactiveheaders

#for dtt simulator
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FOS_INC/nds
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/simulators/dtt_sim/inc/
ifeq ($(ENABLE_MS_DTT_TEST),true) 
COMPONENT_CC_DEFINES += MS_DTT_TEST #should be on only if this is an internal MS test for DTT	
endif

COMPONENT_CC_DEFINES += HDISHIM_USED
COMPONENT_CC_DEFINES += SAT_FRONTEND_SUPPORTED
COMPONENT_CC_DEFINES += DBG_VIA_PRINTF
COMPONENT_CC_DEFINES += INC_VERIFIER
COMPONENT_CC_DEFINES += USING_TDATE
ifeq ($(DYNAMIC), on)
COMPONENT_CC_DEFINES += ENABLE_DYNAMIC
endif # DYNAMIC
COMPONENT_CC_DEFINES += SYSTEM_TYPE_MOR_CDI

include $(NDS_ROOT)/library.mk
LOCAL_PLATFORM_CC_FLAGS := -Werror $(filter-out -Wshadow, $(LOCAL_PLATFORM_CC_FLAGS))


###################
# End of makefile #
###################



