#############################################################################
#  Copyright (c) 2007  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  PRODUCT_DVB_MH_HD_PVR.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   for a DVB_MH_HD_PVR product.
#
# RULE:
#
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: pthomas $$Date: 2008/12/26 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  FUSION_PROFILE:     					Profile to be used for the build
#
#  Symbols exported from this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  CUSTOMISATION_OPTIONS:              Fusion Foundation Function (FFF) List
#
#  <FFF>_SETTINGS:						FFF settings list
#
##############################################################################
FUSION_PROFILE_OPTIONS_REMOVE :=
FUSION_PROFILE_OPTIONS_REMOVE += INTERNATIONALISATION
FUSION_PROFILE_OPTIONS_REMOVE += PANORAMA
FUSION_PROFILE_OPTIONS_REMOVE += PERSONALISATION_STORE
FUSION_PROFILE_OPTIONS_REMOVE += CABLECARD
FUSION_PROFILE_OPTIONS_REMOVE += CA_POWERKEY
FUSION_PROFILE_OPTIONS_REMOVE += NAGRA_NDS_SERIALIZATION

DEFAULT_SETTINGS_REMOVE := CALLBACK_PSTN
DEFAULT_SETTINGS_REMOVE += SI_SERVICE_SCAN_DVB_TRUSTED_NIT
DEFAULT_SETTINGS_REMOVE += SI_UPDATE_TASK_STANDARD
DEFAULT_SETTINGS_REMOVE += GRAPHICS_OPENGL_EGL
DEFAULT_SETTINGS_REMOVE += NETWORK_GATEWAY_INTERFACE
DEFAULT_SETTINGS_REMOVE += FRONT_END_VQE
DEFAULT_SETTINGS_REMOVE += FRONT_END_IPTV
DEFAULT_SETTINGS_REMOVE += SERIES_SYNCHRONIZE_BOOKINGS_WITH_SIGNUPS
DEFAULT_SETTINGS_REMOVE += USBTUNER_SUPPORTED
DEFAULT_SETTINGS_REMOVE += SOFTWARE_DOWNLOAD_NDS_LOADER
DEFAULT_SETTINGS_REMOVE += WIFI_SUPPORTED
DEFAULT_SETTINGS_REMOVE += PMON_DIAG_VIA_SERIAL

PVR_SETTINGS_REMOVE += PERSISTENT_REVIEW_BUFFER

METADATA_SETTINGS_REMOVE += SI_MHSI

VOD_SETTINGS_REMOVE += SSP_RTSP

DRM_SETTINGS_REMOVE := NAGRA
DRM_SETTINGS_REMOVE += DTCP_IP
DRM_SETTINGS_REMOVE += VIDEOGUARD
DRM_SETTINGS_REMOVE += NDS

HEADEND_METADATA_SETTINGS_REMOVE += CMDC_LEGACY
HEADEND_METADATA_SETTINGS_REMOVE += CMDC_CMC

HOME_NETWORK_SETTINGS_REMOVE += HORIZONTAL_CONTENT_CLIENT
HOME_NETWORK_SETTINGS_REMOVE += IGD_PORTMAPPING
HOME_NETWORK_SETTINGS_REMOVE += REMOTE_UI
HOME_NETWORK_SETTINGS_REMOVE += STREAMING_SERVER
HOME_NETWORK_SETTINGS_REMOVE += TRANSCODING

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += SIM_USE_CLASSIC_OPTIMISED
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_B
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += PCAT_GERMAN_SORT_ORDER
CUSTOMISATION_OPTIONS += PCAT_FAVOURITE_CHANNEL_PROPERTY
CUSTOMISATION_OPTIONS += PCAT_DISABLE_AUTO_DISK_SPACE_MANAGEMENT
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/DVB_MH_HD_PVR.mk
