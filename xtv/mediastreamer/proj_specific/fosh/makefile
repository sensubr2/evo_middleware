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
#  Description  :  Script to compile information_services HTTP library component C 
#                  sources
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

COMPONENTS_DIR:=$(NDS_ROOT)/components

#fosh defaults
USING_DEVICES=true
ENABLE_DISK=true
ENABLE_FT=false
ENABLE_PVR=true
MDI_INTERFACE=legacy
ENABLE_NETWORK_CLIENT=false
ENABLE_NETWORK_SERVER=false
MS_PORT=posix_only
MS_PROJECT=fosh
NET_LAYER=udp
NET_STACK=linux
HIGH_API=xtt432
MIDDLEWARE=fosh
CDI_PROXY=icdip
MS_MEM_ALLOC=os_malloc
MS_PORT_CONFIG_MGR=ms
MS_PORT_CONFIG_TO_MEM=false
# for fosh, MS is polling directly on the video decoder
MS_POLLING_VIDEO_DECODER=true

#ifndef MS_DEBUG_LEVEL
#MS_DEBUG_LEVEL=normal
#endif

#
# include the generic mediastreamer makefile
#
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

COMPONENT_NAME:=mediastreamer

#*********************************************************
# Compiler defines for this component
#*********************************************************

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

COMPONENT_CC_DEFINES+= \
	XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE2 \
	CONFIG_FILE=\"/NDS/config/MS.CFG\"  \
	X_NDS_OS_SUPPORT_DESTORY_SEM=1 \
        POSIX_AND_CDI 

ifeq ($(findstring stbs, $(NDS_PLATFORM)), stbs)
    COMPONENT_CC_DEFINES+= STBS_PROBLEMS
    COMPONENT_CC_DEFINES+= STBS_RECVMSG_PROBLEMS
endif

ifeq ($(findstring STBS, $(NDS_PLATFORM)), STBS)
    COMPONENT_CC_DEFINES += STBS
    COMPONENT_CC_DEFINES += STBS_PROBLEMS
    COMPONENT_CC_DEFINES += "PAGESIZE=sysconf(_SC_PAGE_SIZE)"
    COMPONENT_C_FILES+= stubs.c
endif

ifeq ($(BCM_DRIVERS_VER), M_nolongLong)
    COMPONENT_CC_DEFINES+=UseLongInsteadOfLongLong
endif

# add the symbols for each platforom. It has to be removed in the future since UINT16_MAX and UINT32_MAX should be in posix subset for each platform
COMPONENT_CC_DEFINES+= MISSING_UINT16_MAX_IN_SUBSET
COMPONENT_CC_DEFINES+= MISSING_UINT32_MAX_IN_SUBSET


# ifeq ($(DUMMY_BUILD_OPTION), YES)
# COMPONENT_CC_DEFINES+= DUMMY_BUILD_OPTION
# endif

MSCONFIG_DIR:= $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= ./inc
COMPONENT_INCLUDE_PATHS+= ../inc
COMPONENT_INCLUDE_PATHS+= ../../inc


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************


# The epilogue does not seem to be working in the fusion 2 build system,
# so this install rule is a workaround
install: all
	echo "copying MS.CFG to config dir"
	mkdir -p $(MSCONFIG_DIR)
	cp -f MS.CFG $(MSCONFIG_DIR)/.

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
