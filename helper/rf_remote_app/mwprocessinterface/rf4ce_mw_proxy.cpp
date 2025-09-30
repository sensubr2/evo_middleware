/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE OTA
*  File Name           :  rf4ce_mw_proxy.cpp
*  Author              :
*  Originated          :
*
*  Description         : Bridge between the APP process and DBus for RF4CE notifications
*
*
******************************************************************************/

#include "rf4ce_mw_if_proxy.h"

#ifdef ENABLE_DEBUG
#include <iostream>
#endif

#include <cstring>
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif
#include "rf4ceapp_common.h"
#include "rf4ceapp_types.h"
#include "rf4ce_cdi_header.hpp"
#include "rf4ceapp_if.h"
#include "rf4ce_mw_service.h"
#include <exception>
#include "error.h"
#include "rf4ce_event.h"
#include "rf4ceapp_dbus_utils.h"
#include "RF4CEGenericServiceAdaptor.hpp"


static RF4CEGenericServiceProxy* f_ueiRF4CEMWServiceProxy = NULL;
static DBus::BusDispatcher mwProxyDispatcher;
static const char *MW_DBUS_SERVER_NAME = "cisco.evo.RF4CE.MWService";
static const char *MW_DBUS_SERVER_PATH = "/cisco/evo/RF4CE/MWService";

RF4CEGenericServiceProxy* RF4CEGenericServiceProxy::_dbus_server = NULL;

static RF4CE_STATUS MapMWStatusToRFAPPStatus(uint32_t rfapp_stat);

/******************************************************************************************
 * Function: RF4CE_MWServiceProxyThread
 ******************************************************************************************/
/*!
 *
 * \brief      This Thread creates the  RF4CEGenericServiceProxy class instance
 *
 *             Pends on the Dispatcher's pipe.
 *
 *             Any callback to be made as response to the signal notified from RF4CE Interfaces
 *             defined in MW Process Adaptor is called in the context of this Thread
 *
 * \param[in]  param    -  Not used as of now
 * \param[out] None
 *
 *
 * \return     Void *   -  Not used as of now
******************************************************************************************/
void* RF4CE_MWServiceProxyThread(void* param)
{
    DBus::default_dispatcher = &mwProxyDispatcher;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    try
    {

        DBus::Connection bus = DBus::Connection::SessionBus();

        f_ueiRF4CEMWServiceProxy = new RF4CEGenericServiceProxy(bus, MW_DBUS_SERVER_PATH, MW_DBUS_SERVER_NAME);
        /* TODO: Check if the bus creation successful */

        if(f_ueiRF4CEMWServiceProxy != NULL)
        {
            f_ueiRF4CEMWServiceProxy->setDBusServerInstance(f_ueiRF4CEMWServiceProxy);

            RF4CEAPP_PROC_DBG(("RF4CE_MWServiceProxyThread Entering in Loop"));

            /* Wait for DBUS messages */
            mwProxyDispatcher.enter();
        }

        else
        {
            while(1)
                {
                    /* TODO: Thread exit to be analysed and implemented */
                    sleep(100);
                }
        }
    }
    catch(DBus::Error e)
    {

        RF4CEAPP_PROC_DBG(("RF4CE_MWServiceProxyThread Entering in CATCH"));

        while(1)
        {
            /* TODO: Thread exit to be analysed and implemented */
            sleep(100);
        }

    }
    /*TODO: Need to destroy the memory f_ueiRF4CEMWServiceProxy*/
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return NULL;
}


RF4CEGenericServiceProxy::RF4CEGenericServiceProxy(DBus::Connection &connection, const char *path, const char *name)
    : DBus::ObjectProxy(connection, path, name)
{

}

void RF4CEGenericServiceProxy::NotifySendConfirm(const std::vector< uint8_t >& deviceID)
{


}

/******************************************************************************************
 * Function: NotifyDataReceived
 ******************************************************************************************/
/*!
 *
 * \brief      This API is invoked from the MW Process to infor that there is some RF4CE data
 *             available for the given Device ID
 *
 * \param[in]  deviceID  -  Adress of the remote device
 * \param[in]  seqNo     -  Sequence number of the data packet
 * \param[out] None
 *
 *
 * \return     None
******************************************************************************************/
void RF4CEGenericServiceProxy::NotifyDataReceived(const std::vector< uint8_t >& deviceID, const uint32_t& seqNo)
{

    RF4CE_DATA_INFO rf4ce_data_info = {0};
    std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > > dataToReceive;
    uint32_t status = RF4CEAPP_STATUS_FAILED;
    RF4CECDI_GenericRWData cdiData = {0};

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));
    RF4CEAPP_PROC_DBG(("NotifyDataReceived Seq:[%d]", seqNo));

    rf4ce_data_info.seqNo = seqNo;
    memcpy(&rf4ce_data_info.deviceId[0], &deviceID[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);

    /***** Notifies to RF4CEInternalThread *******/
    Rf4ceappPostEvent((void*)&rf4ce_data_info, EV_RF4CE_DATA_NOTIFY, sizeof(rf4ce_data_info));

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}

/******************************************************************************************
 * Function: RetrieveRf4ceData
 ******************************************************************************************/
/*!
 *
 * \brief      This API is invoked from internal Thread and handles the datainfo notification
 *             Also it retrieves the data from MW Process
 *
 * \param[in]  dataInfo  - expands as follows
 *                  deviceID  -  Adress of the remote device
 *                  seqNo     -  Sequence number of the data packet
 *
 * \param[out] None
 *
 *
 * \return     STATUS
******************************************************************************************/
RF4CE_STATUS RetrieveRf4ceData(void * dataInfo)
{
    std::vector< uint8_t > deviceID;
    std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > > dataToReceive;
    RF4CECDI_GenericRWData cdiData = {0};
    RF4CE_DATA_INFO * rfce_data_info = (RF4CE_DATA_INFO *)dataInfo;
    uint32_t seqNo  = 0;
    uint32_t status = RF4CEAPP_STATUS_FAILED;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if(rfce_data_info != NULL)
    {
        /* Form DeviceID vector */
        for (int loop = 0; loop < RF4CECDI_DEVICE_ADDRESS_LENGTH; loop++)
        {
            deviceID.push_back(rfce_data_info->deviceId[loop]);
        }

        seqNo = rfce_data_info->seqNo;
        RF4CEAPP_PROC_DBG(("seqNo[%d]",seqNo));

        /* Using the device ID & seqNo Retrieve the data from mw process */
        RF4CEGenericServiceProxy::getDBusServerInstance()->RF4CEReceive((const std::vector< uint8_t >&)deviceID, seqNo, 1, dataToReceive, status);

        if(status == RF4CEAPP_STATUS_SUCCESS)
        {
            RF4CEAPP_PROC_DBG(("Size[%d] status[0x%X] deviceIDSize[%d]", dataToReceive.size(), status, deviceID.size()));

            for (int loop = 0; loop < dataToReceive.size(); loop++)
            {
                memcpy(&cdiData.address[0], (uint8_t *)&dataToReceive[loop]._1[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);
                cdiData.length = dataToReceive[loop]._2;
                memcpy(&cdiData.payload[0], (uint8_t *)&dataToReceive[loop]._3[0], RF4CECDI_GENERIC_RW_PAYLOAD_LENGTH_MAX);
                status =(uint32_t) UAPIRF4CE_ProcessData(&cdiData);
            }
        }
    }

    RF4CEAPP_PROC_DBG(("Status  %x",status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return ((RF4CE_STATUS)status);
}

/******************************************************************************************
 * Function: setDBusServerInstance
 ******************************************************************************************/
/*!
 *
 * \brief      This API is sets the Global RF4CEGenericServiceProxy pointer with the i/p arg
 *
 * \param[in]  pointer to RF4CEGenericServiceProxy class
 *
 *
 * \param[out] None
 *
 *
 * \return     None
******************************************************************************************/
void RF4CEGenericServiceProxy::setDBusServerInstance(RF4CEGenericServiceProxy* dbus_server)
{
    RF4CEAPP_PROC_DBG(("setDBusServerInstance .."));

    _dbus_server = dbus_server;
}


/******************************************************************************************
 * Function: getDBusServerInstance
 ******************************************************************************************/
/*!
 *
 * \brief      This API is gets the RF4CEGenericServiceProxy instance
 *
 * \param[in]  None
 * \param[out] None
 *
 *
 * \return     pointer to RF4CEGenericServiceProxy class
******************************************************************************************/

RF4CEGenericServiceProxy* RF4CEGenericServiceProxy::getDBusServerInstance()
{
    return _dbus_server;
}

/******************************************************************************************
 * Function: RF4CEReceive
 ******************************************************************************************/
/*!
 *
 * \brief      This API is invoked from internal Thread and handles the datainfo notification and dbus errors and
 *             Also it retrieves the data from MW Process
 *
 * \param[in]  deviceID        -  Adress of the remote device
 *             seqNo           -  Sequence number of the data packet
 *             maxMsg          -  message size which canrevceive max
 *             dataToReceive   -  address of the receiving data
 * \param[out] None
 *
 *
 * \return     STATUS
******************************************************************************************/
void RF4CEGenericServiceProxy::RF4CEReceive(const std::vector< uint8_t >& deviceID, const uint32_t& seqNo,
                                        const uint32_t& maxMsg,
                                        std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToReceive,
                                        uint32_t& status)
{
    uint32_t mw_status = 0;
    RF4CEAPP_DBUS_ERROR_ID bus_err = RF4CEAPP_DBUS_ERROR_ID_UNKNOWN;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    try
    {
        MWService_proxy::RF4CEReceive(deviceID, seqNo, maxMsg, dataToReceive, mw_status);
        status = (uint32_t)MapMWStatusToRFAPPStatus(mw_status);
    }
    catch(DBus::Error e)
    {
        bus_err = DBUS_UTILS_MapErrStringToId(e.name());
        status = MapMWStatusToRFAPPStatus(bus_err);
    }
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}

/******************************************************************************************
 * Function: RF4CESend
 ******************************************************************************************/
/*!
 *
 * \brief      This API is invoked from the MW Process to infor that there is some RF4CE data
 *             available for the given Device ID
 *
 * \param[in]  deviceID        -  Adress of the remote device
 * \param[in]  dataToWrite     -  address of the data to write
 * \param[out] None
 *
 *
 * \return     status
******************************************************************************************/
uint32_t RF4CEGenericServiceProxy::RF4CESend(const std::vector< uint8_t >& deviceID, const std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToWrite)
{
    uint32_t mw_status = NOT_OK;
    uint32_t ret_status = RF4CEAPP_STATUS_FAILED;
    RF4CEAPP_DBUS_ERROR_ID bus_err = RF4CEAPP_DBUS_ERROR_ID_UNKNOWN;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    try
    {
        mw_status = MWService_proxy::RF4CESend(deviceID, dataToWrite);
        ret_status = (uint32_t)MapMWStatusToRFAPPStatus(mw_status);
    }
    catch(DBus::Error e)
    {
        bus_err = DBUS_UTILS_MapErrStringToId(e.name());
        ret_status = (uint32_t)MapMWStatusToRFAPPStatus((uint32_t)bus_err);
    }
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return ret_status;
}

/******************************************************************************************
 * Function: MapMWStatusToRFAPPStatus
 ******************************************************************************************/
/*!
 *
 * \brief      converts the mapmwstatus  to rfapp status
 * \param[in]  rfapp status   - status returned by rf4ce APP
 *
 *
 * \param[out] None
 *
 *
 * \return     None
******************************************************************************************/
static RF4CE_STATUS MapMWStatusToRFAPPStatus(uint32_t rfapp_stat)
{
   RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
   RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));
   RF4CEAPP_PROC_DBG(("MapMWStatusToRFAPPStatus rfapp_stat:[%d]", rfapp_stat));
   switch(rfapp_stat)
    {
        case OK :
             status = RF4CEAPP_STATUS_SUCCESS;
             break;

        case NOT_OK :
             status = RF4CEAPP_STATUS_FAILED;
             break;

        case RF4CEAPP_DBUS_ERROR_ID_NO_REPLY :
             status = RF4CEAPP_STATUS_DBUS_NO_REPLY;
             break;

        case RF4CEAPP_DBUS_ERROR_ID_SERVICE_UNKNOWN :
             status = RF4CEAPP_STATUS_DBUS_SERVICE_UNKNOWN;
             break;

        case RF4CEAPP_DBUS_ERROR_ID_UNKNOWN :
             status = RF4CEAPP_STATUS_DBUS_UNKNOWN;
             break;

        default:
            status = RF4CEAPP_STATUS_INTERNAL_ERROR;
            break;

    }
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return status;
}
