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
#  Description  :  Script to compile section_filter_manager client component C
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


#****************************************************************************
# Relative path to the components directory from the location of the makefile
#****************************************************************************
COMPONENTS_DIR := ../../../../

#**********************************************************
# src.mk contains a list of .c source files for a component
#**********************************************************
include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := rcm_labrat_simulators

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := TYPE_TO_STRING_ON


# Definitions for Xosglue taken from Media Streamer
COMPONENT_CC_DEFINES+= \
	XTVSER_CONFIG_LINUXPC \
	USE_OSGLUE_FOR_XOSGLUE=1 \
	USHRT_MAX=65535


#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm_test/rcm/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rcm/test/labrat/inc 
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rcm/test/labrat/sqlite3/inc 

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rcm/projects/pdl/stubs

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/xutils/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/xdebug/inc


#*********************************************************
# Libraries (identified by a logical name) that this 
# component needs to link into a final executable.
#*********************************************************
COMPONENT_SOURCE_LIBRARIES := 


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/rcm_libraries.mk
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


