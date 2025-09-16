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

COMPONENT_NAME:=metadata_temp

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+= \
		XTVSER_CONFIG_LINUXPC \
		USE_OSGLUE_FOR_XOSGLUE=1 \
		XTVSER_CONFIG_PROJECT_DIRECTV \
		XTVSER_CONFIG_PLATFORM_PC \
		meta_BUILD_IXTV \
		META_BUILD_IFRAME_DSS \
		META_BUILD_IFRAME_ATSC \
		META_BUILD_IFRAME_AVC_SKYHD \
		MEDIA_STREAMER \
		RASP_BUILD_DSS \
		_LIB \
		DEBUG \
		STBS_PROBLEMS \
		XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1 

# 		XHN_DEMO \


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
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/xtvser/metadata/inc \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/xtvser/metadata/export \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/inc \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/xtvser/inc \
	$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI) \


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_OUTPUT_PATH:=presentation_services
#include $(NDS_ROOT)/process.mk

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
