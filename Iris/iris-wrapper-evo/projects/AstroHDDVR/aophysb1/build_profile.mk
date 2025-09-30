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
IRIS_LIVE_SWESP :=used

# REASON FOR ENABLING:
#  => ASTRO platforms already deployed with dedicated xconn based optimised SCD.
#     To avoid any differences from DAI 1.0 integration, enabling this feature.
IRIS_DATA_FILTER_ON_SCD_XCONN:=used

# To enable PMT Cache Support
IRIS_LIVE_PMT_CACHE :=used

#################### IRIS DATA Layer ##################
# To enable PDT Support
IRIS_DATA :=used

#Since RNC is removed, IRIS_DATA_TMS_PAM define is not anymore should be used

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

# To improve boot up performance & Hang up issue.
IRIS_FIX_KTHREAD_BOOSTER_SUPPORT:=used

#To Enable IRIS Split Arch
IRIS_CLIENT_PLUGIN_ARCH:=used
