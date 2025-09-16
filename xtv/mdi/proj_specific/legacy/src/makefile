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
#  Description  :  Script to compile metadata component C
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
COMPONENTS_DIR := ../..

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := mdi

#*********************************************************
# Compiler defines for this component
#*********************************************************


COMPONENT_CC_DEFINES := META_BUILD_INC_XTVSERV META_REUSE_WRITE_HANDLES META_BUILD_LEGACY
COMPONENT_CC_DEFINES_DEBUG :=

#(syntax: checking if found string is NOT equal to empty string)
#define META_BUILD_IFRAME_AVC_SKYHD for MPEG4, only if XTVSER_FEATURE_MDI_MPEG4 is present in project_defines
#MPEG4 define is terning on special flag for sky, since there is other handling for DTV for MPEG4
ifneq ($(findstring XTVSER_FEATURE_MDI_MPEG4,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += META_BUILD_IFRAME_AVC_SKYHD
endif

#(syntax: checking if found string is NOT equal to empty string)
#define META_BUILD_ES_PES_INDEXING only if XTVSER_FEATURE_MDI_ES_PES_INDEXING is present in project_defines
ifneq ($(findstring XTVSER_FEATURE_MDI_ES_PES_INDEXING,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += META_BUILD_ES_PES_INDEXING
endif

#In case BDL is defined, we should define PDL as well since
#in MDI once the NFF was downloaded in bdl we still process the files using PDL...
ifneq ($(findstring XTVSER_FEATURE_BDL,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_BDL
  COMPONENT_CC_DEFINES += META_PDL
endif

#For China DTH only - use XTVSER_FEATURE_MDI_PDL
ifneq ($(findstring XTVSER_FEATURE_MDI_PDL,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_PDL
#"META_PDL_FEATURE" define is in order to be able to differentiate (in meta_stb.h)
#if pdl feature is ON or not (since META_PDL is also defined in case of BDL)
  COMPONENT_CC_DEFINES += META_PDL_FEATURE
endif

ifeq ($(XTVSER_FEATURE), PDL)
  COMPONENT_CC_DEFINES += META_PDL
  COMPONENT_CC_DEFINES += META_PDL_FEATURE
endif


#(syntax: checking if found string is NOT equal to empty string)
#define META_BUILD_PACKET_ACQUISITION only if XTVSER_FEATURE_MDI_PACKET_ACQUISITION is present in project_defines
ifneq ($(findstring XTVSER_FEATURE_MDI_PACKET_ACQUISITION,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += META_BUILD_PACKET_ACQUISITION
endif

#(syntax: checking if found string is NOT equal to empty string)
#define META_BUILD_CUNIT only if XTVSER_FEATURE_MDI_CUNIT is present in project_defines
ifneq ($(findstring XTVSER_FEATURE_MDI_CUNIT,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += META_BUILD_CUNIT
endif

# Note : Since below api is not required to called as siuggested by verifier team as 
# MDI OS call routed now through Ucos rather than verifier 
#(syntax: checking if found string is NOT equal to empty string)
#define META_PORTING_LAYER  only if XTVSER_ENABLE_PORTING_LAYER  is present in project_defines
#ifneq ($(findstring XTVSER_ENABLE_INIT_PORTING_LAYER,${PROJECT_DEFINES}),)
#COMPONENT_CC_DEFINES += META_INIT_PORTING_LAYER
#endif

#(syntax: checking if found string is NOT equal to empty string)
#define META_ASTRO_SIMULCRYPT_PATH only if XTVSER_ENABLE_SIMULCRYPT_TRANSITION_MDI_PATCH is present in project_defines
ifneq ($(findstring XTVSER_ENABLE_SIMULCRYPT_TRANSITION_MDI_PATCH,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += META_ASTRO_SIMULCRYPT_PATCH
endif

#(syntax: checking if found string is NOT equal to empty string)
ifneq ($(findstring XTVSER_FEATURE_3SR,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_SUPPORT_3_TUNERS
endif

#(syntax: checking if found string is NOT equal to empty string)
ifneq ($(findstring XDEBUG_CONFIG_SUPPORT_FAST_DEBUG_TRACE_SUPPORT,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_SUPPORT_FAST_DEBUG_TRACE
endif

#(syntax: checking if found string is NOT equal to empty string)
ifneq ($(findstring XTVSER_FEATURE_PVR_WITH_DRM,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_SUPPORT_STORE_DRM_DATA
endif

ifneq ($(LABRAT),TRUE)
ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif
endif

# In nondebug versions there is no XDEBUG, thus META_MESSAGE_DEFAULT
# is initialized to META_MESSAGE_NONE (currently its value is 5).
ifeq ($(NDS_BUILD_TYPE), nondebug)
ifeq ($(FDT),on)
  #COMPONENT_CC_DEFINES += META_MESSAGE_DEFAULT=5 META_NON_DEBUG
else
  COMPONENT_CC_DEFINES += META_MESSAGE_DEFAULT=5 META_NON_DEBUG
endif
endif

ifeq ($(NDS_BUILD_TYPE), release)
ifeq ($(FDT),on)
  #COMPONENT_CC_DEFINES += META_MESSAGE_DEFAULT=5 META_NON_DEBUG
else
  COMPONENT_CC_DEFINES += META_MESSAGE_DEFAULT=5 META_NON_DEBUG
endif
endif

ifeq ($(FDT),on)
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif

ifeq ($(NDS_PLATFORM),mbot)
COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif

ifeq ($(NDS_PROJECT), sky_plus_dualtv)
  COMPONENT_CC_DEFINES += META_DUAL_DECODE
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

ifeq ($(CUSTOMER), ViasatPVR)
  COMPONENT_CC_DEFINES += META_XTV6_OLD_SYMULCRYPT
endif

ifeq ($(CUSTOMER), TSkyHDPVR)
  COMPONENT_CC_DEFINES += META_INVALID_INDEX_PFR
endif

#(syntax: checking if found string is NOT equal to empty string)
ifneq ($(findstring XTVSER_FEATURE_VERIFIER_BUFFER_OVERFLOW_SUPPORT,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_SUPPORT_VERIFIER_BUFFER_OVERFLOW
endif

#(syntax: checking if found string is NOT equal to empty string)
ifneq ($(findstring XTVSER_META_CONFIG_EARLY_RANGE_CLOSED_NOTIFICATION,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_CONFIG_EARLY_RANGE_CLOSED_NOTIFICATION
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += . $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/inc ../inc ../export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
ifeq ($(LABRAT),TRUE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/test/labrat/meta_lrt/export
endif

#For FOSH - overriding COMPONENT_INCLUDE_PATHS
ifneq ($(findstring PROJECT_FOSH_APP_IDENTIFIER,${PROJECT_DEFINES}),)
COMPONENT_INCLUDE_PATHS:= $(COMPONENTS_DIR)/FOSH/FUSIONOS_XTV_TESTS/xtvser/metadata/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/FOSH/FUSIONOS_XTV_TESTS/xtvser/metadata/export
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/FOSH/FUSIONOS_XTV_TESTS/xtvser/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/FOSH/FUSIONOS_XTV_TESTS/inc
endif

ifneq ($(findstring FUSION_PVR_PLAYBACK_SUPPORT,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += CAMETA_ReqCaComponentHandle=EVO_CAMETA_ReqCaComponentHandle
COMPONENT_CC_DEFINES += CAMETA_AddCaComponent=EVO_CAMETA_AddCaComponent
COMPONENT_CC_DEFINES += CAMETA_RemoveCaComponent=EVO_CAMETA_RemoveCaComponent
COMPONENT_CC_DEFINES += CAMETA_AddStreamComponent=EVO_CAMETA_AddStreamComponent
COMPONENT_CC_DEFINES += CAMETA_RemoveStreamComponent=EVO_CAMETA_RemoveStreamComponent
COMPONENT_CC_DEFINES += CAMETA_ControlFunction=EVO_CAMETA_ControlFunction
COMPONENT_CC_DEFINES += CAMETA_ExtendedControlFunction=EVO_CAMETA_ExtendedControlFunction
COMPONENT_CC_DEFINES += CAMETA_StoreControlPacket=EVO_CAMETA_StoreControlPacket
COMPONENT_CC_DEFINES += CAMETA_ControlPacketProcessed=EVO_CAMETA_ControlPacketProcessed
COMPONENT_CC_DEFINES += CAMETA_SendControlPackets=EVO_CAMETA_SendControlPackets
COMPONENT_CC_DEFINES += CAMETA_GetControlPacket=EVO_CAMETA_GetControlPacket
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
