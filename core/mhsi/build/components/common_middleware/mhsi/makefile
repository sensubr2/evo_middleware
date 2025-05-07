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
LIBRARIES_INCDIR_mhsi_inc     := common_middleware/mhsi/inc
LIBRARIES_INCDIR_mhsi_cc_inc  := common_middleware/mhsi/cc/inc
LIBRARIES_INCDIR_mhsi_qc_inc  := common_middleware/mhsi/qc/inc
LIBRARIES_INCDIR_dbengine_inc := information_services/dbengine/inc
LIBRARIES_INCDIR_sysinit_inc  := system_control_and_diagnostics/sysinit/inc
LIBRARIES_INCDIR_mhc_inc      := misc_libraries/mhc/inc
LIBRARIES_INCDIR_zlib_inc     := misc_libraries/zlib/inc
LIBRARIES_INCDIR_zlib_src_inc := misc_libraries/zlib/src/inc
LIBRARIES_INCDIR_binxml       := misc_libraries/binxml/inc

# Define sub-libraries for SIM server
LIBRARIES_DIR_mhsi := common_middleware/mhsi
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

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhsi)/cc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhsi)/qc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_evolution)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_zlib)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_binxml)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_systemstring)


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
MHSI_DEBUG_LEVEL:=0
DIAG_DEBUG_LEVEL:=0
MHSI_QC_DEBUG_LEVEL:=0
COMPONENT_CC_DEFINES+=MHSI_FS_BFS_USED
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=MHSI_DEBUG_LEVEL=$(MHSI_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=MHSI_QC_DEBUG_LEVEL=$(MHSI_QC_DEBUG_LEVEL)
endif
endif
#Enable the below define to print the complete Global list of MHSI
#COMPONENT_CC_DEFINES+=MHSI_GLOBAL_DATA_PRINT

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

