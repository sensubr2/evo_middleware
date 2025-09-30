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
#       - win32
# NDS_PROJECT:=value
#       - fusion2
# NDS_STB:=value
#       - winpc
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
# ../components/$(LOCAL_COMPONENT)
##################################################################

LOCAL_COMPONENTS:=helper_libraries/network_helper/src

#LOCAL_COMPONENTS+=helper_libraries/network_helper/inc

##################################################################
#
# Project-specific defines.
#
##################################################################

PROJECT_DEFINES:=

##################################################################
#
# NDS specific define overrides.
#
##################################################################

ifneq ($(findstring distclean, $(MAKECMDGOALS)),)
NDS_TARGET:=clean
endif

PROJECT_MAKE_ARGS = NDS_TARGET=${NDS_TARGET}
ifeq ($(NDS_TARGET), clean)
PROJECT_MAKE_ARGS+= clean
endif

##################################################################
# Include the generic makefile for fusion2
##################################################################
include $(NDS_ROOT)/projects/fusion2/makefile

.PHONY: distclean
distclean: setenv $(LOCAL_COMPONENTS)
	@rm -rf ${NDS_BUILD_ROOT}/${NDS_PLATFORM}

.PHONY: library
library: helper_libraries/network_helper/src helper_libraries/network_helper/inc
	@echo library MAKE COMPLETED

#ifneq ($(NDS_TARGET), clean)
#.-include $(VOB_ROOT)/FUSIONOS/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/postlink.mk
#endif

##################################################################
# End of File.
##################################################################
