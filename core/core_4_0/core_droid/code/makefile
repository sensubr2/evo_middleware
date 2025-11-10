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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile catalog component C
#                  sources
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
#COMPONENTS_DIR := ../../..
COMPONENTS_DIR:= $(NDS_ROOT)/components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/core_4_0_libraries.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := core_droid

#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES:=

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ams)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)

ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/content_util/code/inc

#************************************************************************
# Including path for Subtitle Testcase
#************************************************************************
ifeq ($(FEATURE_ALL_SUBTITLING_SERVICES), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_SUBTITLE
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/subtitle/
endif

#************************************************************************
# Including path for FFS Testcase
#************************************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/ffs/

#************************************************************************
# Including path for Aspect-Ratio Testcase
#************************************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/aspectratio/

#************************************************************************
# Including path for NVRAM Testcase
#************************************************************************
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/nvram/

#************************************************************************
# Including paths for MEDIA-SHARE Testcases
#************************************************************************
ifeq ($(FEATURE_MEDIA_EXTENDER), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_PARAMBAG
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_parambag)/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_parambag)/port
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/parameter_bag/

COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_NAVIGATOR
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/port

COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_MS
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/nav_ms/
endif


ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_IP_PDL
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_flm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/flm/
endif

ifeq ($(FEATURE_IP_HTTP_TS_PLAYBACK), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/http_player/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_flm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/flm/
endif

#************************************************************************
# Including path for Resolution Testcase
#************************************************************************
ifeq ($(FEATURE_HD_OSD), used)
COMPONENT_CC_DEFINES+=ENABLE_HD_OSD
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/resolution/
endif

#************************************************************************
# Including path for Audio Testcase
#************************************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/audio/

#************************************************************************
# Including path for GSA Testcase
#************************************************************************
# Since GSA is deprecated for EMD=ON builds, DROID testcases written over GSA
# component should not be compiled.
ifeq ($(FEATURE_GLOBAL_SEARCH),used)
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_GSA
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/gsa/
endif
endif

#************************************************************************
# Including path for GSA MediaShare Testcase
#************************************************************************
# Since GSA is deprecated for EMD=ON builds, DROID testcases written over GSA
# component should not be compiled.
ifeq ($(FEATURE_GLOBAL_SEARCH), used)
ifeq ($(FEATURE_MEDIA_EXTENDER), used)
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_GSAMS
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/upnp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_UPNP)/ixml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/gsa_ms/
endif
endif
endif

#************************************************************************
# Including path for OFS Testcase
#************************************************************************
ifeq ($(FEATURE_ADVANCE_SEARCH),used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_OFS
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/ofs/
endif

#************************************************************************
# Including path for EIT Testcases
#************************************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/eit/

#************************************************************************
# Including path for RMD Testcase
#************************************************************************
ifeq ($(FEATURE_RICH_METADATA), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_RICH_METADATA
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mdm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmdc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/mdm_rmd/
endif

#************************************************************************
# Including path for DVBT2 Testcase
#************************************************************************
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/dvbt2/

#************************************************************************
# Including path for OTT Testcases
#************************************************************************
ifeq ($(FEATURE_IP_CMDC_SI_CLIENT), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_OTT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ott)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/ott/
endif

#************************************************************************
# Including path for WIFI Testcase
#************************************************************************
ifeq ($(FEATURE_WIFI_USB_CLIENT_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_WIFI
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/wifi/
endif

#************************************************************************
# Including path for WIFI Country Code Testcase
#************************************************************************
ifeq ($(FEATURE_WIFI_USB_CLIENT_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_WIFI_CC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/wifi_country_code/
endif

#************************************************************************
# Including path for WIFI Country Code Diagnostics Display Testcase
#************************************************************************
ifeq ($(FEATURE_WIFI_CLIENT_SUPPORT),used)
ifeq ($(FEATURE_CONFIGURE_WIFI_DOMAIN),used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_WIFI_CC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/wifi_country_code/
endif
endif

#************************************************************************
# Including path for Thumbnail caching Testcase
#************************************************************************
ifeq ($(FEATURE_MDM_THUMBNAIL_CACHING), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_MDM_THUMBNAIL_CACHING
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mdm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mdm)/../src/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mdm)/../src/cache_mgr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/mdm_thumbnail_cache/
endif

#************************************************************************
# Including path for NAV MRDVR, GSA MRDVR and MDM MRDVR Testcase
#************************************************************************
# Since GSA is deprecated for EMD=ON builds, DROID testcases written over GSA
# component should not be compiled.
ifeq ($(FEATURE_MR_DVR_CLIENT), used)
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_MRDVR
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_parambag)/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_parambag)/port
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_navigator)/port
#NAV MRDVR module
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/nav_mrdvr/
#GSA MRDVR module
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/gsa_mrdvr/
#MDM MRDVR module
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/mdm_mrdvr/
endif
endif

#************************************************************************
# Including path for Channel Logo Testcase
#************************************************************************
ifeq ($(FEATURE_MDM_CHANNELLOGO_CACHING), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_CHLOGO
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mdm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/mdm_ch_logo/
endif

#************************************************************************
# Including path for MDM MRDVR PHASE 2 Testcase
#************************************************************************
ifeq ($(FEATURE_MR_DVR_CLIENT_PH2), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_MRDVR2
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mdm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/mdm_mrdvr2/
endif

#************************************************************************
# Including path for MHSI Testcase
#************************************************************************
ifeq ($(FEATURE_MHSI_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_MHSI
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/mhsi/
endif

#************************************************************************
# Including path for dynamic_lite_ngbh Testcase
#************************************************************************
ifeq ($(FEATURE_NGBH_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_NGBH_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_dynamiclite)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_dynamiclite)/code/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/globalsearch/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/Graphics/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/dynamic_lite_ngbh/
endif

ifeq ($(FEATURE_RCE_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DROID_RCE
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cebh)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_uplayer)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ppm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_core_droid)/testsuites/rce
endif

# Storage_util includes
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


