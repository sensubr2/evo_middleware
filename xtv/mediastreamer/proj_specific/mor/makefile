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
SIMULATOR_MAKEFILE_INCLUDE_PATHS:=simulators
SIMULATOR_SRC_INCLUDE_PATHS:=../simulators


SYSTEM_TYPE=mor_cdi
#MOR defaults
MS_PROJECT=mor
HIGH_API=xtt432
ENABLE_DISK=true
ENABLE_NETWORK_CLIENT=false
ENABLE_NETWORK_SERVER=false
MS_PORT_CONFIG_MGR=ms
MS_PORT_VFS=stub
#In MOR STBs, there's no systemstring header availabable so we don't include it in ms_types.h except in the transcoding project.
MS_CONFIG_NO_SYSTEM_STRING=true

ifeq ($(findstring XTVSER_CONFIG_CPU_BIG_ENDIAN, $(PROJECT_DEFINES)), XTVSER_CONFIG_CPU_BIG_ENDIAN)
$(warning "big endianess")
MS_ENDIANESS=big
else
ifeq ($(findstring XTVSER_CONFIG_CPU_LITTLE_ENDIAN, $(PROJECT_DEFINES)), XTVSER_CONFIG_CPU_LITTLE_ENDIAN)
$(warning "little endianess")
MS_ENDIANESS=little
else
$(error "no endianess defined...")
endif
endif

ifeq ($(findstring XTVSER_SUPPORT_LONG_URL, $(PROJECT_DEFINES)), XTVSER_SUPPORT_LONG_URL)
MS_ENABLE_LONG_URL=true
endif

#for now in MOR we have only project with NDS CA
ENABLE_SECONDARY_SCRAMBLING=false
ifeq ($(findstring XTVSER_MS_SMOOTH_STREAMING, $(PROJECT_DEFINES)), XTVSER_MS_SMOOTH_STREAMING)
MS_ENABLE_SMOOTH_STREAMING = true
MS_ENABLE_ABR=true
ENABLE_SMOOTH_STREAMING=true
DRM_MS_PLAYREADY=true
endif

ifeq ($(findstring XTVSER_HLS_CLEAR, $(PROJECT_DEFINES)), XTVSER_HLS_CLEAR)
MS_ENABLE_HLS_CLEAR=true
MS_ENABLE_ABR=true
endif

ifeq ($(MS_ENABLE_ABR), true)
ENABLE_EVOLUTIOIN_ABR=true

ifeq ($(findstring ABR_HTTP_CLIENT_SYNC_SUPPORT, $(PROJECT_DEFINES)), ABR_HTTP_CLIENT_SYNC_SUPPORT)
MS_ENABLE_ABR_SYNC_DOWNLOAD=true
else
#make ASYNC to be default
MS_ENABLE_ABR_ASYNC_DOWNLOAD=true
ifneq ($(findstring ABR_DRM_USING_KEYID_SUPPORT, $(PROJECT_DEFINES)), ABR_DRM_USING_KEYID_SUPPORT)
#No KeyID Support Used
MS_ENABLE_ABR_INTERNAL_DRM_HANDLING=true
endif
endif


ifeq ($(findstring ABR_USE_STREAM_FLAGS, $(PROJECT_DEFINES)), ABR_USE_STREAM_FLAGS)
MS_ENABLE_ABR_USE_STREAM_FLAGS=true
endif

ifeq ($(findstring FEATURE_LOCAL_HLS, $(PROJECT_DEFINES)), FEATURE_LOCAL_HLS)
MS_ENABLE_LOCAL_NET_LAYER=true
endif
endif


# Per Drivers Platform Defines
ifeq ($(DRIVERS_API), cdi)
# CDI Platform defaults
USING_DEVICES=true
ENABLE_PVR=true
MDI_INTERFACE=legacy
MS_PORT=xnds_posix
NET_LAYER=rtp
NET_STACK=cdi
IPDG=real
MIDDLEWARE=core
ifeq ($(WRITE_TO_DECODERS), false)
	CDI_PROXY=stub
else
	CDI_PROXY=icdip
endif
MS_MEM_ALLOC=os_malloc
# until shim and cdi proxy deliver versions that
# we can use the cdi proxy to get events, (if we are
# not using timeouts) we will get the events by polling
# on directly on the video decoder
MS_POLLING_VIDEO_DECODER=false
MS_PORT_CONFIG_TO_MEM=false
#ISSUE 10 support means BRCM M6 drivers. Default is ON.
ifndef CDI_ISSUE_10_SUPPORT
    CDI_ISSUE_10_SUPPORT=true
endif

# FT (=file transfer = PDL) is an optional feature in MOR
ifeq ($(XTVSER_FEATURE), PDL)
	ENABLE_FT=true
	ENABLE_PULL_PACER=true
endif

#if not defined, by defualt FT is not enabled
ifndef ENABLE_FT
    ENABLE_FT=false
endif

#if not defined, by defualt pull pacer is not enabled
ifndef ENABLE_PULL_PACER
	ENABLE_PULL_PACER=false
endif


ifeq ($(BDL),on)
ENABLE_BDL=true
endif

ifeq ($(DYNAMIC), on)
ENABLE_DYNAMIC=true
# on Evolution, there is no dynamic implementation
# in the system level - must use simulator
ENABLE_ESP_STUB=true
endif # DYNAMIC

# Dumping on CDI error caused STB stuck, so we disable it (CQ1755866)
ifeq ($(findstring debug, $(NDS_BUILD_TYPE)), debug)
  MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR=false
endif

else #Non-CDI Platform

#Non-CDI Platform defaults (HDI and HPK, for PDL only)
USING_DEVICES=false
ENABLE_FT=true
ENABLE_PVR=false
MS_PORT=xnds_nonposix
MS_MEM_ALLOC=static
MS_PORT_CONFIG_TO_MEM=true
ENABLE_PULL_PACER=true
endif #CDI / non-CDI

#Zapper compilation
ifeq ($(BOX_TYPE), zapper)
override ENABLE_NETWORK_CLIENT:=false
override ENABLE_PVR:=false
override ENABLE_DISK:=false
override ENABLE_FT:=false
override ENABLE_PULL_PACER:=false
MS_ENABLE_STREAM_FROM_NETWORK=false
MS_ENABLE_UDP_CLIENT=true
MS_ENDIANESS=little
ifeq ($(NDS_BUILD_TYPE), debug)
MS_DEBUG_TO_PRINTF=true
MS_PRINTF_ENABLED=true
endif
endif

#Zapper compilation in ms test env
ifeq ($(STB_TYPE), zapper)
override ENABLE_NETWORK_CLIENT:=false
override ENABLE_PVR:=false
override ENABLE_DISK:=false
override ENABLE_FT:=false
override ENABLE_PULL_PACER:=false
MS_ENABLE_STREAM_FROM_NETWORK=false
MS_ENABLE_UDP_CLIENT=true
MS_ENDIANESS=little
ifeq ($(NDS_BUILD_TYPE), debug)
MS_DEBUG_TO_PRINTF=true
MS_PRINTF_ENABLED=true
endif
endif

ifeq ($(FEATURE_IP_MEMORY_FRONTEND), used)
MS_ENABLE_UDP_CLIENT=true
endif

MS_ENABLE_DRM=false#                    # Any DRM profile (NAGRA or VIDEOGUARD)
MS_ENABLE_DRM_WITH_GPDMA=false#         # NAGRA DRM profile with GPDMA (UPC)
MS_ENABLE_DRM_WITH_CRYPTO_DMA=false#    # Any DRM profile without GPDMA (COGECO,VOO)

ifeq ($(MS_ENABLE_OTT_DRM), true)
MS_ENABLE_DRM=true
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
endif

ifeq ($(findstring XTVSER_HLS_CLEARKEY_DRM, $(PROJECT_DEFINES)), XTVSER_HLS_CLEARKEY_DRM)
MS_ENABLE_DRM=true
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
MS_ENABLE_ABR_CLEARKEY_DRM=true
endif

ifeq ($(findstring XTVSER_FEATURE_STREAMING_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_STREAMING_SUPPORT)
MS_ENABLE_TRANSCODING=true
MS_ENABLE_STREAM_TO_NETWORK=true
ENABLE_EVOLUTION_TRANSCODING=true
MS_WORKAROUND_FOR_IMS682764=true # workaround to keep releasing chunk from TOB so muxer will "stop" correctly
ifeq ($(MS_CONFIG_NO_DRM_IN_BUILD),true)
$(warning "Transcoding is ON but DRM is OFF. Not compiling DRM")
else
MS_ENABLE_DRM=true
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
endif
endif

ifeq ($(findstring XTVSER_FEATURE_MEDIA_GATEWAY_SERVER, $(PROJECT_DEFINES)), XTVSER_FEATURE_MEDIA_GATEWAY_SERVER)
MS_ENABLE_STREAM_TO_NETWORK=true
MS_ENABLE_SESSION=true
MS_ENABLE_MEDIA_GATEWAY_SERVER=true
ifeq ($(findstring FEATURE_REMUX_SHARING, $(PROJECT_DEFINES)), FEATURE_REMUX_SHARING)
MS_ENABLE_MDI_RECORD_SYNC=true
MS_ENABLE_REMUX_SHARING=true
endif
SOCKET_BUFFER_PRINTOUTS=true
ifeq ($(MS_CONFIG_NO_DRM_IN_BUILD),true)
$(warning "Stream to network is ON but DRM is OFF. Not compiling DRM")
else
MS_ENABLE_DRM=true
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
endif
endif
ifeq ($(findstring XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT, $(PROJECT_DEFINES)), XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT)
MS_ENABLE_STREAM_FROM_NETWORK=true
ifeq ($(MS_CONFIG_NO_DRM_IN_BUILD),true)
$(warning "Stream from network is ON but DRM is OFF. Not compiling DRM")
else
MS_ENABLE_DRM=true
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
MS_HACK_FOR_NEWCO7358_CMD_BUG_IN_DRIVER=true
endif
endif

ifeq ($(MS_ENABLE_STREAM_TO_NETWORK),true)
MS_CONFIG_NO_SYSTEM_STRING=false
endif

ifeq ($(findstring XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING, $(PROJECT_DEFINES)), XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING)
MS_ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD=true
endif

ifeq ($(findstring XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT)
MS_ENABLE_LIVE_STREAMING_PASSTHROUGH_CD=true
endif

#This feature is needed when driver won't invoke msync system call to flush shared buffer for DMA operation
#Issue seen for MGW and IP client setup
#1. Macroblock shown for live and playback in IP client (i.e vertical device)
ifeq ($(findstring XTVSER_FEATURE_MSYNC_DISABLED_DRIVER_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_MSYNC_DISABLED_DRIVER_SUPPORT)
MS_ENABLE_MSYNC_DISABLED_DRIVER_SUPPORT=true
endif

ifeq ($(findstring XTVSER_FEATURE_PVR_WITH_DRM, $(PROJECT_DEFINES)), XTVSER_FEATURE_PVR_WITH_DRM)
MS_ENABLE_DRM=true
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
MS_ENABLE_EVOLUTION_DRM_RECORD_PB=true
#Needs to remove once we get stable Driver for 7424
ifeq ($(findstring WORKAROUND_FOR_TRANSCODING_RELATED_DRIVER_BUGS, $(PROJECT_DEFINES)), WORKAROUND_FOR_TRANSCODING_RELATED_DRIVER_BUGS)
MS_ENABLE_WORKAROUND_FOR_TRANSCODING_RELATED_DRIVER_BUGS = true
endif
#MS_ENABLE_SESSION=true
endif

ifeq ($(findstring XTVSER_FEATURE_SIDELOADING_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_SIDELOADING_SUPPORT)
MS_ENABLE_SIDELOADING=true
MS_ENABLE_TRANSFER_TO_NET=true
MS_ENABLE_STREAM_TO_NETWORK=true
MS_ENABLE_TRANSCODING=true
ENABLE_EVOLUTION_TRANSCODING=true
ENABLE_PULL_PACER=true
MS_WORKAROUND_FOR_IMS682764=true # workaround to keep releasing chunk from TOB so muxer will "stop" correctly
ifeq ($(MS_CONFIG_NO_DRM_IN_BUILD),true)
$(warning "Transcoding is ON but DRM is OFF. Not compiling DRM")
else
MS_ENABLE_DRM=true
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
endif
endif

ifeq ($(findstring ENABLE_MPEG_DASH, $(PROJECT_DEFINES)), ENABLE_MPEG_DASH)
FEATURE_MS_ENABLE_MPEG_DASH=true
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
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENT_NAME:=mediastreamer

#*********************************************************
# Compiler defines for this component
#*********************************************************

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

# Per drivers defines
ifeq ($(DRIVERS_API), cdi)
COMPONENT_CC_DEFINES+= \
	VIDEO_DECODER_GET_CAPS_PROBLEM \
        POSIX_AND_CDI
else
ifeq ($(DRIVERS_API), hpk)
# Need to know if the drivers API is HPK, in order to use
# OpenTV specific syatem calls (o_printf, o_malloc, etc.)
COMPONENT_CC_DEFINES+=DRIVERS_API_HPK
endif
endif

#stbs patches
ifeq ($(findstring STBS, $(NDS_PLATFORM)), STBS)
COMPONENT_CC_DEFINES+=STBS_PROBLEMS
COMPONENT_CC_DEFINES+=STBS_RECVMSG_PROBLEMS
endif

#new xdebug definitions
ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif

# Expected to get Fatal, MIL, and Error logs with release_dbg build type
#Currently release_dbg supported for xtv components which need adding XDEBUG_REL_DBG_COMPILE_LEVEL in CC defines
#This can be extended later for compiler switch to support all components
ifeq ($(NDS_BUILD_TYPE), release_dbg)
  COMPONENT_CC_DEFINES += XDEBUG_REL_DBG_COMPILE_LEVEL
endif

ifeq ($(USER_CONTENT_AVCU_STUB_HACK), true)
  COMPONENT_CC_DEFINES +=USER_CONTENT_AVCU_STUB_HACK
endif

ifeq ($(MS_ENABLE_RECVMMSG_FOR_FAST_UDP), true)
  COMPONENT_CC_DEFINES += MS_ENABLE_RECVMMSG_FOR_FAST_UDP
endif

ifeq ($(FDT), on)
 COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif

ifeq ($(MS_HACK_FOR_NEWCO7358_CMD_BUG_IN_DRIVER), true)
 COMPONENT_CC_DEFINES += HACK_FOR_NEWCO7358_CMD_BUG_IN_DRIVER
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************


#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS+=./inc
#The links to systemstring and systemlang needed for the unit testing builds alone. In the full stack builds, there's a symlink from xtv/include to vobs/MH_MW_SERVICES/CMCF_EVOLUTION/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../../../CMS_SYSTEM_INFRASTRUCTURE/SYSTEMSTRING/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../../../CMS_SYSTEM_INFRASTRUCTURE/SYSTEMLANG/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)


ifeq ($(MS_ENABLE_HLS_CLEAR), true)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
endif

ifeq ($(MS_ENABLE_ABR), true)
ifeq ($(MS_ENABLE_ABR_SYNC_DOWNLOAD), true)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr_legacy)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr)
endif
endif


ifeq ($(MS_ENABLE_DTT), true)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
ifeq ($(ENABLE_MS_DTT_TEST), true)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)/nds
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/simulators/dtt_sim/inc/
endif
endif

ifeq ($(USING_DEVICES), true)
#CDI devices includes
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cdi/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
#Temp fix. Given hardcoded path. Needs to be resolved by C & M team.
ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif

#Temp addition - both hdi4/inc and hdi4/INC, so that we're compatible
#with both. When hdi/inc is dead, it can be removed.
#BTW, not sure why this was necessary, as cygwin didn't complain.
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cdi_proxy)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cdi_proxy)
#COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/platforms/$(NDS_PLATFORM)/inc
endif # USING_DEVICES

ifeq ($(findstring XTVSER_IP_SECURE_SOCKETS, $(PROJECT_DEFINES)), XTVSER_IP_SECURE_SOCKETS)
COMPONENT_CC_DEFINES += LIBCURL_ENABLE_IP_SECURE_SOCKETS

ifneq ($(strip $(FEATURE_LINK_SSL_SO)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/openssl/include
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)/include/
endif

endif

# The epilogue does not seem to be working in the fusion 2 build system,
# so this install rule is a workaround
install: prologue all
ifeq ($(MS_PORT_CONFIG_TO_MEM), false)
	echo "cp_config_per_project"
	tools/cp_config_per_project/cp_config_per_project.sh mor
	echo "copying MS.CFG to config dir"
	mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	cp -f $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/MS.CFG $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.
else
	@echo "NOT copying MS.CFG to config dir, embedded into code instead"
endif

ifeq ($(MS_CHECK_STACK_SIZE), true)
# Currently most functions are below 500 bytes.
# The problems are in release builds, where function with switch case statements are usually inlined.
# This causes for example the EventMgrCallback in ms.c to require 640 bytes....
ifeq ($(findstring debug, $(NDS_BUILD_TYPE)), debug)
	cd tools/check_stack_allocations/ && ./check_stack_allocations.sh $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME) $(LOCAL_PLATFORM_CC) 2000
else
	cd tools/check_stack_allocations/ && ./check_stack_allocations.sh $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME) $(LOCAL_PLATFORM_CC) 2000
endif
endif

# Path to Git Binary
GIT_BINARY := git
ifeq (,$(shell command -v $(GIT_BINARY) 2> /dev/null))
 # We want to run git, but it is not in the default path, try some other likely locations
 ifneq (,$(shell command -v /usr/cisco/bin/git 2> /dev/null))
  # Evo team report git in this location
  GIT_BINARY := /usr/cisco/bin/git
 else
  ifneq (,$(shell command -v /usr/local/bin/git 2> /dev/null))
   # ukcfbuild3 and some other servers have it here
   GIT_BINARY := /usr/local/bin/git
  endif
 endif
endif

# Look for the current Git Commit Hash and the hash from the last build
ifneq (,$(shell command -v $(GIT_BINARY) 2> /dev/null))
DUMMYGIT := $(info Found git binary at: $(GIT_BINARY))
GIT_COMMIT_ID := $(shell $(GIT_BINARY) rev-parse HEAD 2> /dev/null || echo "")
GIT_SHORT_COMMIT_ID := $(shell $(GIT_BINARY) rev-parse --short HEAD 2> /dev/null || echo "")
# if we have a git hash then use it in the compile steps
ifneq (,$(GIT_COMMIT_ID))
COMPONENT_CC_DEFINES += MS_GIT_COMMIT_HASH=$(GIT_COMMIT_ID)
endif
ifneq (,$(GIT_SHORT_COMMIT_ID))
COMPONENT_CC_DEFINES += MS_GIT_SHORT_COMMIT_HASH=$(GIT_SHORT_COMMIT_ID)
endif
else
DUMMYNOGIT := $(info Didn't find git binary at: $(GIT_BINARY))
endif



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

# Disable exceptions and RTTI for C++
LOCAL_PLATFORM_CPP_FLAGS += -fno-exceptions
LOCAL_PLATFORM_CPP_FLAGS += -fno-rtti

# Make warning as errors if MS_WARNINGS_AS_ERRORS was defined
ifeq ($(MS_WARNINGS_AS_ERRORS), true)
ifeq ($(LOCAL_PLATFORM_CC), cl)
LOCAL_PLATFORM_CC_FLAGS := /WX $(LOCAL_PLATFORM_CC_FLAGS)
endif
ifeq ($(findstring gcc, $(LOCAL_PLATFORM_CC)), gcc)
#LOCAL_PLATFORM_CC_FLAGS := -Werror $(LOCAL_PLATFORM_CC_FLAGS)
$(warning "Removing the -wshadow flag since this caused us not to \
	compile with systemring.h when compiling with warnings as error")

# Adding the flag "-Wno-write-strings" in order to ignore the next warning:
# "warning: deprecated conversion from string constant to 'char*'"
# this warning appears when using the compiler for dbs boxes
# this warnings are from calls to xdebug and ms_xdebug functions,
# such as MS_ASSERT_ZERO (see example at pacer.cpp, line 172

LOCAL_PLATFORM_CC_FLAGS := -Werror -Wno-write-strings $(filter-out -Wshadow, $(LOCAL_PLATFORM_CC_FLAGS))
LOCAL_PLATFORM_CPP_FLAGS := -Werror -Wno-write-strings $(filter-out -Wshadow, $(LOCAL_PLATFORM_CPP_FLAGS))
endif #($(findstring gcc, $(LOCAL_PLATFORM_CC)), gcc)
endif #ifeq ($(MS_WARNINGS_AS_ERRORS), true)

#
# prologue - must be at the end, otherwise nothing else is done in this makefile!!
# generate ms_config.c to be included by config_mgr.c, instead of copying MS.CFG to the STB

ifeq ($(MS_PORT_CONFIG_TO_MEM), true)
prologue: src/ms_config.c
	@echo "ms_config.c created"
else
prologue:
	@echo "cp_config_per_project"
	tools/cp_config_per_project/cp_config_per_project.sh mor
	@echo "copy MS.CFG"
endif

src/ms_config.c: MS.CFG
	@echo "converting configuration file to c file:"
	@tools/config2mem/config2mem config_files/MS.CFG.FOXTEL src/ms_config.c

MS.CFG:
	tools/cp_config_per_project/cp_config_per_project.sh mor

###################
# End of makefile #
###################

