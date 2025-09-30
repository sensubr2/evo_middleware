#############################################################################
#  Copyright (c) 2006  : NDS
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
#
# Expected environment inputs:
# ----------------------------
# LIB  (see buildit)
#   -
# Example us usage:
# -----------------
# make NDS_PLATFORM:=win32 \
#      NDS_PROJECT:=fusion2 \
#      NDS_ROOT:=<this directory> \
#      NDS_BUILD_ROOT:=c:/build1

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

LOCAL_COMPONENTS=
LOCAL_COMPONENTS+=helper_libraries/usb_helper/src
ifneq (,$(filter HOTPLUG_SUPPORT, $(FUSION_PROFILE_DEFINES)))
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
LOCAL_COMPONENTS+=helper_libraries/usb_helper/src/libusb/
PROJECT_SHARED_LIBS+=usb
endif
endif

include $(NDS_ROOT)/projects/fusion2/makefile
