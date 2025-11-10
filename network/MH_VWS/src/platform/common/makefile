#############################################################################
#  Copyright (c) 2013  : Cisco Systems, Inc.
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Systems, Inc. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile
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
#  Name                                Description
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
NDS_CODE_ORIGIN=CF
COMPONENTS_DIR:=$(NDS_ROOT)/components


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=vws_platform_common
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
endif

#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_vws/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_vws/src/platform/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_vws/src/platform/common/inc

ifeq ($(USE_ATG_MEMCHECK),YES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/src/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/src/hlp
endif

else

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)/../common/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include

ifeq ($(USE_EMAKE), YES)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_vws)/libraries.mk
#include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_vws)/core/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_vws)/platform/libraries.mk
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_SAFEC_LIB_SUPPORT
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)

endif

ifeq ($(ENABLE_VWS_MEMORY_PROFILING), used)
COMPONENT_CC_DEFINES+=ENABLE_VWS_MEMORY_PROFILING
endif

COMPONENT_C_FILES :=
COMPONENT_C_FILES += src/vws_util.c
#COMPONENT_C_FILES += src/vws_bit_array.c
COMPONENT_C_FILES += src/vws_json.c
COMPONENT_C_FILES += src/vws_init_helper.c
#COMPONENT_C_FILES += src/vws_asn1.c

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

