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
#  Description  :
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

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

COMPONENT_NAME:=f2_mdm_stub


include src.mk

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+= \
	XTVSER_CONFIG_LINUXPC \
	USE_OSGLUE_FOR_XOSGLUE=1 \
	XTVSER_CONFIG_PLATFORM_PC \
	XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1

ifeq ($(DUMMY_BUILD_OPTION), YES)
COMPONENT_CC_DEFINES+= DUMMY_BUILD_OPTION
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************


#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS+= \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
	$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
	$(COMPONENTS_DIR)/media_services/mcm/inc \
	$(COMPONENTS_DIR)/media_services/mdm/inc \
        $(COMPONENTS_DIR)/media_services/mpm/inc \
	$(COMPONENTS_DIR)/system_libraries/diag/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/shared/inc \
	$(COMPONENTS_DIR)/cdl/inc \



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_OUTPUT_PATH:=presentation_services
#include $(NDS_ROOT)/process.mk

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
