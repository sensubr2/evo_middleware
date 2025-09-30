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

#################### IRIS DATA Layer ##################
# To enable PDT Support
IRIS_DATA :=used

# REASON FOR ENABLING:
#  => ASTRO platforms already deployed with dedicated xconn based optimised SCD.
#     To avoid any differences from DAI 1.0 integration, enabling this feature.
IRIS_DATA_FILTER_ON_SCD_XCONN:=used

#################### IRIS LIVE SWTSP Specific Fix ##################
# To enable decoder start after CA autherization
IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH:=used

# Avoid live sharing with existing scd for demux selection
IRIS_LIVE_FIX_AVOID_SHARING_OF_SCD_DEMUX:=used

# To enable live sharing remux feature. live and scd ts packet will be collected from single remux
IRIS_DATA_VIA_LIVE_SHARING_REMUX:=used

# Avoid sharing of remux on same ts channel, this feature is enabled not to
# share recording and SCD demux.
# To stop and destroy scd xconnection when switch to live to playback to create
# new scd xconnection with dedicated demux (dai service remux is shared via
# live remux).
IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL:=used

#################### IRIS EPG Features ##################
# To restrict user from changing audio,subtitles during Ad Substitution
IRIS_RESTRICTIONS:=used

# To enable IRIS DIAGNOSTICS screen
IRIS_SCREEN:=used

# To enable IRIS PROBE screen
#IRIS_SCREEN_PROBE:=used

#################### IRIS Performance Fixes ##################

# To improve boot up and channel hop performance
IRIS_FIX_OPEN_FILTER_MONITORING:=used

# To improve boot up performance & Hang up issue.
IRIS_FIX_KTHREAD_BOOSTER_SUPPORT:=used

#To Enable IRIS Split Arch
IRIS_CLIENT_PLUGIN_ARCH:=used

#################### IRIS IP Features ##################
#Enable functionalities such as IP downloading, HTTP Functionalities and Network monitoring

#Enable IP Support Feature
IRIS_IP_SUPPORT:=used

#External Filesystem MPL Wrapper Defines (This requires any of file system linus or xtvfs code to be compiled as part of middleware code)
IRIS_EXTERNAL_FS_SUPPORT:=used

#To Support bootup time debugging, currently disabled
#IRIS_BOOTUP_TIME_LOG:=used
