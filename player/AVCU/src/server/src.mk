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
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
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
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

COMPONENT_C_FILES := avcu_api.c
COMPONENT_C_FILES += avcu_server_common.c
COMPONENT_C_FILES += avcu_server_ipc.c
COMPONENT_C_FILES += common/avcu_common.c
COMPONENT_C_FILES += common/avcu_ipc_common.c
ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg-4.2.2)
COMPONENT_C_FILES += ffmpeg_4_2_2_stubs.c
endif

ifeq ($(CONFIG_ENABLE_CDM_SUPPORT), used)
COMPONENT_C_FILES += cdm_server/avcu_cdm_api.c
COMPONENT_C_FILES += cdm_server/avcu_cdm_config.c
COMPONENT_C_FILES += cdm_server/avcu_cdm_mem.c
COMPONENT_C_FILES += cdm_server/avcu_cdm_server_ipc.c
COMPONENT_C_FILES += common/cdm/avcu_cdm_ipc_common.c
COMPONENT_C_FILES += common/cdm/avcu_cdm_common.c
COMPONENT_C_FILES += cdm_server/avcu_cdm_clearkey.cpp
COMPONENT_C_FILES += cdm_server/avcu_cdm_decrypter.cpp
COMPONENT_C_FILES += cdm_server/avcu_cdm_decrypter_factory.cpp
COMPONENT_C_FILES += cdm_server/avcu_cdm_statemachine.cpp
COMPONENT_C_FILES += cdm_server/avcu_cdm_server.cpp
COMPONENT_C_FILES += cdm_server/avcu_cdm_json.c
COMPONENT_C_FILES += cdm_server/avcu_cdm_keytable.c
else
COMPONENT_C_FILES += cdm_server/avcu_cdm_api_stub.c
endif

ifeq ($(DASH), on)
ifeq ($(FEATURE_DASH_WIDEVINE_DRM), used)
COMPONENT_C_FILES += cdm_server/avcu_cdm_widevine.cpp
else
COMPONENT_C_FILES += cdm_server/avcu_cdm_vgcdrm.cpp
endif
endif

ifeq ($(FEATURE_DASH_WIDEVINE_DRM), used)
COMPONENT_C_FILES += cdm_server/avcu_cdm_widevine.cpp
endif

## Uncomment the below line once VGDRM lib (EthanUK) for Playready is available
ifeq ($(FEATURE_NETFLIX_APP), used)
COMPONENT_C_FILES += cdm_server/avcu_cdm_playready.cpp
COMPONENT_C_FILES += cdm_server/mediakeysession.cpp
COMPONENT_C_FILES += cdm_server/mediakeysession_nfx.cpp
endif

# ETHANE derivatives use VGCDRM
ifneq (,$(filter $(ETHANE_DERIVATIVES), $(NDS_MW_PROJECT)))
COMPONENT_C_FILES += cdm_server/avcu_cdm_vgcdrm.cpp
endif
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_circular_buffer.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_dm.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_http_manager.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_http_request_scheduler.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_playback_controller.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_session.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_stream_selector.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_worker_controller.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_pre_processor.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_throttler.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_utils.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_EVPDecrypter_worker.cpp

ifeq ($(FEATURE_VOD_DLD_SUPPORT), used)
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_cache_manager.cpp
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_cache_file_system_accessor_impl.cpp
COMPONENT_CC_DEFINES+=CACHE_FILE_SYSTEM_IMPL_H=\"abr_wrapper_cache_file_system_accessor_impl.hpp\"
else
#
# The ABR wrapper CacheFileSystemAccessorImpl class implementation is dependent on
# the file system that the component is being compiled for. Currently we will use a 
# dummy implementation
COMPONENT_C_FILES += abr_wrapper/src/abr_wrapper_dummy_cache_file_system_accessor.cpp
COMPONENT_CC_DEFINES+=CACHE_FILE_SYSTEM_IMPL_H=\"abr_wrapper_dummy_cache_file_system_accessor.hpp\"
endif #FEATURE_VOD_DLD_SUPPORT



ifeq ($(NDS_BUILD_SYSTEM),FUSION)
COMPONENT_C_FILES += ../avcu_version.c
COMPONENT_C_FILES += fusion/src/avcu_mem.c
COMPONENT_C_FILES += fusion/src/avcu_config.c
ifeq ($(HTTP_LIB), nds)
COMPONENT_C_FILES += fusion/src/avcu_http.c
endif
endif

ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
COMPONENT_C_FILES += wrappers/avcu_version.c
COMPONENT_C_FILES += mor/src/avcu_mem.c
COMPONENT_C_FILES += mor/src/avcu_config.c
COMPONENT_C_FILES += mor/src/avcu_port.c
ifeq ($(FEATURE_NETFLIX_APP), used)
COMPONENT_C_FILES += mor/src/vgc_drmplayreadyutils.c
endif
ifeq ($(HTTP_LIB), nds)
ifeq ($(FEATURE_USE_AVCU_WITH_LIBCURL),used)
COMPONENT_C_FILES += mor/src/avcu_http_wrapper.c
else
COMPONENT_C_FILES += mor/src/avcu_http.c
endif
endif
endif

ifeq ($(NDS_PARSERS), nds)
ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg)
	COMPONENT_C_FILES += nds_parser/src/shim_parser.c
	COMPONENT_C_FILES += nds_parser/src/shim_parser_priv.c
	COMPONENT_C_FILES += nds_parser/src/shim_asf_demux.c
	COMPONENT_C_FILES += nds_parser/src/shim_mp4_demux.c
	COMPONENT_C_FILES += nds_parser/src/shim_matroska_demux.c
	COMPONENT_C_FILES += nds_parser/src/ffmpeg_wrap.c
else
	COMPONENT_C_FILES += av_parser/src/av_parser.c
	COMPONENT_C_FILES += av_parser/src/av_parser_priv.c
	COMPONENT_C_FILES += av_parser/src/av_parser_codec.c
	COMPONENT_C_FILES += av_parser/src/asf.c
	COMPONENT_C_FILES += av_parser/src/mp4.c
	COMPONENT_C_FILES += av_parser/src/matroska.c
	COMPONENT_C_FILES += av_parser/src/ffmpeg_wraper.c
endif
endif

ifeq ($(STANDALONE), YES)
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
	COMPONENT_C_FILES += wrappers/avcu_wrapper.c
endif
endif

###################
# End of Makefile #
###################
