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
#  Description  :  Script to compile NS library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: SELVAKUMAR V $$Date: 2013/11/27 10:04:17 $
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
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
# Variables for RNC buidl for evolution

#*********Main source include file***************************************
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_notification_services)/ns_libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rnc_server)/common_defs.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := notification_services

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

ifeq (debug, $(NDS_BUILD_TYPE))
  ifneq (1, $(DIAG_DEBUG_LEVEL))
    ifneq (2, $(DIAG_DEBUG_LEVEL))
      ifneq (3, $(DIAG_DEBUG_LEVEL))
        ifneq (4, $(DIAG_DEBUG_LEVEL))
          ifneq (5, $(DIAG_DEBUG_LEVEL))
            ifneq (6, $(DIAG_DEBUG_LEVEL))
              ifneq (7, $(DIAG_DEBUG_LEVEL))
                ifneq (8, $(DIAG_DEBUG_LEVEL))
                  ifneq (9, $(DIAG_DEBUG_LEVEL))
                    DIAG_DEBUG_LEVEL:=0
                  endif
                endif
              endif
            endif
          endif
        endif
      endif
    endif
  endif
else
  DIAG_DEBUG_LEVEL:=0
endif

ifeq (debug, $(NDS_BUILD_TYPE))
DIAG_DEBUG_LEVEL=9
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

ifeq ($(FEATURE_ANDROID_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_ANDROID_SUPPORT
endif

ifeq ($(FEATURE_ANDROID_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_ANDROID_SUPPORT
endif

#*********************************************************
# Include paths for this component
#*********************************************************

#************************************************************************
# Include Source makefile
#************************************************************************
COMPONENT_SOURCE_LIBRARIES = NS

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
ifeq (MW_PROCESS, $(strip $(EVOLUTION_PROCESS_TYPE)))
COMPONENT_SOURCE_LIBRARIES += rnc_server
endif
else
COMPONENT_SOURCE_LIBRARIES += rnc_server
endif

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
ifeq ($(APP), NSCLIENT)
COMPONENT_SOURCE_LIBRARIES += NSClient
endif
else
ifeq ($(FEATURE_ANDROID_SUPPORT),used)
COMPONENT_SOURCE_LIBRARIES += NSClient
endif
endif

ifeq ($(BUILD_UNIT_TEST), yes)
COMPONENT_SOURCE_LIBRARIES += unittest
endif

#COMPONENT_SOURCE_LIBRARIES += TMS

ifeq ($(strip $(FEATURE_MQTT_CLIENT_SUPPORT)), used)
ifeq ($(filter-out epg droid, $(APP)),)
COMPONENT_SOURCE_LIBRARIES += rnc_mqtt
endif
endif
#************************************************************************
# SSL shared library compilation for XCL XMPP client.
#***********************************************************************
ifeq ($(strip $(FEATURE_SSL)), used)
ifneq ($(strip $(FEATURE_LINK_SSL_SO)), used)
all::sslSharedLib

.PHONY: sslSharedLib

sslSharedLib:
	-@echo "+++++++++ Notification Service MAKE FILE Compiling SSL++++++++++++++"
	# @$(COMMANDS_CP) -vf $(VOB_ROOT)/MHC_SSL/openssl/crypto/obj_mac.num $(VOB_ROOT)/MHC_SSL/openssl/crypto/objects
	# @chmod 777 $(VOB_ROOT)/MHC_SSL/openssl/crypto/objects/obj_mac.num
	$(NDS_MAKE) build_libs CC=$(strip $(LOCAL_PLATFORM_CC)) -C $(VOB_ROOT)/$(LIBRARIES_SRCDIR_MHC_SSL)/openssl

$(warning " LIB PATH1 :: = $(COMPONENT_SHARED_LIBRARIES)")
SSL_LIBS:=$(VOB_ROOT)/$(LIBRARIES_SRCDIR_MHC_SSL)/openssl
COMPONENT_SHARED_LIBRARIES += $(SSL_LIBS)/libcrypto.so
COMPONENT_SHARED_LIBRARIES += $(SSL_LIBS)/libssl.so
$(warning " LIB PATH2 :: = $(COMPONENT_SHARED_LIBRARIES)")
else
$(warning " PREBUILT LIB PATH1 :: = $(COMPONENT_SHARED_LIBRARIES)")
SSL_LIBS:=$(VOB_ROOT)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)
COMPONENT_SHARED_LIBRARIES += $(SSL_LIBS)/libcrypto.so
COMPONENT_SHARED_LIBRARIES += $(SSL_LIBS)/libssl.so
$(warning " PREBUILT LIB PATH2 :: = $(COMPONENT_SHARED_LIBRARIES)")
endif
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

