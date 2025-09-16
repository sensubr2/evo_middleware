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

$(warning "enetering the MHA MS makefile!!")

COMPONENTS_DIR:=$(NDS_ROOT)/components
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

COMPONENT_NAME:=mediastreamer

# include the project build options
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

#MHA defaults
SYSTEM_TYPE=mha

USING_DEVICES=true
ENABLE_DISK=true
ENABLE_PVR=true
MDI_INTERFACE=legacy

ENABLE_FT=false
ENABLE_NETWORK_CLIENT=false
ENABLE_NETWORK_SERVER=false
MS_PORT=posix_only
MS_PROJECT=mha
NET_LAYER=rtp
IPDG=real
NET_STACK=cdi
HIGH_API=xtt432
MIDDLEWARE=mha
CDI_PROXY=mhap
MS_MEM_ALLOC=static
CDI_VERSION=issue4_4
MS_POLLING_VIDEO_DECODER=false
MS_PORT_VFS=stub
XTVFS_READ_WORKAROUND=true
MS_PRINTF_ENABLED=false
CDI_ISSUE_10_SUPPORT=true
MS_ENABLE_BLOBS_INJECTION=true

ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)),release)
MS_DEBUG_LEVEL=none
else 

ifeq ($(MSM_DEBUG_LEVEL),trace3)
MS_DEBUG_LEVEL=full
else

ifeq ($(MSM_DEBUG_LEVEL),trace2)
MS_DEBUG_LEVEL=high
else 

ifeq ($(MSM_DEBUG_LEVEL),trace1)
MS_DEBUG_LEVEL=normal
else # if not release, but also not high, normal or full, put high as default
MS_DEBUG_LEVEL=high

endif #if normal
endif #if high
endif #if full
endif #if release

DISABLE_MONITOR=true
MS_PORT_CONFIG_MGR=ms
#in MHA no /NDS/config directory in the STB and no mechanism to copy the files, 
#so we'll hold the config in the RAM (convert the cfg file to c file)
MS_PORT_CONFIG_TO_MEM=true

#currently the is no NDS verifier in MHA projects
ENABLE_SECONDARY_SCRAMBLING=true

#for now setting all of the non supported MS features in MHA to false. In the future a flag should be added
MS_STREAM_EXPORT_FUSION=false
MS_STREAM_IMPORT_FUSION=false
ENABLE_BDL=false
ENABLE_PLAY_FROM_NON_TS=false
MS_ENABLE_ABR=false
ENABLE_DYNAMIC=false
MS_ENABLE_DRM=false#                    # Any DRM profile (NAGRA or VIDEOGUARD)
MS_ENABLE_DRM_WITH_GPDMA=false#         # NAGRA DRM profile with GPDMA (UPC)
MS_ENABLE_DRM_WITH_CRYPTO_DMA=false#    # Any DRM profile without GPDMA (COGECO,VOO)
MS_ENABLE_STREAM_FROM_NETWORK=false
MS_ENABLE_STREAM_TO_NETWORK=false
MS_ENABLE_UDP_CLIENT=false


ifeq ($(MS_PORT_CONFIG_TO_MEM), false)
CPPDEFINES += CONFIG_FILE=\"/NDS/config/MS.CFG\"  
else
install:: ConfigToMem all
endif

ifeq ($(NDS_PLATFORM_ENDIAN), BigEndian)
$(warning "big endianess")
MS_ENDIANESS=big
else 
ifeq ($(NDS_PLATFORM_ENDIAN), LittleEndian)
$(warning "little endianess")
MS_ENDIANESS=little
else 
$(warning "no endianess defined...")
endif
endif



#
# include the generic mediastreamer makefile
#
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# Compiler defines for this component
#*********************************************************

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)

ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)),release)
COMPONENT_CC_DEFINES+=MSM_MEDIA_STREAMER_DIAG_DEBUG
endif

COMPONENT_C_FILES+=$(SRCS)
COMPONENT_CC_DEFINES+= \
        POSIX_AND_CDI

ifeq ($(findstring STBS, $(NDS_PLATFORM)), STBS)
COMPONENT_CC_DEFINES+= STBS_PROBLEMS
COMPONENT_CC_DEFINES+= STBS_RECVMSG_PROBLEMS
endif

# When we compile for ms_lint, there are similar copmilation problems
# as in STBS build
ifeq ($(NDS_PLATFORM), PHI_STM_ST20_OS20_GNS_01)
COMPONENT_CC_DEFINES+= MISSING_UINT16_MAX_IN_SUBSET
COMPONENT_CC_DEFINES+= EXCLUDE_WELL_KNOWN_LINT
endif


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#*********************************************************

# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_scm/inc \
	$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
	$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
	$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
	$(COMPONENTS_DIR)/system_libraries/systemconfig/inc \
	$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
	$(COMPONENTS_DIR)/system_libraries/memman/inc \
	$(COMPONENTS_DIR)/system_libraries/diag/inc \
	$(COMPONENTS_DIR)/system_libraries/ipc/inc \
	$(COMPONENTS_DIR)/media_services/mcm/inc \
	$(COMPONENTS_DIR)/media_services/mdm/inc \
	$(COMPONENTS_DIR)/media_services/mpm/inc \
	$(COMPONENTS_DIR)/media_services/msm/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/metadata/export \
	$(COMPONENTS_DIR)/media_services/msm/src/mha_external \
	$(COMPONENTS_DIR)/media_services/msm/src/common/inc \
	$(COMPONENTS_DIR)/media_services/msm/common/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/shared/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc \
	$(COMPONENTS_DIR)/misc_libraries/httpserver/inc \
	$(COMPONENTS_DIR)/misc_libraries/http/inc \
	$(COMPONENTS_DIR)/media_services/camm/inc \
	$(COMPONENTS_DIR)/system_resource_management/pdm/inc \
	$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/tests/cunit/inc \
	$(COMPONENTS_DIR)/misc_libraries/avcu/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#COMPONENT_SOURCE_LIBRARIES+=xi64
#COMPONENT_SOURCE_LIBRARIES+=xdebug2diag
#COMPONENT_SOURCE_LIBRARIES+=msm_init

-include $(COMPONENTS_DIR)/media_services/msm/src/msm_libraries.mk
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
LOCAL_PLATFORM_CC_FLAGS := -Werror $(filter-out -Wshadow, $(LOCAL_PLATFORM_CC_FLAGS))
LOCAL_PLATFORM_CPP_FLAGS := -Werror $(filter-out -Wshadow, $(LOCAL_PLATFORM_CPP_FLAGS))
endif
endif

ConfigToMem:
	@echo "generating ms_config.c file from MS.CFG.MHA"
	@../tools/config2mem/config2mem ../config_files/MS.CFG.MHA ../src/ms_config.c

###################
# End of makefile #
###################
