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
#  File Name    :  BSKYB_HD_PVR.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   in for a DARWIN project.
#
# RULE:
#
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: patilr $$Date: 2013/02/20 15:47:29 $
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
PROFILE_TYPE:=mw_project

FUSION_PROFILE_OPTIONS_ADD :=
FUSION_PROFILE_OPTIONS_ADD += APP_MGMT
FUSION_PROFILE_OPTIONS_ADD += AUTHENTICATION
FUSION_PROFILE_OPTIONS_ADD += DYNAMIC_TSA
FUSION_PROFILE_OPTIONS_ADD += BDL
FUSION_PROFILE_OPTIONS_ADD += HEADEND_METADATA
FUSION_PROFILE_OPTIONS_ADD += HOME_NETWORK
FUSION_PROFILE_OPTIONS_ADD += PDL
FUSION_PROFILE_OPTIONS_ADD += TARGETED_MESSAGING_SERVICE
FUSION_PROFILE_OPTIONS_ADD += USER_ACTIVITY

DEFAULT_SETTINGS_ADD :=
DEFAULT_SETTINGS_ADD += CALLBACK_PSTN
DEFAULT_SETTINGS_ADD += CAROUSEL_OTV
DEFAULT_SETTINGS_ADD += CAROUSEL_MHC
DEFAULT_SETTINGS_ADD += FRONT_END_SAT_SCR
DEFAULT_SETTINGS_ADD += FRONT_END_DTT_USB
DEFAULT_SETTINGS_ADD += IPPV
DEFAULT_SETTINGS_ADD += USB_SUPPORTED
DEFAULT_SETTINGS_ADD += USBTUNER_SUPPORTED
DEFAULT_SETTINGS_ADD += HOTPLUG_SUPPORT
DEFAULT_SETTINGS_ADD += WIFI_SUPPORTED
DEFAULT_SETTINGS_ADD += WLM_SUPPORTED
DEFAULT_SETTINGS_ADD += SOFTWARE_DOWNLOAD_OTV

CA_VIDEOGUARD_SETTINGS_ADD := WATERSHED

PVR_SETTINGS_ADD := CLASSIC_REVIEW_BUFFER

USER_ACTIVITY_SETTINGS_ADD := SSP
USER_ACTIVITY_SETTINGS_ADD += BARB

HEADEND_METADATA_SETTINGS_ADD := OIGC

HOME_NETWORK_SETTINGS_ADD := PLANNER_SERVER
HOME_NETWORK_SETTINGS_ADD += MEDIA_RENDERER
HOME_NETWORK_SETTINGS_ADD += REMOTE_UI

NETWORK_SETTINGS_ADD := CONFIGURE_LAN

AUTHENTICATION_SETTINGS_ADD := NDS_SAC

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += BSKYB_SUPPORT_HEP_WITH_OIG
CUSTOMISATION_OPTIONS += GUIDE_BSKYB_SUBSCRIBER_PROPERTIES_USED
CUSTOMISATION_OPTIONS += GUIDE_BSKYB_FORMAT_LOGICAL_CHAN_NO
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_A
CUSTOMISATION_OPTIONS += SRM_USE_PI_SCHEDULE_FLAG_FOR_AVAILABILITY
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_LEGACY_LAYOUT
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_A
CUSTOMISATION_OPTIONS += PLAYER_REMOTE_UI_HTTP
CUSTOMISATION_OPTIONS += MCM_PVR_RECORD_CA_HOLES
CUSTOMISATION_OPTIONS += GFX_IMAGE_MPEG_ENABLE

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/XSI_HD_PVR.mk

# Adding specific value of NDS_VGV_PROJECT
NDS_VGV_PROJECT := darwin
