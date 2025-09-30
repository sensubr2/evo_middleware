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
#  Description  :  Project makefile for the Fusion 2 project.
##############################################################################
#
#  Modification History
#  --------------------
#
#  $Revision: 1.1 $$Author: smartienne $$Date: 2007/11/05 15:52:08 $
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

#LOCAL_COMPONENTS:=  misc_libraries/upnp/mock/ixml/src \
# 					misc_libraries/upnp/mock/upnp/src
LOCAL_COMPONENTS:=  misc_libraries/upnp/test
LOCAL_COMPONENTS+= misc_libraries/upnp/test/stubbed_tests

##################################################################
#
# Project-specific defines.
#
##################################################################

#ifeq ($(filter-out SAM_BCM_MIPS4K_LNUX_DARWIN_02, $(NDS_PLATFORM)),)
#override LOCAL_PLATFORM_TOOLSET_LIBRARIES+=-static -lpthread -lrt -lm
#else
#override LOCAL_PLATFORM_TOOLSET_LIBRARIES+=-static
#endif

ifeq ($(filter-out NDS_INTEL_X86_WIN_STBS_01 NDS_INTEL_X86_WIN_STBS_02, $(NDS_PLATFORM)),)
    PROJECT_DEFINES+= _WIN_OS
else
    ifeq "$(findstring STM_ST20_OS20,$(NDS_PLATFORM))" "STM_ST20_OS20"
        PROJECT_DEFINES+= _BSD_OS
    else
        PROJECT_DEFINES+= _LNX_OS
#        PROJECT_DEFINES+= CQ177024
    endif
endif

#PROJECT_DEFINES+=TIMERTHREAD_CODE_ORIGIN # to enable the TimerThread.c original behavior

##################################################################
# Project-specific Make args
##################################################################
PROJECT_MAKE_ARGS:= 

##################################################################
# Include the generic makefile for fusion2
##################################################################
include $(NDS_ROOT)/projects/fusion2/makefile

##################################################################
# Include the core fusion2 project functionality.
##################################################################

.PHONY: epilogue
 
epilogue::
	@echo Executing $(PROJECT_NAME) specific epilogue.
	$(COMMANDS_CP) -ru $(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs
	echo "#!/bin/sh" > $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/component_startup.sh 
	echo "iptables -F" > $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/component_startup.sh
	echo "/host/unified_startup.sh \$$*" >> $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/component_startup.sh
	chmod a+x $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/component_startup.sh
 
##################################################################
# End of File.
##################################################################
