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
#  File Name    :  BSKYB_IPCLIENT.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'profile' to build with its associated defines
#                  is identified by the variable 'FUSION_PROFILE'.
#
#				   This profile defines the major features that are required
#				   in for a BSKYB_IPCLIENT project.
#
# RULE:
#
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: patilr $$Date: 2013/10/11 13:47:29 $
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
FUSION_PROFILE_OPTIONS_ADD += DRM
FUSION_PROFILE_OPTIONS_ADD += BLUETOOTH
FUSION_PROFILE_OPTIONS_ADD += HOME_NETWORK
FUSION_PROFILE_OPTIONS_ADD += HEADEND_METADATA
FUSION_PROFILE_OPTIONS_ADD += METADATA
FUSION_PROFILE_OPTIONS_ADD += PDL
FUSION_PROFILE_OPTIONS_ADD += PVR
FUSION_PROFILE_OPTIONS_ADD += VIDEOGUARD_NOTIFY
   
DEFAULT_SETTINGS_ADD := 
DEFAULT_SETTINGS_ADD += CAROUSEL_MHC
DEFAULT_SETTINGS_ADD += CAROUSEL_OTV
DEFAULT_SETTINGS_ADD += SOFTWARE_DOWNLOAD_OTV
DEFAULT_SETTINGS_ADD += SOFTWARE_DOWNLOAD_NETWORK
DEFAULT_SETTINGS_ADD += HOTPLUG_SUPPORT
DEFAULT_SETTINGS_ADD += USB_SUPPORTED
DEFAULT_SETTINGS_ADD += GRAPHICS_OPENGL_EGL
DEFAULT_SETTINGS_ADD += NETWORK_GATEWAY_INTERFACE
DEFAULT_SETTINGS_ADD += SI_UPDATE_TASK_STANDARD
DEFAULT_SETTINGS_ADD += SERIES_IMPLICIT_SERIES_DELETION

BLUETOOTH_SETTINGS_ADD := USERINPUT
   
DRM_SETTINGS_ADD := NDS
DRM_SETTINGS_ADD += VIDEOGUARD
DRM_SETTINGS_ADD += USE_DSAM
 
HOME_NETWORK_SETTINGS_ADD := STREAMING_CLIENT
HOME_NETWORK_SETTINGS_ADD += ABR_STREAMING
HOME_NETWORK_SETTINGS_ADD += GUIDE_CLIENT
HOME_NETWORK_SETTINGS_ADD += PLANNER_CLIENT
HOME_NETWORK_SETTINGS_ADD += PROXY_PROTOCOL_COMMUNICATION
HOME_NETWORK_SETTINGS_ADD += MEDIA_RENDERER
HOME_NETWORK_SETTINGS_ADD += REMOTE_UI

HEADEND_METADATA_SETTINGS_ADD := OIGC

METADATA_SETTINGS_ADD := SI_XSI_SSR

PVR_SETTINGS_ADD += SIMPLE_REVIEW_BUFFER
    
CUSTOMISATION_OPTIONS := 
CUSTOMISATION_OPTIONS += GUIDE_BSKYB_FORMAT_LOGICAL_CHAN_NO
CUSTOMISATION_OPTIONS += GUIDE_BSKYB_SUBSCRIBER_PROPERTIES_USED
CUSTOMISATION_OPTIONS += SRM_ELEMENTARY_STREAMS_SELECTION_A
CUSTOMISATION_OPTIONS += SRM_USE_PI_SCHEDULE_FLAG_FOR_AVAILABILITY
CUSTOMISATION_OPTIONS += CAPTION_TELETEXT_LEGACY_LAYOUT
CUSTOMISATION_OPTIONS += PLAYER_PIN_HANDLING_A

include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/IP_CLIENT.mk

# Adding specific value of NDS_VGV_PROJECT
NDS_VGV_PROJECT := darwin
