export PROJ_NAME=mor

XTV_PROJECT_DEFINES += USE_XTVFS_POS_XTRUNCATE
XTV_PROJECT_DEFINES += XTVSER_CHAR_SET_UNICODE
XTV_PROJECT_DEFINES += XTVSER_CONFIG_PROJECT_MOR
XTV_PROJECT_DEFINES += XTVSER_CONFIG_PROJECT_NAME='\"MOR\"'
XTV_PROJECT_DEFINES += TYPE_TO_STRING_ON
ifeq ($(CUSTOMER),ViasatPVR)
XTV_PROJECT_DEFINES += XPUSH_CONFIG_MANREC
endif

ifneq ($(findstring $(APP), $(LOW_LEVEL_TEST_APPS)), $(APP))
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_PSC_ON
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_XPUSH_ON
XTV_PROJECT_DEFINE_DEBUG+= PSC_DEBUG_ON
XTV_PROJECT_DEFINE_DEBUG+= PANEL_CONFIG_DEBUG_ON
else
XTV_PROJECT_DEFINES+= XDEBUG_STANDALONE # To be used when compiling xdebug without all xtvser
XTV_PROJECT_DEFINES+= XDEBUG_CONFIG_REGISTER_STUBS_FOR_STANDALONE
endif

XTV_MAKE_ARGS+=PROJ_NAME="$(PROJ_NAME)"

XTV_PROJECT_DEFINES+= XTVSER_CFG_MAX_TIME_DIFF_EVENT_DISAPPEARED=6*3600*1000
XTV_PROJECT_DEFINES+= XTVSER_CFG_MAX_TIME_DIFF_EVENT_MOVED=-1

ifneq ($(FEATURE_PART_REC_POLICY_PATCH),unused)
ifeq (,$(findstring XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH,$(PROJECT_DEFINES)))
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_NCU_PART_REC_ALLOWED_MISS_TOTAL_NONRB=30*1000
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_NCU_PART_REC_ALLOWED_MISS_TOTAL_RB=120*1000
endif
endif

#Assuming XTVSER_CONFIG_XPUSH_ON is defined for all mor projects
ifeq ($(XTVSER_CONFIG_WEEKDAYS_SUNDAY_TO_THURSDAY),true)
include $(XTV_FEATURE_SETS_PATH)/xtv6/tbr_wkday_sun_thur.mk
endif

XTV_PROJECT_DEFINES += XTVSER_FEATURESETS_CUSTOMER_MOR

#CQ1717467
ifeq (,$(findstring XTVSER_CONFIG_SCHEDULER_NO_SLEEP_THRESHOLD,$(PROJECT_DEFINES)))
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_SCHEDULER_NO_SLEEP_THRESHOLD=10*60*1000
endif
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################

include $(XTV_FEATURE_SETS_PATH)/xtv6/debug_default.mk

#xtv6 mor debug defaults
XTV_PROJECT_DEFINE_DEBUG += XDEBUG_CONFIG_PRINT_TASK_ID
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES += ENABLE_XTV_BUILD_ROOT_VERSION
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XTV_ROADMAP_6
XTV_PROJECT_DEFINES += XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM

##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################

##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES += DISABLE_O_DIRECT
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XDB_ROLLBACK_SUPP_ENG_3
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES += XTVSER_CONFIG_SUPPRESS_ON
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINE_DEBUG += XDEBUG_CONFIG_NO_COMPONENT_SERIAL_OUT
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
ifeq ($(TestTools), pdm_simulation)
XTV_PROJECT_DEFINES += PDM_SIMULATION
endif

ifeq ($(XRPC), _xrpc)
XTV_PROJECT_DEFINES += XTVSER_CONFIG_RPC_ON
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XRPC_ACTIVE
endif

ifeq ($(PTH), on)
XTV_PROJECT_DEFINES += PTH_ON
endif

ifdef COMPRESS
XTV_PROJECT_DEFINES += XTVSER_CONFIG_COMPRESSED_DEBUG
endif

ifdef WATCHDOG
XTV_PROJECT_DEFINES += XTVSER_CONFIG_WATCHDOG_ON
endif

ifdef XDAT
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XDAT_ON
endif

ifeq ($(ED), on)
XTV_PROJECT_DEFINES += XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
endif

ifeq ($(FEATURE_GENIE_SUPPORT), used)
XTV_PROJECT_DEFINES += XTVSER_FEATURE_SIMULATE_DISK_CONFLICT
endif

ifeq ($(PDL), on)
include $(XTV_FEATURE_SETS_PATH)/xtv6/pdl.mk
endif

ifeq ($(FEATURE_IP_PDL), used)
export PDL=on
include $(XTV_FEATURE_SETS_PATH)/xtv6/pdl.mk
endif

ifeq ($(BDL), on)
include $(XTV_FEATURE_SETS_PATH)/xtv6/bdl.mk
endif

ifeq ($(FEATURE_BDL), used)
export BDL=on
include $(XTV_FEATURE_SETS_PATH)/xtv6/bdl.mk
endif

ifeq ($(XSB),on)
XTV_PROJECT_DEFINES += OCP_CONFIG_PDL_ENABLED
XTV_PROJECT_DEFINES += XTVSER_FEATURE_XSB
endif

#for Viasat OTT ABR
ifeq ($(FEATURE_IP_ABR_STREAMING),used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/abr.mk
endif

# Either FEATURE_IP_HTTP_TS_PLAYBACK or FEATURE_MEDIA_EXTENDER can turn on streaming from network.

ifeq ($(FEATURE_MEDIA_EXTENDER), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/mediashare.mk
else
ifeq ($(FEATURE_IP_HTTP_TS_PLAYBACK), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/mediashare.mk
endif
endif 

ifeq ($(FEATURE_NONTS_PLAYBACK), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/non_ts_playback.mk
endif

#cq968904:Use Evolution FDs to define XTV component FDs

ifeq ($(FEATURE_EXT_EVENT_INFO), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/extended_event_info.mk
endif

ifeq ($(FEATURE_XPUSH), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/push_mor.mk
else
ifeq ($(FEATURE_SERIES_LINK), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/push_mor.mk
endif
endif 

ifeq ($(FEATURE_MANUAL_RECORDING), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/mr_over_push.mk
#The below enable is seprately created for once frequency TBR
include $(XTV_FEATURE_SETS_PATH)/xtv6/tbr_enable.mk
endif

ifeq ($(FEATURE_LINUX_FILESYSTEM_SUPPORT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_feature_linux_filesystem_support.mk
endif

ifeq ($(FEATURE_DISK_SPINDOWN), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/power_save_on.mk
else
ifeq ($(FEATURE_PASSIVE_STANDBY), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/power_save_on.mk
else
include $(XTV_FEATURE_SETS_PATH)/xtv6/power_save_off.mk
endif
endif
 

ifeq ($(FEATURE_REMOVE_PREV_ENG_VER_SUPPORT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_remove_prev_eng_ver_support.mk
endif


ifeq ($(FEATURE_4K_SECTOR_DRIVE), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/support_4k_drive.mk
endif

#cq968904:Use Evolution FDs to define XTV component FDs

ifeq ($(FIT), on)
include $(XTV_FEATURE_SETS_PATH)/xtv6/fit.mk
endif

ifeq ($(FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xdebug_runtime_support.mk  
endif

ifeq ($(FEATURE_HDD_EXTENDER_SUPPORT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_hdd_extender.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_two_step_init_pvr.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam_task.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam.mk
endif

ifeq ($(MHDK_STBS), used)
XTV_PROJECT_DEFINES += XTVSER_MHDK_STBS
endif

#If EXT2 or EXT3 support is enabled
ifeq ($(FEATURE_EXT4_SUPPORT), used) 
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_extx_fs_feature.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_two_step_init_pvr.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam_task.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam.mk
XTV_PROJECT_DEFINES += XTVSER_SUPPORT_EXT4_FS
else
ifeq ($(FEATURE_EXT2_SUPPORT), used) 
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_extx_fs_feature.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_two_step_init_pvr.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam_task.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam.mk
XTV_PROJECT_DEFINES += XTVSER_SUPPORT_EXT2_FS
else
ifeq ($(FEATURE_EXT3_SUPPORT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_extx_fs_feature.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_two_step_init_pvr.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam_task.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam.mk
XTV_PROJECT_DEFINES += XTVSER_SUPPORT_EXT3_FS
endif
endif
endif

ifeq ($(FEATURE_IPTV), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_iptv.mk  
endif

ifeq ($(FEATURE_IP_ABR_STREAMING), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_ip_abr_streaming.mk  
endif

ifeq ($(FEATURE_SYNC_AND_GO), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_sync_go.mk  
endif

#ifeq ($(FEATURE_ABRVOD_CONTENT_PLAY), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_abrcontent_play.mk 
#endif


ifeq ($(FEATURE_PVR_WITH_DRM), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_drm_pvr.mk  
endif

ifeq ($(FEATURE_MSYNC_DISABLED_DRIVER_SUPPORT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_msync_disabled_driver.mk
endif

ifdef XDEBUG_DISABLE_ABORT
XTV_PROJECT_DEFINE_DEBUG += XDEBUG_CONFIG_DISABLE_ABORT
endif

ifdef XDEBUG_DIRECT_TO_UART
XTV_PROJECT_DEFINE_DEBUG += XDEBUG_CONFIG_UART_READY_ON_BOOT
XTV_PROJECT_DEFINE_DEBUG += XDEBUG_CONFIG_DIRECT_TO_UART
endif

ifdef XDEBUG_IP
XTV_PROJECT_DEFINES += XDEBUG_CONFIG_NETWORKING
XTV_PROJECT_DEFINES += XOSGLUE_CONFIG_32_TASKS
endif

ifdef XDEBUG_STA
XTV_PROJECT_DEFINES += XDEBUG_STANDALONE 
else
ifeq (,$(findstring TYPE_TO_STRING_ON,$(XTV_PROJECT_DEFINES)))
XTV_PROJECT_DEFINES += TYPE_TO_STRING_ON
endif
# XTV_PROJECT_DEFINE_DEBUG += OTV_XDEBUG_SUPPORT
endif

ifeq ($(findstring ENABLE_LONG_URL_SUPPORT, $(PROJECT_DEFINES)), ENABLE_LONG_URL_SUPPORT)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_long_url.mk
endif

ifeq ($(LABRAT),TRUE)
XTV_PROJECT_DEFINES += $(CCFLAGS)
XTV_MAKE_ARGS += COMPONENT_CC_OPTIONS_REMOVE:="-DTYPE_TO_STRING_ON -DOTV_XDEBUG_SUPPORT"
XTV_MAKE_ARGS += COMPONENT_CPP_OPTIONS_REMOVE:="-DTYPE_TO_STRING_ON -DOTV_XDEBUG_SUPPORT"
else
ifeq (,$(findstring TYPE_TO_STRING_ON,$(XTV_PROJECT_DEFINES)))
XTV_PROJECT_DEFINES += TYPE_TO_STRING_ON
endif
endif

ifeq  ($(CUNIT),TRUE)
XTV_PROJECT_DEFINES += $(CCFLAGS) 
endif

ifeq ($(PROJ_NAME), mor)
ifeq ($(BOX_TYPE), xtv)
# xtv_enable feature
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_enable.mk
ifeq ($(DRIVERS_API),cdi)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtvfs_push_semaphore.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtvfs_ata_path_through.mk
else
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_disable.mk
XTV_PROJECT_DEFINES+= XHDDLOWATA_STUB
endif


else
include $(XTV_FEATURE_SETS_PATH)/xtv6/xdebug_standalone.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_disable.mk
endif
endif

ifeq ($(VOD_TYPE), IP_VOD)
include $(XTV_FEATURE_SETS_PATH)/xtv6/ipvod.mk
endif

ifeq ($(MS_POLLING_VIDEO_DECODER), true)
XTV_PROJECT_DEFINES+= MS_POLLING_VIDEO_DECODER
endif

ifeq ($(FEATURE_USB_XTVLITE), used)
ifeq ($(FEATURE_EXT2_SUPPORT), used) 
XTV_PROJECT_DEFINES+= ENABLE_EXT2_FOR_DVRLITE
ifeq ($(FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/unsaferemoval.mk
endif
ifeq ($(FEATURE_EXT2_ENABLE_PARTITION_CHECK), used)
XTV_PROJECT_DEFINES+= ENABLE_EXT2_PARTITION_CHECK
endif
else
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_SUPPORT_INIT_MODES
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_FAST_BOOT
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_NO_INTERNAL_DISK
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_QUOTA_DVRLITE
ifeq ($(FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/unsaferemoval.mk
endif
endif
ifneq ($(ENABLE_PLUGGABLE_DEVICE_AUTOMOUNT_IN_XTV), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_DEVICES_WHITE_LIST
endif
# revisit the below change - this is a dirty fix. Telecolumbus customer wants 
# DVR Lite but does not want external drive playability check ...
ifneq ($(CUSTOMER_CONFIG), TeleColumbusPVR)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
endif
else
ifneq ($(FEATURE_DAI_XTV_TMPFS),used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_backup_enabled.mk
endif
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_01)
include $(XTV_FEATURE_SETS_PATH)/xtv6/no_smartcard.mk
endif

ifeq ($(FEATURE_DISK_SHORT_TEST), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/disk_short_test.mk
endif

ifeq ($(FEATURE_XTV_TWO_STEP_INIT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/fast_boot.mk
endif

ifeq ($(FEATURE_USBCOPY), used)
ifeq ($(DRIVERS_API),cdi)
include $(XTV_FEATURE_SETS_PATH)/xtv6/usb_file_copy.mk
else
error "USB COPY feature is not supported on non CDI platforms"
endif
endif
ifeq ($(FEATURE_MR_DVR_CLIENT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_mrdvr_client.mk 
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam.mk 
endif

ifeq ($(FEATURE_MR_DVR_SERVER), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_mrdvr_server.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam.mk
endif

ifeq ($(FEATURE_SAM), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam_task.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/sam.mk
endif

ifeq ($(FEATURE_NSK2.0_SUPPORT), used) 
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_mdi_packet_acquisition.mk 
endif

ifeq ($(FEATURE_USB_FRONTEND), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/tuner_info_from_cfg.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/ms_enable_dtt.mk
endif

ifeq ($(strip $(FEATURE_NSK2.0_SUPPORT)), used) 
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_mdi_packet_acquisition.mk
endif

ifeq ($(DRIVERS_API),cdi) 
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtvfs_push_semaphore.mk 
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtvfs_ata_path_through.mk 
else 
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_disable.mk 
XTV_PROJECT_DEFINES+= XHDDLOWATA_STUB 
endif

#CQ1258485
ifeq ($(FEATURE_AMS),used)
ifeq ($(FEATURE_USB_XTVLITE), used)
XTV_PROJECT_DEFINES+=XTVSER_CONFIG_AMS_SUPPORT
else
ifeq ($(FEATURE_XTV_TWO_STEP_INIT), used)
XTV_PROJECT_DEFINES+=XTVSER_CONFIG_AMS_SUPPORT
endif
endif
endif

#MSDB support. We check for cmd line definition till we have evolution FD.
ifeq ($(MSDB), on)
include $(XTV_FEATURE_SETS_PATH)/xtv6/msdb.mk
endif

#XTAG Support
ifeq ($(FEATURE_PVR_FOLDER_SUPPORT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtag.mk
endif
#for Astro 6A
ifeq ($(FEATURE_DEBUG_DIAGNOSTICS), used)
XTV_PROJECT_DEFINES+=XTVSER_FEATURE_DIAGNOSTIC_INFO
endif

ifeq ($(FEATURE_KEEP_FAILED_EVENTS_IN_SERIES_UNTIL_REBOOK), used)
XTV_PROJECT_DEFINES+=XTVSER_FEATURE_KEEP_FAILED_EVENTS_IN_SERIES_UNTIL_REBOOK
endif

#To use context locator default
include $(XTV_FEATURE_SETS_PATH)/xtv6/use_context_locator.mk

#CQ 1502858
ifeq ($(FEATURE_DRM_ABR_LINEARTV), used)
XTV_MAKE_ARGS += MS_ENABLE_OTT_DRM=true
endif

ifeq ($(FEATURE_DRM_ABR_VOD), used)
XTV_MAKE_ARGS += MS_ENABLE_OTT_DRM=true
endif

#rich metadata support
ifeq ($(FEATURE_RICH_METADATA_STORAGE_IN_DISK), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/richmetadata.mk
endif

#Event Profiling Support 
ifeq ($(FEATURE_EVENT_PROFILING), used)
XTV_PROJECT_DEFINES+= ENABLE_XTV_EVENT_PROFILING
endif

#MS(Microsoft) Smooth Streaming Support
ifeq ($(FEATURE_MS_SMOOTH_STREAMING), used)
XTV_PROJECT_DEFINES += XTVSER_MS_SMOOTH_STREAMING 
endif

#HTTP Live Streaming Support
ifeq ($(FEATURE_ABR_CLEAR), used)
XTV_PROJECT_DEFINES += XTVSER_HLS_CLEAR 
endif

#HTTP Live Streaming clearkey DRM Support
ifeq ($(FEATURE_HLS_CLEARKEY_DRM), used)
XTV_PROJECT_DEFINES += XTVSER_HLS_CLEARKEY_DRM 
endif

#HTTPS Live/VOD Streaming Support
ifeq ($(FEATURE_IP_SECURE_SOCKETS), used)
XTV_PROJECT_DEFINES += XTVSER_IP_SECURE_SOCKETS 
endif

#URCM feature
ifeq ($(FEATURE_UNIFIED_CONFLICT_HANDLING), used)
XTV_PROJECT_DEFINES += XTVSER_FEATURE_URCM_SUPPORT 
endif


#Live Share with TBR support 
ifeq ($(FEATURE_TBR_AND_LIVE_WITH_SAME_TUNER), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_TBR_WITH_LIVE
endif
#Karaoke zero tolerance fix
ifeq ($(FEATURE_KAROKE_ZERO_TOLERANCE_FIX), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/karoke_zerotolerance.mk
endif

ifeq ($(FEATURE_MEDIA_GATEWAY_SERVER), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_mgw_gateway.mk  
endif

ifeq ($(FEATURE_MEDIA_GATEWAY_CLIENT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_mgw_client.mk
endif

ifeq ($(FEATURE_LIVECONTENT_STREAMING_PASSTHROUGH_CD), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_passthrough_rb_streaming.mk
endif

ifeq ($(FEATURE_LIVECONTENT_STREAMING_CD), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_rb_streaming.mk  
endif

ifeq ($(FEATURE_CONTENT_STREAMING_PASSTHROUGH_CD), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_passthrough_content_streaming.mk
endif

ifeq ($(FEATURE_VGC_SESSION_SUPPORT), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_vgc_session_support.mk
endif

ifeq ($(FEATURE_CONTENT_STREAMING), used)
include $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_content_streaming.mk  
endif

ifeq ($(FEATURE_CLEANUP_INVALID_LOCATOR_ENTRY), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_CLEANUP_INVALID_LOCATOR_ENTRY
XTV_MAKE_ARGS += XTVSER_FEATURE_CLEANUP_INVALID_LOCATOR_ENTRY=used
endif

##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
ifeq ($(PMON),on)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_PMON_ON 
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_PMON_CPUMON_ON
ifeq ($(PROJ_NAME),mor)
COMPONENT_SOURCE_LIBRARIES += pmon
else
LOCAL_COMPONENTS += $(pmon_path)
endif
endif
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_RCM_VIEWED_PPV_IN_LOWER_PRIORITY_GROUP

##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################

ifneq (,$(filter $(PROJ_NAME),skyit skyplus foxtel hot))
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XPUSH_SKY_FLAVOR
endif

ifeq ($(PROJ_NAME), mor)
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XPUSH_MOR_FLAVOR
endif
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################

ifneq (,$(filter $(PROJ_NAME),skyit skyplus))
XTV_PROJECT_DEFINES += XTVSER_CONFIG_RCM_SKY_FLAVOR
endif
ifneq (,$(filter $(PROJ_NAME),foxtel hot))
XTV_PROJECT_DEFINES += XTVSER_CONFIG_RCM_FOXTEL_FLAVOR
endif
ifeq ($(PROJ_NAME), mor)
XTV_PROJECT_DEFINES += XTVSER_CONFIG_RCM_MOR_FLAVOR
endif
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################

ifneq (,$(filter $(NDS_PROJECT),foxtel_epg2009 fxsnt_shrek foxtel_pdl pr7 skit_xpush skit_olivia))
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XINIT_INIT_TIMEOUT=210000
else
ifneq (,$(filter $(NDS_PROJECT),mor))
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XINIT_INIT_TIMEOUT=0xFFFFFFF
else
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XINIT_INIT_TIMEOUT=120000
endif
endif
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES +=  XTVSER_FEATURE_RESCHEDULE_OUT_OF_DISK_RECORDINGS
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
ifeq ($(FEATURE_HTTP_LIVE_STREAMING), used)
XTV_PROJECT_DEFINES += XTVSER_FEATURE_MS_LIVE_OVER_IP=true
endif
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES += XTVSER_FEATURE_XDB_FAST_BOOT
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES +=  XTVSER_CFG_MAX_TIME_DIFF_EVENT_DISAPPEARED=6*3600*1000
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES +=  XTVSER_CFG_MAX_TIME_DIFF_EVENT_MOVED=-1
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################


ifeq ($(TestTools), xapp_bridge)
		LOCAL_COMPONENTS += $(xapp_bridge_path) $(xapp_path)
endif

ifeq ($(XRPC), _xrpc)
		LOCAL_COMPONENTS += $(xremote_msg_path) $(xrpc_path)
endif

ifeq ($(TestTools), dsim)
		LOCAL_COMPONENTS += $(dsim_path)
endif

ifeq ($(TestTools), xapp)
	LOCAL_COMPONENTS += $(xapp_pc_path)
#if more componenets are needed for xapp (except to xrpc components) please add them here
endif

ifeq ($(TestTools), testpsc)
		LOCAL_COMPONENTS += $(testpsc_path)
endif

ifeq ($(TestTools), dbt)
		LOCAL_COMPONENTS += $(xremote_msg_path) $(dbtesttool_path)
endif

ifeq ($(TestTools), pdm_simulation)
	LOCAL_COMPONENTS += $(pdm_simulation_path)
endif

ifeq ($(TestTools), oth)
	LOCAL_COMPONENTS := 
	LOCAL_COMPONENTS += $(oth_path)
	LOCAL_COMPONENTS += $(mdi_path) 
	LOCAL_COMPONENTS += $(rhl_path) 
	LOCAL_COMPONENTS += $(xutils_path) 		
	LOCAL_COMPONENTS += $(xinit_path) 
	LOCAL_COMPONENTS += $(xtv_version_path)  
	LOCAL_COMPONENTS += $(deviceman_path) 
	LOCAL_COMPONENTS += $(coreporting_path)
	LOCAL_COMPONENTS += $(xdat_path)
endif

ifeq ($(NDS_PLATFORM),nwnp)
LOCAL_COMPONENTS := $(xtv_process_path)
endif #not nwnp
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES += XTVSER_FEATURE_POWER_FAILURE_RECOVERY
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES += XTVSER_CONFIG_DISPLAY_DISAPPEARED
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_FAST_BOOT
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_PCDB
XTV_MAKE_ARGS += XTVSER_FEATURE_PCDB=used

ifeq ($(FEATURE_MR_DVR_CLIENT), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
endif

ifeq ($(FEATURE_MR_DVR_SERVER), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
endif

ifeq ($(FEATURE_PLANNER_OFFLINE_CACHE), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
endif

ifeq ($(FEATURE_TMPFS_SUPPORT), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_TMPFS_SUPPORT
endif

ifeq ($(FEATURE_LIVE_DB_SUPPORT), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_LIVE_DB_SUPPORT
XTV_MAKE_ARGS += XTVSER_FEATURE_LIVE_DB_SUPPORT=used
endif

ifeq ($(FEATURE_GROUP_PROP_IN_HDD), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_GROUP_PROP_IN_HDD
XTV_MAKE_ARGS += XTVSER_FEATURE_GROUP_PROP_IN_HDD=used
endif

ifeq ($(FEATURE_SERIES_NAME_GROUP), used)
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_GROUP_PROP_IN_HDD
XTV_MAKE_ARGS += XTVSER_FEATURE_GROUP_PROP_IN_HDD=used
XTV_PROJECT_DEFINES+= XTVSER_FEATURE_SERIES_NAME_GROUP
XTV_MAKE_ARGS += XTVSER_FEATURE_SERIES_NAME_GROUP=used
endif

ifeq ($(FEATURE_UNICODE_SEARCH_SUPPORT), used)
XTV_PROJECT_DEFINES+= XTV_FEATURE_UNICODE_SEARCH_SUPPORT
endif
##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
### BEGIN_FEATURE_PES_LEVEL_SCRAMBLING
### PURPOSE:IRIS HE need PES header as clear format.So to avoid repeated polarity change
### event,added work around to control polarity change during PES Header transistion
XTV_PROJECT_DEFINES += XTVSER_FEATURE_PES_LEVEL_SCRAMBLING
### END_FEATURE_PES_LEVEL_SCRAMBLING

##########################################################################################################
#                                                                                                                             SPARATOR                                                                                                                       #
##########################################################################################################
