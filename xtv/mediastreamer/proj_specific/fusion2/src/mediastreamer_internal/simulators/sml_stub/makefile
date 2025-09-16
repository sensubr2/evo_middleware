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

COMPONENTS_DIR:=$(NDS_ROOT)/components

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************

COMPONENT_NAME:=sml_stub

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+= \
	CDI_IOCTL_DEFINITIONS=\"ioctl_magic.h\" \
	XTVSER_CONFIG_LINUXPC \
	USE_OSGLUE_FOR_XOSGLUE=1 \
	XTVSER_CONFIG_PLATFORM_PC \
	DEBUG \
	STBS_PROBLEMS \
	XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1 

ifeq ($(DUMMY_BUILD_OPTION), YES)
COMPONENT_CC_DEFINES+= DUMMY_BUILD_OPTION
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#COMPONENT_SOURCE_LIBRARIES:=sim_toolbox_src 

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/inc \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/xtvser/inc \
	$(COMPONENTS_DIR)/media_services/msm/mediastreamer_internal/simulators/sml_stub/export \
	$(COMPONENTS_DIR)/media_services/msm/mediastreamer_internal/simulators/stbs_stubs/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_OUTPUT_PATH:=presentation_services
#include $(NDS_ROOT)/process.mk

# LIBRARIES_MAKEDIR_$(COMPONENT_NAME) := comms_services/http/src/http/
# LIBRARIES_OUTDIR_$(COMPONENT_NAME)  := comms_services/http/lib/

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
