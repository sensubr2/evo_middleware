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
*  Task/Module Name    :  RF4CE/common
*  File Name           :  rf4ceapp_utils.c
*  Author              :  apradiph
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

#include <stdio.h>
#include <stdint.h>
#include <dirent.h>
#include <sys/types.h>
#include <uapi_defs.h>

#include <safe_lib.h>
/*Module includes */
#include "rf4ceapp_common.h"
#include "rf4ceapp_types.h"
#include "rf4ceapp_utils.h"
#include"SWupgrade_common.h"
#include "rf4ceapp_dbus_utils.h"

static RF4CEAPP_DBUS_ERROR  rf4ce_mw_dbus_error_info[] = { {RF4CEAPP_DBUS_ERROR_ID_NO_REPLY,       "DBus.Error.NoReply"},
                                                           {RF4CEAPP_DBUS_ERROR_ID_SERVICE_UNKNOWN,"DBus.Error.ServiceUnknown"},
                                                           {RF4CEAPP_DBUS_ERROR_ID_UNKNOWN,        "DBus.Error.UnknownMethod"}
                                                         };


/***********************************************************************************************
 * Function: RF4CEAPPUtil_GetOtaFilename
 **********************************************************************************************/
/*!
 *
 * \brief        Fetches the file name with .hex string in the input path
 *
 * \param[in]    filePath     - File path string
 * \param[OUT]   absolutePath - output filename  - the one with .hex
 *
 * \param[out]    None
 *
 *
 * \return        status
 ***********************************************************************************************/
RF4CEAPP_STATUS RF4CEAPPUtil_GetOtaFilename(char *absolutePath, char *filePath)
{
    struct dirent *entry =  NULL;
    uint32_t numOfFiles = 0;
    RF4CEAPP_STATUS status = RF4CEAPP_STATUS_FAILED;
    DIR *dir = NULL;
    uint16_t len = 0;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if(filePath != NULL || absolutePath != NULL)
    {
        dir = opendir(absolutePath);
        if (dir != NULL)
        {
            while ((entry = readdir(dir)) != NULL)
            {
                if (strstr(entry->d_name, ".hex") || strstr(entry->d_name, ".enc"))
                {
                    if ((len = strlen(entry->d_name)) <= MAX_ABS_FILE_PATH_STRING_LEN)
                    {
                        strcat(filePath, entry->d_name);
                        status = RF4CEAPP_STATUS_SUCCESS;
                        break;
                    }
                }
            }
            closedir(dir);
        }
    }
    RF4CEAPP_PROC_DBG(("absolutePath[%s] status[%d]", filePath, status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return status;
}

/***********************************************************************************************
 * Function: Rf4ceAppSetTimer
 **********************************************************************************************/
/*!
 *
 * \brief        Sets the timer
 * \param[in]    delay - timeout value in msecs
 * \param[in]    user_data - user data
 * \param[in]    callback - callback
 * \param[out]   None
 *
 * \return        alarm handle on success
 *                SYSTEMALARM_HANDLE_ILLEGAL on failure
 ***********************************************************************************************/
uint32_t Rf4ceAppSetTimer(uint32_t delay,
                          uint32_t user_data,
                          SYSTEMALARM_Callback callback)
{
    SYSTEM_STATUS sys_status = SYSTEMALARM_STATUS_FAILED;
    SYSTEMALARM_ALARM_HANDLE alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    SYSTEMALARM_ALARM_INFO alarmInfo = {0};

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));
    RF4CEAPP_PROC_DBG(("delay: %d usr_data: %d \n", delay, user_data));

    alarmInfo.is_absolute = false;
    alarmInfo.alarm_data.rel_info.user_data = user_data;
    alarmInfo.alarm_data.rel_info.is_repeating = false;
    alarmInfo.alarm_data.rel_info.callback = callback;
    alarmInfo.alarm_data.rel_info.timeout = delay;

    sys_status = SYSTEMALARM_Set(&alarmInfo, &alarm_handle);

    RF4CEAPP_PROC_DBG(("SYSTEMALARM_Set status %x", sys_status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return alarm_handle;
}

/***********************************************************************************************
 * Function: Rf4ceAppCancelTimer
 **********************************************************************************************/
/*!
 *
 * \brief        cancels the timer
 * \param[in]    alarm_handle - alarm handle
 * \param[out]   None
 *
 * \return       None
 ***********************************************************************************************/
void Rf4ceAppCancelTimer(uint32_t alarm_handle)
{
    SYSTEM_STATUS sys_status = SYSTEMALARM_STATUS_FAILED;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    sys_status = SYSTEMALARM_Cancel((SYSTEMALARM_ALARM_HANDLE)alarm_handle);

    RF4CEAPP_PROC_DBG(("SYSTEMALARM_Cancel status %x", sys_status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}

/***********************************************************************************************
 * Function: DBUS_UTILS_MapErrStringToId
 **********************************************************************************************/
/*!
 *
 * \brief        converts the dbus error striing to error id
 * \param[in]    dbus_err_str  - address if dbus error string
 * \param[out]   None
 *
 * \return       err_id
 ***********************************************************************************************/
RF4CEAPP_DBUS_ERROR_ID DBUS_UTILS_MapErrStringToId(const char * dbus_err_str)
{
    uint16_t i = 0;
    RF4CEAPP_DBUS_ERROR_ID err_Id = RF4CEAPP_DBUS_ERROR_ID_UNKNOWN;
    char *substring = NULL;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if (dbus_err_str != NULL)
    {
        for (i=0; i < (sizeof(rf4ce_mw_dbus_error_info)/sizeof(RF4CEAPP_DBUS_ERROR)); i++)
        {
            if(EOK == strstr_s(dbus_err_str, strlen(dbus_err_str), rf4ce_mw_dbus_error_info[i].error_str, strlen(rf4ce_mw_dbus_error_info[i].error_str), &substring) && (NULL != substring))
            {
                err_Id = rf4ce_mw_dbus_error_info[i].error_id;
                break;
            }
        }
    }
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return err_Id;
}
