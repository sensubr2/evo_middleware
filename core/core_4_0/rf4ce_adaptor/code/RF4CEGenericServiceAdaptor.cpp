/*****************************************************************************
*  Copyright (c) 2018 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : Core
*  Task/Module Name        : MWService
*  File Name               : RF4CEGenericServiceAdaptor.cpp
*  Author                  : Uvaraja Pandian
*  Originated              : 15-01-2018
*  Description             : MW Service adaptor provided for DBUS.
*
******************************************************************************/

#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "hdifront.h"
#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "hdishim_genericrw.h"
#include "shim_vendor_data.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "RF4CEGenericServiceAdaptor.hpp"
#include "rf4ce_adaptor.hpp"

RF4CEGenericServiceAdaptor* RF4CEGenericServiceAdaptor::_dbus_server = NULL;

RF4CEGenericServiceAdaptor::RF4CEGenericServiceAdaptor(DBus::Connection &connection,
    const std::string& serverpath):
    DBus::IntrospectableAdaptor(),
    DBus::ObjectAdaptor(connection, serverpath)
{
    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Adaptor Object Created.. "));
}

uint32_t RF4CEGenericServiceAdaptor::printDeviceID(const std::vector< uint8_t >& deviceID)
{
    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Adaptor RF4CESend deviceID_Size = %d", deviceID.size()));
    for (int i = 0; i < deviceID.size(); i++)
    {
        RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, " 0x%X:", deviceID[i]));

    }
    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "\n"));

    return deviceID.size();
}

uint32_t RF4CEGenericServiceAdaptor::RF4CESend(const std::vector< uint8_t >& deviceID, const std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToWrite)
{
    uint32_t sentData = 0;

    RF4CEOTA_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, __FUNCTION__, "Adaptor RF4CESend.. Enter"));
    sentData = Rf4ceAdapterSendData(deviceID, dataToWrite);
    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Adaptor DeviceID Size:%d", printDeviceID(deviceID)));
    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Adaptor sentData=%d", sentData));
    RF4CEOTA_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, __FUNCTION__, "Adaptor RF4CESend.. Exit"));

    return sentData;
}

void RF4CEGenericServiceAdaptor::RF4CEReceive(const std::vector< uint8_t >& deviceID, const uint32_t& seqNo,
                                        const uint32_t& maxMsg,
                                        std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToReceive,
                                        uint32_t& status)
{
    RF4CEOTA_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, __FUNCTION__, "Adaptor RF4CEReceive.. Enter"));
    Rf4ceAdapterReceiveData(deviceID, seqNo, maxMsg, dataToReceive, status);
    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Adaptor seqNo=%d maxMsg=%d status=%d", seqNo, maxMsg, status));
    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Adaptor DeviceID Size:%d", printDeviceID(deviceID)));
    RF4CEOTA_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, __FUNCTION__,  "Adaptor RF4CEReceive.. Exit"));
}

void RF4CEGenericServiceAdaptor::setDBusServerInstance(RF4CEGenericServiceAdaptor* dbus_server)
{
    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "Adaptor setDBusServerInstance.. "));
    _dbus_server = dbus_server;
}

RF4CEGenericServiceAdaptor* RF4CEGenericServiceAdaptor::getDBusServerInstance()
{
    return _dbus_server;
}

