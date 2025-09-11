#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES:=testsuite.c

###########################
# SUBTITLE MODULE         #
###########################
ifeq ($(FEATURE_ALL_SUBTITLING_SERVICES), used)
COMPONENT_C_FILES+=testsuites/subtitle/suite_subtitle.c
COMPONENT_C_FILES+=testsuites/subtitle/subtitle_testcase.c
endif

##############################
# FLASH FILE SYSTEM MODULE   #
##############################
COMPONENT_C_FILES+=testsuites/ffs/suite_ffs.c
COMPONENT_C_FILES+=testsuites/ffs/FFS_testcase.c

###########################
# ASPECT-RATIO MODULE     #
###########################
COMPONENT_C_FILES+=testsuites/aspectratio/suite_AspectRatio.c
COMPONENT_C_FILES+=testsuites/aspectratio/AspectRatio_testcase.c

####################
# NVRAM MODULE     #
####################
#COMPONENT_C_FILES+=testsuites/nvram/suite_nvram.c
#COMPONENT_C_FILES+=testsuites/nvram/NVRAM_testcase.c

#################################
#  MEDIASHARE MODULES           #
#################################
ifeq ($(FEATURE_MEDIA_EXTENDER),used)
COMPONENT_C_FILES+=testsuites/parameter_bag/suite_parambag.c
COMPONENT_C_FILES+=testsuites/parameter_bag/parambag_testcase.c

COMPONENT_C_FILES+=testsuites/nav_ms/suite_nav_ms.c
COMPONENT_C_FILES+=testsuites/nav_ms/nav_ms_discovery_testcase.c
COMPONENT_C_FILES+=testsuites/nav_ms/nav_ms_browsing_testcase.c
COMPONENT_C_FILES+=testsuites/nav_ms/nav_ms_search_testcase.c
endif

ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_C_FILES+=testsuites/flm/suite_flm.c
COMPONENT_C_FILES+=testsuites/flm/flm_testcase.c
endif

ifeq ($(FEATURE_IP_HTTP_TS_PLAYBACK), used)
COMPONENT_C_FILES+=testsuites/http_player/suite_player.c
COMPONENT_C_FILES+=testsuites/http_player/player_testcase.c

COMPONENT_C_FILES+=testsuites/flm/suite_flm.c
COMPONENT_C_FILES+=testsuites/flm/flm_testcase.c
endif

########################
# RESOLUTION MODULE    #
########################
ifeq ($(FEATURE_HD_OSD),used)
COMPONENT_C_FILES+=testsuites/resolution/suite_resolution.c
COMPONENT_C_FILES+=testsuites/resolution/resolution_testcase.c
endif

###################
# AUDIO MODULE    #
###################
COMPONENT_C_FILES+=testsuites/audio/suite_audio.c
COMPONENT_C_FILES+=testsuites/audio/audio_testcase.c

###################
# GSA MODULE      #
###################
ifeq ($(FEATURE_GLOBAL_SEARCH),used)
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=testsuites/gsa/gsa_search_5b_testcase.c
COMPONENT_C_FILES+=testsuites/gsa/gsa_search_5c_testcase.c
COMPONENT_C_FILES+=testsuites/gsa/gsa_search_pdl3_testcase.c
COMPONENT_C_FILES+=testsuites/gsa/gsa_autocomp_testcase.c
COMPONENT_C_FILES+=testsuites/gsa/gsa_common.c
COMPONENT_C_FILES+=testsuites/gsa/suite_gsa.c
endif
endif

###################
# GSA MediaShare MODULE      #
###################
ifeq ($(FEATURE_GLOBAL_SEARCH), used)
ifeq ($(FEATURE_MEDIA_EXTENDER), used)
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=testsuites/gsa_ms/gsa_ms_testcase.c
COMPONENT_C_FILES+=testsuites/gsa_ms/suite_gsa_ms.c
endif
endif
endif

###################
# OFS  MODULE    #
###################
ifeq ($(FEATURE_ADVANCE_SEARCH),used)
COMPONENT_C_FILES+=testsuites/ofs/suite_ofs.c
COMPONENT_C_FILES+=testsuites/ofs/ofs_testcase.c
endif

##################
# EIT MODULE     #
##################
COMPONENT_C_FILES+=testsuites/eit/suite_eit.c
COMPONENT_C_FILES+=testsuites/eit/eit_testcase.c

###################
# RMD MODULE   #
###################
ifeq ($(FEATURE_RICH_METADATA), used)
COMPONENT_C_FILES+=testsuites/mdm_rmd/suite_mdm_rmd.c
COMPONENT_C_FILES+=testsuites/mdm_rmd/mdm_rmd_testcase.c
endif

###################
# DVBT2  MODULE   #
###################
#COMPONENT_C_FILES+=testsuites/dvbt2/suite_dvbt2.c
#COMPONENT_C_FILES+=testsuites/dvbt2/dvbt2_testcase.c

###################
# OTT  MODULE    #
###################
ifeq ($(FEATURE_IP_CMDC_SI_CLIENT), used)
COMPONENT_C_FILES+=testsuites/ott/ott_testcase.c
COMPONENT_C_FILES+=testsuites/ott/suite_ott.c
endif

###################
# WIFI MODULE     #
###################
ifeq ($(FEATURE_WIFI_USB_CLIENT_SUPPORT),used)
COMPONENT_C_FILES+=testsuites/wifi/suite_wifi.c
COMPONENT_C_FILES+=testsuites/wifi/wifi_testcase.c
COMPONENT_C_FILES+=testsuites/wifi_country_code/suite_wifi_country_code.c
COMPONENT_C_FILES+=testsuites/wifi_country_code/wifi_country_code_testcase.c
endif

ifeq ($(FEATURE_WIFI_CLIENT_SUPPORT),used)
COMPONENT_C_FILES+=testsuites/wifi/suite_wifi.c
COMPONENT_C_FILES+=testsuites/wifi/wifi_testcase.c
COMPONENT_C_FILES+=testsuites/wifi_country_code/suite_wifi_country_code.c
COMPONENT_C_FILES+=testsuites/wifi_country_code/wifi_country_code_testcase.c
endif

#############################
# THUMBNAIL CACHING MODULE  #
#############################
ifeq ($(FEATURE_MDM_THUMBNAIL_CACHING), used)
COMPONENT_C_FILES+=testsuites/mdm_thumbnail_cache/suite_mdm_thumbnailcache.c
COMPONENT_C_FILES+=testsuites/mdm_thumbnail_cache/mdm_thumbnailcache_testcase.c
endif


#############################################
# NAV MRDVR, GSA MRDVR and MDM MRDVR MODULE #
#############################################
ifeq ($(FEATURE_MR_DVR_CLIENT), used)
#Navigator mrdvr module
COMPONENT_C_FILES+=testsuites/nav_mrdvr/suite_nav_mrdvr.c
COMPONENT_C_FILES+=testsuites/nav_mrdvr/nav_mrdvr_discovery_testcase.c
COMPONENT_C_FILES+=testsuites/nav_mrdvr/nav_mrdvr_browsing_testcase.c
COMPONENT_C_FILES+=testsuites/nav_mrdvr/nav_mrdvr_search_testcase.c

#GSA mrdvr module
COMPONENT_C_FILES+=testsuites/gsa_mrdvr/gsa_mrdvr_testcase.c
COMPONENT_C_FILES+=testsuites/gsa_mrdvr/suite_gsa_mrdvr.c

#MDM mrdvr module
COMPONENT_C_FILES+=testsuites/mdm_mrdvr/mdm_mrdvr_testcase.c
COMPONENT_C_FILES+=testsuites/mdm_mrdvr/suite_mdm_mrdvr.c
endif

#############################
# MDM CHANNEL LOGO MODULE   #
#############################
ifeq ($(FEATURE_MDM_CHANNELLOGO_CACHING), used)
COMPONENT_C_FILES+=testsuites/mdm_ch_logo/suite_mdm_chlogo.c
COMPONENT_C_FILES+=testsuites/mdm_ch_logo/mdm_chlogo_testcase.c
endif

#############################
# MDM MRDVR PHASE 2 MODULE  #
#############################
ifeq ($(FEATURE_MR_DVR_CLIENT_PH2), used)
COMPONENT_C_FILES+=testsuites/mdm_mrdvr2/suite_mdm_mrdvr2.c
COMPONENT_C_FILES+=testsuites/mdm_mrdvr2/mdm_mrdvr2_testcase.c
endif

################
# MHSI MODULE  #
################
ifeq ($(FEATURE_MHSI_SUPPORT), used)
COMPONENT_C_FILES+=testsuites/mhsi/suite_mhsi.c
COMPONENT_C_FILES+=testsuites/mhsi/mhsi_testcase.c
endif

###################
# dynamic_lite_ngbh MODULE     #
###################
ifeq ($(FEATURE_NGBH_SUPPORT),used)
COMPONENT_C_FILES+=testsuites/dynamic_lite_ngbh/dynamic_lite_ngbh_testcase.c
COMPONENT_C_FILES+=testsuites/dynamic_lite_ngbh/suite_dynamic_lite_ngbh.c
endif

###################
# RCE MODULE     #
###################
ifeq ($(FEATURE_RCE_SUPPORT),used)
COMPONENT_C_FILES+=testsuites/rce/suite_rce.c
COMPONENT_C_FILES+=testsuites/rce/rce_testcase.c
endif



###################
# End of Makefile #
###################

