#############################################################################
#  Copyright (c) 2016  : CISCO
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in CISCO Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  List of C sources for xbt stack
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
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################
ifeq ($(filter-out epg droid, $(APP)), )
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/BluezManager.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/ObjectManager.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/RemoteDevice.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/Adapter.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/AgentServer.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/AgentManager.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/xb5manager.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/AdapterProperty.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/RemoteDeviceProperty.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/MediaTransport.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/MediaTransportProperty.cpp
ifeq ($(FEATURE_BLUETOOTH_BATTERYSERVICE), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/BatteryService.cpp
endif
ifeq ($(FEATURE_BLUEZ_GATT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/GattService.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/GattCharacteristic.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluez5/src/GattDescriptor.cpp
endif
ifeq ($(FEATURE_BLUETOOTH_RCU_UEI), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)rcu_ota/client/uapi/xuapi_sdk_client.c
endif
endif
ifeq ($(filter-out BT, $(APP)), )
ifeq ($(FEATURE_BLUETOOTH_RCU_UEI), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)rcu_ota/server/uapi/xuapi_sdk_srv.c
endif
endif