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
#  File Name    :  SKYNZ_HD_PVR.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   in for a SKYNZ project.
#
# RULE:
#
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: patilr $$Date: 2013/06/25 11:47:29 $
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
FUSION_PROFILE_OPTIONS_ADD += LEGACY
FUSION_PROFILE_OPTIONS_ADD += PDL
FUSION_PROFILE_OPTIONS_ADD += USER_ACTIVITY
FUSION_PROFILE_OPTIONS_ADD += HEADEND_METADATA
FUSION_PROFILE_OPTIONS_ADD += HOME_NETWORK

DEFAULT_SETTINGS_ADD :=
DEFAULT_SETTINGS_ADD += CAROUSEL_MHC
DEFAULT_SETTINGS_ADD += CALLBACK_PSTN
DEFAULT_SETTINGS_ADD += FRONT_END_SAT_SCANNING 
DEFAULT_SETTINGS_ADD += IPPV
DEFAULT_SETTINGS_ADD += SOFTWARE_DOWNLOAD_OTV
DEFAULT_SETTINGS_ADD += POWER_SAVING_AUTO_POWER_DOWN
DEFAULT_SETTINGS_ADD += SERIES_LINK_EVENTS_PRE_SIGNUP_START_TIME
DEFAULT_SETTINGS_ADD += HOTPLUG_SUPPORT
DEFAULT_SETTINGS_ADD += USB_SUPPORTED
DEFAULT_SETTINGS_ADD += WLM_SUPPORTED

LEGACY_SETTINGS_ADD := MIGRATION

PVR_SETTINGS_ADD := CLASSIC_REVIEW_BUFFER

HOME_NETWORK_SETTINGS_ADD := PLANNER_SERVER
HOME_NETWORK_SETTINGS_ADD += MEDIA_RENDERER

PDL_SETTINGS_ADD := NDS_SECURE_AUTH
PDL_SETTINGS_ADD += SUPPORT_REMOTE_BOOKING_EMM

NETWORK_SETTINGS_ADD := CONFIGURE_LAN

USER_ACTIVITY_SETTINGS_ADD := AMS
USER_ACTIVITY_SETTINGS_ADD += ATR
USER_ACTIVITY_SETTINGS_ADD += SSP

CA_VIDEOGUARD_SETTINGS_ADD := COPY_CONTROL_VIA_CCI

HEADEND_METADATA_SETTINGS_ADD := CMDC_CMC

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += LEGACY_MIGRATION_SNZ_TO_FUSION
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_C
CUSTOMISATION_OPTIONS += SRM_USE_PI_SCHEDULE_FLAG_FOR_AVAILABILITY
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_A
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_LEGACY_LAYOUT
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_TIRESIAS_FONT

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/XSI_HD_PVR.mk

# Adding specific value of NDS_VGV_PROJECT
NDS_VGV_PROJECT := skynz