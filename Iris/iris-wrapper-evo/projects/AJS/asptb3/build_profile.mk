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

# To enable IRIS SWESP Support
IRIS_LIVE_SWTSP :=used

# To enable PMT Cache Support
IRIS_LIVE_PMT_CACHE :=used

# By default, clock filter configured in record TS channel. For this project
# driver internally act as audio baseline instead PCR baseline in record ts
# channel configuration.
# So, we need to forcefully configure the clock filter in playback TS channel.
IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL:=used

#################### IRIS DATA Layer ##################
# To enable PDT Support
IRIS_DATA :=used

# REASON FOR ENABLING:
#  => ASTRO platforms already deployed with dedicated xconn based optimised SCD.
#     To avoid any differences from DAI 1.0 integration, enabling this feature.
IRIS_DATA_FILTER_ON_SCD_XCONN:=used

#Since RNC is removed, IRIS_DATA_TMS_PAM define is not anymore should be used

# To enable live sharing remux feature. live and scd ts packet will be collected from single remux
IRIS_DATA_VIA_LIVE_SHARING_REMUX:=used

# Only 2 remux device is available in this project. To support the simultaneous
# live, scd and background job running, stop and start the SCD in every zaps
IRIS_LIVE_FIX_AVOID_SHARING_OF_SCD_DEMUX:=used

# Avoid sharing of remux on same ts channel, this feature is enabled not to
# share recording and SCD demux.
# To stop and destroy scd xconnection when switch to live to playback to create
# new scd xconnection with dedicated demux (dai service remux is shared via
# live remux).
IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL:=used

#if below feature is enabled and NVRAM PAM value is 0x2FFF means IRIS will be disabled
IRIS_DISABLE_FOR_PAM_DEFAULT_VALUE:=used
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

#################### IRIS INFRA Layer ##################
# To enable external file system Support
#IRIS_EXTERNAL_FS_SUPPORT:=used

