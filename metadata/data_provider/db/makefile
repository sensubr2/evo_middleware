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
include src.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components

#*********Main source include file***************************************
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/db/db_libraries.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
# jmb -can this be made automatic from the component root dir name?
COMPONENT_NAME:=db

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

COMPONENT_SOURCE_LIBRARIES:=event
COMPONENT_SOURCE_LIBRARIES+=service
COMPONENT_SOURCE_LIBRARIES+=od

ifeq ($(FEATURE_RCE_SUPPORT),used)
    COMPONENT_SOURCE_LIBRARIES+=bookmark
endif

ifeq ($(FEATURE_PPVR_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=pvr
endif

ifeq ($(FEATURE_IP_CMDC_SI_CLIENT),used)
COMPONENT_SOURCE_LIBRARIES+=cal
else
ifeq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=ral
endif
endif

ifeq ($(FEATURE_IBSI_SUPPORT),used)
ifeq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=ibsi
endif
endif

ifeq ($(FEATURE_EXTENDED_MHSI_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_EXTENDED_MHSI_SUPPORT
endif


#*********************************************************
# If component is build in debug mode then enable debug
# level for DB Module.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
ifndef $(DB_DEBUG_LEVEL)
DB_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=DB_DEBUG_LEVEL=$(DB_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DB_DEBUG_LEVEL)
endif

# DP_MEM_TRACE should be enabled only in debug build
# to trace memory usage of data_provider component
ifeq ($(DP_MEM_TRACE),used)
COMPONENT_CC_DEFINES+=DP_MEM_TRACE
endif

ifeq ($(FEATURE_INFINITE_UX_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_INFINITE_UX_SUPPORT
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################
