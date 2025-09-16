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
#  Description  :  Script to compile xdebug component C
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this componen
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

include src.mk



#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := ms_test_fusion

#*********************************************************
# Compiler defines for this component
#*********************************************************


COMPONENT_CC_DEFINES :=  
COMPONENT_CC_DEFINES_DEBUG :=

ifeq ($(findstring HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT,${FUSION_PROFILE_DEFINES}), HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT)
COMPONENT_CC_DEFINES += ENABLE_PLAY_FROM_NON_TS
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS := ./inc
COMPONENT_INCLUDE_PATHS += ../../inc


COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/inc 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/shared/inc 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/simulators 



# USM
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/usm/inc 

# Mocks
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/msl/src/mock/inc


# Tested component group
# COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/inc
# COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/shared/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mcm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mpm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/camm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/fem/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/bem/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/sim/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/sfm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/sfm/src/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/pdm/inc

# system libaries
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemobject/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemtime/inc

# system control and diagnostics
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc

# platform specific
COMPONENT_INCLUDE_PATHS += $(PLATFORM_ROOT)

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/msl/inc/com

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/msl/services/msl
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/msl/inc/com
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/msl/services/msl/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/msl/inc


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk


#LOCAL_PLATFORM_CC_FLAGS := -Werror $(filter-out -Wshadow, $(LOCAL_PLATFORM_CC_FLAGS))
# msl_srv_bem generates a warning.


###################
# End of makefile #
###################


