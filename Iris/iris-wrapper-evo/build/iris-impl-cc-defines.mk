#############################################################################
#  Copyright (c) 2022  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  This makefile appends 'COMPONENT_CC_DEFINES' with all the
#                  compiler defines required by code in this component.
#                  It is preferable to define all the middleware based defines
#                  in this file so that it is easy to see all dependencies.
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#
##############################################################################

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES+= BUILD_TYPE_DEBUG
else
# For MW 'release' builds, DIAG logging not supported. In those builds if
# 'IRIS_SDK_BUILD_TYPE' is 'release_dbg' or 'debug', enable debug logging

  ifneq (, $(filter release_dbg debug, $(IRIS_SDK_BUILD_TYPE)))
    $(warning INFO: IRIS_SDK_BUILD_TYPE is '$(IRIS_SDK_BUILD_TYPE)')
    ifeq ($(IRIS_SDK_BUILD_TYPE), release_dbg)
      COMPONENT_CC_DEFINES+= BUILD_TYPE_RELEASE_DBG
    else ifeq ($(IRIS_SDK_BUILD_TYPE), debug)
      COMPONENT_CC_DEFINES+= BUILD_TYPE_DEBUG
    endif
  else
    COMPONENT_CC_DEFINES+= BUILD_TYPE_RELEASE
  endif
endif

ifeq ($(IRIS_DATA_FILTER_ON_SCD_XCONN),used)
  # To get Client_SVM_XCON_RESMON from core_4_0/include/xconn.h, we need
  # ENABLE_MHC_SUPPORT to be defined.
  ifeq (used, $(strip $(FEATURE_MHC_SUPPORT)))
    COMPONENT_CC_DEFINES += ENABLE_MHC_SUPPORT
  endif
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_NOTIFICATION_SERVICES
endif

ifeq (used, $(strip $(FEATURE_DISABLE_NS_INIT_FOR_DAI_SDK)))
COMPONENT_CC_DEFINES+= DISABLE_NS_INIT_FOR_DAI_SDK
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif


# ENABLE_IRIS_IMPL_UTIL_VERBOSE_LOGGING enables more detailed verbose logging
# which is sometimes useful during development/integration stages.
# This enables IRIS_LOG_VERBOSE in iris-wapper-log.h.
# DO NOT DELIVER: Only enable it locally during issue investigation if required.
# COMPONENT_CC_DEFINES += ENABLE_IRIS_IMPL_UTIL_VERBOSE_LOGGING

# To Enable IRIS SDK IP Support Functionalities and MPL Wrappers
ifeq (used, $(strip $(IRIS_IP_SUPPORT)))
  COMPONENT_CC_DEFINES+= ENABLE_IRIS_MPL_IP_SUPPORT

  #Enable MPL HTTP Wrapper
  ifeq (used, $(strip $(ENABLE_IRIS_MPL_HTTP_WRAPPER)))
    COMPONENT_CC_DEFINES+=ENABLE_IRIS_MPL_HTTP_WRAPPER
  endif

#Enable MPL XML Wrapper
  ifeq (used, $(strip $(ENABLE_IRIS_MPL_XML_PARSER)))
    COMPONENT_CC_DEFINES+=ENABLE_IRIS_MPL_XML_PARSER
  endif

#Enable MPL HTTP SSL support
  ifeq ($(FEATURE_IP_SECURE_SOCKETS),used)
    COMPONENT_CC_DEFINES+=IRIS_HTTP_USE_SSL
  endif

# Enable HTTP client support
  ifeq ($(MHC_HTTP_WRAPPER_USES),HTTP_LIBCURL)
    COMPONENT_CC_DEFINES+=MHC_HTTP_CLIENT_ENABLED
  endif

# defines required by http apis header files reference
  COMPONENT_CC_DEFINES += LINT_ERRORS_ONLY=";"
  COMPONENT_CC_DEFINES += LINT_RESTORE=";"
endif

#Enable external storage support
ifeq ($(IRIS_EXTERNAL_FS_SUPPORT),used)
COMPONENT_CC_DEFINES+=IRIS_EXTERNAL_FS_SUPPORT
endif

ifeq ($(FEATURE_EXT2_SUPPORT), used)
COMPONENT_CC_DEFINES+=IRIS_EXT2_SUPPORT
endif

#Enable flash storage support
ifeq ($(IRIS_FLASH_FS_SUPPORT),used)
COMPONENT_CC_DEFINES+=IRIS_FLASH_FS_SUPPORT
endif
