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
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/db/db_libraries.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=service

#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES :=

#*********************************************************
# If component is build in debug mode then enable debug
# level for DB Service Module.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
ifndef $(DBS_DEBUG_LEVEL)
DBS_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=DBS_DEBUG_LEVEL=$(DBS_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DBS_DEBUG_LEVEL)
endif

ifeq ($(FEATURE_IP_CMDC_SI_CLIENT),used)
COMPONENT_CC_DEFINES+=DB_IP_CMDC_SI_CLIENT
endif

ifeq (used, $(FEATURE_TERRESTRIAL_MFN_SUPPORT))
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_MFN_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_THIRD_PARTY_SERVICES)))
COMPONENT_CC_DEFINES+= FEATURE_THIRD_PARTY_SERVICES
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

ifeq (used, $(strip $(FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_CABLESCAN)))
COMPONENT_CC_DEFINES+= FEATURE_CABLESCAN
endif

ifeq (used, $(strip $(FEATURE_SARFT_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_SARFT_SUPPORT
endif

ifeq ($(FILE_SYSTEM), FFS)
COMPONENT_CC_DEFINES+= FEATURE_FFS
endif

ifeq ($(FILE_SYSTEM), JFFS)
COMPONENT_CC_DEFINES+= FEATURE_FFS
endif

ifeq (used, $(strip $(FEATURE_VWS_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_VWS_SUPPORT
endif

# DP_MEM_TRACE should be enabled only in debug build
# to trace memory usage of data_provider component
ifeq ($(DP_MEM_TRACE),used)
COMPONENT_CC_DEFINES+=DP_MEM_TRACE
endif

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+= FEATURE_MULTI_PROC_SYSTEM
endif

ifeq (used, $(strip $(FEATURE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT)))
COMPONENT_CC_DEFINES+= ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
endif

ifeq (used, $(strip $(FEATURE_CLOUD_SYNC_SEK_UPDATE)))
COMPONENT_CC_DEFINES+= ENABLE_CLOUD_SYNC_SEK_UPDATE
endif

ifeq (used, $(strip $(FEATURE_MOST_VIEWED_SERVICES)))
COMPONENT_CC_DEFINES+= ENABLE_UPDATE_VIEWED_DURATION
endif

ifeq ($(LINEAR_DAI_DELIVERY_SYSTEM), bdl)
COMPONENT_CC_DEFINES+=ENABLE_SKEVT_B_SCHEDULE
endif

#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS :=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../system/code
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/service/src/ons/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ipc_fw)/ipcutil/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ipc_fw)/ipc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_StatEngine)

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


