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

# To avoid multiple time AV component stop start during channel change when PMT caching is enabled.
IRIS_PMT_CACHE_AVOID_MULTI_TUNE_NOTIFICATION:=used

#################### IRIS DATA Layer ##################
# To enable PDT Support
IRIS_DATA:=used

# REASON FOR ENABLING:
#  => ASTRO platforms already deployed with dedicated xconn based optimised SCD.
#     To avoid any differences from DAI 1.0 integration, enabling this feature.
IRIS_DATA_FILTER_ON_SCD_XCONN:=used

# To enable SCD via remux Support
# REASON TO ENABLE:
#   =>This platforms has performance issue(High CPU consumption) with ESFILTER SCD acquisition.
IRIS_DATA_VIA_REMUX:=used

#Since RNC is removed, IRIS_DATA_TMS_PAM define is not anymore should be used

# This define is used to enable/disable IP Adaptor for RNC.
# Also to enable/disable the NS_INIT as part of IRIS.
# This replaces DAI-SDK handling under DISABLE_NS_INIT_FOR_DAI_SDK & DISABLE_NETWORK_SUPPORT for IRIS.
IRIS_DATA_TMS_PAM_DISABLE_IP:=used

#################### IRIS LIVE SWTSP Specific Fix ##################
# To enable decoder start after CA autherization
IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH:=used

# To Avoid the decoder start before the clock primed event
IRIS_LIVE_CLOCK_SYNC_PRIMED_HANDLING:=used

#################### IRIS EPG Features ##################
# To restrict user from changing audio,subtitles during Ad Substitution
IRIS_RESTRICTIONS:=used

# To enable IRIS DIAGNOSTICS screen
IRIS_SCREEN:=used

# To enable IRIS PROBE screen
IRIS_SCREEN_PROBE:=used


#################### IRIS Performance Fixes ##################
# To improve boot up performance & Hang up issue.
IRIS_FIX_KTHREAD_BOOSTER_SUPPORT:=used

#To Enable IRIS Split Arch
IRIS_CLIENT_PLUGIN_ARCH:=used
