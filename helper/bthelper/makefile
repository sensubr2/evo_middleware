#############################################################################
#  Copyright (c) 2016  : CISCO
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in CISCO Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile smp component C sources
#                  and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_SOURCE_LIBRARIES           Libraries to be linked in when building
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  SOURCE_LOCATION                      Source root directory
#  SOURCE_OFFSET                        Offset from the source location
#  BUILD_TYPE                           Type of build
#  DOWNLOAD_TYPE_FOR_NAME               Download type (Background or Foreground)
#  DRIVER_INTERFACE_FOR_NAME            Driver interface name
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_STB                              Set top box identifier
#  NDS_ROOT                             Root of cygwin drive
#  DOWNLOAD_TYPE                        Defines the download type for this box
#  DRIVER_INTERFACE                     Interface for the driver
#  CORE_TYPE                            Core type - 'D' for debug,
#                                       'P' for production/release
#  NDS_BUILD_TYPE                       Type of build
#
##############################################################################
#This is to get the directory path listing for the different components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)
SOURCE_OFFSET:=src/
#*********Main source include file***************************************


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
# jmb -can this be made automatic from the component root dir name?
COMPONENT_NAME:=bthelper

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES


COMPONENT_CC_DEFINES+=$(BT_CONFIGURATION_DEFINES)
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=XBT_DEBUG
endif


COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/include
COMPONENT_INCLUDE_PATHS += $(QT_DIR)/include/dbus-1.0
COMPONENT_INCLUDE_PATHS += $(QT_DIR)/include/dbus-c++-1
COMPONENT_INCLUDE_PATHS += $(QT_DIR)/lib/dbus-1.0/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_AppEngine)/code/storage/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_AppEngine)

ifeq ($(BLUEZ_VERSION), 4.x)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/bluez4/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/inc/dbus-1.0/
COMPONENT_CC_DEFINES+=BLUEZ_VERSION_4
else
ifeq ($(BLUEZ_VERSION), 5.x)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/bluez5/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/bluez5/inc/
COMPONENT_CC_DEFINES+=BLUEZ_VERSION_5
ifeq ($(FEATURE_BLUETOOTH_BATTERYSERVICE), used)
COMPONENT_CC_DEFINES+=XBT_ENABLE_BATTERY_SERVICE
endif
ifeq ($(FEATURE_BLUEZ_GATT), used)
COMPONENT_CC_DEFINES+=XBT_ENABLE_BLUEZ_GATT_API
endif
ifeq ($(FEATURE_BLUETOOTH_RCU_UEI), used)
COMPONENT_CC_DEFINES+=XBT_ENABLE_RCU_SDK
COMPONENT_CC_DEFINES+=XBT_ENABLE_UEI_RCU_OTA_FEATURE
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/rcu_ota/server/uapi
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/rcu_ota/server/uapi/uapi_sdk/$(NDS_PLATFORM)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/rcu_ota/server/uapi/uapi_sdk/$(NDS_PLATFORM)/$(UAPI_LIB_VER)/inc
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/rcu_ota/server
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_systemcommon)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_bt_process)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_utilities_helper_osi_api)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)

ifeq ($(BLUEZ_VERSION), MTKSDK)
COMPONENT_CC_DEFINES+=MTK_BLUETOOTH_STACK
#The FD MTK_MULTI_CLIENT_GATT_SUPPORT will be removed once Multi client MTK SDK is completely functional and tested with OMNI and Synamedia codebase
COMPONENT_CC_DEFINES+=MTK_MULTI_CLIENT_GATT_SUPPORT
ifeq ($(FEATURE_BLUETOOTH_BATTERYSERVICE), used)
COMPONENT_CC_DEFINES+=XBT_ENABLE_BATTERY_SERVICE
endif
ifeq ($(FEATURE_BLUETOOTH_RCU_OMNI), used)
COMPONENT_CC_DEFINES+=XBT_ENABLE_RCU_SDK
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/rcu_sdk/server/omni
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/rcu_sdk/server
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/inc/bluedroid/n0/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/mtksdk/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_bthelper)/src/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_systemcommon)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_bt_process)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_utilities_helper_osi_api)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif
endif
endif
ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+=SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
endif
ifeq ($(BLUEZ_VERSION), 5.x)
default : all
all:: convert_xml_to_cpp

PROXY_AND_ADAPTER_FILES=$(SOURCE_LOCATION)/src/bluez5/inc/DBusObjectManagerProxy.hpp
PROXY_AND_ADAPTER_FILES+=$(SOURCE_LOCATION)/src/bluez5/inc/Device1_v5_50_Proxy.hpp
PROXY_AND_ADAPTER_FILES+=$(SOURCE_LOCATION)/src/bluez5/inc/Adapter1_v5_50_Proxy.hpp
PROXY_AND_ADAPTER_FILES+=$(SOURCE_LOCATION)/src/bluez5/inc/AgentManager1_v5_50_Proxy.hpp
PROXY_AND_ADAPTER_FILES+=$(SOURCE_LOCATION)/src/bluez5/inc/Agent1_v5_50_Adaptor.hpp
PROXY_AND_ADAPTER_FILES+=$(SOURCE_LOCATION)/src/bluez5/inc/MediaTransport1_v5_50_Proxy.hpp
ifeq ($(FEATURE_BLUETOOTH_BATTERYSERVICE), used)
PROXY_AND_ADAPTER_FILES+=$(SOURCE_LOCATION)/src/bluez5/inc/Battery1_v5_50_Proxy.hpp
endif
convert_xml_to_cpp:  $(PROXY_AND_ADAPTER_FILES)

$(SOURCE_LOCATION)/src/bluez5/inc/DBusObjectManagerProxy.hpp: $(SOURCE_LOCATION)/src/bluez5/inc/DBusObjectManager.xml
	@echo "Generating header file from bthelper DBusObjectManager.xml xml for libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --proxy=$@

$(SOURCE_LOCATION)/src/bluez5/inc/Device1_v5_50_Proxy.hpp: $(SOURCE_LOCATION)/src/bluez5/inc/org_bluez_Device1.xml
	@echo "Generating header file from bthelper org_bluez_Device1.xml xml for libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --proxy=$@

$(SOURCE_LOCATION)/src/bluez5/inc/Adapter1_v5_50_Proxy.hpp: $(SOURCE_LOCATION)/src/bluez5/inc/org_bluez_Adapter1.xml
	@echo "Generating header file from bthelper org_bluez_Adapter1.xml xml for libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --proxy=$@

$(SOURCE_LOCATION)/src/bluez5/inc/AgentManager1_v5_50_Proxy.hpp: $(SOURCE_LOCATION)/src/bluez5/inc/org_bluez_AgentManager1.xml
	@echo "Generating header file from bthelper org_bluez_AgentManager1.xml for libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --proxy=$@

$(SOURCE_LOCATION)/src/bluez5/inc/Agent1_v5_50_Adaptor.hpp: $(SOURCE_LOCATION)/src/bluez5/inc/org_bluez_Agent1.xml
	@echo "Generating header file from bthelper org_bluez_Agent1.xml xml for libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --adaptor=$@

$(SOURCE_LOCATION)/src/bluez5/inc/MediaTransport1_v5_50_Proxy.hpp: $(SOURCE_LOCATION)/src/bluez5/inc/org_bluez_MediaTransport1.xml
	@echo "Generating header file from bthelper org_bluez_MediaTransport1 for libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --proxy=$@
ifeq ($(FEATURE_BLUETOOTH_BATTERYSERVICE), used)	
$(SOURCE_LOCATION)/src/bluez5/inc/Battery1_v5_50_Proxy.hpp: $(SOURCE_LOCATION)/src/bluez5/inc/org_bluez_Battery1.xml
	@echo "Generating header file from bthelper org_bluez_Battery1.xml for libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --proxy=$@
endif
endif

include src.mk

# changes done for testing through Genie

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################

