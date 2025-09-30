#############################################################################
#  Copyright (c) 2005-2012  : NDS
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
#  Description  :  Script to compile information_services HTTP library component C 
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


COMPONENT_NAME:=dhcp
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk
NDS_CODE_ORIGIN=TF



#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************

#*********************************************************
# Compiler defines for this component
#*********************************************************


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

COMPONENT_SOURCE_LIBRARIES :=
COMPONENT_SOURCE_LIBRARIES += dhcp_api
COMPONENT_SOURCE_LIBRARIES += dhcp_iscdhcp
#COMPONENT_SOURCE_LIBRARIES += dhcp_libc

#*********************************************************
# Include paths for this component
#*********************************************************

# Fusion Source
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS:= 
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/comms_services/dhcp/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
#Evolution
else
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/inc 
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc 	
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
