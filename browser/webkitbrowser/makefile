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
#  Author       :  Saravanan KR
#  Type of file :  makefile
#  Description  :  Script to compile WebKit browser library component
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


include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk


COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_webkitbrowser)

SOURCE_OFFSET:=

COMPONENT_MOC_FILES:=
COMPONENT_QRC_FILES:=

ifeq ($(QTWEBKIT_VERSION), 5)
COMPONENT_CPP_OPTIONS_ADD += -fPIE

QT_WEBKIT_LIBS_DIR:=WEBKITQT5_LIBS
else
QT_WEBKIT_LIBS_DIR:=WEBKITQT48_LIBS
endif

QT_DIR:=$(COMPONENTS_DIR)/$(QT_WEBKIT_LIBS_DIR)/evo/platform/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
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
COMPONENT_NAME := webkitbrowser

default: all

ifeq ($(NDS_HOST),linux)
    LOCAL_FAT:=buildfat.lnx
    LOCAL_JS_MIN:=jsmin.lnx
else
    LOCAL_FAT:=BuildFAT.exe
    LOCAL_JS_MIN:=jsmin.exe
endif

export BUILD_JS_BAKE:=$(LOCAL_JS_MIN)
export BUILD_FAT:=$(LOCAL_FAT)
export QT_DIR:=$(QT_DIR)

build_extensions:
		${ANT_HOME}/bin/ant -buildfile tools/BuildXML/build.xml

#*********************************************************
# WEBKITQT5 libraries and header files download
#*********************************************************
ifeq ($(QTWEBKIT_VERSION), 5)
include WEBKITQT5.url

WEBKITQT5_ARCHIVE=$(strip $(QT_DIR)/$(shell basename $(WEBKITQT5_URL)))

all:: $(WEBKITQT5_ARCHIVE)

$(WEBKITQT5_ARCHIVE): WEBKITQT5.url
	@rm -rf $(QT_DIR)
	@mkdir -p $(QT_DIR)
	@wget $(WEBKITQT5_URL) -O $(WEBKITQT5_ARCHIVE)
	@touch $(WEBKITQT5_ARCHIVE)
	@tar -C $(QT_DIR) -jxvf $(WEBKITQT5_ARCHIVE)
	@mv $(QT_DIR)/$(TARGET)/$(WEBKITQT5_BUILD_TYPE)/$(WEBKITQT5_PROFILE)/* $(QT_DIR)/.
	@rm -rf $(QT_DIR)/$(TARGET)
endif

#**************************************************************************
# Compile Selenium Webdriver source and copy output files to fs directory
#**************************************************************************
ifeq ($(WEBDRIVER), on)
EVO_MULTIPROCESS_ROOT:=$(GIT_ROOT)/build/$(TARGET)/multiprocess
WEBDRIVER_INCLUDE_DIR:=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/webdriver/wd/inc

all:: compile_webdriver_source copy_testsuite_files

compile_webdriver_source:
	./webdriver/toolchain_builder.sh $(TARGET) release output

copy_testsuite_files:
	$(COMMANDS_MKDIR) -p $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/webkit/
	$(COMMANDS_CP) -rPf $(COMPONENTS_DIR)/BROWSER_TESTSUITE/selenium/webkit/executable $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/webkit/
	$(COMMANDS_CP) -rPf $(COMPONENTS_DIR)/BROWSER_TESTSUITE/selenium/webkit/testcases $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/webkit/
	$(COMMANDS_CP) -rPf $(COMPONENTS_DIR)/BROWSER_TESTSUITE/selenium/webkit/ci $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/webkit/
endif

#*********************************************************
# To generata qrc files
#*********************************************************
COMPONENT_QRC_COMPILABLE_FILE:=$(firstword $(COMPONENT_QRC_FILES))
COMPONENT_QRC_COMPILABLE_FILE :=$(dir $(COMPONENT_QRC_COMPILABLE_FILE))qrc_$(notdir $(COMPONENT_QRC_COMPILABLE_FILE:.qrc=.cpp))
COMPONENT_C_FILES+=$(COMPONENT_QRC_COMPILABLE_FILE)
#*********************************************************
# To generata moc files
#*********************************************************
COMPONENT_MOC_FILES := $(foreach MOC_FILE,$(COMPONENT_MOC_FILES),$(dir $(MOC_FILE))moc_$(notdir $(MOC_FILE:.h=.cpp)))

build_extensions_moc: $(COMPONENT_MOC_FILES)

all:: build_extensions build_extensions_moc	sslSharedLib

ifeq ($(USE_EMAKE), YES)
       .NOTPARALLEL:build_extensions $(COMPONENT_C_FILES)
endif
#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=


COMPONENT_CC_DEFINES+=$(CUSTOMER)

COMPONENT_CC_DEFINES+=WEBKIT_BROWSER_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=WEBKIT_BROWSER_BUILD_TARGET="\"$(NDS_PLATFORM)\""

ifeq ($(QTWEBKIT_VERSION), 5)
COMPONENT_CC_DEFINES+=ENABLE_QT5
endif

#The below code has been added to create Shared ssl libraries

.PHONY: sslSharedLib

ifeq ($(strip $(FEATURE_SSL)), used)
sslSharedLib:
	-@echo "+++++++++Compiling SSL++++++++++++++"
	#@$(COMMANDS_CP) -vf $(VOB_ROOT)/NDS_SERVICES/MHC_SSL/openssl/crypto/obj_mac.num $(VOB_ROOT)/NDS_SERVICES/MHC_SSL/openssl/crypto/objects
	#@chmod 777 $(VOB_ROOT)/NDS_SERVICES/MHC_SSL/openssl/crypto/objects/obj_mac.num
	#$(NDS_MAKE) build_libs CC=$(strip $(LOCAL_PLATFORM_CC)) -C $(VOB_ROOT)/NDS_SERVICES/MHC_SSL/openssl

	# @$(COMMANDS_CP) -vf $(COMPONENTS_DIR)/MHC_SSL/openssl/crypto/obj_mac.num $(COMPONENTS_DIR)/MHC_SSL/openssl/crypto/objects
	# @chmod 777 $(COMPONENTS_DIR)/MHC_SSL/openssl/crypto/objects/obj_mac.num
	$(NDS_MAKE) build_libs CC=$(strip $(LOCAL_PLATFORM_CC)) -C $(COMPONENTS_DIR)/MHC_SSL/openssl
else
sslSharedLib:
	@echo "SSL feature is disabled"
endif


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

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=ENABLE_WEBKIT_ENGINE_DEBUG
ifdef DIAG_DEBUG_LEVEL
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif
else
ifeq ($(NDS_BUILD_TYPE), release_dbg)
COMPONENT_CC_DEFINES+=ENABLE_WEBKIT_ENGINE_DEBUG
ifdef DIAG_DEBUG_LEVEL
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif
else
endif
endif

ifeq (used, $(strip $(FEATURE_OVERLAY_APP)))
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
endif

ifeq (used, $(strip $(FEATURE_RELEASE_GRAPHICS_RESOURCES_ON_EXIT)))
COMPONENT_CC_DEFINES+= FEATURE_RELEASE_GRAPHICS_RESOURCES_ON_EXIT
endif

ifeq (used, $(strip $(FEATURE_HID_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_HID_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_MAARS)))
COMPONENT_CC_DEFINES+= ENABLE_MAARS_SERVICE_FOR_PLUGINS
endif

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+= ENABLE_MULTI_PROCESS
COMPONENT_CC_DEFINES+= ENABLE_DLM_MEMORY_MANAGER
## These defines are temporary as CORE is not using the proper FD.
## TODO: remove once CORE and APPMGR Client has proper fix.
COMPONENT_CC_DEFINES+= FEATURE_MULTI_PROC_SYSTEM
COMPONENT_CC_DEFINES+= ENABLE_MULTI_PROCESS_FRAMEWORK
endif


ifeq (used, $(strip $(FEATURE_IP_HTTP_TS_PLAYBACK)))
COMPONENT_CC_DEFINES+= FEATURE_IP_HTTP_TS_PLAYBACK
endif

ifeq (used, $(strip $(FEATURE_NONTS_PLAYBACK)))
COMPONENT_CC_DEFINES+= FEATURE_NONTS_PLAYBACK
endif

ifeq (used, $(strip $(FEATURE_ABR_CLEAR)))
COMPONENT_CC_DEFINES+= FEATURE_ABR_CLEAR
endif

ifeq (used, $(strip $(FEATURE_OPTIMIZED_SERVICE_LIST)))
COMPONENT_CC_DEFINES+= FEATURE_OPTIMIZED_SERVICE_LIST
endif

ifeq (used, $(strip $(FEATURE_NGBH_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_NGBH_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_CHINESE_INPUT_METHOD)))
COMPONENT_CC_DEFINES+= FEATURE_CHINESE_INPUT_METHOD
endif

ifeq (used, $(strip $(FEATURE_ALL_SUBTITLING_SERVICES)))
COMPONENT_CC_DEFINES+= FEATURE_ALL_SUBTITLING_SERVICES
endif

COMPONENT_CC_DEFINES+=XP_UNIX=1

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

ifeq (used, $(strip $(FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)))
COMPONENT_CC_DEFINES+= FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
endif


ifeq (used, $(strip $(FEATURE_WEBKIT_BROWSER)))
COMPONENT_CC_DEFINES+= FEATURE_WEBKIT_BROWSER
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq ($(FEATURE_SERVICE_DB_MANAGER), used)
COMPONENT_CC_DEFINES+=FEATURE_SERVICE_DB_MANAGER
COMPONENT_CC_DEFINES+=ENABLE_SERVICE_DB_MANAGER
endif

ifeq (used, $(strip $(FEATURE_SSL)))
COMPONENT_CC_DEFINES+= FEATURE_SSL
endif

ifdef PLATFORM_WEBKIT_PIXMAP_CONTIG_MEM_SIZE
COMPONENT_CC_DEFINES+=WEBKIT_BROWSER_PIXMAP_MEMORY_SIZE=$(PLATFORM_WEBKIT_PIXMAP_CONTIG_MEM_SIZE)
endif

ifeq (used, $(strip $(FEATURE_CMAF)))
COMPONENT_CC_DEFINES+= ENABLE_MULTIAPP
COMPONENT_CC_DEFINES+= FEATURE_CMAF
endif

ifeq (used, $(strip $(FEATURE_APPSTORE)))
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE
endif

ifeq (used, $(strip $(FEATURE_WEBKIT_LEGACY_PLUGINS)))
COMPONENT_CC_DEFINES+= FEATURE_WEBKIT_LEGACY_PLUGINS
endif

ifeq (used, $(strip $(FEATURE_HDSUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_HDSUPPORT
endif

ifeq (used, $(strip $(FEATURE_VG_SESSION_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_VG_SESSION_SUPPORT
endif


ifeq (used, $(strip $(FEATURE_UPNP_MEDIARENDERER)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_UPNP_DEVICE_SETTINGS
else
ifeq (used, $(strip $(FEATURE_UPNP_MEDIASERVER)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_UPNP_DEVICE_SETTINGS
else
ifeq (used, $(strip $(FEATURE_UPNP_REMOTE_UI_SERVICE)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_UPNP_DEVICE_SETTINGS
else
ifeq (used, $(strip $(FEATURE_VWS_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_UPNP_DEVICE_SETTINGS
endif
endif
endif
endif


#*********************************************************
# QT 4.8 Specific Macros
#*********************************************************
COMPONENT_CC_DEFINES+=QT_SHARED
COMPONENT_CC_DEFINES+=QT_BUILD_CORE_LIB
COMPONENT_CC_DEFINES+=QT_NO_USING_NAMESPACE
COMPONENT_CC_DEFINES+=QT_NO_CAST_TO_ASCII
COMPONENT_CC_DEFINES+=QT_ASCII_CAST_WARNINGS
COMPONENT_CC_DEFINES+=QT_MOC_COMPAT
 COMPONENT_CC_DEFINES+=HB_EXPORT=Q_CORE_EXPORT

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=QT_DEBUG
else
COMPONENT_CC_DEFINES+=QT_NO_DEBUG
endif

COMPONENT_CC_DEFINES+=BUILDING_QT__=1
COMPONENT_CC_DEFINES+=NDEBUG
COMPONENT_CC_DEFINES+=QT_ASCII_CAST_WARNINGS
COMPONENT_CC_DEFINES+=QT_MAKEDLL
COMPONENT_CC_DEFINES+=QT_NO_DEBUG
COMPONENT_CC_DEFINES+=QT_GUI_LIB
COMPONENT_CC_DEFINES+=QT_NETWORK_LIB
COMPONENT_CC_DEFINES+=QT_CORE_LIB
COMPONENT_CC_DEFINES+=QT_SHARED

COMPONENT_CC_DEFINES+=ENABLE_VIDEO=1
COMPONENT_CC_DEFINES+=WTF_USE_NDS_EVOL=1

ifeq ($(JSPA), on)
COMPONENT_CC_DEFINES+=FEATURE_JSPA
endif

ifeq ($(DEBUG_LOG_IEX_LOGGER), used)
COMPONENT_CC_DEFINES+= WK_IEX_DEBUG
endif

#####FEATURE_ALL defines started##############
ifeq ($(WEBKIT_CI_COMPILATION), on)
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
COMPONENT_CC_DEFINES+= FEATURE_IP_HTTP_TS_PLAYBACK
COMPONENT_CC_DEFINES+= FEATURE_NONTS_PLAYBACK
COMPONENT_CC_DEFINES+= FEATURE_ABR_CLEAR
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/client_api/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/include/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/pinyin/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)/../xtvser/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/launcher
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/glue
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/memory
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/memory/dlm
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/media
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/file
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/launcher/event
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/launcher/loadingicon
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/launcher/cookies
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/launcher/resourcemanager
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/bridge
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/utils/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/jspa/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/jspa/code
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/MAARS_ENGINE/ServiceProvider/legacy/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/client_api/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)/../common
endif

# Webdriver includes
ifeq ($(WEBDRIVER), on)
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/debug
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/json
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/mac
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/memory
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/metrics
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/nix
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/profiler
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/synchronization
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/third_party
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/third_party/dmg_fp
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/third_party/dynamic_annotations
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/third_party/icu
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/third_party/nspr
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/third_party/xdg_user_dirs
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/threading
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/base/win
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/build
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/commands
COMPONENT_INCLUDE_PATHS+=$(WEBDRIVER_INCLUDE_DIR)/extension_qt

COMPONENT_CC_DEFINES+=WEBDRIVER_ACTIVATE
COMPONENT_CC_DEFINES+=WK_IEX_DEBUG
endif

# QT INCLUDES
QT_INCLUDE_PATHS:=
QT_INCLUDE_PATHS+=$(QT_DIR)/include
QT_INCLUDE_PATHS+=$(QT_DIR)/include/QtWebKit
QT_INCLUDE_PATHS+=$(QT_DIR)/include/QtCore
QT_INCLUDE_PATHS+=$(QT_DIR)/include/QtNetwork
QT_INCLUDE_PATHS+=$(QT_DIR)/include/QtGui
ifneq ($(QTWEBKIT_VERSION), 5)
QT_INCLUDE_PATHS+=$(QT_DIR)/include/Qt
endif
QT_INCLUDE_PATHS+=$(QT_DIR)/qtglue/include

ifeq ($(QTWEBKIT_VERSION), 5)
QT_INCLUDE_PATHS+=$(QT_DIR)/include/QtOpenGL
QT_INCLUDE_PATHS+=$(QT_DIR)/include/QtPlatformSupport
QT_INCLUDE_PATHS+=$(QT_DIR)/include/QtWebKitWidgets
QT_INCLUDE_PATHS+=$(QT_DIR)/include/QtWidgets
QT_INCLUDE_PATHS+=$(QT_DIR)/EGL
endif

COMPONENT_INCLUDE_PATHS+=$(QT_INCLUDE_PATHS)

COMPONENT_INCLUDE_PATHS+=$(VOB_ROOT)/MHC_BUILD/MHC_BuildTree
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)

#NPAPI INCLUDE
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/include/npapi-headers
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy/appman
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy/ca
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy/services
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy/util
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/videowindow
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy/dtvbank
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy/keyconfig
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy/ipconfig
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/npapiplugin/legacyplugin/code/plugin/legacy/svcenq

# DTV Bank Includes
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_TVPAY)

# add -I to make QT_INCLUDE_PATHS & COMPONENT_INCLUDE_PATHS usable from moc
MOC_INCLUDE_PATHS:=$(addprefix -I, $(QT_INCLUDE_PATHS) $(COMPONENT_INCLUDE_PATHS))

# add -D to make QT_CC_DEFINES usable from moc
MOC_CC_DEFINES:=$(addprefix -D, $(COMPONENT_CC_DEFINES))

#************************************************************************
# CUSTOM RULE TO GENERATE META OBJECT FILES FOR Q_OBJECT CLASSES
#************************************************************************

moc_%.cpp:%.h
	@echo "Running moc on $< ..."
# don't pass LD_PRELOAD env. var to moc, because it causes link resolving issues.
	@env -u LD_PRELOAD $(QT_DIR)/bin/moc $< -o $@ $(MOC_INCLUDE_PATHS) $(MOC_CC_DEFINES)

$(COMPONENT_QRC_COMPILABLE_FILE):$(COMPONENT_QRC_FILES)
	@echo "Running qrc on $^ ..."
	$(QT_DIR)/bin/rcc -name icons -o $@ $^

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

