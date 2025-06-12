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
#  File Name    :  SOLAR_CLIENT.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   in for an SOLAR  project.
#
# RULE:
#
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: patilr $$Date: 2012/10/22 15:47:29 $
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
FUSION_PROFILE_OPTIONS_ADD += PVR

DEFAULT_SETTINGS_ADD := CAPTIONS_TELETEXT_FULL_PAGE_ENGINE
DEFAULT_SETTINGS_ADD += CAROUSEL_DSMCC
DEFAULT_SETTINGS_ADD += PARENTAL_CONTROL_REFERENCE_HISTORY
DEFAULT_SETTINGS_ADD += SERIES_LINK_EVENTS_PRE_SIGNUP_START_TIME
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS
DEFAULT_SETTINGS_ADD += IP_SECURE_SOCKETS_CONFIG_1
DEFAULT_SETTINGS_ADD += POWER_SAVING_AUTO_POWER_DOWN
DEFAULT_SETTINGS_ADD += USB_SUPPORTED
DEFAULT_SETTINGS_ADD += SI_UPDATE_TASK_STANDARD
DEFAULT_SETTINGS_ADD += FRONT_END_CABLE
DEFAULT_SETTINGS_ADD += FRONT_END_SAT
DEFAULT_SETTINGS_ADD += GRAPHICS_OPENGL_EGL

HOME_NETWORK_SETTINGS_ADD := ABR_STREAMING

PVR_SETTINGS_ADD := SIMPLE_REVIEW_BUFFER
PVR_SETTINGS_ADD += RETAIN_INFORMATION_ON_DELETED_BOOKINGS

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/IP_CLIENT.mk


