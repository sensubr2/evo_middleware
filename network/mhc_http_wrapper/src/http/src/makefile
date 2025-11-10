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
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile  MHC HTTP Wrapper component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: Nagarjuna E $$Date: 31/10/2011 14:40:17 $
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

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_http_api)
#SOURCE_OFFSET:=src/
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhc_http_wrapper)/libraries.mk
include src.mk
#include $(SOURCE_OFFSET)src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := http_api


#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES :=

COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=";"
COMPONENT_CC_DEFINES+=LINT_RESTORE=";"

COMPONENT_CC_DEFINES += _USE_SYSCONF            		# Load HTTP properties from the HTTP.cfg file
COMPONENT_CC_DEFINES += _USE_DIAG

DIAG_DEBUG_LEVEL:=0
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES += _DEBUG_LOG_FCT          		# To trace function names (in & out)
COMPONENT_CC_DEFINES += _DEBUG_LOG_PARAMS       		# To trace functions parameters
COMPONENT_CC_DEFINES +=  HTTP_ENABLE_LIBCURL_LOGS
endif

#************************************************************
# To get Logs in RELEASE MODE, enable switch RELEASE_DBG
# and set the debug level to 9
#************************************************************

#COMPONENT_CC_DEFINES += _USE_LIBC_ALLOC         		# To use malloc and free from the stdlibc
#COMPONENT_CC_DEFINES += _MEMMAN_DFLT_POOL       		# In order to use the default pool
COMPONENT_CC_DEFINES += SET_CURL_MULTI_OPTIONS
COMPONENT_CC_DEFINES += HTTP_MEMMAN_USE_MACRO   		# Enable memory leak testing

#Scheduler defines
#COMPONENT_CC_DEFINES += HTTP_SCHEDULER_ALARMS_DESACTIVATE  	#deactivate alarms
#COMPONENT_CC_DEFINES += HTTP_HANDLE_GROUP_OF_FD  			#activate fds group handling

ifeq ($(FEATURE_HTTP_MSG_ENCRYPTION_SUPPORT),used)
COMPONENT_CC_DEFINES+=USE_HTTP_SAC
endif

ifeq ($(FEATURE_REMOTEDIAG_PANORAMA),used)
COMPONENT_CC_DEFINES+=HTTP_CURL_SGW
endif

ifeq ($(FEATURE_URL_SPACE_HANDLING),used)
COMPONENT_CC_DEFINES+=HTTP_CURL_URL_SPACE_HANDLING
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhc_http_wrapper)/http/inc
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhc_http_wrapper)/lib/curl/curl_v7_57_0/inc/private/
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_mhc_http_wrapper)/lib/curl/curl_v7_57_0/inc/public/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
