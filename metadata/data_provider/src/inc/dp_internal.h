/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data Provider  - Database header file
*  File Name           : dp_internal.h
*  Author              : D.G.Patel
*  Creation Date       : 10-Dec-2013
*
*  Description         : Common data types, prototypes, enums, structs for DB
*
******************************************************************************/
#ifndef _DP_INTERNAL_H_
#define _DP_INTERNAL_H_

/* ANSI includes */
#include <stdint.h>
#include <stdbool.h>

/* General includes */
#include "sqlite3.h"
#include "type.h"
#include "apitype.h"
#include "system_common.h"
#include "vws_mem.h"
#include "dp_api.h"
#include "dp_mem.h"

/* CMCF Includes */
#include "systemstring.h"

/* General defines */
#define MAKE_DEFINE_AS_STRING(x)    #x
#define GET_STRING_FROM_INTEGER(x)  MAKE_DEFINE_AS_STRING(x)
#define DVB_PREFIX(A) (UBYTE)( (((UBYTE)A>(UBYTE)0x1F) && ((UBYTE)A != (UBYTE)0x9F)) ?(UBYTE)0:(UBYTE)A)

/* DB Constants */
#define DP_DB_EXTENSION             (".db")
#define DP_DB_VFX_IDENTIFIER        ("unix")
#define DP_DB_FOLDER_PATH           ((const char *)g_dp_configurations.folder_path)
#define DP_JOURNAL_MODE_OFF         ("OFF")

#define DP_POSTER_QUERY_PREFIX      "http://127.0.0.1:80/Assets/"


/* Maximum length of thread name defined in cfg file */
#define DP_MAX_THREAD_NAME_LENGTH    (24)
#define DP_DB_FOLDER_PATH_LEN        (64)
#define DP_JOURNAL_MODE_LEN          (9)
#ifdef ENABLE_FEATURE_ENC
#define ENC_POSTER_PREFIX_URL_LEN    (32)
#endif
#define DP_JOURNAL_MODE_QUERY_LEN    (32)
#define DP_AUTO_CHECKPOINT_QUERY_LEN (64)
#define DP_HTTP_ALIAS_NAME_LEN       (32)
#define DP_HTTP_IP_ADDR_MAX_LEN      (20)

#define DP_ISO8859_9_PREFIX          (0x05)
#define DP_UNICODE_PREFIX            (0x11)
#define DP_UTF8_PREFIX               (0x15)
#define DP_UTF8_PREFIX_LEN           (1U)
#define DP_INVALID_PREFIX_LEN        (0U)
#define MAX_DB_STRING_LENGTH         (256)
    /* Invalid BOUQUET ID */
#define INVALID_BOUQUET_ID           (0xFFFF)


#define DP_GET_SERVICE_TRIPLET(on_id, ts_id, service_id) \
    ((((sqlite_int64)service_id << 32) & 0x0000FFFF00000000ULL) | \
    (((sqlite_int64)ts_id << 16) & 0x00000000FFFF0000ULL) | \
    (((sqlite_int64)on_id) & 0x000000000000FFFFULL))

#define DP_CREATE_EVENT_LOCATOR(on_id, ts_id, service_id, event_id) \
    ((((sqlite_int64)event_id << 48) & 0xFFFF000000000000ULL) | \
    (((sqlite_int64)service_id << 32) & 0x0000FFFF00000000ULL) | \
    (((sqlite_int64)ts_id << 16) & 0x00000000FFFF0000ULL) | \
    (((sqlite_int64)on_id) & 0x000000000000FFFFULL))

/* Gets the SERVICE_REF structure data from service triplet value */
#define DP_GET_SERVICE_REF(triplet, serv_ref) \
    serv_ref->original_network_id = (triplet & 0x000000000000FFFFLL);\
    serv_ref->transport_stream_id = ((triplet & 0x00000000FFFF0000LL)>>16);\
    serv_ref->service_id = ((triplet & 0x0000FFFF00000000LL)>>32);

/* Gets the DVB_EVENT_REF structure data from event triplet value */
#define DP_GET_EVENT_REF(triplet, event_ref) \
    event_ref->original_network_id = (USHORT)(triplet & 0x000000000000FFFFLL);\
    event_ref->transport_stream_id = (USHORT)((triplet & 0x00000000FFFF0000LL) >> 16);\
    event_ref->service_id = (USHORT)((triplet & 0x0000FFFF00000000LL) >> 32);\
    event_ref->event_id = (USHORT)((triplet & 0xFFFF000000000000LL) >> 48);

/*
 * Handle syntax of unique handls is
 *  | 8 Bits - Prefix | 12 Bits - Unique Number | 12 Bits - Array Index |
 * Min & max value of unique number shall be 0x1 to 0xFFE.
 */
#define DP_CREATE_UNIQUE_HANDLE(handle, prefix, array_index) \
            g_dp_unique_handle_count = (0xFFE == g_dp_unique_handle_count) ? 0x1 : g_dp_unique_handle_count + 1; \
            (handle) = (((prefix & 0xFF) << 24) | ((g_dp_unique_handle_count & 0xFFF) << 12) | (array_index & 0xFFF))

#define DP_GET_ARRAY_INDEX_FROM_HANDLE(handle) \
            (handle & 0xFFF)

#define DP_COPY_EVENT_NAME(dest, src) \
            memcpy(dest, src, (EPGE_NV_MAX_EVENT_NAME_SIZE + 1));\
            dest[EPGE_NV_MAX_EVENT_NAME_SIZE] = '\0';

#define DP_GET_JOURNAL_MODE_QUERY(statement) \
            snprintf(statement, DP_JOURNAL_MODE_QUERY_LEN, "PRAGMA journal_mode=%s;", \
                                        (const char *)g_dp_configurations.pragma_journal_mode);

/* Network Live Pause/Restart/CatchUp/Recordable Bits format
 * |  xxxx  |    x      |     xxx             |    x     |   x        |   x       |     x        |   xx     |     xx    |
 *  reserved   isNLP      restartAvail    isSideload  isRestart  isnPVR  isCatchUp  playable  recordable
 */

#define DP_BIT_MASK_RECORDABLE              (0x03)
#define DP_BIT_MASK_CATCHUP                 (0x10)
#define DP_BIT_MASK_NPVR                    (0x20)
#define DP_BIT_MASK_RESTARTABLE             (0x40)
#define DP_BIT_MASK_NLP                     (0x08)

/*
 * MAX length for the CMDC service ID needs to be defined.
 * Till then using the value 50 as MAX
 */
#define DP_MAX_CMDC_SERVICE_ID_LENGTH       (50)

/*
 * ContentID is not available in basic metadata for non-series content.
 * So when not available use below logic to form ContentId using service sequence
 * handle & event id
 */
#define DP_GENERATE_CONTENT_ID(srv_handle, event_id, content_identifier) \
    content_identifier = (srv_handle << 19) | (event_id & 0xFFFF);

extern uint16_t g_dp_unique_handle_count;

#ifdef ENABLE_DP_FILE_SERVER
typedef struct _DP_HTTP_SERVER_CONFIG
{
    bool            valid;                          /* Validity */
    char            abs_path[DP_DB_FOLDER_PATH_LEN]; /* Absolute path */
    char            alias[DP_HTTP_ALIAS_NAME_LEN];  /* Alias name */
    char            ip_address[DP_HTTP_IP_ADDR_MAX_LEN]; /* IP Address */
    uint32_t        port_number;                        /* Port Number */

}DP_HTTP_SERVER_CONFIG;
#endif /*ENABLE_DP_FILE_SERVER*/

/* EMD configuration paramaters */
typedef struct _DP_CONFIGURATIONS
{
    uint16_t                bouquet_id;             /* Bouquet ID */
    bool                    process_new_table;      /* Status of new table process */
    DP_API_NETWORK_CONFIG   network_scan;           /* Network scan status */
    DP_API_STRING_FORMAT    db_string_format;       /* Identifies the string encoding to be used */
                                                    /* Presently it supports only DP_STRING_FORMAT_UTF8 = 2*/
    char                    folder_path[DP_DB_FOLDER_PATH_LEN]; /* Folder path for RAM db files */
    char                    presist_folder_path[DP_DB_FOLDER_PATH_LEN]; /* Folder path for Planner and signup db files with EXT2 support */
    ISO639                  si_language;            /* SI Language currently selected */
    uint32_t                default_string;         /* To add the default string for the service name */
    char                    pragma_journal_mode[DP_JOURNAL_MODE_LEN]; /* Journal Mode Pragma */
    bool                    handle_control_chars;   /* whether to handle control characters while storing into db or not */
    bool                    remove_control_chars;   /* whether to remove control characters while forming json */
#ifdef ENABLE_DP_FILE_SERVER
    DP_HTTP_SERVER_CONFIG   http_server_config;     /* HTTP Server Config */
#endif /*ENABLE_DP_FILE_SERVER*/

#ifdef ENABLE_EPG_ADS_SUPPORT
    char                    ads_prefix[DP_HTTP_ALIAS_NAME_LEN]; /*ADS Prefix */
#endif /* ENABLE_EPG_ADS_SUPPORT */

#ifdef ENABLE_FEATURE_ENC
    char       enc_poster_prefix_path[ENC_POSTER_PREFIX_URL_LEN];
#endif /* ENABLE_FEATURE_ENC */

} DP_CONFIGURATIONS;

extern DP_CONFIGURATIONS g_dp_configurations;

uint32_t DP_API_GetMilliSeconds(void);

BOOLEAN DPUTIL_SearchLastStr(char *sql_query, char *search_str);

BOOLEAN DPUTIL_RemoveLastStr(char *sql_query, char *remove_str);

BOOLEAN DPUTIL_IsEventExpired(NDS_TIME *event_start_time, ULONG event_duration);

LONG DPUTIL_GetTimeDiff(NDS_TIME time1, NDS_TIME time2);

SYSTEM_STATUS DPUTIL_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                          UBYTE               *buffer,
                                          ULONG               buffer_len,
                                          ULONG               *actual_len);

STATUS DPUTIL_ConvertDVBToUTF8(const uint8_t   *src,
                        uint16_t        src_length,
                        uint8_t         *dest,
                        uint16_t        dest_buffer_length,
                        uint32_t           *dest_actual_length);


/******************************************************************************
 *  Function Name : DPUTIL_ConvertToDBString
 *****************************************************************************/
 /*!
 *  \brief            converts strings with 8859-9 and 10646-1 Character set
 *                    to UTF8/10646-1 format
 *
 *  \param[in_out]    string - constant charater string pointer
 *  \param[in_out]    string_len - Length of the string passed
 *  \param[in]        max_string_len - maximum buffer size
 *
 *  \return           Returns the status of the conversion as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    ERROR - Unknown error occurred.
 *
 *  \pre              string string if either 8859-9 or 10646-1 type
 *
 *  \post             then dest will be coverted to utf8/10646-1 else no change
 *
 *****************************************************************************/
STATUS DPUTIL_ConvertToDBString(UBYTE   *string,
                                USHORT  *string_len,
                                USHORT  max_string_len);
/******************************************************************************
 *  Function Name : DPUTIL_ConvertToDVBString
 *****************************************************************************/
 /*!
 *  \brief            Converts any string to DVB string format. If
 *                    UTF-8 configuration is enabled, then the string
 *                    will be converted to UTF-8 encoding and then to DVB.
 *
 *  \param[in_out]    string - constant charater string pointer
 *  \param[in_out]    string_len - Length of the string passed
 *  \param[in]        max_string_len - maximum buffer size
 *
 *  \return           Returns the status of the conversion as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    ERROR - Unknown error occurred.
 *
 *  \pre              string of any type
 *
 *  \post             Converted to DVB string format.
 *
 *****************************************************************************/

STATUS DPUTIL_ConvertToDVBString(UBYTE   *string,
                                 UBYTE   *out_string,
                                 USHORT  *string_len,
                                 USHORT  max_string_len);

/*
    Usage: Refer this macro in dp_util.c to know which are fns
    mapped. In general DP_SQLITE_TRACE_1 is to capture sqlite
    operations like open, close, prepare, finalize.
    DP_SQLITE_TRACE_2 is to capture sqlite operations which will
    be more in numbers like clear binding, reset.
    DP_SQLITE_TRACE_1_MEMDUMP will need some additional local
    changes to be done in sqlite3.c, refer dp_util.c. This will
    enable us to know how much memory is consumed by sqlite in
    each of its stages.
    You can copy paste the required defines down below this comment
    section to enable this debugging.

#define DP_SQLITE_TRACE_1
#define DP_SQLITE_TRACE_1_MEMDUMP
#define DP_SQLITE_TRACE_2
 */

#ifdef DP_SQLITE_TRACE_1
#define DP_SQLITE3_SQLITE3_OPEN_V2(filename,ppDb,flags,zVfs)     \
    DPUTIL_sqlite3_open_v2(__FILE__,__FUNCTION__,__LINE__,filename,ppDb,flags,zVfs)
#else
#define DP_SQLITE3_SQLITE3_OPEN_V2(filename,ppDb,flags,zVfs)     \
    sqlite3_open_v2(filename,ppDb,flags,zVfs)
#endif
int DPUTIL_sqlite3_open_v2(
                        char *file,
                        char *func,
                        int line,
                        const char *filename,
                        sqlite3 **ppDb,
                        int flags,
                        const char *zVfs);

#ifdef DP_SQLITE_TRACE_1
#define DPUTIL_SQLITE3_CLOSE_V2(db)     \
    DPUTIL_sqlite3_close_v2(__FILE__,__FUNCTION__,__LINE__,db)
#else
#define DPUTIL_SQLITE3_CLOSE_V2(db)     \
    sqlite3_close_v2(db)
#endif
int DPUTIL_sqlite3_close_v2(
                        char *file,
                        char *func,
                        int line,
                        sqlite3 *db);

#ifdef DP_SQLITE_TRACE_1
#define DP_SQLITE3_PREPARE_V2(db,zSql,nBytes,ppStmt,pzTail)     \
    DPUTIL_sqlite3_prepare_v2(__FILE__,__FUNCTION__,__LINE__,db,zSql,nBytes,ppStmt,pzTail)
#else
#define DP_SQLITE3_PREPARE_V2(db,zSql,nBytes,ppStmt,pzTail)     \
    sqlite3_prepare_v2(db,zSql,nBytes,ppStmt,pzTail)
#endif
int DPUTIL_sqlite3_prepare_v2(
                        char *file,
                        char *func,
                        int line,
                        sqlite3 *db,
                        const char *zSql,
                        int nBytes,
                        sqlite3_stmt **ppStmt,
                        const char **pzTail);

#ifdef DP_SQLITE_TRACE_1
#define DP_SQLITE3_FINALIZE(pStmt)     \
    DPUTIL_sqlite3_finalize(__FILE__,__FUNCTION__,__LINE__,pStmt)
#else
#define DP_SQLITE3_FINALIZE(pStmt)     \
    sqlite3_finalize(pStmt)
#endif
int DPUTIL_sqlite3_finalize(
                        char *file,
                        char *func,
                        int line,
                        sqlite3_stmt *pStmt);

#ifdef DP_SQLITE_TRACE_2
#define DP_SQLITE3_RESET(pStmt)     \
        DPUTIL_sqlite3_reset(__FILE__,__FUNCTION__,__LINE__,pStmt)
#else
#define DP_SQLITE3_RESET(pStmt)     \
        sqlite3_reset(pStmt)
#endif
int DPUTIL_sqlite3_reset(
                        char *file,
                        char *func,
                        int line,
                        sqlite3_stmt *pStmt);

#ifdef DP_SQLITE_TRACE_2
#define DP_SQLITE3_CLEAR_BINDINGS(pStmt)     \
            DPUTIL_sqlite3_clear_bindings(__FILE__,__FUNCTION__,__LINE__,pStmt)
#else
#define DP_SQLITE3_CLEAR_BINDINGS(pStmt)     \
            sqlite3_clear_bindings(pStmt)
#endif
int DPUTIL_sqlite3_clear_bindings(
                        char *file,
                        char *func,
                        int line,
                        sqlite3_stmt *pStmt);

void DPUTIL_RemoveDvbCharacter(char *in_str, char *out_str, USHORT *app_string_len);

uint32_t DP_UtilsGetHash(const char* string);

#endif /* _DP_INTERNAL_H_ */


