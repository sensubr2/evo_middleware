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
#  Description  :  Script to compile plugins of GSA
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

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
    GSA_MIDDLEWARE:=fusion
else
    LIBRARIES_MAKEDIR_plugin := $(LIBRARIES_SRCDIR_gsa)/plugin
    LIBRARIES_OUTDIR_plugin := $(LIBRARIES_SRCDIR_gsa)/plugin

    COMPONENTS_DIR:= $(NDS_ROOT)/components
    SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_gsa)
    GSA_MIDDLEWARE:=evolution
endif

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := plugin

ifneq ($(NDS_BUILD_SYSTEM), FUSION)

#*********************************************************
# Compiler defines for this component for EVOLUTION
#*********************************************************

COMPONENT_CC_DEFINES :=

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_pcdb)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_pcdb)/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_gsa)/plugin/evolution/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/content_util/code/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)

ifeq ($(IGNORE_UNSUPPORTED_GSA_PARAMS), used)
COMPONENT_CC_DEFINES+=GSA_DVR_PLUGIN_IGNORE_UNSUPPORTED_GSA_PARAMS
endif

ifeq ($(FEATURE_LOCALSI_PLUGIN), used)
COMPONENT_CC_DEFINES+= ENABLE_LOCALSI_PLUGIN
ifeq ($(FEATURE_MHSI_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_GSA_LOCAL_SI_PLUGIN_MHSI
endif
ifeq ($(GSA_LOCALSI_PLUGIN_STAT_D), ON)
ifeq ($(CMCF_D), ON)
COMPONENT_CC_DEFINES+=ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
endif
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
endif
ifeq ($(GSA_LOCALSI_PLUGIN_D), ON)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
endif
endif

ifeq ($(FEATURE_PLANNER_OFFLINE_CACHE), used)
COMPONENT_CC_DEFINES+=GSA_DVR_PLUGIN_PLANNER_OFFLINE_CACHE
endif

endif

ifeq ($(FEATURE_MHSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_MHSI_SUPPORT
endif

#The below is to get Debugs
ifeq ($(GSA_DVR_PLUGIN_D), ON)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
endif

ifeq ($(GSA_DVR_PLUGIN_STAT_D), ON)
ifeq ($(CMCF_D), ON)
COMPONENT_CC_DEFINES+=ENABLE_GSA_DVRPLUGIN_MEMORY_STATS
endif
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
