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
#  Description  :  Script to compile catalog component C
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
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
# Enable parambag test application.
#*********************************************************
#ENABLE_PARAMBAG_TEST:=used

#**************************************************************************
# If component is build in debug mode then enable default
# debug level for MHC. This needs to exported while
# compiling MHC source files in debug mode.
# Default value for this is '6'.
# Debug levels for MHC are
#	0. No severity is required.
#	1. Anything from which the STB cannot recover.
#	2. Critical errors from which there is no recovery code.
#	3. Intended for errors from which the component can recover.
#	4. Should be used for any unexpected flow.
#	5. To report major events in normal flow.
#	6. For high priority normal trace messages.
#	7. For low priority normal trace messages.
#	8. Exit level.
#	9. Entry level.
# UPNP_DEBUG_LEVEL value is upnp debug specific, it has 4 levels
# UPNP_CRITICAL = 1
# UPNP_PACKET = 2
# UPNP_INFO = 3
# UPNP_ALL = 4
# UPNP_DEBUG_LEVEL=0 means logs are disabled for UPnP
# IMPORTANT: If you want to enable UPnP logs always Initialize
#            UPNP_DEBUG_LEVEL to 1
#**************************************************************************
UPNP_DEBUG_LEVEL=0
#**************************************************************************
# Check for middleware type and perform action. This should be given as
# command line parameter or provide in the parent make file of the project.
#
# Note: This value shall be available to MHC as well as to all the clients
# of MHC during compilation because will affect the include path.
#**************************************************************************
#This is to get the directory path listing for the different components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#************************************************************************
# This is to get the directory path listing for the different components
#************************************************************************

COMPONENTS_DIR:=$(NDS_ROOT)/components

#*********Main source include file***************************************
#include $(COMPONENTS_DIR)/parambag/parambag_libraries.mk
include src.mk


#*********************************************************
# Include paths for this component.
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_network_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/libupnp/upnp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/libupnp/upnp/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/libupnp/upnp/port/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/libupnp/build/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/libupnp/threadutil/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/libupnp/ixml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/libupnp/ixml/src/inc

#**************************
# Include MHC source files
#**************************
COMPONENT_CC_DEFINES+=DEBUG
include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated.
#*********************************************************
COMPONENT_NAME:=UPNP

#*********************************************************
# If component is build in debug mode then enable debug
# level for UPNP.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=UPNP_DEBUG_LEVEL=$(UPNP_DEBUG_LEVEL)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################
