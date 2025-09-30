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
*  Project Name            : RFRemoteApp
*  Task/Module Name        : SW Upgrade Service
*  File Name               : SWupgradeService_Adaptor.cpp
*  Author                  : apradiph
*  Originated              :
*  Description             : Adaptor  for Swupgrade service.
*
******************************************************************************/

#include <vector>
#include <string.h>
#include <iostream>

#include <cstdlib>

/* Intramodule includes */
#include "SWUpgradeService_Adaptor.hpp"
#include "rf4ce_device_instance.hpp"
#include "rf4ceapp_types.h"
#include "SWupgradeService.h"
#include "rf4ceapp_common.h"
#include "SWupgrade_common.h"
#include "SWUpgradeParams.hpp"
#include "SWUpgradeFileParams.hpp"
#include "SWUpgradeSession.hpp"
#include "rf4ceapp_if.h"
#include "rf4ce_event.h"
#include "rf4ceapp_utils.h"
#include "uapi.h"
#include "uapi_wrapper.h"
#include "uapi_common.h"


SWUpgradeServiceAdaptor* SWUpgradeServiceAdaptor::_adaptor_instance = NULL;
static SWUpgradeServiceAdaptor * f_SWUpgradeServiceAdaptor = NULL;

static SWUpgradeFileParams* f_SWUpgradeFileParams = NULL;
static SWUpgradeSession* f_SWUpgradeSession = NULL;


static DBus::BusDispatcher swDispatcher;
static const char *SWUPGRADE_DBUS_SERVER_NAME = "cisco.RF4CE.SWUpgrade";
static const char *SWUPGRADE_DBUS_SERVER_PATH = "/cisco/RF4CE/SWUpgrade";

static void Rf4ceAppAlarmCbk(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle);

BOOL SWUpgradeServiceAdaptor::checkSWUpdateRequired(Rf4ce_DeviceInstance* device, UAPI_OTAUpdateParams_t *params)
{
    INT8 currSwverStr[RF4CEAPP_MAX_SUPPORTED_SW_VERSION_LENGTH] = {0};
    UINT32 status = FALSE;
    UINT32 majorVersionNum = 0, minorVersionNum = 0, swReleaseNum = 0;
    UAPI_RemoteID_t remoteID = 0;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    remoteID = device->getRemoteID();
    device->getRemoteFirmwareVersion(remoteID,(INT8*)currSwverStr);
    sscanf(currSwverStr,RF4CE_VER_STR_FORMAT, &majorVersionNum, &minorVersionNum, &swReleaseNum);

    if(params->majorVersionNum > majorVersionNum)
    {
        status = TRUE;
    }
    else if(params->minorVersionNum > minorVersionNum)
    {
        status = TRUE;
    }
    else if(params->swReleaseNum > swReleaseNum)
    {
        status = TRUE;
    }

    RF4CEAPP_PROC_DBG(("major_ver[0x%X] minor_ver[0x%X] swrel_num[%d] rID[%d] status[%d]",
                                majorVersionNum, minorVersionNum, swReleaseNum, remoteID, status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return status;
}

SWUpgradeServiceAdaptor::SWUpgradeServiceAdaptor(DBus::Connection &connection,
    const std::string& serverpath):
    DBus::IntrospectableAdaptor(),
    DBus::ObjectAdaptor(connection, serverpath)
{
    RF4CEAPP_PROC_DBG(( "Adaptor Object Created.. "));
}

/******************************************************************************
 * Function: SWUpgradeServiceAdaptorInit
 ******************************************************************************/
/*!
 *
 * \brief      This API Initializes the SoftWare Upgrade Service Adaptor
 *             Instantiate the SWUpgradeServiceAdaptor class
 *             Requests the DBUS a name according to interface
 *             Pends on Dispatcher pipe
 *
 * \param[in]
 * \param[out] None
 *
 *
 * \return     RF4CE_STATUS  - Note : Doesnt return unless the dispatcher fails
 ******************************************************************************/
RF4CE_STATUS SWUpgradeServiceAdaptorInit(void)
{
    DBus::default_dispatcher = &swDispatcher;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;

    try
    {

        DBus::Connection bus = DBus::Connection::SessionBus();



        f_SWUpgradeServiceAdaptor = new SWUpgradeServiceAdaptor(bus, SWUPGRADE_DBUS_SERVER_PATH);

        if(f_SWUpgradeServiceAdaptor != NULL)
        {
            bus.request_name(SWUPGRADE_DBUS_SERVER_NAME);

            f_SWUpgradeServiceAdaptor->setSWUpgradeServiceAdaptorInstance(f_SWUpgradeServiceAdaptor);

            RF4CEAPP_PROC_DBG(("DBGSWUPGRD: SW Upgrade Dispatcher Entering in Loop"));

            status = RF4CEAPP_STATUS_SUCCESS;

            /* Wait for DBUS messages */
            swDispatcher.enter();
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

        RF4CEAPP_PROC_DBG(("Failed to get DBUS - session bus"));

        while(1)
            {
                /* TODO: Thread exit to be analysed and implemented */
                sleep(100);
            }
    }
    RF4CEAPP_PROC_DBG(("status = 0x%X", status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return status;
}

/***********************************************************************************************
 * Function: getDeviceSWVersion
 **********************************************************************************************/
/*!
 *
 * \brief      This API is to Get the device software version
 *
 * \param[in]   deviceId              -  Device Index
 * \param[in]   versionStringLenMax   -  Max length of the version string
                                         to be considred by the application providing this info

 * \param[out]  versionString         -  Version string
 * \param[out]  status                -  status of the API call
 *
 *
 * \return      None
 ***********************************************************************************************/
void SWUpgradeServiceAdaptor::getDeviceSWVersion(const std::vector< uint8_t >& deviceId, const uint32_t& versionStringLenMax, std::string& versionString, uint32_t& status)
{
    Rf4ce_DeviceInstance* deviceInstance = NULL;
    char ver[MAX_LEN_VERSIONSTRING] = {0};
    uint8_t deviceAddr[RF4CECDI_DEVICE_ADDRESS_LENGTH] = {0};
    uint32_t remoteID = INVALID_REMOTE_ID;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if(deviceId.empty())
    {
        RF4CEAPP_PROC_ERROR_DBG(("Device is empty!!!"));
        status = RF4CEAPP_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = RF4CEAPP_STATUS_FAILED;
        memcpy(deviceAddr, &deviceId[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);
        Rf4ce_FindRemoteIdFromDeviceId(deviceAddr,(uint32_t*)&remoteID);

        if(remoteID != INVALID_REMOTE_ID)
        {
            deviceInstance = Rf4ce_DeviceInstance::getRf4ceDeviceInstance(remoteID);

            if(NULL != deviceInstance)
            {
                deviceInstance->getRemoteFirmwareVersion(remoteID, (char*)(ver));
                if(strlen(ver) == 0)
                {
                    RF4CEAPP_PROC_ERROR_DBG(("Version Received is empty!!!"));
                    status = RF4CEAPP_STATUS_INTERNAL_ERROR;
                }
                else
                {
                    if(strlen(ver) > versionStringLenMax)
                    {
                        if(MAX_LEN_VERSIONSTRING >versionStringLenMax)
                             ver[versionStringLenMax - 1] = '\0';
                        else
                             ver[MAX_LEN_VERSIONSTRING - 1] = '\0';
                    }
                    versionString = std::string(ver);
                    status = RF4CEAPP_STATUS_SUCCESS;
                    RF4CEAPP_PROC_DBG(("Version[%s] versionStringLenMax[%d]", ver, versionStringLenMax));
                }
            }
        }
        else
        {
            RF4CEAPP_PROC_ERROR_DBG(("Device Not found!!!"));
            status = RF4CEAPP_STATUS_DEVICE_NOT_FOUND;
        }
    RF4CEAPP_PROC_DBG(("versionString %s status = 0x%X", versionString.c_str(), status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    }
}

/***********************************************************************************************
 * Function: SetSWUpgradeParams
 **********************************************************************************************/
/*!
 *
 * \brief      This API is to set the upgrade params of the device
 *
 * \param[in]   deviceId              -  Device Address
 * \param[in]   upgradeSrcType        -  type of the source for SW Upgrade  - refer enum SWUPGRADE_SOURCE_TYPE
 * \param[in]   upgradeSrc            -  Upgrade source parameter
 * \param[in]   upgradeMode           -  Forced or Normal - refer enum UPGRADEMODE


 * \param[out]  versionString         -  Version string
 * \param[out]  status                -  status of the API call
 *
 *
 * \return      None
 ***********************************************************************************************/
 uint32_t SWUpgradeServiceAdaptor::setSWUpgradeParams(const std::vector< uint8_t >& deviceId, const uint32_t& upgradeSrcType,
                                                        const std::vector< uint8_t >& upgradeSrc, const uint32_t& upgradeMode)
 {
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    SWUpgradeParams* upgradeParams = NULL;
    uint8_t deviceAddr[RF4CECDI_DEVICE_ADDRESS_LENGTH]={0};
    uint32_t remoteID = INVALID_REMOTE_ID;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));
    RF4CEAPP_PROC_DBG(("upgradeSrcType %d upgradeMode %d", upgradeSrcType, upgradeMode));
    if ((deviceId.empty())
            || (SWUPGRADE_SOURCE_TYPE_FILE != upgradeSrcType)
            || (upgradeSrc.size() == 0)
            || (upgradeMode > SWUPGRADE_MODE_NORMAL))
    {
        RF4CEAPP_PROC_ERROR_DBG(("Invalid Parameter!!!"));
        status = RF4CEAPP_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memcpy(deviceAddr, &deviceId[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);
        Rf4ce_FindRemoteIdFromDeviceId(deviceAddr,&remoteID);
        if(remoteID != INVALID_REMOTE_ID)
        {
            if(f_SWUpgradeSession != NULL)
            {
                if((f_SWUpgradeSession->upgradeStatusInfo.upgradeState == UPGRADE_STATE_STARTED)
                   || (f_SWUpgradeSession->upgradeStatusInfo.upgradeState == UPGRADE_STATE_IN_PROGRESS)
                   ||(f_SWUpgradeSession->upgradeStatusInfo.upgradeState == UPGRADE_STATE_CANCEL_REQUESTED))
                {
                    RF4CEAPP_PROC_ERROR_DBG(("Invalid State!!!"));
                    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
                    status =  RF4CEAPP_STATUS_FAILED;
                    return status;
                }
                delete f_SWUpgradeSession;
            }

            if(f_SWUpgradeFileParams != NULL)
            {
                delete f_SWUpgradeFileParams;
            }

            f_SWUpgradeFileParams = new SWUpgradeFileParams();  // ToDo: shld we set some default path ??
            f_SWUpgradeSession    = new SWUpgradeSession();

            if((f_SWUpgradeFileParams == NULL) || (f_SWUpgradeSession == NULL))
            {
                RF4CEAPP_PROC_ERROR_DBG(("Memory Allocation Failed!!!"));
                status = RF4CEAPP_STATUS_MEMORY_FAILED;
            }
            else
            {
                f_SWUpgradeSession->upgradeParams = f_SWUpgradeFileParams;
                upgradeParams = f_SWUpgradeSession->upgradeParams;
                status = upgradeParams->SetUpgradeParams(upgradeSrc);
                if(RF4CEAPP_STATUS_SUCCESS == status)
                {
                    f_SWUpgradeSession->remoteId = remoteID;
                    f_SWUpgradeSession->upgradeMode = upgradeMode;
                    f_SWUpgradeSession->deviceId = deviceId;
                    f_SWUpgradeSession->upgradeStatusInfo.upgradeState = UPGRADE_STATE_CONFIGURED;
                    RF4CEAPP_PROC_DBG(("Set Param Success"));
                    status = RF4CEAPP_STATUS_SUCCESS;
                }
                else
                {
                    RF4CEAPP_PROC_ERROR_DBG(("Source Error!!!"));
                    status = RF4CEAPP_STATUS_SOURCE_ERROR;
                }
            }
        }
        else
        {
            RF4CEAPP_PROC_ERROR_DBG(("Device Not found!!!"));
            status = RF4CEAPP_STATUS_DEVICE_NOT_FOUND;
        }
        RF4CEAPP_PROC_DBG(("status %d ",status));
        RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    }
    return status;
 }
/***********************************************************************************************
 * Function: UpgradeDeviceSW
 **********************************************************************************************/
/*!
 *
 * \brief       This API initiates the Upgradation of the device software
 *
 * \param[in]   deviceId - Device Index
 *
 * \return      status
 ***********************************************************************************************/
 uint32_t SWUpgradeServiceAdaptor::upgradeDeviceSW(const std::vector< uint8_t >& deviceId)
 {
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    char * upgradeFilePath = NULL;
    UAPI_RemoteID_t remoteID = INVALID_REMOTE_ID;
    SWUpgradeParams* upgradeParams = NULL;
    uapi_status_t uapi_stat = UAPI_SUCCESS;
    uint32_t upgradeMode = SWUPGRADE_MODE_FORCED;
    uint8_t deviceAddr[RF4CECDI_DEVICE_ADDRESS_LENGTH] = {0};
    uint32_t alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
    UAPI_OTAUpdateParams_t pInfo;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));
    if(deviceId.empty())
    {
        RF4CEAPP_PROC_ERROR_DBG(("Device is empty!!!"));
        status = RF4CEAPP_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memcpy(deviceAddr, &deviceId[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);
        Rf4ce_FindRemoteIdFromDeviceId(deviceAddr,(uint32_t*)&remoteID);

        if(remoteID != INVALID_REMOTE_ID)
        {
            if(f_SWUpgradeSession != NULL)
            {
                if((f_SWUpgradeSession->upgradeParams != NULL) && (SWUPGRADE_SOURCE_TYPE_FILE == f_SWUpgradeSession->upgradeParams->sourceType))
                {
                    if(f_SWUpgradeSession->upgradeStatusInfo.upgradeState != UPGRADE_STATE_CONFIGURED)
                    {
                        status =  RF4CEAPP_STATUS_FAILED;
                    }
                    else
                    {
                        upgradeParams = f_SWUpgradeSession->upgradeParams;
                        upgradeFilePath = (char*)upgradeParams->GetUpgradeParams();
                        if(upgradeFilePath != NULL)
                        {
                            upgradeMode = f_SWUpgradeSession->upgradeMode;

                            UAPI_UpgradeCancel(remoteID);
                            UAPI_ota_RemoveAllFiles();
                            UAPIRF4CE_SendFreqAgilityPacket(remoteID, FREQUENCY_AGILITY_DISABLE);

                            UAPI_ota_GetFileInfo((INT8*)upgradeFilePath, &pInfo);

                            f_SWUpgradeSession->upgradeParams->targetVersion.majorVersionNum = pInfo.majorVersionNum;
                            f_SWUpgradeSession->upgradeParams->targetVersion.minorVersionNum = pInfo.minorVersionNum;
                            f_SWUpgradeSession->upgradeParams->targetVersion.swReleaseNum = pInfo.swReleaseNum;

#ifdef ENABLE_UPGRADE_NON_CRC_FILE
                            uapi_stat = UAPI_UpgradeRemote (remoteID, &pInfo, TRUE);
#else
                            uapi_stat = UAPI_ota_SendUpdateImage(remoteID, upgradeFilePath, TRUE);
#endif /* ENABLE_UPGRADE_NON_CRC_FILE */

                            if(uapi_stat == UAPI_SUCCESS)
                            {
                                status = RF4CEAPP_STATUS_SUCCESS;
                                f_SWUpgradeSession->upgradeStatusInfo.upgradeState = UPGRADE_STATE_STARTED;
                            }
                            else
                            {
                                UAPIRF4CE_SendFreqAgilityPacket(remoteID, FREQUENCY_AGILITY_ENABLE);
                                if (uapi_stat == UAPI_FILE_CRC_ERROR)
                                {
                                    status =  RF4CEAPP_STATUS_SOURCE_ERROR;
                                    RF4CEAPP_PROC_ERROR_DBG(("Source File Corrupted[%d]", uapi_stat));
                                }
                                else
                                {
                                    STATUSINFO upgradeStatusInfo;

                                    upgradeStatusInfo.upgradeState = UPGRADE_STATE_COMPLETED;
                                    upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_FAILED;
                                    upgradeStatusInfo.upgradePercent = 0;
                                    memset(upgradeStatusInfo.version, 0, SW_UPGRADE_VERSION_MAX_LEN);
                                    upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INTERNAL;
                                    upgradeStatusInfo.upgradeErrorInfo.errorId = uapi_stat;
                                    UpdateStatusInfoInSession(remoteID, &upgradeStatusInfo);

                                    status = RF4CEAPP_STATUS_INTERNAL_ERROR;
                                }

                                RF4CEAPP_PROC_ERROR_DBG(("status of UAPI_ota_SendUpdateImage %x",uapi_stat));
                            }
                        }
                        else
                        {
                            status = RF4CEAPP_STATUS_UPGRADE_PARAMS_NOT_SET;
                            RF4CEAPP_PROC_ERROR_DBG(("Upgrade params invalid"));
                        }
                    }
                }
                else
                {
                    status =  RF4CEAPP_STATUS_SOURCE_ERROR;
                    RF4CEAPP_PROC_ERROR_DBG(("Failed to find upgrade parameters "));
                }
            }
            else
            {
                status =  RF4CEAPP_STATUS_FAILED;
                RF4CEAPP_PROC_ERROR_DBG(("Failed to find valid upgrade session"));
            }
        }
        else
        {
            status =  RF4CEAPP_STATUS_DEVICE_NOT_FOUND;
            RF4CEAPP_PROC_ERROR_DBG(("Failed to find device instance matching to the input device ID"));
        }

        if(status == RF4CEAPP_STATUS_SUCCESS)
        {
            /* Setting a timer of 5 secs for UAPI callback */
            alarm_handle = Rf4ceAppSetTimer(RF4CEAPP_TIMER_DELAY, remoteID, Rf4ceAppAlarmCbk);
            if(alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
            {
                /* Update the alarm handle in session */
                SetSessionAlarmHandleByRemoteId(remoteID, alarm_handle);
            }
        }
        else if (RF4CEAPP_STATUS_INTERNAL_ERROR == status)
        {
            status = RF4CEAPP_STATUS_SUCCESS;
            RF4CEAPP_PROC_ERROR_DBG(("Failed But still sending as success, so EPG will show the proper UAPI errorCode"));
        }
    }

    RF4CEAPP_PROC_DBG(("status of upgrade trigger %x ",status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return (uint32_t)status;
}
/***********************************************************************************************
  * Function: Rf4ceAppAlarmCbk
  ***********************************************************************************************/
 /*!
  *
  * \brief       Callback for sw upgrade timer
  *
  * \param[in]   handle- alarm handle
  * \param[in]   user_data_handle- user data (remote id)
  * \param[out]  None
  *
  * \return      None
  ***********************************************************************************************/
static void Rf4ceAppAlarmCbk(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle)
{
    RF4CEAPP_PROC_DBG(("Rf4ceAppAlarmCbk: handle %x usrdata %d", handle, user_data_handle));
    Rf4ceappPostEvent((void*)&user_data_handle, EV_RF4CE_SWUPGRADE_TIMER_EXPIRED, sizeof(user_data_handle));
}

/***********************************************************************************************
  * Function: HandleSwupgradeTimerExpiry
  ***********************************************************************************************/
 /*!
  *
  * \brief       Interface to handle swupgrade expiry
  *
  * \param[in]   data- payload (remote id)
  * \param[out]  None
  *
  * \return      None
***********************************************************************************************/
void HandleSwupgradeTimerExpiry(void *data)
{
    uint32_t *remote_id = (uint32_t *)(data);
    STATUSINFO upgradeStatusInfo;

    RF4CEAPP_PROC_DBG(("HandleSwupgradeTimerExpiry: remote id %d", *remote_id));

    upgradeStatusInfo.upgradeState = UPGRADE_STATE_COMPLETED;
    upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_FAILED;
    upgradeStatusInfo.upgradePercent = 0;
    memset(upgradeStatusInfo.version, 0, SW_UPGRADE_VERSION_MAX_LEN);
    upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_TIMEOUT;
    upgradeStatusInfo.upgradeErrorInfo.errorId = RF4CEAPP_ERRID_TIMEOUT_MASK << BITS_IN_BYTE | UPGRADE_ERROR_REASON_TIMEOUT;
    /* Flush the msg which was put in the queue before timer started */
    UAPI_flushMsgQ(*remote_id);
    UAPIRF4CE_SendFreqAgilityPacket(*remote_id, FREQUENCY_AGILITY_ENABLE);
    /* Update the session as completed with timeout error reason */
    UpdateStatusInfoInSession(*remote_id, &upgradeStatusInfo);
    /* Reset the alarm handle in session */
    SetSessionAlarmHandleByRemoteId(*remote_id, RF4CEAPP_ALARM_HANDLE_ILLEGAL);
}

/***********************************************************************************************
* Function: GetDeviceSWUpgradeStatus
***********************************************************************************************/
/*!
*
* \brief      This API gets the upgrade status of the swdownload
*
*
* \param[out]  adaptor_instance -  Pointer to the SWUpgradeServiceAdaptor class
*
*
* \return      None
***********************************************************************************************/
void SWUpgradeServiceAdaptor:: getDeviceSWUpgradeStatus(const std::vector< uint8_t >& deviceId,
                            ::DBus::Struct< uint32_t, uint32_t, uint32_t, std::string, ::DBus::Struct< uint32_t, uint32_t, std::string > >& upgradestatus,
                            uint32_t& status)
{
    UAPI_RemoteID_t remoteID = INVALID_REMOTE_ID;
    uint8_t deviceAddr[RF4CECDI_DEVICE_ADDRESS_LENGTH] = {0};
    std::string str_ver("");
    ::DBus::Struct< uint32_t, uint32_t, std::string > errorStatus;
    std::string version_err_str("");

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));
    if(deviceId.empty())
    {
        RF4CEAPP_PROC_ERROR_DBG(("Device is Empty!!!"));
        status = RF4CEAPP_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memcpy(deviceAddr, &deviceId[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);
        Rf4ce_FindRemoteIdFromDeviceId(deviceAddr, (uint32_t*)&remoteID);

        if(remoteID != INVALID_REMOTE_ID)
        {
            if(f_SWUpgradeSession != NULL)
            {
                str_ver += (char *)f_SWUpgradeSession->upgradeStatusInfo.version;
                upgradestatus._1 = f_SWUpgradeSession->upgradeStatusInfo.upgradeState;
                upgradestatus._2 = f_SWUpgradeSession->upgradeStatusInfo.upgradeStatus;
                upgradestatus._3 = f_SWUpgradeSession->upgradeStatusInfo.upgradePercent;
                upgradestatus._4 = str_ver ;
                errorStatus._1 = f_SWUpgradeSession->upgradeStatusInfo.upgradeErrorInfo.errReason;
                errorStatus._2 = f_SWUpgradeSession->upgradeStatusInfo.upgradeErrorInfo.errorId;
                errorStatus._3 = version_err_str;
                upgradestatus._5 = errorStatus;
                status =  RF4CEAPP_STATUS_SUCCESS;
            }
            else
            {
                RF4CEAPP_PROC_ERROR_DBG(("Session not created!!!"));
                status =  RF4CEAPP_STATUS_FAILED;
            }
        }
        else
        {
            RF4CEAPP_PROC_ERROR_DBG(("Device not found!!!"));
            status =  RF4CEAPP_STATUS_DEVICE_NOT_FOUND;
        }
        RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    }
    RF4CEAPP_PROC_DBG(("State[%d] Status[%d] Percent[%d] Version[%s] Error[%d %d %s] status[0x%X]",
                        upgradestatus._1,
                        upgradestatus._2,
                        upgradestatus._3,
                        upgradestatus._4.c_str(),
                        upgradestatus._5._1,
                        upgradestatus._5._2,
                        upgradestatus._5._3.c_str(),
                        status));
}

/***********************************************************************************************
 * Function: setSWUpgradeServiceAdaptorInstance
 ***********************************************************************************************/
/*!
 *
 * \brief      This API sets the Instance of the SWUpgradeServiceAdaptor class
 *
 *
 * \param[out]  adaptor_instance -  Pointer to the SWUpgradeServiceAdaptor class
 *
 *
 * \return      None
 ***********************************************************************************************/
void SWUpgradeServiceAdaptor::setSWUpgradeServiceAdaptorInstance(SWUpgradeServiceAdaptor* adaptor_instance)
{
    RF4CEAPP_PROC_DBG(("Adaptor setDBusServerInstance.. "));
    _adaptor_instance = adaptor_instance;
}

/***********************************************************************************************
 * Function: getSWUpgradeServiceAdaptorInstance
 ***********************************************************************************************/
/*!
 *
 * \brief      This API gets the Instance of the SWUpgradeServiceAdaptor class
 *
 *
 * \param[out] None
 *
 *
 * \return     Pointer to the SWUpgradeServiceAdaptor class
 ******************************************************************************/
SWUpgradeServiceAdaptor* SWUpgradeServiceAdaptor::getSWUpgradeServiceAdaptorInstance()
{
    return _adaptor_instance;
}

/***********************************************************************************************
 * Function: checkDeviceSWUpgradeRequired
 ***********************************************************************************************/
/*!
 *
 * \brief      This API checks whether Software upgrade is required or not
 *
 *
 * \return     status -  returns  0 - if software upgrade is not required
 *                                1 - if software upgrade is required
 *
 * Note : if UpgradeMode is force return 1
 * \return      None
 ***********************************************************************************************/

void SWUpgradeServiceAdaptor::checkDeviceSWUpgradeRequired(const std::vector< uint8_t >& deviceId, const uint32_t& upgradeSrcType, const std::vector< uint8_t >& upgradeSrc, const uint32_t& upgradeMode, ::DBus::Struct< uint32_t, uint32_t, std::string >& statusInfo, uint32_t& status)
{
    UINT8 absfilepath[RF4CEAPP_MAX_LENGTH_OTA_FILE_NAME] = {0}, filepath[RF4CEAPP_MAX_LENGTH_OTA_FILE_NAME] = {0};
    uint8_t deviceAddr[RF4CECDI_DEVICE_ADDRESS_LENGTH] = {0};
    UAPI_RemoteID_t remoteID = 0;
    Rf4ce_DeviceInstance *rf4ceDevice = NULL;
    char swVersionInFile[RF4CEAPP_MAX_SUPPORTED_SW_VERSION_LENGTH] = {0};
    char verStr[MAX_LEN_VERSIONSTRING] = {0};
    BOOL checkStatus = FALSE;
    RF4CEAPP_STATUS ret_status = RF4CEAPP_STATUS_FAILED;
    UAPI_OTAUpdateParams_t pInfo = {0};

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if( (deviceId.empty())|| (upgradeSrcType > SWUPGRADE_SOURCE_TYPE_BUFFER)
                || (upgradeSrc.empty()) || (upgradeMode > SWUPGRADE_MODE_NORMAL))
    {
        RF4CEAPP_PROC_ERROR_DBG(("Invalid Parameter!!!"));
        status = RF4CEAPP_STATUS_INVALID_PARAMETER;
    }
    else
    {
        statusInfo._1 = SW_UPGRADE_STATUS_ERROR;
        statusInfo._2 = SW_UPGRADE_ERROR_REASON_DEVICE_NOT_FOUND;
        statusInfo._3 = std::string(swVersionInFile);
        status = RF4CEAPP_STATUS_SUCCESS;

        memcpy(deviceAddr, &deviceId[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);

        Rf4ce_FindRemoteIdFromDeviceId(deviceAddr, (uint32_t*)&remoteID);
        RF4CEAPP_PROC_DBG(("upgradeSrcType[%d] upgradeSrc[%s] upgradeMode[%d] remoteID[%d]",
                                upgradeSrcType, absfilepath, upgradeMode, remoteID));

        if(remoteID != INVALID_REMOTE_ID)
        {
            rf4ceDevice = Rf4ce_DeviceInstance::getRf4ceDeviceInstance(remoteID);

            if(rf4ceDevice != NULL)
            {
                rf4ceDevice->getRemoteFirmwareVersion(remoteID, (char *)verStr);

                if((strlen(verStr) > 0) && (SWUPGRADE_SOURCE_TYPE_FILE == upgradeSrcType)
                    && ((upgradeSrc.size() > 0) && (upgradeSrc.size() <= RF4CEAPP_MAX_LENGTH_OTA_FILE_NAME)))
                {
                    std::copy(upgradeSrc.begin(), upgradeSrc.end(), absfilepath);
                    memcpy(filepath, absfilepath, RF4CEAPP_MAX_LENGTH_OTA_FILE_NAME);

                    ret_status = RF4CEAPPUtil_GetOtaFilename((INT8 *)absfilepath, (INT8 *)filepath);

                    if((ret_status == RF4CEAPP_STATUS_SUCCESS) && (UAPI_SUCCESS == UAPI_ota_GetFileInfo((INT8*)filepath, &pInfo)))
                    {
                        /*Since File version is sent in HEX format, we are converting it to decimal*/
                        sprintf(swVersionInFile, RF4CE_VER_STR_FORMAT_HEX, pInfo.majorVersionNum, pInfo.minorVersionNum, pInfo.swReleaseNum);
                        sscanf(swVersionInFile, RF4CE_VER_STR_FORMAT, &pInfo.majorVersionNum, &pInfo.minorVersionNum, &pInfo.swReleaseNum);
                        /*If the type is FORCE, we have to trigger the software upgrade irrespective of version*/
                        statusInfo._1 = SW_UPGRADE_STATUS_REQUIRED;
                        statusInfo._2 = SW_UPGRADE_ERROR_REASON_NONE;
                        sprintf(swVersionInFile, RF4CE_VER_STR_FORMAT, pInfo.majorVersionNum, pInfo.minorVersionNum, pInfo.swReleaseNum);
                        statusInfo._3 = std::string(swVersionInFile);

                        if(SWUPGRADE_MODE_FORCED != upgradeMode)
                        {
                            checkStatus = checkSWUpdateRequired(rf4ceDevice, &pInfo);

                            if(checkStatus != TRUE)
                            {
                                statusInfo._1 = SW_UPGRADE_STATUS_NOT_REQUIRED;
                            }
                        }
                    }
                    else
                    {
                        RF4CEAPP_PROC_ERROR_DBG(("Invalid Source"));
                        statusInfo._2 = SW_UPGRADE_ERROR_REASON_INVALID_SOURCE;
                    }
                }
                else
                {
                    RF4CEAPP_PROC_ERROR_DBG(("SW version not received from remote"));
                    statusInfo._2 = SW_UPGRADE_ERROR_REASON_DEV_SW_VERSION_UNAVAILABLE;
                }
            }
        }
        RF4CEAPP_PROC_DBG(("statusInfo._1[%d] statusInfo._2[%d] statusInfo._3[%s] swVersionInFile[%s] checkStatus[%d]",
                                statusInfo._1, statusInfo._2, statusInfo._3.c_str(), swVersionInFile, checkStatus));
    }
    RF4CEAPP_PROC_DBG(("status[0x%x]", status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}

/***********************************************************************************************
 * Function: setSWupgradeCancel
 **********************************************************************************************/
/*!
 *
 * \brief       This API icancel the Upgradation of the device software
 *
 * \param[in]   deviceId - Device Index
 *
 * \return      status
 ***********************************************************************************************/
uint32_t SWUpgradeServiceAdaptor::setSWupgradeCancel(const std::vector< uint8_t >& deviceId)
{
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    UAPI_RemoteID_t remoteID = INVALID_REMOTE_ID;
    uapi_status_t uapi_stat = UAPI_SUCCESS;
    uint8_t deviceAddr[RF4CECDI_DEVICE_ADDRESS_LENGTH] = {0};
    uint32_t alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if (deviceId.empty())
    {
        RF4CEAPP_PROC_ERROR_DBG(("Device is empty!!!"));
        status = RF4CEAPP_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memcpy(deviceAddr, &deviceId[0], RF4CECDI_DEVICE_ADDRESS_LENGTH);
        Rf4ce_FindRemoteIdFromDeviceId(deviceAddr, (uint32_t*)&remoteID);

        if (remoteID != INVALID_REMOTE_ID)
        {
            if (f_SWUpgradeSession != NULL)
            {
                RF4CEAPP_PROC_DBG(("upgradeState[%d] to cancel", f_SWUpgradeSession->upgradeStatusInfo.upgradeState));

                if ((f_SWUpgradeSession->upgradeStatusInfo.upgradeState == UPGRADE_STATE_STARTED)
                        || (f_SWUpgradeSession->upgradeStatusInfo.upgradeState == UPGRADE_STATE_IN_PROGRESS))
                {
                    alarm_handle = GetSessionAlarmHandleByRemoteId(f_SWUpgradeSession->remoteId);
                    if(alarm_handle != RF4CEAPP_ALARM_HANDLE_ILLEGAL)
                    {
                        /* Cancel the timer on receiving first UAPI callback */
                        Rf4ceAppCancelTimer(alarm_handle);
                        /* Reset the alarm handle in session */
                        SetSessionAlarmHandleByRemoteId(f_SWUpgradeSession->remoteId, RF4CEAPP_ALARM_HANDLE_ILLEGAL);
                    }

                    UAPI_flushMsgQ(remoteID);
                    UAPIRF4CE_SendFreqAgilityPacket(remoteID, FREQUENCY_AGILITY_ENABLE);
                    uapi_stat = UAPI_UpgradeCancel(remoteID);
                    RF4CEAPP_PROC_DBG(("uapi_stat[%d] remoteID[%d]", uapi_stat, remoteID));
                    if (uapi_stat == UAPI_SUCCESS)
                    {
                        f_SWUpgradeSession->upgradeStatusInfo.upgradeState = UPGRADE_STATE_CANCEL_REQUESTED;
                        RF4CEAPP_PROC_DBG(("Update Cancelled State[%d]", f_SWUpgradeSession->upgradeStatusInfo.upgradeState));
                        status = RF4CEAPP_STATUS_SUCCESS;
                    }
                    else
                    {
                       status = RF4CEAPP_STATUS_INTERNAL_ERROR;
                       RF4CEAPP_PROC_ERROR_DBG(("Failed to upgrade cancel"));
                    }
                }
                else
                {
                    status =  RF4CEAPP_STATUS_SUCCESS;
                    RF4CEAPP_PROC_ERROR_DBG(("Upgrade source not started or completed"));
                }
            }
            else
            {
                status =  RF4CEAPP_STATUS_FAILED;
                RF4CEAPP_PROC_ERROR_DBG(("Failed to find valid upgrade session"));
            }
        }
        else
        {
            status =  RF4CEAPP_STATUS_DEVICE_NOT_FOUND;
            RF4CEAPP_PROC_ERROR_DBG(("Failed to find device instance matching to the input device ID"));
        }
    }
    RF4CEAPP_PROC_DBG(("status of upgrade cancel %x ", status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return (uint32_t)status;
}

