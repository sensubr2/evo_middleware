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
#  Description  : 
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

#ip_vod defaults
USING_DEVICES=true
ENABLE_NETWORK_CLIENT=true
ENABLE_DISK=false
ENABLE_PVR=false
ENABLE_NETWORK_SERVER=false
MDI_INTERFACE=legacy
MS_PORT=xnds_posix
MS_PROJECT=mor
NET_LAYER=rtp
NET_STACK=cdi
IPDG=real
HIGH_API=xtt432
MIDDLEWARE=core
CDI_PROXY=icdip
MS_MEM_ALLOC=os_malloc
# until shim and cdi proxy deliver versions that
# we can use the cdi proxy to get events, (if we are
# not using timeouts) we will get the events by polling
# on directly on the video decoder
MS_POLLING_VIDEO_DECODER=true
BCM_DRIVERS_VER=M4.5
MS_PORT_CONFIG_MGR=ms
MS_PORT_CONFIG_TO_MEM=false

# FT (=file transfer = PDL) is an optional feature in MOR
ifeq ($(XTVSER_FEATURE), PDL) 
  ENABLE_FT=true
endif

#if not defined, by defualt FT is not enabled
ifndef ENABLE_FT
    ENABLE_FT=false
endif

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
# import the defines and includes from mediastreamer src.mk variables to
#	fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

# in mor platform X_NDS_OS_SUPPORT_DESTORY_SEM is not defined as not supported
#in ucos porting layer
COMPONENT_CC_DEFINES+= \
	CONFIG_FILE=\"/NDS/config/MS.CFG\"  \
	POSIX_AND_CDI \
	VIDEO_DECODER_GET_CAPS_PROBLEM 

# stbs patches
ifeq ($(findstring STBS, $(NDS_PLATFORM)), STBS)
COMPONENT_CC_DEFINES+= \
	STBS_PROBLEMS \
	STBS_RECVMSG_PROBLEMS
endif

# new xdebug definitions
ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#COMPONENT_SOURCE_LIBRARIES:=sim_toolbox_src 

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS+=./inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
#Temp fix. Given hardcoded path. Needs to be resolved by C & M team.
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi2cdi_shim/inc
#Temp addition - both hdi4/inc and hdi4/INC, so that we're compatible 
#with both. When hdi/inc is dead, it can be removed.
#BTW, not sure why this was necessary, as cygwin didn't complain.
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cdi_proxy)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
#COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/platforms/$(NDS_PLATFORM)/inc
ifeq ($(ENABLE_FT), true)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_xtvser)/ctm_ft/ctm/Externals/include
endif

# COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
# COMPONENT_SOURCE_LIBRARIES+=xi64
# COMPONENT_SOURCE_LIBRARIES+=xosglue

# The epilogue does not seem to be working in the fusion 2 build system, 
# so this install rule is a workaround
install: all
	echo "copying MS.CFG to config dir"
	mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	cp -f $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_xtvser)/mediastreamer/MS.CFG $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

# Make warning as errors if MS_WARNINGS_AS_ERRORS was defined
ifeq ($(MS_WARNINGS_AS_ERRORS), true)
ifeq ($(LOCAL_PLATFORM_CC), cl)
LOCAL_PLATFORM_CC_FLAGS := /WX $(LOCAL_PLATFORM_CC_FLAGS)
endif
ifeq ($(findstring gcc, $(LOCAL_PLATFORM_CC)), gcc)
#LOCAL_PLATFORM_CC_FLAGS := -Werror $(LOCAL_PLATFORM_CC_FLAGS)
$(warning "Removing the -wshadow flag since this caused us not to \
	compile with systemring.h when compiling with warnings as error")
LOCAL_PLATFORM_CC_FLAGS := -Werror $(filter-out -Wshadow, $(LOCAL_PLATFORM_CC_FLAGS))
endif
endif


###################
# End of makefile #
###################
