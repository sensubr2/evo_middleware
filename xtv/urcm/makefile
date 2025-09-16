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
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile URCM component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: slingare $$Date: 2013/11/06 10:04:17 $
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

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENT_NAME := urcm

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_urcm)
SOURCE_OFFSET:=src/

ifneq (used, $(strip $(ENABLE_URCM_XDEBUG_SUPPORT)))
  COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DIRECT_PRINTF=printf
endif

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
  COMPONENT_CC_DEFINES += FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_XTV_TWO_STEP_INIT)))
  COMPONENT_CC_DEFINES += FEATURE_XTV_TWO_STEP_INIT
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
  COMPONENT_CC_DEFINES += FEATURE_EMD_SUPPORT
endif

ifeq ($(FEATURE_INFINITE_UX_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_INFINITE_UX_SUPPORT
endif

include src.mk

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/export
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/content_util/code/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
  COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
 COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_AppEngine)
 COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
endif

CONFIG_FILE:= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/inc/projects/$(TARGET)/urcm_defines.h
CONFIG_FILE_EXISTS:= $(shell if [ -f $(CONFIG_FILE) ]; then echo exists; fi;)
ifeq ($(CONFIG_FILE_EXISTS),exists)
  COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/inc/projects/$(TARGET)
else
  COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/inc/projects/default
endif

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

