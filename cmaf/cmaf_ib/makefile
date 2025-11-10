#############################################################################
#  Copyright (c) 2016  : NDS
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
#  Description  :  Script to compile CMAF components (cmaf_core & cmaf_ib)
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: Shrinivas Kamath $$Date: 18/07/2016 10:40:17 $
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

# This makefile will be used for building CMAF for PC, IB Fullstack, Unit-test, Functional-test
# Since evo_notiifcation_service is built with in this makefile PTEST_BUILD flag is not good enough
# to differentiate Unit-test & Functional-test build.
# There is a new falg introduced, CMAF_STANDALONE.

#-----------------------------------------------|
# Build profile | PTEST_BUILD | CMAF_STANDALONE |
# --------------|-------------|-----------------|
# PC (unix)     |      X      |        D        |
# Func - Test   |      D      |        X        |
# Unit - Test   |      D      |        D        |
# IB - Stack    |      X      |        X        |
#-----------------------------------------------|

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME              := cmaf_ib
CMAF_BUILD_ORDER            := quazip cmaf_core

QT_SSL                      ?= 1_0_1p

ifndef CMAF_STANDALONE
include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
CMAF_BUILD_ORDER            += evo_ns_native
endif

ifeq ($(PRE_INTEGRATED_APPS_NATIVE_XAPP_HELPER_SUPPORT), used)
CMAF_BUILD_ORDER            += libXappHelper
endif

ifeq ($(ANALYTICS_LOGGER), on)
ifeq ($(FEATURE_ANALYTICS_LOGGER_CONVIVA),used)
CMAF_BUILD_ORDER            += conviva
endif
ifeq ($(FEATURE_ANALYTICS_LOGGER_CLARISSA),used)
CMAF_BUILD_ORDER            += clarissa_client
endif
endif
# cmaf_ib has to be built after evo_ns_native
CMAF_BUILD_ORDER            += cmaf_ib

ifndef CMAF_STANDALONE
# in case of unit tests, build artifacts will not be copied to output (NDS folder)
COMPONENTS_DIR:= $(NDS_ROOT)/components
CMAF_BUILD_ORDER            += buildid
CMAF_BUILD_ORDER            += copy_artifacts

ifeq ($(FEATURE_SYSTEMTIME_WRAPPER),used)
SYSTEMTIME_LIB              ?= -L$(NDS_BUILD_ROOT)/components/$(LIBRARIES_OUTDIR_systemtime_wrapper) -lsystemtime_wrapper
endif

else
NDS_HOST                    ?= linux
endif

include $(NDS_ROOT)/hosts/$(NDS_HOST)/qmake_common.mk

default : all

# directory where compile output (object & moc files) will be placed
NDS_BUILD_ROOT              ?= $(abspath ./build)
CMAF_BUILD_OFFSET           ?= $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_cmaf_ib)
CMAF_INSTALL_DIR            ?= $(CMAF_BUILD_OFFSET)/install

QUAZIP_BUILD_OPTS           := "PREFIX=$(CMAF_INSTALL_DIR)"
QUAZIP_BUILD_OPTS           += "PLATFORM_CONFIG=IB"

CMAF_CORE_BUILD_OPTS        := $(QUAZIP_BUILD_OPTS)
CMAF_CORE_BUILD_OPTS        += "QUAZIP_INSTALL_PREFIX=$(CMAF_INSTALL_DIR)"
CMAF_CORE_BUILD_OPTS        += "CMAF_CORE_LDFLAGS=$(SYSTEMTIME_LIB)"
CMAF_CORE_BUILD_OPTS        += "SYSTEMD_LFLAGS=$(SYSTEMD_LFLAGS)"

ifeq ($(NDS_BUILD_TYPE), release)
CMAF_LOGS_ENABLE            ?= OFF
CLARISSA_BUILD_TYPE         ?= Release
else
CMAF_LOGS_ENABLE            := ON
CLARISSA_BUILD_TYPE         := Debug
endif

ifdef PTEST_BUILD
CMAF_CORE_BUILD_OPTS        += "CONFIG+=ptest_build"
endif
CMAF_CORE_BUILD_OPTS        += "CONFIG+=STB"
ifeq ($(JVM_FOR_CMAF), on)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=evojvmcontainer"
endif

ifeq ($(FEATURE_CMAF_DIAL), used)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=dialserverservice"
ifdef CMAF_DIAL_CONFIG
CMAF_CORE_BUILD_OPTS        += $(foreach dial_config,$(CMAF_DIAL_CONFIG),$(dial_config))
endif
endif

ifeq ($(FEATURE_PRE_INTEGRATED_OTT_APPS),used)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=AppFrameworkManager"
CMAF_CORE_BUILD_OPTS        += "CONFIG+=FEATURE_PRE_INTEGRATED_OTT_APPS"
CMAF_CORE_BUILD_OPTS        += "CONFIG+=$(PRE_INTEGRATED_OTT_APPS)"
CMAF_CORE_BUILD_OPTS        += "CONFIG+=$(PRE_INTEGRATED_SYS_APPS)"

ifeq ($(DEBUG_LOG_APP_PERFORMANCE),on)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=AFM_APP_PERFORMANCE_SYS_LOGS"
endif

ifdef PRE_INTEGRATED_OTT_APPS_MAX_URL_SIZE_IN_BYTES
CMAF_CORE_BUILD_OPTS        += "PRE_INTEGRATED_OTT_APPS_MAX_URL_SIZE_IN_BYTES=$(PRE_INTEGRATED_OTT_APPS_MAX_URL_SIZE_IN_BYTES)"
endif

ifeq ($(PRE_INTEGRATED_APPS_NATIVE_XAPP_HELPER_SUPPORT), used)
CMAF_CORE_BUILD_OPTS        += "PRE_INTEGRATED_APPS_NATIVE_XAPP_HELPER_SUPPORT=$(PRE_INTEGRATED_APPS_NATIVE_XAPP_HELPER_SUPPORT)"

ifeq (used, $(strip $(FEATURE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT)))
CMAF_CORE_BUILD_OPTS        += "CONFIG+= FEATURE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT"
endif

ifeq (on, $(XAPP_TEST_FRAMEWORK))
CMAF_CORE_BUILD_OPTS        += "CONFIG+=xAppHelperTestFramework"
endif
endif

ifdef CMAF_AFM_CONTENT_IDENTIFIER_MAX_LEN
CMAF_CORE_BUILD_OPTS        += "CMAF_AFM_CONTENT_IDENTIFIER_MAX_LEN=$(CMAF_AFM_CONTENT_IDENTIFIER_MAX_LEN)"
endif

ifeq ($(strip $(PLATFORM_API)), 40)
CMAF_CORE_BUILD_OPTS        += "API=40"
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
CMAF_CORE_BUILD_OPTS        += "CONFIG+= FEATURE_EPGE_NVRAM_TLV_FORMAT"
endif
endif

ifeq ($(FEATURE_ANALYTICS_LOGGER),used)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=FEATURE_ANALYTICS_LOGGER"
endif

ifeq ($(AVS_CMAF), on)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=AvsService"
#Below paths are exported to pick the AVS thirdparty libraries and header files from <code>/libraries folder
export AVS_THIRDPARTY_INC_PATH=$(NDS_ROOT)/../libraries/$(NDS_PLATFORM)/avs/$(CUSTOMER)/$(NDS_BUILD_TYPE)/include
export AVS_THIRDPARTY_LIB_PATH=$(NDS_ROOT)/../libraries/$(NDS_PLATFORM)/avs/$(CUSTOMER)/$(NDS_BUILD_TYPE)/lib
#Below paths are exported to pick the AVS SDK compiled libraries and header files. Once AVS SDK compilation is removed from build and precompiled files are available then this path needs to be changed 
export AVS_SDK_INC_PATH=$(NDS_ROOT)/../AlexaVoiceService/output/install/$(NDS_PLATFORM)/include
export AVS_SDK_LIB_PATH=$(NDS_ROOT)/../AlexaVoiceService/output/install/$(NDS_PLATFORM)/lib
endif

ifneq ($(CMAF_CONFIGURATION_DEFINES),)
	CMAF_CORE_BUILD_OPTS        += "DEFINES=$(CMAF_CONFIGURATION_DEFINES)"
endif
ifdef PTEST_BUILD
#Overriding max cmaf hard disk storage quota to 5% of total ext2 partition size.
#This is used in 'TestPackageManager::testMaxHDDStorageQuotaUsed()' functional test
#to check the edge case of running out of storage space allocated to cmaf during app installation.
#Its easier to fill out a smaller quota of 5% than the default 30%.
	CMAF_CORE_BUILD_OPTS += "DEFINES+=CMAF_MAX_HDD_SIZE=5"
#Overriding max cmaf flash storage quota to 100% of total ext4 partition size.
#This is used in 'TestPackageManager::testMaxFlashStorageQuotaUsed()' functional test
#to check the edge case of running out of storage space allocated to cmaf during app installation.
#In skynz, the /mnt/flash partition is 32MB. After installing Blinklauncher, cobalt and other
#default packages, the flash is almost occupied. Hence keeping the flash usage to 100%
	CMAF_CORE_BUILD_OPTS += "DEFINES+=CMAF_MAX_FLASH_SIZE=100"
endif

ifeq ($(SYSTEMD), on)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=SYSTEMD"
endif

ifeq ($(CMAF_LOGS_ENABLE), OFF)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=DISABLE_CMAF_LOGS"
endif

ifdef RELEASED_APP_LOG_LEVEL
CMAF_CORE_BUILD_OPTS += "DEFINES+=CMAF_RELEASED_APP_LOG_LEVEL=$(RELEASED_APP_LOG_LEVEL)"
else
CMAF_CORE_BUILD_OPTS        += "DEFINES+=DISABLE_RELEASED_APP_LOGS"
endif

# For K-epg selenium test, QTWEBDRIVER=on to enable webdriver in cmaf_core
ifeq ($(QTWEBDRIVER), on)
CMAF_CORE_BUILD_OPTS        += "CONFIG+=activate_webdriver"

export WEBDRIVER_PATH=$(NDS_BUILD_ROOT)/../../CMAF/$(ARTIFACTS)/components/$(LIBRARIES_OUTDIR_qtwebdriver)/output/bin/$(QT_WEBDRIVER_TARGET)/release/
export WEBDRIVER_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_qtwebdriver)/inc

endif

ifeq ($(COBALT), on)
CMAF_CORE_BUILD_OPTS += "CONFIG+=COBALT"
endif

ifeq ($(ANALYTICS_LOGGER), on)
ifdef PLATFORM_ANALYTICS_LOGGER_MAX_LOG_SIZE_IN_BYTES
CMAF_CORE_BUILD_OPTS += "DEFINES+=ANALYTICS_LOGGER_MAX_LOG_SIZE_IN_BYTES=$(PLATFORM_ANALYTICS_LOGGER_MAX_LOG_SIZE_IN_BYTES)"
endif
ifdef PLATFORM_ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC
CMAF_CORE_BUILD_OPTS += "DEFINES+=ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC=$(PLATFORM_ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC)"
endif
ifdef PLATFORM_ANALYTICS_LOGGER_HEARTBEAT_TIME_INTERVAL_IN_MSEC
CMAF_CORE_BUILD_OPTS += "DEFINES+=ANALYTICS_LOGGER_HEARTBEAT_TIME_INTERVAL_IN_MSEC=$(PLATFORM_ANALYTICS_LOGGER_HEARTBEAT_TIME_INTERVAL_IN_MSEC)"
endif
ifdef PLATFORM_ANALYTICS_LOGGER_MAX_RETRY_ATTEMPTS
CMAF_CORE_BUILD_OPTS += "DEFINES+=ANALYTICS_LOGGER_MAX_RETRY_ATTEMPTS=$(PLATFORM_ANALYTICS_LOGGER_MAX_RETRY_ATTEMPTS)"
endif

ifeq ($(FEATURE_ANALYTICS_LOGGER_CONVIVA),used)
CMAF_CORE_BUILD_OPTS += "CONFIG+=CONVIVA"
endif

ifeq ($(FEATURE_ANALYTICS_LOGGER_CLARISSA),used)
CMAF_CORE_BUILD_OPTS += "CONFIG+=CLARISSA"
endif

ifeq ($(FEATURE_ANALYTICS_LOGGER),used)
CMAF_CORE_BUILD_OPTS += "CONFIG+=ENABLE_CRASH_REPORTING"
export CRASHLOGGER_PATH=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_process)/common

ifeq ($(FEATURE_ANALYTICS_LOGGER_BACKTRACE),used)
CMAF_CORE_BUILD_OPTS += "CONFIG+=ENABLE_BACKTRACE"
endif
endif

endif

ifdef QT_SSL_VERSION
QT_SSL = $(QT_SSL_VERSION)
endif


# let projects override webengine configuration
WEB_ENGINE                  ?= infinite-webengine
export WEB_ENGINE

ifeq ($(FEATURE_AVS_SUPPORT), used)
CMAF_CORE_BUILD_OPTS += "CONFIG+=ENABLE_AVS"
endif

ifneq (,$(filter used,$(FEATURE_EXT2_SUPPORT) $(FEATURE_EXTx_FILESYSTEM_SUPPORT)))
CMAF_CORE_BUILD_OPTS          += "CONFIG+=ENABLE_HDD_FS_EXTx"
endif

ifeq ($(ALIGN_WITH_OVP), on)
CMAF_CORE_BUILD_OPTS          += "CONFIG+=ENABLE_ALIGN_WITH_OVP"
endif

ifeq ($(MERGE_CMAF_SERVICES),on)
export SERVICES_INC_PATH=$(COMPONENTS_DIR)/evo_middleware/cmaf/cmaf_ib/services/
CMAF_CORE_BUILD_OPTS += "CONFIG+=MERGE_CMAF_SERVICES"
endif

export SDLM_SERVICES_SRC_PATH=$(COMPONENTS_DIR)/evo_middleware/core/sdlm_service

CMAF_IB_BUILD_OPTS          := $(CMAF_CORE_BUILD_OPTS)
CMAF_IB_BUILD_OPTS          += "CMAF_INSTALL_PREFIX=$(CMAF_INSTALL_DIR)"

ifeq ($(FEATURE_LINEAR_DAI),used)
CMAF_IB_BUILD_OPTS += "CONFIG+=ENABLE_DAI_LOGGING"
CMAF_IB_BUILD_OPTS += "VOB_ROOT=$(VOB_ROOT)"
CMAF_IB_BUILD_OPTS += "SSL_VERSION=$(QT_SSL)"
endif
export VALGRIND_INC_PATH=$(COMPONENTS_DIR)/../../qtqml_libs/$(NDS_PLATFORM)/valgrind/include

# get zlib from QT_DIR for evo builds OR in case of PC build get from pkg-config tool
ifdef ARCH
# ARCH is defined on platfrom.mk
# ARCH defined implies it's cross compile
export ZLIB_PATH=$(QT_DIR)/lib
export ZLIB_INC_PATH=$(QT_DIR)/include
else
export ZLIB_PATH=$(pkg-config --libs-only-L zlib)
export ZLIB_INC_PATH=$(pkg-config --cflags-only-I zlib)
endif

export JSONC_PATH=$(NDS_BUILD_ROOT)/components/$(LIBRARIES_OUTDIR_json-c)
export CISCOSAFEC_PATH=$(NDS_BUILD_ROOT)/components/$(LIBRARIES_OUTDIR_ciscosafec)
export NS_ADAPTOR_LIB_PATH=$(NDS_BUILD_ROOT)/components/$(LIBRARIES_OUTDIR_qt_plugins)/qt_notifications/adaptor/
export IPC_SHARED_LIB_PATH=$(NDS_BUILD_ROOT)/components/$(LIBRARIES_OUTDIR_ipc_shared)
export DBUS_CPP_LIB_PATH=$(QT_DIR)/lib

export JSONC_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_json-c)/src
export CISCOSAFEC_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ciscosafec)
export QT_NOTIFICATION_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_qt_plugins)/qt_notifications/
export DBUS_INC_PATH=$(QT_DIR)/include/dbus-c++-1/

ifeq ($(FEATURE_PRE_INTEGRATED_OTT_APPS),used)
# CDI include Path is wrong, so using Direct CDI include path
export CDI_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
# FOS include Path is not defined, so using Direct FOS include path
export FOS_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
export HDI_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
export XTV_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
export CMCF_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
export IPC_FW_UTILS_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
export IPCUTILS_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
export UCOS_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
export API_4_0_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
export APPENG_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
# AppEngine RPC Client include Path is not defined, so using Direct include path
export APPENG_RPC_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_AppEngine)/appengrpc
export APPENG_RPC_CLIENT_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_AppEngine)/appengrpc/client/inc
export PROJECTS_INC_PATH=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
export STORAGE_UTIL_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
export PSCLITE_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
export XTVSER_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
export GRAPHICS_CLIENT_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/client_api/include
export INTERACTIVEHEADERS_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)

export GRAPHICS_CLIENT_LIB_PATH=$(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_graphics)
export APPENG_RPC_CLIENT_LIB_PATH=$(NDS_BUILD_ROOT)/components/$(LIBRARIES_OUTDIR_appengine)/
export NATIVE_XAPP_HELPER_LIB_PATH=$(NDS_BUILD_ROOT)/components/$(LIBRARIES_OUTDIR_libXappHelper)
endif

ifeq ($(AVS), on)
export CDI_INC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
export CORE_4_0_SRC_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)
endif

export SYSTEMD_LIB_PATH=$(PLATFORM_ROOT)/LittleEndian/$(BOARD_TYPE)/release/lib
export SYSTEMD_INC_PATH=$(PLATFORM_ROOT)/inc
CMAF_IB_BUILD_OPTS += "CONFIG+=$(CMAF_APPS)"
CMAF_CORE_BUILD_OPTS += "CONFIG+=$(findstring cmaf_priv_svc, $(CMAF_APPS))"

ifeq ($(EPGAPP_IN_OTA), ON)
CMAF_IB_BUILD_OPTS += "CONFIG+=EPGAPP_IN_OTA"
endif
ifeq ($(SQUASH_EPGAPP), ON)
CMAF_IB_BUILD_OPTS += "CONFIG+=SQUASH_EPGAPP"
endif

$(warning NDS_PLATFORM       = $(NDS_PLATFORM))
$(warning NDS_BUILD_ROOT     = $(NDS_BUILD_ROOT))
$(warning CMAF_BUILD_OFFSET  = $(CMAF_BUILD_OFFSET))
$(warning CMAF_APPS          = $(CMAF_APPS))
$(warning QT_SSL             = $(QT_SSL))

all :: $(CMAF_BUILD_ORDER)

quazip:
	$(call qmake, lib/quazip, $(CMAF_BUILD_OFFSET)/quazip, $(QUAZIP_BUILD_OPTS))
	$(MAKE) -C $(CMAF_BUILD_OFFSET)/quazip install

cmaf_core:
	$(call qmake, ../../../cmaf_core, $(CMAF_BUILD_OFFSET)/cmaf_core, $(CMAF_CORE_BUILD_OPTS))
	$(MAKE) -C $(CMAF_BUILD_OFFSET)/cmaf_core install

cmaf_ib:
	$(call qmake, ., $(CMAF_BUILD_OFFSET)/cmaf_ib, $(CMAF_IB_BUILD_OPTS))

evo_ns_native:
	$(MAKE) -C $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_cmaf_ib)/services/evo_notification_service/src

ifeq ($(PRE_INTEGRATED_APPS_NATIVE_XAPP_HELPER_SUPPORT), used)
libXappHelper:
	$(MAKE) -C $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_cmaf_ib)/AppFrameworkManager/libXappHelper
endif

conviva:
	$(MAKE) -C $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_logging_service)/third_party/conviva/ clean
	$(MAKE) COMPILER=$(strip $(LOCAL_PLATFORM_CC)) -C $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_logging_service)/third_party/conviva/

clarissa_client:
	OSS_DESTDIR=$(OSS_STAGING_DIR) CMAKE_BUILD_TYPE=$(CLARISSA_BUILD_TYPE) TOOLCHAIN_FILE=$(PLATFORM_ROOT)/platform.cmake \
					$(MAKE) -C $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_logging_service)/third_party/ClarissaClient-Linux

copy_artifacts:
	#Renaming package directories to package-id's given in respective manifest.json.
	#The default packages are no longer copied to '/mnt/flash/cmaf' area,
	#so they cannot be renamed at runtime.
	for dir in _output/packages/*; \
	do \
		if [ -e $$dir/manifest.json ]; \
		then \
			nameVal=($$(cat $$dir/manifest.json | grep -oie '"package-id":[^,]*' | grep -o '[^:"]*')); \
			if [[ $${#nameVal[@]} -eq 2 && $$dir != _output/packages/$${nameVal[1]} ]]; \
			then \
				echo "renaming $$dir to _output/packages/$${nameVal[1]}"; \
				mv $$dir _output/packages/$${nameVal[1]}; \
			fi \
		fi \
	done
ifeq ($(FEATURE_ANALYTICS_LOGGER_CONVIVA),used)
	cp $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_logging_service)/third_party/conviva/build/lib/libccl.so.0.1 _output/
endif
ifeq ($(FEATURE_ANALYTICS_LOGGER_CLARISSA),used)
	cp -fu $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_logging_service)/third_party/ClarissaClient-Linux/build/lib/libclarissa_client.so* _output/
	cp -fu $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_logging_service)/third_party/ClarissaClient-Linux/build/lib/libsynamedia_auth.so* _output/
	mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib
	cp -fu $(OSS_STAGING_DIR)/NDS/lib64/libaws-cpp-sdk-core.so $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/NDS/lib/
	cp -fu $(OSS_STAGING_DIR)/NDS/lib64/libaws-cpp-sdk-access-management.so $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/NDS/lib/
	cp -fu $(OSS_STAGING_DIR)/NDS/lib64/libaws-cpp-sdk-identity-management.so $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/NDS/lib/
	cp -fu $(OSS_STAGING_DIR)/NDS/lib64/libaws-cpp-sdk-cognito-identity.so $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/NDS/lib/
	cp -fu $(OSS_STAGING_DIR)/NDS/lib64/libaws-cpp-sdk-iam.so $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/NDS/lib/
	cp -fu $(OSS_STAGING_DIR)/NDS/lib64/libaws-cpp-sdk-sts.so $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/NDS/lib/
	cp -fu $(OSS_STAGING_DIR)/NDS/lib64/libaws-cpp-sdk-kinesis.so $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/NDS/lib/
	cp -fu $(OSS_STAGING_DIR)/NDS/lib64/libcurl.so* $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/NDS/lib/
endif
	mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/cmaf
	cp -rvf _output/* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/cmaf
	cp -rvf ../cmaf_core/_output/*.zip $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/cmaf || true
	cp -rvf $(CMAF_INSTALL_DIR)/usr/local/lib/*.so* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/cmaf
	cp -rvf $(CMAF_INSTALL_DIR)/usr/local/lib/cmaf/*.so* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/cmaf
	cp -rvf $(CMAF_INSTALL_DIR)/tmp $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/cmaf
	cp -rvf buildid $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/cmaf


#The flag SELENIUM_DEBUG_BUILD is enabled only for debug selenium builds
ifeq ($(SELENIUM_DEBUG_BUILD), on)
	mkdir -p $(NDS_BUILD_ROOT)/../../CMAF/$(ARTIFACTS)/components/$(LIBRARIES_OUTDIR_qtwebdriver)/output/bin/$(QT_WEBDRIVER_TARGET)/debug
	cp -rvf $(WEBDRIVER_PATH)/* $(NDS_BUILD_ROOT)/../../CMAF/$(ARTIFACTS)/components/$(LIBRARIES_OUTDIR_qtwebdriver)/output/bin/$(QT_WEBDRIVER_TARGET)/debug
endif

GIT_VERSION=`git log --oneline -n 1`
GIT_DATE=`date`

# generating unique file for every build
.PHONY: buildid
buildid:
	@echo "$(GIT_DATE)" > $@
	@echo "$(GIT_VERSION)" >> $@

ifndef CMAF_STANDALONE
# don't mandate this include as this makefile is used for unittesting too
include $(NDS_ROOT)/library.mk
endif

###################
# End of makefile #
###################
