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
# Enable navigator test application.
#*********************************************************
#ENABLE_navigator_TEST:=used

#**************************************************************************
# If component is build in debug mode then enable default
# debug level for NAV. This needs to exported while
# compiling NAV source files in debug mode.
# Default value for this is '6'.
# Debug levels for NAV are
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
#**************************************************************************
NAV_DEBUG_LEVEL=9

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
#include $(COMPONENTS_DIR)/navigator/navigator_libraries.mk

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
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)

ifeq ($(FEATURE_SECURE_HOME_NETWORK_SUPPORT),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
endif

ifeq ($(FEATURE_GLOBAL_SEARCH),used)
COMPONENT_CC_DEFINES+=ENABLE_GSA_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/gsa_nav_plugin
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/gsa_nav_plugin
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/content_util/code/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/port
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_network_wrap)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_upnp)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/src/upnp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_SSM_UPNP)

#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/UPNP_EVO/libupnp/upnp/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/UPNP_EVO/libupnp/ixml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/code
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/
#*********************************************************
# Component definess
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=
COMPONENT_CC_DEFINES+=LINT_RESTORE=

#*********************************************************
# If component is build in debug mode then enable debug
# level for MHC.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=NAV_DEBUG_LEVEL=$(NAV_DEBUG_LEVEL)
endif
#COMPONENT_CC_DEFINES+=NAV_DEBUG_LEVEL=$(NAV_DEBUG_LEVEL)

ifeq ($(FEATURE_MEDIA_CENTER),used)
COMPONENT_CC_DEFINES+=NAV_ENABLE_MEDIACENTER_CHANGES
endif
# To perform and get memory leak analysis debug logs
#COMPONENT_CC_DEFINES+=NAV_MEMORY_LEAK_ANALYSIS

# To enable extended Navigator debug logs
#COMPONENT_CC_DEFINES+=ENABLE_EXTD_DBG

#To enable Livestreaming Milestone debug
ifeq ($(LS_MLS_D), on)
ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_CC_DEFINES+=ENABLE_MGW_MILESTONE_DBG
endif
ifeq ($(FEATURE_MEDIA_GATEWAY_CLIENT),used)
COMPONENT_CC_DEFINES+=ENABLE_IPC_MILESTONE_DBG
endif
endif

ifeq ($(FEATURE_MRDVR_SRS_CLIENT),used)
COMPONENT_CC_DEFINES+=MRDVR_SRS_CLIENT
endif

ifeq ($(FEATURE_BG_UPNP_DEVICE_DISCOVERY), used)
COMPONENT_CC_DEFINES+=ENABLE_BG_DEVICE_DISCOVERY
endif

# Temporary solution until GSA removes contentID & originType from result element.
ifneq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_CC_DEFINES+=EVOLUTION_GSA_CONFIG
endif

ifeq ($(FEATURE_SECURE_HOME_NETWORK_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_SECURE_HOME_NETWORK_SUPPORT
endif

#DVR Server Iteration2
ifeq ($(FEATURE_MR_DVR_CLIENT_PH2),used)
COMPONENT_CC_DEFINES+=ENABLE_SERIES_COLLAPSE_SUPPORT
COMPONENT_CC_DEFINES+=ENABLE_MR_DVR_CLIENT_PH2
endif
#**************************
# Include MHC source files
#**************************
include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated.
#*********************************************************
COMPONENT_NAME:=navigator

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################
