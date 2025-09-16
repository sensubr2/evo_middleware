##############################################################################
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
#  Type of file :  project makefile
#  Description  :  makefile for dummy_ms_test test application
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version
#
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                                 Description
#  ----                                 -----------
#  LOCAL_COMPONENTS                     Relative path to the makefile from the
#										directory named components; The build
#										system will look for the test_mfs
#										makefile in $(NDS_ROOT)/components/
#										$(LOCAL_COMPONENTS)
#
#  PROJECT_PREBUILT_LIBRARIES			List of pre-built libraries available
#										in this project; Specifying 
#										PROJECT_PREBUILT_LIBRARIES alone does
#										not mean that a prebuilt library will
#										be used in the build; To use this
#										prebuilt library, a component makefile
#										will also need to explicitly list it
#										in COMPONENT_SOURCE_LIBRARIES
#
#  PROJECT_DEFINES						Definitions passed to everything in
#										the build for that project
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_ROOT                             Root directory
#  
#  NDS_PLATFORM                         Platform name
#
#  Expected command line inputs
#  ----------------------------
#  NDS_ROOT:=value
#    - The current directory
#  NDS_BUILD_ROOT:=value
#    - Your choice, example c:/build1
#  NDS_PLATFORM:=value
#	 - win32
#  NDS_PROJECT:=value
# 	- fusion2
#  NDS_STB:=value
#  	- winpc
#
#  Expected environment inputs
#  ---------------------------
#  LIB  (see buildit)
#    -
#  Example us usage
#  ----------------
#  make NDS_PLATFORM:=win32 \
#       NDS_PROJECT:=fusion2 \
#       NDS_STB:=winpc \
#       NDS_ROOT:=<this directory> \
#       NDS_BUILD_ROOT:=c:/build1
#
##############################################################################

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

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
#Test Components
LOCAL_COMPONENTS+=media_services/msm/test/mediastreamer/dummy_ms_test/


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
#$(warning WARNING: MAKE_ARGS=$(MAKE_ARGS))


.PHONY: all
all: setenv $(LOCAL_COMPONENTS)

# Extend the all target as follows if you want to build secman:
#all: setenv $(LOCAL_COMPONENTS) secman

##################################################################
# Get the rule for the setenv target:
# setenv:
##################################################################
include $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk


.PHONY: $(LOCAL_COMPONENTS)
$(LOCAL_COMPONENTS):
	$(MAKE) -C $(NDS_ROOT)/components/$@ $(MAKE_ARGS)


##################################################################
# End of File.
##################################################################
