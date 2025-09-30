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
*  Project Name            : rf_remote_app
*  Task/Module Name        : SWUpgrade
*  File Name               : SWupgrade_common.h
*  Author                  :
*  Originated              :
*  Description             : common declarations for SW Upgrade module
*
******************************************************************************/

#ifndef __SWUPGRADE_COMMON__
#define __SWUPGRADE_COMMON__

#include "rf4ceapp_types.h"
#ifdef __cplusplus
extern "C"{
#endif

RF4CE_STATUS SWUpgradeServiceAdaptorInit(void);
void HandleSwupgradeTimerExpiry(void *data);

#ifdef __cplusplus
}
#endif

#define MAX_FILE_PATH_STRING_LEN        100
#define MAX_ABS_FILE_PATH_STRING_LEN    200

#define MAX_LEN_VERSIONSTRING 50

typedef enum
{
    SWUPGRADE_SOURCE_TYPE_FILE,                    // file will be the source for performing sw upgrade
    SWUPGRADE_SOURCE_TYPE_BUFFER                  // Bufer data  will be the source for performing sw upgrade
}SWUPGRADE_SOURCE_TYPE;

typedef enum
{
    SWUPGRADE_MODE_FORCED,                  // forced mode
    SWUPGRADE_MODE_NORMAL                  // Normal mode
}SWUPGRADE_MODE;

typedef enum
{
    SW_UPGRADE_STATUS_NONE,
    SW_UPGRADE_STATUS_REQUIRED,
    SW_UPGRADE_STATUS_NOT_REQUIRED,
    SW_UPGRADE_STATUS_ERROR
}SW_UPGRADE_STATUS;

typedef enum
{
    SW_UPGRADE_ERROR_REASON_NONE,
    SW_UPGRADE_ERROR_REASON_DEVICE_NOT_FOUND,
    SW_UPGRADE_ERROR_REASON_INVALID_SOURCE,
    SW_UPGRADE_ERROR_REASON_DEV_SW_VERSION_UNAVAILABLE
}SW_UPGRADE_ERROR_REASON;

#endif /*__SWUPGRADE_COMMON__*/

