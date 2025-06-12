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
#  File Name    :  VGW_IPCLIENT.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   in for a VGW projects.
#
# RULE:
#
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: patilr $$Date: 2013/08/21 16:01:29 $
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
#  CUSTOMISATION_OPTIONS:
#
#  FUSION_PROFILE_OPTIONS_REMOVE:	   FFF defined in the base profile
#   								   but not used in this project
#  <FFF>_SETTINGS_REMOVE:			   FFF settings defined in the base profile
#   								   but not used in this project
#
##############################################################################
PROFILE_TYPE:=mw_project

FUSION_PROFILE_OPTIONS_ADD :=
FUSION_PROFILE_OPTIONS_ADD += AUTHENTICATION
FUSION_PROFILE_OPTIONS_ADD += DRM
FUSION_PROFILE_OPTIONS_ADD += HEADEND_METADATA
FUSION_PROFILE_OPTIONS_ADD += INTERNATIONALISATION
FUSION_PROFILE_OPTIONS_ADD += METADATA
FUSION_PROFILE_OPTIONS_ADD += NDS_SERIALIZATION
FUSION_PROFILE_OPTIONS_ADD += PVR
FUSION_PROFILE_OPTIONS_ADD += PANORAMA
FUSION_PROFILE_OPTIONS_ADD += PERSONALISATION_STORE
FUSION_PROFILE_OPTIONS_ADD += TARGETED_MESSAGING_SERVICE
FUSION_PROFILE_OPTIONS_ADD += USER_ACTIVITY
FUSION_PROFILE_OPTIONS_ADD += VOD

DEFAULT_SETTINGS_ADD := CAPTIONS_TELETEXT
DEFAULT_SETTINGS_ADD += CAPTIONS_TELETEXT_FULL_PAGE_ENGINE
DEFAULT_SETTINGS_ADD += CAPTIONS_DVB_SUBTITLES
DEFAULT_SETTINGS_ADD += CAROUSEL_DSMCC
DEFAULT_SETTINGS_ADD += FRONT_END_CABLE
DEFAULT_SETTINGS_ADD += FRONT_END_SAT
DEFAULT_SETTINGS_ADD += GRAPHICS_OPENGL_EGL
DEFAULT_SETTINGS_ADD += HEP
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS_CONFIG_2
DEFAULT_SETTINGS_ADD += POWER_SAVING_AUTO_POWER_DOWN
DEFAULT_SETTINGS_ADD += PARENTAL_CONTROL_REFERENCE_HISTORY
DEFAULT_SETTINGS_ADD += SOFTWARE_DOWNLOAD_DVB_SSU
DEFAULT_SETTINGS_ADD += SI_UPDATE_TASK_STANDARD
DEFAULT_SETTINGS_ADD += SI_SERVICE_SCAN_DVB_TRUSTED_NIT
DEFAULT_SETTINGS_ADD += SERIES_LINK_EVENTS_PRE_SIGNUP_START_TIME
DEFAULT_SETTINGS_ADD += USB_SUPPORTED

METADATA_SETTINGS_ADD :=SI_ATSC
METADATA_SETTINGS_ADD += SI_DVB_MH_UPDATE_CAROUSEL

AUTHENTICATION_SETTINGS_ADD:= NDS_SAC

PVR_SETTINGS_ADD := DYNAMIC_CATALOG_FILTER_SUPPORTED
PVR_SETTINGS_ADD += MARK_EVENTS_IN_MANUAL_RECORDING_AS_BOOKED
PVR_SETTINGS_ADD += PIN_ON_SERVICE_BLOCKED_AT_RECORD_TIME
PVR_SETTINGS_ADD += RETAIN_INFORMATION_ON_DELETED_BOOKINGS
PVR_SETTINGS_ADD += SIMPLE_REVIEW_BUFFER
PVR_SETTINGS_ADD += SEARCH_IN_PPS

USER_ACTIVITY_SETTINGS_ADD := AMS

HEADEND_METADATA_SETTINGS_ADD := CMDC_CMC
HEADEND_METADATA_SETTINGS_ADD += WSP

HOME_NETWORK_SETTINGS_ADD := GUIDE_CLIENT
HOME_NETWORK_SETTINGS_ADD += PLANNER_CLIENT
HOME_NETWORK_SETTINGS_ADD += STREAMING_CLIENT
HOME_NETWORK_SETTINGS_ADD += MEDIA_RENDERER
HOME_NETWORK_SETTINGS_ADD += REMOTE_UI

VOD_SETTINGS_ADD := SSP_RTSP
VOD_SETTINGS_ADD += LIBRARY_IN_PPS

DRM_SETTINGS_ADD := NDS
DRM_SETTINGS_ADD += VIDEOGUARD

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_D
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/IP_CLIENT.mk

# Adding specific value of NDS_VGV_PROJECT
NDS_VGV_PROJECT := vgw
