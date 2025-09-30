#############################################################################
#  Copyright (c) 2009  : NDS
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
#  Description  :  Project makefile for the Evolution 2 project.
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
#	- evolution2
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
#      NDS_PROJECT:=evolution2 \
#      NDS_STB:=winpc \
#      NDS_ROOT:=<this directory> \
#      NDS_BUILD_ROOT:=c:/build1


##################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
##################################################################
LOCAL_COMPONENTS:=

##################################################################
#
# Project-specific MAKE_ARGS.
#
##################################################################
PROJECT_MAKE_ARGS:=

include $(VOB_ROOT)/$(MOR_DRIVER_VOB)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk
include $(VOB_ROOT)/$(MOR_DRIVER_VOB)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/platform.mk

all::
	@echo Start Makefile -----------------------------------------------------------------------------------!
	PLATFORM_STRIP="$(strip $(LOCAL_PLATFORM_STRIP))" LOCAL_PLATFORM_CC_FLAGS="$(strip $(LOCAL_PLATFORM_CC_FLAGS))" LOCAL_PLATFORM_CPP_FLAGS="$(strip $(LOCAL_PLATFORM_CPP_FLAGS))" LOCAL_PLATFORM_PROCESS_LD_FLAGS="$(strip $(LOCAL_PLATFORM_PROCESS_LD_FLAGS))" LOCAL_PLATFORM_AR_FLAGS="$(strip $(LOCAL_PLATFORM_AR_FLAGS))" LOCAL_PLATFORM_CC="$(strip $(LOCAL_PLATFORM_CC))" LOCAL_PLATFORM_LD="$(strip $(LOCAL_PLATFORM_LD))" LOCAL_PLATFORM_CPP="$(strip $(LOCAL_PLATFORM_CPP))" ./compil_webkitqt5.sh
	@echo End Makefile   -----------------------------------------------------------------------------------!

toto::
	@echo Start toto -----------------------------------------------------------------------------------!

##################################################################
# End of File.
##################################################################

