#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile smp component C sources
#                  and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_SOURCE_LIBRARIES           Libraries to be linked in when building
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  SOURCE_LOCATION                      Source root directory
#  SOURCE_OFFSET                        Offset from the source location
#  BUILD_TYPE                           Type of build
#  DOWNLOAD_TYPE_FOR_NAME               Download type (Background or Foreground)
#  DRIVER_INTERFACE_FOR_NAME            Driver interface name
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_STB                              Set top box identifier
#  NDS_ROOT                             Root of cygwin drive
#  DOWNLOAD_TYPE                        Defines the download type for this box
#  DRIVER_INTERFACE                     Interface for the driver
#  CORE_TYPE                            Core type - 'D' for debug,
#                                       'P' for production/release
#  NDS_BUILD_TYPE                       Type of build
#
##############################################################################
#This is to get the directory path listing for the different components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components

#*********Main source include file***************************************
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
# jmb -can this be made automatic from the component root dir name?
COMPONENT_NAME:=core_4_0

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

ifeq (BROWSER_PROCESS, $(strip $(EVOLUTION_PROCESS_TYPE)))
COMPONENT_SOURCE_LIBRARIES+=sqlite

else
ifeq ($(APP), harmg4)

COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=ofs
COMPONENT_SOURCE_LIBRARIES+=system
COMPONENT_SOURCE_LIBRARIES+=netutils
COMPONENT_SOURCE_LIBRARIES+=treck
COMPONENT_SOURCE_LIBRARIES+=netcom
COMPONENT_SOURCE_LIBRARIES+=httpc
COMPONENT_SOURCE_LIBRARIES+=core_stubs

else

ifeq ($(APP), ffextract)
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=ofs
COMPONENT_SOURCE_LIBRARIES+=system
COMPONENT_SOURCE_LIBRARIES+=netutils
COMPONENT_SOURCE_LIBRARIES+=treck
COMPONENT_SOURCE_LIBRARIES+=netcom
COMPONENT_SOURCE_LIBRARIES+=httpc
COMPONENT_SOURCE_LIBRARIES+=core_stubs


else

COMPONENT_SOURCE_LIBRARIES:=amsmgr
COMPONENT_SOURCE_LIBRARIES+=dbman
COMPONENT_SOURCE_LIBRARIES+=dld_fg

ifeq ($(FEATURE_CORE_DSMCC_OPEN_FILTER),used)
COMPONENT_SOURCE_LIBRARIES+=dsmcc_of
else
COMPONENT_SOURCE_LIBRARIES+=dsmcc
endif

COMPONENT_SOURCE_LIBRARIES+=dvbsi
COMPONENT_SOURCE_LIBRARIES+=ffs
COMPONENT_SOURCE_LIBRARIES+=file
COMPONENT_SOURCE_LIBRARIES+=lowspeed
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=ofs
COMPONENT_SOURCE_LIBRARIES+=servmon
COMPONENT_SOURCE_LIBRARIES+=system
COMPONENT_SOURCE_LIBRARIES+=xtvsupt
COMPONENT_SOURCE_LIBRARIES+=subtitle
COMPONENT_SOURCE_LIBRARIES+=mw_cfg

### BEGIN_IRIS_CLIENT
### PURPOSE: To build 'core_iris_wrapper' containing most of IRIS specific CORE extensions
ifeq ($(IRIS_CLIENT), used)
DEBUG_LEVEL_core_iris_wrapper := $(NDS_BUILD_TYPE)
COMPONENT_SOURCE_LIBRARIES+=core_iris_wrapper
endif
### END_IRIS_CLIENT

ifeq ($(FEATURE_REMOTEDIAG_PANORAMA),used)
COMPONENT_SOURCE_LIBRARIES+=sqlite
endif

ifeq ($(FEATURE_JUNGO_USB),used)
COMPONENT_SOURCE_LIBRARIES+=ual
else
ifeq ($(FEATURE_WIFI_USB_CLIENT_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=ual
else
ifeq ($(FEATURE_USB_ETHERNET_DONGLE),used)
COMPONENT_SOURCE_LIBRARIES+=ual
else
ifeq ($(FEATURE_WIFI_CLIENT_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=ual
endif
endif
endif
endif

ifneq ($(FEATURE_DV3),used)
ifeq ($(FEATURE_FONT_FUSION_FONT),used)
COMPONENT_SOURCE_LIBRARIES+=fontfusn
endif
endif

# changes done for testing through Genie
ifeq ($(FEATURE_GENIE_SUPPORT), used)
COMPONENT_SOURCE_LIBRARIES+=genie
endif

#Changes for droid
ifeq ($(APP),droid)
COMPONENT_SOURCE_LIBRARIES+=core_droid
endif

ifeq ($(FEATURE_CLOSED_CAPTIONS),used)
COMPONENT_SOURCE_LIBRARIES+=captions
endif

ifeq ($(FEATURE_MDM_THUMBNAIL_CACHING),used)
COMPONENT_SOURCE_LIBRARIES+=sqlite
endif

ifeq ($(FEATURE_CHANNEL_LOGO),IP)
COMPONENT_SOURCE_LIBRARIES+=sqlite
endif

ifeq ($(FEATURE_IP_CALLBACK),used)
COMPONENT_SOURCE_LIBRARIES+=netutils
COMPONENT_SOURCE_LIBRARIES+=treck
COMPONENT_SOURCE_LIBRARIES+=netcom
COMPONENT_SOURCE_LIBRARIES+=httpc
else
ifeq ($(FEATURE_IP_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=netutils
COMPONENT_SOURCE_LIBRARIES+=treck
COMPONENT_SOURCE_LIBRARIES+=netcom
COMPONENT_SOURCE_LIBRARIES+=httpc
else
ifeq ($(CORE_XDEBUG_PATH),IP)
COMPONENT_SOURCE_LIBRARIES+=netutils
COMPONENT_SOURCE_LIBRARIES+=treck
COMPONENT_SOURCE_LIBRARIES+=netcom
COMPONENT_SOURCE_LIBRARIES+=httpc
else
ifeq ($(FEATURE_JUNGO_USB),used)
COMPONENT_SOURCE_LIBRARIES+=netutils
COMPONENT_SOURCE_LIBRARIES+=treck
COMPONENT_SOURCE_LIBRARIES+=netcom
COMPONENT_SOURCE_LIBRARIES+=httpc
else
ifeq ($(FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=netcom
COMPONENT_SOURCE_LIBRARIES+=httpc
COMPONENT_SOURCE_LIBRARIES+=netutils
endif
endif
endif
endif
endif

ifeq ($(FEATURE_IP_OIG_CLIENT),used)
COMPONENT_SOURCE_LIBRARIES+=oigc
endif

ifeq ($(FEATURE_IP_CMDC_SI_CLIENT),used)
ifneq ($(FEATURE_EMD_SUPPORT),used)
	COMPONENT_SOURCE_LIBRARIES+=cal
endif
else
ifeq ($(FEATURE_ENABLE_CAL_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=cal
endif
endif

ifeq ($(FEATURE_IP_SNTP),used)
COMPONENT_SOURCE_LIBRARIES+=sntp
endif

ifeq ($(FEATURE_IP_VOD),used)
COMPONENT_SOURCE_LIBRARIES+=player
endif

ifeq ($(FEATURE_CABLE_VOD),used)
COMPONENT_SOURCE_LIBRARIES+=player
endif

ifeq ($(FEATURE_IP_MS_VOD),used)
COMPONENT_SOURCE_LIBRARIES+=player
endif

ifeq ($(FEATURE_IP_HTTP_TS_PLAYBACK),used)
COMPONENT_SOURCE_LIBRARIES+=player
endif

ifeq ($(FEATURE_NONTS_PLAYBACK),used)
COMPONENT_SOURCE_LIBRARIES+=player
endif

ifeq ($(CORE_XDEBUG_PATH),IP)
COMPONENT_SOURCE_LIBRARIES+=ipdebug
endif

ifeq ($(FDT),on)
COMPONENT_SOURCE_LIBRARIES+=ipdebug
endif

ifeq ($(FEATURE_TELETEXT_MAGAZINE_DECODER),used)
COMPONENT_SOURCE_LIBRARIES+=teletext
endif


ifneq ($(FEATURE_DV3),used)
COMPONENT_SOURCE_LIBRARIES+=gui
COMPONENT_SOURCE_LIBRARIES+=gfx
COMPONENT_SOURCE_LIBRARIES+=scrnman
ifeq ($(FEATURE_PANORAMA_FONT),used)
COMPONENT_SOURCE_LIBRARIES+=panorama
endif
ifeq ($(FEATURE_SINOTYPE_FONT), used)
COMPONENT_SOURCE_LIBRARIES+=sinofont
endif
endif

COMPONENT_SOURCE_LIBRARIES+=cdb
ifeq ($(FEATURE_ADVANCE_SEARCH),used)
COMPONENT_SOURCE_LIBRARIES+=sqlite
else
ifeq ($(FEATURE_MHSI_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=sqlite
endif
endif

ifeq ($(FEATURE_PCDB_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=sqlite
endif


ifeq ($(CUNIT_FRAME_WORK),used)
COMPONENT_SOURCE_LIBRARIES+=cunit
endif

ifeq ($(FEATURE_FAT_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=ertfs
endif

ifeq ($(ZLIB_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=zlib
endif

COMPONENT_SOURCE_LIBRARIES+=bfs

ifeq ($(strip $(MHDK_STBS)), used)
COMPONENT_SOURCE_LIBRARIES+=mhdk_stbs
endif

ifeq ($(FEATURE_REMOTE_PREVIEW),used)
COMPONENT_SOURCE_LIBRARIES+=remotepreview
endif

COMPONENT_SOURCE_LIBRARIES+=power_mgr

ifeq ($(FEATURE_AVS_SUPPORT), used)
COMPONENT_SOURCE_LIBRARIES+=voicecontroller
COMPONENT_SOURCE_LIBRARIES+=tokengen
endif

ifeq ($(CONTENT_UTILITY_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=content_util
endif

ifeq ($(FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=psip
COMPONENT_SOURCE_LIBRARIES+=sqlite
endif

ifeq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=sqlite
endif

endif

ifeq ($(FEATURE_GPRS_PROXIMITY),used)
COMPONENT_SOURCE_LIBRARIES+=gprsm_mgr
endif

ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_SOURCE_LIBRARIES+=hnsm
else
ifeq ($(FEATURE_MEDIA_GATEWAY_CLIENT),used)
COMPONENT_SOURCE_LIBRARIES+=hnsm
endif
endif
endif

ifeq ($(FEATURE_SWM_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=ftm
endif

ifeq ($(FEATURE_VOICE_RECOGNITION),used)
COMPONENT_SOURCE_LIBRARIES+=asr
endif

ifeq ($(FEATURE_HMC_NWMGR_SUPPORTED),used)
COMPONENT_SOURCE_LIBRARIES+=hmcnwmgr
endif

ifeq ($(FEATURE_RF4CE_OTA),used)
COMPONENT_SOURCE_LIBRARIES+=rf4ce_adaptor
endif

ifeq ($(FEATURE_RF4CE_OTA),used)
COMPONENT_SOURCE_LIBRARIES+=swupgrade
endif
endif

ifeq ($(FEATURE_NOTIFICATION_SERVICES_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=sqlite
endif

ifeq ($(FEATURE_PROVISION_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES+=prov_mgr
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################
