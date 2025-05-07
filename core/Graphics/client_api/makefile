#############################################################################
#  Copyright (c) 2013  : NDS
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
#  Description  :  Script to compile graphics_client_api library component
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

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_graphics)
SOURCE_OFFSET:=

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := graphics_client_api

ifndef PLATFORM_GRAPHICS_MAX_SIZE_CLIENT_BLITTER_OP_LIST
COMPONENT_CC_DEFINES+=MAX_SIZE_CLIENT_BLITTER_OP_LIST=4
else
COMPONENT_CC_DEFINES+=MAX_SIZE_CLIENT_BLITTER_OP_LIST=$(PLATFORM_GRAPHICS_MAX_SIZE_CLIENT_BLITTER_OP_LIST)
endif

#************************************************************************
# INCLUDE PATHS
#************************************************************************
# Include paths for MULTIPROCESS SERVICES FEATURE
#*********************************************************

#ifeq ($(strip $(FEATURE_MULTIPROCESS_FRAMEWORK)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics_client_api)/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics_client_api)/rpc_client
#WHY THIS INCLUDE?? COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics_client_api)/services/include

#TODO: REMOVE HARDCODING
COMPONENT_INCLUDE_PATHS+=/vobs/MHC_BUILD/MHC_BuildTree/components/ipc_fw/ipcutil/inc
COMPONENT_INCLUDE_PATHS+=/vobs/MHC_BUILD/MHC_BuildTree/components/ipc_fw/ipc/inc
COMPONENT_INCLUDE_PATHS+=/vobs/MHC_BUILD/MHC_BuildTree/components/ipc_fw/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=/vobs/MHC_BUILD/MHC_BuildTree/components/ipc_fw/systemutil/inc
COMPONENT_INCLUDE_PATHS+=/vobs/MHC_BUILD/MHC_BuildTree/components/Processes/config
#endif


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include src.mk
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

