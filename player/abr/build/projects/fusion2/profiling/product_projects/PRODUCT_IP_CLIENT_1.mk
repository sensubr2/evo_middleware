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
#  File Name    :  PRODUCT_IP_CLIENT_1.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   for a IP_CLIENT product.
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
#  CUSTOMISATION_OPTIONS:              Fusion Foundation Function (FFF) List
#
#  <FFF>_SETTINGS:						FFF settings list
#
##############################################################################
FUSION_PROFILE_OPTIONS_REMOVE := DRM
FUSION_PROFILE_OPTIONS_REMOVE += BLUETOOTH
FUSION_PROFILE_OPTIONS_REMOVE += DYNAMIC_TSA
FUSION_PROFILE_OPTIONS_REMOVE += LEGACY
FUSION_PROFILE_OPTIONS_REMOVE += AUTHENTICATION
FUSION_PROFILE_OPTIONS_REMOVE += PDL
FUSION_PROFILE_OPTIONS_REMOVE += NAGRA_NDS_SERIALIZATION

DEFAULT_SETTINGS_REMOVE := SOFTWARE_DOWNLOAD_DVB_SSU
DEFAULT_SETTINGS_REMOVE += CAROUSEL_MHC
DEFAULT_SETTINGS_REMOVE += CAROUSEL_OTV
DEFAULT_SETTINGS_REMOVE += GRAPHICS_OPENGL_EGL
DEFAULT_SETTINGS_REMOVE += PMON_DIAG_VIA_SERIAL
DEFAULT_SETTINGS_REMOVE += FRONT_END_IPTV
DEFAULT_SETTINGS_REMOVE += SI_UPDATE_TASK_LEGACY
DEFAULT_SETTINGS_REMOVE += SI_SERVICE_SCAN_DVB_TRUSTED_NIT
DEFAULT_SETTINGS_REMOVE += SI_SERVICE_SCAN_DVB_UNTRUSTED_NIT
DEFAULT_SETTINGS_REMOVE += SERIES_IMPLICIT_SERIES_DELETION
DEFAULT_SETTINGS_REMOVE += SOFTWARE_DOWNLOAD_OTV
DEFAULT_SETTINGS_REMOVE += SOFTWARE_DOWNLOAD_NETWORK
DEFAULT_SETTINGS_REMOVE += WIFI_SUPPORTED

METADATA_SETTINGS_REMOVE := SI_DVB_MH_UPDATE_CAROUSEL
METADATA_SETTINGS_REMOVE += SI_XSI_SSR

HEADEND_METADATA_SETTINGS_REMOVE += CMDC_LEGACY

HOME_NETWORK_SETTINGS_REMOVE := PROXY_PROTOCOL_COMMUNICATION
HOME_NETWORK_SETTINGS_REMOVE += PLANNER_CLIENT
HOME_NETWORK_SETTINGS_REMOVE += GUIDE_CLIENT
HOME_NETWORK_SETTINGS_REMOVE += HORIZONTAL_CONTENT_CLIENT
HOME_NETWORK_SETTINGS_REMOVE += IGD_PORTMAPPING

PVR_SETTINGS_REMOVE := CLASSIC_REVIEW_BUFFER

TARGETED_MESSAGING_SERVICE_SETTINGS_REMOVE := PROFILE_BASED_ADDRESSING

# SSP in UAM needs darwin-based VGV
CA_VIDEOGUARD_SETTINGS_REMOVE += PARENTAL_RESTRICT

USER_ACTIVITY_SETTINGS_REMOVE := SSP

CUSTOMISATION_OPTIONS :=
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_B
CUSTOMISATION_OPTIONS += AEM_WORKPACKAGE_877_TRANSITION
CUSTOMISATION_OPTIONS += PCAT_GERMAN_SORT_ORDER
CUSTOMISATION_OPTIONS += PCAT_FAVOURITE_CHANNEL_PROPERTY
CUSTOMISATION_OPTIONS += PCAT_DISABLE_AUTO_DISK_SPACE_MANAGEMENT
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_B
CUSTOMISATION_OPTIONS += PLAYER_GERMAN_MARKET_CUSTOM_AUDIO_SELECTION

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/IP_CLIENT.mk
