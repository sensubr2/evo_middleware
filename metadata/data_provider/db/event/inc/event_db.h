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
*  Project Name        : Core 4.5
*  Task/Module Name    : EMD
*  File Name           : event_db.h
*  Author              : Johnson J. & D. G. Patel
*  Creation Date       :
*
*  Description         : Compile time Configuration parameters to EMD evt schema
*
******************************************************************************/
#ifndef _EVENT_DB_INCLUDED_
#define _EVENT_DB_INCLUDED_

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"

/* Intermodule includes */
#include "sqlite3.h"
#include "api_cmm.h"
#include "database.h"
#include "crcommon.h"
#include "eitsc.h"
#include "cdb.h"
#include "cdbconfig.h"
#include "cdbevent.h"
#include "cdbcomn.h"

/* Intramodule includes */
#include "dp_db_event.h"

#ifndef EVENT_DB_QUERY_LENGTH
#define EVENT_DB_QUERY_LENGTH 512
#endif

/* Macro to build row ID from event start day, start time and EIT start day */
#define DBE_GET_ROWID_FROM_EVENT(service_reference, eit_start_day, event_start_day, event_start_time) \
        (unsigned long long)(( \
            DP_GET_SERVICE_TRIPLET( \
                service_reference->original_network_id, \
                service_reference->transport_stream_id, \
                service_reference->service_id) << 16) | \
                ((((event_start_day - eit_start_day) * 1440) + \
                (event_start_time / 60))&0xFF))

/* Get event time offset using EIT start day */
/* convertint to MJD 40587 measn -> default date MJD_01JAN1970 */
#define DBE_GET_EVENT_TIME_OFFSET(ansi_time, eit_start_day) \
        ( ((((ansi_time / 86400) + 40587) - eit_start_day) * 1440) + \
           ((ansi_time % 86400) / 60) )

/* Define the values in decimal so that same can be used in SQL query */
#define BIT_EVENT_FLAGS_FREE_CA_MODE_MASK                  (1)         /* 0x00000001 */
#define BIT_EVENT_FLAGS_CMDC_ADULT_MASK                    (2)         /* 0x00000002 */
#define BIT_EVENT_FLAGS_IS_RECORDABLE_MASK                 (12)        /* 0x0000000C */
#define BIT_EVENT_FLAGS_RESTART_AVAILABLE_MASK             (16)        /* 0x00000010 */
#define BIT_EVENT_FLAGS_CATCHUP_AVAILABLE_MASK             (32)        /* 0x00000020 */
#define BIT_EVENT_FLAGS_NPVR_AVAILABLE_MASK                (64)        /* 0x00000040 */
/* This flag is to indicate whether record/replay descriptor has been signalled or not in the EIT */
/* If MSB is set, then record/replay descriptor is available */
#define BIT_EVENT_FLAGS_RECORD_REPLAY_DESC_AVAILABLE_MASK  (2147483648) /* 0x80000000 */


#define BIT_EVENT_FLAGS_IS_RECORDABLE_SHIFT             (2)

/* Macro for number of bits in Nibble */
#define BITS_IN_A_NIBBLE            (4)

/* Macro to compute the event genre info from Main genre and sub genre */
#define COMPUTE_GENRE(main_genre, sub_genre) (((main_genre & 0x0F) << BITS_IN_A_NIBBLE) | (sub_genre & 0x0F))

#define MAX_REFERENCE_DAY_VALUE               (5)

#ifdef OPPV_IDENTIFIER
#define DBE_OPPV_COLTYPES           ",e_OPPV TEXT"
#define DBE_OPPV_COLS               ",e_OPPV"
#define DBE_OPPV_VALUE              ",?"
#define DBE_OPPV_UPDATE             ",e_OPPV=?"
#else
#define DBE_OPPV_COLTYPES
#define DBE_OPPV_COLS
#define DBE_OPPV_VALUE
#define DBE_OPPV_UPDATE
#endif /* OPPV_IDENTIFIER */

#ifdef SERIES_LINK
#define DBE_SERIES_LINK_COLTYPES    ",e_group_type INTEGER,e_upid INTEGER,e_upid_expiry_date INTEGER,e_group_id INTEGER,e_group_expiry_date INTEGER"
#define DBE_SERIES_LINK_COLS        ",e_group_type,e_upid,e_upid_expiry_date,e_group_id,e_group_expiry_date"
#define DBE_SERIES_LINK_VALUE       ",?,?,?,?,?"
#define DBE_SERIES_LINK_UPDATE      ",e_group_type=?,e_upid=?,e_upid_expiry_date=?,e_group_id=?,e_group_expiry_date=?"
#define DBE_SERIES_PUSH_LIST_COLS   "e_group_id,e_group_expiry_date"
#else
#define DBE_SERIES_LINK_COLTYPES
#define DBE_SERIES_LINK_COLS
#define DBE_SERIES_LINK_VALUE
#define DBE_SERIES_LINK_UPDATE
#endif /* SERIES_LINK */

#ifdef DVB_EXTENDED_INFO_SUPPORT
#define DBE_EXT_SYNP                ",e_xSynp TEXT"
#define DBE_EXT_SYNP_COLS           ",e_xSynp"
#define DBE_EXT_VALUE               ",?"
#define DBE_EXT_UPDATE              ",e_xSynp=?"
#define DBE_EXT_DROP                ",e_xSynp=NULL"
#else
#define DBE_EXT_SYNP
#define DBE_EXT_SYNP_COLS
#define DBE_EXT_VALUE
#define DBE_EXT_UPDATE
#define DBE_EXT_DROP
#endif

/* e_prog_id table is cmdc program id which is linked to dvb event. */
#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT                  ",e_prog_id INTEGER"
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_COLS             ",e_prog_id"
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_VALUE            ",?"
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_UPDATE           ",e_prog_id=?"
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_DROP             ",e_prog_id=NULL"
#else
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_COLS
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_VALUE
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_UPDATE
#define DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_DROP
#endif


/* Macro used for event table fields on table creation. Should be same as DBE_EVENT_UPDATE_FIELDS_IP since
 * both using same DBE_INSERT_BIND index for insertion/IP updation
 */
#define DBE_EVENT_CREATE_FIELDS \
    "MY_ROWID INTEGER,e_Event_ID INTEGER,e_Name TEXT"\
    ",e_Genre INTEGER,e_SubGenre INTEGER,e_UserNibbles INTEGER"\
    ",e_StartDay INTEGER,e_Duration INTEGER,e_Synopsis TEXT,e_Flags INTEGER"\
    ",e_ParentalRating INTEGER,e_EpgInfoBits INTEGER,e_ContentID TEXT"\
    ",e_InstanceID TEXT,e_Media TEXT,e_UCRID TEXT,e_Content_Identifier TEXT" DBE_OPPV_COLTYPES DBE_SERIES_LINK_COLTYPES DBE_EXT_SYNP DBE_PROGRAM_ID_LINKED_TO_DVBEVENT

/* Macro used for fetching event table fields */
#define DBE_EVENT_SELECT_FIELDS \
    "MY_ROWID,e_Event_ID,e_Name,e_Genre,e_SubGenre,e_UserNibbles,e_StartDay"\
    ",e_Duration,e_Synopsis,e_Flags,e_ParentalRating,e_EpgInfoBits,e_ContentID"\
    ",e_InstanceID,e_Media,e_UCRID,e_Content_Identifier" DBE_OPPV_COLS DBE_SERIES_LINK_COLS DBE_EXT_SYNP_COLS DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_COLS

/* Macro used for updating IP event fields */
#define DBE_EVENT_UPDATE_FIELDS_IP \
    "MY_ROWID=?,e_Event_ID=?,e_Name=?,e_Genre=?,e_SubGenre=?,e_UserNibbles=?"\
    ",e_StartDay=?,e_Duration=?,e_Synopsis=?,e_Flags=?,e_ParentalRating=?"\
    ",e_EpgInfoBits=?,e_ContentID=?,e_InstanceID=?,e_Media=?, e_UCRID=?,e_Content_Identifier=?" \
    DBE_OPPV_UPDATE DBE_SERIES_LINK_UPDATE DBE_EXT_UPDATE DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_UPDATE

/* Macro used for updating BC event fields */
#define DBE_EVENT_UPDATE_FIELDS_BROADCAST \
    "MY_ROWID=?,e_Event_ID=?,e_Name=?,e_Genre=?,e_SubGenre=?,e_UserNibbles=?"\
    ",e_StartDay=?,e_Duration=?,e_Synopsis=?,e_Flags=?,e_ParentalRating=?"\
    ",e_EpgInfoBits=?,e_UCRID=?" \
    DBE_OPPV_UPDATE DBE_SERIES_LINK_UPDATE DBE_EXT_UPDATE DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_UPDATE

#define DBE_SQL_STMT_CREATE_TABLE \
    "CREATE TABLE IF NOT EXISTS %s%d ("DBE_EVENT_CREATE_FIELDS\
    ",PRIMARY KEY(MY_ROWID));"

#define DBE_SQL_STMT_INSERT \
    "INSERT INTO %s%d ("DBE_EVENT_SELECT_FIELDS") VALUES (" \
    "?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?"DBE_OPPV_VALUE DBE_SERIES_LINK_VALUE DBE_EXT_VALUE DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_VALUE");"

#define DBE_SQL_STMT_UPDATE_BROADCAST \
    "UPDATE "DP_EVENT_TABLE_PREFIX_NAME"%d SET " \
    DBE_EVENT_UPDATE_FIELDS_BROADCAST " WHERE MY_ROWID=?;"

#define DBE_SQL_STMT_UPDATE_IP \
    "UPDATE "DP_EVENT_TABLE_PREFIX_NAME"%d SET "DBE_EVENT_UPDATE_FIELDS_IP \
    " WHERE MY_ROWID=?;"

#define DBE_SQL_STMT_DELETE_SECTION_EVENTS \
    "DELETE FROM "DP_EVENT_TABLE_PREFIX_NAME"%d WHERE MY_ROWID>=:A AND MY_ROWID<=:B;"

#define DBE_SQL_STMT_SELECT_LAST_EVENT_IN_SECTION \
    "SELECT MY_ROWID, ((e_Duration/60) + ((MY_ROWID & 65535) %% 1440)) AS etime " \
    "FROM "DP_EVENT_TABLE_PREFIX_NAME"%d " \
    "WHERE (MY_ROWID>=:A) AND (MY_ROWID<=:B) AND (etime>1440)"

#define DBE_SQL_STMT_DELETE_DAY_CROSSOVER_EVENT \
    "DELETE FROM "DP_EVENT_TABLE_PREFIX_NAME"%d " \
    "WHERE MY_ROWID=:A"

typedef enum _DBE_STMT_INDEX_
{
    DBE_STMT_INDEX_INSERT                       = 0,
    DBE_STMT_INDEX_UPDATE_BROADCAST             = 1,
    DBE_STMT_INDEX_UPDATE_IP                    = 2,
    DBE_STMT_INDEX_DELETE_SERVICE_EVENTS        = 3,
    DBE_STMT_INDEX_DELETE_SECTION_EVENTS        = 4,
    DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION = 5,
    DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT   = 6,
    DBE_STMT_INDEX_MAX                          = 7
} DBE_STMT_INDEX;

/* Enum to list Insert/IP update binds for various fields in event table */
typedef enum DBE_INSERT_BIND_
{
    DBE_INSERT_BIND_ROW_ID              = 1,
    DBE_INSERT_BIND_EVENT_ID,
    DBE_INSERT_BIND_EVENT_NAME,
    DBE_INSERT_BIND_GENRE,
    DBE_INSERT_BIND_SUB_GENRE,
    DBE_INSERT_BIND_USER_NIBBLES,
    DBE_INSERT_BIND_START_DAY,
    DBE_INSERT_BIND_DURATION,
    DBE_INSERT_BIND_SYNOPSIS,
    DBE_INSERT_BIND_FLAGS,
    DBE_INSERT_BIND_PARENTAL_RATING,
    DBE_INSERT_BIND_EPG_INFO_BITS,
    DBE_INSERT_BIND_CONTENT_ID,
    DBE_INSERT_BIND_INSTANCE_ID,
    DBE_INSERT_BIND_MEDIA,
    DBE_INSERT_BIND_UCRID,
    DBE_INSERT_BIND_CONTENT_IDENTIFIER,
#ifdef OPPV_IDENTIFIER
    DBE_INSERT_BIND_OPPV,
#endif
#ifdef SERIES_LINK
    DBE_INSERT_BIND_GROUP_TYPE,
    DBE_INSERT_BIND_UPID,
    DBE_INSERT_BIND_UPID_EXPIRY_DATE,
    DBE_INSERT_BIND_GROUP_ID,
    DBE_INSERT_BIND_GROUP_EXPIRY_DATE,
#endif
#ifdef DVB_EXTENDED_INFO_SUPPORT
    DBE_INSERT_BIND_EXT_SYNOPSIS,
#endif
#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
    DBE_INSERT_BIND_CMDC_PROGRAM_ID,
#endif
    DBE_INSERT_BIND_UPDATE_ROW_ID,
    DBE_INSERT_BIND_LAST
} DBE_INSERT_BIND;

/* Enum to list column index for various fields in event table */
typedef enum _DBE_COL_INDEX_
{
    DBE_COL_INDEX_ROW_ID         = 0,
    DBE_COL_INDEX_EVENT_ID,
    DBE_COL_INDEX_EVENT_NAME,
    DBE_COL_INDEX_GENRE,
    DBE_COL_INDEX_SUB_GENRE,
    DBE_COL_INDEX_USER_NIBBLES,
    DBE_COL_INDEX_START_DAY,
    DBE_COL_INDEX_DURATION,
    DBE_COL_INDEX_SYNOPSIS,
    DBE_COL_INDEX_FLAGS,
    DBE_COL_INDEX_PARENTAL_RATING,
    DBE_COL_INDEX_EPG_INFO_BITS,
    DBE_COL_INDEX_CONTENT_ID,
    DBE_COL_INDEX_INSTANCE_ID,
    DBE_COL_INDEX_MEDIA,
    DBE_COL_INDEX_UCRID,
	DBE_COL_INDEX_CONTENT_IDENTIFER,
#ifdef OPPV_IDENTIFIER
    DBE_COL_INDEX_OPPV,
#endif
#ifdef SERIES_LINK
    DBE_COL_INDEX_GROUP_TYPE,
    DBE_COL_INDEX_UPID,
    DBE_COL_INDEX_UPID_EXPIRY_DATE,
    DBE_COL_INDEX_GROUP_ID,
    DBE_COL_INDEX_GROUP_EXPIRY_DATE,
#endif
#ifdef DVB_EXTENDED_INFO_SUPPORT
    DBE_COL_INDEX_EXT_SYNOPSIS,
#endif
#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
    DBE_COL_INDEX_CMDC_PROGRAM_ID,
#endif
    DBE_COL_INDEX_SERV_TRIPLET,
    DBE_COL_INDEX_START_TIME,
    DBE_COL_INDEX_LAST
} DBE_COL_INDEX;



/* Enum to list Insert/IP update binds for various fields in event table */
typedef enum DBE_BC_UPDATE_BIND_
{
    DBE_BC_UPDATE_BIND_ROW_ID              = 1,
    DBE_BC_UPDATE_BIND_EVENT_ID,
    DBE_BC_UPDATE_BIND_EVENT_NAME,
    DBE_BC_UPDATE_BIND_GENRE,
    DBE_BC_UPDATE_BIND_SUB_GENRE,
    DBE_BC_UPDATE_BIND_USER_NIBBLES,
    DBE_BC_UPDATE_BIND_START_DAY,
    DBE_BC_UPDATE_BIND_DURATION,
    DBE_BC_UPDATE_BIND_SYNOPSIS,
    DBE_BC_UPDATE_BIND_FLAGS,
    DBE_BC_UPDATE_BIND_PARENTAL_RATING,
    DBE_BC_UPDATE_BIND_EPG_INFO_BITS,
    DBE_BC_UPDATE_BIND_UCRID,
    DBE_BC_UPDATE_BIND_CONTENT_IDENTIFER,
#ifdef OPPV_IDENTIFIER
    DBE_BC_UPDATE_BIND_OPPV,
#endif
#ifdef SERIES_LINK
    DBE_BC_UPDATE_BIND_GROUP_TYPE,
    DBE_BC_UPDATE_BIND_UPID,
    DBE_BC_UPDATE_BIND_UPID_EXPIRY_DATE,
    DBE_BC_UPDATE_BIND_GROUP_ID,
    DBE_BC_UPDATE_BIND_GROUP_EXPIRY_DATE,
#endif
#ifdef DVB_EXTENDED_INFO_SUPPORT
    DBE_BC_UPDATE_BIND_EXT_SYNOPSIS,
#endif
#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
    DBE_BC_UPDATE_BIND_CMDC_PROGRAM_ID,
#endif
    DBE_BC_UPDATE_BIND_UPDATE_ROW_ID,
    DBE_BC_UPDATE_BIND_LAST
} DBE_BC_UPDATE_BIND;

#define DBE_FIND_INSERT_UPDATE_BIND(stmt_index, inst_bind, updt_bind) (DBE_STMT_INDEX_INSERT == stmt_index)? inst_bind: updt_bind

SYSTEM_STATUS   DBE_Init(void);
uint32_t        DBE_GetNumberOfDaysOfEI(void);
void            DBE_GetSchemaMethods(CDB_SCHEMA_CLASS ** methods);
STATUS DBE_OpenDBAndSetPragma(
                    const char *    db_file_path,
                    sqlite3 **      db_handle,
                    int             flags,
                    int             cache_size);

STATUS DBE_SetEITStartDay(ULONG eit_start_day);
STATUS DBE_GetEITStartDay(ULONG * eit_start_day);
STATUS DBE_SetEITSavedInHDD(void);
STATUS DBE_GetIsEITSavedInHDD(BOOLEAN * is_eit_saved_in_hdd);
STATUS DBE_OpenEventDBs(BOOLEAN create_flag,BOOLEAN is_locked,BOOLEAN is_notified,BOOLEAN is_DB_drop, ULONG start_day_index);

BOOLEAN DBE_IsDataAvailableInCache(GLOBAL_SEARCH_FILTER *gs_filter, USHORT *no_of_events);

void DBE_CopyEventsToGridDB(
                    ULONG                   session_handle,
                    GLOBAL_SEARCH_FILTER    *gs_filter);
#endif /* _EVENT_DB_INCLUDED_ */

