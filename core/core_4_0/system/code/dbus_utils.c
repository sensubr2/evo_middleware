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
 *  Project Name             :   CORE
 *  Task/Module Name         :   SWUPGRADE
 *  File Name                :   swupgrade_utils.c
 *  Author                   :   vensalad
 *  Originated               :   18/9/2018 16:30:00
 *
 *  Description              :  files to have the common dbus converstion string
/******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.74  $$Author:   Anto Pradiph  $$Date:  April 26 2018 13:30:56  $
 *
 ******************************************************************************/
/* ANSI includes */

/* Gerneral includes */
#include "type.h"

/* CiscoSafeC includes */
#include <safe_lib.h>

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "dbus_utils.h"

static DBUS_ERROR  swupgrade_dbus_error_info[] = { {DBUS_ERROR_ID_NO_REPLY,       "DBus.Error.NoReply"},
                                                   {DBUS_ERROR_ID_SERVICE_UNKNOWN,"DBus.Error.ServiceUnknown"},
                                                   {DBUS_ERROR_ID_UNKNOWN,        "DBus.Error.UnknownMethod"}
                                                 };

DBUS_ERROR_ID DBUS_UTILS_MapErrStringToId(const char * ptr)
{
    USHORT i = 0;
    DBUS_ERROR_ID err_Id = DBUS_ERROR_ID_UNKNOWN;
    char *substring = NULL;

    CORE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DBUS_UTILS_MapErrStringToId", "ENTRY!!!"));

    if (ptr != NULL)
    {
        for (i=0; i < (sizeof(swupgrade_dbus_error_info)/sizeof(DBUS_ERROR)); i++)
        {
            if(EOK == strstr_s(ptr, strlen(ptr), swupgrade_dbus_error_info[i].error_str, strlen(swupgrade_dbus_error_info[i].error_str), &substring) && (NULL != substring))
            {
                err_Id = swupgrade_dbus_error_info[i].error_id;
                break;
            }
        }
    }
    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DBUS_UTILS_MapErrStringToId"," %x", err_Id));
    CORE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBUS_UTILS_MapErrStringToId", "EXIT!!!"));
    return err_Id;
}