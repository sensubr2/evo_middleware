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
#  File Name    :  FREADY_NOCA_SAT.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines 
#                  is identified by the variable 'NDS_MW_PROJECT'.
#
#				   This profile defines the major features that are required 
#				   in for a SUNRISE project.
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
FUSION_PROFILE_OPTIONS_ADD += SHARED_PLANNER
FUSION_PROFILE_OPTIONS_ADD += USER_ACTIVITY

DEFAULT_SETTINGS_ADD += FRONT_END_CABLE
DEFAULT_SETTINGS_ADD += FRONT_END_SAT
DEFAULT_SETTINGS_ADD += FRONT_END_SAT_DISEQC
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS_CONFIG_1
DEFAULT_SETTINGS_ADD += USB_SUPPORTED
DEFAULT_SETTINGS_ADD += SI_UPDATE_TASK_LEGACY
DEFAULT_SETTINGS_ADD += SI_SERVICE_SCAN_DVB_UNTRUSTED_NIT

PVR_SETTINGS_ADD += MARK_EVENTS_IN_MANUAL_RECORDING_AS_BOOKED
PVR_SETTINGS_ADD += PIN_ON_SERVICE_BLOCKED_AT_RECORD_TIME
PVR_SETTINGS_ADD += ALLOW_REVIEW_BUFFER_FOR_NOT_RECORDABLE_CONTENT

SHARED_PLANNER_SETTINGS_ADD := CLIENT
SHARED_PLANNER_SETTINGS_ADD += SERVER

HOME_NETWORK_SETTINGS_ADD += GUIDE_SERVER
HOME_NETWORK_SETTINGS_ADD += PLANNER_SERVER
HOME_NETWORK_SETTINGS_ADD += STREAMING_SERVER

USER_ACTIVITY_SETTINGS_ADD := AMS

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_B
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += PCAT_GERMAN_SORT_ORDER
CUSTOMISATION_OPTIONS += PCAT_FAVOURITE_CHANNEL_PROPERTY
CUSTOMISATION_OPTIONS += PCAT_DISABLE_AUTO_DISK_SPACE_MANAGEMENT
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/DVB_MH_HD_PVR.mk
