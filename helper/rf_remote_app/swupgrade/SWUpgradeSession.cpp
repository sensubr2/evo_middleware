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
*  Task/Module Name    :  RF4CE/SWUpgrade
*  File Name           :  SWUpgradeSession.cpp
*  Author              :
*
*  Description         :  Manages the session for SWUpgrade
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
#include <string>
#include <vector>

/*Module includes */
#include "rf4ceapp_common.h"
#include "SWUpgradeParams.hpp"
#include "SWUpgradeSession.hpp"
#include "rf4ceapp_utils.h"

#include "uapi.h"
#include "uapi_wrapper.h"
static SWUpgradeSession* sessInstance = NULL;

SWUpgradeSession::SWUpgradeSession()
{
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    this->upgradeStatusInfo.upgradeState = UPGRADE_STATE_NONE;
    this->upgradeStatusInfo.upgradeStatus = UPGRADE_STATUS_INVALID;
    this->upgradeStatusInfo.upgradePercent = 0;
    memset(upgradeStatusInfo.version, 0, SW_UPGRADE_VERSION_MAX_LEN);
    this->upgradeStatusInfo.upgradeErrorInfo.errReason = UPGRADE_ERROR_REASON_INVALID;
    this->upgradeStatusInfo.upgradeErrorInfo.errorId = 0;
    this->alarmHandle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
    sessInstance = this;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));

}

/***********************************************************************************************
 * Function: GetSessionFromRemoteId
 **********************************************************************************************/
/*!
 *
 * \brief       This API retrieves the session pointer from remoteId
 *
 * \param[in]   remoteId - remote index

 * \return      Pointer to SWUpgradeSession
 ***********************************************************************************************/
SWUpgradeSession * GetSessionFromRemoteId(uint32_t remoteID)
{
    SWUpgradeSession * sessionPtr = NULL;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry !!"));

    if(remoteID != INVALID_REMOTE_ID)
    {
        if(sessInstance->remoteId == remoteID)
        {
            sessionPtr =  sessInstance;
        }
    }

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit !! "));
    return sessionPtr;
}

/***********************************************************************************************
 * Function: GetRequestedDownloadVersion
 **********************************************************************************************/
/*!
 *
 * \brief       This API provides the targeted SW version from the device info
 *
 * \param[in]   remoteId - remote index

 * \return      SW_VERSION - targeted SW version in bytes
 ***********************************************************************************************/
SW_VERSION GetRequestedDownloadVersion(uint32_t remoteID)
{
    SWUpgradeSession* sessionPtr = NULL;
    static SW_VERSION version = {0};
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry !!"));

    sessionPtr = GetSessionFromRemoteId(remoteID);
    if((sessionPtr != NULL) && (sessionPtr->upgradeParams != NULL))
    {
        version = sessionPtr->upgradeParams->targetVersion;
        status  = RF4CEAPP_STATUS_SUCCESS;
    }
    else
    {
        status = RF4CEAPP_STATUS_FAILED;
        RF4CEAPP_PROC_DBG(("VALID Upgrade SESSION NOT FOUND status %d ",status));
    }

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit !! "));

    return version;
}

/***********************************************************************************************
 * Function: UpdateStatusInfoInSession
 **********************************************************************************************/
/*!
 *
 * \brief       This API updates the upgrade status of the session
 *
 * \param[in]   remoteId - remote index
 * \param[in]   Pointer to upgradeStatusInfo : refer STATUSINFO

 * \return      None
 ***********************************************************************************************/
void UpdateStatusInfoInSession(uint8_t remoteId, STATUSINFO *upgradeStatusInfo)
{
    SWUpgradeSession* sessionPtr = NULL;
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry !!"));

    sessionPtr = GetSessionFromRemoteId(remoteId);
    if((sessionPtr != NULL) && (upgradeStatusInfo != NULL))
    {
        sessionPtr->upgradeStatusInfo.upgradeState = upgradeStatusInfo->upgradeState;
        sessionPtr->upgradeStatusInfo.upgradeStatus = upgradeStatusInfo->upgradeStatus;
        sessionPtr->upgradeStatusInfo.upgradePercent = upgradeStatusInfo->upgradePercent;
        sessionPtr->upgradeStatusInfo.upgradeErrorInfo.errReason = upgradeStatusInfo->upgradeErrorInfo.errReason;
        sessionPtr->upgradeStatusInfo.upgradeErrorInfo.errorId = upgradeStatusInfo->upgradeErrorInfo.errorId;
        strncpy((char *)sessionPtr->upgradeStatusInfo.version, (char *)upgradeStatusInfo->version, SW_UPGRADE_VERSION_MAX_LEN);
        sessionPtr->upgradeStatusInfo.version[SW_UPGRADE_VERSION_MAX_LEN-1] = '\0';
        status = RF4CEAPP_STATUS_SUCCESS;
    }
    else
    {
         status = RF4CEAPP_STATUS_FAILED;
         RF4CEAPP_PROC_DBG(("VALID Upgrade SESSION NOT FOUND status %d ",status));
    }

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit !! "));
}

 /***********************************************************************************************
  * Function: GetStatusInfoFromSession
  **********************************************************************************************/
 /*!
  *
  * \brief       This API gets the current status of the session
  *
  * \param[in]   remoteId - remote index
  * \param[out]  Pointer to upgradeStatusInfo : refer STATUSINFO
 
  * \return      None
  ***********************************************************************************************/
void GetStatusInfoFromSession(uint8_t remoteId, STATUSINFO *upgradeStatusInfo)
{
    SWUpgradeSession* sessionPtr = NULL;
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry !!"));

    sessionPtr = GetSessionFromRemoteId(remoteId);
    if((sessionPtr != NULL) && (upgradeStatusInfo != NULL))
    {
        upgradeStatusInfo->upgradeState = sessionPtr->upgradeStatusInfo.upgradeState;
        upgradeStatusInfo->upgradeStatus = sessionPtr->upgradeStatusInfo.upgradeStatus;
        upgradeStatusInfo->upgradePercent = sessionPtr->upgradeStatusInfo.upgradePercent;
        upgradeStatusInfo->upgradeErrorInfo.errReason = sessionPtr->upgradeStatusInfo.upgradeErrorInfo.errReason;
        upgradeStatusInfo->upgradeErrorInfo.errorId = sessionPtr->upgradeStatusInfo.upgradeErrorInfo.errorId;
        strncpy((char *)upgradeStatusInfo->version, (char *)sessionPtr->upgradeStatusInfo.version, SW_UPGRADE_VERSION_MAX_LEN);
        upgradeStatusInfo->version[SW_UPGRADE_VERSION_MAX_LEN-1] = '\0';
        status = RF4CEAPP_STATUS_SUCCESS;
    }
    else
    {
        status = RF4CEAPP_STATUS_FAILED;
        RF4CEAPP_PROC_DBG(("VALID Upgrade SESSION NOT FOUND status %d ",status));
    }

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit !! "));
}

 void SWUpgradeSession::SetSessionInstance(SWUpgradeSession *sessInst)
{
    sessInstance = sessInst;
}

 SWUpgradeSession* SWUpgradeSession::GetSessionInstance()
{
    return sessInstance;
}

/***********************************************************************************************
* Function: GetSessionAlarmHandleByRemoteId
**********************************************************************************************/
/*!
*
* \brief       This API gets the alarm handle from session
*
* \param[in]   remoteId - remote index

* \return      alarm handle on success
*              RF4CEAPP_ALARM_HANDLE_ILLEGAL on failure
***********************************************************************************************/
uint32_t GetSessionAlarmHandleByRemoteId(uint32_t remote_id)
{
    SWUpgradeSession* sessionPtr = NULL;
    uint32_t alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry !!"));

    sessionPtr = GetSessionFromRemoteId(remote_id);
    if(sessionPtr != NULL)
    {
        alarm_handle = sessionPtr->alarmHandle;
        status  = RF4CEAPP_STATUS_SUCCESS;
        RF4CEAPP_PROC_DBG(("remote id: %d alarm handle: %x\n", remote_id, alarm_handle));
    }
    else
    {
        status = RF4CEAPP_STATUS_FAILED;
        RF4CEAPP_PROC_DBG(("VALID SESSION NOT FOUND status %d ",status));
    }
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit !! "));
    return alarm_handle;
}

/***********************************************************************************************
* Function: SetSessionAlarmHandleByRemoteId
**********************************************************************************************/
/*!
*
* \brief       This API sets the alarm handle in session
*
* \param[in]   remoteId - remote index
* \param[in]   alarm_handle - alarm handle
* \return      None
***********************************************************************************************/
void SetSessionAlarmHandleByRemoteId(uint32_t remote_id, uint32_t alarm_handle)
{
    SWUpgradeSession* sessionPtr = NULL;
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry !!"));

    sessionPtr = GetSessionFromRemoteId(remote_id);
    if(sessionPtr != NULL)
    {
        sessionPtr->alarmHandle = alarm_handle;
        status = RF4CEAPP_STATUS_SUCCESS;
        RF4CEAPP_PROC_DBG(("remote id %d alarm handle %x\n", remote_id, alarm_handle));
    }
    else
    {
        status = RF4CEAPP_STATUS_FAILED;
        RF4CEAPP_PROC_DBG(("VALID SESSION NOT FOUND status %d ",status));
    }
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit !! "));
}

