################################################################
#
# Copyright (c) Cisco Systems Inc. 2014
#
# P R O P R I E T A R Y  &  C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with any other
# associated intellectual property rights are vested in Cisco Systems and may
# not be used except in accordance with the terms of the license that you have
# entered into with Cisco Systems Inc.. Use of this material without an express
# license from Cisco Systems Inc. shall be an infringement of copyright and any
# other intellectual property rights that may be incorporated with this material.
#
################################################################
#
# Project Name         : blink
# Task/Module Name : MHC_BLINK_BROWSER_LAYER
# File Name              : Makefile
# Author                  : Vinay
# Description            : Script to compile blink browser library component
#
################################################################
#
# Modification History
# --------------------
#
#
################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                         Description
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS         Include path for headers used by this component
#  COMPONENT_CC_DEFINES              Compiler defines for this component
#  COMPONENT_OUTPUT_PATH           Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                     Description
#  ----                                 -----------
#  COMPONENT_C_FILES               List of ".c" files to be compiled
#  NDS_BUILD_ROOT                     Build root directory
#  NDS_PLATFORM                       Platform name
#  NDS_ROOT                              Root directory
#
##############################################################################

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components

OPEN_SOURCE_COMPONENTS_INSTALL_PATH:=/auto/spvss-evo-infra/mds-odci/ws/qt_artifactory/jenkins-qt_platfrom-13-enphub3/NDS

ifeq ($(SCM),GIT)
  EVO_MULTIPROCESS_ROOT:=$(GIT_ROOT)/build/$(TARGET)/multiprocess
else
  EVO_MULTIPROCESS_ROOT:= $(VOB_ROOT)/MHC_BUILD/MHC_BuildTree/build/$(TARGET)/multiprocess
endif

SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_blinkbrowser)

include BlinkLibs.url


#This flag is added as the libblaze is compiled with this option
COMPONENT_CPP_OPTIONS_ADD += -fno-rtti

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
COMPONENT_NAME := blinkbrowser

default: all

ifeq ($(NDS_HOST),linux)
    LOCAL_FAT:=buildfat.lnx
else
    LOCAL_FAT:=BuildFAT.exe
endif

export BUILD_FAT:=$(LOCAL_FAT)
export BLINK_DIR:=$(BLINK_DIR)
#*********************************************************
# BLINK libraries download
# To compile with Local Library :
# mkdir BlinkLibs_Local
# cd BlinkLibs_Local
# wget -r -nH --cut-dirs=2 ftp://cheetah.in.nds.com/BlinkLibs/TAG
# where TAG refers to the version of BlinkLibs to be downloaded.
# tar xvjf enphub1/release/lib.tar.bz2 -C enphub1/release/
#*********************************************************

BLINK_ARCHIVE=$(strip $(BLINK_LIB_DIR)/$(shell basename $(BLINK_LIBS_URL)))

ifeq ($(strip $(FEATURE_CMAF_2_0)), used)
convert_xml_to_cpp: $(SOURCE_LOCATION)/browser/code/dbus_interface/dbusserverstub.h
else
convert_xml_to_cpp:
	@echo "cmaf disabled"
endif


all:: $(BLINK_ARCHIVE) copy_selenium_test_harness convert_xml_to_cpp

$(BLINK_ARCHIVE) : BlinkLibs.url
	@if [ -L `pwd`/"TAG" ]; then \
		unlink TAG; \
	fi
	@if [  -d `pwd`/"BlinkLibs_Local" ]; then \
		echo "#################################################################"; \
		echo "Compiling with Local BlinkLibs Library"; \
		echo "To compile Release Library, delete BlinkLibs_local Directory"; \
		echo "#################################################################"; \
		ln -f -s `pwd`/BlinkLibs_Local TAG; \
	else\
		echo "#################################################################"; \
		echo "Compiling with Release Library from spvss-evo-bin1"; \
		echo "Release version is $(BLINK_LIBS_RELEASE_VERSION)"; \
		echo "#################################################################"; \
		ln -f -s $(BLINK_LIBS_URL) TAG; \
	fi
#*********************************************************
# Selenium ChromeDriver files download in fs folder
#*********************************************************
copy_selenium_test_harness:
ifeq ($(DEBUG_LOG_IEX_LOGGER), used)
	$(COMMANDS_MKDIR) $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/blink/
	#python $(VOB_ROOT)/MHC_APPLICATION_ENGINES/BROWSER_TESTSUITE/Tools/script.py $(VOB_ROOT)/MHC_BUILD/MHC_BuildTree/build/$(TARGET)/multiprocess/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/blink/ blink
	$(COMMANDS_CP) -rPf $(NDS_ROOT)/components/BROWSER_TESTSUITE/evo-brw-test-suite/selenium/blink/executable  $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/blink/
	$(COMMANDS_CP) -rPf $(NDS_ROOT)/components/BROWSER_TESTSUITE/evo-brw-test-suite/selenium/blink/testcases  $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/blink/
	$(COMMANDS_CP) -rPf $(NDS_ROOT)/components/BROWSER_TESTSUITE/evo-brw-test-suite/selenium/blink/ci  $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/blink/
	$(COMMANDS_CP) -rPf $(NDS_ROOT)/components/BROWSER_TESTSUITE/tag_name.txt  $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/selenium/blink/testcases
endif

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=$(CUSTOMER)

COMPONENT_CC_DEFINES+=BLINK_BROWSER_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=BLINK_BROWSER_BUILD_TARGET="\"$(NDS_PLATFORM)\""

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

ifeq (used, $(strip $(FEATURE_OVERLAY_APP)))
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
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

ifeq (used, $(strip $(FEATURE_CMAF_2_0)))
COMPONENT_CC_DEFINES+= FEATURE_CMAF_2_0
endif

ifeq (used, $(strip $(FEATURE_HDSUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_HDSUPPORT
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=ENABLE_BLAZE_APP_LOGS
COMPONENT_CC_DEFINES+=DEBUG
else
ifeq ($(NDS_BUILD_TYPE), release_dbg)
COMPONENT_CC_DEFINES+=ENABLE_BLAZE_APP_LOGS
endif
endif

# Enabling IEX Logs for BLAZE
ifeq ($(DEBUG_LOG_IEX_LOGGER), used)
COMPONENT_CC_DEFINES+= BZAPP_IEX_DEBUG
endif

ifdef PLATFORM_GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS
COMPONENT_CC_DEFINES+=GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS=$(PLATFORM_GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS)
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/3d/khronos/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/3d/maliuiengine/mde_library/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/3d/maliuiengine/mde_library/src/system/intel
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/3d/dv3d/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/include/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/pinyin/inc/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)/inc/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)/../xtvser/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_blinkbrowser)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/blinkbrowser/TAG/$(TARGET)/$(NDS_BUILD_TYPE)/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/MAARS_ENGINE/ServiceProvider/legacy/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS+= $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)

ifeq ($(strip $(FEATURE_CMAF_2_0)), used)
COMPONENT_INCLUDE_PATHS+= $(OPEN_SOURCE_COMPONENTS_INSTALL_PATH)/include/dbus-c++-1
endif

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/client_api/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)/../common
endif

COMPONENT_INCLUDE_PATHS+=$(VOB_ROOT)/MHC_BUILD/MHC_BuildTree
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)

$(SOURCE_LOCATION)/browser/code/dbus_interface/dbusserverstub.h: $(SOURCE_LOCATION)/browser/code/dbus_interface/iwebrowser.xml
	@echo "Generating header file from xml for libdbusc++ $< ..."
	$(OPEN_SOURCE_COMPONENTS_INSTALL_PATH)/bin/dbusxx-xml2cpp $^ --adaptor=$@
	
#**********************************************************************
# DO NOT EDIT BELOW THIS LINE
#**********************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
