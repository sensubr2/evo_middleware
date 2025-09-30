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
#  Description  :  Script to compile information_services SIM library component C 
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

COMPONENTS_DIR:=$(NDS_ROOT)/components

#COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************

COMPONENT_NAME:=pppd_server

NDS_CODE_ORIGIN=TF
#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES        := PPPD_SERVER
COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=

ifeq ($(DUMMY_BUILD_OPTION), YES)
COMPONENT_CC_DEFINES+= DUMMY_BUILD_OPTION
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
PROJECT_PREBUILT_LIBRARIES:=
COMPONENT_SOURCE_LIBRARIES:=
#COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=SSM_SERVER
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
#COMPONENT_SOURCE_LIBRARIES+=SYSTEMUTIL
#COMPONENT_SOURCE_LIBRARIES+=systemitc
#COMPONENT_SOURCE_LIBRARIES+=SYSINIT_SERVER
#COMPONENT_SOURCE_LIBRARIES+=SYSINIT_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=diag_log 
#COMPONENT_SOURCE_LIBRARIES+=memman
#COMPONENT_SOURCE_LIBRARIES+= systemconfig

#*********************************************************
# Include paths for this component
#*********************************************************
#    c:/cygwin/usr/include/   \
#    c:/cygwin/usr/include/w32api   \

# Fusion Source
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
	COMPONENT_INCLUDE_PATHS:= \
    $(COMPONENTS_DIR)/comms_services/ncm/inc       \
	$(COMPONENTS_DIR)/comms_services/pppd/inc       \
	$(COMPONENTS_DIR)/comms_services/pppd/src/inc       \
	$(COMPONENTS_DIR)/comms_services/pppd/src/server/inc	\
	$(COMPONENTS_DIR)/comms_services/pppd/src/server/inc/bsd \
	$(COMPONENTS_DIR)/comms_services/modem/inc	\
    $(COMPONENTS_DIR)/infrastructure/systemcommon/inc/ \
    $(COMPONENTS_DIR)/misc_libraries/ipc/inc \
    $(COMPONENTS_DIR)/system_libraries/memman/inc \
    $(COMPONENTS_DIR)/system_libraries/systemitc/inc \
    $(COMPONENTS_DIR)/system_libraries/systemutil/inc \
    $(COMPONENTS_DIR)/system_resource_management/ssm/inc \
    $(COMPONENTS_DIR)/system_resource_management/ssm/src/common_headers \
    $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
    $(COMPONENTS_DIR)/infrastructure/systemcommon/inc/ \
    $(COMPONENTS_DIR)/misc_libraries/diag/inc \
    $(COMPONENTS_DIR)/misc_libraries/zlib/inc \
    $(COMPONENTS_DIR)/system_libraries/systemconfig/inc \
    $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc
#Evolution
else
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
       COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/api_4_0/inc	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/src/server/xnet	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/pppd/inc 
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/pppd/src/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/pppd/src/server/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/pppd/src/server/inc/bsd
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/pppd/src/inc/modem/inc	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ipc_fw/ipc/inc	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FOS_INC
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/VGV/include	
endif
    


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_OUTPUT_PATH:=comms_services/pppd/mock/clientlibrary
#include $(NDS_ROOT)/process.mk

#LIBRARIES_MAKEDIR_$(COMPONENT_NAME) := bootstrap_loader/bsl/src/
#LIBRARIES_OUTDIR_$(COMPONENT_NAME)  := 

#include $(COMPONENTS_DIR)/ncm/ncm_libraries.mk

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
