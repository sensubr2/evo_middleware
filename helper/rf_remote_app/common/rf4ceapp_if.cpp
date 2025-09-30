/*****************************************************************************
*  Copyright (c) 2018  : Cisco Systems.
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
*  File Name           :  rf4ceapp_if.cpp
*  Author              :  Uvaraja Pandian
*  Originated          :
*
*  Description         : It interfaces between the UAPI and cdi data
*
*                      :
*
******************************************************************************/

/*std includes*/
#include <iostream>

#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <poll.h>
#include <errno.h>
#include "uapi.h"
#include <fcntl.h>
#include <stdio.h>

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif
#include "rf4ceapp_common.h"

/*mw includes*/
#include "rf4ce_cdi_header.hpp"
#include "rf4ceapp_types.h"
#include "rf4ce_mw_if_proxy.h"
#include "remote_params.hpp"
#include "rf4ceapp_if.h"
#include "rf4ce_device_instance.hpp"
#include "uapi_common.h"
#include "SWUpgradeSession.hpp"
#include "rf4ceapp_utils.h"
#ifdef ENABLE_QUICKSET
#include "rapi_wrapper.h"
#endif /* ENABLE_QUICKSET */

typedef void (*UIF_ConfigParam_CB_t)(UAPI_RemoteID_t rid, UAPI_configParamStruct_t* configParams);
typedef struct
{
    UAPIFeatureID_t appId;
    UIF_ConfigParam_CB_t cb;
}UIF_configparamCallback_data_t;

static inline void writeBuffer32(uint8_t *generic_payload, uint32_t value, uint32_t *offset);
static inline void writeBuffer16(uint8_t *generic_payload, uint16_t value, uint32_t *offset);
static inline void writeBuffer8(uint8_t *generic_payload, uint8_t value, uint32_t *offset);
static inline uint16_t readUShort_LE(uint8_t *ptr);
static inline uint8_t readUByte_LE(uint8_t *ptr);
static inline uint32_t readUInt_LE(uint8_t* ptr);

static UIF_configparamCallback_data_t s_configParam_cb[UAPI_APPID_INDEX_max] =
{
        {UAPIFeatureIDGeneralServices           ,     NULL},
        {UAPIFeatureIDOTA                       ,     NULL},
        {UAPIFeatureIDRemoteAPI                 ,     NULL},
        {UAPIFeatureIDUserActivity              ,     NULL},
        {UAPIFeatureIDUrcKey                    ,     NULL},
        {UAPIFeatureIDText                      ,     NULL},
        {UAPIFeatureIDRemoteFinder              ,     NULL},
        {UAPIFeatureIDAnyMotion                 ,     NULL},
        {UAPIFeatureIDOrientation               ,     NULL},
        {UAPIFeatureIDRelativeMotion            ,     NULL},
        {UAPIFeatureIDHighResRelativeMotion     ,     NULL},
        {UAPIFeatureIDAbsolutePosition          ,     NULL},
        {UAPIFeatureIDHighResAbsolutePosition   ,     NULL},
        {UAPIFeatureIDAudio                     ,     NULL},
        {UAPIFeatureIDStorage                   ,     NULL},
        {UAPIFeatureIDRawAccelerometer          ,     NULL},
        {UAPIFeatureIDBatteryStatus             ,     NULL},
        {UAPIFeatureIDRawSensorData             ,     NULL},
        {UAPIFeatureIDTestMode                  ,     NULL}
};

/*Private Functions*/
static RF4CE_STATUS getUAPIDataPacket(RF4CECDI_GenericRWData *cdiData, UAPIDataPkt *msgData);
static void UAPI_CallbackConfigParam(void* data);
static void UAPI_CallbackOTA( void* data);
static BOOL getRemoteIDFromList(RF4CECDI_GenericRWData *cdiData, UAPI_RemoteID_t *rid);
#if defined (ENABLE_RF4CE_PACKET_LOG) || defined (ENABLE_UAPI_COMMUNICATION_LOGS)
static void DumpRF4CECDIPacket(RF4CECDI_GenericRWData *cdiData, const char *fnName);
#endif /* ENABLE_RF4CE_PACKET_LOG || ENABLE_UAPI_COMMUNICATION_LOGS*/

/*Private Variables*/
static Rf4ce_DeviceInstance* rf4ceDeviceInstance[MAX_SUPPORTED_REMOTE];


/*Public Functions*/
RF4CE_STATUS UAPIRF4CE_RegisterCallback(void)
{
    uapi_status_t uapi_status = UAPI_SUCCESS;
    RF4CE_STATUS ret_status = RF4CEAPP_STATUS_FAILED;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPIRF4CE_RegisterCallback Enter"));

    uapi_status = UAPI_RegisterCallback(UAPI_CONFIGURATION_NAME, UAPI_CallbackConfigParam);
    RF4CEAPP_PROC_DBG((" Register UAPI_CONFIGURATION_NAME Status :[%d]", uapi_status));
    if(uapi_status == UAPI_SUCCESS)
    {
            uapi_status = UAPI_RegisterCallback(UAPI_OTA_NAME, UAPI_CallbackOTA);
            RF4CEAPP_PROC_DBG((" Register UAPI_OTA_NAME Status :[%d]", uapi_status));
    }

#ifdef ENABLE_QUICKSET
    uapi_status = QS_RAPI_RegisterCallback();
    RF4CEAPP_PROC_DBG(("QS_RAPI_RegisterCallback Status :[%d]", uapi_status));
#endif /* ENABLE_QUICKSET */

    if(uapi_status == UAPI_SUCCESS)
    {
        ret_status = RF4CEAPP_STATUS_SUCCESS;
    }

    RF4CEAPP_PROC_DBG(("UAPIRF4CE_RegisterCallback ret_status=0x%X", ret_status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPIRF4CE_RegisterCallback Exit"));

    return ret_status;
}

RF4CE_STATUS UAPIRF4CE_SendData(RF4CECDI_GenericRWData *cdiData)
{
    std::vector< uint8_t > deviceID(RF4CECDI_DEVICE_ADDRESS_LENGTH);
    std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > > dataToWrite;
    typedef ::DBus::Struct < std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > RF4CEStruct;
    RF4CEStruct item;
    uint32_t  send_status = (uint32_t)RF4CEAPP_STATUS_FAILED ;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPIRF4CE_SendData Enter"));

    memcpy(&deviceID[0], cdiData->address, RF4CECDI_DEVICE_ADDRESS_LENGTH);
    item._1 = deviceID;
    item._2 = cdiData->length;
    item._3.resize(RF4CECDI_GENERIC_RW_PAYLOAD_LENGTH_MAX);
    memcpy(&item._3[0], cdiData->payload, RF4CECDI_GENERIC_RW_PAYLOAD_LENGTH_MAX);

    dataToWrite.push_back(item);

    send_status = RF4CEGenericServiceProxy::getDBusServerInstance()->RF4CESend(deviceID, dataToWrite);
    RF4CEAPP_PROC_DBG(("UAPIRF4CE_SendData Data Size = %d", dataToWrite.size()));

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPIRF4CE_SendData Exit"));
    return (RF4CE_STATUS)send_status;
}

RF4CE_STATUS UAPIRF4CE_ProcessData(RF4CECDI_GenericRWData *cdiData)
{
    RF4CE_STATUS ret_status = RF4CEAPP_STATUS_FAILED;
    UAPIDataPkt msgData = {0};

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPIRF4CE_ProcessData Enter"));

    if(cdiData != NULL)
    {
        ret_status = getUAPIDataPacket(cdiData, &msgData);

        RF4CEAPP_PROC_DBG(("getUAPIDataPacket Status = %d", ret_status));

        if(ret_status == RF4CEAPP_STATUS_SUCCESS)
        {
            UAPI_DeMultiplexer(&msgData);
        }

        /*Memory allocated by the getUAPIDataPacket is freed here*/
        if(msgData.data != NULL)
        {
            free(msgData.data);
            msgData.data = NULL;
        }
    }

    RF4CEAPP_PROC_DBG(("UAPIRF4CE_ProcessData ret_status=0x%X", ret_status));

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPIRF4CE_ProcessData Exit"));

    return ret_status;
}


static void UAPI_CallbackOTA(void* data)
{
    STATUSINFO upgradeStatusInfo;
    UAPIFeatureData_t *feature = (UAPIFeatureData_t *)data;
    UAPI_RemoteID_t remoteId = 0;
    UAPI_OTAStatus_t  *otaData = NULL;
    UINT8 percent = 0xff;
    std::vector< uint8_t > extendedInfo;
    SW_VERSION version;
    char versionStringTmp[MAX_VERSION_STRING_LENGTH] = {0};
    std::vector< uint8_t > versionString;
    STATUSINFO curupgradeStatusInfo;
    uint32_t alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
    RF4CE_STATUS status = RF4CEAPP_STATUS_SUCCESS;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPI_CallbackOTA Enter"));

    if(feature != NULL)
    {
        remoteId = feature->remoteId;
        if(remoteId != INVALID_REMOTE_ID)
        {
            otaData = (UAPI_OTAStatus_t  *)feature->featureData;
            if(otaData != NULL)
            {
#ifdef ENABLE_UAPI_COMMUNICATION_LOGS
                printf("RF4CE_DEBUG UAPI_CallbackOTA otaData->status[%d]\n", otaData->status);
#endif /* ENABLE_UAPI_COMMUNICATION_LOGS */
                switch(otaData->status)
                {
                    case OTA_UPGRADE_COMPLETE:
                    {
                        UAPI_GetInfo(0, remoteId);
                        UAPIRF4CE_SendFreqAgilityPacket(remoteId, FREQUENCY_AGILITY_ENABLE);

                        rf4ceDeviceInstance[remoteId]->SoftwareVersion = (otaData->swVersion[3] << BITS_IN_THREE_BYTES)
                                                                | (otaData->swVersion[2] << BITS_IN_SHORT)
                                                                | (otaData->swVersion[1] << BITS_IN_BYTE)
                                                                | (otaData->swVersion[0]);
                        sprintf(rf4ceDeviceInstance[remoteId]->SWVerStr, RF4CE_VER_STR_FORMAT_HEX,
                                    ((rf4ceDeviceInstance[remoteId]->SoftwareVersion) & BYTE_MASK),
                                    ((rf4ceDeviceInstance[remoteId]->SoftwareVersion >> BITS_IN_BYTE ) & BYTE_MASK),
                                    ((rf4ceDeviceInstance[remoteId]->SoftwareVersion >> BITS_IN_SHORT ) & BYTE_MASK));

                        upgradeStatusInfo.upgradeState = UPGRADE_STATE_COMPLETED;
                        upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_SUCESS;
                        upgradeStatusInfo.upgradePercent = MAX_PERCENT;
                        upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INVALID;
                        upgradeStatusInfo.upgradeErrorInfo.errorId = 0;
                    }
                    break;
                    case OTA_UPGRADE_STARTED:
                    {
                        alarm_handle = GetSessionAlarmHandleByRemoteId(remoteId);
                        if(alarm_handle != RF4CEAPP_ALARM_HANDLE_ILLEGAL)
                        {
                            /* Cancel the timer on receiving first UAPI callback */
                            Rf4ceAppCancelTimer(alarm_handle);
                            /* Reset the alarm handle in session */
                            SetSessionAlarmHandleByRemoteId(remoteId, RF4CEAPP_ALARM_HANDLE_ILLEGAL);
                        }
                        percent = MIN_PERCENT;
                        upgradeStatusInfo.upgradeState = UPGRADE_STATE_IN_PROGRESS;
                        upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_INVALID;
                        upgradeStatusInfo.upgradePercent = percent;
                        upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INVALID;
                        upgradeStatusInfo.upgradeErrorInfo.errorId = 0;
                    }
                    break;
                    case OTA_UPGRADE_IN_PROGRESS:
                    {
                        percent = (((otaData->current_byte * UEI_DECRYPTION_NUM_FACTOR) /  UEI_DECRYPTION_DEN_FACTOR) * MAX_PERCENT)/otaData->total_bytes;
                        upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_INVALID;
                        upgradeStatusInfo.upgradeState = UPGRADE_STATE_IN_PROGRESS;
                        upgradeStatusInfo.upgradePercent = percent;
                        upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INVALID;
                        upgradeStatusInfo.upgradeErrorInfo.errorId = 0;
                    }
                    break;
                    case OTA_UPGRADE_CANCELLED:
                    {
                        UAPI_GetInfo(0, remoteId);
                        UAPIRF4CE_SendFreqAgilityPacket(remoteId, FREQUENCY_AGILITY_ENABLE);

                        upgradeStatusInfo.upgradeState = UPGRADE_STATE_COMPLETED;
                        upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_CANCELLED;
                        upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INTERNAL;
                        upgradeStatusInfo.upgradeErrorInfo.errorId = RF4CEAPP_ERRID_CBK_MASK << BITS_IN_BYTE | otaData->status;
                    }
                    break;
                    case OTA_UPGRADE_FAILED:
                    {
                        UAPI_GetInfo(0, remoteId);
                        UAPIRF4CE_SendFreqAgilityPacket(remoteId, FREQUENCY_AGILITY_ENABLE);

                        alarm_handle = GetSessionAlarmHandleByRemoteId(remoteId);
                        if(alarm_handle != RF4CEAPP_ALARM_HANDLE_ILLEGAL)
                        {
                            /* Cancel the timer on receiving first UAPI callback */
                            Rf4ceAppCancelTimer(alarm_handle);
                            /* Reset the alarm handle in session */
                            SetSessionAlarmHandleByRemoteId(remoteId, RF4CEAPP_ALARM_HANDLE_ILLEGAL);
                        }

                        upgradeStatusInfo.upgradeState = UPGRADE_STATE_COMPLETED;
                        upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_FAILED;
                        upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INTERNAL;
                        upgradeStatusInfo.upgradeErrorInfo.errorId = RF4CEAPP_ERRID_CBK_MASK << BITS_IN_BYTE | otaData->status;

                    }
                    break;
                    case OTA_UPGRADE_TIMEDOUT:
                    {
                        UAPI_GetInfo(0, remoteId);
                        UAPIRF4CE_SendFreqAgilityPacket(remoteId, FREQUENCY_AGILITY_ENABLE);

                        upgradeStatusInfo.upgradeState  = UPGRADE_STATE_COMPLETED;
                        upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INTERNAL;
                        upgradeStatusInfo.upgradeErrorInfo.errorId = RF4CEAPP_ERRID_CBK_MASK << BITS_IN_BYTE | otaData->status;
                        GetStatusInfoFromSession((uint8_t)remoteId, &curupgradeStatusInfo);
                        RF4CEAPP_PROC_DBG(("Current upgradeState=%d", curupgradeStatusInfo.upgradeState));

                        if(curupgradeStatusInfo.upgradeState == UPGRADE_STATE_CANCEL_REQUESTED)
                        {
                            RF4CEAPP_PROC_DBG(("UAPI_CallbackOTA Cancelled by User"));
                            upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_CANCELLED;
                        }
                        else
                        {
                            RF4CEAPP_PROC_DBG(("UAPI_CallbackOTA Timeout by System"));
                            upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_FAILED;
                        }
                    }
                    break;
                    default:
                    {
                        status = RF4CEAPP_STATUS_INVALID_PARAMETER;
                        upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INVALID;
                        upgradeStatusInfo.upgradeErrorInfo.errorId = 0;
                    }
                    break;
                }

                if(status == RF4CEAPP_STATUS_SUCCESS)
                {
                    version = GetRequestedDownloadVersion(remoteId);
                    sprintf((char *)upgradeStatusInfo.version, RF4CE_VER_STR_FORMAT_HEX,
                            version.majorVersionNum, version.minorVersionNum, version.swReleaseNum);
                    UpdateStatusInfoInSession((uint8_t)remoteId, &upgradeStatusInfo);
                }
            }
        }
    }

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPI_CallbackOTA Exit"));

}

static int32_t getConfigParamCBIndex(UAPIFeatureID_t appId)
{
    int32_t loopCount = 0;

    for (loopCount = 0; loopCount < UAPI_APPID_INDEX_max; loopCount++)
    {
        if (s_configParam_cb[loopCount].appId == appId)
        {
            break;
        }
    }

    RF4CEAPP_PROC_DBG(("getConfigParamCBIndex loopCount=%d appId=%d", loopCount, appId));

    return loopCount;
}

#if defined (ENABLE_RF4CE_PACKET_LOG) || defined (ENABLE_UAPI_COMMUNICATION_LOGS)
static void DumpRF4CECDIPacket(RF4CECDI_GenericRWData *cdiData, const char *fnName)
{
    uint32_t loopCount = 0;

    printf("RF4CE_DEBUG DumpRF4CECDIPacket[%s] IEEE Addr: 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X\n",
                        fnName,
                        cdiData->address[0], cdiData->address[1], cdiData->address[2],
                        cdiData->address[3], cdiData->address[4], cdiData->address[5],
                        cdiData->address[6], cdiData->address[7]);

    printf("RF4CE_DEBUG DumpRF4CECDIPacket Length : %d\n", cdiData->length);

    printf("RF4CE_DEBUG DumpRF4CECDIPacket Payload : ");
    for (loopCount = 0; loopCount < cdiData->length; loopCount++)
    {
        printf(" 0x%X|", cdiData->payload[loopCount]);
    }
    printf("\nDUMP END\n");
}
#endif /* ENABLE_RF4CE_PACKET_LOG || ENABLE_UAPI_COMMUNICATION_LOGS*/

static INT16 UAPICB_SendInterface(UAPIDataPkt * pkt)
{
    RF4CECDI_GenericRWData cdiData;
    uint32_t offset = 0;
    int16_t sendStatus = 0;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPICB_SendInterface Enter"));
    if(pkt != NULL)
    {
        RF4CEAPP_PROC_DBG(("DEBUG  rid:%d dataLength[0x%X] appID=0x%X opCode=0x%X seqNum=0x%X", pkt->remoteId, pkt->dataLength, pkt->uapiHdr.appID, pkt->uapiHdr.opCode, pkt->uapiHdr.seqNum));

        memcpy(cdiData.address, rf4ceDeviceInstance[pkt->remoteId]->getDeviceAddr(), RF4CECDI_DEVICE_ADDRESS_LENGTH);

        writeBuffer32(cdiData.payload, 0x0E, &offset);
        writeBuffer32(cdiData.payload, pkt->dataLength + sizeof(UAPIHdr_t) + 4, &offset);

        writeBuffer8(cdiData.payload, rf4ceDeviceInstance[pkt->remoteId]->getProfileID(), &offset);
        writeBuffer16(cdiData.payload, rf4ceDeviceInstance[pkt->remoteId]->getVendorID(), &offset);

        writeBuffer8(cdiData.payload, 0x4c, &offset);
        writeBuffer32(cdiData.payload, 0x64, &offset);

        memcpy((uint8_t *)&cdiData.payload[offset], &(pkt->uapiHdr), sizeof(UAPIHdr_t));
        offset += sizeof(UAPIHdr_t);
        memcpy((uint8_t *)&cdiData.payload[offset], pkt->data, pkt->dataLength);

        offset += pkt->dataLength;
        cdiData.length = offset;

#if defined (ENABLE_RF4CE_PACKET_LOG) || defined (ENABLE_UAPI_COMMUNICATION_LOGS)
        DumpRF4CECDIPacket(&cdiData, "UAPICB_SendInterface");
#endif /* ENABLE_RF4CE_PACKET_LOG || ENABLE_UAPI_COMMUNICATION_LOGS*/

        /*TODO: Post a msg to the other task and invoke the dbus interface*/
        sendStatus = (uint16_t)UAPIRF4CE_SendData(&cdiData);
    }

    RF4CEAPP_PROC_DBG(("SendInterface bytesWritten=%d", sendStatus));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPICB_SendInterface Exit"));

    return sendStatus;
}

RF4CE_STATUS UAPIRF4CE_SendFreqAgilityPacket(uint8_t remoteId, BOOL value)
{
    RF4CECDI_GenericRWData cdiData;
    uint32_t offset = 0;
    uint32_t agilityValue = value;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPIRF4CE_SendFreqAgilityPacket Enter"));

    memcpy(cdiData.address, rf4ceDeviceInstance[remoteId]->getDeviceAddr(), RF4CECDI_DEVICE_ADDRESS_LENGTH);

    writeBuffer32(cdiData.payload, GENERICRW_MSG_ID_WRITE_FREQUENCY_AGILITY_BYTE, &offset);
    writeBuffer32(cdiData.payload, FREQUENCY_AGILITY_PAYLOAD_VALUE_LENGTH, &offset);
    writeBuffer32(cdiData.payload, agilityValue, &offset);

    cdiData.length = offset;

#if defined (ENABLE_RF4CE_PACKET_LOG) || defined (ENABLE_UAPI_COMMUNICATION_LOGS)
    DumpRF4CECDIPacket(&cdiData, "UAPICB_SendInterface");
#endif /* ENABLE_RF4CE_PACKET_LOG || ENABLE_UAPI_COMMUNICATION_LOGS*/

    /*TODO: Post a msg to the other task and invoke the dbus interface*/
    UAPIRF4CE_SendData(&cdiData);

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("UAPIRF4CE_SendFreqAgilityPacket Exit"));
    return RF4CEAPP_STATUS_SUCCESS;
}

/*TODO: This API has to be reworked to store it properly*/
static void UAPI_CallbackConfigParam(void* data)
{
    UAPI_productInfo_t productInfo;
    UINT32 version = 0;
    UINT32 cpuData = 0;
    UAPI_config_rxed_param_list_t *pParamList = (UAPI_config_rxed_param_list_t *)data;
    UAPI_RemoteID_t remoteId = pParamList->remoteId;
    UAPI_core_config_param_data_t param;
    UAPIFeatureID_t appId = (UAPIFeatureID_t)pParamList->appId;
    uapi_status_t uapi_status = UAPI_SUCCESS;

    if(UAPI_SUCCESS == UAPI_GetRxedConfigData(remoteId, appId, UAPI_CORE_PARAM_ID_PRODUCTINFO, (void *)&param.prodInfo))
    {
        UAPI_product_info_t *pProdInfo = (UAPI_product_info_t *) param.prodInfo;

        memcpy(rf4ceDeviceInstance[remoteId]->ProductName, pProdInfo->name, MAX_PRODUCT_NAME);
        rf4ceDeviceInstance[remoteId]->ProductName[MAX_PRODUCT_NAME] = 0; //terminator

        rf4ceDeviceInstance[remoteId]->SoftwareVersion = pProdInfo->ver;

        sprintf(rf4ceDeviceInstance[remoteId]->SWVerStr, RF4CE_VER_STR_FORMAT,
                        ((rf4ceDeviceInstance[remoteId]->SoftwareVersion >> 0 ) & 0xFF),
                        ((rf4ceDeviceInstance[remoteId]->SoftwareVersion >> 8 ) & 0xFF),
                        ((rf4ceDeviceInstance[remoteId]->SoftwareVersion >> 16) & 0xFF));

        RF4CEAPP_PROC_DBG(("DEBUG  UapiProductInfo SWVerStr[%s]", rf4ceDeviceInstance[remoteId]->SWVerStr));

#ifdef ENABLE_UAPI_COMMUNICATION_LOGS
        printf("RF4CE_DEBUG UapiProductInfo SWVerStr[%s]\n", rf4ceDeviceInstance[remoteId]->SWVerStr);
#endif /* ENABLE_UAPI_COMMUNICATION_LOGS */
    }

    if(UAPI_SUCCESS == UAPI_GetRxedConfigData(remoteId, appId, UAPI_CORE_PARAM_ID_VERSIONINFO, (void *)&param.verInfo   ))
    {
        RF4CEAPP_PROC_DBG(("DEBUG  Config verInfo=0x%08x", param.verInfo));
    }

    RF4CEAPP_PROC_DBG(("Exit callbackConfigParam "));

    return;
}

static BOOL isRemoteAvailable(RF4CECDI_GenericRWData *cdiData, int32_t *index)
{
    BOOL availabilityStatus = FALSE;

    for (int loopCount = 0; loopCount < MAX_SUPPORTED_REMOTE; loopCount++)
    {
        if(rf4ceDeviceInstance[loopCount] != NULL)
        {
            if(0 == memcmp(cdiData->address, rf4ceDeviceInstance[loopCount]->getDeviceAddr(), RF4CECDI_DEVICE_ADDRESS_LENGTH))
            {
                availabilityStatus = TRUE;
                *index = loopCount;
                break;
            }
        }
    }

    return availabilityStatus;
}

static BOOL getRemoteIDFromList(RF4CECDI_GenericRWData *cdiData, UAPI_RemoteID_t *rid)
{
    UINT8 uapiNIF = 0;
    BOOL bypass = 0;
    UINT16 mtu = 0x5d;
    BOOL availabilityStatus = FALSE;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Enter"));

    *rid = 0;
    availabilityStatus = isRemoteAvailable(cdiData, (int32_t*)rid);

    if(availabilityStatus == FALSE)
    {
        rf4ceDeviceInstance[*rid] = new Rf4ce_DeviceInstance(*rid, cdiData->address);
        UAPI_set_remote_attr(*rid, UAPI_NIF_ATTR_ID, (void *)&uapiNIF);
        UAPI_set_remote_attr(*rid, UAPI_NIF_ATTR_MTU, (void *)&mtu);
        UAPI_set_remote_attr(*rid, UAPI_NIF_ATTR_BYPASSQUEUE, (void *)&bypass);
        UAPI_set_remote_attr(*rid, UAPI_NIF_ATTR_SENDER, (void *)UAPICB_SendInterface);
        RF4CEAPP_PROC_DBG(( "New Remote added RID[%d]", *rid));
    }
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));

    return availabilityStatus;
}

static RF4CE_STATUS getUAPIDataPacket(RF4CECDI_GenericRWData *cdiData, UAPIDataPkt *msgData)
{
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    uint8_t *cdiPayload = NULL;
    uint32_t length = 0;
    uint32_t rid = 0;
    uint8_t profileID = 0;
    uint16_t vendorID = 0;
    BOOL isRemoteAvailable = FALSE;

#if defined (ENABLE_RF4CE_PACKET_LOG) || defined (ENABLE_UAPI_COMMUNICATION_LOGS)
    DumpRF4CECDIPacket(cdiData, "getUAPIDataPacket");
#endif /* ENABLE_RF4CE_PACKET_LOG || ENABLE_UAPI_COMMUNICATION_LOGS*/

    isRemoteAvailable = getRemoteIDFromList(cdiData, (UAPI_RemoteID_t*) &rid);

    RF4CEAPP_PROC_DBG(("getUAPIDataPacket isRemoteAvailable=%d rid=%d", isRemoteAvailable, rid));

    cdiPayload = (uint8_t *) cdiData->payload;

    /*Parse the length from the payload's 4th byte*/
    length = readUInt_LE(&cdiPayload[VENDOR_RX_DATA_LEN_OFFSET]);
    profileID = readUByte_LE(&cdiPayload[VENDOR_RX_PROFILE_ID_OFFSET]);
    vendorID = readUShort_LE(&cdiPayload[VENDOR_RX_VENDOR_ID_OFFSET]);

    rf4ceDeviceInstance[rid]->setProfileID(profileID);
    rf4ceDeviceInstance[rid]->setVendorID(vendorID);

    msgData->remoteId = rid;
    msgData->dataLength = length - sizeof(UAPIHdr_t);
    msgData->uapiHdr.UAPIOptions = cdiPayload[UAPI_HEADER_START_PACKET_OFFSET];
    msgData->uapiHdr.seqNum = cdiPayload[UAPI_HEADER_START_PACKET_OFFSET + UAPI_OPTION_SIZE];
    msgData->uapiHdr.appID = cdiPayload[UAPI_HEADER_START_PACKET_OFFSET + UAPI_OPTION_SIZE + UAPI_SEQ_NUM_SIZE];
    msgData->uapiHdr.opCode = cdiPayload[UAPI_HEADER_START_PACKET_OFFSET + UAPI_OPTION_SIZE + UAPI_SEQ_NUM_SIZE + UAPI_APP_ID_SIZE];
    msgData->data = (uint8_t *) malloc (msgData->dataLength * sizeof(uint8_t));

    RF4CEAPP_PROC_DBG(("Parsed Packet RID[%X] LEN[%X] Option[%X] Seq[%X] appID[%X] opCode[%X]",
                    msgData->remoteId, msgData->dataLength, msgData->uapiHdr.UAPIOptions, msgData->uapiHdr.seqNum,
                    msgData->uapiHdr.appID, msgData->uapiHdr.opCode));

    if(msgData->data != NULL)
    {
        memcpy(msgData->data, &cdiPayload[UAPI_DATA_START_PACKET_OFFSET], msgData->dataLength);
        status = RF4CEAPP_STATUS_SUCCESS;
    }
    /*TODO*/
    return status;
}

static inline void writeBuffer32(uint8_t *generic_payload, uint32_t value, uint32_t *offset)
{
    generic_payload[*offset] = (uint8_t)(value);
    generic_payload[*offset + 1] = (uint8_t)(value >> 8);
    generic_payload[*offset + 2] = (uint8_t)(value >> 16);
    generic_payload[*offset + 3] = (uint8_t)(value >> 24);

    *offset += 4;
}

static inline void writeBuffer16(uint8_t *generic_payload, uint16_t value, uint32_t *offset)
{
    generic_payload[*offset] = (uint8_t)(value );
    generic_payload[*offset + 1] = (uint8_t)(value >> 8);

    *offset += 2;
}

static inline void writeBuffer8(uint8_t *generic_payload, uint8_t value, uint32_t *offset)
{
    generic_payload[*offset] = (uint8_t) (value);

    *offset += 1;
}

static inline uint16_t readUShort_LE(uint8_t *ptr)
{
    uint16_t lshort = 0;

    lshort |= ptr[0];
    lshort |= ptr[1] << 8;

    return lshort;
}

static inline uint8_t readUByte_LE(uint8_t *ptr)
{
    uint8_t lchar = 0;

    lchar |= ptr[0];

    return lchar;
}

static inline uint32_t readUInt_LE(uint8_t* ptr)
{
    uint32_t lword = 0;

    lword |= ptr[0];
    lword |= ptr[1] << 8;
    lword |= ptr[2] << 16;
    lword |= ptr[3] << 24;

    return lword;
}


