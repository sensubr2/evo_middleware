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
# ---------------------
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
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

include $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_common_utils)/common_utils_libraries.mk

COMPONENT_NAME :=common_utils

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES:=comn_util

ifeq ($(ZLIB_SUPPORT),used)

COMPONENT_SOURCE_LIBRARIES+=zlib
endif

ifeq ($(FEATURE_THREADPOOL_UTIL_USED),used)
COMPONENT_SOURCE_LIBRARIES+=threadpool_util
endif

ifeq ($(FEATURE_OPEN_APP_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=http_client
endif

ifeq ($(FEATURE_SYSTEMTIME_WRAPPER),used)
COMPONENT_SOURCE_LIBRARIES+=systemtime_wrapper
endif

ifeq ($(FEATURE_CMAF_2_0),used)
COMPONENT_SOURCE_LIBRARIES+=json-c
COMPONENT_SOURCE_LIBRARIES+=libLoggingFI
endif


ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################
