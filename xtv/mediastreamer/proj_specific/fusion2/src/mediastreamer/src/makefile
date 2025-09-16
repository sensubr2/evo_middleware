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
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

COMPONENT_NAME:=mediastreamer

#this will be used in the makefile, using the makefile relative path
SIMULATOR_MAKEFILE_INCLUDE_PATHS:=../simulators

#this will be used in the make_component, using the component relative path
SIMULATOR_SRC_INCLUDE_PATHS:=../simulators

#this will be used in the make_component, using the component relative path
SIMULATOR_INCLUDE_PATHS:=simulators


# include the project build options
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk


#fusion defaults
SYSTEM_TYPE=fusion
USING_DEVICES=true
ENABLE_DISK=true
ENABLE_FT=false
ENABLE_PVR=true
MDI_INTERFACE=fusion
ENABLE_NETWORK_CLIENT=false
# AZ: support for client has been removed until
# ipdatagram_recv_server supports UDP properly, or until udp_recv_server has
# been fixed up (see NDSqc00142701).
ENABLE_NETWORK_SERVER=false
ifeq ($(PC_COMPILATION),true)
MS_PORT=posix_only
MS_PORT_VFS=stub
MS_PORT_CONFIG_MGR=fusion
CDI_PROXY=pc
MS_MEM_ALLOC=os_malloc
else
MS_PORT=fusion
MS_PORT_VFS=mfs
MS_PORT_CONFIG_MGR=fusion
CDI_PROXY=fusion2_mpm
MS_MEM_ALLOC=fusion2_memman
endif
MS_PROJECT=fusion
NET_LAYER=rtp
IPDG=real
NET_STACK=cdi
HIGH_API=msmcon
MIDDLEWARE=fusion2
CDI_VERSION=issue4_4
MS_POLLING_VIDEO_DECODER=false
XTVFS_READ_WORKAROUND=true
MS_PRINTF_ENABLED=false
CDI_ISSUE_10_SUPPORT=true
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)),release)
MS_DEBUG_LEVEL=none
else
MS_DEBUG_LEVEL=normal
endif
DISABLE_MONITOR=true
MS_PORT_CONFIG_TO_MEM=false

#adding session support 
MS_ENABLE_SESSION=true

ifeq ($(findstring SHARED_PLANNER_SERVER, ${FUSION_PROFILE_DEFINES}), SHARED_PLANNER_SERVER)
MS_STREAM_EXPORT_FUSION=true
endif

ifeq ($(findstring SHARED_PLANNER_CLIENT, ${FUSION_PROFILE_DEFINES}), SHARED_PLANNER_CLIENT)
MS_STREAM_IMPORT_FUSION=true
endif

ifeq ($(findstring FUSION_BDL_SUPPORTED, $(FUSION_PROFILE_DEFINES)), FUSION_BDL_SUPPORTED)
ENABLE_BDL=true
endif

#defines whether playing user content is supported
ifeq ($(findstring HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT,${FUSION_PROFILE_DEFINES}), HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT)
ENABLE_PLAY_FROM_NON_TS=true
endif

ifeq ($(findstring STBS, $(NDS_PLATFORM)), STBS)
MS_TEST_FORCE_NON_ABR=true
endif


ifeq ($(MS_TEST_FORCE_NON_ABR), true)
MS_ENABLE_ABR=false
else

ifeq ($(findstring HOME_NETWORK_MS_SMOOTH_STREAMING, $(FUSION_PROFILE_DEFINES)), HOME_NETWORK_MS_SMOOTH_STREAMING)
MS_ENABLE_SMOOTH_STREAMING=true
MS_ENABLE_ABR=true
#adding libcpp for ABR lib code
NDS_USE_CPP:=YES
endif

ifeq ($(findstring HOME_NETWORK_ABR_STREAMING, $(FUSION_PROFILE_DEFINES)), HOME_NETWORK_ABR_STREAMING)
MS_ENABLE_ABR=true
#adding libcpp for ABR lib code
NDS_USE_CPP:=YES
endif

ifeq ($(MS_HIJACK_ABR), true)
MS_ENABLE_ABR=true
MS_ENABLE_SCRAMBLE_ABR=true
#adding libcpp for ABR lib code
NDS_USE_CPP:=YES
endif

endif

#check if Dynamic is defined
ifneq ($(findstring DYNAMIC_TSA, $(FUSION_PROFILE_DEFINES)),)
ENABLE_DYNAMIC=true
# currently there is no env to run ESP stub with Fusion env.
#ENABLE_ESP_STUB=true
endif

###########################################################################################################################
#Content Security options:
#	Default: No CA,  No DRM
#	NDS DRM.
#	NDS CA.
#	NAGRA CA.

#Known relevant flags:
#NDS CA (MS might not be involved (i.e. DRM exists)):
#	FUSION_CA_VIDEOGUARD_SUPPORTED
#NDS DRM (Cogeco):
#	DRM_VIDEOGUARD			
#	FUSION_CA_VIDEOGUARD_SUPPORTED
#	FUSION_DRM_SUPPORTED
#Nagra DRM (GPDMA) (UPC):
#	FUSION_DRM_SUPPORTED
#	DRM_NAGRA
#Microsoft PlayReady (CANAL DIGITAL, GET)(ABR):
#	DRM_MS_PLAYREADY

#Contemt security default values
ENABLE_SECONDARY_SCRAMBLING=true#	#true: No NDS CA

MS_ENABLE_DRM=false#			# Any DRM profile (NAGRA or VIDEOGUARD)
MS_ENABLE_DRM_WITH_GPDMA=false#         # NAGRA DRM profile with GPDMA (UPC)
MS_ENABLE_DRM_WITH_CRYPTO_DMA=false#    # Any DRM profile without GPDMA (COGECO,VOO)

ifeq ($(findstring DRM_NAGRA,${FUSION_PROFILE_DEFINES}), DRM_NAGRA) 		#NAGRA
MS_ENABLE_DRM=true#
ifeq ($(findstring DRM_USE_GPDMA,${FUSION_PROFILE_DEFINES}), DRM_USE_GPDMA)     #NAGRA and GPDMA (UPC)
MS_ENABLE_DRM_WITH_GPDMA=true
else
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
endif
endif

DRM_MS_PLAYREADY=false                  #true: Microsoft DRM (play ready)
ifeq ($(findstring DRM_MS_PLAYREADY,${FUSION_PROFILE_DEFINES}), DRM_MS_PLAYREADY)				#Microsoft PlayReady DRM
DRM_MS_PLAYREADY=true
endif
ifeq ($(findstring DRM_VIDEOGUARD,${FUSION_PROFILE_DEFINES}), DRM_VIDEOGUARD) 					#NDS DRM
MS_ENABLE_DRM=true#
MS_ENABLE_DRM_WITH_CRYPTO_DMA=true
else
ifeq ($(findstring FUSION_CA_VIDEOGUARD_SUPPORTED,${FUSION_PROFILE_DEFINES}), FUSION_CA_VIDEOGUARD_SUPPORTED) 	#NDS CA
#There's no DRM on the box, MS will interact with the CA
ENABLE_SECONDARY_SCRAMBLING=false#
endif
endif
###########################################################################################################################


#MS_DRM_VIDEOGUARD_SIM can be defined on the cmd line, for MSL builds 
ifeq ($(findstring MS_DRM_VIDEOGUARD_SIM,${NDS_DEFINES}), MS_DRM_VIDEOGUARD_SIM)
MS_DRM_VIDEOGUARD_SIM=true
endif 

ifeq ($(findstring FUSION_CA_VIDEOGUARD_SUPPORTED,${FUSION_PROFILE_DEFINES}),)
MS_ENABLE_SCRAMBLE_ABR=false
else
#OTT LIVE/VOD with CA in fusion is not required at all. So we  
#Always compile ms_vgc_stbus.cpp in order to avoid calling VGC_ABR interface.
$(warning "MS_ENABLE_SCRAMBLE_ABR is being set to false. ABR with CA is not supported in fusion!!")
MS_ENABLE_SCRAMBLE_ABR=false
endif


ifeq ($(findstring FUSION_HOME_NETWORK_SUPPORTED,${FUSION_PROFILE_DEFINES}),FUSION_HOME_NETWORK_SUPPORTED)
#defines whether the box is network client
ifeq ($(findstring HOME_NETWORK_STREAMING_CLIENT,${FUSION_PROFILE_DEFINES}),HOME_NETWORK_STREAMING_CLIENT)
MS_ENABLE_STREAM_FROM_NETWORK=true
endif
#defines whether this stb is a gateway stb
ifeq ($(findstring HOME_NETWORK_STREAMING_SERVER,${FUSION_PROFILE_DEFINES}),HOME_NETWORK_STREAMING_SERVER)
MS_ENABLE_STREAM_TO_NETWORK=true
# synchronizing first/last packet with MDI while recording - is relevant only for HOME_NETWORK_STREAMING_SERVER
MS_ENABLE_MDI_RECORD_SYNC=true
# udp client is needed to enable udp multicast reception (WP1801).
MS_ENABLE_UDP_CLIENT=true
endif

ifeq ($(findstring DLNA_STREAMING_SERVER,${FUSION_PROFILE_DEFINES}),DLNA_STREAMING_SERVER)
MS_ENABLE_STREAM_TO_NETWORK=true
endif

ifeq ($(findstring HOME_NETWORK_TRANSCODING,${FUSION_PROFILE_DEFINES}),HOME_NETWORK_TRANSCODING)
MS_ENABLE_TRANSCODING=true
MS_ENABLE_STREAM_TO_NETWORK=true
MS_WORKAROUND_FOR_IMS682764=true # workaround to keep releasing chunk from TOB so muxer will "stop" correctly
endif

endif

# we need UDP client when using SI IP
ifeq ($(findstring SI_IP_MULTICAST,${FUSION_PROFILE_DEFINES}),SI_IP_MULTICAST)
MS_ENABLE_UDP_CLIENT=true
endif


#defines for IPTV Live
ifeq ($(findstring FRONT_END_IPTV,${FUSION_PROFILE_DEFINES}),FRONT_END_IPTV)
MS_ENABLE_IPTV_LIVE=true
endif

ifeq ($(NDS_PLATFORM_ENDIAN), BigEndian)
MS_ENDIANESS=big
else 
ifeq ($(NDS_PLATFORM_ENDIAN), LittleEndian)
MS_ENDIANESS=little
else 
$(warning "no endianess defined...")
ifeq ($(PC_COMPILATION),true)
MS_ENDIANESS=little
endif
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

COMPONENT_CC_DEFINES+=MSM_MEDIA_STREAMER_DIAG_DEBUG

COMPONENT_C_FILES+=$(SRCS)

ifeq ($(PC_COMPILATION), true)
COMPONENT_CC_DEFINES+= \
        POSIX_AND_CDI
else
COMPONENT_CC_DEFINES+= \
        POSIX_AND_CDI
endif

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

# this is a new make file define so MS will add to compilation the high jitter workaround
# in the ip client [decoder sync filter and ]
ifeq ($(cq1075505), true) 
#COMPONENT_CC_DEFINES += MS_IP_CLIENT_JITTER_WORKAROUND
$(warning "CQ1075505 was solved by the drivers. There's no need to add a workaround in MS") 
endif

ifeq ($(PC_COMPILATION), true)
COMPONENT_CC_DEFINES+=PC_COMPILATION
COMPONENT_CC_DEFINES+=MS_DEBUG_TO_PRINTF
COMPONENT_CC_DEFINES+=MS_DEBUG_TO_PRINTF_TRACE3
COMPONENT_CC_DEFINES+=MS_PRINTF_ENABLED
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
	$(COMPONENTS_DIR)/comms_services/ncm/inc \
	$(COMPONENTS_DIR)/media_services/mcm/inc \
	$(COMPONENTS_DIR)/media_services/mdm/inc \
	$(COMPONENTS_DIR)/media_services/mpm/inc \
	$(COMPONENTS_DIR)/media_services/msm/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/shared/inc \
        $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc \
	$(COMPONENTS_DIR)/misc_libraries/httpserver/inc \
	$(COMPONENTS_DIR)/misc_libraries/http/inc \
	$(COMPONENTS_DIR)/misc_libraries/abr/inc \
	$(COMPONENTS_DIR)/media_services/camm/inc \
	$(COMPONENTS_DIR)/system_resource_management/pdm/inc \
	$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/tests/cunit/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/simulators/drm_vgc_sim/drm_inc \
	$(COMPONENTS_DIR)/misc_libraries/avcu/inc \
	$(COMPONENTS_DIR)/misc_libraries/NETWORK_HELPER/inc/nds \
	$(addprefix $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/, $(CPPINCLUDES))



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#COMPONENT_SOURCE_LIBRARIES+=xi64
#COMPONENT_SOURCE_LIBRARIES+=xdebug2diag
#COMPONENT_SOURCE_LIBRARIES+=msm_init

# Disable exceptions and RTTI for C++ and compile warnings as errors

#for now, pc compilation runs without warnings as errors
ifeq ($(PC_COMPILATION),true)
COMPONENT_CC_OPTIONS_ADD := -Wshadow
COMPONENT_CPP_OPTIONS_ADD := -Wshadow -fno-exceptions -fno-rtti 
else
COMPONENT_CC_OPTIONS_ADD := -Werror -Wshadow
COMPONENT_CPP_OPTIONS_ADD := -Werror -Wshadow -fno-exceptions -fno-rtti
endif

include $(COMPONENTS_DIR)/media_services/msm/src/msm_libraries.mk
include $(NDS_ROOT)/library.mk

LOCAL_PLATFORM_CPP_FLAGS := $(filter-out -Wstrict-prototypes, $(LOCAL_PLATFORM_CPP_FLAGS))
LOCAL_PLATFORM_CPP_FLAGS := $(filter-out -Wmissing-declarations, $(LOCAL_PLATFORM_CPP_FLAGS))

ifeq ($(LOCAL_PLATFORM_CC), cl)
LOCAL_PLATFORM_CC_FLAGS := /WX $(LOCAL_PLATFORM_CC_FLAGS)
endif


###################
# End of makefile #
###################
