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
#  File Name    :  UPC_INTERACTIVE_X.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   in for a UPC project.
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
FUSION_PROFILE_OPTIONS_ADD += HOME_NETWORK
FUSION_PROFILE_OPTIONS_ADD += PANORAMA
FUSION_PROFILE_OPTIONS_ADD += USER_ACTIVITY
FUSION_PROFILE_OPTIONS_ADD += HEADEND_METADATA
FUSION_PROFILE_OPTIONS_ADD += INTERNATIONALISATION
FUSION_PROFILE_OPTIONS_ADD += PERSONALISATION_STORE
FUSION_PROFILE_OPTIONS_ADD += DRM
FUSION_PROFILE_OPTIONS_ADD += TARGETED_MESSAGING_SERVICE
FUSION_PROFILE_OPTIONS_ADD += VOD
FUSION_PROFILE_OPTIONS_ADD += APP_MGMT
FUSION_PROFILE_OPTIONS_ADD += SDP
FUSION_PROFILE_OPTIONS_ADD += OSS_USE_DYNAMIC_LIB

DEFAULT_SETTINGS_ADD := CAPTIONS_DVB_SUBTITLES
DEFAULT_SETTINGS_ADD += CAPTIONS_TELETEXT
DEFAULT_SETTINGS_ADD += CAROUSEL_DSMCC
DEFAULT_SETTINGS_ADD += FRONT_END_CABLE
DEFAULT_SETTINGS_ADD += FRONT_END_SAT
DEFAULT_SETTINGS_ADD += FRONT_END_SAT_DISEQC
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS_CONFIG_2
DEFAULT_SETTINGS_ADD += USB_SUPPORTED
DEFAULT_SETTINGS_ADD += SI_UPDATE_TASK_STANDARD
DEFAULT_SETTINGS_ADD += SI_SERVICE_SCAN_DVB_TRUSTED_NIT
DEFAULT_SETTINGS_ADD += NETWORK_GATEWAY_INTERFACE
DEFAULT_SETTINGS_ADD += GRAPHICS_OPENGL_EGL

PVR_SETTINGS_ADD := EXTERNAL_DISK
PVR_SETTINGS_ADD += MARK_EVENTS_IN_MANUAL_RECORDING_AS_BOOKED
PVR_SETTINGS_ADD += PIN_ON_SERVICE_BLOCKED_AT_RECORD_TIME
PVR_SETTINGS_ADD += PERSISTENT_REVIEW_BUFFER
PVR_SETTINGS_ADD += ALLOW_REVIEW_BUFFER_FOR_NOT_RECORDABLE_CONTENT

HOME_NETWORK_SETTINGS_ADD := GUIDE_SERVER
HOME_NETWORK_SETTINGS_ADD += PLANNER_SERVER
HOME_NETWORK_SETTINGS_ADD += HORIZONTAL_CONTENT_CLIENT
HOME_NETWORK_SETTINGS_ADD += REMOTE_UI
HOME_NETWORK_SETTINGS_ADD += MEDIA_RENDERER
HOME_NETWORK_SETTINGS_ADD += MEDIA_SERVER_XBMC

NETWORK_SETTINGS_ADD := CONFIGURE_LAN

USER_ACTIVITY_SETTINGS_ADD := AMS

HEADEND_METADATA_SETTINGS_ADD := CMDC_LEGACY
HEADEND_METADATA_SETTINGS_ADD += WSP

INTERNATIONALISATION_SETTINGS_ADD := EUROPEAN

VOD_SETTINGS_ADD := RTSP
VOD_SETTINGS_ADD += LIBRARY_IN_PPS

APP_MGMT_SETTINGS_ADD := SIGNAL_ETV_IOT
APP_MGMT_SETTINGS_ADD += SIGNAL_24_7_PAIT

DRM_SETTINGS_ADD := NDS

SDP_SETIINGS_ADD := PPS

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_D
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += PCAT_FAVOURITE_CHANNEL_PROPERTY
CUSTOMISATION_OPTIONS += PCAT_GERMAN_SORT_ORDER
CUSTOMISATION_OPTIONS += PCAT_DISABLE_AUTO_DISK_SPACE_MANAGEMENT
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION
CUSTOMISATION_OPTIONS += UPC_VOD_LIBRARY_MIGRATION

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/DVB_MH_HD_PVR.mk

# Adding specific value of NDS_VGV_PROJECT
NDS_VGV_PROJECT := upc
