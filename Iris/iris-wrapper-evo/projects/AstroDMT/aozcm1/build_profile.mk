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
IRIS_LIVE_SWTSP :=used

# To enable PMT Cache Support
IRIS_LIVE_PMT_CACHE :=used

# To avoid multiple AV component stop start during channel change when PMT caching is enabled.
IRIS_PMT_CACHE_AVOID_MULTI_TUNE_NOTIFICATION:=used

#################### IRIS DATA Layer ##################
# To enable PDT Support
IRIS_DATA :=used

#Since RNC is removed, IRIS_DATA_TMS_PAM define is not anymore should be used

# This define is used to enable/disable IP Adaptor for RNC.
# Also to enable/disable the NS_INIT as part of IRIS.
# This replaces DAI-SDK handling under DISABLE_NS_INIT_FOR_DAI_SDK & DISABLE_NETWORK_SUPPORT for IRIS.
IRIS_DATA_TMS_PAM_DISABLE_IP:=used

#################### IRIS LIVE SWTSP Specific Fix ##################

# To enable SWTSP descrambler with playback chain
IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN :=used

# To enable decoder start after CA autherization
IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH :=used

# For MTK driver, need to configure the defined private stream type to collect the valid SCD data from driver.
# MPEG_PRIVATE_STREAM_TYPE - 0x06
IRIS_DATA_USE_PRIVATE_STREAM:=used

# Driver throws the video param change event with invalid ASPECT ratio on Caldero V3.
# So added fix to get proper Aspect ratio by throwing video param change event again with 50ms delay.
IRIS_LIVE_FIX_VIDEO_PARAMS:=used

# By default, SHIM drops FRAME_PRESENTED if PARAMETER_CHANGE event not received.
# But DMT6 platforms do not send PARAMETER_CHANGE in some cases such as tune
# to unauthorised service and back to previous good service resulting in blank.
# To resolve this, adding below define which will disable the drop FRAME_PRESENTED logic in SHIM.
IRIS_LIVE_FIX_FRAME_PRESENT_BEFORE_PARAMS_UPDATE:=used

# Added support for switching device chain between H/W and DAI SW Live chain based on DAI service status.
# HDZapper V3 MTK platform has only two tschannel with fixed functionality. One for playback(TSCHANNEL0) and another for record(TSCHANNEL1).
# These functionality can't be changed due to driver restriction. So demux selection has to happen between DAI and nonDAI services.
# For that xonnection has create and configure on every channel change.
IRIS_LIVE_FIX_DEMUX_SWITCH_ON_ZAP:=used

# Avoid live sharing with existing scd for demux selection
IRIS_LIVE_FIX_AVOID_SHARING_OF_SCD_DEMUX:=used

# To fix Video freeze when change the scrambled subtitle.
IRIS_LIVE_FIX_DYNAMIC_SUBT_WA:=used

#To fix video corrupted isusue when switched from 1920 X 1020 to 704 X 576 services no av in random service.
IRIS_LIVE_FIX_FORCE_CODEC_CONFIGURUE:=used

# To enable live sharing remux feature. live and scd ts packet will be collected from single remux
IRIS_DATA_VIA_LIVE_SHARING_REMUX:=used

IRIS_DATA_FILTER_ON_SCD_XCONN:=used

#################### IRIS EPG Features ##################
# To restrict user from changing audio,subtitles during Ad Substitution
IRIS_RESTRICTIONS:=used

# To enable IRIS DIAGNOSTICS screen
IRIS_SCREEN:=used

# To enable IRIS PROBE screen
IRIS_SCREEN_PROBE:=used

#################### IRIS Performance Fixes ##################

# To improve boot up and channel hop performance
IRIS_FIX_OPEN_FILTER_MONITORING:=used

#To Enable IRIS Split Arch
IRIS_CLIENT_PLUGIN_ARCH:=used

