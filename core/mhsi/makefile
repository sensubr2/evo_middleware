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
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhsi)
SOURCE_OFFSET:=./

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
# Define the include directories for building MHSI
LIBRARIES_INCDIR_mhsi_inc     := information_services/sim/src/server/mhsi/inc
LIBRARIES_INCDIR_mhsi_cc_inc  := information_services/sim/src/server/mhsi/cc/inc
LIBRARIES_INCDIR_mhsi_qc_inc  := information_services/sim/src/server/mhsi/qc/inc
LIBRARIES_INCDIR_dbengine_inc := information_services/dbengine/inc
LIBRARIES_INCDIR_sysinit_inc  := system_control_and_diagnostics/sysinit/inc
LIBRARIES_INCDIR_mhc_inc      := misc_libraries/mhc/inc
LIBRARIES_INCDIR_zlib_inc     := misc_libraries/zlib/inc
LIBRARIES_INCDIR_zlib_src_inc := misc_libraries/zlib/src/inc
LIBRARIES_INCDIR_binxml       := misc_libraries/binxml/inc
LIBRARIES_INCDIR_systemstring := system_libraries/systemstring/inc

# Define sub-libraries for SIM server
LIBRARIES_DIR_mhsi := information_services/sim/src/server/mhsi
endif

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := mhsi

#*********************************************************
# Compiler defines for this component - common
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=MHSI_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=MHSI_BUILD_TARGET="\"$(NDS_PLATFORM)\""
#COMPONENT_CC_DEFINES+=VERSION_STR="\"$(MHSI_VERSION)\""

#########################
# MHSI SUB MODULES  #
#########################
LIBRARIES_MAKEDIR_cc := $(LIBRARIES_MAKEDIR_mhsi)/cc/src
LIBRARIES_OUTDIR_cc := $(LIBRARIES_MAKEDIR_mhsi)/cc/src
LIBRARIES_MAKEDIR_qc := $(LIBRARIES_MAKEDIR_mhsi)/qc/src
LIBRARIES_OUTDIR_qc := $(LIBRARIES_MAKEDIR_mhsi)/qc/src

ifeq ($(FEATURE_IBSI_RMD), on)
LIBRARIES_MAKEDIR_rmd := $(LIBRARIES_MAKEDIR_mhsi)/rmd
LIBRARIES_OUTDIR_rmd := $(LIBRARIES_MAKEDIR_mhsi)/rmd
endif

ifeq ($(MOCK_FULL_STACK_IBSI), on)
LIBRARIES_MAKEDIR_demo := $(LIBRARIES_MAKEDIR_mhsi)/demo
LIBRARIES_OUTDIR_demo := $(LIBRARIES_MAKEDIR_mhsi)/demo
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../sqlite/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhsi)/cc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhsi)/qc/inc

ifneq ($(MOCK_FULL_STACK_IBSI), on)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhsi)/demo
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_evolution)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_zlib)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_binxml)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_systemstring)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)

ifeq ($(FEATURE_IBSI_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhsi)/inc_binxml
endif

ifeq ($(FEATURE_IBSI_RMD), on)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhsi)/rmd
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


##### FUSION Changes #####
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi_inc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi_cc_inc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi_qc_inc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_dbengine_inc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sysinit_inc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_inc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_zlib_inc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_zlib_src_inc)

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/inc
endif

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
MHSI_DEBUG_LEVEL:=11
MHSI_QC_DEBUG_LEVEL:=11
DIAG_DEBUG_LEVEL:=9
COMPONENT_CC_DEFINES+=MHSI_FS_POSIX_USED
COMPONENT_CC_DEFINES+=MHSI_SUPRESS_DBENGINE_ERROR
COMPONENT_CC_DEFINES+=MHSI_DEBUG_LEVEL=$(MHSI_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=MHSI_QC_DEBUG_LEVEL=$(MHSI_QC_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=MHSI_QC_NEW_SCHEMA
COMPONENT_CC_DEFINES+=VAR_APPID
COMPONENT_CC_DEFINES+=MHSI_DISABLE_UPDATES
COMPONENT_CC_DEFINES+=MHSI_ENABLE_SYSTEMSTRING
COMPONENT_CC_DEFINES+=MHSI_ENABLE_SYSTEMALARM
COMPONENT_CC_DEFINES+=MHSI_UPDT_OVER_UPDT_OPTIMIZE_ACQUISITION
COMPONENT_CC_DEFINES+=MHSI_ENABLE_QC_API_LOCK
else
ifeq ($(MHSI_D), ON)
MHSI_DEBUG_LEVEL:=4
DIAG_DEBUG_LEVEL:=4
MHSI_QC_DEBUG_LEVEL:=3
endif

ifeq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_EMD_SUPPORT
endif

ifeq ($(IBSI_DECOMPRESSION_TYPE_XZ),on)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_DECOMPRESSION_TYPE_XZ
endif

ifeq ($(FEATURE_INFINITE_UX_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_INFINITE_UX_SUPPORT
endif

ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_SUPPORT
endif

ifeq ($(FEATURE_EXTENDED_MHSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_EXTENDED_MHSI_SUPPORT
endif

ifeq ($(FEATURE_IBSI_RMD), on)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_RMD
endif

ifeq ($(MOCK_FULL_STACK_IBSI), on)
COMPONENT_CC_DEFINES+=ENABLE_MOCK_FULL_STACK_IBSI
endif

ifeq ($(FEATURE_BFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=MHSI_FS_BFS_USED
else
COMPONENT_CC_DEFINES+=MHSI_FS_POSIX_USED
endif

ifeq ($(FEATURE_MULTI_PROC_SYSTEM),used)
COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_SUPPORT
endif

ifeq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_REF_API_SUPPORT
ifeq ($(FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT),used)
COMPONENT_CC_DEFINES+=FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
endif
endif
ifeq ($(FEATURE_EXT_EVENT_INFO),used)
COMPONENT_CC_DEFINES+=MHSI_EXTENDED_INFO_SUPPORT
endif
ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq (debug, $(NDS_BUILD_TYPE))
MHSI_DEBUG_LEVEL:=4
DIAG_DEBUG_LEVEL:=4
MHSI_QC_DEBUG_LEVEL:=3
COMPONENT_CC_DEFINES+=MHSI_DEBUG_LEVEL=$(MHSI_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=MHSI_QC_DEBUG_LEVEL=$(MHSI_QC_DEBUG_LEVEL)
endif
endif
#Enable the below define to print the complete Global list of MHSI
#COMPONENT_CC_DEFINES+=MHSI_GLOBAL_DATA_PRINT

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif
ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY)))
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_GATEWAY
endif

ifeq (used, $(strip $(FEATURE_MHSI_DIAGNOSTICS_INFO)))
COMPONENT_CC_DEFINES+= FEATURE_MHSI_DIAGNOSTICS_INFO
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ciscosafec)
endif

#########################
# MHSI SUB MODULES  #
#########################

ifeq ($(MHSI_CUNIT_TEST), YES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_DIR_mhsi)/test/mhc_mock
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_DIR_mhsi)/test/mhsi_test
LIBRARIES_OUTDIR_test := $(LIBRARIES_DIR_mhsi)/test/mhc_mock
LIBRARIES_OUTDIR_test := $(LIBRARIES_DIR_mhsi)/test/mhsi_test

DIAG_DEBUG_LEVEL:=9
COMPONENT_CC_DEFINES+=MHC_FS_POSIX_SUPPORTED
COMPONENT_CC_DEFINES+=MOCK_MHC_LOG
COMPONENT_CC_DEFINES+=MHSI_CUNIT_LOG
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/src
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/src/hlp
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/src
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/src/common


#*********************************************************
# Include paths for this component
#*********************************************************




#*********************************************************
# List of libraries required by this component:
#*********************************************************
#COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

#COMPONENT_SOURCE_LIBRARIES:=cc/src

#*********************************************************
# If component is build in debug mode then enable debug
# level for MHSI. maximum levels 12
#*********************************************************



include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################

