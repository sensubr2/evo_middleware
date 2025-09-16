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

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************

COMPONENT_NAME:=smp_stub

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+= \
		XTVSER_CONFIG_LINUXPC \
		USE_OSGLUE_FOR_XOSGLUE=1 \
		XTVSER_CONFIG_PLATFORM_PC \
		MAP_LOCKED=12 \
		XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1 \
		STBS_PROBLEMS

COMPONENT_CC_DEFINES+= \
		SD_OUTPUT # or HD_OUTPUT

#
# default values that will effect the generic src.mk file
#
CDI_VERSION=issue4_4
USE_DYNAMIC_CATALOG=true
USE_DYNAMIC_GRID=true
USE_CDL=true



#
# include generic source files
#
include src.mk

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

# Note : May be we need to define STB_OUTPUT (see makefile.old)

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

COMPONENT_INCLUDE_PATHS+=

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_xtvser)/cdl/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)/mediastreamer/inc


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_OUTPUT_PATH:=presentation_services
#include $(NDS_ROOT)/process.mk

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
