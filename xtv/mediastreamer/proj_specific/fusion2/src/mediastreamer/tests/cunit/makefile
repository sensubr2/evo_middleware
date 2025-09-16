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

COMPONENTS_DIR:=$(NDS_ROOT)/components

$(warning COMPONENTS_DIR = $(COMPONENTS_DIR))

# COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_OPTIONS_ADD    := -Werror -g -static
COMPONENT_CPP_OPTIONS_ADD    := -Werror
COMPONENT_CC_OPTIONS_REMOVE :=
#
# include list of source files
#
COMPONENT_NAME:=ms_cunit
# TEST_KERN_LIB := YES

include src.mk


ifeq ($(findstring HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT,${FUSION_PROFILE_DEFINES}), HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT)
COMPONENT_CC_DEFINES += ENABLE_PLAY_FROM_NON_TS
endif

#*********************************************************
# Components to link to this project
#*********************************************************


#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/inc 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/shared/inc 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/simulators 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mcm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/tests/cunit/src/interactive/msl

include $(NDS_ROOT)/library.mk



###################
# End of makefile #
###################



