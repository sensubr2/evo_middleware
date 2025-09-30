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
*  Task/Module Name     : IBSI
*  File Name            : db_directory_cache.c
*  Author               : Pravallika Choudhary T & Sangeetha Mariappan
*  Originated           : 23-Jan-2017
*
*  Description          : Parses & Caches Directory DB data
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <semaphore.h>

/* CMCF Includes */
#include "system_common.h"
#include "sqlite3.h"

/* General Includes */
#include "type.h"

/* EMD includes */
#include "db_dir_cache.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "db_log.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#include "xtv1_037.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/*SQL Query to get all the contents of Directory Db with the specified column name*/
#define DB_QUERY_DIRECTORY_DB_INFO "SELECT d_version As version, \
                                    d_size As size, \
                                    d_compressed_size As compressed_size, \
                                    d_start_date_time As start_date_time, \
                                    d_end_date_time As end_date_time, \
                                    d_filename As filename, \
                                    d_model_id As model_id, \
                                    d_usage As usage, \
                                    d_key_start As key_start, \
                                    d_key_end As key_end, \
                                    d_schema_version As schema_version, \
                                    d_lang As lang, \
                                    d_char_set As char_set from Directory \
                                    ORDER BY usage, start_date_time"


/*!
 *  \brief Directory DB info structure
 */
typedef struct _DB_DIRECTORY_DB_INFO_
{
    char filename[IBSI_MAX_FILE_NAME_LENGTH];
    uint32_t version;
    uint32_t size;
    uint32_t compressed_size;
    uint32_t start_date_time;
    uint32_t end_date_time;
    uint32_t model_id;
    uint32_t usage;
    uint32_t key_start;
    uint32_t key_end;
    int32_t schema_version;
    ISO639 lang;
    int32_t char_set;
    BOOLEAN is_downloaded;
    int16_t number;     /*Represents the Segment number.
                                             For DB's that don't have multiple segments, value is always 0.
                                             EX: service_sequence.db
                                          */
}DB_DIRECTORY_DB_INFO;

/*!
 *  \brief Directory DB Record List of all the fields
 */
 typedef struct _DB_DIRECTORY_DB_RECORD_LIST_
{
    struct _DB_DIRECTORY_DB_RECORD_LIST_ *next;
    DB_DIRECTORY_DB_INFO db_dir_record;
}DB_DIRECTORY_DB_RECORD_LIST;

/* Dummy Structure for doing generic linked list operations such as add, delete */
typedef struct _DB_GENERIC_LIST_
{
    struct _DB_GENERIC_LIST_ *next;
    void *temp; /* dummy data for generic linked list operations */
}DB_GENERIC_LIST;

typedef struct _DB_DIRECTORY_DB_NAME_
{
    char basic_master_db[IBSI_MAX_FILE_NAME_LENGTH];
    char rmd_master_db[IBSI_MAX_FILE_NAME_LENGTH];
    char basic_backup_db[IBSI_MAX_FILE_NAME_LENGTH];
    char rmd_backup_db[IBSI_MAX_FILE_NAME_LENGTH];
}DB_DIRECTORY_DB_NAME;
/*!
 *  \brief Enum to get the content of a field based on the column index in Directory DB
 */
typedef enum _DB_DIRECTORY_DB_COLUMN_INDEX_
{
    DIRECTORY_DB_FIELD_INDEX_VERSION = 0,
    DIRECTORY_DB_FIELD_INDEX_SIZE,
    DIRECTORY_DB_FIELD_INDEX_COMPRESSED_SIZE,
    DIRECTORY_DB_FIELD_INDEX_START_DATE_TIME,
    DIRECTORY_DB_FIELD_INDEX_END_DATE_TIME,
    DIRECTORY_DB_FIELD_INDEX_FILENAME,
    DIRECTORY_DB_FIELD_INDEX_MODEL_ID,
    DIRECTORY_DB_FIELD_INDEX_USAGE,
    DIRECTORY_DB_FIELD_INDEX_KEY_START,
    DIRECTORY_DB_FIELD_INDEX_KEY_END,
    DIRECTORY_DB_FIELD_INDEX_SCHEMA_VERSION,
    DIRECTORY_DB_FIELD_INDEX_LANG,
    DIRECTORY_DB_FIELD_INDEX_CHAR_SET
}DB_DIRECTORY_DB_COLUMN_INDEX;

typedef BOOLEAN (*COMPAREWITHFUNCTION)(DB_DIR_SEARCH_PARAMS *params, DB_DIRECTORY_DB_INFO *dir_db_info);

/* Extern variables */

/* Initialized in DBC_Init() from db_ibsi_client.c */
/* semaphore to protect the directory db list while Updates are happening from MHSI and Clients are releasing db list */
extern sem_t f_dbc_sem_db_list_access;


/* Directory DB Records Cache List */
static DB_DIRECTORY_DB_RECORD_LIST *f_dir_db = NULL;
static DB_DIRECTORY_DB_RECORD_LIST *f_dir_db_rmd = NULL;
static DB_DIRECTORY_DB_RECORD_LIST *f_dir_db_new = NULL;
static DB_DIRECTORY_DB_RECORD_LIST *f_dir_db_rmd_new = NULL;
static DB_DIRECTORY_DB_RECORD_LIST *f_dir_db_temp = NULL;

/* Downloaded DB path */
static char f_db_path[IBSI_MAX_FILE_PATH_LENGTH] = {0};

static DB_DIRECTORY_DB_NAME f_db_name = {{0}};

/* Static funcitons */
static SYSTEM_STATUS GetDirDBRecords(sqlite3 *db_handle, IBSI_DIR_DB_TYPE dir_db_type);

static DB_DIRECTORY_DB_RECORD_LIST *CreateAndInitDBNode(void);

static SYSTEM_STATUS OpenDirDB(
                sqlite3** db_handle,
                const char* db_filename);

static SYSTEM_STATUS CloseDirDB(sqlite3* db_handle);

static int GetDirDBFieldsClbk (
                        void *pArg,
                        int argc,
                        char **argv,
                        char **azColName);

static void AddSegData(void *add_node,
                             void **list_head);

static void SetMasterDirDB(const char *db_name, IBSI_DIR_DB_TYPE db_type);

static DB_DIRECTORY_DB_RECORD_LIST **GetMasterDirDB(void);

static DB_DIRECTORY_DB_RECORD_LIST **GetMasterRMDDirDB(void);

static void CompareAndUpdateDirDBCache(DB_DIRECTORY_DB_RECORD_LIST **old_cache,
                                DB_DIRECTORY_DB_RECORD_LIST **new_cache);

static BOOLEAN CompareWithKeyHandle(DB_DIR_SEARCH_PARAMS *params, DB_DIRECTORY_DB_INFO *dir_db_info);
static BOOLEAN CompareWithStartEndDate(DB_DIR_SEARCH_PARAMS *params, DB_DIRECTORY_DB_INFO *dir_db_info);
static BOOLEAN CompareWithSegmentNum(DB_DIR_SEARCH_PARAMS *params, DB_DIRECTORY_DB_INFO *dir_db_info);

static COMPAREWITHFUNCTION f_FindFunctionsArr[DB_DIR_SEARCH_MAX] = {
                                                                    CompareWithKeyHandle,
                                                                    CompareWithStartEndDate,
                                                                    CompareWithSegmentNum
                                                                    };

static IBSI_DIR_DB_TYPE GetDirDbType(UBYTE db_usage_type);

static void UpdateDBName(const char *db_name, char *db_name_update);

static SYSTEM_STATUS FindSegment(DB_DIR_SEARCH_PARAMS *params, DB_SEG_INFO *db_seg_info, IBSI_DIR_DB_TYPE db_type);

static SYSTEM_STATUS GetSegmentNumber(uint32_t start_date_time, uint32_t evt_end_time, uint32_t file_type, int *seg_num, IBSI_DIR_DB_TYPE db_type);

static SYSTEM_STATUS GetSegmentInfo(uint32_t start_time, uint32_t end_time, DB_SEG_INFO **db_seg_info_list, IBSI_DIR_DB_TYPE db_type);

static SYSTEM_STATUS GetSegmentNameList(USHORT db_usage_type,
                                     UBYTE **db_name_list,
                                     IBSI_DIR_DB_TYPE db_type);

static void PrintDirDB(DB_DIRECTORY_DB_RECORD_LIST **list);

SYSTEM_STATUS DB_DIR_ParseDirDBAndCacheInfo (const char *dir_db_name,
                                                const char *dir_db_path,
                                                IBSI_DIR_DB_TYPE db_type)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    char directory_db[IBSI_MAX_FILE_NAME_LENGTH + 1] = {0};

    DB_DECLARE_FUNCTION("DB_DIR_ParseDirDBAndCacheInfo");
    DB_LOG_FN_ENTRY();

    if ((NULL == dir_db_name) || (NULL == dir_db_path))
    {
        DB_LOG_ERROR(( "invalid parameters.."));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    strncat(directory_db, (const char *)dir_db_path, IBSI_MAX_FILE_NAME_LENGTH);
    strncat(directory_db, (const char *)dir_db_name, IBSI_MAX_FILE_NAME_LENGTH);

    /*updating db path*/
    if (!ERR_IS_OK(strcpy_s(f_db_path, IBSI_MAX_FILE_PATH_LENGTH,
              dir_db_path)))
    {
        DB_LOG_ERROR(( "Error Copying %s", dir_db_path));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if ((DP_API_STATUS_OK != (status = OpenDirDB(&db_handle, directory_db))))
    {
        DB_LOG_FATAL(("DB File %s Open Failed", directory_db));
    }
    else if (DP_API_STATUS_OK != (status = GetDirDBRecords(db_handle, db_type)))
    {
        DB_LOG_FATAL(("DB Query Execution Failed"));
        DB_DIR_DelSegList((void **)&f_dir_db_temp);
    }

    if (db_handle)
    {
        SetMasterDirDB(dir_db_name, db_type);
        if (DP_API_STATUS_OK != CloseDirDB(db_handle))
        {
            DB_LOG_FATAL(("DB File %s Close Failed"));
        }
    }

Exit:
    DB_LOG_FN_EXIT(status);
    return(status);
}

SYSTEM_STATUS DB_DIR_GetSegmentInfoFromStartTime(uint32_t start_date_time,
                                            uint32_t file_type,
                                            int *seg_num,
                                            uint32_t *start_time)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;
    int index = 0;

    DB_DECLARE_FUNCTION("DB_DIR_GetSegmentInfoFromStartTime");
    DB_LOG_FN_ENTRY();

    if ((NULL == seg_num) || (NULL == start_time) ||
        (start_date_time == 0))
    {
        DB_LOG_ERROR(( "DB_DIR_GetSegmentInfoFromStartTime invalid parameters.."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    if((file_type >= DIR_USAGE_TYPE_BASIC_START) &&
        (file_type <= DIR_USAGE_TYPE_BASIC_END))
    {
        head = &f_dir_db;
    }
    else
    {
        head = &f_dir_db_rmd;
    }

    for (; *head; head = &((*head)->next))
    {
        if ((*head)->db_dir_record.usage != file_type)
        {
            continue;
        }

        if (start_date_time <= (*head)->db_dir_record.end_date_time)
        {
            *seg_num = index;
            *start_time = (*head)->db_dir_record.start_date_time;

            if (TRUE == (*head)->db_dir_record.is_downloaded)
            {
                status = DP_API_STATUS_OK;
            }

            DB_LOG_INFO1(("DB_DIR_GetSegmentInfoFromStartTime : segment found \
            start_date_time[%lu] file_type[%lu] *seg_num[%d] dir_start_time[%lu]",
            start_date_time, file_type, *seg_num, *start_time));

            break;
        }
        else
        {
            DB_LOG_INFO1(("Not found in range %lu to %lu",
                (*head)->db_dir_record.key_start,
                (*head)->db_dir_record.key_end));
            index++;
        }
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FindSegment(DB_DIR_SEARCH_PARAMS *params, DB_SEG_INFO *db_seg_info, IBSI_DIR_DB_TYPE db_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;
    NVRAM_GENERAL_SETTINGS gen_settings = {0};
    int index = 0;
    BOOLEAN found = FALSE;

    DB_DECLARE_FUNCTION("FindSegment");
    DB_LOG_FN_ENTRY();

    if(db_type == IBSI_DIR_DB_BASIC)
    {
        head = &f_dir_db;
    }
    else
    {
        head = &f_dir_db_rmd;
    }

    for (; *head; head = &((*head)->next))
    {
        if(DB_DIR_SEARCH_ALL_SEGMENTS != params->db_seg_num &&
           index > params->db_seg_num)
        {
            DB_LOG_INFO1(("Search requested upto segment [%d]. breaking out.",
                params->db_seg_num));
            break;
        }

        if ((*head)->db_dir_record.usage == params->db_type)
        {
            (*head)->db_dir_record.number = index;
            if (f_FindFunctionsArr[params->criteria](params,&((*head)->db_dir_record)))
            {
                if(( params->db_type == DIRECTORY_DB_USAGE_TYPE_EVENT_STRING_DB ) ||(params->db_type == DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB))
                {
                    if (OK  == STORAGE_API_GetGeneralSettings(&gen_settings))
                    {
                        if((gen_settings.box_language.lang[0] == (*head)->db_dir_record.lang.lang[0]) &&
                            (gen_settings.box_language.lang[1] == (*head)->db_dir_record.lang.lang[1]) &&
                            (gen_settings.box_language.lang[2] == (*head)->db_dir_record.lang.lang[2]))
                        {
                            found = TRUE;
                            DB_LOG_INFO1(("LANGUAGE SAME.%d",found));
                        }
                    }
                }
                else
                {
                    found = TRUE;
                }

                if( found == TRUE)
                {
                    DB_LOG_INFO1(("search input %lu DB type %lu Segment number %d",
                        params->search_input, params->db_type, (*head)->db_dir_record.number));
                    db_seg_info->seg_num = (*head)->db_dir_record.number;
                    db_seg_info->day_offset = (*head)->db_dir_record.end_date_time - (*head)->db_dir_record.start_date_time;
                    db_seg_info->seg_start_time = (*head)->db_dir_record.start_date_time;
                    db_seg_info->downloaded = (*head)->db_dir_record.is_downloaded;

                    if (!ERR_IS_OK(strcpy_s((char *)db_seg_info->file_name, IBSI_MAX_FILE_NAME_LENGTH,
                        (const char*)(*head)->db_dir_record.filename)))
                    {
                        DB_LOG_ERROR(( "Err copying : %s", (*head)->db_dir_record.filename));
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        break;
                    }

                    status = DP_API_STATUS_OK;

                    break;
                }
            }
            else
            {
                DB_LOG_WARN(("search input %lu file type %lu Not found in range %lu to %lu",params->search_input, params->db_type,
                            (*head)->db_dir_record.key_start, (*head)->db_dir_record.key_end));
            }
            index++;
        }
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DB_DIR_FindSegment(DB_DIR_SEARCH_PARAMS *params, DB_SEG_INFO *db_seg_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;

    DB_DECLARE_FUNCTION("DB_DIR_FindSegment");
    DB_LOG_FN_ENTRY();

    if (!params || !db_seg_info || params->criteria <0 || params->criteria >= DB_DIR_SEARCH_MAX)
    {
        DB_LOG_FATAL(("invalid input params"));
        DB_LOG_FN_EXIT(status);
        return status;
    }

    status = FindSegment(params, db_seg_info, IBSI_DIR_DB_BASIC);
    if(status == DP_API_STATUS_NO_DATA)
    {
        status = FindSegment(params, db_seg_info, IBSI_DIR_DB_RMD);
    }

    DB_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS GetSegmentDateTime(uint32_t *start_date_time, uint32_t *end_date_time, uint32_t file_type, int seg_num, IBSI_DIR_DB_TYPE db_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;

    DB_DECLARE_FUNCTION("GetSegmentDateTime");
    DB_LOG_FN_ENTRY();

    if(db_type == IBSI_DIR_DB_BASIC)
    {
        head = &f_dir_db;
    }
    else
    {
        head = &f_dir_db_rmd;
    }

    for (; *head; head = &((*head)->next))
    {
        if (((*head)->db_dir_record.usage == file_type) && ((*head)->db_dir_record.number == seg_num))
        {
            *start_date_time = (*head)->db_dir_record.start_date_time;
            *end_date_time = (*head)->db_dir_record.end_date_time;            
             status = DP_API_STATUS_OK;
             break;
         }
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSegmentNumber(uint32_t start_date_time, uint32_t evt_end_time, uint32_t file_type, int *seg_num, IBSI_DIR_DB_TYPE db_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;
    int index = 0;

    DB_DECLARE_FUNCTION("GetSegmentNumber");
    DB_LOG_FN_ENTRY();

    if(db_type == IBSI_DIR_DB_BASIC)
    {
        head = &f_dir_db;
    }
    else
    {
        head = &f_dir_db_rmd;
    }

    for (; *head; head = &((*head)->next))
    {
        if ((*head)->db_dir_record.usage == file_type)
        {
            if ((evt_end_time >= (*head)->db_dir_record.start_date_time) &&
            (start_date_time <= (*head)->db_dir_record.end_date_time))
            {
                DB_LOG_INFO1(("start date time %ld file type %ld Segment number %d",start_date_time, file_type, index));
                *seg_num = index;
                if (TRUE == (*head)->db_dir_record.is_downloaded)
                    status = DP_API_STATUS_OK;

                break;
            }
            else
            {
                DB_LOG_WARN(("start date time %ld file type %ld Not found in range %ld to %ld",start_date_time, file_type,
                            (*head)->db_dir_record.key_start, (*head)->db_dir_record.key_end));
                index++;
            }
        }
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DB_DIR_GetSegmentNumberUsingStartTime(uint32_t start_date_time, uint32_t evt_end_time, uint32_t file_type, int *seg_num)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("DB_DIR_GetSegmentNumberUsingStartTime");
    DB_LOG_FN_ENTRY();

    if (!seg_num)
    {
        DB_LOG_FATAL(("seg_num is NULL"));
        DB_LOG_FN_EXIT(status);
        return status;
    }

    status = GetSegmentNumber(start_date_time, evt_end_time, file_type, seg_num, IBSI_DIR_DB_BASIC);
    if(status == DP_API_STATUS_NOT_OK)
    {
        status = GetSegmentNumber(start_date_time, evt_end_time, file_type, seg_num, IBSI_DIR_DB_RMD);
    }


    DB_LOG_FN_EXIT(status);
    return status;
}
SYSTEM_STATUS DB_DIR_GetDateTimeUsingSegmentNumber(uint32_t file_type, int seg_num, uint32_t *start_date_time, uint32_t *end_date_time)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("DB_DIR_GetDateTimeUsingSegmentNumber");
    DB_LOG_FN_ENTRY();

    if (!start_date_time || !end_date_time)
    {
        DB_LOG_FATAL(("Output param is NULL"));
        DB_LOG_FN_EXIT(status);
        return status;
    }

    status = GetSegmentDateTime(start_date_time, end_date_time, file_type, seg_num, IBSI_DIR_DB_BASIC);
    if(status == DP_API_STATUS_NOT_OK)
    {
        status = GetSegmentDateTime(start_date_time, end_date_time, file_type, seg_num, IBSI_DIR_DB_RMD);
    }


    DB_LOG_FN_EXIT(status);
    return status;
}

static BOOLEAN CompareWithKeyHandle(DB_DIR_SEARCH_PARAMS *params, DB_DIRECTORY_DB_INFO *dir_db_info)
{
    BOOLEAN found = FALSE;

    DB_DECLARE_FUNCTION("CompareKeyHandle");
    DB_LOG_FN_ENTRY();

    found = ((params->search_input >= dir_db_info->key_start) &&
                (params->search_input <= dir_db_info->key_end));

    DB_LOG_FN_EXIT(found);
    return found;
}

static BOOLEAN CompareWithStartEndDate(DB_DIR_SEARCH_PARAMS *params, DB_DIRECTORY_DB_INFO *dir_db_info)
{
    BOOLEAN found = FALSE;

    DB_DECLARE_FUNCTION("CompareWithStartEndDate");
    DB_LOG_FN_ENTRY();

    found = ((params->evt_end_time >= dir_db_info->start_date_time) &&
                (params->search_input <= dir_db_info->end_date_time));

    DB_LOG_FN_EXIT(found);
    return found;
}

static BOOLEAN CompareWithSegmentNum(DB_DIR_SEARCH_PARAMS *params, DB_DIRECTORY_DB_INFO *dir_db_info)
{
    BOOLEAN found = FALSE;

    DB_DECLARE_FUNCTION("CompareWithSegmentNum");
    DB_LOG_FN_ENTRY();

    found = (dir_db_info->number == (int16_t)params->search_input);

    DB_LOG_FN_EXIT(found);
    return found;
}

static SYSTEM_STATUS GetSegmentInfo(uint32_t start_time, uint32_t end_time, DB_SEG_INFO **db_seg_info_list, IBSI_DIR_DB_TYPE db_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;
    DB_SEG_INFO *seg = NULL;
    DB_DIRECTORY_DB_INFO *rec = NULL;
    int seg_num = 0;

    DB_DECLARE_FUNCTION("GetSegmentInfo");
    DB_LOG_FN_ENTRY();

    if(db_type == IBSI_DIR_DB_BASIC)
    {
        head = &f_dir_db;
    }
    else
    {
        head = &f_dir_db_rmd;
    }

  /* Initialisation should be in sync with first index of Alias name*/
    for (; *head; head = &((*head)->next))
    {
        rec = &((*head)->db_dir_record);
        if ((rec->usage != DIRECTORY_DB_USAGE_TYPE_EVENT_DB)||
            (TRUE != rec->is_downloaded))
            continue;

        if ((rec->start_date_time >= start_time && rec->start_date_time <= end_time) ||
            (rec->end_date_time >= start_time && rec->end_date_time <= end_time ) ||
            (rec->start_date_time <= start_time && rec->end_date_time >= start_time) ||
            (rec->start_date_time <= end_time && rec->end_date_time >= end_time))
        {
            seg = (DB_SEG_INFO *)DP_Malloc(sizeof(DB_SEG_INFO));
            if (!seg)
                continue;

            memset_s((void *)seg, sizeof(DB_SEG_INFO), 0, sizeof(DB_SEG_INFO));
            seg->next = NULL;
            seg->seg_num = seg_num;
            seg->st_time_offset = (start_time > rec->start_date_time)?
                                            (start_time - rec->start_date_time): 0;
            seg->day_offset = (rec->end_date_time - rec->start_date_time) + 1;
            seg->end_time_offset = (end_time > rec->end_date_time)?
                                        (seg->day_offset):
                                        (end_time - rec->start_date_time);
            seg->seg_start_time = rec->start_date_time;
            AddSegData((void *)seg, (void **)db_seg_info_list);
            (*db_seg_info_list)->total_segs += 1;
            status = DP_API_STATUS_OK;
        }

        if (end_time <= rec->end_date_time)
        {
            DB_LOG_WARN(("Found end segment , no need of loop"));
            break;
        }
        seg_num++;
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DB_DIR_GetSegmentInfo(uint32_t start_time, uint32_t end_time, DB_SEG_INFO **db_seg_info_list)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("DB_DIR_GetSegmentInfo");
    DB_LOG_FN_ENTRY();

    if (!db_seg_info_list || (end_time < start_time))
    {
        DB_LOG_WARN(("Given End Time is less than Given Start Time"));
        DB_LOG_FN_EXIT(status);
        return status;
    }

    status = GetSegmentInfo(start_time, end_time, db_seg_info_list, IBSI_DIR_DB_BASIC);
    if(status == DP_API_STATUS_NOT_OK)
    {
        GetSegmentInfo(start_time, end_time, db_seg_info_list, IBSI_DIR_DB_RMD);
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSegmentNameList(USHORT db_usage_type,
                                     UBYTE **db_name_list,
                                     IBSI_DIR_DB_TYPE db_type)
{
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT idx = 0;
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    NVRAM_GENERAL_SETTINGS gen_settings = {0};
#endif

    DB_DECLARE_FUNCTION("GetSegmentNameList");
    DB_LOG_FN_ENTRY();

    if(db_type == IBSI_DIR_DB_BASIC)
    {
        head = &f_dir_db;
    }
    else
    {
        head = &f_dir_db_rmd;
    }

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    STORAGE_API_GetGeneralSettings(&gen_settings);
#endif

    for (; *head && db_name_list[idx];
        head = &((*head)->next))
    {
        if ((db_usage_type != (*head)->db_dir_record.usage)||
           (TRUE != (*head)->db_dir_record.is_downloaded))
            continue;

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT

        if(( db_usage_type == DIRECTORY_DB_USAGE_TYPE_EVENT_STRING_DB ) ||(db_usage_type == DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB))
        {

            if((gen_settings.box_language.lang[0] == (*head)->db_dir_record.lang.lang[0]) &&
            (gen_settings.box_language.lang[1] == (*head)->db_dir_record.lang.lang[1]) &&
            (gen_settings.box_language.lang[2] == (*head)->db_dir_record.lang.lang[2]))
             {
                if (!ERR_IS_OK(strcpy_s((char *)db_name_list[idx], IBSI_MAX_FILE_NAME_LENGTH,
                    (const char*)(*head)->db_dir_record.filename)))
                {
                    DB_LOG_ERROR(( "Err copying : %s", (*head)->db_dir_record.filename));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
                else
                {
                    DB_LOG_INFO1(( "GetSegmentNameList1 - filename : %s ", (*head)->db_dir_record.filename));
                    status = DP_API_STATUS_OK;
                }
                idx++;
            }
        }
        else
#endif
        {
            if (!ERR_IS_OK(strcpy_s((char *)db_name_list[idx], IBSI_MAX_FILE_NAME_LENGTH,
                    (const char*)(*head)->db_dir_record.filename)))
            {
                DB_LOG_ERROR(( "Err copying : %s", (*head)->db_dir_record.filename));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else
            {
                DB_LOG_INFO1(( "GetSegmentNameList - filename : %s", (*head)->db_dir_record.filename));
                status = DP_API_STATUS_OK;
            }
            idx++;
        }
    }

    DB_LOG_FN_EXIT(status);
    return status;

}


SYSTEM_STATUS DB_DIR_GetSegmentNameList(USHORT db_usage_type,
                                     UBYTE **db_name_list)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("DB_DIR_GetSegmentNameList");
    DB_LOG_FN_ENTRY();

    if (NULL == db_name_list)
    {
        DB_LOG_ERROR(( "invalid parameters.."));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    status = GetSegmentNameList(db_usage_type, db_name_list, IBSI_DIR_DB_BASIC);
    if(status == DP_API_STATUS_NOT_OK)
    {
        status = GetSegmentNameList(db_usage_type, db_name_list, IBSI_DIR_DB_RMD);
    }

Exit:
    DB_LOG_FN_EXIT(status);
    return status;
}


/* TODO: filtering multiple languages from usage type. */
USHORT DB_DIR_GetSegmentCount(USHORT db_usage_type)
{
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;
    USHORT total_no_of_db = 0;
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    NVRAM_GENERAL_SETTINGS gen_settings = {0};
#endif

    DB_DECLARE_FUNCTION("DB_DIR_GetSegmentCount");
    DB_LOG_FN_ENTRY();

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    STORAGE_API_GetGeneralSettings(&gen_settings);
#endif

    for (head = &f_dir_db; *head; head = &((*head)->next))
    {
        if ((db_usage_type == (*head)->db_dir_record.usage)&&
           (TRUE == (*head)->db_dir_record.is_downloaded))
        {
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
            if(( db_usage_type == DIRECTORY_DB_USAGE_TYPE_EVENT_STRING_DB ))
            {
                if((gen_settings.box_language.lang[0] == (*head)->db_dir_record.lang.lang[0]) &&
                    (gen_settings.box_language.lang[1] == (*head)->db_dir_record.lang.lang[1]) &&
                    (gen_settings.box_language.lang[2] == (*head)->db_dir_record.lang.lang[2]))
                {
                    ++total_no_of_db;
                }
            }
            else
#endif
            {
                ++total_no_of_db;
            }
        }
    }

    for (head = &f_dir_db_rmd; *head; head = &((*head)->next))
    {
        if ((db_usage_type == (*head)->db_dir_record.usage)&&
           (TRUE == (*head)->db_dir_record.is_downloaded))
        {
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
            if((db_usage_type == DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB))
            {
                if((gen_settings.box_language.lang[0] == (*head)->db_dir_record.lang.lang[0]) &&
                    (gen_settings.box_language.lang[1] == (*head)->db_dir_record.lang.lang[1]) &&
                    (gen_settings.box_language.lang[2] == (*head)->db_dir_record.lang.lang[2]))
                {
                    ++total_no_of_db;
                }
            }
            else
#endif
            {
                ++total_no_of_db;
            }
        }
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return total_no_of_db;
}

USHORT DB_DIR_GetSegmentCountAll(USHORT db_usage_type)
{
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;
    USHORT total_no_of_dbs = 0U;

    DB_DECLARE_FUNCTION("DB_DIR_GetSegmentCountAll");
    DB_LOG_FN_ENTRY();

    for (head = &f_dir_db; *head; head = &((*head)->next))
    {
        if (db_usage_type == ((*head)->db_dir_record).usage)
        {
            total_no_of_dbs++;
        }
    }
    for (head = &f_dir_db_rmd; *head; head = &((*head)->next))
    {
        if (db_usage_type == ((*head)->db_dir_record).usage)
        {
            total_no_of_dbs++;
        }
    }
    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return total_no_of_dbs;
}


SYSTEM_STATUS DB_DIR_MapSourceDBValueToDBUsageType(
                                DBC_IBSI_SOURCE_DB_MASK source_db,
                                USHORT *db_usage_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DB_DECLARE_FUNCTION("DB_DIR_MapSourceDBValueToDBUsageType");
    DB_LOG_FN_ENTRY();

    if (NULL == db_usage_type)
    {
        DB_LOG_ERROR(("Invalid params"));
        DB_LOG_FN_EXIT(DP_API_STATUS_INVALID_PARAMETER);
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    switch(source_db)
    {
    case DBC_IBSI_SOURCE_DB_SERVICE_SEQ:
        *db_usage_type = DIRECTORY_DB_USAGE_TYPE_SERVICE_SEQ;
        break;

    case DBC_IBSI_SOURCE_DB_EVENT:
        *db_usage_type = DIRECTORY_DB_USAGE_TYPE_EVENT_DB;
        break;

    case DBC_IBSI_SOURCE_DB_EVENT_STRING:
        *db_usage_type = DIRECTORY_DB_USAGE_TYPE_EVENT_STRING_DB;
        break;

    case DBC_IBSI_SOURCE_DB_RICH_METADATA:
        *db_usage_type = DIRECTORY_DB_USAGE_TYPE_RMD_DB;
        break;

    case DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING:
        *db_usage_type = DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB;
        break;

    case DBC_IBSI_SOURCE_DB_ENC:
        *db_usage_type = DIRECTORY_DB_USAGE_TYPE_ENC;
        break;

    case DBC_IBSI_SOURCE_DB_SERVICE_LOGO:
        *db_usage_type = DIRECTORY_DB_USAGE_TYPE_SERVICE_DB;
        break;

    default:
        DB_LOG_ERROR(("Invalid param Source DB: %d", source_db));
        return_status = DP_API_STATUS_INVALID_PARAMETER;
        break;
    }

    DB_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DB_DIR_GetSegmentAliasName(
    DBC_IBSI_SOURCE_DB_MASK source_db, USHORT db_index, UBYTE *db_alias_name)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char *alias_name = NULL;

    DB_DECLARE_FUNCTION("DB_DIR_GetSegmentAliasName");
    DB_LOG_FN_ENTRY();

    if (db_alias_name == NULL)
    {
        DB_LOG_ERROR(("Invalid params"));
        DB_LOG_FN_EXIT(DP_API_STATUS_INVALID_PARAMETER);
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    switch(source_db)
    {
        case DBC_IBSI_SOURCE_DB_SERVICE:
            alias_name = DB_IBSI_SERVICE_DB_ALIAS;
        break;

        case DBC_IBSI_SOURCE_DB_SERVICE_SEQ:
            alias_name = DB_IBSI_SERVICE_SEQ_DB_ALIAS;
        break;

        case DBC_IBSI_SOURCE_DB_EVENT:
            alias_name = DB_IBSI_EVENT_DB_ALIAS;
        break;

        case DBC_IBSI_SOURCE_DB_EVENT_STRING:
            alias_name = DB_IBSI_EVENT_STR_DB_ALIAS;
        break;

        case DBC_IBSI_SOURCE_DB_RICH_METADATA:
            alias_name = DB_IBSI_RMD_DB_ALIAS;
        break;

        case DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING:
            alias_name = DB_IBSI_RMD_STR_DB_ALIAS;
        break;

        case DBC_IBSI_SOURCE_DB_ENC:
            alias_name = DB_IBSI_ENC_DB_ALIAS;
        break;

        default:
            DB_LOG_ERROR(("Invalid Source DB request: %d", source_db ));
            return_status = DP_API_STATUS_INVALID_PARAMETER;
        break;
    }

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        if (sprintf((char *)db_alias_name, (const char*)alias_name, db_index) <= 0)
        {
            DB_LOG_ERROR(("failure while formatting string %s", alias_name));
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    DB_LOG_FN_EXIT(return_status);
    return return_status;
}

static SYSTEM_STATUS UpdateSegmentDownloadStatus(char *db_file_name, IBSI_DIR_DB_TYPE db_type)
{
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int str_diff = EOK;

    DB_DECLARE_FUNCTION("UpdateSegmentDownloadStatus");
    DB_LOG_FN_ENTRY();

    if(db_type == IBSI_DIR_DB_BASIC)
    {
        head = GetMasterDirDB();
    }
    else
    {
        head = GetMasterRMDDirDB();
    }

    for (; *head; head = &((*head)->next))
    {
        if (ERR_IS_OK(strcmp_s((const char *)db_file_name,
                       IBSI_MAX_FILE_NAME_LENGTH,
                   (const char *)(*head)->db_dir_record.filename,
                       (int *)&str_diff)) &&
                       (!str_diff))
        {
           (*head)->db_dir_record.is_downloaded = TRUE;
           DB_LOG_INFO1(("DB:[%s] is downloaded", db_file_name ));
           status = DP_API_STATUS_OK;
           break;
        }
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DB_DIR_UpdateSegmentDownloadStatus(char *db_file_name)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("DB_DIR_UpdateSegmentDownloadStatus");
    DB_LOG_FN_ENTRY();

    if (NULL == db_file_name)
    {
        DB_LOG_ERROR(("invalid parameters.."));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    status = UpdateSegmentDownloadStatus(db_file_name, IBSI_DIR_DB_BASIC);
    if(status == DP_API_STATUS_NOT_OK)
    {
        status = UpdateSegmentDownloadStatus(db_file_name, IBSI_DIR_DB_RMD);
    }

Exit:
    DB_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DB_DIR_UpdateMasterDirDB(const char *db_name, IBSI_DIR_DB_TYPE db_type)
{
    DB_DIRECTORY_DB_RECORD_LIST *temp = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int str_diff = EOK;

    DB_DECLARE_FUNCTION("DB_DIR_UpdateMasterDirDB");
    DB_LOG_FN_ENTRY();

    if (NULL == db_name)
    {
        DB_LOG_ERROR(("invalid parameters.."));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    DB_LOG_INFO1(("START: DIR DB[%0x] RMD DB[%0x] NEW DIR DB[%0x] NEW RMD DB[%0x] TEMP DB[%0x]",
                f_dir_db, f_dir_db_rmd, f_dir_db_new, f_dir_db_rmd_new, f_dir_db_temp));

    /* Lock here */

    if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_db_list_access))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        return status;
    }

    if ((IBSI_DIR_DB_BASIC == db_type) &&
        ERR_IS_OK(strcmp_s(db_name,
               IBSI_MAX_FILE_NAME_LENGTH,
               (const char *)f_db_name.basic_master_db,
               (int *)&str_diff)) &&
               (!str_diff))
    {
        temp = f_dir_db;
        f_dir_db = f_dir_db_new;
        f_dir_db_new = NULL;

        UpdateDBName((const char*)f_db_name.basic_backup_db, f_db_name.basic_master_db);
        memset_s((void *)f_db_name.basic_backup_db, IBSI_MAX_FILE_NAME_LENGTH,
                    0, IBSI_MAX_FILE_NAME_LENGTH);
    }
    else if ((IBSI_DIR_DB_RMD == db_type) &&
        ERR_IS_OK(strcmp_s(db_name,
                       IBSI_MAX_FILE_NAME_LENGTH,
                       (const char *)f_db_name.rmd_master_db,
                       (int *)&str_diff)) &&
                       (!str_diff))
    {
        temp = f_dir_db_rmd;
        f_dir_db_rmd = f_dir_db_rmd_new;
        f_dir_db_rmd_new = NULL;

        UpdateDBName((const char*)f_db_name.rmd_backup_db, f_db_name.rmd_master_db);
        memset_s((void *)f_db_name.rmd_backup_db, IBSI_MAX_FILE_NAME_LENGTH,
                    0, IBSI_MAX_FILE_NAME_LENGTH);
    }
    else
    {
        DB_LOG_FATAL(("Failed to update the database: db_type=%d db_name=%s", db_type, db_name));
    }

    /* Unlock here */
    if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem_db_list_access))))
    {
        DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));
    }

    if(NULL != temp)
    {
        DB_DIR_DelSegList((void **)&temp);
    }

    DB_LOG_INFO1(("END: DIR DB[%0x] RMD DB[%0x] NEW DIR DB[%0x] NEW RMD DB[%0x] TEMP DB[%0x]",
                f_dir_db, f_dir_db_rmd, f_dir_db_new, f_dir_db_rmd_new, f_dir_db_temp));

    PrintDirDB(&f_dir_db);

    PrintDirDB(&f_dir_db_rmd);

Exit:
    DB_LOG_FN_EXIT(status);
    return (status);
}

BOOLEAN DB_DIR_IsRequiredToNotifyClient(const char *db_name, IBSI_DIR_DB_TYPE db_type)
{
    char *master_db_name = NULL;
    char *sub_string = NULL;
    int str_diff = EOK;
    BOOLEAN is_notify = FALSE;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("DB_DIR_IsRequiredToNotifyClient");
    DB_LOG_FN_ENTRY();

    if (NULL == db_name)
    {
        DB_LOG_ERROR(("invalid parameters.."));
        goto Exit;
    }

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    if (EOK == strstr_s((char*)db_name,
                strnlen_s(db_name, IBSI_MAX_FILE_NAME_LENGTH),
                DIRECTORY_DB_FILE_NAME_PREFIX,
                DIRECTORY_DB_FILE_NAME_PREFIX_LENGTH,
                &sub_string))
#else
    if(NULL != (sub_string = strstr(db_name,
                DIRECTORY_DB_FILE_NAME_PREFIX)))
#endif
    {
        is_notify = TRUE;

        /* Lock here */

        if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_db_list_access))))
        {
            DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

            goto Exit;
        }

        if (IBSI_DIR_DB_RMD == db_type)
        {
            master_db_name = (char *)f_db_name.rmd_master_db;
        }
        else
        {
            master_db_name = (char *)f_db_name.basic_master_db;
        }

        if (!ERR_IS_OK(strcmp_s(db_name,
                       IBSI_MAX_FILE_NAME_LENGTH,
                       (const char *)master_db_name,
                       (int *)&str_diff)))
        {
            /*Delete rmd backup*/
            if ((IBSI_DIR_DB_RMD == db_type) &&
                   (ERR_IS_OK(strcmp_s(db_name,
                   IBSI_MAX_FILE_NAME_LENGTH,
                   (const char *)f_db_name.rmd_backup_db,
                   (int *)&str_diff)) &&
                   (!str_diff)) &&
                   (f_dir_db_rmd_new))
            {

                DB_DIR_DelSegList((void **)&f_dir_db_rmd_new);
                memset_s((void *)f_db_name.rmd_backup_db, IBSI_MAX_FILE_NAME_LENGTH, 0, IBSI_MAX_FILE_NAME_LENGTH);
            }
            /*Delete basic backup*/
            else if ((IBSI_DIR_DB_BASIC == db_type) &&
                   (ERR_IS_OK(strcmp_s(db_name,
                   IBSI_MAX_FILE_NAME_LENGTH,
                   (const char *)f_db_name.basic_backup_db,
                   (int *)&str_diff)) &&
                   (!str_diff)) &&
                   (f_dir_db_new))
            {
                DB_DIR_DelSegList((void **)&f_dir_db_new);
                memset_s((void *)f_db_name.basic_backup_db, IBSI_MAX_FILE_NAME_LENGTH, 0, IBSI_MAX_FILE_NAME_LENGTH);
            }
        }

        /* Unlock here */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem_db_list_access))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));
        }

    }

Exit:
    DB_LOG_FN_EXIT(is_notify);
    return (is_notify);
}

char *DB_DIR_GetDBPath(void)
{
    return f_db_path;
}

static void AddSegData(void *add_node, void **list_head)
{
    DB_GENERIC_LIST **head = NULL;

    DB_DECLARE_FUNCTION("AddSegData");
    DB_LOG_FN_ENTRY();

    for (head = (DB_GENERIC_LIST **)list_head; *head; head = &((*head)->next));
    *(head) = add_node;

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
}

void DB_DIR_DelSegList(void **list_head)
{
    DB_GENERIC_LIST **head, *node_del = NULL;

    DB_DECLARE_FUNCTION("DB_DIR_DelSegList");
    DB_LOG_FN_ENTRY();

    for (head = (DB_GENERIC_LIST **)list_head; *head; )
    {
        node_del = *head;
        *head = node_del->next;
        DP_FREE(node_del);
        node_del = NULL;
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
}


static SYSTEM_STATUS OpenDirDB(
                sqlite3** db_handle,
                const char* db_filename)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("OpenDirDB");
    DB_LOG_FN_ENTRY();

    if (SQLITE_OK != DP_SQLITE3_SQLITE3_OPEN_V2(
                    (const char *)db_filename,
                    db_handle,
                    SQLITE_OPEN_READONLY,
                    DP_DB_VFX_IDENTIFIER))
    {
        DB_LOG_FATAL(("Failed to open the database : %s reason [%s] ",
        db_filename, sqlite3_errmsg(*db_handle)));
    }
    else
    {
        DB_LOG_INFO1(("DB File Opened Successfully %s", db_filename));
        status = DP_API_STATUS_OK;
    }

    DB_LOG_FN_EXIT(status);
    return(status);
}

static SYSTEM_STATUS CloseDirDB(
                sqlite3 *db_handle)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;

    DB_DECLARE_FUNCTION("CloseDirDB");
    DB_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = DPUTIL_SQLITE3_CLOSE_V2(db_handle)))
    {
        DB_LOG_WARN(("sqlite3_close(handle: 0x%08x) return 0x%08X" \
                    "!!! Ignoring error [0x%08X] !!! possible SQLite handle leak",
                    db_handle, sqlite_status, sqlite_status));
    }
    else
    {
        db_handle = NULL;
        DB_LOG_INFO1(("DB File Closed Successfully"));
        status = DP_API_STATUS_OK;
    }

    DB_LOG_FN_EXIT(status);
    return(status);
}

static SYSTEM_STATUS GetDirDBRecords(sqlite3 *db_handle, IBSI_DIR_DB_TYPE dir_db_type)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char *          sqlite_message = NULL;

    DB_DECLARE_FUNCTION("GetDirDBRecords");
    DB_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(db_handle,
                                    DB_QUERY_DIRECTORY_DB_INFO,
                                    GetDirDBFieldsClbk,
                                    &dir_db_type,
                                    &sqlite_message)))
    {
        DB_LOG_FATAL(("Execute SQL Query Failed[%x]", sqlite_status));
    }
    else
    {
        DB_LOG_INFO1(("Executed SQL Query Successfully"));
        status = DP_API_STATUS_OK;
    }

    sqlite3_free(sqlite_message);
    DB_LOG_FN_EXIT(status);
    return(status);
}

static int GetDirDBFieldsClbk (
                            void *pArg,
                            int argc,
                            char **argv,
                            char **azColName)
{
    DB_DIRECTORY_DB_RECORD_LIST     *new_record = NULL;
    USHORT                          sqlite_cb_status = SQLITE_OK;
    USHORT                          column_index = 0;
    int                             no_of_columns = argc;
    IBSI_DIR_DB_TYPE *dir_db_type = (IBSI_DIR_DB_TYPE *)pArg;

    DB_DECLARE_FUNCTION("GetDirDBFieldsClbk");
    DB_LOG_FN_ENTRY();

    if (NULL == (new_record = CreateAndInitDBNode()))
    {
        DB_LOG_FATAL(("GetDirDBFieldsClbk Create Node Failed\n"));
        sqlite_cb_status = SQLITE_ERROR;
        DB_LOG_FN_EXIT(sqlite_cb_status);
        return(sqlite_cb_status);
    }

    new_record->next = NULL;
    for(column_index = 0; column_index < no_of_columns; column_index++)
    {
        if (argv[column_index] == NULL)
        {
            continue;
        }
        switch(column_index)
        {
        case DIRECTORY_DB_FIELD_INDEX_VERSION:
            new_record->db_dir_record.version = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_SIZE:
            new_record->db_dir_record.size = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_COMPRESSED_SIZE:
            new_record->db_dir_record.compressed_size = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_START_DATE_TIME:
            new_record->db_dir_record.start_date_time = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_END_DATE_TIME:
            new_record->db_dir_record.end_date_time = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_FILENAME:
            strcpy_s(new_record->db_dir_record.filename, IBSI_MAX_FILE_NAME_LENGTH, (const char *)argv[column_index]);

            break;

        case DIRECTORY_DB_FIELD_INDEX_MODEL_ID:
            new_record->db_dir_record.model_id = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_USAGE:
            new_record->db_dir_record.usage = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_KEY_START:
            new_record->db_dir_record.key_start = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_KEY_END:
            new_record->db_dir_record.key_end = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_SCHEMA_VERSION:
            new_record->db_dir_record.schema_version = strtoul(argv[column_index],0,10);
            break;

        case DIRECTORY_DB_FIELD_INDEX_LANG:
            if(strnlen_s(argv[column_index],3))
            {/*ISO639's lang[] does not have space for '\0'*/
                new_record->db_dir_record.lang.lang[0]=(UBYTE)argv[column_index][0];
                new_record->db_dir_record.lang.lang[1]=(UBYTE)argv[column_index][1];
                new_record->db_dir_record.lang.lang[2]=(UBYTE)argv[column_index][2];
            }
            break;

        case DIRECTORY_DB_FIELD_INDEX_CHAR_SET:
            new_record->db_dir_record.char_set= strtoul(argv[column_index],0,10);
            break;

        default:
            break;
        }
    }

    if (*dir_db_type == GetDirDbType((UBYTE)new_record->db_dir_record.usage))
    {
        AddSegData((void *)new_record, (void **)&f_dir_db_temp);
    }
    else
    {
        DP_FREE(new_record);
        new_record = NULL;
    }

    DB_LOG_FN_EXIT(sqlite_cb_status);
    return(sqlite_cb_status);
}

static DB_DIRECTORY_DB_RECORD_LIST *CreateAndInitDBNode(void)
{
    DB_DIRECTORY_DB_RECORD_LIST *new_dir_db_record = NULL;

    DB_DECLARE_FUNCTION("CreateAndInitDBNode");
    DB_LOG_FN_ENTRY();

    new_dir_db_record = (DB_DIRECTORY_DB_RECORD_LIST *) DP_Malloc(sizeof (DB_DIRECTORY_DB_RECORD_LIST));
    if (new_dir_db_record)
    {
        memset_s((void *)new_dir_db_record, sizeof (DB_DIRECTORY_DB_RECORD_LIST), 0, sizeof (DB_DIRECTORY_DB_RECORD_LIST));
    }
    else
    {
        DB_LOG_FATAL(("Memory Allocation Failed\n"));
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return (new_dir_db_record);
}

static void UpdateDBName(const char *db_name, char *db_name_update)
{
    DB_DECLARE_FUNCTION("UpdateDBName");

    memset_s((void *)db_name_update, IBSI_MAX_FILE_NAME_LENGTH, 0, IBSI_MAX_FILE_NAME_LENGTH);

    #ifdef ENABLE_SAFEC_LIB_SUPPORT
    if (EOK != strcpy_s((char *)db_name_update, IBSI_MAX_FILE_NAME_LENGTH, db_name))
    #else
    if (NULL == strncpy((char *)db_name_update, db_name, IBSI_MAX_FILE_NAME_LENGTH))
    #endif
    {
        DB_LOG_ERROR(("strcpy_s failed for file name!!"));
    }

}

static void SetMasterDirDB(const char *db_name, IBSI_DIR_DB_TYPE db_type)
{
    SYSTEM_STATUS  status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("SetMasterDirDB");
    DB_LOG_FN_ENTRY();

    DB_LOG_INFO1(("START: DIR DB[%0x] RMD DB[%0x] NEW DIR DB[%0x] NEW RMD DB[%0x] TEMP DB[%0x]",
                f_dir_db, f_dir_db_rmd, f_dir_db_new, f_dir_db_rmd_new, f_dir_db_temp));

    /* Lock here */

    if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_db_list_access))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        return;
    }

    if(IBSI_DIR_DB_BASIC == db_type)
    {
        /* Only at box boot-up */
        if(NULL == f_dir_db)
        {
            f_dir_db = f_dir_db_temp;
            f_dir_db_new = NULL;
            UpdateDBName(db_name, f_db_name.basic_master_db);
        }
        else
        {
            if(NULL == f_dir_db_new)
            {
                f_dir_db_new = f_dir_db_temp;
                CompareAndUpdateDirDBCache(&f_dir_db, &f_dir_db_new);
            }
            else
            {
                CompareAndUpdateDirDBCache(&f_dir_db_new, &f_dir_db_temp);
                DB_DIR_DelSegList((void **)&f_dir_db_new);
                f_dir_db_new = f_dir_db_temp;
            }
            UpdateDBName(db_name, f_db_name.basic_backup_db);
        }
    }
    else if(IBSI_DIR_DB_RMD == db_type)
    {
        /* Only at box boot-up */
        if(NULL == f_dir_db_rmd)
        {
            f_dir_db_rmd = f_dir_db_temp;
            f_dir_db_rmd_new = NULL;
            UpdateDBName(db_name, f_db_name.rmd_master_db);
        }
        else
        {
            if(NULL == f_dir_db_rmd_new)
            {
                f_dir_db_rmd_new = f_dir_db_temp;
                CompareAndUpdateDirDBCache(&f_dir_db_rmd, &f_dir_db_rmd_new);
            }
            else
            {
                CompareAndUpdateDirDBCache(&f_dir_db_rmd_new, &f_dir_db_temp);
                DB_DIR_DelSegList((void **)&f_dir_db_rmd_new);

                /* Update DB Reference */
                f_dir_db_rmd_new = f_dir_db_temp;
            }
                /* Update New DB Name */
            UpdateDBName(db_name, f_db_name.rmd_backup_db);
        }

    }
    else
    {
        DB_LOG_FATAL(("Unsupported db_type=%d\n", db_type));
    }

    /* Now, All done - So reset f_dir_db_temp */
    f_dir_db_temp = NULL;

    /* Unlock here */
    if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem_db_list_access))))
    {
        DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));
    }

    DB_LOG_INFO1(("END: DIR DB[%0x] RMD DB[%0x] NEW DIR DB[%0x] NEW RMD DB[%0x] TEMP DB[%0x]",
                f_dir_db, f_dir_db_rmd, f_dir_db_new, f_dir_db_rmd_new, f_dir_db_temp));

    PrintDirDB(&f_dir_db);

    PrintDirDB(&f_dir_db_rmd);

}


static DB_DIRECTORY_DB_RECORD_LIST **GetMasterDirDB(void)
{
    DB_DIRECTORY_DB_RECORD_LIST **dir_db_info_list = NULL;

    (NULL != f_dir_db_new)?\
    (dir_db_info_list = &f_dir_db_new):\
    (dir_db_info_list = &f_dir_db);

    return dir_db_info_list;
}

static DB_DIRECTORY_DB_RECORD_LIST **GetMasterRMDDirDB(void)
{
    DB_DIRECTORY_DB_RECORD_LIST **dir_db_info_list = NULL;

    (NULL != f_dir_db_rmd_new)?\
    (dir_db_info_list = &f_dir_db_rmd_new):\
    (dir_db_info_list = &f_dir_db_rmd);

    return dir_db_info_list;
}


static void CompareAndUpdateDirDBCache(DB_DIRECTORY_DB_RECORD_LIST **old_cache,
                                DB_DIRECTORY_DB_RECORD_LIST **new_cache)
{
    DB_DIRECTORY_DB_RECORD_LIST **temp_old_cache = NULL;
    int str_diff = EOK;

    DB_DECLARE_FUNCTION("CompareAndUpdateDirDBCache");

    for (; *new_cache; new_cache = &((*new_cache)->next))
    {
        for (temp_old_cache = old_cache; *temp_old_cache;
            temp_old_cache = &((*temp_old_cache)->next))
        {
            if (ERR_IS_OK(strcmp_s((const char *)(*temp_old_cache)->db_dir_record.filename,
                IBSI_MAX_FILE_NAME_LENGTH,
                (const char *)(*new_cache)->db_dir_record.filename,
                (int *)&str_diff)) &&
                (!str_diff) &&
                ((*temp_old_cache)->db_dir_record.version ==\
                (*new_cache)->db_dir_record.version))
            {
                if ((*temp_old_cache)->db_dir_record.is_downloaded)
                {
                    (*new_cache)->db_dir_record.is_downloaded = TRUE;
                    DB_LOG_INFO1 (("Already DB:[%s] is downloaded",
                                    (*temp_old_cache)->db_dir_record.filename ));
                }
                break;
            }
        }
    }
}

static IBSI_DIR_DB_TYPE GetDirDbType(UBYTE db_usage_type)
{
    IBSI_DIR_DB_TYPE dir_db_type = 0;
    int idx = 0;
    USHORT supported_usage_types[] = {
                        BASIC_SERVICE_SEQ_DB,
                        BASIC_EVENT_DB,
                        BASIC_EVENT_STRING_DB,
                        RMD_GROUP_DB,
                        BASIC_STATIC_STRING_DB,
                        RMD_SEG_DB,
                        RMD_STRING_DB,
                        RMD_ENC_SEG_DB,
                        RMD_GROUP_STRING_DB,
                        RMD_GROUP_SERVICE_DB,
                        DB_USAGE_TYPE_UNDEFINED
                    };

    DB_DECLARE_FUNCTION("GetDirDbType");
    DB_LOG_FN_ENTRY();

    for (idx = 0; supported_usage_types[idx] != DB_USAGE_TYPE_UNDEFINED; idx++)
    {
        if (db_usage_type == (db_usage_type & supported_usage_types[idx]))
        {
            dir_db_type = GET_DIR_DB_TYPE(supported_usage_types[idx]);
            break;
        }
    }

    DB_LOG_INFO1(("GetDirDbType Type: %d", dir_db_type));

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return dir_db_type;
}

static void PrintDirDB(DB_DIRECTORY_DB_RECORD_LIST **list)
{
#ifdef _DEBUG
    DB_DIRECTORY_DB_RECORD_LIST **head = NULL;

    DB_LOG_INFO1(("DIR DB INFO"));

    for (head = list; *head; head = &((*head)->next))
    {
        DB_LOG_INFO1(("RECORD=> V[%u]S[%u]CS[%u]SD[%u]ED[%u]F[%s]M[%u]UT[%u]KS[%u]KE[%u]SV[%d]CS[%d]D[%d]",
                (*head)->db_dir_record.version,
                (*head)->db_dir_record.size,
                (*head)->db_dir_record.compressed_size,
                (*head)->db_dir_record.start_date_time,
                (*head)->db_dir_record.end_date_time,
                ((*head)->db_dir_record.filename != NULL )?(*head)->db_dir_record.filename:"NULL",
                (*head)->db_dir_record.model_id,
                (*head)->db_dir_record.usage,
                (*head)->db_dir_record.key_start,
                (*head)->db_dir_record.key_end,
                (*head)->db_dir_record.schema_version,
                (*head)->db_dir_record.char_set,
                (*head)->db_dir_record.is_downloaded));
    }
#endif /* _DEBUG */
}
