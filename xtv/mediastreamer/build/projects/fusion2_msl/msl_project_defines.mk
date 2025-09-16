###########################################
# Defines for DMS-dependant functionality #
###########################################

# After rebase /delivery to/from a branch, please check this file carefully!
#override PROJECT_DEFINES_MSL+=NO_WP418 # DMS D58.0.x, for MSM_SP_GetPlay/GetPosition 2nd parameter
#override PROJECT_DEFINES_MSL+=NO_WP1795 # DMS D57.0.30, for SYSTEMEXCEPTION_MISSING_AUDIO_PID
#override PROJECT_DEFINES_MSL+=NO_WP800 # DMS D58.0.67, for PDM_DEVICES_DeviceTypeUSBWifi
#override PROJECT_DEFINES_MSL+=NO_WP1720 # DMS D58.0.52, for SYSTEMOBJECT_TYPE_EABR
#override PROJECT_DEFINES_MSL+=NO_WP1811 # DMS D59.0.10 for SYSTEM_EXCEPTION_TYPE_SERVICE_NOT_SUBSCRIBED
#override PROJECT_DEFINES_MSL+=NO_WP437 # DMS D59.0.66 for ATM_API_SessionReport
#override PROJECT_DEFINES_MSL+=NO_WP2224 # DMS D60.0.26 for SYSTEMJOB_TYPE_MS_SMOOTH_STREAMING_VOD,MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD 
#override PROJECT_DEFINES_MSL+=NO_WP2489 # DMS D60.0.92 for SPC_GetVersionString, SPC_RunLevelRequest moved from spc_common.h to spc.h
#override PROJECT_DEFINES_MSL+=NO_WP1337 # DMS D60.0.111 for WP1337, adding UDN in the destLocator and DTI object for box2box 
#override PROJECT_DEFINES_MSL+=NO_WPCQ1484340 # DMS D61.0.18, SYSTEMCOMMON F61.1.REL, for SYSTEM_EXCEPTION_TYPE_NO_PERMISSION_FOR_SUBSTITUTION
#override PROJECT_DEFINES_MSL+=NO_WP2225 # DMS 62.0.0, WP2225 - Smooth Streaming - Segmented Download, for SYSTEMJOB_TYPE_SEGMENTED_DOWNLOAD,MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD,SYSTEMOBJECT_TYPE_BRI, 
override PROJECT_DEFINES_MSL+=NO_WP1725 # WP1725 - OTT DRM VOD - for SYSTEMOBJECT_EABR_PROPID_BA_HFECM, SYSTEMOBJECT_EABR_PROPID_BA_HFECM, SYSTEMOBJECT_DRMI_PROPID_BA_HFECM
override PROJECT_DEFINES_MSL+=NO_WP2267  # Transcoding for  SYSTEMJOB_TYPE_TRANSCODE_TO_HTTP, MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP

###########################################
# General MSL Defines. Do not edit these  #
###########################################

override PROJECT_DEFINES_MSL+=MSCQ144401_VERSION_INFORMATION_FROM_CONFIG # from dms_cq_variances.mk 12/13/12
ifeq "$(findstring CANAL_D_GATEWAY,$(NDS_MW_PROJECT))" "CANAL_D_GATEWAY"
    override PROJECT_DEFINES_MSL+=MSCQ856970_ENABLE_SEARCH_COMPONENT # MSCQ1154744 Add Global search & CMDC for CANAL_D_GATEWAY
endif

