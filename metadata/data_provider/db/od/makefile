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

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=od

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES+=cmdc_plugin

ifeq ($(FEATURE_NPVR_SUPPORT), used)
COMPONENT_SOURCE_LIBRARIES+=pps_plugin
endif

ifeq ($(FEATURE_GSA_PURCHASE_HISTORY), used)
COMPONENT_SOURCE_LIBRARIES+=hep_plugin
endif

ifeq ($(FEATURE_PPVR_SUPPORT), used)
COMPONENT_SOURCE_LIBRARIES+=ppvr_plugin
endif

#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES :=

#*********************************************************
# If component is build in debug mode then enable debug
# level for DBO CMDC Plugin.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
ifndef $(DBO_DEBUG_LEVEL)
DBO_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=DBO_DEBUG_LEVEL=$(DBO_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DBO_DEBUG_LEVEL)
endif

ifeq ($(OD_D), ON)
DBO_DEBUG_LEVEL:=4
COMPONENT_CC_DEFINES+=DBO_DEBUG_LEVEL=$(DBO_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DBO_DEBUG_LEVEL)
endif

ifeq ($(OD_DIAGOFF_D), ON)
DBO_DEBUG_LEVEL:=4
COMPONENT_CC_DEFINES+=DBO_DEBUG_LEVEL=$(DBO_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=ENABLE_DBO_LOGS_WITHOUT_DIAG
endif

# DP_MEM_TRACE should be enabled only in debug build
# to trace memory usage of data_provider component
ifeq ($(DP_MEM_TRACE),used)
COMPONENT_CC_DEFINES+=DP_MEM_TRACE
endif
#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS :=

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


