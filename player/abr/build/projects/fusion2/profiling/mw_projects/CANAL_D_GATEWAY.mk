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
#  File Name    :  CANAL_D_GATEWAY.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines 
#                  is identified by the variable 'NDS_MW_PROJECT'.
#
#				   This profile defines the major features that are required 
#				   in for a CANAL_D project.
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
FUSION_PROFILE_OPTIONS_ADD += HOME_NETWORK
FUSION_PROFILE_OPTIONS_ADD += INTERNATIONALISATION
FUSION_PROFILE_OPTIONS_ADD += DRM
FUSION_PROFILE_OPTIONS_ADD += USER_ACTIVITY
FUSION_PROFILE_OPTIONS_ADD += HEADEND_METADATA
FUSION_PROFILE_OPTIONS_ADD += PERSONALISATION_STORE
FUSION_PROFILE_OPTIONS_ADD += TARGETED_MESSAGING_SERVICE
FUSION_PROFILE_OPTIONS_ADD += NDS_SERIALIZATION
FUSION_PROFILE_OPTIONS_ADD += SDP
FUSION_PROFILE_OPTIONS_ADD += PDL
FUSION_PROFILE_OPTIONS_ADD += VOD
FUSION_PROFILE_OPTIONS_ADD += VWS
FUSION_PROFILE_OPTIONS_ADD += OSS_USE_DYNAMIC_LIB

DEFAULT_SETTINGS_ADD := CAPTIONS_TELETEXT_FULL_PAGE_ENGINE
DEFAULT_SETTINGS_ADD += CAPTIONS_DVB_SUBTITLES
DEFAULT_SETTINGS_ADD += CAROUSEL_MHC
DEFAULT_SETTINGS_ADD += CAROUSEL_MHC_CACHE
DEFAULT_SETTINGS_ADD += FRONT_END_SAT
DEFAULT_SETTINGS_ADD += FRONT_END_SAT_DISEQC
DEFAULT_SETTINGS_ADD += FRONT_END_DTT_INTERNAL
DEFAULT_SETTINGS_ADD += HEP
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS_CONFIG_2
DEFAULT_SETTINGS_ADD += SI_UPDATE_TASK_STANDARD
DEFAULT_SETTINGS_ADD += SI_SERVICE_SCAN_DVB_TRUSTED_NIT
DEFAULT_SETTINGS_ADD += HOTPLUG_SUPPORT
DEFAULT_SETTINGS_ADD += USB_SUPPORTED
DEFAULT_SETTINGS_ADD += WLM_SUPPORTED
DEFAULT_SETTINGS_ADD += WIFI_SUPPORTED
DEFAULT_SETTINGS_ADD += GRAPHICS_OPENGL_EGL

METADATA_SETTINGS_ADD := SI_MHSI
METADATA_SETTINGS_ADD += SI_IP_CMDC

PVR_SETTINGS_ADD := PIN_ON_SERVICE_BLOCKED_AT_RECORD_TIME
PVR_SETTINGS_ADD += ALLOW_REVIEW_BUFFER_FOR_NOT_RECORDABLE_CONTENT

HEADEND_METADATA_SETTINGS_ADD := CMDC_CMC
HEADEND_METADATA_SETTINGS_ADD += WSP

HOME_NETWORK_SETTINGS_ADD := GUIDE_SERVER
HOME_NETWORK_SETTINGS_ADD += PLANNER_SERVER
HOME_NETWORK_SETTINGS_ADD += REMOTE_UI
HOME_NETWORK_SETTINGS_ADD += MEDIA_RENDERER
HOME_NETWORK_SETTINGS_ADD += STREAMING_SERVER
HOME_NETWORK_SETTINGS_ADD += HORIZONTAL_CONTENT_CLIENT
HOME_NETWORK_SETTINGS_ADD += MS_SMOOTH_STREAMING
HOME_NETWORK_SETTINGS_ADD += TRANSCODING

DRM_SETTINGS_ADD := NDS
DRM_SETTINGS_ADD += VIDEOGUARD
DRM_SETTINGS_ADD += MS_PLAYREADY
DRM_SETTINGS_ADD += USE_DSAM

NETWORK_SETTINGS_ADD := CONFIGURE_LAN

PERSONALISATION_STORE_SETTINGS_ADD := SYNCHRONIZE_LOCAL_SETTINGS

VWS_SETTINGS_ADD := SGW_PROXY

USER_ACTIVITY_SETTINGS_ADD := AMS

TARGETED_MESSAGING_SERVICE_SETTINGS_ADD := PROFILE_BASED_ADDRESSING

SDP_SETTINGS_ADD := PPS

VOD_SETTINGS_ADD := LIBRARY_IN_PPS
VOD_SETTINGS_ADD += MS_SMOOTH_STREAMING

INTERNATIONALISATION_SETTINGS_ADD := EUROPEAN

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_LEGACY_LAYOUT
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += PCAT_FAVOURITE_CHANNEL_PROPERTY
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_D
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_TIRESIAS_FONT

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/DVB_MH_HD_PVR.mk

# Adding specific value of NDS_VGV_PROJECT
NDS_VGV_PROJECT := canald
