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

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
# Identifiers as used in the name given to the verifier
# Refer to document STA16620
##################################################################

##################################################################
# PROJECT_PREBUILT_LIBRARIES
##################################################################

PROJECT_PREBUILT_LIBRARIES:=

PROJECT_PREBUILT_LIBRARIES+=verifier


##################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
##################################################################
#Test Components
LOCAL_COMPONENTS+=media_services/msm/mediastreamer_internal/tests/test_chain/


#temp libraries

##################################################################
#
# Project-specific defines.
#
##################################################################

# PROJECT_DEFINES:=TEMP_EXTERNAL_TYPES_NEEDED
# PROJECT_DEFINES+=TEMP_TIME_STUFF

##################################################################
#
# NDS specific define overrides.
#
##################################################################

# override NDS_DEFINES:=TEMP_TIME_STUFF

##################################################################
# Arguments passed to sub-make
# NOTE: Used in preference to export, since this will over-ride
# any definitions in the sub-makes.
##################################################################

ifeq ($(NDS_BUILD_TYPE),release)
PROJECT_DEFINES +=__DIAG_RELEASE
else
PROJECT_DEFINES +=__DIAG_DEBUG
endif

MAKE_ARGS:=
MAKE_ARGS+=NDS_TRANSPORT_MODE="$(NDS_TRANSPORT_MODE)"
MAKE_ARGS+=PROJECT_PREBUILT_LIBRARIES:="$(PROJECT_PREBUILT_LIBRARIES)"
MAKE_ARGS+=PRODUCT_IDENTIFIER:="$(PRODUCT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_IDENTIFIER:="$(PROJECT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_DEFINES:="$(PROJECT_DEFINES)"
MAKE_ARGS+=NDS_DEFINES:="$(NDS_DEFINES)"
MAKE_ARGS+=MS_WARNINGS_AS_ERRORS=true
#$(warning WARNING: MAKE_ARGS=$(MAKE_ARGS))


.PHONY: all
all: setenv $(LOCAL_COMPONENTS) epilogue

# Extend the all target as follows if you want to build secman:
#all: setenv $(LOCAL_COMPONENTS) secman

##################################################################
# Get the rule for the setenv target:
# setenv:
##################################################################
ifneq (,$(wildcard $(VOB_ROOT)/FUSIONOS/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk))
  include $(VOB_ROOT)/FUSIONOS/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk
else
  include $(NDS_TOOLS_ROOT)/platforms/$(NDS_PLATFORM)/setenv.mk
endif

.PHONY: $(LOCAL_COMPONENTS)
$(LOCAL_COMPONENTS):
	$(MAKE) -C $(NDS_ROOT)/components/$@ $(MAKE_ARGS)




##################################################################
# Copy the config files 
##################################################################

.PHONY: epilogue

epilogue:: 
	@echo Copying files to $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	$(COMMANDS_MKDIR_EX) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	$(COMMANDS_CP) -bpu $(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS/config/* \
	     $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config

ifdef NFS_BUILD_DIR
epilogue::
	@echo copying NDS dir to NFS build dir
	cp -rf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS $(NFS_BUILD_DIR)/. 
else
$(error Could not copy $(COMPONENT_NAME) to the NFS build dir. To do so, please define NFS_BUILD_DIR)
endif #NFS_BUILD_DIR


##################################################################
# End of File.
##################################################################
