/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE Common
*  File Name           :  rf4ce_device_instance.cpp
*  Author              :
*
*  Description         :  Handles Device information - Get set interfaces
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <cstring>
#include <stdio.h>
#include <stdint.h>
#include <iostream>
#include <string.h>
#include "rf4ce_device_instance.hpp"
#include "rf4ceapp_common.h"

static Rf4ce_DeviceInstance *deviceInstance[MAX_DEV_INDEX];

Rf4ce_DeviceInstance::Rf4ce_DeviceInstance(uint32_t remoteID, uint8_t *address)
{
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Constructor Entry"));
    this->SoftwareVersion = 0; /*remote firmware version*/
    this->ProductVersion = 0;  /*bootloader version*/
    this->HardwareRevision = 0; /*Hardware version*/

    deviceInstance[remoteID] = this;
    this->deviceID = remoteID;

    memcpy(this->deviceAddr, address, RF4CECDI_DEVICE_ADDRESS_LENGTH);
    memcpy(this->mac, address, RF4CECDI_DEVICE_ADDRESS_LENGTH);

    memset(this->ProductName, 0, MAX_PRODUCT_NAME);
    memset(this->FWVerStr, 0, MAX_VERSION_STRING);
    memset(this->HWVerStr, 0, MAX_VERSION_STRING);
    memset(this->SWVerStr, 0, MAX_VERSION_STRING);
    memset(this->SerialNumStr, 0, MAX_SERIAL_NUMBER_STRING);

    RF4CEAPP_PROC_DBG(("Rf4ce_DeviceInstance remoteID[%d]", remoteID));

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Constructor Exit"));
}

/******************************************************************************************
* Function: getRf4ceDeviceInstance
******************************************************************************************/
/*!
*
* \brief      This API gets the device instance of the given remote id
*
* \param[in]  remoteID
* \param[out] None
*
*
* \return     pointer to the Rf4ce_DeviceInstance
******************************************************************************************/
Rf4ce_DeviceInstance* Rf4ce_DeviceInstance::getRf4ceDeviceInstance(uint32_t remoteID)
{
    STATUS stat = ERROR_CODE_FAILED;
    Rf4ce_DeviceInstance* dev_instance = NULL;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if(remoteID < MAX_DEV_INDEX)
    {
        dev_instance = deviceInstance[remoteID];
        stat = ERROR_CODE_SUCCESS;
    }

    RF4CEAPP_PROC_DBG(("stat = 0x%X", stat));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));

    return dev_instance;
}

/******************************************************************************************
* Function: getRemoteFirmwareVersion
******************************************************************************************/
/*!
*
* \brief      This API provides the SW version of the remote id in the argument from the dev instance structure
*
* \param[in]  remoteID
* \param[out] versionString
*
*
* \return     None
******************************************************************************************/
void Rf4ce_DeviceInstance::getRemoteFirmwareVersion(uint32_t remoteID, char* versionString)
{
    STATUS stat = ERROR_CODE_FAILED;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if(remoteID < MAX_DEV_INDEX)
    {
        if((NULL != versionString) && (NULL != deviceInstance[remoteID]))
        {
            strcpy(versionString, deviceInstance[remoteID]->SWVerStr); // ToDo: define SWVerStr size and do strncpy
            RF4CEAPP_PROC_DBG(("VersionString [%s]", versionString));
            stat = ERROR_CODE_SUCCESS;
        }
    }

    RF4CEAPP_PROC_DBG(("stat = 0x%X ", stat));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}

uint32_t Rf4ce_DeviceInstance::getRemoteID()
{
    return this->deviceID;
}

/******************************************************************************************
* Function: Rf4ce_FindRemoteIdFromDeviceId
******************************************************************************************/
/*!
*
* \brief      This API gets the remoteID for the given deviceID
*
* \param[in]  deviceID
* \param[out] remoteID
*
*
* \return     none
******************************************************************************************/
void Rf4ce_FindRemoteIdFromDeviceId(uint8_t* deviceId, uint32_t *remoteID)
{
    int32_t index = 0, status = ERROR_CODE_FAILED;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    for (index = 0; index < MAX_DEV_INDEX; index++)
    {
        if (deviceInstance[index] != NULL)
        {
            if (!(memcmp(deviceInstance[index]->mac, &deviceId[0], RF4CECDI_DEVICE_ADDRESS_LENGTH)))
            {
                *remoteID = index;
                status = ERROR_CODE_SUCCESS;
                break;
            }
        }
    }

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}
