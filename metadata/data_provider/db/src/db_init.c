/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Database
*  File Name            : db_init.c
*  Author               : Pravallika Choudhary T & D. G. Patel
*  Originated           : 10-Sep-2013
*
*  Description          : Initializes the resources of the module
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* CMCF Includes */
#include "system_common.h"
#include "sqlite3.h"

/* EMD includes */
#include "dp_api.h"
#include "db_log.h"
#include "db_init.h"
#include "db_client_api.h"
#include "dp_common.h"
#include "service_internal.h"
#include "event_db.h"
#include "pvr_init.h"

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
#include "db_dir_cache.h"
#include "db_static_strings_cache.h"
#endif

#if defined(ENABLE_EXTENDED_MHSI_SUPPORT)
#include "mhsi_extended.h"
#endif

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/* Variable to check if DB is initialized */
bool                        g_db_initialized = FALSE;

/* Global diag trace for DB */
DIAG_LOG_uiSegmentId_t      g_db_logging_id = DIAG_LOG_INVALID_SEGMENTID;
extern SYSTEM_STATUS PVRTASK_PostEvent(
                    uint32_t            event,
                    const void *        payload,
                    uint32_t            payload_size);

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
static void DBCDBStatusListenerCB(char *filename,
                                    char *path,
                                    IBSI_DB_STATUS dbstatus,
                                    IBSI_DIR_DB_TYPE db_type);

static void DBCDBScheduleListenerCB( IBSI_DB_SCHEDULE_STATUS DBScheduleStatus,
                IBSI_DIR_DB_TYPE db_type);

#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
static void DBCDBStatusListenerCB(char *filename,
                                       char *path,
                                       MHSI_DB_STATUS dbstatus,
                                       MHSI_DIR_DB_TYPE db_type);

static void DBCDBScheduleListenerCB(MHSI_DB_SCHEDULE_STATUS DBScheduleStatus,
                MHSI_DIR_DB_TYPE db_type);
#endif

SYSTEM_STATUS DB_Init(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("DB_Init");
    DB_LOG_FN_ENTRY();

    if (TRUE == g_db_initialized)
    {
        printf("\nDB is already initialized, ignoring the request.");
        return_status = DP_API_STATUS_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
    {
        printf("\nDIAG_LOG_Init() failed with 0x%08X\n", return_status);

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DB_COMP_NAME,
                                            (uint32_t)strlen((const char*)DB_COMP_NAME),
                                            NULL,
                                            &g_db_logging_id))))
    {
        printf("\nDIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X\n",
            DB_COMP_NAME, return_status);

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK(return_status = DBC_Init()))
    {
        DB_LOG_FATAL(("DBC_Init() failed with status: 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK(return_status = DBS_Init()))
    {
        DB_LOG_FATAL(("DBS_Init() failed with status: 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBE_Init()))
    {
        DB_LOG_FATAL(("DBE_Init() failed with status: 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#ifdef ENABLE_RCE_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBB_Init()))
    {
        DB_LOG_FATAL(("DBB_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif
    else
    {
        g_db_initialized = TRUE;
        return_status = DP_API_STATUS_OK;
    }

#ifdef FEATURE_PPVR_SUPPORT
    if ((!SYSTEM_STATUS_IS_OK(return_status)) || (!SYSTEM_STATUS_IS_OK(DBP_Init())))
    {
        /* PPVR init is failed not required to halt the box */
        DB_LOG_FATAL(("DBP_Init() failed with status: 0x%08X", return_status));
    }
#endif

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
        IBSIAPIRegisterDBStatusHandler (DBCDBStatusListenerCB);
        IBSIAPIRegisterDBScheduleStatusHandler(DBCDBScheduleListenerCB);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
        MHSIAPIRegisterDBStatusHandler (DBCDBStatusListenerCB);
        MHSIAPIRegisterDBScheduleStatusHandler(DBCDBScheduleListenerCB);
#endif
    }

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS DB_Term(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DB_DECLARE_FUNCTION("DB_Term");
    DB_LOG_FN_ENTRY();

    /* TODO: Feature not supported */
    DB_LOG_WARN(("FEATURE NOT SUPPORTED"));

    DB_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DB_PostEvent(
                    DP_API_DATA_TYPE    data_type,
                    uint32_t            event,
                    const void *        payload,
                    uint32_t            payload_size)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    switch (data_type)
    {
        case DP_API_DATA_TYPE_SERVICE:
            return_status = DBS_PostEvent(
                                event,
                                payload,
                                payload_size);
            break;

       case DP_API_DATA_TYPE_EVENT:
           return_status = DP_API_STATUS_NOT_OK;
            break;

       case DP_API_DATA_TYPE_OD:
           return_status = DP_API_STATUS_NOT_OK;
            break;

#ifdef FEATURE_PPVR_SUPPORT
       case DP_API_DATA_TYPE_PPVR:
            return_status = PVRTASK_PostEvent(
                                event,
                                payload,
                                payload_size);
             break;
#endif
        default:
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    return (return_status);
}

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
static void DBCDBStatusListenerCB(char *filename,
                                    char *path,
                                    IBSI_DB_STATUS dbstatus,
                                    IBSI_DIR_DB_TYPE db_type)
{
    DBC_IBSI_INFO ibsi_info  = {{0}};
    DBC_NOTIFY_PL payload = {0};
    char *sub_string = NULL;/*required for strstr_s*/
    /* TODO: Remove this variable after static strings DB update notifications
       come from Mhsi, currently static strings db cached under directorydb notification */
    char *dir_db_path = NULL;
    static BOOLEAN is_static_strings_db_cached = FALSE;
    BOOLEAN is_notify = TRUE;

    DB_DECLARE_FUNCTION("DBCDBStatusListenerCB");
    DB_LOG_FN_ENTRY();

    if (filename && path)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        if (EOK != strcpy_s((char *)ibsi_info.file_name, IBSI_MAX_FILE_NAME_LENGTH, (const char *)filename))
#else
        if (NULL == strncpy((char *)ibsi_info.file_name,(const char *)filename,IBSI_MAX_FILE_NAME_LENGTH))
#endif
        {
            DB_LOG_ERROR(("strcpy_s failed for file name!!"));
            return;
        }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        else if (EOK != strcpy_s((char *)ibsi_info.path, IBSI_MAX_FILE_PATH_LENGTH, (const char *)path))
#else
        else if (NULL == strncpy((char *)ibsi_info.path,(const char *)path,IBSI_MAX_FILE_PATH_LENGTH))
#endif
        {
            DB_LOG_ERROR(("strcpy_s failed for path!!"));
            return;
        }

        if (dbstatus == IBSI_DB_OPEN)
        {
            DB_LOG_INFO1(("DB FileName: %s Path: %s", ibsi_info.file_name, ibsi_info.path));

#ifdef ENABLE_SAFEC_LIB_SUPPORT
            if (EOK == strstr_s((char*)ibsi_info.file_name,
                                strnlen_s(ibsi_info.file_name, IBSI_MAX_FILE_NAME_LENGTH),
                                (const char *)DIRECTORY_DB_FILE_NAME_PREFIX,
                                DIRECTORY_DB_FILE_NAME_PREFIX_LENGTH,
                                &sub_string))
#else
            if(NULL != (sub_string = strstr((const char *)ibsi_info.file_name,(const char *)DIRECTORY_DB_FILE_NAME_PREFIX)))
#endif
            {
                DB_LOG_INFO1(("Received Directory DB FileName: %s Path: %s", ibsi_info.file_name, ibsi_info.path));
                DB_DIR_ParseDirDBAndCacheInfo(ibsi_info.file_name, ibsi_info.path, db_type);
                /* TODO: Live Static Strings DB download needs to be handled.*/
                if(!is_static_strings_db_cached)
                {
                    DB_STATIC_STR_ParseDBAndCacheInfo((const char *)ibsi_info.path,IBSI_MAX_FILE_PATH_LENGTH);
                    is_static_strings_db_cached = TRUE;
                }

            }
            else
            {
                DB_DIR_UpdateSegmentDownloadStatus( (char*)ibsi_info.file_name);
            }
            payload.event_id= EVENT_IBSI_DB_OPENED;
        }
        else if(dbstatus == IBSI_DB_CLOSE)
        {
            if (TRUE == (is_notify = DB_DIR_IsRequiredToNotifyClient((const char *)ibsi_info.file_name, db_type)))
            {
                payload.event_id = EVENT_IBSI_DB_CLOSED;
            }
            else
            {
                dir_db_path = DB_DIR_GetDBPath();
                IBSIAPICloseDB((const char *)ibsi_info.file_name, (const char *)dir_db_path, db_type);
            }
        }
        else if(dbstatus == IBSI_DB_LANG_CHANGE)
        {
            payload.event_id = EVENT_IBSI_DB_LANG_CHANGE;
            is_notify = TRUE;
        }

        if (TRUE == is_notify)
        {
            ibsi_info.dir_db_type = db_type;
            payload.pl = (void *)&ibsi_info;
            payload.size_of_payload = sizeof(DBC_IBSI_INFO);

            DBC_NotifyClient (DP_API_INVALID_HANDLE, payload.event_id, &payload);
        }
    }
    else
    {
        DB_LOG_ERROR(("NULL data input!!"));
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return;
}

static void DBCDBScheduleListenerCB( IBSI_DB_SCHEDULE_STATUS DBScheduleStatus,
                IBSI_DIR_DB_TYPE db_type)
{
    DBC_IBSI_INFO ibsi_info  = {{0}};
    DBC_NOTIFY_PL payload = {0};

    DB_DECLARE_FUNCTION("DBCDBStatusListenerCB");
    DB_LOG_FN_ENTRY();

    switch(DBScheduleStatus)
    {
        case IBSI_DB_SCHEDULE_COMPLETED:
        {
            DB_LOG_ERROR(("IBSI_DB_SCHEDULE_COMPLETED"));

            ibsi_info.dir_db_type = db_type;

            payload.pl = (void *)&ibsi_info;
            payload.size_of_payload = sizeof(DBC_IBSI_INFO);
            payload.event_id = EVENT_IBSI_DB_SCHEDULE_COMPLETED;

            DBC_NotifyClient (DP_API_INVALID_HANDLE, payload.event_id, &payload);
         }
        break;

        case IBSI_DB_SCHEDULE_FAILED:
        {
            DB_LOG_ERROR(("IBSI_DB_SCHEDULE_FAILED"));

            ibsi_info.dir_db_type = db_type;

            payload.pl = (void *)&ibsi_info;
            payload.size_of_payload = sizeof(DBC_IBSI_INFO);
            payload.event_id = EVENT_IBSI_DB_SCHEDULE_FAILED;

            DBC_NotifyClient (DP_API_INVALID_HANDLE, payload.event_id, &payload);
         }
        break;

        default:
        {
            DB_LOG_ERROR(("default case, schedule_info_notification:"));
        }
    }
    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return;
}

#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
static void DBCDBStatusListenerCB(char *filename,
                                       char *path,
                                       MHSI_DB_STATUS dbstatus,
                                       MHSI_DIR_DB_TYPE db_type)
{
    DBC_MHSI_INFO mhsi_info  = {{0}};
    DBC_NOTIFY_PL payload = {0};
    char *sub_string = NULL;/*required for strstr_s*/
    BOOLEAN is_notify = TRUE;

    DB_DECLARE_FUNCTION("DBCDBStatusListenerCB");
    DB_LOG_FN_ENTRY();

    if (filename && path)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        if (EOK != strcpy_s((char *)mhsi_info.file_name, MHSI_MAX_FILE_NAME_LENGTH, (const char *)filename))
#else
        if (NULL == strncpy((char *)mhsi_info.file_name,(const char *)filename,MHSI_MAX_FILE_NAME_LENGTH))
#endif
        {
            DB_LOG_ERROR(("strcpy_s failed for file name!!"));
            return;
        }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        else if (EOK != strcpy_s((char *)mhsi_info.path, MHSI_MAX_FILE_PATH_LENGTH, (const char *)path))
#else
        else if (NULL == strncpy((char *)mhsi_info.path,(const char *)path,MHSI_MAX_FILE_PATH_LENGTH))
#endif
        {
            DB_LOG_ERROR(("strcpy_s failed for path!!"));
            return;
        }

        if (dbstatus == MHSI_DB_OPEN)
        {
            DB_LOG_INFO1(("DB FileName: %s Path: %s", mhsi_info.file_name, mhsi_info.path));

            /*
             * Notify only Directory DB related DB's opened to client.
             * RMD notification is not interested by client (dCTAP).
             */
            if (mhsi_info.dir_db_type == MHSI_DIR_DB_BASIC)
            {
                is_notify = TRUE;
                payload.event_id = EVENT_MHSI_DB_OPENED;
            }
            else
            {
                DB_LOG_INFO1(("Ignored EVENT_MHSI_DB_OPENED notification for %s Path: %s", mhsi_info.file_name, mhsi_info.path));
                MHSIAPIDBOpened((const char *)mhsi_info.file_name, mhsi_info.path, db_type);
            }
        }
        else if(dbstatus == MHSI_DB_CLOSE)
        {
            /*
             * Notify only Directory DB closed to client.
             * RMD notification is not interested by the client (dCTAP).
             */
            if ((mhsi_info.dir_db_type == MHSI_DIR_DB_BASIC) &&
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                (EOK == strstr_s((char*)mhsi_info.file_name,
                        strnlen_s(mhsi_info.file_name, MHSI_MAX_FILE_NAME_LENGTH),
                        DIRECTORY_DB_FILE_NAME_PREFIX,
                        DIRECTORY_DB_FILE_NAME_PREFIX_LENGTH,
                        &sub_string))
#else
                (NULL != (sub_string = strstr(mhsi_info.file_name, DIRECTORY_DB_FILE_NAME_PREFIX)))
#endif
                )
            {
                is_notify = TRUE;
                payload.event_id = EVENT_MHSI_DB_CLOSED;
            }
            else
            {
                DB_LOG_INFO1(("Ignored EVENT_MHSI_DB_CLOSED notification for %s Path: %s", mhsi_info.file_name, mhsi_info.path));
                MHSIAPICloseDB((const char *)mhsi_info.file_name, mhsi_info.path, db_type);
            }
        }

        if (TRUE == is_notify)
        {
            mhsi_info.dir_db_type = db_type;
            payload.pl = (void *)&mhsi_info;
            payload.size_of_payload = sizeof(DBC_MHSI_INFO);
        }
        DBC_NotifyClient (DP_API_INVALID_HANDLE, payload.event_id, &payload);
    }
    else
    {
        DB_LOG_ERROR(("NULL data input!!"));
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return;
}

static void DBCDBScheduleListenerCB( MHSI_DB_SCHEDULE_STATUS DBScheduleStatus,
                    MHSI_DIR_DB_TYPE db_type)
{
    DBC_MHSI_INFO mhsi_info  = {{0}};
    DBC_NOTIFY_PL payload = {0};

    DB_DECLARE_FUNCTION("DBCDBStatusListenerCB");
    DB_LOG_FN_ENTRY();

    switch(DBScheduleStatus)
    {
        case MHSI_DB_SCHEDULE_COMPLETED:
        {
            DB_LOG_ERROR(("MHSI_DB_SCHEDULE_COMPLETED"));

            mhsi_info.dir_db_type = db_type;

            payload.pl = (void *)&mhsi_info;
            payload.size_of_payload = sizeof(DBC_MHSI_INFO);
            payload.event_id = EVENT_MHSI_DB_SCHEDULE_COMPLETED;

            DBC_NotifyClient (DP_API_INVALID_HANDLE, payload.event_id, &payload);
         }
        break;

        case MHSI_DB_SCHEDULE_FAILED:
        {
            DB_LOG_ERROR(("MHSI_DB_SCHEDULE_FAILED"));

            mhsi_info.dir_db_type = db_type;

            payload.pl = (void *)&mhsi_info;
            payload.size_of_payload = sizeof(DBC_MHSI_INFO);
            payload.event_id = EVENT_MHSI_DB_SCHEDULE_FAILED;

            DBC_NotifyClient (DP_API_INVALID_HANDLE, payload.event_id, &payload);
         }
        break;

        default:
        {
            DB_LOG_ERROR(("default case, schedule_info_notification:"));
        }
    }
    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return;
}
#endif

#ifdef __cplusplus

}

#endif
