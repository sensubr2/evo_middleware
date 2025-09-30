#ifndef _DB_DIRECTORY_CACHE_H_
#define _DB_DIRECTORY_CACHE_H_

/* CMCF Includes */
#include "system_common.h"
#include "sqlite3.h"

/* General Includes */
#include "type.h"

/*API Includes*/
#include "apitype.h"

/* EMD includes */
#include "db_client_api.h"

#include "ibsi.h"

/* DB Constants */
#define INVALID_ID                  (-1)

#define GET_DIR_DB_TYPE(db_usage_type) (db_usage_type >> 8) & 0x00FF

#define DIR_USAGE_TYPE_BASIC_START      (1)
#define DIR_USAGE_TYPE_BASIC_END        (49)
#define DIR_USAGE_TYPE_RMD_START        (50)
#define DIR_USAGE_TYPE_RMD_END          (99)

/*maps to Directory tables 'd_usage' field*/
#define DIRECTORY_DB_USAGE_TYPE_SERVICE_SEQ         (1)
#define DIRECTORY_DB_USAGE_TYPE_EVENT_DB            (2)
#define DIRECTORY_DB_USAGE_TYPE_EVENT_STRING_DB     (3)
#define DIRECTORY_DB_USAGE_TYPE_GROUP_DB            (53)
#define DIRECTORY_DB_USAGE_TYPE_STATIC_STRING       (8)
#define DIRECTORY_DB_USAGE_TYPE_RMD_DB              (50)
#define DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB       (51)
#define DIRECTORY_DB_USAGE_TYPE_ENC                 (52)
#define DIRECTORY_DB_USAGE_TYPE_GROUP_STRING_DB     (54)
#define DIRECTORY_DB_USAGE_TYPE_SERVICE_DB          (55)

/* 1st byte: dir_db_type from enum "IBSI_DIR_DB_TYPE" &
   2nd byte: d_usage field from Directory DBs */
typedef enum _DB_USAGE_TYPE_
{
    BASIC_SERVICE_SEQ_DB = 0x0001,
    BASIC_EVENT_DB = 0x0002,
    BASIC_EVENT_STRING_DB = 0x0003,
    RMD_GROUP_DB = 0x0135,
    BASIC_STATIC_STRING_DB = 0x0008,
    RMD_SEG_DB = 0x0132,
    RMD_STRING_DB = 0x0133,
    RMD_ENC_SEG_DB = 0x0134,
    RMD_GROUP_STRING_DB = 0x0136,
    RMD_GROUP_SERVICE_DB = 0x0137,

    DB_USAGE_TYPE_UNDEFINED = 0xFFFF
}DB_USAGE_TYPE;

/*!
 *  \brief DB Segment Info List
 */
typedef struct _DB_SEG_INFO_
{
    struct _DB_SEG_INFO_ *next;
    char file_name[IBSI_MAX_FILE_NAME_LENGTH];
    uint32_t seg_start_time;
    uint32_t st_time_offset;
    uint32_t end_time_offset;
    uint32_t day_offset;
    int      seg_num;
    int      total_segs;
    BOOLEAN  downloaded;
}DB_SEG_INFO;

typedef enum _DB_SEG_SEARCH_CRITERIA_
{
    DB_DIR_SEARCH_BY_KEYHANDLE = 0,
    DB_DIR_SEARCH_BY_DATE,
    DB_DIR_SEARCH_BY_SEG_NUM,
    DB_DIR_SEARCH_MAX
}DB_DIR_SEARCH_CRITERIA;

#define DB_DIR_SEARCH_ALL_SEGMENTS -1

typedef struct _DB_DIR_SEARCH_PARAMS_
{
    DB_DIR_SEARCH_CRITERIA criteria;
    uint32_t search_input;
    uint32_t evt_end_time; /* Required for search based on date */
    uint32_t db_type;   /*Service seq, event, event_string etc.*/
    int      db_seg_num;/*search upto this DB segment number.
                                            *pass 'DB_DIR_SEARCH_IN_ALL_SEGMENTS'
                                            *to search in all segments.
                                            */
}DB_DIR_SEARCH_PARAMS;

/******************************************************************************
 *  Function Name : DB_DIR_ParseDirDBAndCacheInfo
 *****************************************************************************/
 /*!
 *  \brief            Parse Directory Db and cache the contents
 *
 *  \param[in]        dir_db_name - Directory DB filename.
 *                    dir_db_path - Directory DB path.
 *                    db_type - Directory DB type
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DB_DIR_ParseDirDBAndCacheInfo (const char *dir_db_name,
                                                const char *dir_db_path,
                                                IBSI_DIR_DB_TYPE db_type);

/******************************************************************************
 *  Function Name : DB_DIR_GetSegmentNumberUsingStartTime
 *****************************************************************************/
 /*!
 *  \brief            Get Segment number for the given start time and
 *                    file type/usage
 *
 *  \param[in]        start_date_time - start date time to be searched for in
 *                                 the Directory DB cache list.
 *  \param[in]        file_type - File type (d_usage field in directory DB).
 *  \param[out]       seg_num - Segment number of the requested DB type
                                (Eg:- event-segment, eng-strings-segment, etc.).
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DB_DIR_GetSegmentNumberUsingStartTime(uint32_t start_date_time,
                                               uint32_t evt_end_time,
                                               uint32_t file_type,
                                               int *seg_num);

/******************************************************************************
 *  Function Name : DB_DIR_GetDateTimeUsingSegmentNumber
 *****************************************************************************/
 /*!
 *  \brief            Get start and end date for the given segment number and
 *                    file type/usage
 *
 *  \param[in]       file_type - File type (d_usage field in directory DB).
 *  \param[in]        seg_num - Segment number of the requested DB type
                                (Eg:- event-segment, eng-strings-segment, etc.).
 *  \param[out]       start_date_time - start date time of the requested 
 *                      DB type's segment number
 *  \param[out]       end_date_time - end date time of the requested 
 *                      DB type's segment number                                
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DB_DIR_GetDateTimeUsingSegmentNumber(uint32_t file_type, 
                                                int seg_num,
                                                uint32_t *start_date_time, 
                                                uint32_t *end_date_time);

/******************************************************************************
 *  Function Name : DB_DIR_FindSegment
 *****************************************************************************/
 /*!
 *  \brief            Get Segment info for the given search params.
 *
 *  \param[in]        params - key handle  Or Date to be searched for in
 *                                 the Directory DB cache list for the given db_type(d_usage field in directory DB)
 *  \param[out]       *db_seg_info - DB_SEG_INFO of the requested DB type
                                (Eg:- event-segment, eng-strings-segment, etc.).
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DB_DIR_FindSegment(DB_DIR_SEARCH_PARAMS *params, DB_SEG_INFO *db_seg_info);

/******************************************************************************
 *  Function Name : DB_DIR_GetSegmentInfo
 *****************************************************************************/
 /*!
 *  \brief            Get Segment Info for the given broadcast start time &
 *                    end time
 *
 *  \param[in]        start_time - Start time in Epoch.
 *  \param[in]        end_time - End time in Epoch.
 *  \param[out]       db_seg_info_list - List of details segment start time,
 *                    start time offset, end time offset, day offset & seg no.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DB_DIR_GetSegmentInfo(uint32_t start_time,
                                            uint32_t end_time,
                                            DB_SEG_INFO **db_seg_info_list);

/******************************************************************************
*  Function Name : DB_DIR_GetSegmentNameList
*****************************************************************************/
/*!
*  \brief        To get the list of db name for requested db usage type
*
*  \param[in]    db_usage_type  - Type of usage in dir db
*                                 ( Eg: Event, Service Seq, etc.,)
*                **db_name_list - Pointer to get the list of db names
*
*  \return       Returns the status of the request as SYSTEM_STATUS.
*                Possible values are
*                DP_API_STATUS_OK - Request executed successfully.
*                DP_API_STATUS_XXX - For respective error / warning.
*
*****************************************************************************/
SYSTEM_STATUS DB_DIR_GetSegmentNameList(USHORT db_usage_type,
                                     UBYTE **db_name_list);

/******************************************************************************
*  Function Name : DB_DIR_GetSegmentCount
*****************************************************************************/
/*!
*  \brief       To get the total no of db for requested db usage type
*
*  \param[in]   db_usage_type - Type of usage in dir db
*               ( Eg: Event, Service Seq, etc.,)
*
*  \return      Returns the total no of dbs available in dir db
*               for requested db usage type
*
*****************************************************************************/
USHORT DB_DIR_GetSegmentCount(USHORT db_usage_type);

/******************************************************************************
*  Function Name : DB_DIR_GetSegmentCountAll
*****************************************************************************/
/*!
*  \brief       To get the total no of db, both downloaded and non-downloaded,
                for requested db usage type
*
*  \param[in]   db_usage_type - Type of usage in dir db
*               ( Eg: Event, Service Seq, etc.,)
*
*  \return      Returns the total no of dbs available in dir db
*               for requested db usage type
*
*****************************************************************************/
USHORT DB_DIR_GetSegmentCountAll(USHORT db_usage_type);

/******************************************************************************
*  Function Name : DB_DIR_MapSourceDBValueToDBUsageType
*****************************************************************************/
/*!
*  \brief       To get db usage from mask
*
*  \param[in]   source_db - db type
*  \param[out]  db_usage_type - usage type
*
*  \return      Returns the total no of dbs available in dir db
*               for requested db usage type
*
*****************************************************************************/
SYSTEM_STATUS DB_DIR_MapSourceDBValueToDBUsageType(
                                DBC_IBSI_SOURCE_DB_MASK source_db,
                                USHORT *db_usage_type);

/******************************************************************************
*  Function Name : DB_DIR_GetSegmentAliasName
*****************************************************************************/
/*!
*  \brief       To get the segment alias name
*
*  \param[in]   source_db - db type
*  \param[in]   db_index - segment index
*  \param[out]  db_prefix_name - prefix name
*
*  \return      Returns the total no of dbs available in dir db
*               for requested db usage type
*
*****************************************************************************/
SYSTEM_STATUS DB_DIR_GetSegmentAliasName(DBC_IBSI_SOURCE_DB_MASK source_db,
                    USHORT db_index, UBYTE *db_prefix_name);

/******************************************************************************
*  Function Name : DB_DIR_UpdateSegmentDownloadStatus
*****************************************************************************/
/*!
*  \brief              To update downloaded segment status in dir cache record
*
*  \param[in]     db_file_name - segment file name
*
*  \return           Returns the status of the request as SYSTEM_STATUS.
*                       Possible values are
*                       DP_API_STATUS_OK - Request executed successfully.
*                       DP_API_STATUS_XXX - For respective error / warning.
*
*****************************************************************************/
SYSTEM_STATUS DB_DIR_UpdateSegmentDownloadStatus(char *db_file_name);

/******************************************************************************
*  Function Name : DB_DIR_UpdateMasterDirDB
*****************************************************************************/
/*!
*  \brief            To flush the old dir db cache and update latest dir db cache info in master dir db
*
*  \param[in]        db_name - Name of DB
*                    db_type - Directory DB type
*
*  \return           Returns the status of the request as SYSTEM_STATUS.
*                       Possible values are
*                       DP_API_STATUS_OK - Request executed successfully.
*                       DP_API_STATUS_XXX - For respective error / warning.
*
*****************************************************************************/
SYSTEM_STATUS DB_DIR_UpdateMasterDirDB(const char *db_name, IBSI_DIR_DB_TYPE db_type);

/******************************************************************************
*  Function Name : DB_DIR_GetDBPath
*****************************************************************************/
/*!
*  \brief              To get db downloaded path
*
*  \return           Returns db path.
*
*****************************************************************************/
char *DB_DIR_GetDBPath(void);

/******************************************************************************
*  Function Name : DB_DIR_IsRequiredToNotifyClient
*****************************************************************************/
/*!
*  \brief            To check whether the client needs to be notified
*                    about db updates or not
*
*  \param[in]        db_name - Name of the notified DB
*                    db_type - Directory DB type
*
*  \return           Returns the status of the request as SYSTEM_STATUS.
*                       Possible values are
*                       DP_API_STATUS_OK - Request executed successfully.
*                       DP_API_STATUS_XXX - For respective error / warning.
*
*****************************************************************************/
BOOLEAN DB_DIR_IsRequiredToNotifyClient(const char *db_name, IBSI_DIR_DB_TYPE db_type);

/******************************************************************************
*  Function Name : DB_DIR_DelSegList
*****************************************************************************/
/*!
*  \brief           To delete segment list in dir cache record
*
*  \param[in]       list_head -
*
*****************************************************************************/
void DB_DIR_DelSegList(void **list_head);

SYSTEM_STATUS DB_DIR_GetSegmentInfoFromStartTime(uint32_t start_date_time,
                                            uint32_t file_type,
                                            int *seg_num,
                                            uint32_t *start_time);

#endif

