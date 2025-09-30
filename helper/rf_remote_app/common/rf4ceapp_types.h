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
*  Project Name        :  RF4CE OTA
*  Task/Module Name    :
*  File Name           :  rf4ceapp_types.h
*  Author              :  Uvaraja Pandian
*  Originated          :
*
*  Description         : basic data Types required for rf4ce
*
*                      :
*
******************************************************************************/

#ifndef __RF4CEAPP_TYPES_H_
#define __RF4CEAPP_TYPES_H_

typedef enum _ENUM_RF4CEAPP_ERRORCODE_
{
    RF4CEAPP_STATUS_SUCCESS = 0,
    RF4CEAPP_STATUS_NULL_POINTER,
    RF4CEAPP_STATUS_INVALID_PARAMETER,
    RF4CEAPP_STATUS_DEVICE_NOT_FOUND ,
    RF4CEAPP_STATUS_SOURCE_ERROR,
    RF4CEAPP_STATUS_MEMORY_FAILED ,
    RF4CEAPP_STATUS_UPGRADE_PARAMS_NOT_SET,
    RF4CEAPP_STATUS_INTERNAL_ERROR,
    RF4CEAPP_STATUS_DBUS_NO_REPLY,
    RF4CEAPP_STATUS_DBUS_SERVICE_UNKNOWN,
    RF4CEAPP_STATUS_DBUS_UNKNOWN,
    RF4CEAPP_STATUS_FAILED = 0xFFFF
} RF4CEAPP_STATUS;

#define RF4CE_STATUS RF4CEAPP_STATUS

#define RF4CEAPP_MAX_LENGTH_OTA_FILE_NAME 50
#define RF4CEAPP_MAX_SUPPORTED_SW_VERSION_LENGTH 14

#endif /* !__RF4CEAPP_TYPES_H_ */

