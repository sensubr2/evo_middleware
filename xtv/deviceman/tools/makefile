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
#  Author       :  
#  Type of file :  makefile
#  Description  :  MOR xdevman_format 
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  CUSTOMER_ID                          Used as part of CASM - but might be used
#                                       by other components in the future.
#  PROJECT_PREBUILT_LIBRARIES           A list of pre-built libraries used by the
#                                       project. This also currently includes
#                                       component pre-built files, to be changed
#                                       in the future.
#  LOCAL_COMPONENTS                     A list of components to be built for this
#                                       project.
#  MAKE_ARGS                            Aruguemts past to every component makefile
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_ROOT                             Root of cygwin drive
#  NDS_HOST                             Which system the makefiles are being run on
#  PLATFORM_IDENTIFIER                  What chipset is being compiled
#  KERNEL_TYPE                          Type of kernel for box, defined by the
#                                       mk file in the project folder
#  COMPONENTS_TO_BUILD                  Overide on the command line to build only
#                                       stated components
#  NDS_DEFINES                          An extra defines on the command line passed in
#
##############################################################################
$(warning : Entering mor xdevman_format project makefile)

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
# Set Build's default values
##################################################################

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
#PROJECT DEFINES
##################################################################

PROJECT_DEFINES:= XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM
PROJECT_DEFINES+= XTVSER_CONFIG_PROJECT_MOR
PROJECT_DEFINES+= XTVSER_CONFIG_XTV_ROADMAP_6
PROJECT_DEFINES+= TYPE_TO_STRING_ON
PROJECT_DEFINES+= DISABLE_O_DIRECT
PROJECT_DEFINES+= USE_XTVFS_POS_XTRUNCATE
ifeq ($(ENABLE_LP64_SUPPORT), used)
PROJECT_DEFINES+= ENABLE_LP64_SUPPORT
endif

# add platform definition
ifeq ($(MOR_LINUX_7401), TRUE)
PROJECT_DEFINES+= XTVSER_CONFIG_PLATFORM_BCM7401
endif

# add platform definition
ifeq ($(NDS_PLATFORM), dncu)
PROJECT_DEFINES+= XTVSER_CONFIG_PLATFORM_UEC1
endif

#GLOBAL DEBUG DEFINITIONS TO ALL DEBUG BUILDS (LAB AND FLD)
PROJECT_DEFINE_DEBUG := DEBUG

ifeq ($(findstring debug, $(NDS_BUILD_TYPE)), debug)
 PROJECT_DEFINES +=$(PROJECT_DEFINE_DEBUG)
endif

##################################################################
#Deciding which kernel to use with the box
##################################################################

KERNEL_INCLUDE_DIRECTORY:=$(NDS_ROOT)/components/MuCosWrap/inc

##################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
##################################################################
# set default tool to be format
ifeq (,$(COMPONENTS_TO_BUILD))
LOCAL_COMPONENTS+=$(XTV_PATH)/xtvser/deviceman/tools/src
$(warning using default COMPONENTS_TO_BUILD=$(COMPONENTS_TO_BUILD))
else
$(warning using COMPONENTS_TO_BUILD=$(COMPONENTS_TO_BUILD))
LOCAL_COMPONENTS:=$(COMPONENTS_TO_BUILD)
endif
##################################################################
# Arguments passed to sub-make
# NOTE: Used in preference to export, since this will over-ride
# any definitions in the sub-makes.
##################################################################
PROJ_NAME=mor
MAKE_ARGS:=
MAKE_ARGS+=PROJECT_PREBUILT_LIBRARIES:="$(PROJECT_PREBUILT_LIBRARIES)"
MAKE_ARGS+=PRODUCT_IDENTIFIER:="$(PRODUCT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_IDENTIFIER:="$(PROJECT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_DEFINES:="$(PROJECT_DEFINES)"
MAKE_ARGS+=CUSTOMER_ID:="$(CUSTOMER_ID)"
MAKE_ARGS+=NDS_DEFINES:="$(NDS_DEFINES)"
MAKE_ARGS+=KERNEL_TYPE:="$(KERNEL_TYPE)"
MAKE_ARGS+=DRIVER_INTERFACE:="HDI_42"
MAKE_ARGS+=PROJ_NAME="$(PROJ_NAME)"
MAKE_ARGS+=COMPONENT_PREBUILT_OBJECTS:="$(COMPONENT_PREBUILT_OBJECTS)"
MAKE_ARGS+=KERNEL_INCLUDE_DIRECTORY:="$(KERNEL_INCLUDE_DIRECTORY)"
ifeq ($(NDS_PLATFORM), dncu)
MAKE_ARGS+=XHDDLOWTESTABORTASYNCH_STUB=YES
MAKE_ARGS+=XHDDLOWTESTEXECUTEONDISK_STUB=YES
MAKE_ARGS+=XHDDLOWTESTABORT_STUB=YES
MAKE_ARGS+=XHDDLOWTESTGETINFO_STUB=YES
endif
.PHONY: all
all: setenv TestTools $(LOCAL_COMPONENTS) copy_drivers


##################################################################
# Get the rule for the setenv target:
# setenv:
##################################################################
include $(VOB_ROOT)/$(MOR_DRIVER_VOB)//BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk

.PHONY: $(LOCAL_COMPONENTS)
$(LOCAL_COMPONENTS):
	$(MAKE) -C $@ $(MAKE_ARGS)

copy_drivers:
ifeq ($(DRIVERS_API), cdi)
	@echo +++ Copy the correct drivers version
	$(COMMANDS_MKDIR) $(NDS_BUILD_ROOT)/fs/NDS/drivers/$(NDS_PLATFORM)
	-$(COMMANDS_CPDIR) $(VOB_ROOT)/$(MOR_DRIVER_VOB)_OUTPUT_DEL/KERN_$(NDS_PLATFORM)/* $(NDS_BUILD_ROOT)/fs/NDS/drivers/$(NDS_PLATFORM)
endif

.PHONY: TestTools
GEN_PATH:=$(NDS_ROOT)/components/$(XTV_PATH)/xtvser/test_tools/xrpc/xrpcgen
ifdef TestTools
TestTools:$(GEN_PATH)
	@echo +++ Generation for xapp
ifeq ($(gen), yes)
	$(GEN_PATH)/Generate_RPC_Projects.cmd $(GEN_PATH) $(PROJ_NAME)
endif
	
else
TestTools:
	@echo +++ Building Regular xtvser components
endif
.PHONY: 	
		
# No need for entries for making libraries, e.g ipc, applicationengines.
# Instead use LOCAL_COMPONENTS (above) instead.

