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
#  Type of file :  makefile
#  Description  :  Project makefile for the Fusion 2 project.
##############################################################################
#
#  Modification History
#  --------------------
#
#  $Revision: 1.37 $$Author: jerrardm $$Date: 2005/10/05 15:52:08 $
#
##############################################################################
# Expected command line inputs:
# -----------------------------
# NDS_ROOT:=value
#   - The current directory
# NDS_BUILD_ROOT:=value
#   - Your choice, example c:/build1
# NDS_PLATFORM:=value
#	- win32
# NDS_PROJECT:=value
#	- fusion2
# NDS_STB:=value
#	- winpc
#
# Expected environment inputs:
# ----------------------------
# LIB  (see buildit)
#   -
# Example us usage:
# -----------------
# make NDS_PLATFORM:=win32 \
#      NDS_PROJECT:=fusion2 \
#      NDS_STB:=winpc \
#      NDS_ROOT:=<this directory> \
#      NDS_BUILD_ROOT:=c:/build1
include $(NDS_PROJECTS_ROOT)/$(NDS_PROJECT)/libraries.mk

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
# Identifiers as used in the name given to the verifier
# Refer to document STA16620
##################################################################

ifeq "$(PLATFORM_IDENTIFIER)" ""
$(warning TBD: PLATFORM_IDENTIFIER required - mod required to platform.mk)
endif

PRODUCT_IDENTIFIER:=
$(warning TBD: PRODUCT_IDENTIFIER required - mod required to project makefile)

PROJECT_IDENTIFIER:=
$(warning TBD: PROJECT_IDENTIFIER required - mod required to project makefile)

##################################################################
# PROJECT_PREBUILT_LIBRARIES
##################################################################

PROJECT_PREBUILT_LIBRARIES:=


##################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
##################################################################

LOCAL_COMPONENTS:=
LOCAL_COMPONENTS+=$(PROCESSES_EVO)/system_control_and_diagnostics_process

##################################################################
#
# Project-specific defines.
#
##################################################################

ifeq ($(SSM_BUILD_TYPE), CLIENT)
PROJECT_DEFINES += CLIENT_ONLY
endif

ifeq ($(SSM_BUILD_TYPE), SERVER)
PROJECT_DEFINES += SERVER_ONLY
endif

ifeq ($(SSM_BUILD_TYPE), CLIENT_AND_SERVER)
PROJECT_DEFINES += CLIENT_AND_SERVER
endif

ifeq ($(NDS_PLATFORM), PHI_STM_ST20_OS20_GNS_01)
	PROJECT_DEFINES+=PLATFORM_PHI_STM_ST20_OS20_GNS_01
endif

PROJECT_DEFINES+=SSM_COMPONENT_TEST
ifeq (,$(NDS_KW_PROFILE))
PROJECT_DEFINES+=SSM_COMPONENT_TEST_PRINT
endif

ifeq ($(FUSION_HOME_NETWORK_SUPPORTED), YES)
FUSION_PROFILE_DEFINES+=FUSION_HOME_NETWORK_SUPPORTED
endif

##################################################################
#
# NDS specific define overrides.
#
##################################################################

override NDS_DEFINES:=

##################################################################
#
# Project-specific MAKE_ARGS.
#
##################################################################

PROJECT_MAKE_ARGS:=

# DO NOT REMOVE THESE INCLUDES FROM THE BOTTOM OF THIS FILE

##################################################################
#
# Include the global fusion2 makefile in which the targets
# are defined
#
##################################################################

-include $(NDS_PROJECTS_ROOT)/fusion2/makefile

##################################################################
# End of File.
##################################################################
