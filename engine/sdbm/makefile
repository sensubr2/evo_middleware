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
#  Description  :  Script to compile SDBM library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: 	 $$Date:  $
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

-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_sdbm)
SOURCE_OFFSET:=

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := sdbm

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=API=40
COMPONENT_CC_DEFINES+= MW_CORE
COMPONENT_CC_DEFINES+=NVRAM_MANAGER_SUPPORTED
COMPONENT_CC_DEFINES+=$(SERVICE_DB_MANAGER_CONFIGURATION_DEFINES)
COMPONENT_CC_DEFINES+=FEATURE_OPTIMIZED_SERVICE_LIST
COMPONENT_CC_DEFINES+=ENABLE_SERVICE_DB_MANAGER



ifeq ($(FEATURE_THIRDPARTY_EIT_IN_FLASH), used)
COMPONENT_CC_DEFINES+= FEATURE_THIRDPARTY_EIT_IN_FLASH
endif

ifeq ($(FEATURE_TERRESTRIAL_MFN_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_MFN_SUPPORT
endif

ifeq ($(FEATURE_CHANNEL_SUBSCRIPTION),used)
COMPONENT_CC_DEFINES+=FEATURE_CHANNEL_SUBSCRIPTION
endif

ifeq ($(FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS),used)
COMPONENT_CC_DEFINES+= FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
endif

ifeq ($(FILE_SYSTEM), FFS)
COMPONENT_CC_DEFINES+= FEATURE_FFS
endif

ifeq ($(FILE_SYSTEM), JFFS)
COMPONENT_CC_DEFINES+= FEATURE_FFS
endif

ifeq ($(FEATURE_HYBRID_SERVICE_LIST), used)
COMPONENT_CC_DEFINES+= FEATURE_HYBRID_SERVICE_LIST
endif

ifeq ($(SDBM_DEBUG), on)
COMPONENT_CC_DEFINES+=SDBM_DEBUG
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq (used, $(strip $(FEATURE_MR_DVR_CLIENT)))
COMPONENT_CC_DEFINES+= FEATURE_MR_DVR_CLIENT
endif

ifeq (used, $(strip $(FEATURE_EPG_COLOURING)))
COMPONENT_CC_DEFINES+= FEATURE_EPG_COLOURING
endif

ifeq (used, $(strip $(FEATURE_SKIP_CHANNEL_BY_CARDBIT)))
COMPONENT_CC_DEFINES+= FEATURE_SKIP_CHANNEL_BY_CARDBIT
endif

ifeq (used, $(strip $(FEATURE_BISS)))
COMPONENT_CC_DEFINES+= FEATURE_BISS
endif

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
endif

ifeq ($(FEATURE_SKIPPED_SERVICE), used)
COMPONENT_CC_DEFINES+= FEATURE_SKIPPED_SERVICE
endif

ifeq (satellite, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (SAT_TER, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_SUPPORT
else
ifeq (SAT_IP, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (SAT, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (SAT_FRONTEND_SUPPORTED, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (SAT_MEMORY, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (CABLE, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_CABLE_SUPPORT
else
ifeq (cable, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_CABLE_SUPPORT
else
ifeq (CABLE_TER, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_CABLE_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_SUPPORT
else
ifeq (TER, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_SUPPORT
else
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
endif
endif
endif
endif
endif
endif
endif
endif
endif
endif

# The FD FEATURE_UNIFIED_CONTENT_IDENTIFIER has been introduced
# in order to address a part of memory increase crisis for the low end HDI boxes.
# Hence the content_utility/content_identifier changes will be enabled only if 
# globalsearch or richmetadata or thumbnail_caching feature is enabled in a project.
ifeq (used, $(strip $(FEATURE_GLOBAL_SEARCH)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_RICH_METADATA)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_METADATA_IMAGE_CACHING)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (IP, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (BROADCAST, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_WISHLIST)))
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
endif
endif
endif
endif
endif
endif

ifeq (used, $(strip $(FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST)))
COMPONENT_CC_DEFINES+= FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
endif

ifeq ($(LINEAR_DAI_DELIVERY_SYSTEM), bdl)
COMPONENT_CC_DEFINES+=ENABLE_SKEVT_B_SCHEDULE
endif

ifeq (used, $(strip $(FEATURE_ONEWAY_RECOMMENDATIONS)))
COMPONENT_CC_DEFINES+= FEATURE_ONEWAY_RECOMMENDATIONS
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)/../src/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/msp/msp_core/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq (used, $(strip $(FEATURE_ONEWAY_RECOMMENDATIONS)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_StatEngine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_StatEngine)/../code/seservices/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_StatEngine)/../code/hp/inc
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

