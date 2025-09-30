/*****************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies Pvt Ltd.,
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPVR Interface
*  Task/Module Name    : Interfaces for Event Properties / Status / Error Codes
*
*  Description         :
*
*                      :
******************************************************************************/

#ifndef _DP_DB_PLANNER_H_
#define _DP_DB_PLANNER_H_

#include "dp_query.h"

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*!
 *  Invalid Program ID - which will not be returned by Data Provider / XTV
 *  for any valid booking
 */
#define DBP_INVALID_PROGRAM_ID          0x0
#define DBP_INVALID_SIGNUP_ID           0x0
#define DBP_INVALID_TRANS_ID            0x0

#define DBP_ILLEGAL_NVRAM_SLOT          (0xFF)
#define DBP_PURCHASE_SLOT_INVALID       (0xFF)
#define DBP_CARD_SLOT_INVALID           (0XFF)

#define DBP_ILLEGAL_BYTE_VALUE          (0xFE)
#define DBP_ILLEGAL_SHORT_VALUE         (0xFFFE)
#define DBP_ILLEGAL_LONG_VALUE          (0xFFFFFFFE)

#define DBP_ILLEGAL_PROG_HANDLE         (DBP_ILLEGAL_SHORT_VALUE)
#define DBP_ILLEGAL_PPV_SLOT            (DBP_ILLEGAL_BYTE_VALUE)
#define DBP_ILLEGAL_BOOKING_STATUS      (DBP_ILLEGAL_SHORT_VALUE)
#define DBP_ILLEGAL_EVENT_ID            (DBP_ILLEGAL_SHORT_VALUE)
#define DBP_ILLEGAL_SERVICE_ID          (DBP_ILLEGAL_SHORT_VALUE)
#define DBP_ILLEGAL_TRANSPORT_STREAM_ID (DBP_ILLEGAL_SHORT_VALUE)
#define DBP_ILLEGAL_ORIGINAL_NETWORK_ID (DBP_ILLEGAL_SHORT_VALUE)
#define DBP_ILLEGAL_PSEUDO_CHANNEL      (DBP_ILLEGAL_SHORT_VALUE)
#define DBP_ILLEGAL_RATING              (DBP_ILLEGAL_BYTE_VALUE)
#define DBP_ILLEGAL_CONTENT             (DBP_ILLEGAL_BYTE_VALUE)
#define DBP_ILLEGAL_BOOKING_FLAG        (DBP_ILLEGAL_SHORT_VALUE)
#define DBP_ILLEGAL_START_DATE          ((USHORT)0)
#define DBP_ILLEGAL_DURATION            ((USHORT)0)
#define DBP_ILLEGAL_START_TIME          ((LONG)0)
#define DBP_ILLEGAL_CURRENCY_FORMAT_NUM (DBP_ILLEGAL_BYTE_VALUE)
#define DBP_ILLEGAL_PRICE_VALUE         (DBP_ILLEGAL_LONG_VALUE)
#define DBP_INVALID_SIGNUP_HANDLE       (0xFFFF)

#define DBP_MAX_SORT_CRITERIA           5

#define INITIALIZE_DP_DELETE_CONTENT_REQ_PARAM          {NULL, 0}

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
#define PVR_DB_MEDIA_OBJECT_LEN                         (512)
#define POSTER_FILE_PATH_LEN            (256)

#define POSTER_DIR_PATH_POSTER          "/mnt/db/Poster"
#define POSTER_DIR_PATH_FORMAT          "/mnt/db/Poster/%u"
#define POSTER_FILE_PATH_FORMAT         "/mnt/db/Poster/%u/%s"

#define DEFAULT_EVENT_POSTER_FILE_NAME  "EPoster.wbp"
#define DEFAULT_SERV_POSTER_FILE_NAME   "SPoster.wbp"

#define LOCAL_POSTER_URL         "http://127.0.0.1/Poster/%u/%s"
#define LOCAL_POSTER_URL_PREFIX  "http://127.0.0.1/Poster"

#ifdef ENABLE_POSTER_STORAGE_IN_XTVFS
#define PVR_EVENT_POSTER_FOLDER  "planner"
#define PVR_EVENT_LINEAR_POSTER_FOLDER  "poster"
#define PVR_EVENT_POSTER_URL     "[{\"url\": \"http://127.0.0.1:80/Assets/%s/%d/%s\"}]"
#else
#define PVR_EVENT_POSTER_URL     "[{\"url\": \"/mnt/db/Poster/%u/%s\"}]"
#endif

#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM */

/*!
 *  To convert STATUS from one component to other component STATUS
 */
/* Usage of XSTATUS_TO_SYSTEM_STATUS and SYSTEM_STATUS_TO_XSTATUS macros restricted,
    start using DP_DB_MapXStatusToSystemStatus and DP_DB_MapSystemStatusToXstatus,
    and also add new switch cases as per your requirements */
#define SYSTEM_STATUS_TO_XSTATUS(_X_) \
            SYSTEM_STATUS_IS_OK(_X_) ? XSTATUS_OK : XSTATUS_ERROR

#define XSTATUS_TO_SYSTEM_STATUS(_X_) \
            (_X_ == XSTATUS_OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK

#define STATUS_TO_XSTATUS(_X_)  \
            ((_X_ == OK) ? XSTATUS_OK : XSTATUS_ERROR)


#define IS_ZAPPER ((!(defined FEATURE_USB_XTVLITE)) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))

#define IS_DVRLITE (((defined FEATURE_USB_XTVLITE) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))

#define IS_ZAPPER_OR_DVRLITE (IS_ZAPPER || IS_DVRLITE)

#define IS_PVR !(defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM)

#define IS_DVRLITE_OR_PVR (IS_DVRLITE || IS_PVR)

#define SQL_STATUS_TO_SYSTEM_STATUS(_X_) \
            (_X_ == SQLITE_OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK

#ifdef ENABLE_SYNC_AND_GO
#define DBT_UPDATE_PROP_ID(BASE,VALUE,OFFSET) BASE[OFFSET] = VALUE; \
                                                            OFFSET += 1;

#define DBT_UPDATE_INT_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,OFFSET)  BASE[OFFSET].trans_property_id = PROP_ID; \
                                                                        BASE[OFFSET].property_value.integer_value = (ULONG)PROP_ID_VALUE; \
                                                                        OFFSET += 1;

#define DBT_UPDATE_CHAR_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,SIZE,OFFSET)    BASE[OFFSET].trans_property_id = PROP_ID; \
                                                                                BASE[OFFSET].property_value.char_value.char_value = (UBYTE *)PROP_ID_VALUE; \
                                                                                BASE[OFFSET].property_value.char_value.length = SIZE; \
                                                                                OFFSET += 1;

#define DBT_UPDATE_PRIV_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,SIZE,OFFSET)    BASE[OFFSET].trans_property_id = PROP_ID; \
                                                                                BASE[OFFSET].property_value.priv_value.priv_value = (void *)PROP_ID_VALUE; \
                                                                                BASE[OFFSET].property_value.priv_value.size = SIZE; \
                                                                                OFFSET += 1;

#define DBT_UPDATE_INT_CONTENT_RES_PROP(BASE,VALUE,OFFSET)  BASE[OFFSET].integer_value = (ULONG *)VALUE; \
                                                            OFFSET += 1;

#define DBT_UPDATE_PRIV_CONTENT_RES_PROP(BASE,VALUE,SIZE,OFFSET)    BASE[OFFSET].priv_value.priv_value = (void *)VALUE; \
                                                                    BASE[OFFSET].priv_value.size = SIZE; \
                                                                    OFFSET += 1;

#define DBT_UPDATE_CHAR_CONTENT_RES_PROP(BASE,VALUE,LENGTH,OFFSET)  BASE[OFFSET].char_value.char_value = (UBYTE *)VALUE; \
                                                                    BASE[OFFSET].char_value.length = LENGTH; \
                                                                    OFFSET += 1;

#endif
/*!
 *  SQL keywords
 */
#define SQL_STAR        " * "
#ifndef SQL_SELECT
#define SQL_SELECT      " SELECT "
#endif
#ifndef SQL_UPDATE
#define SQL_UPDATE      " UPDATE "
#endif
#define SQL_SET         " SET "
#define SQL_FROM        " FROM "
#define SQL_OR          " OR "
#define SQL_AND         " AND "
#define SQL_UNION       " UNION ALL "
#define SQL_WHERE       " WHERE "
#define SQL_COUNT       " COUNT "
#define SQL_MAX         " MAX "
#define SQL_ASCENDING   " ASC"
#define SQL_DESCENDING  " DESC"
#ifndef SQL_INSERT_INTO
#define SQL_INSERT_INTO         " INSERT INTO "
#endif
#ifndef SQL_DELETE
#define SQL_DELETE              " DELETE "
#endif
#define SQL_ATTACH              " ATTACH "
#define SQL_DETACH              " DETACH "
#define SQL_AS                  " AS "
#define SQL_OPEN_PARENTHESIS   "("
#define SQL_CLOSE_PARENTHESIS    ")"
#define SQL_OPEN_SQUAREBRACKET  "["
#define SQL_CLOSE_SQUAREBRACKET "]"
#define SQL_STATEMENT_SEPERTOR  ";"
#define SQL_CASE                " CASE "
#define SQL_WHEN                " WHEN "
#define SQL_THEN                " THEN "
#define SQL_END                 " END "
#define SQL_ELSE                " ELSE "
#define SQL_GROUPBY             " GROUP BY "
#define SQL_NOT_NULL            " NOT NULL "
#define SQL_IS_NULL             " IS NULL "
#define SQL_ORDER_BY            " ORDER BY "
#define SQL_HAVING              " HAVING "
#define SQL_MIN                 " MIN "
#define SQL_NOT                 " NOT "
#define SQL_IS_NOT              "IS NOT "

/* Equality operators */
#define SQL_EQUALS              " = "
#define SQL_NOT_EQUALS          " != "
#define SQL_LESS_THAN           " < "
#define SQL_GREATER_THAN        " > "
#define SQL_LESS_THAN_EQUALS    " <= "
#define SQL_GREATER_THAN_EQUALS " >= "
#define SQL_LIKE                " LIKE "
#define SQL_NOT_LIKE            " NOT LIKE "

#define SQL_INVALID             "\"\""

/* SQL functions */
#define SQL_COALESCE            " COALESCE "



#define SQL_ERR_FOR_NO_TABLE_FOUND    "no such table:"

/* Services notifications section */
#define     DBP_NOTIFY_PROGRAM_DELETED  (360)     /*brief: A program has been deleted from the catalog.
                                                    id: The program that was deleted from the catalog.
                                                    payload: BOOL - Whether the program data has been deleted from the catalog.
                                                    FALSE - The deleted program was not deleted yet, and can be accessed.
                                                    via the client's callback function.
                                                    TRUE - The deleted program no longer exists.
                                                    group #Ref:F_XCLIENT_MSG_GROUP_CATALOG_DELETE   */

#define     DBP_NOTIFY_PROGRAM_ADDED    (361)     /*brief: A program has been added to the catalog
                                                    id: The program that was added.
                                                    payload: No additional information.
                                                    group #Ref:F_XCLIENT_MSG_GROUP_CATALOG_ADD   */

#define     DBP_NOTIFY_PROGRAM_UPDATED  (362)     /*brief: A program has been updated in the catalog.
                                                    id: The program that was updated in the catalog.
                                                    payload: The number of the property that was changed.*/

#define     DBP_NOTIFY_PROGRAM_RECORD_START (370) /*brief: A program has started recording.
                                                    id The program that started recording
                                                    payload No additional information
                                                    group Ref:F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */

#define     DBP_NOTIFY_PROGRAM_RECORD_STOP (371)  /*brief A program has stopped recording.
                                                    id The program that stopped recording.
                                                    payload No additional information.
                                                    group #Ref:F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */

#define     DBP_NOTIFY_PROGRAM_RECORD_FAIL (372)  /*brief A program has failed recording.
                                                    id The program that failed to record.
                                                    payload The reason for the failure, taken from #XRECORD_REASON enumeration.
                                                    group #Ref:F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */

#define     DBP_NOTIFY_PROGRAM_REMINDER (380)     /*brief: The time has passed the time set for a program reminder.
                                                    id: The program whose reminder has arrived.
                                                    payload: No additional information
                                                    group: #Ref:F_XCLIENT_MSG_GROUP_CATALOG_REMINDER  */

/*
 *  Events for PPVR
 */
#define DP_EVENT_BASE                           (0xB0000000U)

#define DP_EVENT_APP_INITIALIZED                (DP_EVENT_BASE + 0x00000001U)
            /* Post PPVR Init properties */


#define DBP_PROG_ID_PLANNER_OFFSET              (0x00000000)
#define DBP_TRANS_ID_TRANSCODE_OFFSET           (0xc0000000UL)

/*!
 * addtogroup x37_quota
 */
#define DBP_XQUOTA_ID_ILLEGAL       (0xFFFFFFFF)    /* Illegal quota ID value. */
#define DBP_XQUOTA_ID_DEFAULT       (0)             /* The default quota ID. */
#define DBP_XQUOTA_ID_USER          (1)             /* The user quota ID. */
#define DBP_XQUOTA_ID_NETWORK       (2)             /* The network quota ID */
#define DBP_XQUOTA_ID_UNASSIGNED    (3)             /* The network quota ID */
#define DBP_XQUOTA_MAX_QUOTAS       (4)             /* The maximum number of supported disk quota types. */

#define DBP_CA_SERV_DATA_LENGTH (8)

#define DBP_RMD_MAX_LONG_SYNOPSIS                    (4096)
#define DBP_RMD_PERSON_TITLE_LEN                        (40)

typedef enum _sql_equality_operator_
{
    SQL_EQOP_UNDEF,
    SQL_EQOP_EQUALS,
    SQL_EQOP_NOT_EQUALS,
    SQL_EQOP_LESS_THAN,
    SQL_EQOP_GREATER_THAN,
    SQL_EQOP_LESS_THAN_EQUALS,
    SQL_EQOP_GREATER_THAN_EQUALS,
    SQL_EQOP_LIKE,
    SQL_EQOP_NOT_LIKE,
    SQL_EQOP_MAX
}SQL_EQUALITY_OPERATOR;

typedef enum _sql_logic_operator_
{
    SQL_LGOP_UNDEF,
    SQL_LGOP_OR,
    SQL_LGOP_AND,
    SQL_LGOP_MAX
}SQL_LOGIC_OPERATOR;

typedef enum _sql_precedence_operator_
{
    SQL_PRCOP_UNDEF,
    SQL_PRCOP_OPEN_PARENTHESIS,
    SQL_PRCOP_CLOSE_PARENTHESIS,
    SQL_PRCOP_MAX
}SQL_PRECEDENCE_OPERATOR;

typedef enum _dbp_misc_action_
{
    DBP_MISC_ACTION_XCATALOG_DELETE_ITEM, /* This will call XCATALOG_CommitDeleteItem, insted of calling ...Ex */
    DBP_MISC_ACTION_MAX
} DBP_MISC_ACTION;

/*
 *  Any Change in the Order of Column in Planner DB need to update the below Enum
 *  Refer x37_ctlg.c    E_XCATALOG_xyz
 *
 * These can also be used to add indexing.
 * Add configuration under 'PVR_DB_PLANNER_TABLE_INDEXING' section in db_pvr.cfg
 */
typedef enum _emd_planner_prop_
{
/*  000 */ EMD_PLANNER_PROP_PROGRAMID = 0,                      /* size: ULONG, program unique identifier produced by DBP */
/*  001 */ EMD_PLANNER_PROP_NVRAM_SLOT_NUM,                     /* size: ULONG, Planner internal. This is not to be mapped with any XCATALOG property */
/*  002 */ EMD_PLANNER_PROP_PARENTAL_RATING,                    /* size: USHORT, parental rating. */
/*  003 */ EMD_PLANNER_PROP_CHANNEL_NUMBER,                     /* size: USHORT, The program's logical channel number */
/*  004 */ EMD_PLANNER_PROP_CHANNEL_NAME,                       /* size: CHAR_ARRAY, The program's channel name */
/*  005 */ EMD_PLANNER_PROP_TITLE,                              /* size: CHAR_ARRAY, The name of the program */
/*  006 */ EMD_PLANNER_PROP_GENRE,                              /* size: ULONG, program genre */
/*  007 */ EMD_PLANNER_PROP_DURATION,                           /* size: ULONG, scheduled duration of program (milliseconds).*/
/*  008 */ EMD_PLANNER_PROP_BOOKING_TYPE,                       /* size: ULONG, program genre The booking type (bitmask of #DBP_BOOKING_TYPE flags) */
/*  009 */ EMD_PLANNER_PROP_EVENT_START_TIME,                   /* size: ULONG, scheduled start time of program (seconds in UTC).*/
/*  010 */ EMD_PLANNER_PROP_STRATEGY_RECORD,                    /* size: BOOL, Whether the event is set for recording */
/*  011 */ EMD_PLANNER_PROP_STRATEGY_REMIND,                    /* size: BOOL, Whether a reminder is set for the event */
/*  012 */ EMD_PLANNER_PROP_CONTENT_FLAG,                       /* size: ULONG, The event flags that are obtained from the schedule information. */
/*  013 */ EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY,             /* size: ULONG, The priority of the program in case of dynamic tuner conflict, exact values should be defined per project */
/*  014 */ EMD_PLANNER_PROP_TEMP_BOOKED,                        /* size: BOOL, Whether the program is a temporary program, i.e. a program that is booked but was not yet committed to the XTV PVR Services via a call to DBP_FinishProcess() */
/*  015 */ EMD_PLANNER_PROP_IS_REMINDER_SHOWN,                  /* size: BOOL, Allows different PSC clients to mark the reminder as handled by the client (e.g. shown to the user), exact implentation is per project. */
/*  016 */ EMD_PLANNER_PROP_XTV_EVENT_STATUS,                   /* size: ULONG, The event's status - record, recording, partial etc... (see #XEVENT_STATUS enum).
                                                                            Replaced by a collection of properties:  #E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                                                                            #E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, #E_XCATALOG_PROP_REMINDER_BOOKING_STATUS,
                                                                            #E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS, #E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,
                                                                            #E_XCATALOG_PROP_IS_FAILED */
/*  017 */ EMD_PLANNER_PROP_IS_AUTO_TUNE,                       /* size: BOOL, Whether a reminder has been marked by the viewer for automatic tuning. */
/*  018 */ EMD_PLANNER_PROP_IS_CANCELLED,                       /* size: BOOL, Whether the program had been cancelled by the viewer.. */
/*  019 */ EMD_PLANNER_PROP_EVENT_REF,                          /* size: DVB_EVENT_REF(Private Data), the event locator (reference to the event within the broadcast stream. */
/*  020 */ EMD_PLANNER_PROP_IS_MANUAL_RECORD,                   /* size: BOOL, Whether the program is a manual recording program */
/*  021 */ EMD_PLANNER_PROP_IS_DISAPPEARED,                     /* size: BOOL, Whether the program has disappeared from the schedule. This property is relevant only for booked programs. */
/*  022 */ EMD_PLANNER_PROP_SYNOPSIS,                           /* size: CHAR_ARRAY, The program's synopsis. */
/*  023 */ EMD_PLANNER_PROP_EXTENDED_INFO,                      /* size: CHAR_ARRAY, Extended event info */
/*  024 */ EMD_PLANNER_PROP_IS_SHOW,                            /* size: BOOL, Whether to show this item to the viewer */

/*********************************************
 *  Add common enums for Zapper+CDVR above
 *********************************************/

/*  025 */ EMD_PLANNER_PROP_CONTENT_URI,                        /* size: CHAR_ARRAY, Content URL */
/*  026 */ EMD_PLANNER_PROP_KEEP_FLAG,                          /* size: BOOL, Whether the program is marked to be kept in case of a disk conflict */
/*  027 */ EMD_PLANNER_PROP_RECORDING_ID,                       /* size: ULONG, Recording ID from server */
/*  028 */ EMD_PLANNER_PROP_DELIVERY_URL,                       /* size: CHAR_ARRAY, Delivery URL */
/*  029 */ EMD_PLANNER_PROP_EXPIRATION_TIME,                    /* size: ULONG, The expiration date, i.e. when the content should be deleted (in seconds in UTC) */
/*  030 */ EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE,              /* size: ULONG, CA Final Expiration Date (end of all entitlements) */
/*  031 */ EMD_PLANNER_PROP_CONTENTID,                          /* size: ULONG, Identifier of content object */
/*  032 */ EMD_PLANNER_PROP_INSTANCE_ID,                        /* size: ULONG, Identifier of Instance object */
/*  033 */ EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS,            /* size: ULONG, Whether the event is a software download event. Status of the downloading item. (see #DBP_BOOKING_STATUS enum) */
/*  034 */ EMD_PLANNER_PROP_CONTENT_STATUS,                     /* size: ULONG, Status of the content, regardless of the way it reached the STB. (see #DBP_CONTENT_STATUS enum) */
/*  035 */ EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,              /* size: ULONG, Status of the recording from the user's point of view, without considering content parts recording for RB only. (see #DBP_BOOKING_STATUS enum) */
/*  036 */ EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,                  /* size: BOOL, Whether the event is a software download event. received via content import */
/*  037 */ EMD_PLANNER_PROP_IS_FAILED,                          /* size: BOOL, Whether content acquisition had failed. */
/*  038 */ EMD_PLANNER_PROP_IS_DELETED,                         /* size: BOOL, Whether program has been set to be deleted from the db. Actual deletion should occur after the program is not in use (e.g. when playback ends) */
/*  039 */ EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE,                /* size: ULONG, To identify origin. #CU_CONTENT_SOURCE */

/*********************************************
 *  Add common enums for Zapper+CDVR+PVR above
 *********************************************/
/*  040 */ EMD_PLANNER_PROP_AUDIO_LANGUAGE,                     /* size: DP_MDM_AUDIO_LANG_LIST, prop_type: blob, List of Audio Language */
/*  041 */ EMD_PLANNER_PROP_SUBTITLE_LANGUAGE,                  /* size: DP_MDM_SUBTITLE_LANG_LIST, prop_type: blob, List of subtitle Language */
/*  042 */ EMD_PLANNER_PROP_COUNTRYOFPRODUCTION,                /* size: Project specific */
/*  043 */ EMD_PLANNER_PROP_OFFER_ID,                           /* size: ULONG, Each record is associated with offer id from head end about the offer */
/*  044 */ EMD_PLANNER_PROP_STAR_RATING,                        /* size: Project specific */
/*  045 */ EMD_PLANNER_PROP_YEAROFRELEASE,                      /* size: Project specific */
/*  046 */ EMD_PLANNER_PROP_IS_VIEWED,                          /* size: ULONG, Whether the program was viewed from the disk */
/*  047 */ EMD_PLANNER_PROP_GROUP_TYPE,
/*  048 */ EMD_PLANNER_PROP_SUBGENRE,                           /*!< @brief @Program's genre. @prop_type numeric, size: #UCHAR */
/*  049 */ EMD_PLANNER_PROP_PRICE,
/*  050 */ EMD_PLANNER_PROP_LAST_PLAYED_TIME,
/*  051 */ EMD_PLANNER_PROP_LAST_PLAYED_POSITION,
/*  052 */ EMD_PLANNER_PROP_BOOKING_START_TIME,
/*  053 */ EMD_PLANNER_PROP_RECORDING_START_TIME,
/*  054 */ EMD_PLANNER_PROP_RECORD_DURATION,
/*  055 */ EMD_PLANNER_PROP_UTC_OFFSET_AT_START_TIME,
/*  056 */ EMD_PLANNER_PROP_RECORD_REASON,              /*!< @brief @generic The reasons for recording success/failure or partial (see #XRECORD_REASON enum). @prop_type numeric, size: #ULONG */
/*  057 */ EMD_PLANNER_PROP_PROGRAM_SIZE_KB,            /*!< @brief @generic The size the program occupies in disk (in KB). @prop_type numeric, size: #ULONG */
/*  058 */ EMD_PLANNER_PROP_PROGRAM_DOWNLOAD_SIZE_BYTES,
/*  059 */ EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB,       /*!< @brief @generic expected size in kb @prop_type numeric, size: #ULONG  */
/*  060 */ EMD_PLANNER_PROP_SERIES_ID,                  /*!< @brief @MOR The ID of the series to which this event belongs. @prop_type numeric, size: #ULONG */
/*  061 */ EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE,      /*!< @brief @generic The definition of the program's primary stream, one of the @prop_type numeric, size: #UCHAR */
/*  062 */ EMD_PLANNER_PROP_SERVICE_TYPE,               /*!< @brief @generic type of service @prop_type XULONG */
/*  063 */ EMD_PLANNER_PROP_CATALOGUE_ID,
/*  064 */ EMD_PLANNER_PROP_EPG_INFO_BITS,
/*  065 */ EMD_PLANNER_PROP_EXHIBITION_TIME,
/*  066 */ EMD_PLANNER_PROP_EVENT_BLOCKED_FLAG,
/*  067 */ EMD_PLANNER_PROP_CATCHUP_AVAILABILITY,
/*  068 */ EMD_PLANNER_PROP_DISK_QUOTA_ID,
/*  069 */ EMD_PLANNER_PROP_CLIENT_BITS,
/*  070 */ EMD_PLANNER_PROP_COPY_STATUS,
/*  071 */ EMD_PLANNER_PROP_COPIED_STATUS,
/*  072 */ EMD_PLANNER_PROP_CONTENT_AVAILABILITY_EHDD,
/*  073 */ EMD_PLANNER_PROP_FULLY_VIEWED_FLAG,
/*  074 */ EMD_PLANNER_PROP_AWARDS,
/*  075 */ EMD_PLANNER_PROP_CRITICS_REVIEW,
/*  076 */ EMD_PLANNER_PROP_KEYWORDS,
/*  077 */ EMD_PLANNER_PROP_MARKETING_MSG,
/*  078 */ EMD_PLANNER_PROP_OPPV_OPCODE,
/*  079 */ EMD_PLANNER_PROP_PDL_GROUP_ID,
/*  080 */ EMD_PLANNER_PROP_PLAYING_FLAG,
/*  081 */ EMD_PLANNER_PROP_IS_HEP_PURCHASED,
/*  082 */ EMD_PLANNER_PROP_AUDIO_TYPE,
/*  083 */ EMD_PLANNER_PROP_ASPECT_RATIO,
/*  084 */ EMD_PLANNER_PROP_SEASON_NUMBER,
/*  085 */ EMD_PLANNER_PROP_EPISODE_NUMBER,     /* Not required in cur. sprint */
/*  086 */ EMD_PLANNER_PROP_MEDIA_INFO,
/*  087 */ EMD_PLANNER_PROP_CREDIT,
/*  088 */ EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV,
/*  089 */ EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV,
/*  090 */ EMD_PLANNER_PROP_CONTENT_DRM_IS_MPPV,
/*  091 */ EMD_PLANNER_PROP_PURCHASE_PACKET,
/*  092 */ EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID,
/*  093 */ EMD_PLANNER_PROP_RADIO_SERVICE_TYPE,
/*  094 */ EMD_PLANNER_PROP_IS_PROGRESSIVE_VIEW_ALLOWED,
/*  095 */ EMD_PLANNER_PROP_IS_DELETE_ON_BOOTUP,
/*  096 */ EMD_PLANNER_PROP_IS_SCHEDULE_AVAILABLE,
/*  097 */ EMD_PLANNER_PROP_RECORD_RESUME,
/*  098 */ EMD_PLANNER_PROP_IS_REVIEW_BUFFER,
/*  099 */ EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED,
/*  100 */ EMD_PLANNER_PROP_EPG_PRIVATE_DATA,
/*  101 */ EMD_PLANNER_PROP_SAVE_FROM_RB,                   /*!< @brief @generic Whether program is a review buffer program which is set for saving. @prop_type #BOOL*/
/*  102 */ EMD_PLANNER_PROP_EIT_START_OFFSET,               /*!< @brief @generic The offset within the file where the event started, according to broadcast information (milliseconds). @prop_type numeric, size: #ULONG */
/*  103 */ EMD_PLANNER_PROP_EIT_END_OFFSET,                 /*!< @brief @generic The offset within the file where the event ended, according to broadcast information (milliseconds). @prop_type numeric, size: #ULONG */
/*  104 */ EMD_PLANNER_PROP_RECORD_START_GT_OFFSET,         /*!< @brief @generic The offset from the start of the file where the start Guard Time occured. @prop_type #XULONG*/
/*  105 */ EMD_PLANNER_PROP_FILE_NAME,                      /*!< @brief @generic To store the file name @prop_type #UCHAR max size = #XFILE_NAME_MAX_LEN*/
/*  106 */ EMD_PLANNER_PROP_EVENT_MEDIA,
/*  107 */ EMD_PLANNER_PROP_CRID,                            /*!< @brief @generic crid id @prop_type numeric, size: #ULONG  */
/*  108 */ EMD_PLANNER_PROP_CRID_EXP_DATE,                   /*!< @brief @generic crid expiry date @prop_type numeric, size: #ULONG  */
/*  109 */ EMD_PLANNER_PROP_CATCHUP_EVT_START_TIME,         /*!< @brief @generic catchup start time @prop_type numeric, size: #ULONG  */
/*  110 */ EMD_PLANNER_PROP_OECM_URL,                       /*!< @brief @generic oecm url @prop_type blob, size: #EPGE_MAX_CONTENT_URL_LEN + PREFIX_AND_TER_LEN - 1 */
/*  111 */ EMD_PLANNER_PROP_IP_PROGRAM_ID,                  /*!< @brief @generic ip programme id @prop_type numeric, size: #ULONG  */
/*  112 */ EMD_PLANNER_PROP_GROUP_PROGRAMME_ID,             /*!< @brief @generic group programme id @prop_type numeric, size: #ULONG  */
/*  113 */ EMD_PLANNER_PROP_CONTENT_SRC_URL,                /*!< @brief @generic content src url @prop_type string, size: #(MAX_CONTENT_URL_LEN + PREFIX_AND_TER_LEN) */
/*  114 */ EMD_PLANNER_PROP_IS_MARKETING_VIDEO,             /*!< @brief @generic is marketing video @prop_type boolean, size: #ULONG  */
/*  115 */ EMD_PLANNER_PROP_IS_TRAILER,                     /*!< @brief @generic is trailer @prop_type boolean, size: #ULONG  */
/*  116 */ EMD_PLANNER_PROP_IS_HELP_VIDEO,                  /*!< @brief @generic is help video @prop_type boolean, size: #ULONG  */
/*  117 */ EMD_PLANNER_PROP_SUSPENDED_REASON_CODE,

/*set by impex*/
/*  118 */ EMD_PLANNER_PROP_IMPEXP_STATE_CONT, //#IMPEXP_CONT_STATE enum
/*  119 */ EMD_PLANNER_PROP_IMPEXP_STATE_MD, //#IMPEXP_MD_STATE enum
/*  120 */ EMD_PLANNER_PROP_XTV_S_ASSET_ID,                 /* size:max XCATALOG_XTV_S_ASSET_ID_LEN, type: private, The identification of the VOD asset in the XTV-Server */
/*  121 */ EMD_PLANNER_PROP_XTV_S_ASSET_ID_LENGTH, /*!< @brief @generic prop_type ULONG*/

/*get by impex*/
/*  122 */ EMD_PLANNER_PROP_STRATEGY_CIMP,/*!< @brief @generic Whether the event is set for content import @prop_type #XBOOL*/

/*intialized by catalog*/
/*  123 */ EMD_PLANNER_PROP_MSP_SESSION_CONFIG_OPTIONS,     /*!< @brief @MSP Session Config Options. @prop_type numeric, size: #XULONG */
/*  124 */ EMD_PLANNER_PROP_MSP_SESSION_STATE,
/*  125 */ EMD_PLANNER_PROP_MSP_LIST_POSITION,/*!< @brief @MSP MSP List position. @prop_type numeric, size: #XULONG */
/*  126 */ EMD_PLANNER_PROP_MSP_SESSION_TYPE,/*!< @brief @MSP Session type (download, upload etc.). @prop_type numeric, size: #XUCHAR */
/*  127 */ EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_RESUMED,/*!< @brief @MSP used for reboot handling, MSP disabling & enabling etc. @prop_type #XBOOL */
/*  128 */ EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER,/*!< @brief @MSP used for reboot handling, MSP disabling & enabling etc. @prop_type #XULONG */
/*  129 */ EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED,/*!< @brief @MSP Marks a session as to be started. Used for reboot handling etc. @prop_type #XBOOL */
/*  130 */ EMD_PLANNER_PROP_MSP_SESSION_LAST_ERROR,/*!< @brief @MSP The last error / exception that occurred is stored here. @prop_type #XULONG */
/*  131 */ EMD_PLANNER_PROP_IS_QUOTA_RESERVED,/*!< @brief @generic Whether amount of quota is reserved by RCM for that item. Relevant for download items only. @prop_type #XBOOL */
/*  132 */ EMD_PLANNER_PROP_DOWNLOAD_COMPLETION_STATUS,/*!< @brief @generic the completion status from the download point of view. @prop_type numeric, size: #XULONG */
/*  133 */ EMD_PLANNER_PROP_BOOKING_CLIENT_ID,/*!< @brief @generic The ID of the client that owns the event, by default, set to the booking client. @prop_type numeric, size: #XULONG */
/*  134 */ EMD_PLANNER_PROP_MED,/*!< @brief @generic CA Maximum Entitlement Date (must purchase before this date) (seconds in UTC). @prop_type numeric, size: #XULONG */
/*  135 */ EMD_PLANNER_PROP_IS_CA_VIEWED,/*!< @brief @generic Whether an IPPV program has been viewed (i.e. the viewer will be charged). This is relevant only for purchased IPPVs. @prop_type #XBOOL */
/*  136 */ EMD_PLANNER_PROP_PURCHASE_TAG,/*!< @brief @MOR How the event was booked/purchased. @prop_type numeric, size: #XULONG */
/*  137 */ EMD_PLANNER_PROP_CA_SERV_DATA,/*!< @brief @generic The CA_RECORD_HANDLE received from the Verifier when an IPPV event is purchased. @prop_type data, Max size = #XCA_SERV_DATA_MAX_LEN */
/*  138 */ EMD_PLANNER_PROP_CA_SERV_DATA_LENGTH,/*!< @brief @generic The actual length of property #E_XCATALOG_PROP_CA_SERV_DATA. @prop_type numeric, size: #XUSHORT */
/*  139 */ EMD_PLANNER_PROP_GP_CORRECTION,/*!< @brief @correction of grace_period. Currentlly used in MOR only. @prop_type numeric, size: #XULONG */
/*  140 */ EMD_PLANNER_PROP_IS_SYNC_WITH_XDB,/*!< @brief @record repoperties are exactly maching with XDB. This property should be set alone only from XDB, should be 'UPDATE_XTV_NO' @prop_type #XBOOL */
/*  141 */ EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY,   /*!< @brief @generic ULONG, To create a hash key for the PDL group ID. # EMD_PLANNER_PROP_PDL_GROUP_ID */
/*  142 */ EMD_PLANNER_PROP_GRP_TITLE,   /*!< @brief @generic UCHAR, To get group title  @prop_type numeric, size: #XUCHAR */
/*  143 */ EMD_PLANNER_PROP_DOWNLOAD_END_TIME,              /* size: ULONG, scheduled end time of program (seconds in UTC) */
/*  144 */ EMD_PLANNER_PROP_IS_PLAYBACK_RECOMMENDED,        /* size: ULONG, for PDL when sufficient download completes is sets */
/*  145 */ EMD_PLANNER_PROP_SIGNUP_HDL_ID,        /*  Signup Handle Id */
/*  146 */ EMD_PLANNER_PROP_SIGNUP_HDL_ROW,        /*  Signup  Row number*/
/*  147 */ EMD_PLANNER_PROP_RECORD_REPLAY_DESC,     /* Record Replay Descriptor info*/
/*  148 */ EMD_PLANNER_PROP_FLAGS_IS_LINKED,    /*Bool, Flag to mark there is a subsequent event in this series*/
/*  149 */ EMD_PLANNER_PROP_EXTENSION_START_DURATION,    /*ULONG, Extension (in ms) added to the start time of the event*/
/*  150 */ EMD_PLANNER_PROP_FECM_ID,    /*ULONG, FECM DATA*/
/*  151 */ EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE,    /*ULONG,  For EST assets(BUY TO OWN) it will set as 1 and for IPPV(RENT) assets its set as 0*/
/*  152 */ EMD_PLANNER_PROP_AUDIO_INFORMATION,      /* Audio languages and it's encoding types to be stored in db while recording */
/*  153 */ EMD_PLANNER_PROP_IS_STREAMABLE,      /* Set to true if UCCS data received from VGV during recording indicates that content is streamable  */
/*  154 */ EMD_PLANNER_PROP_IS_SIDELOADABLE,      /* Set to true if UCCS data received from VGV during recording indicates that content is sideloadable */
/*  155 */ EMD_PLANNER_PROP_ENCRYPTION_TYPE,      /* ULONG ,to get encrpyption type used for event  */
/*  156 */ EMD_PLANNER_PROP_VIEWED_REPORTED,      /* size: ULONG, To store the HEP viewed status. It is engines responsibility to update this property */
/*  157 */ EMD_PLANNER_PROP_IS_EST_CONTENT,         /* size: ULONG, To identify the XPUSH content with EST offer or not */
/*  158 */ EMD_PLANNER_PROP_IS_FUSION_RECORDING,    /* Set to true if the recorded content is migrated from Fusion */
/*  159 */ EMD_PLANNER_PROP_IS_EVENT_REF_NOT_DVB_SI,/* Set to true if the event locator is not in DVB SI format (eg., Set to true for X-SI Locator)*/
/*  160 */ EMD_PLANNER_PROP_DOWNLOAD_ID,    /*!< @brief @generic Download Id for any vod asset - it corresponds to booking ID in CTAP.*/
/*  161 */ EMD_PLANNER_PROP_IP_EVENT_TYPE,    /*!< @brief @IP event type for vod dld - CA PDL or ABR VOD.*/
/*  162 */ EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE, /*!< @brief @Download Progress percentage for ABR vod dld. */
/*  163 */ EMD_PLANNER_PROP_LOCAL_PLANNER_SYNC_FLAGS, /*!< @brief @Bitmask of flags that indicate the status of local planner sync to cloud*/
/*  164 */ EMD_PLANNER_PROP_LINEAR_EPISODE_NUMBER, /*!< @brief episode number of linear event*/
/*  165 */ EMD_PLANNER_PROP_EPISODE_SHOW_ID, /*!< @brief this episode is belongs to this show(series) id of Cloud (LPS) */
/*  166 */ EMD_PLANNER_PROP_LINEAR_SYNC_MD5,                           /* size: CHAR_ARRAY, The LPS sync payload MD5. */
/*  167 */ EMD_PLANNER_PROP_RMD_CONTENT_ID, /*!< @brief ibsi content id of event */
/*  168 */ EMD_PLANNER_PROP_RMD_CONTENT_ID_EXPIRY, /*!< @brief ibsi content identifier expiry of event */
/*  169 */ EMD_PLANNER_PROP_SERVICE_MEDIA,   /*!< @brief url for the Logo of the service the recorded event belongs to*/
/*  170 */ EMD_PLANNER_PROP_LONG_SYNOPSIS,   /*!< @brief  Long synopsis of the recorded event*/
/*  171 */ EMD_PLANNER_PROP_ACTORS,   /*!< @brief  Name of teh Actor from the recorded event*/
/*  172 */ EMD_PLANNER_PROP_DIRECTORS,   /*!< @brief Director so the recorded event */
/*  173 */ EMD_PLANNER_PROP_DEFAULT_TITLE_NAME,   /*!< @brief String property to set the default title name */

#ifdef ENABLE_LP64_SUPPORT
/* This is a hack to get the sizeof(EMD_PLANNER_PROP) as 8 bytes .The value 0X7FFFFFFFFFFFFFFF is random.
 * Any value that requires storage of  more that 4bytes will do */
/*  END */ EMD_PLANNER_PROP_MAX, /*!< @brief Max/Invalid */
    EMD_PLANNER_PROP_64BIT_MAX = 0X7FFFFFFFFFFFFFFF
#else
/*  END */ EMD_PLANNER_PROP_MAX /*!< @brief Max/Invalid */
#endif
} EMD_PLANNER_PROP;


/* Dynamic properties should be in same order as of DBP_DYNAMIC_PROPERTY_SOURCE_TYPE */
typedef enum _emd_planner_prop_dynamic_
{
    EMD_PLANNER_PROP_DYNAMIC_START = EMD_PLANNER_PROP_MAX,
    /* Below listed are belonging to XCATALOG group - start */
    EMD_PLANNER_PROP_DYNAMIC_XCATALOG_GROUP_START,
    /* Above listed are belonging to XCATALOG group - end */
    EMD_PLANNER_PROP_DYNAMIC_XCATALOG_GROUP_END,

    /* Below listed are belonging to MSP group - start */
    EMD_PLANNER_PROP_DYNAMIC_MSP_GROUP_START,
    EMD_PLANNER_PROP_DYNAMIC_BYTE_TRANSFERRED, /* This is a MSP property, E_SESSION_PROP_SIZE_XFERRED */
    EMD_PLANNER_PROP_DYNAMIC_BYTE_TRANSFER_RATE, /* This is a MSP property, E_SESSION_PROP_CURR_XFER_RATE */
    /* Above listed are belonging to MSP group - end */
    EMD_PLANNER_PROP_DYNAMIC_MSP_GROUP_END,

    /* Below listed are belonging to XCATALOG group - start */
    EMD_PLANNER_PROP_DYNAMIC_SI_GROUP_START,

    /* Above listed are belonging to XCATALOG group - end */
    EMD_PLANNER_PROP_DYNAMIC_SI_GROUP_END,

    /* Below listed are belonging to PVR LOW LEVEL group - start */
    EMD_PLANNER_PROP_DYNAMIC_PVR_LOW_LEVEL_GROUP_START,
    EMD_PLANNER_PROP_DYNAMIC_DOWNLOADED_SIZE_BYTES,  /* This property is applicable for all download states and
                                                        calculated based on information of XTVFS_stat */
    EMD_PLANNER_PROP_DYNAMIC_ESTIMATED_SIZE_KB,  /* This property is internally maps either to
                                                                                            E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES
                                                                                            E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB
                                                                                            E_XCATALOG_PROP_PROGRAM_SIZE_KB
                                                                                            depending on current state of PDL/RB/Recording/Recorded/Failed*/
    /* Above listed are belonging to PVR LOW LEVEL group - end */
    EMD_PLANNER_PROP_DYNAMIC_PVR_LOW_LEVEL_GROUP_END,
    EMD_PLANNER_PROP_DYNAMIC_END
} EMD_PLANNER_PROP_DYNAMIC;

typedef enum _emd_planner_prop_virtual_
{
    EMD_PLANNER_PROP_VIRTUAL_START = EMD_PLANNER_PROP_DYNAMIC_END,
    EMD_PLANNER_PROP_VIRTUAL_GRP_COUNT, /* this property refers to series group count */
    EMD_PLANNER_PROP_VIRTUAL_TITLE, /* this property refers to title/group title */
    EMD_PLANNER_PROP_VIRTUAL_END
} EMD_PLANNER_PROP_VIRTUAL;

/*
*These can also be used to add indexing.on signup table.
* Add configuration under 'SIGNUP_DB_SIGNUP_TABLE_INDEXING' section in db_pvr.cfg
*/
typedef enum _emd_signup_prop_
{
    /*  00  */      EMD_SIGNUP_PROP_AUTO_ID = 0,
    /*  01  */      EMD_SIGNUP_PROP_CRID,
    /*  02  */      EMD_SIGNUP_PROP_TYPE,
    /*  03  */      EMD_SIGNUP_PROP_BRANDING_ID,
    /*  04  */      EMD_SIGNUP_PROP_SHORT_NAME,
    /*  05  */      EMD_SIGNUP_PROP_BOOKING_TIME,
    /*  06  */      EMD_SIGNUP_PROP_EXPIRE_TIME,
    /*  07  */      EMD_SIGNUP_PROP_DELETION_ACTION,
    /*  08  */      EMD_SIGNUP_PROP_BOOKING_DELETION_CRITERIA,
    /*  09  */      EMD_SIGNUP_PROP_DONT_BOOK_CRITERIA,
    /*  10  */      EMD_SIGNUP_PROP_NUM_CONTENT,
    /*  11  */      EMD_SIGNUP_PROP_BOOKING_PRIORITY,
    /*  12  */      EMD_SIGNUP_PROP_START_EXT,
    /*  13  */      EMD_SIGNUP_PROP_END_EXT,
    /*  14  */      EMD_SIGNUP_PROP_DISK_QUOTA,
    /*  15  */      EMD_SIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,
    /*  16  */      EMD_SIGNUP_PROP_PLANNER_VISIBILITY,
    /*  17  */      EMD_SIGNUP_PROP_BOOKING_PLAY_FLAGS,
    /*  18  */      EMD_SIGNUP_PROP_BOOKING_STRATEGY,
    /*  19  */      EMD_SIGNUP_PROP_BOOKING_SAVE,
    /*  20  */      EMD_SIGNUP_PROP_RESOLVE,//
    /*  21  */      EMD_SIGNUP_PROP_PRIV_DATA_RAM,
    /*  22  */      EMD_SIGNUP_PROP_PRIV_DATA_DISK,
    /*  23  */      EMD_SIGNUP_PROP_LONG_NAME,
    /*  24  */      EMD_SIGNUP_PROP_HISTORY_STATE,
    /*  25  */      EMD_SIGNUP_PROP_IS_GUARD_TIME_ON,//
    /*  26  */      EMD_SIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,//
    /*  27  */      EMD_SIGNUP_PROP_IS_RECORD_LED_ON,//
    /*  28  */      EMD_SIGNUP_PROP_IS_ACTIVE,//
    /*  29  */      EMD_SIGNUP_PROP_SUPPORTED_FEATURES,
    /*  30  */      EMD_SIGNUP_PROP_DELETION_ACTION_ON_ROLLBACK,
    /*  31  */      EMD_SIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS,
    /*  32  */      EMD_SIGNUP_PROP_PARTIAL_CHUNK_POLICY,
    /*  33  */      EMD_SIGNUP_PROP_REPLACE_SUSPENDED_POLICY,//
    /*  34  */      EMD_SIGNUP_PROP_REDUCED_RESOLUTION_WINDOW,//
    /*  35  */      EMD_SIGNUP_PROP_XTAG_HANDLE,
    /*  36  */      EMD_SIGNUP_PROP_IS_PARENTAL_LOCK,//
    /*  37  */      EMD_SIGNUP_PACK_PROP_DELETED,//
    /*  38  */      EMD_SIGNUP_PROP_IS_TRANSCODE,//
    /*  39  */      EMD_SIGNUP_PROP_HASHED_CRID,
    /*  40  */      EMD_SIGNUP_PROP_CRIDRES_STATE,
    /*  41  */      EMD_SIGNUP_PACK_PROP_TEMP,//
    /*  42  */      EMD_SIGNUP_PROP_MANREC_TIME,
    /*  43  */      EMD_SIGNUP_PROP_MANREC_DURATION,
    /*  44  */      EMD_SIGNUP_PROP_MANREC_LOCATOR,
    /*  45  */      EMD_SIGNUP_PROP_MANREC_REOCCUR,
    /*  46  */      EMD_SIGNUP_PACK_PROP_MANREC,//
    /*  47  */      EMD_SIGNUP_PROP_SIGNUP_DELETION_FLAGS,
    /*  48  */      EMD_SIGNUP_PROP_EXPIRE_TIME_OLD,
    /*  49  */      EMD_SIGNUP_PROP_UTC_OFFSET_LAST_BOOK,
    /*  50  */      EMD_SIGNUP_PROP_TRANSCODE_PROFILES,
    /*  51  */      EMD_SIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD,//
    /*  52  */      EMD_SIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL,//
    /*  53  */      EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB,
    /*  54  */      EMD_SIGNUP_PROP_EPISODE_START_TIME,
    /*  55  */      EMD_SIGNUP_PROP_MEDIA,
    /* 56  */       EMD_SIGNUP_PROP_LOCAL_PLANNER_SYNC_FLAGS,
#ifdef ENABLE_LP64_SUPPORT
                    EMD_SIGNUP_PROP_MAX,
                    EMD_SIGNUP_PROP_64BIT_MAX = 0X7FFFFFFFFFFFFFFF
#else
    /*  56  */      EMD_SIGNUP_PROP_MAX
#endif
} EMD_SIGNUP_PROP;

/*
*These can also be used to add indexing.on signup table.
* Add configuration under 'PVR_DB_TRANSCODE_TABLE_INDEXING' section in db_pvr.cfg
*/
typedef enum _emd_transcode_prop_
{
    /*  00  */      EMD_TRANSCODE_PROP_PROGRAMID = 0,
    /*  01  */      EMD_TRANSCODE_PROP_TRANSCODEID,
    /*  02  */      EMD_TRANSCODE_PROP_TRANSCODE_STATE,
    /*  03  */      EMD_TRANSCODE_PROP_TRANSCODE_PROFILE,
    /*  04  */      EMD_TRANSCODE_PROP_PARTIAL_CONTENT,
    /*  05  */      EMD_TRANSCODE_PROP_QUEUE_POSITION,
    /*  06  */      EMD_TRANSCODE_PROP_SIZE_ON_DISK,
    /*  07  */      EMD_TRANSCODE_PROP_TRANSFORM_PERCENTAGE,
    /*  08  */      EMD_TRANSCODE_PROP_DOWNLOAD_URI,
    /*  09  */      EMD_TRANSCODE_PROP_ERROR,
    /*  10  */      EMD_TRANSCODE_PROP_LAST_ERROR,
    /*  11  */      EMD_TRANSCODE_PROP_START_TIME,
    /*  12  */      EMD_TRANSCODE_PROP_MSP_SESSION_STATE,
    /*  13  */      EMD_TRANSCODE_PROP_SUSPENDED_REASON_CODE,
    /*  14  */      EMD_TRANSCODE_PROP_MSP_SESSION_RESUME_ORDER,
    /*  15  */      EMD_TRANSCODE_PROP_MSP_IS_SESSION_TO_BE_STARTED,
    /*  16  */      EMD_TRANSCODE_PROP_MSP_SESSION_TYPE,
    /*  17  */      EMD_TRANSCODE_PROP_MSP_SESSION_CONFIG_OPTIONS,
    /*  18  */      EMD_TRANSCODE_PROP_MSP_SSCHEDULE_REASON,
    /*  19  */      EMD_TRANSCODE_PROP_MSP_REORDER_STATUS,
    /*  20  */      EMD_TRANSCODE_PROP_MSP_DURATION_REAL,
    /*  21  */      EMD_TRANSCODE_PROP_MSP_DURATION,
    /*  22  */      EMD_TRANSCODE_PROP_MSP_STRATEGY_TRANSCODE,
    /*  23  */      EMD_TRANSCODE_PROP_IS_SIDELOADABLE,
    /*  24  */      EMD_TRANSCODE_PROP_DISK_QUOTA_ID,
    /*  25  */      EMD_TRANSCODE_PROP_BOOKING_TIME,
    /*  26  */      EMD_TRANSCODE_PROP_BOOKING_TYPE,
    /*  27  */      EMD_TRANSCODE_PROP_BOOKING_CLIENT_ID,
    /*  28  */      EMD_TRANSCODE_PROP_IS_SYNC_WITH_XDB,
    /*  29  */      EMD_TRANSCODE_PROP_AUDIO_LANGUAGE,
    /*  30  */      EMD_TRANSCODE_PROP_SUBTITLE_LANGUAGE,
    /*  31  */      EMD_TRANSCODE_PROP_TRANSCODE_SIGNUP_ID,
    /*  32  */      EMD_TRANSCODE_PROP_SERIES_ID,
    /*  33  */      EMD_TRANSCODE_PROP_IS_LINKED_TO_SERIES_TRANSCODE, /* if transcode item belongs to SERIES Transcode */
#ifdef ENABLE_LP64_SUPPORT
                    /* This is a hack to get the sizeof(EMD_TRANSCODE_PROP) as 8 bytes .The value 0X7FFFFFFFFFFFFFFF is random.
                     * Any value that requires storage of  more that 4bytes will do */
    /* END */       EMD_TRANSCODE_PROP_MAX, /*!< @brief Max/Invalid */
                    EMD_TRANSCODE_PROP_64BIT_MAX = 0X7FFFFFFFFFFFFFFF
#else
    /* END */       EMD_TRANSCODE_PROP_MAX /*!< @brief Max/Invalid */
#endif
} EMD_TRANSCODE_PROP;

/* Trans_signup Table fields name which is created in Signup db*/
typedef enum _emd_trans_signup_prop_
{
    /*  00  */      EMD_TRANS_SIGNUP_PROP_SRC_ID = 0,
    /*  01  */      EMD_TRANS_SIGNUP_PROP_TRANS_ID,
    /*  02  */      EMD_TRANS_SIGNUP_PROP_FLAGS, /* Refer : DBP_SERIES_TRANSCODE_FLAGS */
    /*  03  */      EMD_TRANS_SIGNUP_PROP_TRANSCODE_PROFILES,
    /*  04  */      EMD_TRANS_SIGNUP_PROP_AUDIO_LANGUAGE,
    /*  05  */      EMD_TRANS_SIGNUP_PROP_SUBTITLE_LANGUAGE,
    /*  06  */      EMD_TRANS_SIGNUP_PROP_SERIES_ID,

    /*  07  */      EMD_TRANS_SIGNUP_PROP_MAX
} EMD_TRANS_SIGNUP_PROP;

typedef enum _emd_deleted_prop_
{
    /*  00  */      EMD_DELETED_PROP_PROGRAMID = 0,
    /*  01  */      EMD_DELETED_PROP_DOWNLOAD_ID,

#ifdef ENABLE_LP64_SUPPORT
                    /* This is a hack to get the sizeof(EMD_DELETED_PROP) as 8 bytes .The value 0X7FFFFFFFFFFFFFFF is random.
                     * Any value that requires storage of  more that 4bytes will do */
    /* END */       EMD_DELETED_PROP_MAX, /*!< @brief Max/Invalid */
                    EMD_DELETED_SYNC_PROP_64BIT_MAX = 0X7FFFFFFFFFFFFFFF
#else
    /* END */       EMD_DELETED_PROP_MAX /*!< @brief Max/Invalid */
#endif
} EMD_DELETED_PROP;

typedef enum _emd_poster_prop_
{
    /*  00  */      EMD_POSTER_PROP_PROGRAMID = 0,
    /*  01  */      EMD_POSTER_PROP_MAX
}EMD_POSTER_PROP;

/* stream component (elementary stream) definition type */
typedef enum _dbp_stream_definition_type_
{
    DBP_STREAM_DEFINITION_TYPE_UNDEF = 0,

    DBP_STREAM_DEFINITION_TYPE_VIDEO_SD,        /* "standard" definition video */
    DBP_STREAM_DEFINITION_TYPE_VIDEO_HD,        /* "high" definition video */
    DBP_STREAM_DEFINITION_TYPE_VIDEO_3D,

    /* TBD define other  streams definitions - e.g. audio ? */
    /* DBP_STREAM_DEFINITION_TYPE_AUDIO_xxx,  X definition audio */

    DBP_STREAM_DEFINITION_TYPE_LAST             /* dummy - last enum value */
} DBP_STREAM_DEFINITION_TYPE;


/* These values describe the possible booking types for #EMD_PLANNER_PROP_BOOKING_TYPE property*/
typedef enum _dbp_booking_type_ {
    DBP_BOOKING_TYPE_UNDEF      = 0x00,         /* brief Undefined booking type. */

    DBP_BOOKING_TYPE_EXPLICIT   = 0x01,         /* brief Booking was performed explicitly by the viewer. */
    DBP_BOOKING_TYPE_RECURRING  = 0x02,         /* brief Whether the booking is recurring or single. */
    DBP_BOOKING_TYPE_PUSH       = 0x04,         /* brief Content is pushed. */
    DBP_BOOKING_TYPE_PULL       = 0x08,         /* brief Content is pulled. */
    DBP_BOOKING_TYPE_REMBOOK    = 0x80,         /* brief Content is rembook. */
    DBP_BOOKING_TYPE_SERIES     = 0x100,        /* brief Content is part of a series. */
    DBP_BOOKING_TYPE_FIND       = 0x200,        /* brief Content is "find" (i.e. part of a search). */
    DBP_BOOKING_TYPE_OPTIONAL   = 0x400,        /* brief Content is an "optional" software download event (applies to DIRECTV only).*/
    DBP_BOOKING_TYPE_PROMO      = 0x800,        /* brief  Content is pushed promo */
    DBP_BOOKING_TYPE_XADS       = 0x1000,       /* brief Content is an Ad. */
    DBP_BOOKING_TYPE_TRANSCODE  = 0x2000,
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
    DBP_BOOKING_TYPE_REMBOOK_OPERATOR_INITIATED = 0x8000,   /*!< @brief Content is operator initiated remote booking. */
#endif /*ENABLE_REMOTE_OPERATOR_BOOKING */
    DBP_BOOKING_TYPE_LAST                       /* dummy - last enum value */
} DBP_BOOKING_TYPE;

/* These values describe the possible booking source for #EMD_PLANNER_PROP_BOOKING_SOURCE property*/
typedef enum _dbp_booking_source_
{
    DBP_BOOKING_SOURCE_UNDEF,               /*!< @brief Undefined Booking Source */

    DBP_BOOKING_SOURCE_USER,                /*!< @brief Booked By User */
    DBP_BOOKING_SOURCE_REMOTE,              /*!< @brief Booked Remotely */
    DBP_BOOKING_SOURCE_BOOKABLE_PROMO,       /*!< @brief Promo booking */
    DBP_BOOKING_SOURCE_PUSH_SIGNUP,         /*!< @brief Push */
    DBP_BOOKING_SOURCE_SERIES_SIGNUP,       /*!< @brief Series */
    DBP_BOOKING_SOURCE_TIME_BASED_SIGNUP,   /*!< @brief Time Based */
    DBP_BOOKING_SOURCE_DYNAMIC,             /*!< @brief Dynamic */

    DBP_BOOKING_SOURCE_LAST                  /*!< @brief Last value of Booking Source */
} DBP_BOOKING_SOURCE;

/*
 * Values describing the status of the content acquisition.
 * They are used for the EMD_PLANNER_PROP_CONTENT_STATUS property.
 */
typedef enum _dbp_content_status_ {
    DBP_CONTENT_STATUS_ILLEGAL          = 0,    /* No available status*/
    DBP_CONTENT_STATUS_NO_CONTENT       = 1,    /* No content available*/
    DBP_CONTENT_STATUS_PARTIAL          = 2,    /* Only part of the content is available */
    DBP_CONTENT_STATUS_ALL              = 3,    /* All content so far is available */
    DBP_CONTENT_STATUS_CORRUPTED        = 4,    /* Content is corrupted and cannot be accessed */
    DBP_CONTENT_STATUS_LAST                     /* Dummy last value */
} DBP_CONTENT_STATUS;


/*
 * Values describing the status of the recording request.
 * They are used for the EMD_PLANNER_PROP_RECORD_BOOKING_STATUS
 * and EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS property.
 */
typedef enum _dbp_booking_status_ {
    DBP_BOOKING_STATUS_ILLEGAL          = 0,    /* No available status*/
    DBP_BOOKING_STATUS_BOOKED           = 1,    /* Event booked for recording*/
    DBP_BOOKING_STATUS_STARTING         = 2,    /* Event is starting record process*/
    DBP_BOOKING_STATUS_IN_PROGRESS      = 3,    /* Event is currently recording */
    DBP_BOOKING_STATUS_ENDING           = 4,    /* Event is ending recording process*/
    DBP_BOOKING_STATUS_ENDED            = 5,    /* Event recording has ended */
    DBP_BOOKING_STATUS_SUSPENDED        = 6,    /* Event recording is temporarily suspended */
    DBP_BOOKING_STATUS_LAST                     /* Dummy last value */
} DBP_BOOKING_STATUS;

typedef enum _dbp_media_session_state_ {

    DBP_SESSION_STATE_UNDEF = 0,      /* Initial Session State */
    DBP_SESSION_STATE_QUEUED,         /* Session is Queued */
    DBP_SESSION_STATE_ACTIVE,         /* Session is Active -- Download / Upload / Streaming is in progress */
    DBP_SESSION_STATE_SUSPENDED,      /* Session is Suspended -- Retry Failed / Paused by User */
    DBP_SESSION_STATE_SCHEDULED,      /* Session is scheduled to start at particular time */
    DBP_SESSION_STATE_COMPLETED       /* Session is completed -- Either failed / downloaded completely */
} DBP_MEDIA_SESSION_STATE;

/*
 *  To send the results from DP to LPS - similar to that of XTV to LPS
 */
typedef union _dbp_result_notification_ {
    BYTE    signed_char_val[4];             /* 4 1-byte signed data */
    UBYTE   unsigned_char_val[4];           /* 4 1-byte unsigned data */
    SHORT   signed_short_val[2];            /* 2 2-bytes signed data */
    USHORT  unsigned_short_val[2];          /* 2 2-bytes unsigned data */
    LONG    signed_val;                     /* 4-bytes signed data */
    ULONG   unsigned_val;                   /* 4-bytes unsigned data*/
} DBP_RESULT_NOTIFICATION;

typedef enum _dbp_client_notify_type_ {
    DBP_CLIENT_NOTIFY_TYPE_NONE = 0,
    DBP_CLIENT_NOTIFY_TYPE_FUNCTION,        /* The callback function to be used for native code clients. */
    DBP_CLIENT_NOTIFY_TYPE_EPG_APP,         /* The notification mechanism used by non-native EPG applications. */
    DBP_CLIENT_NOTIFY_TYPE_INTERACTIVE_APP, /* The notification mechanism used by interactive applications. */
    DBP_CLIENT_NOTIFY_TYPE_LAST             /* enum last value */
} DBP_CLIENT_NOTIFY_TYPE;


typedef enum _EMD_PLANNER_EVENT_
{
    EMD_PLANNER_EVENT_BOOKED_PROGRAM                      = 0xFF01,
    EMD_PLANNER_EVENT_PROCESS_CDVR_CACHE_PPS_RESPONSE     = 0xFF02,
    EMD_PLANNER_EVENT_CDVR_CACHING_TIMER_TIMEOUT          = 0xFF03,
    EMD_PLANNER_EVENT_CDVR_CACHE_CONNECTIVITY_STATUS      = 0xFF04,
    EMD_PLANNER_EVENT_MODE_CHANGED                        = 0xFF05,
    EMD_PLANNER_EVENT_ALARM_FIRED                         = 0xFF06,
    EMD_PLANNER_EVENT_DB_OPEN_NOTIFICATION                = 0xFF07,
    EMD_PLANNER_EVENT_DB_CLOSE_NOTIFICATION               = 0xFF08,
    EMD_PLANNER_EVENT_VOD_POSTER_DLD_COMPLETE = 0xFF09,
    EMD_PLANNER_EVENT_VOD_POSTER_DLD_WRITE = 0xFF0A,
    EMD_PLANNER_EVENT_CONNECTIVITY_STATUS = 0xFF0B,
    EMD_PLANNER_EVENT_DELETION_ALARM_FIRED = 0xFF0C,
    EMD_PLANNER_EVENT_DB_COMPLETE_NOTIFICATION = 0xFF0D,
    EMD_PLANNER_EVENT_LAST
} EMD_PLANNER_EVENT;

/** @brief System mode */

typedef enum _dvr_system_mode_
{
   DVR_SYSTEM_MODE_NONE = 0,
   DVR_SYSTEM_MODE_LIVE,
   DVR_SYSTEM_MODE_PVR
} DVR_SYSTEM_MODE;

/* Bit mask */
typedef enum EMD_DELETION_TYPE_
{
    EMD_DELETION_TYPE_UNDEF             = 0x00000000,
    EMD_DELETION_TYPE_PDL_GROUP         = 0x00000001
}EMD_DELETION_TYPE;

/** @brief notification payload */
typedef struct _dbp_notify_pl_
{
    ULONG   identifier;                     /* Array of Identifiers */
    ULONG   reason;                         /* A value from the #XNOTIFY_TYPE enumeration */
    DBP_RESULT_NOTIFICATION result;         /* extra parameter - depends on the message type */
    DBP_CONTENT_ELEMENT *content_element;
    DBP_DB_TYPE db_type;
} DBP_NOTIFY_PL;

#define DP_DB_PLANNER_MAX_UPDATED_PROPERTIES    10

/** @brief notification payload */
typedef struct _dbp_notify_registered_prop_update_pl_
{
    ULONG   identifier;                     /* Array of Identifiers */
    ULONG num_of_properties;
    DP_CONTENT_PROPERTY updated_props[DP_DB_PLANNER_MAX_UPDATED_PROPERTIES];
} DBP_NOTIFY_REGISTERED_PROP_UPDATE_PL;


typedef struct _dp_delete_content_req_param_
{
    DP_CONTENT_ELEMENT *dp_content_element;
    DBP_DB_TYPE db_type;
}DP_DELETE_CONTENT_REQ_PARAM;

/*
 * Delete array of programs
 */
typedef struct _dbp_del_prog_id_
{
    ULONG prog_id;                          /* program id to delete */
    SYSTEM_STATUS sstatus;                  /* Deleted status */
} DBP_DEL_PROGRAM;

/*
 * Delete content
 */
typedef struct _dp_del_content_
{
    union
    {
        ULONG prog_id;
        ULONG transcode_id;
    } content;
    DBP_DB_TYPE db_type;
    SYSTEM_STATUS sstatus;
} DP_DEL_CONTENT;


/** @brief Enuemration listing the Search Results Sort Orders exposed by GSA. */
typedef enum _dbp_sort_order
{
    DBP_SORT_ORDER_UNDEF,        /*!< @brief Undefined Result Sort Order. */
    DBP_SORT_ORDER_ASCENDING,    /*!< @brief Results sorted in Ascending Order. */
    DBP_SORT_ORDER_DESCENDING,   /*!< @brief Results sorted in Descending Order. */
    DBP_SORT_ORDER_LAST_VALUE    /*!< @brief Last Value of Result Sort Order. */
}DBP_SORT_ORDER;

/*! @brief Structure used to set the Sort Criterion for a Search Session. */
typedef struct _dbp_sort_criterion
{
    EMD_PLANNER_PROP    field_type;   /*!< @brief Field on which to sort the search results. */
    DBP_SORT_ORDER      order_type;   /*!< @brief Order of the search results. */
}DBP_SORT_CRITERION;


/*! @brief Structure used to set Multi-level Sort options for a Search Session. */
typedef struct _dbp_sort_criteria_list
{
    DBP_SORT_CRITERION  criteria[DBP_MAX_SORT_CRITERIA];    /*!< @brief Sort Criteria to be applied */
    ULONG               num_sort_criterion;                 /*!< @brief Number of Sort criteria Set */
}DBP_SORT_CRITERIA_LIST;


typedef struct _dbp_delete_request_
{
    UBYTE   *filter_str;
    EMD_DELETION_TYPE type;
}DBP_DELETE_REQUEST;

/*!
 *   Type of Booking
 */
typedef enum _DBP_BOOKING_PRI_TYPE_
{
    DBP_BOOKING_PRI_TYPE_UNDEF,                 /*!< @brief Undefined booking type */

    DBP_BOOKING_PRI_TYPE_REMINDER,              /*!< @brief Booked For Reminder */
    DBP_BOOKING_PRI_TYPE_RECORD,                /*!< @brief Booked For Recording */
    DBP_BOOKING_PRI_TYPE_SOFTWARE_DOWNLOAD,     /*!< @brief Booked For Software Download */
    DBP_BOOKING_PRI_TYPE_DOWNLOAD,              /*!< @brief Booked For PDL download */

    DBP_BOOKING_PRI_TYPE_LAST                   /*!< @brief Last Value Of Booking type */
} DBP_BOOKING_PRI_TYPE;

/*!
 *   Base Type
 */
typedef enum _DBP_BOOKING_BASE_TYPE_
{
    DBP_BOOKING_BASE_TYPE_UNDEF,                /*!< @brief Undefined BASE TYPE */
    DBP_BOOKING_BASE_TYPE_TIMER,                /*!< @brief Time based */
    DBP_BOOKING_BASE_TYPE_EPG,                  /*!< @brief Event based */
    DBP_BOOKING_BASE_TYPE_DOWNLOAD,             /*!< @brief Download */
    DBP_BOOKING_BASE_TYPE_AUTOTUNE,             /*!< @brief Autotune */

    DBP_BOOKING_BASE_TYPE_LAST                  /*!< @brief Last value of record status */
} DBP_BOOKING_BASE_TYPE;

/*!
  *   Booking Details
  */
typedef struct _DBP_BOOKING_DETAILS_
{
    DBP_BOOKING_PRI_TYPE    booking_type;
    DBP_BOOKING_BASE_TYPE   base_type;
    DBP_BOOKING_SOURCE      booking_source;
} DBP_BOOKING_DETAILS;

typedef enum _DBP_SERIES_TRANSCODE_FLAGS_
{
    DBP_SERIES_TRANSCODE_FLAGS_UNDEF = 0,

    DBP_SERIES_TRANSCODE_FLAGS_TEMP_ADD                         = 0x01,
    DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL                         = 0x02,
    DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE                       = 0x04,
    DBP_SERIES_TRANSCODE_FLAGS_DELETE_ALL                       = 0x08,
    DBP_SERIES_TRANSCODE_FLAGS_DELETE_SIGNUP_RETAIN_TRANSCODED  = 0x10,

    DBP_SERIES_TRANSCODE_FLAGS_MAX = 0xFFFF
} DBP_SERIES_TRANSCODE_FLAGS;

typedef struct _DP_TERTIARY_METADATA
{
    ULONG production_year;
    ULONG episode_number;
    ULONG season_number;
} DP_TERTIARY_METADATA;

typedef enum
{
    RMD_STRING_TYPE_LONG_SYNOPSIS   = 0x03,
    RMD_STRING_TYPE_CAST_NAME    = 0x14,
    RMD_STRING_TYPE_DIRECTOR_NAME    = 0x15
}DP_RMD_STRING_TYPE;

typedef struct _DP_RICH_METADATA_STRING
{
    UBYTE   long_synopsis[DBP_RMD_MAX_LONG_SYNOPSIS];
    UBYTE   * cast_name;
    UBYTE   * director_name;
} DP_RICH_METADATA_STRING;


/*****************************************************************************
*
* Function Name :   DBP_InsertDeletedContent
* Description   :   Add item to DELETED table.
*
* Parameters    :   _in_ *content_element  program information
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if AddContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_InsertDeletedContent(_in_ DBP_CONTENT_ELEMENT *content_element);

/*****************************************************************************
*
* Function Name :   DBP_InsertDVRContent
* Description   :   Add the multiple content into MasterDB(EvoDB)-which is provided by the Client.
*                   - If no program ID then PPVR will generate ID
*                   - If valid program ID i.e.,XTV case for dynamic events, PPVR
*                       will use the Id to insert the row
*                   - To insert multiple rows in a single shot, the list of column
*                       name and column values should be matching. i.e num_of_properties
*                       and content_property->pvr_property_id should be matching for all
*                       of num_of_contents.
*
* Parameters    :   _in_ *content_element array of program information
*                   _in_ num_of_contents
*                   _out_ *prog_ids array of program ids to client,
*                                   memory of size of 'num_of_programs' should from client
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if AddContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_InsertDVRContent(_in_ DBP_CONTENT_ELEMENT *content_element, _in_ ULONG num_of_contents,
    _out_ ULONG *prog_ids);

/*****************************************************************************
*
* Function Name :   DBP_AddItemToLocalCatalog
* Description   :   Add the multiple content into PSCServer(XTV/PSClite)-which is provided by the Client.
*                   - Fetches programid from PPVR
*                   - If valid program ID i.e.,XTV case for dynamic events, PPVR
*                       will use the Id to insert the row
*                   - To insert multiple rows in a single shot, the list of column
*                       name and column values should be matching. i.e num_of_properties
*                       and content_property->pvr_property_id should be matching for all
*                       of num_of_contents.
*
* Parameters    :   _in_ *content_element array of program information
*                   _in_ num_of_contents
*                   _in_ *program_ids - array of program ids of dp booked event
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if AddContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_AddItemToLocalCatalog(_in_ DBP_CONTENT_ELEMENT * content_element, _in_ ULONG num_of_contents,
    _in_ ULONG *program_ids);


/*****************************************************************************
*
* Function Name :   DBP_AddIPItemToLocalCatalog
* Description   :   Add the content into PSCServer(XTV)-which is provided by the Client.
*                   - Fetches programid from PPVR
*                   - If valid program ID i.e.,XTV case for dynamic events, PPVR
*                       will use the Id to insert the row
*
* Parameters    :   _in_ *content_element array of program information
*                   _in_ *program_ids - array of program ids of dp booked event
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if AddContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_AddIPItemToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *content_element,_in_ ULONG program_id);

/*****************************************************************************
*
* Function Name :   DBP_AddContent
* Description   :   Add the multiple content into PVR-which is provided by the Client.
*                   - If no program ID then PPVR will generate ID
*                   - If valid program ID i.e.,XTV case for dynamic events, PPVR
*                       will use the Id to insert the row
*                   - To insert multiple rows in a single shot, the list of column
*                       name and column values should be matching. i.e num_of_properties
*                       and content_property->pvr_property_id should be matching for all
*                       of num_of_programs.
*
* Parameters    :   _in_ *content_element array of program information
*                   _in_ num_of_programs,
*                           if content is download content, booking multiple entries are not supported
*                   _out_ *prog_ids array of program ids to client,
*                           memory of size of 'num_of_programs' should from client
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if AddContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_AddContent(_in_ DBP_CONTENT_ELEMENT *update_content_element, _in_ ULONG num_of_programs,
    _out_ ULONG *xtv_prog_id);

/*****************************************************************************
*
* Function Name :   DBP_DeleteContent
* Description   :   deprecated:use DBP_DeleteContentEx and DBP_DeleteLocalCatalog
*                   Delete the content from PVR - where the Content provided by the client
*
* Parameters    :   _in_ program_id
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_DeleteContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_DeleteContent(_in_ ULONG program_id);

/*****************************************************************************
*
* Function Name :   DP_DB_DeleteContent
* Description   :   deprecated:use DBP_DeleteContentEx.
*                   deletes content element from local catalog and evodb.
*
* Parameters    :   _in_ DP_DEL_CONTENT *del_content.
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if succeeds to delete the content.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DP_DB_DeleteContent(_in_ DP_DEL_CONTENT *del_content);


/*****************************************************************************
*
* Function Name :   DBP_DeleteDVRContent
* Description   :   deprecated:use DBP_DeleteContentEx extending source as i/p.
*                   Delete the content from PVR - where the Content provided by the client
*
* Parameters    :   _in_ DBP_CONTENT_ELEMENT,
*                   filter_str - if complex filter queries needs to be passed by the clients
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DeleteContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_DeleteDVRContent(_in_ DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str);

/*****************************************************************************
*
* Function Name :   DBP_DeleteLocalCatalog
* Description   :   deprecated:use DBP_DeleteContentEx extending source as i/p.
*                   Delete the local content
*
* Parameters    :   _in_out_ DBP_CONTENT_ELEMENT - return status of each ids
*                   _in_ num_of_contents
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if one of DeleteContent is success.
*                                 - DP_API_STATUS_NOT_OK - if none is deleted
*
*****************************************************************************/

SYSTEM_STATUS DBP_DeleteLocalCatalog(_in_out_ DP_DEL_CONTENT *program_content, _in_ USHORT num_of_contents);


/*****************************************************************************
*
* Function Name :   DBP_GetContent
* Description   :   Retrieve the content list with the content properties - requested by the client
*
* Parameters    :   _in_ *content_request
*                   _in_ *content_result
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_GetContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_GetContent(_in_ DBP_CONTENT_REQUEST *content_request,
                                    _out_ DBP_CONTENT_RESULT *content_result);

/*****************************************************************************
*
* Function Name :   DBP_GetContentBySqlQuery
* Description   :   Retrieve the content list with the content properties both EMD_property and virtual- requested by the client
*   client will pass the complete sql query instead of filter.
* this api to be called only in planner collapsed use case at this moment,

*
* Parameters    :   _in_ *content_request
*                   _out_ *content_result
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_GetContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_GetContentBySqlQuery(_in_ DBP_CONTENT_REQUEST *content_request,
                             _out_ DBP_CONTENT_RESULT *content_result);

/*****************************************************************************
*
* Function Name :   DBP_UpdateContent
* Description   :   Preferred to update only reminders (for PVR use
*                   DBP_UpdatePVRContent) - where the list of
*                   Content/Filters provided by the client. Multiple programs
*                   can be updated at once. Update properties/values would be
*                   applied at once for all the given programs
*
*                   <NOTE> Thi API being used in LPS, which will be removed once
*                   PPM-EvoDB booking flow ompletely realized, so not recommended
*                   to use further
*
* Parameters    :   _in_ *update_content_element program information
*                   _in_ *filter_content_element filter information
*                   _in_ num_of_programs
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_UpdateContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_UpdateContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_programs);

/*****************************************************************************
*
* Function Name :   DBP_UpdatePVRContent
* Description   :   Update the content from PVR - where the list of
*                   Content/Filters provided by the client. Multiple programs
*                   can be updated at once. Update properties/values would be
*                   applied at once for all the given programs
*
*                   <NOTE> Thi API being used in LPS, which will be removed once
*                   PPM-EvoDB booking flow ompletely realized, so not recommended
*                   to use further
*
* Parameters    :   _in_ *update_content_element program information
*                   _in_ *filter_content_element filter information
*                   _in_ num_of_programs
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_UpdateContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_UpdatePVRContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents);

/*****************************************************************************
*
* Function Name :   DBP_UpdateContentToLocalCatalog
* Description   :   Update the content from PSCServer(XTV/PSClite) - where the list of
*                   Content/Filters provided by the client. Multiple programs
*                   can be updated at once. Update properties/values would be
*                   applied at once for all the given programs
*
* Parameters    :   _in_ *update_content_element program information
*                   _in_ *filter_content_element filter information
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_UpdateContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_UpdateContentToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element);

/*****************************************************************************
*
* Function Name :   DBP_UpdateDVRContent
* Description   :   Update the content from MasterDB(EvoDB) - where the list of
*                   Content/Filters provided by the client. Multiple programs
*                   can be updated at once. Update properties/values would be
*                   applied at once for all the given programs
*
* Parameters    :   _in_ *update_content_element program information
*                   _in_ *filter_content_element filter information
*                   _in_ num_of_contents
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_UpdateContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_UpdateDVRContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents);

/*****************************************************************************
*
* Function Name :   DBP_GetContentCount
* Description   :   deprecated Use:DBP_GetContentCountEx
*					Retrieve the Count of results for the matching filters requested
*
* Parameters    :   _in_ *filter_content_element filter information
*                   _out_ *total_count - Returns count
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_GetContentCount call is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_GetContentCount(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                  _out_ ULONG *total_count);

/* deprecated Use:DBP_GetContentCountEx */
SYSTEM_STATUS DBP_GetContentCountByFilter(_in_ UBYTE *filter,
                             _out_ ULONG *result_count);


/*****************************************************************************
*
* Function Name :   DBP_GetContentCountEx
* Description   :   Retrieve Count for the matching filters requested
*
* Parameters    :   _in_out_ *req_res ip and op information
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_GetContentCountEx call is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_GetContentCountEx(_in_out_ DBP_CONTENT_REQUEST_RESULT *req_res);

/*****************************************************************************
*
* Function Name :   DBP_FormatContentQuery
* Description   :   deprecated Use:DBP_FormatContentQueryEx
*                   Forms query for WHERE condition for one arguement
*
* Parameters    :   _in_ where_props - filter properties and values
*                   _out_ sql_query - output filter string
*
* Returns       :   ULONG - length of string filled
*
*****************************************************************************/

ULONG DBP_FormatContentQuery(_in_ DBP_CONTENT_ELEMENT *where_props,
                             _out_ UBYTE *sql_query);

/*****************************************************************************
*
* Function Name :   DBP_FormatWhereQueryUsingSingleConjunction
* Description   :   deprecated Use:DBP_FormatContentQueryEx
*                   Forms query for WHERE condition with default operator AND
*
* Parameters    :   _in_ where_props - filter properties and values
*                   _in_ conjunction - conjuction operator like AND/OR
*                   _out_ sql_query - output filter string
*
* Returns       :   ULONG - length of string filled
*
*****************************************************************************/

ULONG DBP_FormatWhereQueryUsingSingleConjunction(_in_ DBP_CONTENT_ELEMENT *where_props,
                            _in_ UBYTE *conjunction,
                            _out_ UBYTE *sql_query);

/*****************************************************************************
*
* Function Name :   DBP_FormatContentQueryEx
* Description   :   Forms query for WHERE condition
*
* Parameters    :   _in_ where_props - filter properties and values
*                           _in_ operator - comparision operators like =/ !=/</>/<=/>=
*                   _in_ conjunction - conjuction operator like AND/OR
*                   _out_ sql_query - output filter string
*
* Returns       :   ULONG - length of string filled
*
*****************************************************************************/

ULONG DBP_FormatContentQueryEx(_in_ DBP_DB_TYPE db_type,
							_in_ DBP_CONTENT_ELEMENT *where_props,
                            _in_ UBYTE *m_operator,
                            _in_ UBYTE *conjunction,
                            _out_ UBYTE *sql_query);

/*****************************************************************************
*
* Function Name :   DBP_StartChangeProcess
* Description   :   Start the properties change process. Direct call to XTV
*
* Parameters    :   _in_ prog_id
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_StartChangeProcess call is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_StartChangeProcess(_in_ ULONG prog_id);

/*****************************************************************************
*
* Function Name :   DBP_FinishChangeProcess
* Description   :   Finishes the process. Direct call to XTV
*
* Parameters    :   _in_ prog_id
*                   _in_ commit - TRUE to save the update else FALSE
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_FinishChangeProcess call is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_FinishChangeProcess(_in_ ULONG prog_id, _in_ BOOLEAN commit);


/*****************************************************************************
*
* Function Name :   Depercated:DBP_SetValueForProgID
* Description   :   deprecated. Manipulate at caller place
*                   Utility to update properties for provided program id.
*                   Refer: EMD_PLANNER_PROP for list of properties
*
* Parameters    :   _in_ ULONG program_id
*                   _in_ DBP_CONTENT_PROPERTY
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if API call is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_SetValueForProgID(_in_ ULONG program_id,
                                    _in_ DBP_CONTENT_PROPERTY *update_prop);

/*****************************************************************************
*
* Function Name :   Deprecated:DBP_GetProgramIDFromEventRef use Prepared stmt
* Description   :   Get Program ID based on EventRef and Time
*
* Parameters    :   _in_ DVB_EVENT_REF
*                   _in_ time_val,
*                   _in_ use_start_time, - Consider Time if flag is TRUE
*                   _out_ *program_id
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if API call is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/

SYSTEM_STATUS DBP_GetProgramIDFromEventRef(_in_ DVB_EVENT_REF *event_ref,
                                           _in_ ULONG time_val,
                                           _in_ BOOLEAN use_start_time,
                                           _out_ ULONG *program_id,
                                           _out_ BOOLEAN *is_rb);

/*****************************************************************************
*
* Function Name :   DBP_GetContentProperties
* Description   :   Deprecated use DBP_GetContentPropertiesEx
*                   Get properties of a single content from PLANNER based on Program ID
*
*
* Parameters    :   _in_ prog_id of the content
*                   _out_ *result list of properties for the content
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if API call is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_GetContentProperties(_in_ ULONG prog_id, _in_out_ DBP_CONTENT_ELEMENT * result);

/*****************************************************************************
*
* Function Name :   DBP_GetCDSProperties
* Description   :   Deprecated use DBP_GetContentPropertiesEx
*                   Get properties of a single content from PLANNER based on Program ID
*
* Parameters    :   _in_ prog_id of the content
*                   _out_ *result list of properties for the content
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if API call is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_GetCDSProperties(_in_ ULONG prog_id, _in_ void *res_hndl, _in_out_ DBP_CONTENT_ELEMENT * res_data);

#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (ENABLE_CDVR_CACHE_SUPPORT)
/******************************************************************************
*  Function Name : PVR_PostEventToPVRTask
******************************************************************************/
/*!
*  \brief         This function will post event to PVR DB task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVR_PostEventToPVRTask( uint32_t event, const void *payload,
    uint32_t payload_length);
#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM || ENABLE_CDVR_CACHE_SUPPORT */

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
/******************************************************************************
*  Function Name : PVRDB_GetMediaObject
******************************************************************************/
/*!
*  \brief         This function is used to get Media object from Event DB.
*
* Parameters    : __OUT__ media - Memory has to be allocated by caller.
*                 __IN_OUT__ len - Size of media as input and size of media as output
*                 __IN_ locator - locator of event whose media object needs to be fetched.
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_GetMediaObject(UBYTE *media, USHORT *len, LOCATOR *locator);

/******************************************************************************
*  Function Name : PVRDB_RegisterWithDBC
******************************************************************************/
/*!
*  \brief         Registers with DB client
*
* Parameters    :
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_RegisterWithDBC(void);

#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
/******************************************************************************
*  Function Name : PVRDB_HandleDBNotification
******************************************************************************/
/*!
*  \brief         Handles notifications from DB client
*
* Parameters    : __IN__ event:
*                        __IN__ payload: event payload
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_HandleDBNotification(uint32_t event, void *payload);
#endif /* ENABLE_EXTENDED_MHSI_SUPPORT */

#ifdef ENABLE_IBSI_SUPPORT
/******************************************************************************
*  Function Name : PVRDB_HandleDBNotification
******************************************************************************/
/*!
*  \brief         Handles notifications from DB client
*
* Parameters    : __IN__ event:
*                        __IN__ payload: event payload
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_HandleDBNotification(uint32_t event, void *payload);

/******************************************************************************
*  Function Name : PVRDB_GetMediaObjectEx
******************************************************************************/
/*!
*  \brief         This function is used to get Media object from Event DB.
*
* Parameters    : __OUT__ media - Memory has to be allocated by caller.
*                 __IN_OUT__ len - Size of media as input and size of media as output
*                 __IN_ locator - locator of event whose media object needs to be fetched.
*                 __IN_ evt_start_time - start time of event whose media object needs to be fetched.
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_GetMediaObjectEx(UBYTE *media, USHORT *len, ULONG content_id, ULONG evt_start_time, ULONG evt_end_time);

/******************************************************************************
*  Function Name : PVRDB_GetServiceLogoEx
******************************************************************************/
/*!
*  \brief         This function is used to get service logo url from service_logo DB.
*
* Parameters    : __OUT__ media - Memory has to be allocated by caller.
*                 __IN_OUT__ len - Size of media as input and size of media as output
*                 __IN_ locator - locator of event whose media object needs to be fetched.
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_GetServiceLogoEx(UBYTE *media, USHORT *len, LOCATOR *locator);

/******************************************************************************
*  Function Name : PVRDB_GetTertiaryMetadata
******************************************************************************/
/*!
*  \brief         This function is used to get Media object from Event DB.
*
* Parameters    : __OUT__ media - Memory has to be allocated by caller.
*                 __IN_OUT__ len - Size of media as input and size of media as output
*                 __IN_ locator - locator of event whose media object needs to be fetched.
*                 __IN_ evt_start_time - start time of event whose media object needs to be fetched.
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_GetTertiaryMetadata(ULONG content_id, ULONG evt_start_time, ULONG evt_end_time,
    DP_TERTIARY_METADATA *tertiary_metadata);
#endif /* defined ENABLE_IBSI_SUPPORT */
#endif

/******************************************************************************
*  Function Name : DBP_GetNumberPropertiesByEvtRef
******************************************************************************/
/*!
*  \brief           Deprecated use DBP_GetContentPropertiesEx
*                   This function is used to get array of number values by event ref
*
*                   Max of 25 properties support
*
* Parameters    : _in_ *event_ref
*                 _in_ time_val
*                 _in_ *pvr_prop_list
*                 _in_out_ *no_of_properties,
*                 _out_ *int_result_list
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/

SYSTEM_STATUS DBP_GetNumberPropertiesByEvtRef(
                                            _in_ DVB_EVENT_REF *event_ref,
                                            _in_ ULONG time_val,
                                            _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                            _out_ ULONG *int_result_list,
                                            _in_out_ USHORT *no_of_properties);

/******************************************************************************
*  Function Name : DBP_GetNumberPropertiesByEvtRefForSFRB
******************************************************************************/
/*!
*  \brief           Deprecated use DBP_GetContentPropertiesEx
*                   This function is used to get array of number values by event ref as similar to
*                   DBP_GetNumberPropertiesByEvtRef, but the only difference is that while fetching the
*                  program id (for the past event) during the rb playback, we should not check for the

*                  Is_Show property form the planner DB. so Here with the new api,we are getting the program
*                  ID by whithout considering the IS_SHOW property form DB.
*
*                   Max of 25 properties support
*
* Parameters    : _in_ *event_ref
*                 _in_ time_val
*                 _in_ *pvr_prop_list
*                 _in_out_ *no_of_properties,
*                 _out_ *int_result_list
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/

SYSTEM_STATUS DBP_GetNumberPropertiesByEvtRefForSFRB(
                                            _in_ DVB_EVENT_REF *event_ref,
                                            _in_ ULONG time_val,
                                            _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                            _out_ ULONG *int_result_list,
                                            _in_out_ USHORT *no_of_properties);

void DBP_SetCurrentSystemMode(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE new_mode);

/* This API can be called by middleware component only to get to know about DVR system status */
DVR_SYSTEM_MODE DBP_GetCurrentSystemMode(void);

void DBP_SetSystemMode(DVR_SYSTEM_MODE new_mode);

/* This API can be called by other than middleware component(like dCTAP via REF API ) to get to know about DVR system status */
DVR_SYSTEM_MODE DBP_GetCurrentDVRSystemMode(void);
void DBP_SetCurrentDVRSystemMode(DVR_SYSTEM_MODE new_mode);

uint32_t PVRDB_CFG_GetReadHandleCount(void);
uint32_t SIGNUP_CFG_GetReadHandleCount(void);
void DBP_StopDeviceActivity(USHORT old_state);

void DBP_ConfirmStopDeviceActivity(void);

void DBP_SetStorageState(BOOLEAN is_storage_active);

void DBP_GetStorageState(BOOLEAN *is_storage_active);

/******************************************************************************
*  Function Name : DBP_DeleteContentByFilter
******************************************************************************/
/*!
*  \brief         This function is used to delete content based on Filter Statement
*       1. If delete option type is EMD_DELETION_TYPE_PDL_GROUP then notify E_XPUSH_NOTIFY_SIGNUP_UPDATED
*
*                   Max of 25 properties support
*
* Parameters    : _in_ *delete_request (
*                 _in_ user_ctx
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS DBP_DeleteContentByFilter (_in_ DBP_DELETE_REQUEST *delete_request, _in_ ULONG user_ctx);

#ifdef ENABLE_SYNC_AND_GO
/*****************************************************************************
*
* Function Name :   DBP_UpdateTranscodeContent
* Description   :   Update the content from PVR - where the list of
*                   Content/Filters provided by the client. Multiple programs
*                   can be updated at once. Update properties/values would be
*                   applied at once for all the given programs
*
* Parameters    :   _in_ *update_content_element program information
*                   _in_ *filter_content_element filter information
*                   _in_ num_of_programs
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK /DP_API_STATUS_NOT_OK
*
*****************************************************************************/

SYSTEM_STATUS DBP_UpdateTranscodeContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents);
/*****************************************************************************
*
* Function Name :   DBP_DeleteTranscodeContent
* Description   :   Delete the content from PVR - where the Content provided by the client
*
* Parameters    :   _in_ DBP_CONTENT_ELEMENT,
*                   filter_str - if complex filter queries needs to be passed by the clients
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DeleteContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_DeleteTranscodeContent(_in_ DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str);

/*****************************************************************************
*
* Function Name :   DBP_InsertTranscodeContent
* Description   :   Add the multiple content into MasterDB(EvoDB)-which is provided by the Client.
*
* Parameters    :   _in_ *content_element array of program information
*                   _in_ num_of_contents
*                   _out_ *prog_ids array of transcode ids to client,
*                                   memory of size of 'num_of_programs' should from client
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
*****************************************************************************/
SYSTEM_STATUS DBP_InsertTranscodeContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                        _in_ ULONG num_of_contents,_out_ ULONG *prog_ids);
/*****************************************************************************
*
* Function Name :   DBP_AddTranscodeContent
* Description   :   Add the multiple content into PVR-which is provided by the Client.
*
* Parameters    :   _in_ *update_content_element array of program information
*                   _in_ num_of_programs,
*                           if content is download content, booking multiple entries are not supported
*                   _out_ *xtv_prog_id array of transcode ids to client,
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
*****************************************************************************/
SYSTEM_STATUS DBP_AddTranscodeContent(_in_ DBP_CONTENT_ELEMENT *update_content_element, _in_ ULONG num_of_programs,
    _out_ ULONG *xtv_prog_id);

SYSTEM_STATUS DBP_AddTranscodeContentFromXTV( _in_ DBP_CONTENT_ELEMENT *content_element,
                                                    _in_ ULONG num_of_contents);

#endif

/*****************************************************************************
*
* Function Name :   DBP_GetContentPropertiesEx
* Description   :   Retrieve from Table based on caller prepared statement index
*
* Parameters    :   _in_ *content_request and  _in_out_ *content_result
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
*****************************************************************************/
SYSTEM_STATUS DBP_GetContentPropertiesEx(_in_out_ DBP_CONTENT_REQUEST_RESULT *req_res);

/*****************************************************************************
*
* Function Name :   DBP_IsEventBooked
* Description   :   Utility to get booked content
*
* Parameters    :   _in_ XRECORD_BOOKING_STATUS
*                   _in_ XCONTENT_STATUS
*                   _in_ XEVENT_STATUS
*                   _out_ BOOLEAN
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
*****************************************************************************/
SYSTEM_STATUS DBP_Util_IsEventBooked(_in_ ULONG rec_booking_status,
                                     _in_ ULONG content_status,
                                     _in_ ULONG xtv_event_status,
                                     _out_ BOOLEAN *is_event_booked);

/*****************************************************************************
*
* Function Name :   DBP_DeleteContentEx
* Description   :   Delete the query content
*
* Parameters    :   _in_ *content_request
*                   _out_ *content_result
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_GetContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_DeleteContentEx(_in_ DBP_CONTENT_REQUEST *req);

/*
 * WARNING!!! CAUTION!!!
 * Usage of this API is very much restricted! Use the following rules strictly!
 * 1. Any interface should you need in data_provider planner/signup which doesn't
 *      have any role to play in data_provider at all, rather it is acting like a
 *      simple by-pass to some other component. Then this is the place to implement
 *      that action (get/set/combined). This will avoid piling up of interfaces in
 *      data_provider for simple by-passes.
 * 2. This function shall only contain a switch case which is calling functions,
 *      so strictly no code under case except for calling a function and break;
 * 3. No type-casting of p_data is necessary in this function, rather pass as it
 *      is to the called function and let that function type-cast to appropriate
 *      data structures.
 * 4. It is good that each of the called function return SYSTEM_STATUS.
 */
SYSTEM_STATUS DBP_MiscAction(DBP_MISC_ACTION action, void *p_data);


/*****************************************************************************
*
* Function Name :   DBP_IsValidMediaURL
* Description   :   Validates the media url
*
* Parameters    :   _in_ *media_string
*					_in_ string_length
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK - if DBP_GetContent is succeeded.
*                                 - DP_API_STATUS_NOT_OK - failed due to any other reasons
*
*****************************************************************************/
SYSTEM_STATUS DBP_IsValidMediaURL(_in_ UBYTE *media_string, _in_ USHORT string_length);

/*****************************************************************************
*
* Function Name :   DBP_UTIL_GetEpisodeNumberFromEventTitle
* Description   :   fetches episode number from event title for series events
*                   format should be like "series_title 0x95 Ep20"
* Parameters    :   _in_ event_title: string to search for episode number
*                   _in_ length: length of sreach string
*
* Returns       :   ULONG - episode number --> if available
*                            0 --> if not available
*
*****************************************************************************/
ULONG DBP_UTIL_GetEpisodeNumberFromEventTitle(UBYTE *event_title, USHORT length);

/*****************************************************************************
*
* Function Name :   DBP_UpdateSeriesEpisodeItem
* Description   :   This API will update showitem field as 0 for all the
*                   episode which are belong's to given serie id
*
* Parameters    :   _in_ series_id
*
* Returns       :   DP_API_STATUS_OK --> for success case
*                   other than DP_API_STATUS_OK --> for failed case
*
*****************************************************************************/
SYSTEM_STATUS DBP_UpdateSeriesEpisodeItem(uint32_t series_id);

#endif /* _DP_DB_PLANNER_H_ */

