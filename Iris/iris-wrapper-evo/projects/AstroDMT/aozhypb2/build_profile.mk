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
# To reduce the system memory as DVR lite dunctionality not needed for this project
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

#################### IRIS LIVE SWTSP Specific Fix ##################
# DMT4 PACE platform descrambler should be connected in record TS channel to avoid
# complete greenish macro block issue in different channel change and signal loss scenarios.
ifneq ($(DRV_KERNEL_TYPE), PACE)
  # To enable SWTSP descrambler with playback chain
  IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN:=used
endif

# To enable decoder start after CA authorization
IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH:=used

# DMT4 platforms doesn't support AC3 decoding.
# configuring in PCM mode causes audio loss on next channel
# So Forced AC3 audio in Pass through mode
IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH:=used

# In chunk input mode playback on DMT4 platform, AC3 plus audio is not consumed
# by decoder, so this fix skips setting the AC3 plus PID.
# DMT4 platforms does not support AC3 plus so no AUDIO in this usecase is fine.
IRIS_LIVE_SWTSP_FIX_DDP:=used

# skip teletext configuration since "ENABLE_STB_TTXT_SUPPORT" not supported
IRIS_LIVE_FIX_AVOID_TTXT_CFG:=used

ifeq ($(DRV_KERNEL_TYPE), TMM)
  #NVRAM write call internally use eepromwrite thread and it is blocking the SWTSP injection thread.
  #To avoid the injection blocking, added sleep to complete the NVRAM write and start the live AV.
  IRIS_LIVE_FIX_NVRAM_CPU_SPIKE:=used
endif

# Driver thorws the video param change event with invalid ASPECT ratio on Caldero V3.
# So added fix to get proper Aspect ratio by throwing video param change event again with 50ms delay.
IRIS_LIVE_FIX_VIDEO_PARAMS:=used

# In DMT4 platform, PTS high field returned by driver has issues
IRIS_LIVE_PTS_HIGH_INVALID_HANDLING:=used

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
