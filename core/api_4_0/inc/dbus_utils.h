/*****************************************************************************
 *  Copyright (c) 2015  : Cisco Systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Systems. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Core
 *  Task/Module Name    :  Dbus
 *  File Name           :  dbus_utils.h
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

#ifndef DBUS_UTILS_H
#define DBUS_UTILS_H

#ifdef __cplusplus
extern "C"{
#endif

#define DBUS_ERROR_DESCRIPTION_MAX_LEN  (100)

typedef enum dbus_error_id
{
    DBUS_ERROR_ID_NO_REPLY           =0x8000UL,          /* No reply occures  when adaptor not returns while calling from proxy  */
    DBUS_ERROR_ID_SERVICE_UNKNOWN,                       /* DBUS API Error - Service Unknown for  when calling wrong api from proxy if not available in adaptor */
    DBUS_ERROR_ID_UNKNOWN            =0xffff             /* DBUS API Error - Unknown  add above dbus errors */
}DBUS_ERROR_ID;

typedef struct dbus_error
{
    DBUS_ERROR_ID error_id;
    UBYTE error_str[DBUS_ERROR_DESCRIPTION_MAX_LEN];
}
DBUS_ERROR;

DBUS_ERROR_ID DBUS_UTILS_MapErrStringToId(const char * ptr);
#ifdef __cplusplus
}
#endif
#endif /*DBUS_UTILS_H*/
