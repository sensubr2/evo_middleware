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
COMPONENT_NAME:=vws_core_nwm

export VWS_CORE_ROOT = $(VWS_ROOT)/core

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
ifeq ($(USE_EMAKE), YES)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_vws)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_vws)/core/libraries.mk
endif
endif

include src.mk

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_vws/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_vws/src/core/proxy/inc
else

ifeq (used, $(strip $(FEATURE_SESSION_GUARD)))
COMPONENT_CC_DEFINES+= SESSION_GUARD_ENABLED
ifeq (used, $(strip $(FEATURE_CSDS_SUPPORT)))
COMPONENT_CC_DEFINES+= CSDS_SUPPORT_ENABLED
endif
ifeq ($(IVP_VWS_OAUTH_DEBUG), on)
COMPONENT_CC_DEFINES+=IVP_VWS_OAUTH_DEBUG_WITH_PRINTF
endif
endif

ifeq (used, $(strip $(FEATURE_WIFI_USB_CLIENT_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_WIFI_USB_CLIENT_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq (used, $(strip $(FEATURE_WIFI_CLIENT_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_WIFI_USB_CLIENT_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq (used, $(strip $(FEATURE_DYNAMIC_RETURNPATH)))
COMPONENT_CC_DEFINES+= FEATURE_DYNAMIC_RETURNPATH
endif

ifeq (on, $(strip $(QTWEBDRIVER)))
COMPONENT_CC_DEFINES+= ENABLE_WEBDRIVER
endif

# Enable VWS milestone logs
ifeq ($(IVP_VWS_MILESTONE_DEBUG), printf)
COMPONENT_CC_DEFINES+=IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF
endif
ifeq ($(IVP_VWS_MILESTONE_DEBUG), syslog)
COMPONENT_CC_DEFINES+=IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG
endif

ifeq (used, $(strip $(FEATURE_CLOUD_LOGGER)))
COMPONENT_CC_DEFINES+=ENABLE_CLOUD_LOGGING
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cloudlogger_client)
endif

ifeq ($(strip $(FEATURE_DV3_OPENGL_MULTI_PROC)), used)
COMPONENT_CC_DEFINES+=ENABLE_DV3_OPENGL_MULTI_PROC_MODE
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwsc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/evo/utils/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/evo/server/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/proxy/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/csds_client/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/VGV/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/DRMA/include


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)

ifneq ($(strip $(FEATURE_LINK_SSL_SO)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/openssl/include
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)/include/
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_AppEngine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_httpserver)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_sdlm_client)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/nwm/inc
endif

ifeq ($(USE_ATG_MEMCHECK),YES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/src/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/src/hlp
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

