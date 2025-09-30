#############################################################################
#  Copyright (c) 2011  : NDS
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
#  Description  :  Script to compile MDM component C sources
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
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  NDS_BUILD_TYPE_TMP_INITAL            Initial of build type
#  NDS_BUILD_TYPE_TMP                   Type of build
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#  RCS_ID_STR
#
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_BUILD_TYPE                       Type of build
#  PLATFORM_IDENTIFIER                  What chipset is being compiled
#  NDS_ROOT                             Root of cygwin drive
#
##############################################################################
#This is to get the directory path listing for the different components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)
SOURCE_OFFSET:=./


#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := mdm

#*********************************************************
# Compiler defines for this component - common
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=MDM_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=MDM_BUILD_TARGET="\"$(NDS_PLATFORM)\""

ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_CC_DEFINES+=STBS
COMPONENT_CC_DEFINES+=inline=__inline
COMPONENT_CC_DEFINES+=PLATFORM_STBS_FLIP
COMPONENT_CC_DEFINES+=S_IRWXU=0700
endif

ifeq ($(FEATURE_ALL_3),used)
FEATURE_MDM_THUMBNAIL_CACHING:=used
FEATURE_CHANNEL_LOGO:=IP
endif

ifeq ($(FEATURE_VOD_PHASE3), used)
COMPONENT_CC_DEFINES+=ENABLE_FEATURE_VOD_PHASE3
ifeq ($(FEATURE_BFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=ZLIB_MULTI_FS_SUPPORT
else
ifeq ($(FEATURE_TMPFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=ZLIB_MULTI_FS_SUPPORT
endif
endif
endif

ifeq ($(FEATURE_SMP_AFFINITY_MODEL),used)
COMPONENT_CC_DEFINES+=SHIM_CPU_TASK_AFFINITY_MODEL
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif
ifeq ($(FEATURE_EXT2_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_FEATURE_EXT2_SUPPORT
endif

ifeq ($(FEATURE_EXTx_FILESYSTEM_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_FEATURE_EXTx_SUPPORT
endif

ifeq ($(FEATURE_MULTI_PROC_SYSTEM),used)
COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_SUPPORT
endif

ifeq ($(FEATURE_TMPFS_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LINUXFS_SUPPORT
endif

COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=";"
COMPONENT_CC_DEFINES+=LINT_RESTORE=";"

#########################
# MDM SUB MODULES  #
#########################
LIBRARIES_MAKEDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/agents/src
LIBRARIES_MAKEDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/cache_mgr/src
LIBRARIES_MAKEDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/chl/src
LIBRARIES_MAKEDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/common/src
LIBRARIES_MAKEDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/tnl/src
LIBRARIES_MAKEDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/richui/src
LIBRARIES_MAKEDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/stubs

LIBRARIES_OUTDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/agents/src
LIBRARIES_OUTDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/cache_mgr/src
LIBRARIES_OUTDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/chl/src
LIBRARIES_OUTDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/common/src
LIBRARIES_OUTDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/tnl/src
LIBRARIES_OUTDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/richui/src
LIBRARIES_OUTDIR_src := $(LIBRARIES_MAKEDIR_mdm)/mdm/src/stubs


#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/content_util/code/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/ofs/code/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)/src/agents/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)/src/cache_mgr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)/src/chl/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)/src/common/inc
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_storage_util)/src/nvram/code/nvmapper/include
ifeq ($(FEATURE_VOD_PHASE3), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)/src/vod/inc
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)/src/tnl/inc
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mdm)/src/richui/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmdc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_pcdb)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_metadata_db_manager)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FOS_INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/mhc_http_wrapper/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/metadata_aggregator/metadata_db_manager/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/metadata_aggregator/metadata_util/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/metadata_aggregator/metadata_agent/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)

ifeq ($(FEATURE_ENC),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)
endif
ifneq (cdi,$(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_hdi)
endif


ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif

ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif

ifeq ($(FEATURE_MDM_THUMBNAIL_CACHING),used)
IMAGE_CACHING := used
endif

ifeq ($(FEATURE_CHANNEL_LOGO),IP)
IMAGE_CACHING := used
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

#*********************************************************
# If component is build in debug & debug_selected mode then
# enable debug level for MDM.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
COMPONENT_CC_DEFINES+=MDM_DEBUG_LEVEL=9
else ifeq (debug_selected, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=3
COMPONENT_CC_DEFINES+=MDM_DEBUG_LEVEL=3
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
COMPONENT_CC_DEFINES+=MDM_DEBUG_LEVEL=0
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/src
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/src/hlp
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/src
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/src/common

#************************************************************************
# Define MDM_MRDVR_ENABLED & MDM_MRDVR_CACHE_ENABLED
#************************************************************************
ifeq ($(FEATURE_MR_DVR_SERVER),used)
MDM_MRDVR_ENABLED:=used
endif

ifeq ($(FEATURE_MR_DVR_CLIENT),used)
MDM_MRDVR_ENABLED:=used
endif

ifeq ($(filter-out $(FEATURE_MR_DVR_CLIENT_PH2) $(FEATURE_MEDIA_CENTER), used),)
MDM_MRDVR_ENABLED:=used

# Use Media/Metadata aggregator interface
MDM_MRDVR_CACHE_ENABLED:=used
endif

#************************************************************************
# Define MDM_ONDEMAND_ENABLED
#************************************************************************
ifeq ($(FEATURE_RICH_METADATA),used)
MDM_ONDEMAND_ENABLED:=used
endif

ifeq ($(MDM_MRDVR_ENABLED),used)
MDM_ONDEMAND_ENABLED:=used
endif

ifeq ($(FEATURE_PCDB_SUPPORT),used)
MDM_ONDEMAND_ENABLED:=used
endif

# When EMD is enabled, all ON-DEMAND features are realized through data-provider.
# Need to compile MDM only for thumbnail caching and channel logo for EMD=ON builds.
ifeq ($(FEATURE_EMD_SUPPORT),used)
MDM_ONDEMAND_ENABLED:=unused
endif

ifeq ($(FEATURE_ENC),used)
COMPONENT_CC_DEFINES+= ENABLE_ENC_SUPPORT
ifneq ($(FEATURE_POSTER_STORAGE_IN_FLASH),used)
ifeq (,$(filter used,$(FEATURE_EXT2_SUPPORT) $(FEATURE_EXTx_FILESYSTEM_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_ENC_XTVFS_SUPPORT
endif
endif
endif

ifneq (,$(filter used,$(FEATURE_EXT2_SUPPORT) $(FEATURE_EXTx_FILESYSTEM_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_PVR_EXT2_SUPPORT
endif

# Need to use DEBUG_BUILD=on with command line argument for enabling logs in debug builds.
ifeq ($(DEBUG_BUILD),on)
COMPONENT_CC_DEFINES+= DEBUG_BUILD
endif

ifeq (used, $(strip $(FEATURE_ONEWAY_RECOMMENDATIONS)))
COMPONENT_CC_DEFINES+= ENABLE_ENC_POSTER_FILTERING_SUPPORT
COMPONENT_CC_DEFINES+= DISABLE_ENC_HOUSE_KEEPING_SUPPORT
DISABLE_ENC_HOUSE_KEEPING_SUPPORT := used
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+=SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
endif

include src.mk

####################################
# OTHER SUPPORT #
####################################
ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq (on, $(strip $(FEATURE_IBSI_RMD)))
COMPONENT_CC_DEFINES+= FEATURE_IBSI_RMD
endif

ifeq ($(FEATURE_SAM),used)
COMPONENT_CC_DEFINES+=SAM_USED
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################

