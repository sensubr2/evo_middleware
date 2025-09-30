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
#  Author       :  Manmohan D
#  Type of file :  makefile
#  Description  :  Script to compile NetFront browser library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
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

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk


COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_netfrontbrowser)

SOURCE_OFFSET:=

include src.mk

COMPONENT_TREAT_C_EXTENSION_AS_c:=YES
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************


#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := netfrontbrowser

#*********************************************************
# Create NF Resources File
#*********************************************************
default: all


ifeq ($(NDS_HOST),linux)
    LOCAL_FAT:=buildfat.lnx
else
    LOCAL_FAT:=BuildFAT.exe
endif
ifeq ($(NDS_HOST),linux)
    LOCAL_JS_MIN:=jsmin.lnx
else
    LOCAL_JS_MIN:=jsmin.exe
endif

ifeq ($(JSDOC), on)
    JS_DOC_OPTION:=ON
else
    JS_DOC_OPTION:=OFF
endif

export BUILD_JS_BAKE:=$(LOCAL_JS_MIN)
export BUILD_FAT:=$(LOCAL_FAT)
export JS_DOC_GEN:=$(JS_DOC_OPTION)

ifeq ($(USE_EMAKE), YES)
       .NOTPARALLEL:build_extensions
endif

build_extensions:
	${ANT_HOME}/bin/ant -buildfile Tools/BuildXML/build.xml

filelist.c :	build_extensions

all::	build_extensions

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=


COMPONENT_CC_DEFINES+=$(CUSTOMER)

COMPONENT_CC_DEFINES+=NETFRONT_BROWSER_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=NETFRONT_BROWSER_BUILD_TARGET="\"$(NDS_PLATFORM)\""

# Define Specific to platform for this component
#*********************************************************
ifeq ($(strip $(PLATFORM_API)), 40)
COMPONENT_CC_DEFINES+=API=40
endif

ifeq ($(strip $(PLATFORM_HDI)), 40)
COMPONENT_CC_DEFINES+=HDI=40
endif

ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif

ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

#*******IEX LOGGER****#
ifeq ($(DEBUG_LOG_IEX_LOGGER), used)
COMPONENT_CC_DEFINES+= NF_IEX_DEBUG
endif
#*******IEX LOGGER****#

ifeq ($(strip $(PLATFORM_API_MIPS)), 40 MIPS)
COMPONENT_CC_DEFINES+=API=40 MIPS
endif

ifeq ($(strip $(PLATFORM_API_BROADCOM)), 40 BROADCOM)
COMPONENT_CC_DEFINES+=API=40 BROADCOM
endif

ifeq ($(strip $(PLATFORM_EXCLUDE_DEPRECATED_API)), EXCLUDE_DEPRECATED_API)
COMPONENT_CC_DEFINES+=EXCLUDE_DEPRECATED_API
endif

ifeq ($(strip $(PLATFORM_signed-char)), signed-char)
COMPONENT_CC_DEFINES+=signed-char
endif

ifeq ($(strip $(DRIVERS_API)), hdi)
COMPONENT_CC_DEFINES+=DRIVER_TYPE_HDI
endif

ifeq (used, $(strip $(FEATURE_SKIPPED_SERVICE)))
COMPONENT_CC_DEFINES+= FEATURE_SKIPPED_SERVICE
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=ENABLE_NETFRONT_ENGINE_DEBUG
ifeq ($(strip $(DRIVERS_API)), cdi)
COMPONENT_CC_DEFINES+=ENABLE_NF_URL_TESTING
endif
endif

ifeq ($(NDS_BUILD_TYPE), release)
ifeq ($(strip $(DRIVERS_API)), cdi)
ifeq ($(NF_URL_TESTING), on)
COMPONENT_CC_DEFINES+=ENABLE_NF_URL_TESTING
endif
endif
endif

ifeq (used, $(strip $(FEATURE_OVERLAY_APP)))
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
endif

ifeq (used, $(strip $(FEATURE_CMAF)))
COMPONENT_CC_DEFINES+= FEATURE_CMAF
endif

ifeq (used, $(strip $(FEATURE_APPSTORE)))
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_NOTIFICATION_SERVICES_SUPPORT
endif

# Enable MULTI PROCESS FEATURE related macros as AppMgr headers 
# Note: Netfront is within MW process
ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+= FEATURE_MULTI_PROC_SYSTEM
COMPONENT_CC_DEFINES+= ENABLE_MULTI_PROCESS_FRAMEWORK
endif

ifeq (used, $(strip $(FEATURE_IP_HTTP_TS_PLAYBACK)))
COMPONENT_CC_DEFINES+= FEATURE_IP_HTTP_TS_PLAYBACK
endif

ifeq (used, $(strip $(FEATURE_NONTS_PLAYBACK)))
COMPONENT_CC_DEFINES+= FEATURE_NONTS_PLAYBACK
endif

ifeq (used, $(strip $(FEATURE_OPTIMIZED_SERVICE_LIST)))
COMPONENT_CC_DEFINES+= FEATURE_OPTIMIZED_SERVICE_LIST
endif

ifeq (used, $(strip $(FEATURE_BISS)))
COMPONENT_CC_DEFINES+= FEATURE_BISS
endif

ifeq (used, $(strip $(FEATURE_ALL_SUBTITLING_SERVICES)))
COMPONENT_CC_DEFINES+= FEATURE_ALL_SUBTITLING_SERVICES
endif

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_GLOBAL_SEARCH)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_RICH_METADATA)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_METADATA_IMAGE_CACHING)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_WISHLIST)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
endif
endif
endif
endif

##### Feature Specific Defines for this component #######
#*********************************************************
# New blitter support
#*************************************************
ifeq (used, $(strip $(FEATURE_HD_OSD)))
COMPONENT_CC_DEFINES+=HD_GRAPHICS
endif

#*********************************************************
# Application Signing support
#*************************************************
ifeq (used, $(strip $(FEATURE_APPLICATION_SIGNING)))
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
endif

ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
endif

#For Backward Compatibility
ifeq (used, $(strip $(FEATURE_IP)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_LONG_REPEAT_KEY_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_LONG_REPEAT_KEY_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_NETFRONT_BROWSER)))
COMPONENT_CC_DEFINES+= FEATURE_NETFRONT_BROWSER
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq ($(APP), droid)
COMPONENT_CC_DEFINES+= ENABLE_NF_TESTSUITE

ifeq (used, $(strip $(CUNIT_FRAME_WORK)))
COMPONENT_CC_DEFINES+= CUNIT_FRAME_WORK
endif
endif

COMPONENT_CC_DEFINES+=$(NETFRONT_BROWSER_CONFIGURATION_DEFINES)

ifeq ($(strip $(FEATURE_ANIMAGIK)), used)
ifeq ($(strip $(FEATURE_ANIMAGIK_VERSION)), 3)
COMPONENT_CC_DEFINES+=FEATURE_ANIMAGIK_V3
endif
endif

ifeq (used, $(strip $(FEATURE_CHINESE_INPUT_METHOD)))
COMPONENT_CC_DEFINES+= FEATURE_CHINESE_INPUT_METHOD
endif

#NETFRONT FEATURE_ALL defines started
ifeq ($(NETFRONT_CI_COMPILATION), on)
COMPONENT_CC_DEFINES+= FEATURE_NETFRONT_ALL_ON
COMPONENT_CC_DEFINES+= FEATURE_BISS
COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
COMPONENT_CC_DEFINES+= FEATURE_ALL_SUBTITLING_SERVICES
COMPONENT_CC_DEFINES+= FEATURE_IP_HTTP_TS_PLAYBACK
COMPONENT_CC_DEFINES+= FEATURE_NONTS_PLAYBACK
COMPONENT_CC_DEFINES+= FEATURE_OPTIMIZED_SERVICE_LIST
COMPONENT_CC_DEFINES+= HD_GRAPHICS
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_LONG_REPEAT_KEY_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
COMPONENT_CC_DEFINES+= FEATURE_CHINESE_INPUT_METHOD
COMPONENT_CC_DEFINES+= FEATURE_ANIMAGIK_V3
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_TVPAY)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_animagik)/v3_0/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_storage_util)/src/nvram/code/nvmapper/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_appengine)/code/storage/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_appengine)/code/include/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_appengine)/code/pinyin/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)/../xtvser/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/application/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/navigation/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/peer/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/platform/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/ui/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/plugin/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_netfrontbrowser)/netfrontadaptationlayer/Plate/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)

ifeq (used, $(strip $(FEATURE_CMAF)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_notification_services)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rnc)
endif

# Including cunit headers files from core directly
ifeq ($(APP), droid)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/core_4_0/cunit/code
endif

ifeq ($(strip $(MHDK_STBS)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq ($(DRIVERS_API),cdi)
NF_INC_LOCATION:=$(NDS_PLATFORM)/netfrontengine
else
NF_INC_LOCATION:=netfront/$(NDS_PLATFORM)
endif
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/nds/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/nds/slim/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/nds/ebl
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/browserlib/common/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/slim
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/slim/libwww/dom/private
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/package/slim
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/merge
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/merge/slim
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/merge/slim/slim
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/merge/slim/slim/slim
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/merge/slim/slim/slim/hbbtv
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/merge/slim/package/slim
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/merge/slim/package/slim/slim
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/jsb/jsbinding/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/base_headers/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/ccconfig_predefined/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/js/js/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/clib/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/unicode/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/encode/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/string/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/coll/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/regexp/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/tick/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/vocab/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/js/jsutil/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/js/jsparser_y/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/uri/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/datetime/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/peer/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/source_string/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/memory/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/global_vars_static/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/global_env/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/js/jsexec/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/eblsrc/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/eblsrc/private
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/js/js/src
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/log/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/jsb/jsbinding/include/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/niv/eventloop/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/js/jsre/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/js/jsparser/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/job/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/socket/include
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/libraries/$(NF_INC_LOCATION)/$(NDS_BUILD_TYPE)/h/browserlib/src/nf4libs/sii/regexp/include/sii/

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_TI_NDS_Middleware)/MHW_IPStack/NET/MHWNETWORK/librairies/zappeur/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_TI_NDS_Middleware)/MHW_IPStack/NET/MHWNETWORK/librairies/zappeur

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

