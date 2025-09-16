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
COMPONENT_NAME := rcm
COMPONENT_CC_DEFINES :=

COMPONENT_INCLUDE_PATHS :=

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES


COMPONENT_SOURCE_LIBRARIES :=

ifeq ($(LABRAT),TRUE)
 COMPONENT_SOURCE_LIBRARIES += rcm_labrat_simulators
 COMPONENT_SOURCE_LIBRARIES += sqlite3__rcm
COMPONENT_SOURCE_LIBRARIES += xosglue
COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)
# COMPONENT_SOURCE_LIBRARIES += rcm
endif

COMPONENT_SOURCE_LIBRARIES += rcm_framework

ifeq ($(findstring XTVSER_CONFIG_RCM_SKY_FLAVOR, $(PROJECT_DEFINES)), XTVSER_CONFIG_RCM_SKY_FLAVOR)
    ifeq ($(findstring XTVSER_FEATURE_DTUNE, $(PROJECT_DEFINES)), XTVSER_FEATURE_DTUNE)
        COMPONENT_SOURCE_LIBRARIES += rcm_orchid_projects
    else
        COMPONENT_SOURCE_LIBRARIES += rcm_pvod_projects
    endif
endif

ifeq ($(findstring XTVSER_CONFIG_RCM_FOXTEL_FLAVOR, $(PROJECT_DEFINES)), XTVSER_CONFIG_RCM_FOXTEL_FLAVOR)
    ifeq ($(findstring XTVSER_FEATURE_SUPPORT_4SR, $(PROJECT_DEFINES)), XTVSER_FEATURE_SUPPORT_4SR)
        COMPONENT_SOURCE_LIBRARIES += rcm_foxtel_iq2_projects
    else
        COMPONENT_SOURCE_LIBRARIES += rcm_foxtel_pvod_projects
    endif
endif

ifeq ($(findstring XTVSER_CONFIG_RCM_MOR_FLAVOR, $(PROJECT_DEFINES)), XTVSER_CONFIG_RCM_MOR_FLAVOR) 
    COMPONENT_SOURCE_LIBRARIES += rcm_mor_projects
endif



	
include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/rcm_libraries.mk
include $(NDS_ROOT)/library.mk
