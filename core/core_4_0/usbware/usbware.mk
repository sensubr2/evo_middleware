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
#  CORE_CONFIGURATION_DEFINES           Compiler defines configured specific to
#                                       a project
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

#########################
# Core_4_0 SUB MODULES  #
#########################
COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/core_4_0_libraries.mk

LIBRARIES_MAKEDIR_port := $(LIBRARIES_SRCDIR_core_4_0)/usbware/port
LIBRARIES_OUTDIR_port := $(LIBRARIES_SRCDIR_core_4_0)/usbware/port

LIBRARIES_MAKEDIR_jos := $(LIBRARIES_SRCDIR_core_4_0)/usbware/jos
LIBRARIES_OUTDIR_jos := $(LIBRARIES_SRCDIR_core_4_0)/usbware/jos

LIBRARIES_MAKEDIR_dev := $(LIBRARIES_SRCDIR_core_4_0)/usbware/dev
LIBRARIES_OUTDIR_dev := $(LIBRARIES_SRCDIR_core_4_0)/usbware/dev

LIBRARIES_MAKEDIR_jclass := $(LIBRARIES_SRCDIR_core_4_0)/usbware/jclass
LIBRARIES_OUTDIR_jclass := $(LIBRARIES_SRCDIR_core_4_0)/usbware/jclass

LIBRARIES_MAKEDIR_protocols := $(LIBRARIES_SRCDIR_core_4_0)/usbware/protocols
LIBRARIES_OUTDIR_protocols := $(LIBRARIES_SRCDIR_core_4_0)/usbware/protocols

LIBRARIES_MAKEDIR_vendor := $(LIBRARIES_SRCDIR_core_4_0)/usbware/vendor
LIBRARIES_OUTDIR_vendor := $(LIBRARIES_SRCDIR_core_4_0)/usbware/vendor

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/treck/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/config
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/dev/usb
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/jos/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/include/port
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/include/port/host
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/include/port/os
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/vendor/ndsbharti/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/vendor/ndsbharti/bharti
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/protocols/qmi/service
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/usbware/protocols/qmi/include