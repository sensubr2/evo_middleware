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
#  Type of file :  makefile
#  Description  :  builder of RMF Server library
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := xmppserver_lib

# This include must be right after the component name
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/xmppserver/inc
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/notification_services/xmppserver/inc
endif
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemutil/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_control_and_diagnostics/sysinit/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/diag/inc/
#LOCAL_COMPONENTS:= darwin_system_platform_components/rnc/src/xmppserver/src/server
ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
# NOTE: set user, group and privilig couldn't run on native linux without root 
COMPONENT_CC_OPTIONS_ADD += -DNATIVE_LINUX_PLATFORM
endif

install::
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/xmppserver/src/server 				$(MAKE_ARGS)
	
##COMPONENT_SOURCE_LIBRARIES += xmppserver

include src.mk



NDS_CODE_ORIGIN=TI

#*********************************************************
# List of make config flags
#*********************************************************


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


