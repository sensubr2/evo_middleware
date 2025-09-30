
#if 0
#include "system_common.h"
#include "sqlite3.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "vwss_api.h"
#include "dp_api.h"
#include "ThreadPool.h"

#include "type.h"
#include "vws_json.h"

#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#endif

#include "db_mock_internal.h"
#include "db_test_internal.h"
#include "sqlite3.h"

#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"

#define EVENT_DB_EI_MAX_NUMBER_OF_DAYS           4

/************************internal variables**********************************/

static sqlite3 *f_event_db_handle = NULL;


/************************ Global Functions **********************************/

SYSTEM_STATUS DBC_RegisterClient(
                        DBC_CLIENT_INFO *   client_info,
                        DBC_CLIENT_HANDLE * client_handle)
{
    SQLITE_STATUS   db_status = SQLITE_OK;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT event_db_index = 0;
    UBYTE db_file_name[MAX_DB_FILE_NAME_SIZE] = {0};
    UBYTE attach_qry[MAX_ATTACH_QUERY_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("DBC_RegisterClient");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for (event_db_index = 0; (event_db_index < EVENT_DB_EI_MAX_NUMBER_OF_DAYS); ++event_db_index)
    {
        sprintf(db_file_name, "%s%s_%d.%s", EVENT_DB_DB_FILE_SYSTEM_IDENTIFIER,
                EVNET_DB_FILE_NAME_PREFIX, event_db_index, EVNET_DB_FILE_NAME_EXTN);

        DIAG_LOG_INFO(g_dp_diag_segment_id,("DB FILE NAME : %s", db_file_name));

        if (event_db_index == 0)
        {
            if (SQLITE_OK != sqlite3_open(db_file_name, &f_event_db_handle))
            {
                f_event_db_handle = NULL;
                status = DP_API_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            sprintf(attach_qry, "ATTACH DATABASE '%s' AS day_%d", db_file_name, event_db_index);

            DIAG_LOG_INFO(g_dp_diag_segment_id,("ATTACH QUERY : %s", attach_qry));

            if (SQLITE_OK != sqlite3_exec(f_event_db_handle, attach_qry, 0, 0, NULL))
            {
                sqlite3_close(f_event_db_handle);
                status = DP_API_STATUS_NOT_OK;
                break;
            }
        }
    }

    if(status == DP_API_STATUS_OK)
    {
        /* Stubbing Client Handle For Data Packer PC-Compile */
        *client_handle = 0xFF;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


SYSTEM_STATUS DBC_DeRegisterClient (
                        DBC_CLIENT_HANDLE client_handle)
{
    if(client_handle == 0xFF)
    {
        if (f_event_db_handle)
        {
            sqlite3_close(f_event_db_handle);
            f_event_db_handle = NULL;
        }
    }

    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_AcquireDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;

    if(client_handle == 0xFF)
    {
        *db_handle = f_event_db_handle;
        status = DP_API_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS DBC_ReleaseDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;

    if(client_handle = 0xFF)
    {
        client_handle = 0x00;
        status = DP_API_STATUS_OK;
    }

    return status;
}

STATUS DBE_GetCurrentDBDayOffset(USHORT * db_day_offset)
{
    NDS_TIME nds_time = {0};

    if(OK == APIGetUtcNdsCurrentTime(&nds_time))
    {
        return ERROR;
    }

    *db_day_offset = ConvertNdsTimeToTimeStamp(nds_time);

    return OK;
}

STATUS DBE_GetEITStartDay(ULONG *eit_start_day)
{
    *eit_start_day = 0;
    return OK;
}


