#############################################################################
#  Copyright (c) 2017 : Cisco Video Technologies India Pvt Ltd.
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
#  Description  :  Script to compile smp component C sources
#                  and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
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
#  COMPONENT_SOURCE_LIBRARIES           Libraries to be linked in when building
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  SOURCE_LOCATION                      Source root directory
#  SOURCE_OFFSET                        Offset from the source location
#  BUILD_TYPE                           Type of build
#  DOWNLOAD_TYPE_FOR_NAME               Download type (Background or Foreground)
#  DRIVER_INTERFACE_FOR_NAME            Driver interface name
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_STB                              Set top box identifier
#  NDS_ROOT                             Root of cygwin drive
#  DOWNLOAD_TYPE                        Defines the download type for this box
#  DRIVER_INTERFACE                     Interface for the driver
#  CORE_TYPE                            Core type - 'D' for debug,
#                                       'P' for production/release
#  NDS_BUILD_TYPE                       Type of build
#
##############################################################################
#This is to get the directory path listing for the different components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
COMPONENTS_DIR:= $(NDS_ROOT)/components

include src.mk

#*********Main source include file***************************************
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_moca_manager)/moca_manager_defines.mk

#*********************************************************
# Include paths for this component
# jmb - should not need to list its own include can this be made generic?
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_moca_manager)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_moca_manager)/src/inc

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+=SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
#*********************************************************
# Component library name including GID, Core API, type and
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
# jmb -can this be made automatic from the component root dir name?
COMPONENT_NAME:=moca_manager

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################
