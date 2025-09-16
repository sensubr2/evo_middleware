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
#  Description  :  Project makefile for Fusion 2 VRM project.
##############################################################################

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

COMPONENTS_DIR:=$(NDS_ROOT)/components

##################################################################
# Identifiers as used in the name given to the verifier
# Refer to document STA16620
##################################################################

NDS_TOOLS:=$(NDS_ROOT)/tools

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

LOCAL_COMPONENTS :=


##################################################################
#
# Project-specific defines.
#
##################################################################


##################################################################
# Arguments passed to sub-make
# NOTE: Used in preference to export, since this will over-ride
# any definitions in the sub-makes.
##################################################################


##################################################################
# LABRAT
##################################################################
include ../../components/tests/labrat/src/lrt_make.mk

LOCAL_COMPONENTS += ../processes/labrat_mediastreamer_process

##################################################################
##################################################################


MAKE_ARGS+=NDS_TOOLS:="$(NDS_TOOLS)" \
	LABRAT_BUILD=true \
	ENABLE_PVR=true \
	USE_CDL=true \
	ENABLE_DISK=true \
	USING_DEVICES=true \
	MS_WARNINGS_AS_ERRORS=true \
	FS_FOS_FLAGS="DISABLE_O_DIRECT" \
	MSM_NO_IPC=true \
	MSM_NO_MFS=true

#	FS_FOS_FLAGS="DISABLE_O_DIRECT USE_XTVFS_POS_XTRUNCATE"

.PHONY: all
all: setenv $(LOCAL_COMPONENTS) epilogue

# Extend the all target as follows if you want to build secman:
#all: setenv $(LOCAL_COMPONENTS) secman

##################################################################
# Get the rule for the setenv target:
# setenv:
##################################################################
  include $(VOB_ROOT)/FUSIONOS/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk

.PHONY: $(LOCAL_COMPONENTS)
$(LOCAL_COMPONENTS):
	$(MAKE) -C $(NDS_ROOT)/components/$@ $(MAKE_ARGS)

# No need for entries for making libraries, e.g ipc, applicationengines.
# Instead use LOCAL_COMPONENTS (above) instead.

##################################################################
# Copy the config files 
##################################################################

.PHONY: epilogue

epilogue:: 
	@echo Copying files to $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	$(COMMANDS_MKDIR_EX) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	$(COMMANDS_CP) -bpuf $(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS/config/* \
	     $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config

##################################################################
# If an epilogue.mk exists for the platform, include it now.
# (epilogue target). This performs platform-specific epilogue actions.
# Currently, the platform epilogue actions defined in epilogue.mk take
# place after the project epilogue above.
##################################################################


-include $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/epilogue.mk

# The epilogue does not seem to be working in the fusion 2 build system,
# so this install rule is a workaround


##################################################################
# End of File.
##################################################################
