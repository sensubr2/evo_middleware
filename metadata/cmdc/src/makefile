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
#  Description  :  Script to compile information_services SIM library component C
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
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
COMPONENTS_DIR:=$(NDS_ROOT)/components

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=cmdc

# Fusion Source
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
ifeq ($(USE_EMAKE), YES)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_cmdc)/libraries.mk
endif
endif

include src.mk

#*********************************************************
# Set the NDS_CODE_ORIGIN variable
#*********************************************************
NDS_CODE_ORIGIN:=IN

ifeq ($(FEATURE_ALL_3),used)
FEATURE_HE_PURCHASE_SUPPORT:=used
endif

#*********************************************************
# Compiler defines for this component
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_CC_DEFINES:=
else
COMPONENT_CC_DEFINES:=LINT_ERRORS_ONLY=";"
COMPONENT_CC_DEFINES+=LINT_RESTORE=";"
COMPONENT_CC_DEFINES+=EVOLUTION_CMCF_MUTEX_INIT_USED=1
COMPONENT_CC_DEFINES+=EVOLUTION_CI_BUILD_TEMP_FIX=1
endif

#*********************************************************
# List of libraries required by this component:
#*********************************************************
# Fusion Source
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
ifneq (,$(findstring HEADEND_METADATA_CMDC,$(FUSION_PROFILE_DEFINES)))
    COMPONENT_SOURCE_LIBRARIES:=cmdc_response
ifneq (,$(findstring HEP,$(FUSION_PROFILE_DEFINES)))
    COMPONENT_SOURCE_LIBRARIES+=cmdc_hep
endif
endif
ifeq '$(findstring BSKYB_SUPPORT_HEP_WITH_OIG,$(FUSION_PROFILE_DEFINES))' 'BSKYB_SUPPORT_HEP_WITH_OIG'
    COMPONENT_SOURCE_LIBRARIES:=cmdc_hep
    COMPONENT_SOURCE_LIBRARIES+=cmdc_response
endif
#Evolution source
else
	COMPONENT_SOURCE_LIBRARIES:=cmdc_response
ifeq ($(FEATURE_HE_PURCHASE_SUPPORT), used)
	COMPONENT_SOURCE_LIBRARIES+=cmdc_hep
endif	
endif



#*********************************************************
# Include paths for this component
#*********************************************************
# Fusion Source
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS:= \
$(COMPONENTS_DIR)/misc_libraries/cmdc/inc \
$(COMPONENTS_DIR)/misc_libraries/cmdc/src/inc \
$(COMPONENTS_DIR)/misc_libraries/cmdc/src/cmdc_response \
$(COMPONENTS_DIR)/misc_libraries/cmdc/src/hep/inc \
$(COMPONENTS_DIR)/misc_libraries/http/inc \
$(COMPONENTS_DIR)/system_libraries/diag/inc         \
$(COMPONENTS_DIR)/system_libraries/memman/inc \
$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
$(COMPONENTS_DIR)/system_libraries/systemconfig/inc \
$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
$(COMPONENTS_DIR)/system_libraries/systemitc/inc
#Evolution
else
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmdc)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmdc)/src/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmdc)/src/cmdc_response
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmdc)/src/cmdc_hep/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
    COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################

