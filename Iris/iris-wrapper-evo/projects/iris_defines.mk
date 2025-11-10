#############################################################################
#  Copyright (c) 2023  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  iris-defines.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define compiler options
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
#  COMPONENT_CC_DEFINES Exported project specific compiler defines
#
##############################################################################

############################ Project Specific IRIS Config options ###############
IRIS_CLIENT:=used
PROJECT_DEFINES+=IRIS_CLIENT

# build_profile.mk will have the project specific IRIS config options.
# For the default IRIS configs refer iris-wrapper-evo/doc/template_profile.mk
# For new platform integration, we can enable the required configs as a copy of template_profile.mk
# and add that under iris-wrapper-evo/projects/$(CUSTOMER)/$(TARGET)/

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk


ifeq (,$(strip $(CUSTOMER)))
  $(error "'CUSTOMER' must be set")
endif

ifeq (,$(strip $(TARGET)))
  $(error "'TARGET' must be set")
endif

ifeq (,$(strip $(IRIS_BUILD_PROFILE_PATH)))
IRIS_BUILD_PROFILE_PATH := $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_iris-wrapper-evo)/projects/$(CUSTOMER)/$(TARGET)/build_profile.mk
endif

PROFILE_FILE_EXISTS:= $(shell if [ -f $(IRIS_BUILD_PROFILE_PATH) ]; then echo exists; fi;)

ifeq ($(PROFILE_FILE_EXISTS),exists)
    include $(IRIS_BUILD_PROFILE_PATH)
else
    $(warning "build_profile.mk not found - $(IRIS_BUILD_PROFILE_PATH)")
    $(error "Please copy doc/template_profile.mk to evo_middleware/Iris/iris-wrapper-evo/projects/$(CUSTOMER)/$(TARGET)/build_profile.mk and customize as per platform capabilities")
endif


# NOTE: IRIS_CLIENT_PLUGIN_ARCH is expected to be a temporary flag used only
# until all testing switched to IRIS 2.0 split architecture builds.
# So this flag will only be enabled from command line via export.
ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
    IRIS_CLIENT_PLUGIN_ARCH:=used
    PROJECT_DEFINES+=IRIS_CLIENT_PLUGIN_ARCH
endif

ifeq ($(strip $(IRIS_DATA)), used)
    PROJECT_DEFINES+=IRIS_DATA

    ifeq ($(strip $(IRIS_DATA_SER_DISCOVERY)), used)
        PROJECT_DEFINES+=IRIS_DATA_SER_DISCOVERY
    endif

    ifeq ($(strip $(IRIS_DATA_VIA_REMUX)), used)
        PROJECT_DEFINES+=IRIS_DATA_VIA_REMUX
    endif

    ifeq ($(strip $(IRIS_DATA_VIA_LIVE_SHARING_REMUX)), used)
        PROJECT_DEFINES+=IRIS_DATA_VIA_LIVE_SHARING_REMUX
    endif

    ifeq ($(strip $(IRIS_DATA_USE_PRIVATE_STREAM)), used)
        PROJECT_DEFINES+=IRIS_DATA_USE_PRIVATE_STREAM
    endif

    ifeq ($(strip $(IRIS_DATA_FILTER_ON_SCD_XCONN)), used)
        PROJECT_DEFINES+=IRIS_DATA_FILTER_ON_SCD_XCONN
    endif

    ifeq ($(strip $(IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL)), used)
        PROJECT_DEFINES+=IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL
    endif

    # Enabled IRIS_DATA_PDT support by default when IRIS_DATA was enabled
    IRIS_DATA_PDT:=used
    PROJECT_DEFINES+=IRIS_DATA_PDT
    PROJECT_DEFINES+=IRIS_DATA_SEC_NEGATIVE_FILTER
    # 'IRIS_DATA_PDT' depends on existing feature 'XCONN_BASED_PDT'
    CORE_CONFIGURATION_DEFINES+=XCONN_BASED_PDT

    #Since RNC is removed, IRIS_DATA_TMS_PAM define is not anymore should be used
endif

ifeq ($(strip $(IRIS_LIVE_SWESP)), used)
    IRIS_LIVE:=used

    PROJECT_DEFINES+=IRIS_LIVE
    PROJECT_DEFINES+=IRIS_LIVE_FIX
    PROJECT_DEFINES+=IRIS_LIVE_SWESP
    PROJECT_DEFINES+=IRIS_LIVE_SWESP_FIX

endif

ifeq ($(strip $(IRIS_LIVE_SWTSP)), used)
    IRIS_LIVE:=used

    PROJECT_DEFINES+=IRIS_LIVE
    PROJECT_DEFINES+=IRIS_LIVE_FIX
    PROJECT_DEFINES+=IRIS_LIVE_SWTSP
    PROJECT_DEFINES+=IRIS_LIVE_SWTSP_FIX

    ifeq ($(strip $(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)), used)
        PROJECT_DEFINES+=IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN
    endif

    ifeq ($(strip $(IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH)), used)
        PROJECT_DEFINES+=IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH
    endif

    ifeq ($(strip $(IRIS_LIVE_SWTSP_FIX_DDP)), used)
        PROJECT_DEFINES+=IRIS_LIVE_SWTSP_FIX_DDP
    endif

    ifeq ($(strip $(IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL)), used)
        PROJECT_DEFINES+=IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL
    endif

    ifeq ($(strip $(IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL)), used)
        PROJECT_DEFINES+=IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL
    endif

endif

ifeq ($(strip $(IRIS_LIVE)), used)

    ifeq ($(strip $(IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH)), used)
        PROJECT_DEFINES+=IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH
    endif

    ifeq ($(strip $(IRIS_LIVE_FIX_AVOID_TTXT_CFG)), used)
        PROJECT_DEFINES+=IRIS_LIVE_FIX_AVOID_TTXT_CFG
    endif

    ifeq ($(strip $(IRIS_LIVE_FIX_NVRAM_CPU_SPIKE)), used)
        PROJECT_DEFINES+=IRIS_LIVE_FIX_NVRAM_CPU_SPIKE
    endif

    ifeq ($(strip $(IRIS_LIVE_FIX_VIDEO_PARAMS)), used)
        PROJECT_DEFINES+=IRIS_LIVE_FIX_VIDEO_PARAMS
    endif

    ifeq ($(strip $(IRIS_LIVE_CLOCK_SYNC_PRIMED_HANDLING)), used)
        PROJECT_DEFINES+=SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
    endif

    ifeq ($(strip $(IRIS_LIVE_FIX_FRAME_PRESENT_BEFORE_PARAMS_UPDATE)), used)
        PROJECT_DEFINES+=SHIM_CONFIG_ALLOW_FRAME_PRESENT_BEFORE_PARAMS_UPDATE
    endif

    ifeq ($(strip $(IRIS_LIVE_FIX_DEMUX_SWITCH_ON_ZAP)), used)
        # Choose the ts channel for DAI service and Non DAI service
        PROJECT_DEFINES+=ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE

        # In PSCLITE enabled projects enabling PSCLITE_CONFIG_CREATE_XCONN_ON_CHANNEL_CHANGE feature will
        # destroy and create xcoonection for every tune. This is need only for zapper platforms
        # In PVR profile, xconnection creation will happens for all service by default
        ifeq ($(filter-out aozcm1 aoztm1, $(TARGET)),)
            PROJECT_DEFINES += PSCLITE_CONFIG_CREATE_XCONN_ON_CHANNEL_CHANGE
        endif
    endif

    ifeq ($(strip $(IRIS_LIVE_FIX_AVOID_SHARING_OF_SCD_DEMUX)), used)
        PROJECT_DEFINES+=AVOID_LIVE_SHARING_OF_SCD_DEMUX
    endif

    ifeq ($(strip $(IRIS_LIVE_FIX_DYNAMIC_SUBT_WA)), used)
        PROJECT_DEFINES+=IRIS_LIVE_FIX_DYNAMIC_SUBT_WA
    endif

    ifeq ($(strip $(IRIS_LIVE_FIX_FORCE_CODEC_CONFIGURUE)), used)
        PROJECT_DEFINES+=SHIM_FORCE_CODEC_CONFIGURUE
    endif

    ifeq ($(strip $(IRIS_LIVE_PTS_HIGH_INVALID_HANDLING)), used)
        PROJECT_DEFINES+=IRIS_LIVE_PTS_HIGH_INVALID_HANDLING
    endif

endif

ifeq ($(strip $(IRIS_LIVE_PMT_CACHE)), used)
    PROJECT_DEFINES+=IRIS_LIVE_PMT_CACHE
    # 'IRIS_LIVE_PMT_CACHE' depends on 'FEATURE_CORE_CONFIG_ENABLE_PMT_CACHING_SUPPORT'
    FEATURE_CORE_CONFIG_ENABLE_PMT_CACHING_SUPPORT:=used
    CORE_CONFIGURATION_DEFINES+=CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE=100

    ifeq ($(strip $(IRIS_PMT_CACHE_AVOID_MULTI_TUNE_NOTIFICATION)), used)
        PROJECT_DEFINES+=IRIS_PMT_CACHE_AVOID_MULTI_TUNE_NOTIFICATION
    endif
endif

# Since SAFEC_LIB will be enabled from project specific target.sh
#SaFEC: Enable CSDL compliance
ifeq ($(SAFEC_LIB),on)
    SAFEC_LIB_SUPPORT:=used
endif

# Enable thread name display in linux utils such as 'ps', 'top', 'procfs'
PROJECT_DEFINES+=SET_THREADNAME_IN_LINUX_KERNEL


ifeq ($(strip $(IRIS_FIX_OPEN_FILTER_MONITORING)), used)
    FEATURE_EITSC_OPEN_FILTER_MONITORING:=used
endif

ifeq ($(strip $(IRIS_FIX_KTHREAD_BOOSTER_SUPPORT)), used)
  PROJECT_DEFINES+=KERNEL_THREAD_BOOSTER_SUPPORT
  PROJECT_DEFINES+=KERNEL_THREAD_BOOSTING_INTERVAL_IN_MS=1000
  # Default max priority is found from bumper.cfg
  # whatever maximum prioity bumper.cfg is assigning to kernel threads that should be set below

ifeq ($(filter-out aozhypb2 aophypb3, $(TARGET)),)
  PROJECT_DEFINES+=KERNEL_THREAD_DEFAULT_MAX_PRIORITY=97
endif

ifeq ($(filter-out aozsb1 aozsb2 aozsb3 aoztb1 aoztb2 aophysb1 aophysb2 nophb1 nophb1_NewUIEgypt nophb2, $(TARGET)),)
  PROJECT_DEFINES+=KERNEL_THREAD_DEFAULT_MAX_PRIORITY=96
endif

endif

ifeq ($(filter-out aoztb2 aozsb2 aozsb3 aoztb1 aophysb3_IVP aophysb5_IVP, $(TARGET)),)
    FEATURE_REMOVE_UNUSED_FUNCTIONS_USING_OPTIMIZATION_FLAGS:=used
    PROJECT_DEFINES += FEATURE_REMOVE_UNUSED_FUNCTIONS_USING_OPTIMIZATION_FLAGS
endif

ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
    PROJECT_DEFINES+=IRIS_CLIENT_PLUGIN_ARCH
endif

ifeq ($(strip $(IRIS_IP_SUPPORT)), used)
    PROJECT_DEFINES+=IRIS_IP_SUPPORT
endif

ifeq ($(strip $(IRIS_HYBRID_MODE)), used)
    PROJECT_DEFINES+=ENABLE_IRIS_HYBRID_MODE
endif

#To Enable HTTP client functionality from project
ifeq ($(strip $(ENABLE_IRIS_MPL_HTTP_WRAPPER)), used)
    PROJECT_DEFINES+=IRIS_ENABLE_HTTP
endif

#IRIS SDK possible tenants are listed below & if it's not defined by default it will select PROD as default.
ifeq ($(strip $(IRIS_SDK_TENANT)),SIMULATOR)
    PROJECT_DEFINES+=IRIS_SDK_TENANT_SIMULATOR
endif

ifeq ($(strip $(IRIS_EXTERNAL_FS_SUPPORT)), used)
     PROJECT_DEFINES+=IRIS_EXTERNAL_FS_SUPPORT
else ifeq ($(strip $(IRIS_FLASH_FS_SUPPORT)), used)
     PROJECT_DEFINES+=IRIS_FLASH_FS_SUPPORT
endif

ifeq ($(strip $(IRIS_BOOTUP_TIME_LOG)), used)
    PROJECT_DEFINES +=ENABLE_IRIS_BOOTUP_TIME_LOG
endif

ifeq ($(strip $(IRIS_DISABLE_FOR_PAM_DEFAULT_VALUE)), used)
    PROJECT_DEFINES+=DISABLE_IRIS_FOR_PAM_DEFAULT_VALUE
endif

ifeq ($(strip $(IRIS_UUID_WITH_UNCHECKED_CARD)), used)
    PROJECT_DEFINES +=IRIS_UUID_WITH_UNCHECKED_CARD
endif

