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
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
##############################################################################
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=CASM_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=CASM_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=RCS_ID_STR="$(RCS_ID_STR)"
COMPONENT_CC_DEFINES+=VERSION_STR="\"$(CASM_VERSION)\""
COMPONENT_CC_DEFINES+=CUSTOMER_ID="$(CUSTOMER_ID)"



COMPONENT_CC_DEFINES+=NVRAM_MANAGER_SUPPORTED
COMPONENT_CC_DEFINES+=CORE=40
COMPONENT_CC_DEFINES+=MOR_MAKEFILE_COMPILATION
COMPONENT_CC_DEFINES+=DISPLAY_CLEAR_MODE_OSD

ifeq ($(FEATURE_IP_CLIENT_ONEWAY_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_IP_CLIENT_ONEWAY
endif

ifeq ($(FEATURE_VGC_CA_OSD_INFO_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_VGC_CA_OSD_INFO
endif

ifeq ($(FEATURE_ALL_1),used)

COMPONENT_CC_DEFINES+=ENABLE_CASM_DBG
COMPONENT_CC_DEFINES+=VERIFIER_DEBUG
COMPONENT_CC_DEFINES+=CA_DEBUG_CONFIG
COMPONENT_CC_DEFINES+=DEBUG_PASSAGE
COMPONENT_CC_DEFINES+=XTRA_CA_DEBUG
COMPONENT_CC_DEFINES+=CA_PPV_STORE_DEBUG
COMPONENT_CC_DEFINES+=ENABLE_CI_CAM_DBG
COMPONENT_CC_DEFINES+=CORE_IEX_DBG
FEATURE_GPRS_PROXIMITY:=used
FEATURE_SUBSCRIPTION_MONITORING:=used
FEATURE_VGS:=used

else
ifeq ($(FEATURE_ALL_2),used)

COMPONENT_CC_DEFINES+=ENABLE_CASM_DBG
COMPONENT_CC_DEFINES+=CA_DEBUG
COMPONENT_CC_DEFINES+=VERIFIER_DEBUG
COMPONENT_CC_DEFINES+=CA_DEBUG_CONFIG
COMPONENT_CC_DEFINES+=DEBUG_PASSAGE
COMPONENT_CC_DEFINES+=XTRA_CA_DEBUG
COMPONENT_CC_DEFINES+=DEBUG_OUTPUT_ON
COMPONENT_CC_DEFINES+=CA_PPV_STORE_DEBUG
COMPONENT_CC_DEFINES+=ENABLE_CI_CAM_DBG
COMPONENT_CC_DEFINES+=CORE_IEX_DBG
FEATURE_ENABLE_QR_CODE_SUPPORT:=used

else
ifeq ($(FEATURE_ALL_3),used)
#COMPONENT_CC_DEFINES+=CI_SUPPORT                          #Used by CI team , not used by any projects , so commented
COMPONENT_CC_DEFINES+=ENABLE_CASM_DBG
COMPONENT_CC_DEFINES+=CA_DEBUG
COMPONENT_CC_DEFINES+=VERIFIER_DEBUG
COMPONENT_CC_DEFINES+=CA_DEBUG_CONFIG
COMPONENT_CC_DEFINES+=DEBUG_PASSAGE
COMPONENT_CC_DEFINES+=XTRA_CA_DEBUG
COMPONENT_CC_DEFINES+=DEBUG_OUTPUT_ON
COMPONENT_CC_DEFINES+=CA_PPV_STORE_DEBUG
COMPONENT_CC_DEFINES+=ENABLE_CI_CAM_DBG
COMPONENT_CC_DEFINES+=CORE_IEX_DBG

FEATURE_DRM_SUPPORT:=used
FEATURE_DSAM_SUPPORT:=used
FEATURE_VG_SESSION_SUPPORT:=used
FEATURE_DRM_ABR_LINEARTV:=used
FEATURE_DRM_ABR_VOD:=used
FEATURE_HEP_BILL_ON_VIEW:=used
endif
endif
endif

ifeq ($(DRIVERS_API),cdi)
COMPONENT_CC_DEFINES+=CDI
endif

############################
# PROJECT SPECIFIC DEFINES #
############################
COMPONENT_CC_DEFINES+=$(CORE_CONFIGURATION_DEFINES)

ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_CC_DEFINES+=ENABLE_MEDIA_GATEWAY
endif

ifeq ($(FEATURE_OPPV_EXPIRY_FROM_UCCS_RCED),used)
COMPONENT_CC_DEFINES+=ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
endif

########################################
# VideoGuardServers - Cardless systems #
########################################
ifeq ($(FEATURE_VGS),used)
COMPONENT_CC_DEFINES+=VGS
endif

###############################
# AUDIENCE MEASUREMENT SYSTEM #
###############################
ifeq ($(FEATURE_AMS),used)
COMPONENT_CC_DEFINES+=AMS_30_SUPPORTED
endif

##################################
# COMMON INTERFACE (CAM) SUPPORT #
##################################
ifeq ($(FEATURE_CAM), used)
COMPONENT_CC_DEFINES+=CI_SUPPORT
endif

#################
# BISS SUPPORT #
#################
ifeq ($(FEATURE_BISS), used)
COMPONENT_CC_DEFINES+=BISS_SUPPORT
endif

#########################
# DEMUX SHARING SUPPORT #
#########################
ifeq ($(FEATURE_DEMUX_SHARING),used)
COMPONENT_CC_DEFINES+=ENABLE_DEMUX_SHARING
endif

#######################
# APPLICATION SIGNING #
#######################
ifeq ($(FEATURE_APPLICATION_SIGNING), used)
COMPONENT_CC_DEFINES+=APP_SIGN
endif

ifeq ($(FDCA_LENGTH_USED), 64)
COMPONENT_CC_DEFINES+=DLD_DISEQC
endif

#################
# XPUSH SUPPORT #
#################
ifeq ($(FEATURE_XPUSH), used)
COMPONENT_CC_DEFINES+=XPUSH_USED
endif

###########################
# IPV6 SUPPORT #
###########################
ifeq ($(FEATURE_IPV6_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IPV6_SUPPORT
endif

###########################
# VIDEO ON DEMAND SUPPORT #
###########################
ifeq ($(FEATURE_IP_VOD), used)
COMPONENT_CC_DEFINES+=NDS_IBIP_SUPPORTED
# For HEP
ifneq ($(FEATURE_IPTV),used)
COMPONENT_CC_DEFINES+=OCT_USED
endif
else
ifeq ($(FEATURE_CABLE_VOD), used)
COMPONENT_CC_DEFINES+=NDS_IBIP_SUPPORTED
endif
endif

ifeq ($(FEATURE_IP_MS_VOD), used)
COMPONENT_CC_DEFINES+=NDS_IBIP_SUPPORTED
endif
ifeq ($(FEATURE_HEP_BILL_ON_VIEW), used)
COMPONENT_CC_DEFINES+=HEP_BILL_ON_VIEW_USED
endif
###############
# HEP SUPPORT #
###############
ifeq ($(FEATURE_IP_PDL),used)
COMPONENT_CC_DEFINES+=OCT_USED
endif

#####################################
# Feature subscription monitoring   #
# gets subscription status from card#
#####################################
ifeq ($(FEATURE_SUBSCRIPTION_MONITORING), used)
COMPONENT_CC_DEFINES+=MONITOR_SUBSCRIPTION_STATUS
endif


###########################
# MACROVISION THROUGH CCI #
###########################
ifeq ($(FEATURE_MACROVISION_THROUGH_CCI), used)
COMPONENT_CC_DEFINES+=ENABLE_MACROVISION_THROUGH_CCI
endif

#######################################
# FH DETAILS FROM VERSION INFORMATION #
#######################################
ifeq ($(FEATURE_FLASH_HEADER_DEVICE_UNSUPPORTED),used)
COMPONENT_CC_DEFINES += ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
endif

###########################
# OTT#
###########################
ifeq ($(FEATURE_IP_ABR_STREAMING), used)
COMPONENT_CC_DEFINES+=ENABLE_NWFILE_PLAYBACK
COMPONENT_CC_DEFINES+=ENABLE_IP_ABR_SCRAMBLED
endif

##############################
# SAC-SECURE AUTHENTICATED CHANNEL#
##############################
ifeq ($(FEATURE_DRM_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_DRM_SUPPORT
COMPONENT_CC_DEFINES+=ENABLE_DRMSAC_SUPPORT
ifeq ($(FEATURE_SECURE_HOME_NETWORK_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_SECURE_HOME_NETWORK_SUPPORT
ifeq ($(FEATURE_FACTORY_CARD_STREAMING),used)
COMPONENT_CC_DEFINES+=ENABLE_FACTORY_CARD_STREAMING_SUPPORT
endif
endif
ifeq ($(FEATURE_PROXIMITY_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_PROXIMITY_SUPPORT
endif
ifeq ($(FEATURE_HTTP_MSG_ENCRYPTION_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
endif
ifneq ($(SVP), on)
ifeq ($(SUPPORT_CDM_v15), on)
COMPONENT_CC_DEFINES += ENABLE_SUPPORT_CDM_v15
endif
endif
endif

ifeq ($(FEATURE_DRM_MAINTENANCE_OBJECT_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT
endif

##############################
# HE PURCHASE SUPPORT       #
##############################
ifeq ($(FEATURE_HE_PURCHASE_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_HEP_SUPPORT

ifeq ($(FEATURE_PULL_EMM_SUPPORT), used)
COMPONENT_CC_DEFINES+=PULL_EMM
endif
endif

##############################
# OTT DRM #
##############################
ifeq ($(FEATURE_DRM_ABR_LINEARTV), used)
COMPONENT_CC_DEFINES+=ENABLE_DRM_ABR
COMPONENT_CC_DEFINES+=ENABLE_DRM_CRYPTO_HANDLING
endif


##############################
# CONTENT STREAMING          #
##############################
ifeq ($(FEATURE_CONTENT_STREAMING),used)
COMPONENT_CC_DEFINES+=ENABLE_DRM_CRYPTO_HANDLING
endif

ifeq ($(FEATURE_DRM_ABR_VOD),used)
COMPONENT_CC_DEFINES+=ENABLE_DRM_ABR
COMPONENT_CC_DEFINES+=ENABLE_DRM_CRYPTO_HANDLING
endif

ifeq ($(FEATURE_MS_SMOOTH_STREAMING),used)
COMPONENT_CC_DEFINES+=ENABLE_MS_SMOOTH_STREAMING
endif

ifeq (used, $(strip $(FEATURE_ENABLE_ABR_SESSION_MANAGEMENT)))
COMPONENT_CC_DEFINES+=ENABLE_ABR_SESSION_MANAGEMENT
endif


##############################
# VG SESSION SUPPORT #
##############################
ifeq ($(FEATURE_VG_SESSION_SUPPORT),used)
COMPONENT_CC_DEFINES+=VG_SESSION_SUPPORT

################################
# ENABLE VGC SESSION INTERFACE #
################################
ifeq ($(FEATURE_VGC_SESSION_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_VGC_SESSION_INTERFACE
endif
endif

##############################
# MULTI PROCESS SUPPORT #
##############################
ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+=MULTI_PROCESS_SYSTEM
endif

##############################
# PVR  WITH  DRM #
##############################
ifeq ($(FEATURE_PVR_WITH_DRM),used)
COMPONENT_CC_DEFINES+=ENABLE_PVR_WITH_DRM
COMPONENT_CC_DEFINES+=ENABLE_DRM_CRYPTO_HANDLING
endif

##############################
# SYNC AND GO SUPPORT #
##############################
ifeq ($(FEATURE_SYNC_AND_GO),used)
COMPONENT_CC_DEFINES+=ENABLE_SYNC_AND_GO
COMPONENT_CC_DEFINES+=ENABLE_DRM_CRYPTO_HANDLING
endif

###############
# POWER MANAGER #
###############
ifeq ($(FEATURE_POWER_MANAGER),shutdown)
COMPONENT_CC_DEFINES+=POWER_MGR_SUPPORT
endif
ifeq ($(FEATURE_POWER_MANAGER),suspend)
COMPONENT_CC_DEFINES+=POWER_MGR_SUPPORT
endif
###############
# GPRSM MANAGER #
###############
ifeq ($(FEATURE_GPRS_PROXIMITY),used)
COMPONENT_CC_DEFINES+=GPRSM_USED
endif

###########################
# Personal Planner Manager #
###########################
ifeq ($(FEATURE_UNIFIED_PLANNER_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_PPM_SUPPORT
endif

ifeq ($(FEATURE_NATIVE_FP),used)
COMPONENT_CC_DEFINES+=ENABLE_NATIVE_FP_SUPPORT
endif

##############################
# NVRAM Data Storage In Flash #
##############################
ifeq ($(FEATURE_STORE_VERIFIER_DATA_IN_FLASH),used)
COMPONENT_CC_DEFINES+=STORE_VERIFIER_DATA_IN_FLASH
endif


ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=CA_DEBUG
COMPONENT_CC_DEFINES+=VERIFIER_DEBUG
#COMPONENT_CC_DEFINES+=CHAN_CHANGE_ANALYSIS
#COMPONENT_CC_DEFINES+=ENABLE_EVENT_PROFILING
COMPONENT_CC_DEFINES+=ENABLE_CASM_DBG
endif

ifeq ($(FEATURE_ENABLE_QR_CODE_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_QR_CODE_SUPPORT
endif

ifeq ($(FEATURE_CORE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
endif

ifeq ($(LS_DEBUG), on)
ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_CC_DEFINES+=ENABLE_CASM_DBG
COMPONENT_CC_DEFINES+=CA_DEBUG
COMPONENT_CC_DEFINES+=VERIFIER_DEBUG
COMPONENT_CC_DEFINES+=CASM_VGSS_DBG
else
ifeq ($(FEATURE_MEDIA_GATEWAY_CLIENT),used)
COMPONENT_CC_DEFINES+=ENABLE_CASM_DBG
COMPONENT_CC_DEFINES+=CA_DEBUG
COMPONENT_CC_DEFINES+=VERIFIER_DEBUG
COMPONENT_CC_DEFINES+=CASM_VGSS_DBG
endif
endif
endif

ifeq ($(LS_MLS_D), on)
COMPONENT_CC_DEFINES+=LIVE_STREAMING_MILESTONE_DBG
COMPONENT_CC_DEFINES+=ENABLE_CASM_DBG
endif

ifeq ($(FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IP_MPF_SUPPORT
endif

ifeq ($(FEATURE_SWM_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_FTM_SUPPORT
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_SAFEC_LIB_SUPPORT
endif

ifeq ($(FEATURE_NEW_FP_HANDLING), used)
COMPONENT_CC_DEFINES+=ENABLE_NEW_FINGER_PRINT_HANDLING
COMPONENT_CC_DEFINES+=ENABLE_VGC_SUPPORT
endif

ifeq ($(FEATURE_MW_PARENTAL_HANDLING), used)
COMPONENT_CC_DEFINES+=ENABLE_MW_PARENTAL_HANDLING
COMPONENT_CC_DEFINES+=ENABLE_VGC_SUPPORT
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

ifeq ($(FEATURE_SEPARATE_VERIFIER_NVRAM), used)
COMPONENT_CC_DEFINES+=ENABLE_SEPARATE_VERIFIER_NVRAM
endif

ifeq ($(FEATURE_MGW_IPC_SW_DLD_SERVER_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
endif

###########################
# ANDROID FEATURE SUPPORT #
############################
ifeq ($(FEATURE_ANDROID_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_ANDROID_SUPPORT
endif

###########################
# REF_QUERY_BASED_TESTING_SUPPORT #
############################
ifeq ($(FEATURE_ENABLE_REF_QUERY_BASED_COMPONENT_TESTING),used)
COMPONENT_CC_DEFINES+=FEATURE_ENABLE_REF_QUERY_BASED_COMPONENT_TESTING
endif

##############################################################
#FEATURE_WATER_MARKING_SUPPORT FEATURE Support Related#
##############################################################
ifeq (used, $(findstring used, $(FEATURE_WATER_MARKING_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLED_WATER_MARKING_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT)))
COMPONENT_CC_DEFINES+=CIVOL_WATER_MARKING_DYNAMIC_USED
endif
################################################################
#FEATURE_TUNE_TO_LD2_SERVICE On Subscription Expiry
################################################################
ifeq ($(FEATURE_TUNE_TO_LD2_SERVICE), used)
COMPONENT_CC_DEFINES+=WHITELISTED_FTA_SERVICE_VIEWING
endif

ifeq ($(FEATURE_COVERT_FP_EX), used)
COMPONENT_CC_DEFINES+=COVERT_FP_EX
endif

ifeq (FEATURE_USB_CAM,$(findstring FEATURE_USB_CAM,$(PROJECT_DEFINES)))
COMPONENT_CC_DEFINES+=ENABLE_USBCAM_SUPPORT
endif

ifeq ($(FEATURE_USB_CAM),used)
COMPONENT_CC_DEFINES+=ENABLE_USBCAM_SUPPORT
endif

########################################################
# Monitor Overt FP reception for Anti-Piracy Sanction OSD
#######################################################
ifeq ($(FEATURE_FP_MONITORING), used)^M
COMPONENT_CC_DEFINES+=ENABLE_FP_MONITORING
endif

