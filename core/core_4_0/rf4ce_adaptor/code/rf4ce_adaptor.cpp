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
*  File Name               : rf4ce_adaptor.cpp
*  Author                  : Uvaraja Pandian
*  Originated              : 15-01-2018
*  Description             : MW Service adaptor provided for DBUS.
*
******************************************************************************/

#include <vector>
#include <string.h>
#include <cstdlib>

/* Gerneral includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdiether.h"
#include "hdicore.h"
#include "hdidrive.h"
#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "hdishim_genericrw.h"
#include "shim_vendor_data.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "coredbg.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "process_rf4ce_generic_rw.h"
#include "rf4ce_cdi_header.hpp"
#include "RF4CEGenericServiceAdaptor.hpp"
#include "rf4ce_adaptor.hpp"
#include "rf4ce_mw_if.hpp"

#define NO_OF_MSG_SENT 1
#define MAX_NO_MSG_TO_STORE 5

static RF4CEBUF_NOTIFIED_LIST rf4cebuf_list[MAX_NO_MSG_TO_STORE];
static ULONG msg_count = 0;
static ULONG generatedSeqNo = 0;
static STATUS Rf4ceBufferSetData(HDISHIM_RF4CEIEEEAddress address, ULONG seq_no, HDISHIM_RF4CE_GENERICRW_DATA *rw_data);
static void Rf4ceBufferGetData(HDISHIM_RF4CEIEEEAddress address, ULONG seq_no, ULONG max_msg,
                RF4CECDI_GenericRWData **rw_data, ULONG * no_of_msg, ULONG *ret_status);
static RF4CECDI_GenericRWData genericRWDataBuffer;
/*****************************************************************************
* Function Name :   Rf4ceAdapterNotifyDataReceived
* Description   :   Method to notify the client that the rf4ce data has been recieved.
*                   The data will be stored in the buffer module and it will be notified via dbus.
* Parameters    :   address - Device Address
*                   rw_data - RF4CE data buffer
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
/*TODO: Modify the currect vector to char[] */
void Rf4ceAdapterNotifyDataReceived(HDISHIM_RF4CEIEEEAddress address, HDISHIM_RF4CE_GENERICRW_DATA *rw_data)
{
    RF4CEOTA_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, __FUNCTION__, "ENTRY!!!"));
    std::vector < uint8_t > deviceID(RF4CECDI_DEVICE_ADDRESS_LENGTH);

    /*Convert the deviceID vector to char[]*/
    for (int i = 0; i < deviceID.size(); ++i)
        deviceID[i] = address[i];

    /*Generate the sequence no*/
    ++generatedSeqNo;

    /*Set the data to the rf4ce buffer module*/
    Rf4ceBufferSetData(address, generatedSeqNo, rw_data);

    /*Notify the client about the rf4ce data received*/
    RF4CEGenericServiceAdaptor::getDBusServerInstance()->NotifyDataReceived(deviceID, generatedSeqNo);

    RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "\n Notify - %d \n", generatedSeqNo));
    RF4CEOTA_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, __FUNCTION__, "EXIT!!!"));
}

/*****************************************************************************
* Function Name :   Rf4ceAdapterSendData
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*****************************************************************************/
/*TODO: Modify the currect vector to char[] */
uint32_t Rf4ceAdapterSendData(const std::vector< uint8_t >& deviceID, const std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToWrite)
{
    HDISHIM_RF4CE_GENERICRW_DATA mwData;

    RF4CEOTA_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, __FUNCTION__, "ENTRY!!!"));
    RF4CEOTA_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__, "\n WriteData Size - %d \n", dataToWrite.size()));

    for (int loopCount = 0; loopCount < dataToWrite.size(); loopCount++)
    {
        /*RF4CE MAC address*/
        memcpy(&mwData.data.rf4ce_data_ex.address[0], &deviceID[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);
        mwData.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
        mwData.data.rf4ce_data_ex.length = dataToWrite[loopCount]._2;
        memcpy(&mwData.data.rf4ce_data_ex.payload[0], &dataToWrite[loopCount]._3[0], RF4CECDI_GENERIC_RW_PAYLOAD_LENGTH_MAX);

        RF4CEOTA_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__, "\n Buffer Size - %d \n", dataToWrite[loopCount]._2));

        /*TODO: post a msg to RDA task and invoke the shim interface*/
        WriteRF4CEGenericRWData(&mwData, sizeof(HDISHIM_RF4CE_GENERICRW_DATA));
    }

    RF4CEOTA_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, __FUNCTION__, "EXIT!!!"));

    return OK;
}

/*****************************************************************************
* Function Name :   Rf4ceAdapterReceiveData
* Description   : 
* Parameters    :
* Changes       :
* Returns       :
*****************************************************************************/
/*TODO: Current this code handles only one message from the DBUS. In case multiple
    messages, this interface has to be enhanced.*/

void Rf4ceAdapterReceiveData(const std::vector< uint8_t >& deviceID, const uint32_t& seqNo, const uint32_t& maxMsg,
                    std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToReceive,
                    uint32_t& status)
{

    typedef ::DBus::Struct < std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > DBUSRF4CEStruct;
    UBYTE address[RF4CECDI_DEVICE_ADDRESS_LENGTH];
    ULONG mwStatus = NOT_OK;
    ULONG loopCount = 0;
    RF4CECDI_GenericRWData *cdiData = NULL;
    ULONG noOfMsg = 0;

    RF4CEOTA_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, __FUNCTION__, "ENTRY!!!"));
    status = NOT_OK;
    /*RF4CE MAC address: Convert the vector to char[]*/
    memcpy(&address[0], &deviceID[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);

    /*Get the RF4CE packet from the rf4ce buffer module*/
    Rf4ceBufferGetData(address, seqNo, maxMsg,
                    &cdiData, &noOfMsg, &mwStatus);

    RF4CEOTA_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__, "seqNo:%d noOfMsg:%d mwStatus:%d", seqNo, noOfMsg, mwStatus));

    if((mwStatus == OK) && (cdiData != NULL))
    {
        for (loopCount = 0; loopCount < noOfMsg; loopCount++)
        {
            DBUSRF4CEStruct rf4ceData;

            /*Convert the data from char[] to vector and add it to the list*/
            rf4ceData._1.resize(RF4CECDI_DEVICE_ADDRESS_LENGTH);
            rf4ceData._3.resize(RF4CECDI_GENERIC_RW_PAYLOAD_LENGTH_MAX);
            memcpy(&rf4ceData._1[0], &cdiData->address[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);
            rf4ceData._2 = cdiData->length;
            memcpy(&rf4ceData._3[0], &cdiData->payload[0], RF4CECDI_GENERIC_RW_PAYLOAD_LENGTH_MAX);
            dataToReceive.push_back(rf4ceData);
            RF4CEOTA_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__, "loopCount:%d Length:%d", loopCount, cdiData->length));
        }
    }

    if(mwStatus == OK)
    {
        status = OK;
    }

    RF4CEOTA_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, __FUNCTION__, "EXIT!!!"));
}

static STATUS Rf4ceBufferSetData(HDISHIM_RF4CEIEEEAddress address, ULONG seq_no, HDISHIM_RF4CE_GENERICRW_DATA *rw_data)
{
    if(msg_count >= MAX_NO_MSG_TO_STORE)
    {
       msg_count = 0;
    }

    rf4cebuf_list[msg_count].identifier = seq_no;
    memcpy(rf4cebuf_list[msg_count].gen_data.data.rf4ce_data_ex.address, rw_data->data.rf4ce_data_ex.address, RF4CECDI_DEVICE_ADDRESS_LENGTH);
    rf4cebuf_list[msg_count].gen_data.data.rf4ce_data_ex.length = rw_data->data.rf4ce_data_ex.length;
    memcpy(rf4cebuf_list[msg_count].gen_data.data.rf4ce_data_ex.payload, rw_data->data.rf4ce_data_ex.payload, RF4CECDI_GENERIC_RW_PAYLOAD_LENGTH_MAX);

    msg_count++;

    return OK;
}

static void Rf4ceBufferGetData(HDISHIM_RF4CEIEEEAddress address, ULONG seq_no, ULONG max_msg,
                RF4CECDI_GenericRWData **rw_data, ULONG * no_of_msg, ULONG *ret_status)
{
    RF4CECDI_GenericRWData *data = NULL;
    ULONG loopCount = 0;
    ULONG count = 0;

    for (count = 0; count < MAX_NO_MSG_TO_STORE; count++)
    {
        if (rf4cebuf_list[count].identifier == seq_no)
        {
            data = (RF4CECDI_GenericRWData *) &genericRWDataBuffer;
            memset(&genericRWDataBuffer , 0 , sizeof(RF4CECDI_GenericRWData));
            if((rw_data != NULL) && (data != NULL))
            {
                *no_of_msg = NO_OF_MSG_SENT;
                *rw_data = data;
                for (loopCount = 0; loopCount < *no_of_msg; loopCount++)
                {
                    memcpy(data->address, rf4cebuf_list[count].gen_data.data.rf4ce_data_ex.address, RF4CECDI_DEVICE_ADDRESS_LENGTH);
                    data->length = rf4cebuf_list[count].gen_data.data.rf4ce_data_ex.length;
                    memcpy(data->payload, rf4cebuf_list[count].gen_data.data.rf4ce_data_ex.payload, RF4CECDI_GENERIC_RW_PAYLOAD_LENGTH_MAX);


                    *ret_status = OK;
                }

                break;
            }
        }
    }
}

