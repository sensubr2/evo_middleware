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
#  Description  :  Script to compile common_utils component C, CPP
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
#  COMPONENT_C_FILES                    List of ".c", ".cpp" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhc_http_wrapper)/libraries.mk

include src.mk
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := http_curl

COMPONENT_CC_DEFINES := HAVE_CONFIG_H
COMPONENT_CC_DEFINES += _USE_SYSCONF            # Load HTTP properties from the HTTP.cfg file
COMPONENT_CC_DEFINES += HTTP_MEMMAN_USE_MACRO   # Enable memory leak testing
COMPONENT_CC_DEFINES += HTTP_ENABLE_LIBCURL_LOGS  # Always enable libcurl traces : the associated diag segment displays it or not.
COMPONENT_CC_DEFINES += HAVE_STRUCT_TIMEVAL
COMPONENT_CC_DEFINES += SET_CURL_MULTI_OPTIONS

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+=CURL_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=CURL_BUILD_TARGET="\"$(NDS_PLATFORM)\""

ifeq (debug_selected, $(NDS_BUILD_TYPE))
## in debug_selected mode the debugs should be enable through debug_defines.mk
include $(NDS_ROOT)/debug_defines.mk
endif

ifeq ($(FEATURE_HTTP_MSG_ENCRYPTION_SUPPORT),used)
COMPONENT_CC_DEFINES += USE_HTTP_SAC
endif

ifeq ($(FEATURE_REMOTEDIAG_PANORAMA),used)
COMPONENT_CC_DEFINES+=HTTP_CURL_SGW
endif

#******** Enable for SSL mappers *****************	
ifeq ($(FEATURE_IP_SECURE_SOCKETS),used)
COMPONENT_CC_DEFINES += HTTP_USE_SSL
COMPONENT_CC_DEFINES += ZLIB
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=
	COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhc_http_wrapper)/lib/curl/curl_v7_57_0/inc/private/
	COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhc_http_wrapper)/lib/curl/curl_v7_57_0/inc/public/
	COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhc_http_wrapper)/lib/curl/curl_v7_57_0/src/
    COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhc_http_wrapper)/lib/upset/inc
    COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhc_http_wrapper)/http/inc
    COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemtime/inc/
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc

#******** Enable for SSL mappers *****************	
ifeq ($(FEATURE_IP_SECURE_SOCKETS),used)
ifneq ($(strip $(FEATURE_LINK_SSL_SO)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/openssl/include
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)/include/
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_zlib)
endif

ifeq ($(MIDDLEWARE), core)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
endif

ifeq ($(FEATURE_ANDROID_SUPPORT),used)
 COMPONENT_CC_DEFINES+=ENABLE_ANDROID_SUPPORT
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
