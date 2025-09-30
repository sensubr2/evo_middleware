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
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE/SWUpgrde
*  File Name           :  SWUpgradeSession.hpp
*  Author              :  apradiph
*
*  Description         :  Declarations required for Session management
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/


#ifndef __SWUPGRADE_SESSION__
#define __SWUPGRADE_SESSION__

#include "SWupgrade_common.h"
#include "SWUpgradeParams.hpp"

#define SW_UPGRADE_VERSION_MAX_LEN              (30)
#define SW_UPGRADE_ERROR_DESCRIPTION_MAX_LEN    (100)

typedef enum _UPGRADE_STATE_
{
    UPGRADE_STATE_NONE,                  //  0x01
    UPGRADE_STATE_CONFIGURED,            //  0x01
    UPGRADE_STATE_STARTED,               //  0x02
    UPGRADE_STATE_IN_PROGRESS,           //  0x03
    UPGRADE_STATE_CANCEL_REQUESTED,      //  0x04
    UPGRADE_STATE_COMPLETED              //  0x05
} UPGRADE_STATE;


typedef enum _UPGRADE_STATUS_
{
    UPGRADE_STATUS_INVALID,               //  0x00
    UPGRADE_STATUS_SUCESS,                //  0x01
    UPGRADE_STATUS_FAILED,                //  0x02
    UPGRADE_STATUS_CANCELLED              //  0x03
} UPGRADE_STATUS;

/* SW upgrade error reason */
typedef enum _UPGRADE_ERROR_REASON_
{
    UPGRADE_ERROR_REASON_INVALID,
    UPGRADE_ERROR_REASON_TIMEOUT,    /* timeout */
    UPGRADE_ERROR_REASON_INTERNAL    /* internal failure */
} UPGRADE_ERROR_REASON;

typedef struct _UPGRADE_ERROR_INFO_
{
    UPGRADE_ERROR_REASON errReason;                           /* error reason */
    uint32_t errorId;                                                 /* For future use*/
    uint8_t errorDescription[SW_UPGRADE_ERROR_DESCRIPTION_MAX_LEN];  /* For future use*/
} UPGRADE_ERROR_INFO;

typedef struct
{
    UPGRADE_STATE  upgradeState;
    UPGRADE_STATUS upgradeStatus;
    uint16_t       upgradePercent;
    int8_t         version[SW_UPGRADE_VERSION_MAX_LEN];
    UPGRADE_ERROR_INFO upgradeErrorInfo;
} STATUSINFO;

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
SW_VERSION GetRequestedDownloadVersion(uint32_t remoteID);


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
void UpdateStatusInfoInSession(uint8_t remoteId, STATUSINFO *upgradeStatusInfo);
/***********************************************************************************************
 * Function: GetStatusInfoFromSession
 **********************************************************************************************/
/*!
 *
 * \brief       This API gets the upgrade status of the session
 *
 * \param[in]   remoteId - remote index
 * \param[out]  Pointer to upgradeStatusInfo : refer STATUSINFO

 * \return      None
 ***********************************************************************************************/
void GetStatusInfoFromSession(uint8_t remoteId, STATUSINFO *upgradeStatusInfo);


class SWUpgradeSession
{
        public:

            std::vector< uint8_t > deviceId;
            uint8_t remoteId;
            uint32_t upgradeMode;
            SWUpgradeParams* upgradeParams;
            STATUSINFO upgradeStatusInfo;
            SWUpgradeSession * sessionInstance;
            uint32_t alarmHandle;
        public:
            SWUpgradeSession();
           RF4CE_STATUS UpdateUpgradeStatus(STATUSINFO);
            SWUpgradeSession* GetSessionInstance();
            void SetSessionInstance(SWUpgradeSession *session_instance);
            SWUpgradeSession * GetSessionFromRemoteId(uint32_t remoteID);

};

#endif /* !__SWUPGRADE_SESSION__ */
