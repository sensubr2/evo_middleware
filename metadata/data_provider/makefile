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
COMPONENTS_DIR:= $(NDS_ROOT)/components
COMP_NAME:=data_provider

LEGACY_DATA_PROVIDER=yes

ifneq ($(FEATURE_LEGACY_VSOAPI_SUPPORT), used)
LEGACY_DATA_PROVIDER= no
endif

ifeq ($(FEATURE_VOD_PHASE3), used)
LEGACY_DATA_PROVIDER= no
endif

ifneq ($(LEGACY_DATA_PROVIDER), yes)
include src.mk

#*********Main source include file***************************************
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/data_provider_libraries.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
# jmb -can this be made automatic from the component root dir name?
  COMPONENT_NAME:=$(COMP_NAME)

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

COMPONENT_SOURCE_LIBRARIES:=packer

ifeq (used, $(strip $(FEATURE_OPEN_APP_SUPPORT)))
ifeq (used, $(strip $(FEATURE_IBSI_SUPPORT)))
COMPONENT_SOURCE_LIBRARIES+=rpc
else
    ifeq (used, $(strip $(FEATURE_EXTENDED_MHSI_SUPPORT)))
    COMPONENT_SOURCE_LIBRARIES+=rpc
    endif
endif
endif

COMPONENT_SOURCE_LIBRARIES+=json_parser_util
ifneq ($(BUILD_UNIT_TEST), yes)
ifeq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=db
endif
endif

else
  # Legacy Data Provider
  #*********************************************************
  # If COMPONENT_NAME is changed, other component level
  # makefiles, project.mk and libraries.mk  may also need to
  # be updated
  #*********************************************************
  COMPONENT_NAME:=$(COMP_NAME)

  #**************** include files **************************
  include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/legacy/libraries.mk

  #*********************************************************
  # List of libraries required by this component:
  #*********************************************************
  COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

  COMPONENT_SOURCE_LIBRARIES += legacy

endif

ifeq ($(BUILD_UNIT_TEST), yes)
COMPONENT_SOURCE_LIBRARIES += dp_test
endif

ifeq (used, $(strip $(FEATURE_VWS_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_VWS_SUPPORT
endif

# DP_MEM_TRACE should be enabled only in debug build
# to trace memory usage of data_provider component
ifeq ($(DP_MEM_TRACE),used)
COMPONENT_CC_DEFINES+=DP_MEM_TRACE
endif

ifeq ($(FEATURE_EXTENDED_MHSI_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_EXTENDED_MHSI_SUPPORT
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################
