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
#  Description  :  Script to compile xcatalog_manager component C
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
COMPONENTS_DIR := ../../../..

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := xcatalog_manager

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=

#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(NDS_PROJECT),mor)
	XCATALOG_MAKE_MOR_CUSTOMER_SPECIFIC_SCHEMA=off
	ifeq ($(CUSTOMER_CONFIG),GETSDPVR)
		COMPONENT_INCLUDE_PATHS := $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/projects/get/inc   		
		XCATALOG_MAKE_MOR_CUSTOMER_SPECIFIC_SCHEMA=on		
  	endif
	ifeq ($(CUSTOMER), DBSSDPVR)
		COMPONENT_INCLUDE_PATHS := $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/projects/dbs/inc
		XCATALOG_MAKE_MOR_CUSTOMER_SPECIFIC_SCHEMA=on		
	endif			
	ifeq ($(XCATALOG_MAKE_MOR_CUSTOMER_SPECIFIC_SCHEMA), off)	
		COMPONENT_INCLUDE_PATHS := $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/projects/$(PROJ_NAME)/inc
    endif
else
	COMPONENT_INCLUDE_PATHS := $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/projects/$(PROJ_NAME)/inc
endif

ifeq ($(MSDB), on)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/sysinc/stdint/
endif 

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/platform/lnx/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/xcatalog_libraries.mk
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################

