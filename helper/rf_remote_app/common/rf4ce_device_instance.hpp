/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           :  rf4ce_device_instance.hpp
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/


#ifndef __RF4CE_DEVICE_INSTANCE__
#define __RF4CE_DEVICE_INSTANCE__

#include "uapi_params.h"
#include "remote_params.hpp"

#define MAX_SUPPORTED_REMOTE    5
#define MAX_DEV_INDEX           MAX_SUPPORTED_REMOTE

/*! \def MAX_VERSION_STRING
 *  *   The maximum FWVerStr HWVerStr SWVerStr version string length is defined as 14
 *   */
#define MAX_VERSION_STRING 14

/*! \def MAX_SERIAL_NUMBER_STRING
 *  *   The maximum SerialNumStr string length is defined as 13
 *   */
#define MAX_SERIAL_NUMBER_STRING 13

class Rf4ce_DeviceInstance : public UAPI_RemoteParams
{
    public:
        uint32_t SoftwareVersion; /*remote firmware version*/
        uint32_t ProductVersion;  /*bootloader version*/
        uint8_t mac[RF4CECDI_DEVICE_ADDRESS_LENGTH];
        char ProductName[MAX_PRODUCT_NAME];
        char FWVerStr[MAX_VERSION_STRING];
        char HWVerStr[MAX_VERSION_STRING];
        char SWVerStr[MAX_VERSION_STRING];/*remote firmware version string*/
        char SerialNumStr[MAX_SERIAL_NUMBER_STRING];
        uint8_t HardwareRevision;

    public:
        Rf4ce_DeviceInstance(uint32_t remoteID, uint8_t *address);
        static Rf4ce_DeviceInstance* getRf4ceDeviceInstance(uint32_t remoteID);
        void getRemoteFirmwareVersion(uint32_t deviceId, char* versionString);
        uint32_t getRemoteID();
};

#endif /* !__RF4CE_DEVICE_INSTANCE__ */

