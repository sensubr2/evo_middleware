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
#  Description  :  builder of RMF Server library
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

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := lua

# This include must be right after the component name

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include ../common_defs.mk
include $(COMPONENTS_DIR)/notification_services/xmppserver/src/server/lua/libraries.mk
endif

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include ../common_defs.mk
endif

PROJECT_SHARED_LIBS+=lua
COMPONENT_OUTPUT_PATH = build_out/lua
COMPONENT_SOURCE_LIBRARIES += lualib

include src.mk
NDS_CODE_ORIGIN=TI


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************
COMPONENT_CC_DEFINES += LUA_USE_POSIX LUA_USE_DLOPEN 
COMPONENT_CPP_OPTIONS_ADD += -Wl,-E
# The following lines are needed for lua to allow shared object loaded at runtime to access function exists in this process
# -Wl,-E - Tell the linker to add all symbols to the dynamic symbol table
# PROJECT_PROCESS_OPTIONS_REMOVE += -Wl,--gc-sections -- will remove this option from the build, has there no refernce to the above function at all in the executable
COMPONENT_PROCESS_OPTIONS_ADD += -Wl,-E -ldl
PROJECT_PROCESS_OPTIONS_REMOVE += -Wl,--gc-sections

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/process.mk


###################
# End of makefile #
###################


