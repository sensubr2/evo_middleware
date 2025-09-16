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
#  Author       :  Yanor Barros
#  Type of file :  makefile
#  Description  :  harmonizer_g4 project makefile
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
$(warning : Entering metro project makefile)

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk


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

CUSTOMER_ID:=9

##################################################################
# PROJECT_PREBUILT_LIBRARIES
##################################################################
ifeq ($(CC_BUILD), true)

PROJECT_PREBUILT_LIBRARIES+= atol
endif

##################################################################
#PROJECT DEFINES
##################################################################

PROJECT_DEFINES:= XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM
PROJECT_DEFINES+= XTVSER_CONFIG_PROJECT_MOR
PROJECT_DEFINES+= XTVSER_CONFIG_PSC_ON
PROJECT_DEFINES+= XTVSER_CONFIG_XPUSH_ON
PROJECT_DEFINES+= XTVSER_CONFIG_XTV_ROADMAP_6
PROJECT_DEFINES+= TYPE_TO_STRING_ON

# add platform definition
ifeq ($(NDS_PLATFORM), p_int_x86_win_stbs)
PROJECT_DEFINES+= XTVSER_CONFIG_PLATFORM_STBS STBS
endif

# add platform definition
ifeq ($(NDS_PLATFORM), p_bcm_mipsr4k_lnux_el)
PROJECT_DEFINES+= XTVSER_CONFIG_PLATFORM_BCM7401
endif

# KTAL: Add definition for working with NO_SMART_CARD
# maybe this should be a compilation option
#PROJECT_DEFINES+= NO_SMART_CARD

#GLOBAL DEBUG DEFINITIONS TO ALL DEBUG BUILDS (LAB AND FLD)
PROJECT_DEFINE_DEBUG := DEBUG
PROJECT_DEFINE_DEBUG += PSC_DEBUG_ON
PROJECT_DEFINE_DEBUG += XDEBUG_CONFIG_ABORT_ENABLED

#check which debug/ndbg defines to use
ifeq ($(NDS_BUILD_TYPE), debug)
PROJECT_DEFINES +=$(PROJECT_DEFINE_DEBUG)
endif
##################################################################
#Deciding which kernel to use with the box
##################################################################

#-include $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/$(NDS_STB)/$(NDS_STB).mk

KERNEL_INCLUDE_DIRECTORY:=$(NDS_ROOT)/components/MuCosWrap/inc

##################################################################
# List components which are built using the normal method, 
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
##################################################################
ifeq (,$(COMPONENTS_TO_BUILD))
LOCAL_COMPONENTS+=evo_middleware/xtv/xtv/xtvser/xtvfs/XtvfsFormat/src
else
$(warning using COMPONENTS_TO_BUILD=$(COMPONENTS_TO_BUILD))
LOCAL_COMPONENTS:=$(COMPONENTS_TO_BUILD)
endif

PROJECT_INCLUDE_PATHS=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
##################################################################
# Arguments passed to sub-make
# NOTE: Used in preference to export, since this will over-ride
# any definitions in the sub-makes.
##################################################################
MAKE_ARGS:=
MAKE_ARGS+=PROJECT_PREBUILT_LIBRARIES:="$(PROJECT_PREBUILT_LIBRARIES)"
MAKE_ARGS+=PRODUCT_IDENTIFIER:="$(PRODUCT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_IDENTIFIER:="$(PROJECT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_DEFINES:="$(PROJECT_DEFINES)" 
MAKE_ARGS+=CUSTOMER_ID:="$(CUSTOMER_ID)" 
MAKE_ARGS+=NDS_DEFINES:="$(NDS_DEFINES)" 
MAKE_ARGS+=KERNEL_TYPE:="$(KERNEL_TYPE)"
MAKE_ARGS+=DRIVER_INTERFACE:="HDI_42"
MAKE_ARGS+=PROJ_NAME=mor
MAKE_ARGS+=COMPONENT_PREBUILT_OBJECTS:="$(COMPONENT_PREBUILT_OBJECTS)"
MAKE_ARGS+=KERNEL_INCLUDE_DIRECTORY:="$(KERNEL_INCLUDE_DIRECTORY)"

.PHONY: all
all: setenv $(LOCAL_COMPONENTS) 


##################################################################
# Get the rule for the setenv target:
# setenv:
##################################################################
include $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/setenv.mk

.PHONY: $(LOCAL_COMPONENTS)
$(LOCAL_COMPONENTS):
	$(MAKE) -C $(NDS_ROOT)/components/$@ $(MAKE_ARGS)

# No need for entries for making libraries, e.g ipc, applicationengines.
# Instead use LOCAL_COMPONENTS (above) instead.

