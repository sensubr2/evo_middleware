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
#  File Name    :  GET_ZAPPER.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines 
#                  is identified by the variable 'NDS_MW_PROJECT'.
#
#				   This profile defines the major features that are required 
#				   in for a GET ZAPPER project.
#
# RULE:
# 
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: patilr $$Date: 2013/12/11 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
# NDS_MW_PROJECT:     					Profile to be used for the build
#
#  Symbols exported from this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  FUSION_PROFILE_OPTIONS:              Fusion Foundation Function (FFF) List
#  									
#  <FFF>_SETTINGS:						FFF settings list
#                                       
##############################################################################
PROFILE_TYPE:=mw_project

FUSION_PROFILE_OPTIONS_ADD :=
FUSION_PROFILE_OPTIONS_ADD += CA_VIDEOGUARD
FUSION_PROFILE_OPTIONS_ADD += VIDEOGUARD_NOTIFY
FUSION_PROFILE_OPTIONS_ADD += DRM
FUSION_PROFILE_OPTIONS_ADD += HOME_NETWORK
FUSION_PROFILE_OPTIONS_ADD += HEADEND_METADATA
FUSION_PROFILE_OPTIONS_ADD += INTERNATIONALISATION
FUSION_PROFILE_OPTIONS_ADD += LEGACY
FUSION_PROFILE_OPTIONS_ADD += OSS_USE_DYNAMIC_LIB
FUSION_PROFILE_OPTIONS_ADD += PERSONALISATION_STORE
FUSION_PROFILE_OPTIONS_ADD += PANORAMA
FUSION_PROFILE_OPTIONS_ADD += SDP
FUSION_PROFILE_OPTIONS_ADD += TARGETED_MESSAGING_SERVICE
FUSION_PROFILE_OPTIONS_ADD += USER_ACTIVITY
FUSION_PROFILE_OPTIONS_ADD += VOD
FUSION_PROFILE_OPTIONS_ADD += VWS

DEFAULT_SETTINGS_ADD := CAPTIONS_TELETEXT_FULL_PAGE_ENGINE
DEFAULT_SETTINGS_ADD += CAPTIONS_DVB_SUBTITLES
DEFAULT_SETTINGS_ADD += CAROUSEL_MHC
DEFAULT_SETTINGS_ADD += FRONT_END_CABLE
DEFAULT_SETTINGS_ADD += FRONT_END_IP_MULTICAST
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS_CONFIG_2
DEFAULT_SETTINGS_ADD += SI_UPDATE_TASK_STANDARD
DEFAULT_SETTINGS_ADD += SI_SERVICE_SCAN_DVB_TRUSTED_NIT

METADATA_SETTINGS_ADD := SI_MHSI

CA_VIDEOGUARD_SETTINGS_ADD := COPY_CONTROL_VIA_CCI
CA_VIDEOGUARD_SETTINGS_ADD += NDS_SECURE_RETURN_PATH

DRM_SETTINGS_ADD := NDS
DRM_SETTINGS_ADD += VIDEOGUARD
DRM_SETTINGS_ADD += MS_PLAYREADY
DRM_SETTINGS_ADD += USE_DSAM

HEADEND_METADATA_SETTINGS_ADD := CMDC_CMC
HEADEND_METADATA_SETTINGS_ADD += WSP

HOME_NETWORK_SETTINGS_ADD := GUIDE_SERVER
HOME_NETWORK_SETTINGS_ADD += PLANNER_SERVER
HOME_NETWORK_SETTINGS_ADD += REMOTE_UI
HOME_NETWORK_SETTINGS_ADD += HORIZONTAL_CONTENT_CLIENT
HOME_NETWORK_SETTINGS_ADD += MEDIA_RENDERER
HOME_NETWORK_SETTINGS_ADD += MS_SMOOTH_STREAMING

NETWORK_SETTINGS_ADD := CONFIGURE_LAN

USER_ACTIVITY_SETTINGS_ADD := AMS

VOD_SETTINGS_ADD := RTSP_OPEN_STREAM
VOD_SETTINGS_ADD += LIBRARY_IN_PPS

INTERNATIONALISATION_SETTINGS_ADD := EUROPEAN

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_LEGACY_LAYOUT
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_TIRESIAS_FONT
CUSTOMISATION_OPTIONS += PCAT_FAVOURITE_CHANNEL_PROPERTY
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/DVB_MH_HD_PVR.mk

# Adding specific value of NDS_VGV_PROJECT
NDS_VGV_PROJECT := get
