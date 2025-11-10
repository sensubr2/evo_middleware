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
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile PPM library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: Shrinivas Kamath $$Date: 25/11/2013 10:40:17 $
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

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk


COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_ppm)
PPM_MIDDLEWARE:=evolution

SOURCE_OFFSET:=src
PORT_OFFSET:=port
TEST_OFFSET:=test

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := ppm

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq ($(FEATURE_NPVR_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_NPVR_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONFLICT_HANDLING
endif

ifeq ($(FEATURE_RCE_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_RCE_SUPPORT
endif

ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_SUPPORT
endif

ifeq ($(NDS_BUILD_TYPE), debug)
	PPM_DEBUG_LEVEL:=9
	RCM_DEBUG_LEVEL:=9
	DIAG_DEBUG_LEVEL:=9
else
	RCM_DEBUG_LEVEL:=0
	PPM_DEBUG_LEVEL:=0
	DIAG_DEBUG_LEVEL:=0
endif

ifeq (used, $(strip $(FEATURE_SYNC_AND_GO)))
COMPONENT_CC_DEFINES+= ENABLE_SYNC_AND_GO
COMPONENT_CC_DEFINES+= FEATURE_SYNC_AND_GO
ifeq (used, $(strip $(FEATURE_SERIES_TRANSCODE_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_SERIES_TRANSCODE_SUPPORT
endif
endif

ifeq (used, $(strip $(FEATURE_IP_PDL)))
COMPONENT_CC_DEFINES+= FEATURE_IP_PDL
endif

ifeq (used, $(strip $(FEATURE_UPNP_MEDIASERVER)))
COMPONENT_CC_DEFINES+= FEATURE_UPNP_MEDIASERVER
endif

ifeq (used, $(strip $(FEATURE_REMOTE_BOOKING)))
COMPONENT_CC_DEFINES+= FEATURE_REMOTE_BOOKING
endif

ifeq (used, $(strip $(FEATURE_XPUSH)))
COMPONENT_CC_DEFINES+= FEATURE_XPUSH
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_EMD_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_PPM_LOCAL_AGENT_EMD_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_PPM_LOCAL_AGENT_EMD_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_TARGETTED_PUSH)))
COMPONENT_CC_DEFINES+=FEATURE_TARGETTED_PUSH
endif

ifeq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_PPVR_SUPPORT
COMPONENT_CC_DEFINES+=ENABLE_PPVR_SUPPORT
endif

ifeq ($(FEATURE_VWS_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_VWS_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_OPEN_APP_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_OPEN_APP_SUPPORT
COMPONENT_CC_DEFINES+=ACCEPT_REMINDER_BY_DEFAULT
endif

ifeq ($(FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM),used)
COMPONENT_CC_DEFINES+=FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
endif

ifeq ($(FEATURE_VOD_DLD_SUPPORT),used)
COMPONENT_CC_DEFINES+=FEATURE_VOD_DLD_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_NOTIFICATION_SERVICES_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_USB_XTVLITE)))
COMPONENT_CC_DEFINES+=FEATURE_USB_XTVLITE
COMPONENT_CC_DEFINES+=FEATURE_PLUGGABLE_DEVICE
endif

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq ($(BOX_TYPE), zapper)
COMPONENT_CC_DEFINES+=STB_ZAPPER
COMPONENT_CC_DEFINES+=BROWSER_RSCID_STUBS
COMPONENT_CC_DEFINES+=FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

COMPONENT_CC_DEFINES+=PPM_DEBUG_LEVEL=$(PPM_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=RCM_DEBUG_LEVEL=$(RCM_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
ifeq ($(VALG_MEM_TEST), yes)
	COMPONENT_CC_DEFINES+=VALG_MEM_TEST
	COMPONENT_CC_DEFINES+=UNIT_TEST_BUILD
	COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
endif

COMPONENT_CC_DEFINES+= MW_CORE

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ppm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_storage_util)/src/nvram/code/nvmapper/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ppm)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ppm)/code/ppm_rcm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ppm)/code/ppm_mrdvr_agent/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_msp)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/3_7_17/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)


ifeq ($(USE_OSAL_INTERFACE_API),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_OSAL)
endif

ifeq ($(FEATURE_UNIFIED_CONFLICT_HANDLING), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/export
endif
#CMCF Include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)

ifeq ($(FEATURE_NPVR_SUPPORT), used)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ppm)/code/ppm_npvr_agent/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/json_parser_util/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ppsc)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_dupm)
endif

ifeq (used, $(strip $(FEATURE_PPM_LOCAL_AGENT_EMD_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ppm)/code/ppm_local_agent_emd/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)/../src/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)/../src/code/dvrlitewrap/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/inc
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ppm)/code/ppm_local_agent/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/pvr/inc

ifeq ($(FEATURE_RCE_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cebh)
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_notification_services)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rnc)
endif

ifeq ($(BUILD_UNIT_TEST), yes)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/cunit/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)/../src/include
endif

ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_CC_DEFINES += ENABLE_MEDIA_GATEWAY
endif

ifeq ($(LINEAR_DAI_DELIVERY_SYSTEM), bdl)
COMPONENT_CC_DEFINES+=DAI_BDL_DELIVERY
endif

# Safec include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

