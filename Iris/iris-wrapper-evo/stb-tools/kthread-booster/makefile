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
#  Description  :  Script to compile kernel thread booster source and creating bin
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
#*********Main source include file***************************************

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk


COMPONENT_OUTPUT_PATH:=$(LIBRARIES_SRCDIR_iris-wrapper-evo)/bin
COMPONENT_NAME:=kthread-booster

#*********************************************************
# List of files to be compiled.
#*********************************************************
ifneq ($(NDS_BUILD_TYPE),release)
COMPONENT_CC_DEFINES += ENABLE_KTHREAD_BOOSTER_DEBUG
endif

ifeq ($(filter-out aoztb1 aozsb1 aozsb2, $(TARGET)),)
COMPONENT_CC_DEFINES += DAI_BOOST_THREAD_NAMES='"kworker,flush-"'
endif

#In osn 73565 platform /proc is disabled in runtime so enabling PID based kbooster
ifeq ($(filter-out nophb2, $(TARGET)),)
COMPONENT_CC_DEFINES += ENABLE_PID_BASED_KBOOSTER
endif

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/process.mk

###################
# End of Makefile #
###################
