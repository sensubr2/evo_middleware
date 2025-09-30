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
#  Description  :  Script to compile GSA CMDC Plugin test library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: Dilip K $$Date: 19/10/2011 10:40:17 $
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  NDS_BUILD_TYPE_TMP_INITAL            Initial of build type
#  NDS_BUILD_TYPE_TMP                   Type of build
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#  RCS_ID_STR
#
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_BUILD_TYPE                       Type of build
#  PLATFORM_IDENTIFIER                  What chipset is being compiled
#  NDS_ROOT                             Root of cygwin drive
#
##############################################################################
#This is to get the directory path listing for the different components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_gsa_cmdc_plugin_test)

SOURCE_OFFSET:=./

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
ifneq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_CC_DEFINES+=EVOLUTION_GSA_CMDC_PLUGIN_CONFIG=1
ifeq ($(NDS_BUILD_TYPE), debug)
DIAG_DEBUG_LEVEL:=9
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
endif
endif
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := gsa_cmdc_plugin_test

#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
	COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/system_libraries/diag/inc \
	$(COMPONENTS_DIR)/system_libraries/memman/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemalarm/inc \
	$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/mock/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
	$(COMPONENTS_DIR)/system_libraries/systemitc/inc \
	$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
	$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
	$(COMPONENTS_DIR)/common_middleware/mh_gsa/inc \
	$(COMPONENTS_DIR)/common_middleware/mh_gsa/src/inc \
	$(COMPONENTS_DIR)/common_middleware/mh_gsa/port/fusion/inc \
	$(COMPONENTS_DIR)/misc_libraries/cmdc/test/inc \
	$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
	$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers \
	$(COMPONENTS_DIR)/common_middleware/gsa_cmdc_plugin/inc \
	$(COMPONENTS_DIR)/common_middleware/gsa_cmdc_plugin/src/inc \
	$(COMPONENTS_DIR)/common_middleware/gsa_cmdc_plugin/test/inc \
	$(COMPONENTS_DIR)/misc_libraries/cmdc/inc \
	$(COMPONENTS_DIR)/system_libraries/systemconfig/inc
else
	COMPONENT_INCLUDE_PATHS:=
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/content_util/code/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/gsa/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/gsa_cmdc_plugin/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/gsa_cmdc_plugin/src/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/gsa_cmdc_plugin/test/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/msp/msp_core/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_utils/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/cmdc/test/inc
	#CMCF Include
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc
#	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/gsa_cmdc_plugin/test/mock/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmdc/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FOS_INC
	COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
endif

LIBRARIES_MAKEDIR_src := $(LIBRARIES_MAKEDIR_gsa_cmdc_plugin_test)/test/src
LIBRARIES_OUTDIR_src := $(LIBRARIES_MAKEDIR_gsa_cmdc_plugin_test)/test/src

ifneq (cdi,$(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_hdi)
endif

ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif

ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################

