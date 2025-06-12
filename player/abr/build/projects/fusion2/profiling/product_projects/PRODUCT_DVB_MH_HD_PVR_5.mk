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
#  File Name    :  PRODUCT_DVB_MH_HD_PVR_5.mk
#  Version      :
#  Type of file :   makefile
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
#  # $Revision: 1.0 $$Author: patilr $$Date: 2013/07/18 13:25:00 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  FUSION_PROFILE:     	Profile to be used for the build
#
#  Symbols exported from this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  CUSTOMISATION_OPTIONS:              Fusion Foundation Function (FFF) List
#
#  <FFF>_SETTINGS:				FFF settings list
#
##############################################################################
FUSION_PROFILE_OPTIONS_REMOVE :=
FUSION_PROFILE_OPTIONS_REMOVE += LEGACY
FUSION_PROFILE_OPTIONS_REMOVE += CA_VIDEOGUARD
FUSION_PROFILE_OPTIONS_REMOVE += VIDEOGUARD_NOTIFY
FUSION_PROFILE_OPTIONS_REMOVE += CABLECARD
FUSION_PROFILE_OPTIONS_REMOVE += CA_POWERKEY
FUSION_PROFILE_OPTIONS_REMOVE += PVOD
FUSION_PROFILE_OPTIONS_REMOVE += SDV
FUSION_PROFILE_OPTIONS_REMOVE += DYNAMIC_TSA
FUSION_PROFILE_OPTIONS_REMOVE += NAGRA_NDS_SERIALIZATION

DEFAULT_SETTINGS_REMOVE :=  CALLBACK_PSTN
DEFAULT_SETTINGS_REMOVE += SI_SERVICE_SCAN_DVB_UNTRUSTED_NIT
DEFAULT_SETTINGS_REMOVE += NETWORK_GATEWAY_INTERFACE
DEFAULT_SETTINGS_REMOVE += FRONT_END_CABLE
DEFAULT_SETTINGS_REMOVE += FRONT_END_IPTV
DEFAULT_SETTINGS_REMOVE += FRONT_END_VQE
DEFAULT_SETTINGS_REMOVE += USBTUNER_SUPPORTED
DEFAULT_SETTINGS_REMOVE += SOFTWARE_DOWNLOAD_NDS_LOADER
DEFAULT_SETTINGS_REMOVE += CAPTIONS_TELETEXT

DRM_SETTINGS_REMOVE := NAGRA
DRM_SETTINGS_REMOVE += DTCP_IP

PDL_SETTINGS_REMOVE := NDS_SECURE_AUTH

HOME_NETWORK_SETTINGS_REMOVE := IGD_PORTMAPPING

HEADEND_METADATA_SETTINGS_REMOVE := CMDC_LEGACY

USER_ACTIVITY_SETTINGS_REMOVE := AGF
USER_ACTIVITY_SETTINGS_REMOVE += BARB

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += PCAT_GERMAN_SORT_ORDER
CUSTOMISATION_OPTIONS += PCAT_FAVOURITE_CHANNEL_PROPERTY
CUSTOMISATION_OPTIONS += PCAT_DISABLE_AUTO_DISK_SPACE_MANAGEMENT
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_LEGACY_LAYOUT
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_TIRESIAS_FONT


include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/DVB_MH_HD_PVR.mk
