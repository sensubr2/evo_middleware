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
#  Description  :  Script to compile xdb component C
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

include src.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := xdb$(XDBTool)

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES :=
COMPONENT_CC_DEFINES_DEBUG :=

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
  ifeq ($(COMPILER), mips_4_5)
    COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
  endif
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif

ifeq ($(COMPILER),vxworks_6_1)
	COMPONENT_CC_OPTIONS_ADD=-Werror
endif
ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

ifeq ($(TestTools), dbt)
COMPONENT_CC_DEFINES += XTVSER_CONFIG_DBT_ON
endif
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS := ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)

ifeq ($(findstring XTVSER_FEATURE_EMD_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_EMD_SUPPORT)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/pvr/inc
endif

ifeq ($(findstring XTVSER_FEATURE_SIDELOADING_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_SIDELOADING_SUPPORT)
COMPONENT_CC_DEFINES+= ENABLE_SYNC_AND_GO
endif

ifeq ($(findstring USE_OSAL_INTERFACE_API, $(PROJECT_DEFINES)), USE_OSAL_INTERFACE_API)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_OSAL)
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
