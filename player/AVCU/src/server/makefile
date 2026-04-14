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
#  Description  :  Script to compile section_filter_manager client component C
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
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
COMPONENT_NAME := avcu_server
else
COMPONENT_NAME := avcu
endif
COMPONENT_CC_DEFINES:=
COMPONENT_INCLUDE_PATHS:=
COPY_FFMPEG_LIBS_PARAM:=
FFMPEG_CONFIGURE_COMMAND:=
CONFIGURE_FFMPEG:=
MAKE_FFMPEG_DIR:=
ifeq ($(FEATURE_DASH_WIDEVINE_DRM),used)
MAKE_WVCDM_DIR:=
WVCDM_BUILD_TYPE:=
endif

ifeq ($(HTTP_LIB),)
#use fusion http as default
HTTP_LIB:=nds
endif

########  FUSION BUILD ############

ifeq ($(NDS_BUILD_SYSTEM),FUSION)
COMPONENTS_DIR := ../../../..
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
AVCU_COMPONENT_PATH:=misc_libraries/avcu

COMPONENT_CC_DEFINES += FUSION_BUILD
COMPONENT_CC_DEFINES += DEBUG_BASED_ON_DIAG_API

export FFMPEG_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/components/$(AVCU_COMPONENT_PATH)/src/server/ffmpeg_libs

ifeq ($(HTTP_LIB), nds)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
endif
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/ssl/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/pdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc

BSKYB_DERIVATIVES = BSKYB_%
ETHANE_DERIVATIVES = EE_%

# BSKYB and ETHANE derivatives have external DRM handling and use stream flags
ifeq (,$(filter $(BSKYB_DERIVATIVES) $(ETHANE_DERIVATIVES), $(NDS_MW_PROJECT)))
COMPONENT_CC_DEFINES += ABR_INTERNAL_DRM_HANDLING
else
COMPONENT_CC_DEFINES += ABR_USE_STREAM_FLAGS
endif

# ETHANE derivatives use VGCDRM with Shared Memory for frame injection and
# a CM device for decryption.
ifneq (,$(filter $(ETHANE_DERIVATIVES), $(NDS_MW_PROJECT)))
COMPONENT_CC_DEFINES += CDM_ENABLE_VGCDRM
# Use shared memory for frame injection buffer
COMPONENT_CC_DEFINES += FRAME_INJECTION_USES_SHARED_MEMORY
# Use CM device for decryption buffer
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
endif

# BSKYB derivatives use Clearkey/Playready with 
# contiguous memory device for frame injection and decryption,
# And AVCU metadata structure version 2
ifneq (,$(filter $(BSKYB_DERIVATIVES), $(NDS_MW_PROJECT)))

ifeq ($(NDS_PLATFORM), ETHAN_SKY97445_BCM7445_LNUX_01)
# Use CM device for decryption buffer
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
endif

ifeq ($(NDS_PLATFORM), ETHAN_SKYH412_XWING_LNUX_01)
# Use CM device for decryption buffer
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
endif

ifeq ($(NDS_PLATFORM), ETHAN_SKYH412_MRBOX_LNUX_01)
# Use CM device for decryption buffer
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
endif

ifeq ($(NDS_PLATFORM), ETHAN_SKYH419_FALCONV2_LNUX_01)
# Currently disabled in ETHANUK FalconV2 platform and 
# will be enabled only when CM device is added in the platform
# Use CM device for decryption buffer
#COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
#COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
endif

endif

COMPONENT_CC_DEFINES += NDS_BUILD_SYSTEM_FUSION
COMPONENT_CC_DEFINES += ABR_HTTP_CLIENT_ASYNC_SUPPORT

ifeq ($(findstring HOME_NETWORK_MS_SMOOTH_STREAMING, $(FUSION_PROFILE_DEFINES)), HOME_NETWORK_MS_SMOOTH_STREAMING)
COMPONENT_CC_DEFINES += ABR_HTTP_CLIENT_SYNC_SUPPORT
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgdrm/$(NDS_VGDRM_PROJECT)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgdrm/$(NDS_VGDRM_PROJECT)/inc/external_inc
else
######## EVOLUTION BUILD ############
ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_avcu)
NDS_BUILD_TYPE_$(COMPONENT_NAME):=$(NDS_BUILD_TYPE)

default: all

AVCU_COMPONENT_PATH:=evo_middleware/player/AVCU

ifneq ($(FEATURE_DISABLE_CDM_SUPPORT),used)
COMPONENT_CC_DEFINES += CONFIG_ENABLE_CDM_SUPPORT 
CONFIG_ENABLE_CDM_SUPPORT:=used
endif

#MULTIPROCESS FEATURE Support Related
#**************************************************
ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+= FEATURE_MULTI_PROC_SYSTEM
COMPONENT_CC_DEFINES+= ENABLE_MULTI_PROCESS_FRAMEWORK
endif
ifeq ($(FEATURE_NETFLIX_APP), used)

COMPONENT_CC_DEFINES += CDM_ENABLE_SECURE_STOP
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE

ifeq ($(FEATURE_NETFLIX_USES_SHARED_MEMORY),used)
COMPONENT_CC_DEFINES += NETFLIX_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += FRAME_INJECTION_USES_SHARED_MEMORY
endif

ifeq ($(FEATURE_DASH_WIDEVINE_DRM),used)
COMPONENT_CC_DEFINES+=AVCU_METADATA_USE_V2
endif

COMPONENT_CC_DEFINES += AVCU_USES_AUX_BUFFER
COMPONENT_CC_DEFINES+=AVCU_METADATA_USE_V2

ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
COMPONENT_CC_DEFINES+=TARGET_LITTLE_ENDIAN=0
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
COMPONENT_CC_DEFINES+=TARGET_LITTLE_ENDIAN=1
endif


COMPONENT_CC_DEFINES+=TARGET_SUPPORTS_UNALIGNED_DWORD_POINTERS=0
COMPONENT_CC_DEFINES += DRM_BUILD_PROFILE="OEM"
COMPONENT_CC_DEFINES += DRM_SUPPORT_SECUREOEMHAL=1
COMPONENT_CC_DEFINES += DRM_SUPPORT_ECCPROFILING=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_INLINEDWORDCPY=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_DATASTORE_PREALLOC=1
COMPONENT_CC_DEFINES += DRM_SUPPORT_NATIVE_64BIT_TYPES=1
COMPONENT_CC_DEFINES += DRM_SUPPORT_TRACING=0
COMPONENT_CC_DEFINES += _DATASTORE_WRITE_THRU=1
COMPONENT_CC_DEFINES += DRM_HDS_COPY_BUFFER_SIZE=32768
COMPONENT_CC_DEFINES += DRM_BUILD_PROFILE=10
COMPONENT_CC_DEFINES += DRM_TEST_SUPPORT_ACTIVATION=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_REACTIVATION=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_ASSEMBLY=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_CRT=1
COMPONENT_CC_DEFINES += DRM_SUPPORT_DEVICE_SIGNING_KEY=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_EMBEDDED_CERTS=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_FORCE_ALIGN=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_LOCKING=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_MULTI_THREADING=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_NONVAULTSIGNING=1
COMPONENT_CC_DEFINES += DRM_SUPPORT_PRECOMPUTE_GTABLE=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_PRIVATE_KEY_CACHE=0
COMPONENT_CC_DEFINES += DRM_SUPPORT_SYMOPT=1
COMPONENT_CC_DEFINES += DRM_SUPPORT_XMLHASH=1
COMPONENT_CC_DEFINES += DRM_USE_IOCTL_HAL_GET_DEVICE_INFO=0
COMPONENT_CC_DEFINES += DRM_TEST_SUPPORT_NET_IO=0
COMPONENT_CC_DEFINES += USE_PK_NAMESPACES=0
COMPONENT_CC_DEFINES += DRM_INCLUDE_PK_NAMESPACE_USING_STATEMENT=0
COMPONENT_CC_DEFINES += _ADDLICENSE_WRITE_THRU=0
COMPONENT_CC_DEFINES += DRM_KEYFILE_VERSION=3
COMPONENT_CC_DEFINES += DRM_SUPPORT_SECUREOEMHAL_PLAY_ONLY=1
COMPONENT_CC_DEFINES += NETFLIX_EXT
COMPONENT_CC_DEFINES += ARCLOCK
endif

COMPONENT_CC_DEFINES += EVOLUTION_BUILD
COMPONENT_CC_DEFINES += DEBUG_BASED_ON_DIAG_API

ifeq ($(ANALYTICS_LOGGER), on)
COMPONENT_CC_DEFINES += FEATURE_ANALYTICS_LOGGER
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_logging_client)/
endif

ifeq ($(FEATURE_OPEN_APP_SUPPORT), used)
COMPONENT_CC_DEFINES += FEATURE_OPEN_APP_SUPPORT
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)
endif

export FFMPEG_OUTPUT_DIR=$(NDS_BUILD_ROOT)/components/$(AVCU_COMPONENT_PATH)/src/server/ffmpeg_libs

ifeq ($(FEATURE_DASH_WIDEVINE_DRM),used)
export WVCDM_DIR=$(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/wvcdm/
export WVCDM_OUTPUT_DIR=$(NDS_BUILD_ROOT)/components/$(AVCU_COMPONENT_PATH)/src/server/wvcdmlibs
endif

ifeq ($(HTTP_LIB), nds)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
endif
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/common/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/mor/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/wrappers
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/VGV/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/VGV/include

ifneq ($(strip $(FEATURE_LINK_SSL_SO)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/openssl/include
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)/include/
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ssl_api)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/DRMA/include/
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_thumbnail_handler)
#MULTIPROCESS FEATURE Support Related
#**************************************************
ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
endif

ifeq ($(FEATURE_NETFLIX_APP), used)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/DRMA/include/playready/playready_v2.5_netflix422/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/httpc/dep/headerfiles/api_4_0/inc/
endif

# NOTE: Now we put below FDs only for DASH specific, when browser adaptation 
# layer will handle CDM create instance properly, then below two FDs will be 
# put under common feature e.g. NONTS=on or DRM=on instead of DASH=on
ifeq ($(DASH), on)
COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
COMPONENT_CC_DEFINES += AVCU_ABR_METADATA_HANDLING
ifneq ($(FEATURE_DASH_WIDEVINE_DRM),used)
COMPONENT_CC_DEFINES += CDM_ENABLE_VGCDRM
COMPONENT_CC_DEFINES += DISABLE_VGC_HARDENNG
endif

ifeq ($(SUPPORT_CDM_v15), on)
COMPONENT_CC_DEFINES += SUPPORT_CDM_v15
endif

ifeq ($(SVP), on)
COMPONENT_CC_DEFINES += DISABLE_VGC_HARDENNG
else
ifeq ($(DASH), on)
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_CM_DEVICE
endif
endif

endif

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
endif
endif
endif
#**********************************************************************************************
# FFMPEG_SOURCE_BASE is defined by the avcu_build.sh / makecomponent.sh
ifeq ($(FFMPEG_SOURCE_BASE),)
#use the ffmpeg library as default
ifeq ($(FEATURE_THUMBNAIL_SCRUBBING),used)
export FFMPEG_SOURCE_BASE=ffmpeg-4.2.2
else
export FFMPEG_SOURCE_BASE=ffmpeg-0.11.1
endif
endif

ifeq ($(NDS_PARSERS),)
#use nds parsers as default
NDS_PARSERS:=nds
endif

ifeq ($(FEATURE_THUMBNAIL_SCRUBBING),used)
CHUNKED_INDEX:=NO
else
CHUNKED_INDEX:=YES
endif

include src.mk

ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
default: all
endif

# If debug/release_dbg add shim parser log prints
ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)),release)
COMPONENT_CC_DEFINES += SHIM_PARSER_BUILTYPE_DEBUG
else
COMPONENT_CC_DEFINES += AVCU_RELEASE_BUILD
endif

include ffmpeg_base_config.mk

ifeq ($(LINK_TYPE), static)
COPY_FFMPEG_LIBS_PARAM += -s
endif

ifeq ($(HTTP_LIB), nds)
COMPONENT_CC_DEFINES += USE_NDS_HTTP
ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ciscosafec/include
ifeq ($(FEATURE_USE_AVCU_WITH_LIBCURL),used)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=";"
COMPONENT_CC_DEFINES+=LINT_RESTORE=";"
endif
ifeq ($(FEATURE_IP_SECURE_SOCKETS),used)
COMPONENT_CC_DEFINES += IP_SECURE_SOCKETS

ifneq ($(strip $(FEATURE_LINK_SSL_SO)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/openssl/include
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)/include/
endif

endif
endif
endif

ifeq ($(TIMING_ANALYZER), YES)
COMPONENT_CC_DEFINES += ANALYZE_TIMING
endif

ifeq ($(MEM_ANALYZER), YES)
COMPONENT_CC_DEFINES += ANALYZE_MEMORY_USAGE
endif

ifeq ($(STANDALONE), YES)
COMPONENT_CC_DEFINES += AVCU_STANDALONE
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/wrappers
endif

ifeq ($(IP_SECURE_SOCKETS), YES)
err
COMPONENT_CC_DEFINES += IP_SECURE_SOCKETS
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/components/misc_libraries/ssl/inc
endif

ifeq ($(NDS_PARSERS), nds)
COMPONENT_CC_DEFINES += ASF_PARSER
COMPONENT_CC_DEFINES += MP4_PARSER
COMPONENT_CC_DEFINES += MATROSKA_PARSER
COMPONENT_CC_DEFINES += NDS_CUSTOM_PARSERS
COMPONENT_CC_DEFINES += PARSER_OUTPUT=PARSER_PACKET
ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/nds_parser/inc
else
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/av_parser/inc
endif
endif

#
ifneq (,$(findstring INTELGRV,$(NDS_PLATFORM)))
COMPONENT_CC_DEFINES += INJECT_STRUCT_B_FRAME_RATE
endif


# For some platforms (native, or with CDI versions that don't
# support CM regions) we want to use shared memory for
# frame injection and decryption
# And AVCU metadata structure version 2
TARGETS_NOT_SUPPORTING_CM_REGIONS = FUSION_PACE865_BCM7335_LNUX_01 NDS_INTEL_X86_NATIVE
ifneq (,$(findstring $(NDS_PLATFORM),$(TARGETS_NOT_SUPPORTING_CM_REGIONS)))
COMPONENT_CC_DEFINES += FRAME_INJECTION_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
else
# Component tests running on MRFUSION profile (e.g. VSTB) do not have
# access to CDI CM regions so use Shared Memory there too.
ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_LNUX_MRFUSION_01)
ifeq ($(NDS_BUILD_PROJECT), avcu_proj)
COMPONENT_CC_DEFINES += FRAME_INJECTION_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += AVCU_DECRYPTION_USES_SHARED_MEMORY
COMPONENT_CC_DEFINES += AVCU_METADATA_USE_V2
endif
endif
endif

#make sure that there is no leftover of ffmpeg's config.h in the src folder
MAKE_FFMPEG_DIR += cd $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE); rm config.h; make distclean; make clean; cd -;



ifeq "$(wildcard $(FFMPEG_OUTPUT_DIR) )" ""
CONFIGURE_FFMPEG:=YES
MAKE_FFMPEG_DIR += mkdir -p $(FFMPEG_OUTPUT_DIR);
else
ifeq ($(FFMPEG_CLEAN), YES)
CONFIGURE_FFMPEG:=YES
FFMPEG_CONFIGURE_COMMAND += make distclean;
endif
endif

ifeq ($(FEATURE_DASH_WIDEVINE_DRM),used)
ifeq "$(wildcard $(WVCDM_OUTPUT_DIR) )" ""
MAKE_WVCDM_DIR += mkdir -p $(WVCDM_OUTPUT_DIR);
endif


ifeq (release, $(NDS_BUILD_TYPE))
WVCDM_BUILD_TYPE=Debug
else
WVCDM_BUILD_TYPE=Debug
endif
endif

ifeq ($(CONFIGURE_FFMPEG), YES)
FFMPEG_CONFIGURE_COMMAND += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/configure $(FFMPEG_BASE_PARAMS) $(FFMPEG_TARGET_ARCH) $(FFMPEG_CROSS_PREFIX) $(FFMPEG_COMPILATION_TYPE) $(FFMPEG_MEM_ANALYZER) $(FFMPEG_TIMING_ANALYZER) $(FFMPEG_CHUNKED_INDEX) $(FFMPEG_OPTIONAL_PARSERS) $(FFMPEG_HTTP_LIB) $(FFMPEG_DISABLE_LOGGING);
endif

ifeq ($(NDS_BUILD_SYSTEM),FUSION)
install:: $(FFMPEG_OUTPUT_DIR)/config.h

$(FFMPEG_OUTPUT_DIR)/config.h: run_ffmpeg

$(COMPONENT_C_FILES):$(FFMPEG_OUTPUT_DIR)/config.h

else
ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
ifeq ($(FEATURE_DASH_WIDEVINE_DRM),used)
all:: copy_cfg run_ffmpeg build_wvcdm
else
all:: copy_cfg run_ffmpeg
endif
endif
endif

  
copy_cfg:
ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/avcu.cfg ] && echo exists))
	@echo copying project specific avcu.cfg to config dir
	cp -f $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/avcu.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/avcu.cfg
ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
	cp -f $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/avcu_cdm.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/avcu_cdm.cfg
endif
endif

.PHONY: run_ffmpeg
run_ffmpeg:
	@echo ++++++++++++++++++++++++++++++++++++++++++++++++++ Going to compile FFMPEG libraries ++++++++++++++++++++++++++++++++++++++++++++++++++
	@echo
	@echo
	$(MAKE_FFMPEG_DIR) cd $(FFMPEG_OUTPUT_DIR); $(FFMPEG_CONFIGURE_COMMAND) make; cd -; ./copy_ffmpeg_libs.sh $(COPY_FFMPEG_LIBS_PARAM);
	@echo
	@echo
	@echo ++++++++++++++++++++++++++++++++++++++++++++++++++ Finished compiling FFMPEG libraries ++++++++++++++++++++++++++++++++++++++++++++++++++

ifeq ($(FEATURE_DASH_WIDEVINE_DRM),used)
.PHONY: build_wvcdm
build_wvcdm:
	@echo ++++++++++++++++++++++++++++++++++++++++++++++++++++ Compiling WV CDM source  +++++++++++++++++++++++++++++++++++++++++++++++++++++++
	$(MAKE_WVCDM_DIR) cd $(WVCDM_DIR); 
	@echo ${WVCDM_DIR}
	@echo ${TARGET}
	@echo ${CDM_VERSION}
	cp -vf $(WVCDM_DIR)/lib/$(CDM_VERSION)/$(TARGET)/release/libwidevine_ce_cdm_shared.so  $(WVCDM_OUTPUT_DIR)/.
	@echo ++++++++++++++++++++++++++++++++++++++++++++++++++ Finished WV CDM source compilation ++++++++++++++++++++++++++++++++++++++++++++++++++
endif

COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)
COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)/libavformat
COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)/libavcodec
ifeq ($(FEATURE_THUMBNAIL_SCRUBBING),used)
COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)/libswscale
endif

ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg)
COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)/libavcore
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/libavcore
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/libavformat
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/libavcodec
ifeq ($(FEATURE_THUMBNAIL_SCRUBBING),used)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/libswscale
endif
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/common
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/common/cdm
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/inc/cdm
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/abr_wrapper/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/abr_wrapper/src/inc
ifeq ($(FEATURE_DASH_WIDEVINE_DRM),used)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/wvcdm/lib/$(CDM_VERSION)/include
endif

# add FFMPEG pre-built libraries only when option static link is on
ifeq ($(LINK_TYPE), static)
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg)
COMPONENT_SOURCE_LIBRARIES += $(FFMPEG_OUTPUT_DIR)/libavcore/libavcore.a
COMPONENT_PREBUILT_OBJECTS += $(FFMPEG_OUTPUT_DIR)/libavcore/libavcore.a
endif
COMPONENT_SOURCE_LIBRARIES += $(FFMPEG_OUTPUT_DIR)/libavutil/libavutil.a
COMPONENT_PREBUILT_OBJECTS += $(FFMPEG_OUTPUT_DIR)/libavutil/libavutil.a
COMPONENT_SOURCE_LIBRARIES += $(FFMPEG_OUTPUT_DIR)/libavformat/libavformat.a
COMPONENT_PREBUILT_OBJECTS += $(FFMPEG_OUTPUT_DIR)/libavformat/libavformat.a
COMPONENT_SOURCE_LIBRARIES += $(FFMPEG_OUTPUT_DIR)/libavcodec/libavcodec.a
COMPONENT_PREBUILT_OBJECTS += $(FFMPEG_OUTPUT_DIR)/libavcodec/libavcodec.a
endif
endif


# If we're building UT, used mocked function
ifeq ($(NDS_PROJECT),avcu_proj)
COMPONENT_CC_DEFINES+=AVCU_UNITARY_TESTS
COMPONENT_CC_DEFINES+=PDM_FS_GetMountPoint="AVCU_CDM_Mock_PDM_FS_GetMountPoint"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_Init="AVCU_CDM_Mock_VGC_DRM_HARDENING_Init"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_Term="AVCU_CDM_Mock_VGC_DRM_HARDENING_Term"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_CreateObject="AVCU_CDM_Mock_VGC_DRM_HARDENING_CreateObject"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_SetService="AVCU_CDM_Mock_VGC_DRM_HARDENING_SetService"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_PrepareService="AVCU_CDM_Mock_VGC_DRM_HARDENING_PrepareService"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_DestroyObject="AVCU_CDM_Mock_VGC_DRM_HARDENING_DestroyObject"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_SetClearKey="AVCU_CDM_Mock_VGC_DRM_HARDENING_SetClearKey"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_UnsetClearKey="AVCU_CDM_Mock_VGC_DRM_HARDENING_UnsetClearKey"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_HardwareDecrypt="AVCU_CDM_Mock_VGC_DRM_HARDENING_HardwareDecrypt"
COMPONENT_CC_DEFINES+=VGC_DRM_HARDENING_SetContentProperties="AVCU_CDM_Mock_VGC_DRM_HARDENING_SetContentProperties"
COMPONENT_CC_DEFINES+=Oem_MemAlloc="AVCU_CDM_Mock_Oem_MemAlloc"
COMPONENT_CC_DEFINES+=Oem_MemFree="AVCU_CDM_Mock_Oem_MemFree"
COMPONENT_CC_DEFINES+=DRM_DWordSub="AVCU_CDM_Mock_DRM_DWordSub"
COMPONENT_CC_DEFINES+=DRM_DWordAdd="AVCU_CDM_Mock_DRM_DWordAdd"
COMPONENT_CC_DEFINES+=DRM_DWordMult="AVCU_CDM_Mock_DRM_DWordMult"
COMPONENT_CC_DEFINES+=DRMCRT_memcmp="AVCU_CDM_Mock_DRMCRT_memcmp"
COMPONENT_CC_DEFINES+=DRMCRT_memcpy="AVCU_CDM_Mock_DRMCRT_memcpy"
COMPONENT_CC_DEFINES+=DRMCRT_memset="AVCU_CDM_Mock_DRMCRT_memset"
COMPONENT_CC_DEFINES+=DRMCRT_strlen="AVCU_CDM_Mock_DRMCRT_strlen"
COMPONENT_CC_DEFINES+=Oem_Aes_SetKey="AVCU_CDM_Mock_Oem_Aes_SetKey"
COMPONENT_CC_DEFINES+=Oem_Aes_CtrProcessData="AVCU_CDM_Mock_Oem_Aes_CtrProcessData"
COMPONENT_CC_DEFINES+=Oem_Random_GetBytes="AVCU_CDM_Mock_Oem_Random_GetBytes"
COMPONENT_CC_DEFINES+=DRM_XML_GetSubNodeByPathA="AVCU_CDM_Mock_DRM_XML_GetSubNodeByPathA"
COMPONENT_CC_DEFINES+=DRM_B64_DecodeA="AVCU_CDM_Mock_DRM_B64_DecodeA"
COMPONENT_CC_DEFINES+=DRM_B64_EncodeA="AVCU_CDM_Mock_DRM_B64_EncodeA"
COMPONENT_CC_DEFINES+=DRM_B64_EncodeW="AVCU_CDM_Mock_DRM_B64_EncodeW"
COMPONENT_CC_DEFINES+=Drm_Initialize="AVCU_CDM_Mock_Drm_Initialize"
COMPONENT_CC_DEFINES+=DRM_REVOCATION_IsRevocationSupported="AVCU_CDM_Mock_DRM_REVOCATION_IsRevocationSupported"
COMPONENT_CC_DEFINES+=Drm_Revocation_SetBuffer="AVCU_CDM_Mock_Drm_Revocation_SetBuffer"
COMPONENT_CC_DEFINES+=Drm_Reader_InitDecrypt="AVCU_CDM_Mock_Drm_Reader_InitDecrypt"
COMPONENT_CC_DEFINES+=Drm_Reader_Decrypt="AVCU_CDM_Mock_Drm_Reader_Decrypt"
COMPONENT_CC_DEFINES+=Drm_Reader_Commit="AVCU_CDM_Mock_Drm_Reader_Commit"
COMPONENT_CC_DEFINES+=Drm_Reader_Bind="AVCU_CDM_Mock_Drm_Reader_Bind"
COMPONENT_CC_DEFINES+=Drm_Reader_Close="AVCU_CDM_Mock_Drm_Reader_Close"
COMPONENT_CC_DEFINES+=Drm_Content_SetProperty="AVCU_CDM_Mock_Drm_Content_SetProperty"
COMPONENT_CC_DEFINES+=Drm_LicenseAcq_GenerateChallenge="AVCU_CDM_Mock_Drm_LicenseAcq_GenerateChallenge"
COMPONENT_CC_DEFINES+=Drm_LicenseAcq_ProcessResponse="AVCU_CDM_Mock_Drm_LicenseAcq_ProcessResponse"
COMPONENT_CC_DEFINES+=Drm_Uninitialize="AVCU_CDM_Mock_Drm_Uninitialize"
COMPONENT_CC_DEFINES+=Drm_Platform_Initialize="AVCU_CDM_Mock_Drm_Platform_Initialize"
COMPONENT_CC_DEFINES+=Drm_Platform_Uninitialize="AVCU_CDM_Mock_Drm_Platform_Uninitialize"

ifneq (,$(filter $(ETHANE_DERIVATIVES), $(NDS_MW_PROJECT)))
COMPONENT_CC_DEFINES+=VGC_DRM_Init="AVCU_CDM_Mock_VGC_DRM_Init"
COMPONENT_CC_DEFINES+=VGC_DRM_SetObjectClientNotify="AVCU_CDM_Mock_VGC_DRM_SetObjectClientNotify"
COMPONENT_CC_DEFINES+=VGC_DRM_Term="AVCU_CDM_Mock_VGC_DRM_Term"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_Init="AVCU_CDM_Mock_VGC_DRM_CONTENT_Init"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_CreateObject="AVCU_CDM_Mock_VGC_DRM_CONTENT_CreateObject"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_SetOperationNotify="AVCU_CDM_Mock_VGC_DRM_CONTENT_SetOperationNotify"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_SetOperation="AVCU_CDM_Mock_VGC_DRM_CONTENT_SetOperation"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_AssignLicenseByIdentifier="AVCU_CDM_Mock_VGC_DRM_CONTENT_AssignLicenseByIdentifier"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_Prepare="AVCU_CDM_Mock_VGC_DRM_CONTENT_Prepare"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_GetStatus="AVCU_CDM_Mock_VGC_DRM_CONTENT_GetStatus"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_GetDrmParameters="AVCU_CDM_Mock_VGC_DRM_CONTENT_GetDrmParameters"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_Free="AVCU_CDM_Mock_VGC_DRM_CONTENT_Free"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_DestroyObject="AVCU_CDM_Mock_VGC_DRM_CONTENT_DestroyObject"
COMPONENT_CC_DEFINES+=VGC_DRM_CONTENT_Term="AVCU_CDM_Mock_VGC_DRM_CONTENT_Term"
COMPONENT_CC_DEFINES+=VGC_SESSION_Init="AVCU_CDM_Mock_VGC_SESSION_Init"
COMPONENT_CC_DEFINES+=VGC_SESSION_RegisterClient="AVCU_CDM_Mock_VGC_SESSION_RegisterClient"
COMPONENT_CC_DEFINES+=VGC_SESSION_Open="AVCU_CDM_Mock_VGC_SESSION_Open"
COMPONENT_CC_DEFINES+=VGC_SESSION_Close="AVCU_CDM_Mock_VGC_SESSION_Close"
COMPONENT_CC_DEFINES+=VGC_SESSION_UnregisterClient="AVCU_CDM_Mock_VGC_SESSION_UnregisterClient"
COMPONENT_CC_DEFINES+=VGC_SESSION_Term="AVCU_CDM_Mock_VGC_SESSION_Term"
endif
endif


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
