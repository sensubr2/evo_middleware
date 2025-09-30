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
 *  Task/Module Name    :  RF4CE/common
 *  File Name           :  rf4ceapp_dbus_utils.h
 *  Author              :  vensalad
 *  Originated          :  18/9/2018
 *
 *  Description         :  interfaces for dbus utility
 *
/******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.74  $$Author:   Anto Pradiph  $$Date:  september 18 2018 13:30:56  $
 *
 ******************************************************************************/

#ifndef RF4CEAPP_DBUS_UTILS_H
#define RF4CEAPP_DBUS_UTILS_H

#ifdef __cplusplus
extern "C"{
#endif

#define DBUS_ERROR_DESCRIPTION_MAX_LEN  (100)

typedef enum rf4ceapp_dbus_error_id
{
    RF4CEAPP_DBUS_ERROR_ID_NO_REPLY           = 0x8000UL,          /* No reply occures  when adaptor not returns while calling from proxy  */
    RF4CEAPP_DBUS_ERROR_ID_SERVICE_UNKNOWN,                        /* DBUS API Error - Service Unknown for  when calling wrong api from proxy if not available in adaptor */
    RF4CEAPP_DBUS_ERROR_ID_UNKNOWN            = 0xFFFF             /* DBUS API Error - Unknown  add above dbus errors */
}RF4CEAPP_DBUS_ERROR_ID;

typedef struct RF4CEAPP_dbus_error
{
    RF4CEAPP_DBUS_ERROR_ID error_id;
    uint8_t error_str[DBUS_ERROR_DESCRIPTION_MAX_LEN];
}RF4CEAPP_DBUS_ERROR;

RF4CEAPP_DBUS_ERROR_ID DBUS_UTILS_MapErrStringToId(const char * dbus_err_str);
#ifdef __cplusplus
}
#endif
#endif /*DBUS_UTILS_H*/
