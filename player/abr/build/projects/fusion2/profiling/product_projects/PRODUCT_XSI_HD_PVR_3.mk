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
#  File Name    :  PRODUCT_XSI_HD_PVR_3.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   for a STAR fully loaded build.
#
# RULE:
#
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: patilr $$Date: 2014/04/08 15:47:29 $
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
#  CUSTOMISATION_OPTIONS:            Fusion Foundation Function (FFF) List
#
#  <FFF>_SETTINGS:				 FFF settings list
#
##############################################################################
FUSION_PROFILE_OPTIONS_REMOVE := DRM
FUSION_PROFILE_OPTIONS_REMOVE += BLUETOOTH
FUSION_PROFILE_OPTIONS_REMOVE += INTERNATIONALISATION
FUSION_PROFILE_OPTIONS_REMOVE += NDS_SERIALIZATION
FUSION_PROFILE_OPTIONS_REMOVE += PANORAMA
FUSION_PROFILE_OPTIONS_REMOVE += AUTHENTICATION

DEFAULT_SETTINGS_REMOVE := USBTUNER_SUPPORTED
DEFAULT_SETTINGS_REMOVE += GRAPHICS_OPENGL_EGL
DEFAULT_SETTINGS_REMOVE += CAPTIONS_TELETEXT
DEFAULT_SETTINGS_REMOVE += FRONT_END_IPTV
DEFAULT_SETTINGS_REMOVE += WIFI_SUPPORTED
DEFAULT_SETTINGS_REMOVE += FRONT_END_SAT_SCR
DEFAULT_SETTINGS_REMOVE += PMON_DIAG_VIA_SERIAL

CA_VIDEOGUARD_SETTINGS_REMOVE := COPY_CONTROL_VIA_CCI

HEADEND_METADATA_SETTINGS_REMOVE := OIGC
HEADEND_METADATA_SETTINGS_REMOVE += CMDC_LEGACY

HOME_NETWORK_SETTINGS_REMOVE := HORIZONTAL_CONTENT_CLIENT
HOME_NETWORK_SETTINGS_REMOVE += PROXY_PROTOCOL_COMMUNICATION
HOME_NETWORK_SETTINGS_REMOVE += IGD_PORTMAPPING
HOME_NETWORK_SETTINGS_REMOVE += SHARED_PLANNER_SERVER
HOME_NETWORK_SETTINGS_REMOVE += SHARED_PLANNER_CLIENT
HOME_NETWORK_SETTINGS_REMOVE += MEDIA_SERVER
HOME_NETWORK_SETTINGS_REMOVE += STREAMING_SERVER
HOME_NETWORK_SETTINGS_REMOVE += TRANSCODING

METADATA_SETTINGS_REMOVE := SI_MHSI

PVR_SETTINGS_REMOVE := SIMPLE_REVIEW_BUFFER

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += GUIDE_BSKYB_FORMAT_LOGICAL_CHAN_NO
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_A
CUSTOMISATION_OPTIONS += SRM_USE_PI_SCHEDULE_FLAG_FOR_AVAILABILITY
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_LEGACY_LAYOUT
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_A
CUSTOMISATION_OPTIONS += MCM_PVR_RECORD_CA_HOLES  

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/XSI_HD_PVR.mk
