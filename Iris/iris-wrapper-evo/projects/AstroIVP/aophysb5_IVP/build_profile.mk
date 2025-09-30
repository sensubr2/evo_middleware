#############################################################################
#  Copyright (c) 2023  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  defines.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define compiler options
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_CC_DEFINES Exported project specific compiler defines
#
##############################################################################

################## IRIS LIVE Layer ####################
# To enable IRIS SWTSP Support
IRIS_LIVE_SWTSP:=used

# To enable PMT Cache Support
IRIS_LIVE_PMT_CACHE:=used

#################### IRIS DATA Layer ##################
# To enable PDT Support
IRIS_DATA:=used

# REASON FOR ENABLING:
#  => ASTRO platforms already deployed with dedicated xconn based optimised SCD.
#     To avoid any differences from DAI 1.0 integration, enabling this feature.
IRIS_DATA_FILTER_ON_SCD_XCONN:=used

#Since RNC is removed, IRIS_DATA_TMS_PAM define is not anymore should be used

################## IRIS LIVE Fixes ####################
# To configure CM channel lower path to remux to get clear content
IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL:=used

# By default, SHIM drops FRAME_PRESENTED if PARAMETER_CHANGE event not received.
# But DMT6 platforms do not send PARAMETER_CHANGE in some cases such as tune
# to unauthorised service and back to previous good service resulting in blank.
# To resolve this, adding below define which will disable the drop FRAME_PRESENTED logic in SHIM.
IRIS_LIVE_FIX_FRAME_PRESENT_BEFORE_PARAMS_UPDATE:=used

#################### IRIS EPG Features ##################
# To restrict user from changing audio,subtitles during Ad Substitution
IRIS_RESTRICTIONS:=used

# To enable IRIS DIAGNOSTICS screen
IRIS_SCREEN:=used

# To enable IRIS PROBE screen
IRIS_SCREEN_PROBE:=used

#To Enable IRIS Split Arch
IRIS_CLIENT_PLUGIN_ARCH:=used

#To Enable IRIS_HYBRID_MODE=used when hybrid mode is fully supported
ifeq ($(strip $(IRIS_HYBRID_MODE)), used)
    IRIS_IP_SUPPORT:=used
    ENABLE_IRIS_MPL_HTTP_WRAPPER:=used
    ENABLE_IRIS_MPL_XML_PARSER:=used
endif

#Flash Filesystem MPL Wrapper Defines (This requires storage_utils to be compiled as part of middleware code)
IRIS_FLASH_FS_SUPPORT:=used

#unchecked smartcard number to using UUID generation
IRIS_UUID_WITH_UNCHECKED_CARD:=used
