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
#  Description  :  Project makefile for Sky plus Pull Vod.
##############################################################################

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
# Identifiers as used in the name given to the verifier
# Refer to document STA16620
##################################################################

ifeq "$(NDS_BUILD_ROOT)" ""
$(warning TBD: NDS_BUILD_ROOT required)
endif

ifeq "$(NDS_PLATFORM)" ""
$(warning TBD: NDS_PLATFORM required)
endif

ifeq "$(NDS_STB)" ""
$(warning TBD: NDS_STB required)
endif

ifeq "$(NDS_PROJECT)" ""
$(warning TBD: NDS_PROJECT required)
endif


NDS_TOOLS:=$(NDS_ROOT)/tools

##################################################################
# PROJECT_PREBUILT_LIBRARIES
##################################################################

PROJECT_PREBUILT_LIBRARIES:=

##################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../xtvser/$(LOCAL_COMPONENT)
##################################################################




##################################################################
#
# Project-specific defines.
#
##################################################################

PROJECT_DEFINES:=

##################################################################
# Arguments passed to sub-make
# NOTE: Used in preference to export, since this will over-ride
# any definitions in the sub-makes.
##################################################################
MAKE_ARGS:=
MAKE_ARGS+=NDS_TRANSPORT_MODE="$(NDS_TRANSPORT_MODE)"
MAKE_ARGS+=PROJECT_PREBUILT_LIBRARIES:="$(PROJECT_PREBUILT_LIBRARIES)"
MAKE_ARGS+=PRODUCT_IDENTIFIER:="$(PRODUCT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_IDENTIFIER:="$(PROJECT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_DEFINES:="$(PROJECT_DEFINES)"
MAKE_ARGS+=NDS_TOOLS:="$(NDS_TOOLS)"
MAKE_ARGS+=NDS_PROJECT=orchid
MAKE_ARGS+=INCLUDE_OPENTV=TRUE

##################################################################
# LABRAT
##################################################################

include $(NDS_ROOT)/$(NDS_PLATFORM)/$(NDS)/xtvser/tests/labrat/src/lrt_make.mk
LOCAL_COMPONENTS += rcm/test/labrat/test_processes/control_process
LOCAL_COMPONENTS := $(LOCAL_COMPONENTS:%=$(NDS_PLATFORM)/$(NDS)/xtvser/%)

##################################################################
##################################################################

#$(warning WARNING: MAKE_ARGS=$(MAKE_ARGS))

.PHONY: all
all: setenv $(LOCAL_COMPONENTS)

# Extend the all target as follows if you want to build secman:
#all: setenv $(LOCAL_COMPONENTS) 
##################################################################
# Get the rule for the setenv target:
# setenv:
##################################################################
include $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/$(NDS_HOST)/setenv.mk

.PHONY: $(LOCAL_COMPONENTS)
$(LOCAL_COMPONENTS):
	$(MAKE) -C $(NDS_ROOT)/$@ $(MAKE_ARGS)

# securitymanager has a special target because it requires additional parameters.

.PHONY:

# No need for entries for making libraries, e.g ipc, applicationengines.
# Instead use LOCAL_COMPONENTS (above) instead.

-include $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/epilogue.mk

##################################################################
# End of File.
##################################################################
