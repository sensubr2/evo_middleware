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
#  Description  :  Script to compile xsetup component C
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
COMPONENTS_DIR := ../

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := xpsched

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES := XQUOTA_USE_DEFAULT_CONFIG
COMPONENT_CC_DEFINES_DEBUG :=

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
  ifeq ($(NDS_PLATFORM),mbot)
	COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
  endif
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif

ifeq ($(NDS_BUILD_TYPE), release)
ifeq ($(FDT),on)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
  COMPONENT_CC_DEFINES += PSC_DEBUG_ON
endif  
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

ifdef XQUOTA_INTERNAL_SPECIFIED_QUOTA_USER
	COMPONENT_CC_DEFINES += XQUOTA_INTERNAL_SPECIFIED_QUOTA_USER
endif

ifdef XQUOTA_INTERNAL_SPECIFIED_QUOTA_NETWORK
	COMPONENT_CC_DEFINES += XQUOTA_INTERNAL_SPECIFIED_QUOTA_NETWORK
endif

ifdef XQUOTA_INTERNAL_SPECIFIED_SCHEME_PCT
	COMPONENT_CC_DEFINES += XQUOTA_INTERNAL_SPECIFIED_SCHEME_PCT=$(XQUOTA_INTERNAL_SPECIFIED_SCHEME_PCT)
endif

ifdef XQUOTA_INTERNAL_SPECIFIED_SCHEME_ABSOLUTE
	COMPONENT_CC_DEFINES += XQUOTA_INTERNAL_SPECIFIED_SCHEME_ABSOLUTE=$(XQUOTA_INTERNAL_SPECIFIED_SCHEME_ABSOLUTE)
endif

ifdef XQUOTA_EXTERNAL_SPECIFIED_QUOTA_USER
	COMPONENT_CC_DEFINES += XQUOTA_EXTERNAL_SPECIFIED_QUOTA_USER
endif

ifdef XQUOTA_EXTERNAL_SPECIFIED_QUOTA_NETWORK
	COMPONENT_CC_DEFINES += XQUOTA_EXTERNAL_SPECIFIED_QUOTA_NETWORK
endif

ifdef XQUOTA_EXTERNAL_SPECIFIED_SCHEME_PCT
	COMPONENT_CC_DEFINES += XQUOTA_EXTERNAL_SPECIFIED_SCHEME_PCT=$(XQUOTA_EXTERNAL_SPECIFIED_SCHEME_PCT)
endif

ifdef XQUOTA_EXTERNAL_SPECIFIED_SCHEME_ABSOLUTE
	COMPONENT_CC_DEFINES += XQUOTA_EXTERNAL_SPECIFIED_SCHEME_ABSOLUTE=$(XQUOTA_EXTERNAL_SPECIFIED_SCHEME_ABSOLUTE)
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += ./inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/src/common_h
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpsched/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpsched/inc/$(PROJ_NAME)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
ifeq ($(PROJ_NAME), mor)
	COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


