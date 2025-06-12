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
#  File Name    :  SKIT_HD_PVR.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   in for a SKIT project.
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
#  CUSTOM_PROFILE_OPTIONS:              Fusion Foundation Function (FFF) List
#
#  <FFF>_SETTINGS:						FFF settings list
#
##############################################################################
PROFILE_TYPE:=mw_project

FUSION_PROFILE_OPTIONS_ADD :=
FUSION_PROFILE_OPTIONS_ADD += APP_MGMT
FUSION_PROFILE_OPTIONS_ADD += AUTHENTICATION
FUSION_PROFILE_OPTIONS_ADD += LEGACY
FUSION_PROFILE_OPTIONS_ADD += PDL
FUSION_PROFILE_OPTIONS_ADD += NDS_SERIALIZATION
FUSION_PROFILE_OPTIONS_ADD += USER_ACTIVITY
FUSION_PROFILE_OPTIONS_ADD += HEADEND_METADATA
FUSION_PROFILE_OPTIONS_ADD += HOME_NETWORK

DEFAULT_SETTINGS_ADD :=
DEFAULT_SETTINGS_ADD += CAROUSEL_MHC
DEFAULT_SETTINGS_ADD += FRONT_END_SAT_DISEQC
DEFAULT_SETTINGS_ADD += FRONT_END_SAT_SMATV
DEFAULT_SETTINGS_ADD += FRONT_END_SAT_SCANNING
DEFAULT_SETTINGS_ADD += FRONT_END_DTT_USB
DEFAULT_SETTINGS_ADD += IPPV
DEFAULT_SETTINGS_ADD += SOFTWARE_DOWNLOAD_OTV
DEFAULT_SETTINGS_ADD += WLM_SUPPORTED
DEFAULT_SETTINGS_ADD += POWER_SAVING_AUTO_POWER_DOWN
DEFAULT_SETTINGS_ADD += SERIES_LINK_EVENTS_PRE_SIGNUP_START_TIME
DEFAULT_SETTINGS_ADD += HOTPLUG_SUPPORT
DEFAULT_SETTINGS_ADD += USB_SUPPORTED
DEFAULT_SETTINGS_ADD += USBTUNER_SUPPORTED

AUTHENTICATION_SETTINGS_ADD := NDS_SAC
AUTHENTICATION_SETTINGS_ADD += USE_DSAM

LEGACY_SETTINGS_ADD := MIGRATION

PVR_SETTINGS_ADD := CLASSIC_REVIEW_BUFFER

HOME_NETWORK_SETTINGS_ADD := ABR_STREAMING
HOME_NETWORK_SETTINGS_ADD += PLANNER_SERVER
HOME_NETWORK_SETTINGS_ADD += MEDIA_RENDERER
HOME_NETWORK_SETTINGS_ADD += REMOTE_UI

NETWORK_SETTINGS_ADD := CONFIGURE_LAN

PDL_SETTINGS_ADD := NDS_SECURE_AUTH

USER_ACTIVITY_SETTINGS_ADD := BARB

HEADEND_METADATA_SETTINGS_ADD := CMDC_CMC

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += LEGACY_MIGRATION_SKIT_TO_FUSION
CUSTOMISATION_OPTIONS += GUIDE_SKIT_SUBSCRIBER_PROPERTIES_USED
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_C
CUSTOMISATION_OPTIONS += SRM_USE_PI_SCHEDULE_FLAG_FOR_AVAILABILITY
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_A
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_LEGACY_LAYOUT
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_TIRESIAS_FONT

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/XSI_HD_PVR.mk

# Adding specific value of NDS_VGV_PROJECT
NDS_VGV_PROJECT := skit
