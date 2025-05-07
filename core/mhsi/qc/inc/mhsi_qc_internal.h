/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : CORE
*  Task/Module Name         : MH.SI
*  File Name                : mhsi_qc_internal.h
*  Author                   : Srinivasa Gopala P K
*  Originated               : 27/04/10
*
*  Description              : API header file for MH.SI QC sub-component.
*                             It exposes all the data structures and functions
*                             of QC.
*
******************************************************************************/
#ifndef __INC_INT_QC__
#define __INC_INT_QC__

/*! \file mhsi_qc_internal.h
 *  \brief  Internal header file for MH.SI QC sub-component. It provides all
 *          the exposed data structures and functions of QC.
 */

#include "apimhsi_service.h"
#include "apimhsi_search.h"

/******************************************************************************
##############################################################
#                                 Defines of MHSI.                             #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_qc_internal_defines
  * @{
  */

/*!
 *  \brief  Invalid e_handle used for checking.
 */
#define MHSI_INVALID_E_HANDLE                 (0xFFFFFFFFU)

#define MHSI_INVALID_GS_HANDLE                (-1)

#define MHSI_INVALID_EVENT_ID                 (0xFFFFU)

#define MHSI_QC_INVALID_INDEX                 (-1)

#define MHSI_INVALID_S_HANDLE                 (-1)

/**
 * \brief Maximum number of search sessions supported
 */
#define MHSI_QC_MAX_NUM_SEARCH_SESSIONS         (4U)

/**
 * \brief Maximum number of search results supported
 */
#define MHSI_QC_SEARCH_MAX_POOL_STORAGE              (100U)

/**
 * \brief Maximum number of search can be done on db
 */

#define MHSI_QC_MAX_SEARCH_RESULTS                  (1000U)

/**
 * Temp: Task Id for Search task
 */
#define MHSI_QC_SEARCH_TASK_ID                  (0xFEU)

/**
 * \brief Query Controller base value for events
 */
#define MHSI_QC_EVENT_BASE                      (0x40001000U)

/**
 * \brief Generic Event representing a new job availability
 */
#define MHSI_QC_EVENT_NEW_JOB               (MHSI_QC_EVENT_BASE + 0x00000001U)

/**
 * \brief Generic Event for termination.
 */
#define MHSI_QC_EVENT_TERMINATE             (MHSI_QC_EVENT_BASE + 0x00000002U)

/* Default mask for Service flags */
#define MHSI_QC_DEFAULT_MASK                (0U)

/*!
 *  \brief Query that extracts events by date/time has been 'prepared'.
 */
 #define QUERY_BY_DATE_TIME_PREPARED (0x00000001U)

 /*!
 *  \brief Query that extracts events by event id has been 'prepared'.
 */
 #define QUERY_BY_EVENT_ID_PREPARED (0x00000002U)

 /*!
 *  \brief Query that extracts content fragment has been 'prepared'.
 */
 #define QUERY_GET_CONTENT_FRAGMENT_PREPARED (0x00000004U)

/*!
 *  \brief Query that extracts events for a given time window.
 */
 #define QUERY_GET_WINDOW_EVENTS_PREPARED (0x00000008U)

/*!
 *  \brief Query that extracts events for a given c_handle.
 */
 #define QUERY_GET_INFO_USING_C_HANDLE_PREPARED (0x00000010U)

/*!
 *  \brief Query that extracts events for a given matching e_handle and c_handle.
 */
 #define QUERY_GET_EHANDLE_USING_C_HANDLE_PREPARED (0x00000020U)

#ifdef ENABLE_IBSI_SUPPORT
 /*!
 *  \brief Query that extracts by group id has been prepared.
 */
 #define QUERY_BY_GROUP_ID_PREPARED (0x00000040U)

  /*!
 *  \brief Query that extracts by group id has been prepared.
 */
 #define QUERY_BY_GROUP_INFO_PREPARED (0x00000080U)
#endif

/*!
 *  \brief Query that extracts strings from String & RMD DB has been 'prepared'.
 */
 #define QUERY_GET_STRING_PREPARED (0x00000001U)

 /*!
 *  \brief Query that extracts string handles from String & RMD DB is 'prepared'.
 */
 #define QUERY_GET_STRING_HANDLE_PREPARED (0x00000002U)

 /*!
 *  \brief Indicates if database is open.
 */
 #define MHSI_QC_DB_OPEN (0x80000000U)

/*!
 *  \brief  Macro to get the current state of a database.
 */
#define MHSI_QC_GET_DB_ELEMENT_STATE(db_state, element)  ((db_state) & (element))

/*!
 *  \brief  Macro to set the state of a database.
 */
#define MHSI_QC_SET_DB_ELEMENT_STATE(db_state, element)  ((db_state) |= (element))

/*!
 *  \brief  Macro to reset the state of a database.
 */
#define MHSI_QC_RESET_DB_ELEMENT_STATE(db_state, element)((db_state) ^= (element))

/*!
 *  \brief  MHSI_QC_CHAR_SET_UNICODE.
 */
#define MHSI_QC_CHAR_SET_UNICODE    (0x11)

/*!
 *  \brief  MHSI_QC_CHAR_SET_ENG.
 */
#define MHSI_QC_CHAR_SET_ENG    (0)

/*!
 *  \brief MHSI_QC_CHAR_SET_UTF8 for all English langauge strings.
 *  \brief Note: This constant is specifc to IBSI schema.
 */
#define MHSI_QC_CHAR_SET_UTF8    (100)

/*!
 *  \brief MHSI_QC_CHAR_SET_UTF16_BE for Hindi language strings.
 *  \brief Note: This constant is specifc to IBSI schema.
 */
#define MHSI_QC_CHAR_SET_UTF16_BE    (102)


/*!
 *  \brief  Custom malloc().
 */
#define MHSI_QC_MALLOC(X) MHSI_MemMalloc(X)

/*!
 *  \brief  Custom re-malloc().
 */
#define MHSI_QC_REALLOC(P,X) MHSI_MemRealloc((P), (X))


/*!
 *  \brief  Custom free().
 */
#define MHSI_QC_FREE(X) MHSI_MemFree(X)

/**
 * Buffer size used to temporarily store long SQL queries.
 */
#define MHSI_QC_BIG_QUERY_BUFFER_SIZE   (1024U)

/**
 * Buffer size used to temporarily store short SQL queries.
 */
#define MHSI_QC_SMALL_QUERY_BUFFER_SIZE (256U)

/**
 * \brief Maximum number of service list sessions supported
 */
#define MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS         (1U)

/*!
 *  \brief  Macro to compute the event start time given e_handle, segment start
 *          time and duration.
 */
#define MHSI_QC_COMPUTE_START_TIME(start_time, e_handle, seg_start_time, duration) \
{\
    (start_time) = ((uint32_t)(e_handle) & END_TIME_MASK);\
    (start_time) += (seg_start_time) ;\
    (start_time) -= (duration);\
}

/*!
 *  \brief  Null Terminator.
 */
#define NULL_TERMINATOR                        (0)

/**
  * event_key bits
  */
#define SERVICE_HDL_INDEX_SHIFT                (19U)
#define SERVICE_HDL_INDEX_MASK                 (0xFFF80000) /** 13 bits */
#define END_TIME_MASK                          (0x0007FFFFU) /** 19 bits */
#define CONTENT_NIBBLES_SHIFT                  (8U)
#define USER_NIBBLES_MASK                      (0xDFU)
#define MHSI_QC_IS_SERIES                      (32U)

/*!
 *  \brief  This enumerates the various service fields supported by MHSI
 */
typedef uint32_t MHSI_QC_INT_SERVICE_DB_FIELD;

#define MHSI_QC_INT_SERVICE_DB_FIELD_S_HANDLE       (0X00000001U)
#define MHSI_QC_INT_SERVICE_DB_FIELD_SERVICE_ID     (0X00000002U)
#define MHSI_QC_INT_SERVICE_DB_FIELD_TS_ID          (0X00000004U)
#define MHSI_QC_INT_SERVICE_DB_FIELD_NETWORK_ID     (0X00000008U)
#define MHSI_QC_INT_SERVICE_DB_FIELD_BINXML_FRAG    (0X00000010U)

/* Maximum nubmer of Offer Ids per service */
#define MHSI_QC_MAX_OFFER_IDS                   (100U)

/* HAS_RELATED service flag present in service binXML */
#define MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_RELATED                (0x01)

/* HAS_STORE service flag present in service binXML */
#define MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_STORE                  (0x02)

/* OPPV service flag present in service binXML (bit 3)*/
#define MHSI_QC_SCHEMA_SERVICE_FLAGS_OPPV                       (0x08)

/* CATCHUP service flag present in service binXML */
#define MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_CATCHUP                (0x10)

/* CLICK_THROUGH_AVAILABLE service flag present in service binXML */
#define MHSI_QC_SCHEMA_SERVICE_FLAGS_CLICK_THROUGH_AVAILABLE    (0x20)

/* RESTART_AVAILABLE service flag present in service binXML */
#define MHSI_QC_SCHEMA_SERVICE_FLAGS_RESTART_AVAILABLE          (0x40)

/* CDVR_RECORDABLE service flag present in service binXML */
#define MHSI_QC_SCHEMA_SERVICE_FLAGS_CDVR_RECORDABLE            (0x80)

/*!
 *  \brief –  The maximum length of Media_List [URI]
 */
#define MHSI_QC_MAX_MEDIA                               (5U)
#define MHSI_QC_SERVICE_MEDIA_LIST (100)
#define MHSI_QC_MAX_SERVICE_KEY_LENGTH                  (256U)

#define MHSI_QC_MAX_RELATED_MATERIAL (10)
#define MHSI_QC_SERVICE_GROUP_NAME_MAX_LENGTH           (20U)

#define MHSI_QC_SERVICE_GROUP_SHORT_DESC_MAX_LENGTH     (100U)

#define MHSI_QC_SERVICE_GROUP_MAX_CHILD_GROUPS          (100)

#define MHSI_QC_SERVICE_GROUP_MAX_NUM_DESCRIPTION       (5)

#define MHSI_QC_CONTENT_MAX_NUM_DESCRIPTIONS            (5)

#define MHSI_QC_CONTENT_MAX_NUM_EVT_HDL                 (50)

#define MHSI_QC_INVALID_MEDIA_LIST_INDEX                (-1)

/** Macro to determine the number of elements in an array */
#define MHSI_NUM_ARRAY_ELEM(array)       (uint32_t)(sizeof(array) / sizeof(*(array)))


/*!
 *  \brief –  The maximum number of alternatives for an event.
 *            according to schema max occurance of relatedMaterial in content binxml is 10.
 */
#define MHSI_QC_MAX_NUM_ALTERNATIVE_CONTENTS  ((uint32_t)MHSI_QC_MAX_RELATED_MATERIAL)


#define MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(relative)                                                      \
                    (((relative)->num_of_params > 0)                                                     \
                    &&                                                                                   \
                    ((MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE == (relative)->in_param_bag[0].param_type)    \
                    &&                                                                                   \
                    (MHSI_API_EVENT_SORT_BY_AZ_ORDER == (relative)->order)))

#define MHSI_ALIGN4(X)  (((X) + 0x3U) & ((uint32_t)(~(uint32_t)0x3U)))

#define MHSI_PTR_ASSIGN(in,out_type,out)  do{void *temp;temp = (in);(out) = (out_type)temp;}while(0)

#define MHSI_QC_REL_SEARCH_IS_SERVICE_DB_NEEDED(rel_search_session,query_type) \
                    (((rel_search_session)->is_service_db_needed == true)      \
                    ||                                                         \
                    ((query_type) == MHSI_QC_REL_QUERY_TYPE_MOVE_DVB)          \
                    ||                                                         \
                    ((query_type) == MHSI_QC_REL_QUERY_TYPE_MOVE_XSI))

#define MHSI_QC_REL_SEARCH_IS_CONTENT_TABLE_NEEDED(rel_search_session,query_type)                            \
                    (((rel_search_session)->alternatives_info.alternative_mask & MHSI_API_ALTERNATIVE_EVENT_TYPES_SHARED)               \
                    ||                                                                                    \
                    ((query_type) == MHSI_QC_REL_QUERY_TYPE_MOVE_TVA))

#define MHSI_QC_IS_CONTENT_ADULT(a)    ((0xFFU != (a)) && (0U != (a)))

/** Macro to determine if param is set in param flag bank. */
#define MHSI_QC_InParamSet(param_flags, param_type)    (((param_flags) & ((uint32_t)1U << (uint32_t)(param_type))) != 0u)

/** Macro to determine if param is not set in param flag bank. */
#define MHSI_QC_InParamNotSet(param_flags, param_type) (((param_flags) & ((uint32_t)1U << (uint32_t)(param_type))) == 0u)

/*! Macro to create sref column in the intermediate service DB.
 *  Used when MHSI_USE_SERVICE_KEY_AS_REF is true and
 *  when MHSI_INTERMEDIATE_SERV_DB_FOR_SVC_CACHE is true.
 *  When using an XSI service key we can use its value this column. */
#define MHSI_QC_CREATE_INT_DB_SREF_FROM_SERVICE_KEY(s_key) (s_key)

/*! Macro to create sref column in the intermediate service DB.
 *  Used when MHSI_USE_SERVICE_KEY_AS_REF is false and
 *  MHSI_INTERMEDIATE_SERV_DB_FOR_SVC_CACHE is true.
 *  Currently the use of this column for DVB is not yet implemented. */
#define MHSI_QC_CREATE_INT_DB_SREF_FROM_SERVICE_REF(s_ref) (0u)

/*! @} */

/******************************************************************************
##############################################################
#                               Enumerations Section.                         #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_qc_internal_enums
 * @{
 */

/*!
 *  \brief  This enumerates the Bind Element Indices related to SQL queries
 */
typedef enum
{
    MHSI_QC_BIND_ELEMENT_START  = 0,
    MHSI_QC_BIND_ELEMENT_1      = 1,
    MHSI_QC_BIND_ELEMENT_2      = 2,
    MHSI_QC_BIND_ELEMENT_3      = 3,
    MHSI_QC_BIND_ELEMENT_4      = 4,
    MHSI_QC_BIND_ELEMENT_5      = 5,
    MHSI_QC_BIND_ELEMENT_6      = 6,
    MHSI_QC_BIND_ELEMENT_7      = 7,
    MHSI_QC_BIND_ELEMENT_8      = 8,
    MHSI_QC_BIND_ELEMENT_9      = 9,
    MHSI_QC_BIND_ELEMENT_10     = 10,
    MHSI_QC_BIND_ELEMENT_11     = 11,
    MHSI_QC_BIND_ELEMENT_12     = 12,
    MHSI_QC_BIND_ELEMENT_END    = 0xFF
}MHSI_QC_BIND_ELEMENT_VALUES;

/*!
 *  \brief  This enumerates the Result Element Indices related to SQL queries
 */
 typedef enum
{
    MHSI_QC_RESULT_ELEMENT_0    = 0,
    MHSI_QC_RESULT_ELEMENT_1    = 1,
    MHSI_QC_RESULT_ELEMENT_2    = 2,
    MHSI_QC_RESULT_ELEMENT_3    = 3,
    MHSI_QC_RESULT_ELEMENT_4    = 4,
    MHSI_QC_RESULT_ELEMENT_5    = 5,
    MHSI_QC_RESULT_ELEMENT_6    = 6,
    MHSI_QC_RESULT_ELEMENT_7    = 7,
    MHSI_QC_RESULT_ELEMENT_8    = 8,
    MHSI_QC_RESULT_ELEMENT_9    = 9,
    MHSI_QC_RESULT_ELEMENT_10   = 10,
    MHSI_QC_RESULT_ELEMENT_11   = 11,
    MHSI_QC_RESULT_ELEMENT_12   = 12,
    MHSI_QC_RESULT_ELEMENT_13   = 13,
    MHSI_QC_RESULT_ELEMENT_14   = 14,
    MHSI_QC_RESULT_ELEMENT_15   = 15
}MHSI_QC_RESULT_ELEMENT_VALUES;

/*!
 *  \brief  This enumerates the types of Databases used by QC.
 */
typedef enum
{
    MHSI_QC_SLOT_TYPES_START   = 0x00000000,
    MHSI_QC_SLOT_TYPE_EVENT    = 0x00000001,
    MHSI_QC_SLOT_TYPE_STRING   = 0x00000002,
    MHSI_QC_SLOT_TYPES_END     = 0x0000FFFF
}MHSI_QC_SLOT_TYPES;

/*!
 *  \brief  Enumerated are the modes of finding a DB slot from the list.
 */
typedef enum
{
    MHSI_QC_SCOUR_CRITERION_START           = 0x00000000,
    MHSI_QC_SCOUR_CRITERION_DATE_TIME       = 0x00000001,
    MHSI_QC_SCOUR_CRITERION_KEY             = 0x00000002,
    MHSI_QC_SCOUR_CRITERION_INDEX           = 0x00000003,
    MHSI_QC_SCOUR_CRITERION_END             = 0x0000FFFF
}MHSI_QC_SCOUR_CRITERION;

/*!
 *  \brief  This enumerates the internal states of QC.
 */
 typedef enum
{
    MHSI_QC_SEG_STATE_CREATION    = 0,
    MHSI_QC_SEG_STATE_IDLE        = 1,
    MHSI_QC_SEG_STATE_EXEC        = 2,
    MHSI_QC_SEG_STATE_SEARCH      = 3,
    MHSI_QC_SEG_STATE_RELEASE     = 4
}MHSI_QC_SEGMENT_STATE;

/** Enumeration of the various types of queries possible on event database*/
typedef enum
{
    MHSI_QC_EVENT_QUERY_TYPE_BY_DATE_TIME       = 0,
    MHSI_QC_EVENT_QUERY_TYPE_BY_EVENT_ID        = 1,
    MHSI_QC_EVENT_QUERY_TYPE_CONTENT_FRAG       = 2,
    MHSI_QC_EVENT_QUERY_TYPE_WINDOW_EVENTS      = 3,
    MHSI_QC_EVENT_QUERY_TYPE_USING_C_HANDLE     = 4,
#ifdef ENABLE_IBSI_SUPPORT
    MHSI_QC_EVENT_QUERY_TYPE_BY_GROUP_ID        = 5,
    MHSI_QC_QUERY_TYPE_GET_GRP_INFO             = 6
#endif
}MHSI_QC_EVENT_QUERY_TYPES;

/** Enumeration of the various types of queries possible on string & RMD database*/
typedef enum
{
    MHSI_QC_STRING_QUERY_GET_STRING        = 0,
    MHSI_QC_STRING_QUERY_GET_STRING_HANDLE = 1
}MHSI_QC_STRING_QUERY_TYPES;

/**
 * Enumeration containing different job type information
 */
typedef enum
{
    MHSI_QC_JOB_TYPE_START          = 0x00,    /**< to validate user input */
    MHSI_QC_JOB_TYPE_SEARCH_START   = 0x01,    /**< Search Start Event */
    MHSI_QC_JOB_TYPE_SEARCH_STOP    = 0x02,    /**< Search Stop Event */
    MHSI_QC_JOB_TYPE_END            = 0xFF     /**< to validate user input */
}MHSI_QC_NEW_JOB_TYPE;

/**
 * String type inside string & RMD database
 */
typedef enum
{
    MHSI_QC_STRING_TYPE_EVENT_NAME           = 0x01,
    MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS       = 0x02,
    MHSI_QC_RMD_STRING_TYPE_LONG_SYNOPSIS    = 0x03,
    MHSI_QC_RMD_STRING_TYPE_MARKETING_MSG    = 0x04,
    MHSI_QC_STRING_TYPE_ANY                  = 0x05
}MHSI_QC_STRING_TYPE;

/**
 * Enumeration containing service slot information
 */
typedef enum
{
	MHSI_QC_SVC_SLOT_IN_USE     = 0xAB,
	MHSI_QC_SVC_SLOT_NOT_IN_USE = 0xBC
}MHSI_QC_SVC_SLOT;

/**
 *  Enumeration values identifying the type of value being bound.
 */
typedef enum
{
    MHSI_QC_BIND_TYPE_UNDEF,
    MHSI_QC_BIND_TYPE_NULL,
    MHSI_QC_BIND_TYPE_INTEGER,
    MHSI_QC_BIND_TYPE_STRING,
    MHSI_QC_BIND_TYPE_BLOB,
    MHSI_QC_BIND_TYPE_UNSIGNED_INTEGER,
    MHSI_QC_BIND_TYPE_LASTVALUE
} MHSI_QC_BIND_TYPE;

/**
 *  Enumeration values criterion by language required to find a database.
 */
typedef enum
{
    MHSI_QC_LANG_CRITERION_UNDEF,
    MHSI_QC_LANG_CRITERION_DEFAULT_LANG,
    MHSI_QC_LANG_CRITERION_PREF_LANG,
    MHSI_QC_LANG_CRITERION_LAST_VALUE
}MHSI_QC_LANG_CRITERION;

/*! @} */

/**
 * \brief Search Error codes
 */
/* \{ */
typedef MHSI_INT_STATUS MHSI_QC_INT_ERROR_CODES;

#define MHSI_QC_INT_ERROR_BASE_VALUE                (0x0000CF00U)

#define MHSI_QC_INT_ERROR_SEARCH_FAILED \
                            (MHSI_QC_INT_ERROR_BASE_VALUE + 0x01U)

#define MHSI_QC_INT_ERROR_SEARCH_INVALID_SESSION \
                            (MHSI_QC_INT_ERROR_BASE_VALUE + 0x02U)

#define MHSI_QC_INT_ERROR_SEARCH_NO_MORE_SESSIONS \
                            (MHSI_QC_INT_ERROR_BASE_VALUE + 0x03U)

#define MHSI_QC_INT_ERROR_NO_MEMORY \
                            (MHSI_QC_INT_ERROR_BASE_VALUE + 0x04U)
/* \} */

/******************************************************************************
##############################################################
#                                 Data Structures.                            #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_qc_internal_structs
  * @{
  */

 /*!
 *  \brief –  SQL Query Structure
 */
typedef struct MHSI_QC_QUERY_TAG
{
    uint32_t id;
    char*  query_string;
}MHSI_QC_QUERY;

/*!
 *  \brief –  Database Management Structure
 */
typedef struct MHSI_QC_DB_MGMT_TAG
{
    uint32_t start_date_time;
    uint32_t end_date_time;
    uint32_t key_start;
    uint32_t key_end;
    uint32_t file_index;
    char file_name[MHSI_MAX_FILE_NAME_LENGTH];
}MHSI_QC_DB_MGMT;

/*!
 *  \brief –  Event Database Slot Structure
 */
typedef struct MHSI_QC_EVENT_QUERY_STMTS_TAG
{
    DBENGINE_API_Stmt* prep_stmt_by_date_time;
    DBENGINE_API_Stmt* prep_stmt_by_event_id;
    DBENGINE_API_Stmt* prep_stmt_content_frag;
    DBENGINE_API_Stmt* prep_stmt_get_info_using_c_handle;
    DBENGINE_API_Stmt* prep_stmt_get_info_using_e_handle;
    DBENGINE_API_Stmt* prep_stmt_get_win_events;
    DBENGINE_API_Stmt* prep_stmt_ex_get_by_e_handle;
    DBENGINE_API_Stmt* prep_stmt_ex_get_e_handle_by_c_handle;
    DBENGINE_API_Stmt* prep_stmt_ex_get_by_event_id;
    DBENGINE_API_Stmt* prep_stmt_ex_get_by_time;
    DBENGINE_API_Stmt* prep_stmt_ex_get_by_event_ref;
    DBENGINE_API_Stmt* prep_stmt_ex_get_by_content_ref;
    DBENGINE_API_Stmt* prep_stmt_ex_get_content_info_by_evt_ref;
    DBENGINE_API_Stmt* prep_stmt_ex_get_content_binxml_by_c_handle;
    DBENGINE_API_Stmt* prep_stmt_ex_get_basic_event_by_e_handle;
#ifdef ENABLE_IBSI_SUPPORT
    DBENGINE_API_Stmt* prep_stmt_by_group_id;
	DBENGINE_API_Stmt* prep_stmt_by_group_info;

#endif

}MHSI_QC_EVENT_QUERY_STMTS;

/*!
 *  \brief –  String & RMD Database Slot Structure
 */
typedef struct MHSI_QC_STRING_QUERY_STMTS_TAG
{
    DBENGINE_API_Stmt* prep_stmt_get_string;
    DBENGINE_API_Stmt* prep_stmt_get_string_handle;
}MHSI_QC_STRING_QUERY_STMTS;

/*!
 *  \brief –  Service Database Slot Structure
 */
typedef struct MHSI_QC_SERVICE_QUERY_STMTS_TAG
{
    DBENGINE_API_Stmt* prep_stmt_get_lcn_triplet_by_groupid;
}MHSI_QC_SERVICE_QUERY_STMTS;

typedef struct MHSI_QC_SERVICE_GROUP_QUERY_STMTS_TAG
{
    DBENGINE_API_Stmt* prep_stmt_find_svc_group;
    DBENGINE_API_Stmt* prep_stmt_get_svc_group;
}MHSI_QC_SERVICE_GROUP_QUERY_STMTS;

/*!
 *  \brief –  Database Slot Structure
 */
typedef struct _MHSI_QC_DB_SLOT MHSI_QC_DB_SLOT;

struct _MHSI_QC_DB_SLOT
{
    MHSI_QC_DB_SLOT* next;
    MHSI_QC_DB_MGMT db_mgmt;
    DBENGINE_API_DbContext* db_handle;
    union {
        MHSI_QC_EVENT_QUERY_STMTS evt_prep_stmt;
        MHSI_QC_STRING_QUERY_STMTS str_prep_stmt;
        MHSI_QC_SERVICE_QUERY_STMTS svc_prep_stmt;
        MHSI_QC_SERVICE_GROUP_QUERY_STMTS svc_group_prep_stmt;
    }prep_stmt;
    SYSTEMUTIL_THR_Mutex_t  db_mutex;
    MHSI_QC_SEGMENT_STATE segment_state;
    uint32_t prep_state;
    uint32_t prep_state_ex;
    uint8_t user_count;
    int32_t char_set;
    bool awaiting_release;
};

/*!
 *  \brief –  Union holding the criterion required to find a database.
 */
typedef union
{
    uint32_t date_time;
    uint32_t key;
    uint32_t file_index;
}MHSI_QC_DB_CRITERION;

/*!
 *  \brief –  Strucuture holding the Mutex variables and initialisation check.
 */
typedef struct MHSI_QC_CONTEXT_MGMT_TAG
{
    SYSTEMUTIL_CTX_Context  thread_context;
    SYSTEMUTIL_THR_Thread_t thread_info;
    SYSTEMITC_API_QUEUE     eventq_info;
    SYSTEMUTIL_THR_Mutex_t  seg_state_mutex;
    SYSTEMUTIL_THR_Mutex_t  crt_slot_mutex;
    SYSTEMUTIL_THR_Mutex_t  chk_var_mutex;
    SYSTEMUTIL_THR_Mutex_t  list_mutex;
    SYSTEMUTIL_THR_Mutex_t  grid_cache_mutex;
    SYSTEMUTIL_THR_Mutex_t  binxml_mutex;
    uint32_t                binxml_mutex_task_id;
    uint32_t                binxml_mutex_task_lock_cnt;
    SYSTEMUTIL_THR_Mutex_t  cont_schema_mutex;
    SYSTEMUTIL_THR_Mutex_t  grp_schema_mutex;
    SYSTEMUTIL_THR_Mutex_t  svc_schema_mutex;
    SYSTEMUTIL_THR_Mutex_t  svc_group_schema_mutex;
    SYSTEMUTIL_THR_Mutex_t  event_schema_mutex;
    SYSTEMUTIL_THR_Mutex_t  event_seg_data_mutex;
    bool init_flag;
    void *pstack;
}MHSI_QC_CONTEXT_MGMT;

/*!
 *  \brief –  Strucuture holding the  database criterion and the
 *            preferred mechanism
 */
typedef struct MHSI_QC_SLOT_CRITERION_TAG
{
    MHSI_QC_SCOUR_CRITERION scour_crit;
    MHSI_QC_DB_CRITERION db_crit;
    MHSI_QC_LANG_CRITERION lang_crit;
}MHSI_QC_SLOT_CRITERION;


/**
 * \brief - Structure holding payload information while given new job
 *          to search task.
 */
typedef struct mhsi_qc_new_job_payload MHSI_QC_NEW_JOB_PAYLOAD;

/**
 * \brief - function handling new jobs
 */
typedef MHSI_INT_STATUS (*MHSI_QC_NEW_JOB_HANDLER)(
                            MHSI_QC_NEW_JOB_PAYLOAD *payload);

struct mhsi_qc_new_job_payload
{
    MHSI_API_SEARCH_HANDLE session_handle;
    MHSI_QC_NEW_JOB_TYPE job_type;
    void *payload;
    MHSI_QC_NEW_JOB_HANDLER job_handler;
};

/**
 * \brief - Structure holding the service filter list
 *          element.
 */
typedef struct
{
    MHSI_API_SERVICE_PROPERTIES service_prop;
    MHSI_QC_SVC_SLOT slot;

}MHSI_QC_SVC_FILTER_LIST_ELEM;

typedef struct
{
    uint32_t svcfilter_last_valid_index;
    bool svcfilter_trans_complete;
    bool svcfilter_trans_begin;
}MHSI_QC_SVC_FILTER_LIST_PROP;


/*!
 *  @brief  Internal Service Properties structure.
 */
typedef struct MHSI_INT_SERVICE_PROPERTIES_TAG
{
    /*! Service triplet used to uniquely identify a service.
     *  Used when MHSI_USE_SERVICE_KEY_AS_REF is configured false (default). */
    MHSI_API_SERVICE_REF service_reference;

    /*! Service key used to uniquely identify a service.
     *  Used when MHSI_USE_SERVICE_KEY_AS_REF is configured true. */
    uint16_t service_key;

    /*! Service property bitmask used to set service
     *  specific properties like hidden, has_store, etc.
     *  Please refer to the search API on how to filter
     *  on specific service properties. */
    MHSI_API_SERVICE_FLAGS service_flag;

    /* Service flag filter mask */
    MHSI_API_SERVICE_FLAGS mask;

    /*! Logical channel number */
    uint16_t lcn;

    /*! Genre of the particular service. Refer to the
     *  search API to filter on a specific service genre. */
    uint8_t service_genre;

}MHSI_INT_SERVICE_PROPERTIES;

/**
 * \brief - Structure holding the SLT list
 *          element.
 */

typedef struct
{
    MHSI_INT_SERVICE_PROPERTIES service_prop;
    MHSI_QC_SVC_SLOT slot;
    uint32_t s_handle;
    bool is_valid;
}MHSI_QC_SERVICE_CACHE_ELEM;

typedef struct MHSI_QC_COMPLETE_EVENT_REQUEST_SERIES_CACHE_TAG
{
    bool is_valid;
    uint16_t episode_num;
    uint16_t season_num;
}MHSI_QC_COMPLETE_EVENT_REQUEST_SERIES_CACHE;


/*!
 *  @brief  Group Request type
 */
typedef enum MHSI_QC_EX_GROUP_REQUEST_TYPE_TAG
{
    MHSI_QC_EX_GROUP_REQUEST_TYPE_GID,
    MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_UPID,
    MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_TIME_WINDOW,
    MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_UPID_TIME_WINDOW
}MHSI_QC_EX_GROUP_REQUEST_TYPE;

/*!
 *  @brief  structure holding input members for group request
 */
typedef struct MHSI_QC_EX_GROUP_REQUEST_TAG
{
    MHSI_QC_EX_GROUP_REQUEST_TYPE request_type;
    uint32_t group_id;
    uint32_t upid;
    MHSI_API_GROUP_TYPE group_type;
    uint32_t start_offset;
    uint32_t window_start_time;
    uint32_t window_end_time;
    uint32_t num_of_e_handles;
    MHSI_QC_DB_MGMT *evt_db_info;
    uint16_t num_db_info;
}MHSI_QC_EX_GROUP_REQUEST;


/*!
 *  @brief  Type of queries that will be performed.
 */
typedef enum MHSI_QC_QUERY_TYPE_EX_TAG
{
    MHSI_QC_QUERY_TYPE_EX_UNDEF,
    MHSI_QC_QUERY_TYPE_EX_BY_EHANDLE,
    MHSI_QC_QUERY_TYPE_EX_BY_EVENTID_TIME,
    MHSI_QC_QUERY_TYPE_EX_BY_TIME_WINDOW,
    MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CHANDLE,
    MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_EVENT_REF,
    MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CONTENT_REF,
    MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_INFO_BY_EVENT_REF,
    MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_BINXML_BY_CHANDLE,
    MHSI_QC_QUERY_TYPE_EX_GET_BASIC_EVENT_BY_E_HANDLE,
    MHSI_QC_QUERY_TYPE_EX_LASTVALUE
}MHSI_QC_QUERY_TYPE_EX;

/*!
 * @brief internal structure to store group information used to fill output param
 */
typedef struct ATTR_ALIGN MHSI_QC_GROUP_OUTPUT_INFO_TAG
{
    uint16_t episode_num;
    uint16_t season_num;
    char group_identifier[MHSI_API_MAX_GROUP_IDENTIFIER_LENGTH];
}MHSI_QC_GROUP_OUTPUT_INFO;
/*!
 *  @brief  Event DB State for Retrieve API
 */
typedef enum RETRIEVE_EVENT_DB_STATE_TAG
{
    RETRIEVE_EVENT_DB_FETCH_STATE,
                            /*!< Operation should begin with Fetch DB */
    RETRIEVE_EVENT_DB_LOCK_STATE,
                            /*!< Operation should begin with Lock DB,
                                Fetch was already performed by caller */
    RETRIEVE_EVENT_DB_READ_STATE,
                            /*!< Operation should begin with Reading DB
                                Fetch and Lock were already performed by caller */

    RETRIEVE_EVENT_DB_INVALID_STATE
                            /*!< Invalid state */
}RETRIEVE_EVENT_DB_STATE;


/* Set of possible flag values for the private_flags field in the structure below. */

/**
 * \brief Flag indicating the event name field contains allocated pointer, so must be freed.
 */
#define MHSI_QC_FLAGS_NEED_TO_CLEAN_TITLE        (1u)

/**
 * \brief Flag indicating the event referencefield contains allocated pointer, so must be freed.
 */
#define MHSI_QC_FLAGS_NEED_TO_CLEAN_EVENT_REF    (2u)

/**
 * \brief Flag indicating the content reference field contains allocated pointer, so must be freed.
 */
#define MHSI_QC_FLAGS_NEED_TO_CLEAN_CONTENT_REF  (4u)


/*!
 *  @brief  Structure to store parsed information of input param bag
 */
typedef struct MHSI_QC_IN_PARAM_INFO_TAG
{
    uint32_t param_bit_info;

    /*!< Some private flags associated with the MH.SI query input structure */
    uint32_t private_flags;

    /*!< MHSI_API_IN_PARAM_TYPE_S_ISO_CURRENCY_CODE 3byte ISO Currency Code */
    char iso_currency[MHSI_API_ISO_CURRENCY_CODE_LENGTH];

    /*!< MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE 3byte ISO Country Code */
    char iso_country[MHSI_API_ISO_COUNTRY_CODE_LENGTH];

    /*!< MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE 3byte ISO Language Code */
    char iso_lang[MHSI_API_ISO_LANG_CODE_LENGTH];

    /*!< MHSI_API_IN_PARAM_TYPE_I_EVENT_ID Event Identifier of an event */
    uint32_t event_id;

    /*!< MHSI_API_IN_PARAM_TYPE_A_START_TIME StartTime to look for events */
    uint32_t start_time;

    /*!< MHSI_API_IN_PARAM_TYPE_A_END_TIME EndTime to restrict lookup */
    uint32_t end_time;

    /*!< MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF EVENT_REF of an event */
    uint8_t *event_ref;

    /*!< MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF CONTENT_REF of an event */
    uint8_t *content_ref;

    /*!< MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE Title of an event */
    char *event_name;

    /*!< MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID Filter by CurrencyID */
    uint32_t currency_id;

    /*!< MHSI_API_IN_PARAM_TYPE_I_GROUP_ID Filter by GroupID of an Event*/
    uint32_t group_id;

    /*!< MHSI_API_IN_PARAM_TYPE_I_UNIQUE_PROGRAM_ID Filter by UPID */
    uint32_t upid;

    /*!< MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST Filter by service reference
     *  (MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST)
     * Expected to be used when MHSI_USE_SERVICE_KEY_AS_REF is configured false (default). */
    MHSI_API_SERVICE_REF *service_references;

    /*!< MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST Filter by service key
     *  (MHSI_API_IN_PARAM_SERVICE_KEY_LIST)
     * Expected to be used when MHSI_USE_SERVICE_KEY_AS_REF is configured true.*/
    uint32_t *service_keys;

    /*!< Number of services when using
     * MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST or
     * MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST */
    uint8_t num_of_service_refs;

    /*!< MHSI_API_IN_PARAM_TYPE_A_SERVICE_FLAGS Service Flags (MHSI_API_IN_PARAM_SERVICE_FLAGS) */
    MHSI_API_IN_PARAM_SERVICE_FLAGS *service_flags_info;

    /*!< MHSI_API_IN_PARAM_TYPE_A_GENRE Filter by Genre */
    MHSI_API_IN_PARAM_GENRE *genre_info;

    uint16_t event_ref_len;
    uint16_t content_ref_len;

    /*!< MHSI_API_IN_PARAM_TYPE_A_START_TIME boolean inclusive to include the current running event or not */
    bool inclusive_start_time;

    /*!< MHSI_API_IN_PARAM_TYPE_A_END_TIME boolean inclusive to include the event whose end time is greater then the endtime asked */
    bool inclusive_end_time;

    /*!< MHSI_API_IN_PARAM_TYPE_I_SHOW_ID Filter by ShowID of an Event*/
    uint32_t show_id;

    /*!< MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID filter by service group ID */
    uint32_t service_group_id;

    /*!< list of service group IDs */
    uint32_t *service_group_ids;

    /*!< number of service group IDs */
    uint16_t num_of_service_group_ids;

    /*!< MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_RETREIVAL_TYPE filter by service group ID */
    uint32_t service_group_retreival_type;
}MHSI_QC_IN_PARAM_INFO;

/*!
 *  @brief  Structure to store the handle information from call back
 */
typedef struct MHSI_QC_EVENT_INFO_TAG
{
    uint32_t e_handle; /*!<  e handle of an event */
    uint32_t c_handle; /*!<  c handle of an event */
    uint32_t event_id; /*!<  event id of an event */
    uint32_t start_time; /*!< start time of the event */
    uint32_t duration;   /*!< duration of the event */
}MHSI_QC_EVENT_INFO;

/*!
 *  @brief  Structure to query information for each segment
 */
typedef struct MHSI_QC_QUERY_INFO_TAG
{
    MHSI_QC_EVENT_INFO *p_evtinfo; /*!< memory to store event information */
    uint32_t max_event_count;      /*!< maximum information can be stored */
    uint32_t serv_hdl;             /*!< Service handle */
    uint32_t last_event_id;        /*!< Previous event stored */
    uint32_t num_handles;          /*!< number of event stored inside  */
    uint32_t seg_start_time;       /*!< Segment start time */
    uint32_t seg_end_time;         /*!< Segment end time */
    uint32_t win_start_time;       /*!< Window start time */
    uint32_t win_end_time;         /*!< Window end time */
    bool     inclusive_start_time;
    bool     inclusive_end_time;
}MHSI_QC_QUERY_INFO;

/*!
 *  @brief  Structure to all the information in single entity
 */
typedef struct MHSI_INT_EVENT_CRITERIA_TAG
{
    MHSI_API_INPUT_EVENT_EX *event_criteria;    /*!< Event Criteria given by client */
    MHSI_API_OUTPUT_EVENT_EX *output_events;    /*!< Output param bag information */
    MHSI_QC_IN_PARAM_INFO *in_param;            /*!< Input param parsed information */
    bool extract_events;                        /*!< True if event info needs to be extracted. False if only count is required. */
    bool extract_last_event;                    /*!< True if properties of last event has to be retrieved */
    MHSI_API_EVENT_BASIC_INFO basic_evt_info; /*!< Structure contains basic event properties */
}MHSI_INT_EVENT_CRITERIA;


/*!
 *  @brief  Structure to store the content and event information
 */
typedef struct  MHSI_INT_EVT_CONT_INFO_TAG
{
    uint32_t    event_id;               /*!< Event ID */
    uint32_t    duration;               /*!< Duration */
    uint32_t    genre_rating;           /*!< Genre Rating */
    uint32_t    flags;                  /*!< Flags */
    uint32_t    c_handle;               /*!< Content handle */

    uint16_t    event_ref_len;          /*!< EVENT REF Length */
    uint16_t    content_ref_len;        /*!< CONTENT REF Length */
    uint16_t    cnt_binxml_frag_len;    /*!< Content Binxml Length */
    uint16_t    ent_binxml_frag_len;    /*!< Group Binxml Length */

    char        *event_ref;             /*!< EVENT_REF  */
    char        *content_ref;           /*!< CONTENT_REF  */
    char        *cnt_binxml_frag;       /*!< Content Binxml  */
    char        *ent_binxml_frag;       /*!< Event Binxml  */

}MHSI_INT_EVT_CONT_INFO;

 typedef struct  MHSI_INT_EVT_CONT_QUERY_INFO_TAG
 {
    MHSI_INT_EVT_CONT_INFO *evt_cont_info;

    uint32_t     seg_start_time;        /*!< Start time of the segment */
    uint32_t     seg_end_time;          /*!< End time of the segment */
    bool         inclusive_start_time;  /*!< boolean flag to include event starting before the start time of the window */
    bool         inclusive_end_time;    /*!< boolean flag to include event ending after the end time of the window */

 }MHSI_INT_EVT_CONT_QUERY_INFO;

 /*!
  *  @brief  Structure to store the service information
  */
 typedef struct MHSI_INT_SVC_QUERY_INFO_TAG
 {
    /*! Service triplet used to uniquely identify a service.
     *  Used when MHSI_USE_SERVICE_KEY_AS_REF is configured false (default). */
    MHSI_API_SERVICE_REF             service_ref;
    /*! Service key used to uniquely identify a service.
     *  Used when MHSI_USE_SERVICE_KEY_AS_REF is configured true. */
    uint16_t                         service_key;
    uint8_t                          svc_key[MHSI_QC_MAX_SERVICE_KEY_LENGTH];
    MHSI_API_SVC_QUERY_RESULT        query_result;
    MHSI_API_SERVICE_REQUEST_FIELDS  request_fields;
    uint32_t                        *service_group_ids;
    uint16_t                         num_of_svc_group_ids;
    uint16_t                         svc_binxml_frag_len;    /*!< Service Binxml Length */
    uint8_t                         *svc_binxml_frag;        /*!< Service Binxml  */
 }MHSI_INT_SVC_QUERY_INFO;

 /*! @} */

 /*!
  *  @brief Structure containing a value for binding to a prepared statement.
  */
 typedef struct
 {
     MHSI_QC_BIND_TYPE type;
        /*!< Type of value held in @a value */
     union
     {
         uint32_t integer;
            /*!< Integer value for binding */
         const char *string;
            /*!< String value for binding */
         const uint8_t *blob;
            /*!< Blob (binary) value for binding */
     } value;
     uint32_t length;
         /*!< length bind values - used only for string and blob types */
 } MHSI_QC_BIND;

/*!
 *  @brief Structure to store the search result key.
 */
typedef struct MHSI_QC_SEARCH_RESULT_KEY_TAG
{
    uint32_t event_start_time;
    uint32_t serv_index;
    uint16_t lcn;
}MHSI_QC_SEARCH_RESULT_KEY;

/*!
 *  @brief Structure to store the name as result key.
 */
typedef struct MHSI_QC_SEARCH_NAME_RESULT_KEY_TAG
{
    char event_name[MHSI_MAX_EVT_NAME_LEN]; /*!< required for event name sorting */
    uint16_t event_name_len;
}MHSI_QC_SEARCH_NAME_RESULT_KEY;

/*!
 * This is search pool structure for each search result
 * This holds all the information that is present in all databasefile even
 * the binxml frag info also. This makes retriving teh search result faster
 * in CFG B AS THE FILES HAD TO BE DECOMPRESSED AT RUNT TIME
 */
typedef struct MHSI_QC_SEARCH_HANDLE_INFO_TAG
{
    uint32_t e_handle;
    uint32_t seg_start_time;
    uint32_t seg_end_time;
    uint32_t duration;
    uint32_t name_handle;
    uint32_t descr_handle;
    uint32_t c_handle;
    uint32_t flags;
    uint32_t record;
    uint32_t replay;
    uint16_t price;
    uint16_t currency_id;
    uint32_t program_id;               /*!< Unique program id. */
    uint32_t program_expiration_time;  /*!< Expiration time for the program. */
    uint32_t group_id;                  /*!< Group id. */
    uint32_t group_expiration_time;     /*!< Expiration time for the group. */
    MHSI_API_GROUP_TYPE group_type;         /*!< Group type. */
    uint16_t event_id;
    uint8_t content_nibbles;
    uint8_t user_nibbles;
    uint8_t event_rating;
}MHSI_QC_SEARCH_HANDLE_INFO;

/*!
 *  @brief Structure to hold list of search results.
 */
typedef struct _MHSI_QC_SEARCH_RESULT_POOL MHSI_QC_SEARCH_RESULT_POOL;
struct _MHSI_QC_SEARCH_RESULT_POOL
{
    MHSI_QC_SEARCH_RESULT_POOL* prev;
    MHSI_QC_SEARCH_RESULT_POOL* next;
    MHSI_QC_SEARCH_HANDLE_INFO result_handle_info; /**< search result handle infomation */
    union
    {
        MHSI_QC_SEARCH_NAME_RESULT_KEY result_key_by_name;
        MHSI_QC_SEARCH_RESULT_KEY result_key_by_time;
    }result_key;
};

/*!
 *  @brief Structure to hold list of string index results.
 */
typedef struct MHSI_QC_SEARCH_STRING_INDEX_INFO_TAG
{
    int32_t e_handle;
    int32_t name_handle;
    int32_t descr_handle;
    uint32_t start_date_time;
    uint32_t end_date_time;
}MHSI_QC_SEARCH_STRING_INDEX_INFO;

/*!
 *  @brief Structure to hold the position of a relative list that is ordered by
 *         time and LCN.
 */
typedef struct MHSI_QC_SEARCH_RELATIVE_POS_TIME_LCN_TAG
{
    uint32_t date_time;
    uint32_t lcn;
} MHSI_QC_SEARCH_RELATIVE_POS_TIME_LCN;

/*!
 *  @brief Structure to hold title info.
 */
typedef struct MHSI_QC_REL_AZ_TITLE_INFO_TAG
{
    uint32_t title_handle;
    char     title_string[MHSI_MAX_EVT_DESCR_LEN];
} MHSI_QC_REL_AZ_TITLE_INFO;

/*!
 *  @brief Structure to hold e_handle info.
 */
typedef struct MHSI_QC_REL_AZ_E_HANDLE_INFO_TAG
{
    uint32_t e_handle;
    uint32_t db_index;
    uint8_t *content_binxml_frag;
    void    *content_fields;
} MHSI_QC_REL_AZ_E_HANDLE_INFO;

/*!
 *  @brief Structure to hold title info for the best match as per the given criteria.
 */
typedef struct MHSI_QC_REL_AZ_BEST_MATCH_TAG
{
    MHSI_QC_REL_AZ_TITLE_INFO title_info;           /*!< The title info of the best match. */
    uint32_t    num_uniq_events;                    /*!< The number of unique events that refer to this title. */
    MHSI_QC_REL_AZ_E_HANDLE_INFO   *uniq_events;    /*!< The list of unique event handles. */
    int32_t     event_offset;                       /*!< The offset of the event in the list we're at currently. */
    bool        is_prev_direction_backward;         /*!< True if the best match was fetched/used previously as part of a backward traverse.
                                                         False otherwise. */
} MHSI_QC_REL_AZ_BEST_MATCH;

typedef struct MHSI_QC_REL_AZ_CUR_MATCHES
{
    MHSI_QC_REL_AZ_TITLE_INFO *titles;              /*!< The list of candidates for best match, one from each string segment . */
    uint32_t                   num_cur_matches;     /*!< The number of titles in the above array. max = num of string segments */
    uint32_t                   best_match_offset;   /*!< The offset of the best match among the titles. */
}MHSI_QC_REL_AZ_CURR_MATCHES;

/*!
 *  @brief Structure to hold the position of a relative list that is ordered by AZ on Title.
 */
typedef struct MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ_TAG
{
    MHSI_QC_REL_AZ_BEST_MATCH   best_match;         /*!< The title corresponding to the current position. */
    MHSI_QC_REL_AZ_CURR_MATCHES cur_matches;        /*!< The set of matches, one from each segment, at the current position. */
    uint32_t                    last_result_offset;    /*!< The offset in terms of number of events from a particular position.
                                                         In the @position member of #MHSI_QC_SEARCH_RELATIVE_DATA, it indicates
                                                         the offset of the last retrieved result i.e. @last_reslut_pos. */
    bool                        is_end_of_results;  /*!< Indicates if we've reached end of results(either begining or end). */
} MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ;


/*!
 *  @brief Enumeration used to define a relative query type.
 */
typedef enum
{
    MHSI_QC_REL_QUERY_TYPE_INEXACT_FWD,
    MHSI_QC_REL_QUERY_TYPE_EXACT_FWD,
    MHSI_QC_REL_QUERY_TYPE_INEXACT_BWD,
    MHSI_QC_REL_QUERY_TYPE_EXACT_BWD,
    MHSI_QC_REL_QUERY_TYPE_MOVE_DVB,
    MHSI_QC_REL_QUERY_TYPE_MOVE_TVA,
    MHSI_QC_REL_QUERY_TYPE_MOVE_XSI,
    MHSI_QC_REL_QUERY_TYPE_LASTVALUE
} MHSI_QC_REL_QUERY_TYPE;

/*!
 *  @brief Structure used to store "normal" search data.
 */
typedef struct MHSI_QC_SEARCH_NORMAL_DATA_TAG
{
    MHSI_QC_SEARCH_RESULT_POOL* result_pool;
    MHSI_QC_SEARCH_RESULT_POOL* result_list_head;
    MHSI_QC_SEARCH_RESULT_POOL* result_list_free;
    MHSI_QC_SEARCH_STRING_INDEX_INFO* string_ind_info;
    uint32_t no_of_string_ind_results; /* no. of string index results stored in above struct */
    uint32_t num_of_requested_results;
    DBENGINE_API_Stmt *prep_stat_string_search;
    DBENGINE_API_Stmt *prep_stat_event_name_or_synopsis;
    DBENGINE_API_Stmt *prep_stat_event_handles;
    DBENGINE_API_Stmt *prep_stat_event_genre;
    DBENGINE_API_Stmt *prep_stat_get_results;
    DBENGINE_API_Stmt *prep_stat_event_genre_time;
    DBENGINE_API_Stmt *prep_stat_event_at_time;
    DBENGINE_API_Stmt *prep_stat_event_genre_text_time;
} MHSI_QC_SEARCH_NORMAL_DATA;

typedef struct MHSI_QC_REL_SEARCH_ALTERNATIVES_TAG
{
    uint32_t c_handle;
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE alternative_type;
}MHSI_QC_REL_SEARCH_ALTERNATIVES;


typedef struct MHSI_QC_REL_SEARCH_ALTERNATIVES_INFO_TAG
{
    uint8_t event_ref[MHSI_API_MAX_CONT_BLOB_LENGTH];
    uint16_t event_ref_length;
    uint32_t e_handle;
    uint32_t event_id;
    MHSI_API_ALTERNATIVE_EVENT_TYPES alternative_mask;
    uint8_t num_of_alternatives;
    uint16_t    shared_content_ref_len;
    char        *shared_content_ref;
    char    *content_binxml_fragment;
    MHSI_QC_REL_SEARCH_ALTERNATIVES alternatives[MHSI_QC_MAX_NUM_ALTERNATIVE_CONTENTS];

} MHSI_QC_REL_SEARCH_ALTERNATIVES_INFO;
/*!
 *  @brief Structure used to store "relative" search data.
 */
typedef struct MHSI_QC_SEARCH_RELATIVE_DATA_TAG
{
    MHSI_API_SEARCH_CRITERIA *criteria;
    MHSI_QC_IN_PARAM_INFO     parsed_params;
    const MHSI_API_SEARCH_GET_RESULT_BY_RELATIVE *get_result_criteria;
    uint32_t search_time;
        /*!< The system time that the search was created */
    bool using_time_params;
    union
    {
        MHSI_QC_SEARCH_RELATIVE_POS_TIME_LCN time_lcn;
        MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ text_az;
    } position;
    bool exact_position;
    union
    {
        MHSI_QC_SEARCH_RELATIVE_POS_TIME_LCN time_lcn;
        MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ text_az;
    } last_result_pos;
    uint32_t query_results_count;
    DBENGINE_API_Stmt *prep_query[MHSI_QC_REL_QUERY_TYPE_LASTVALUE];
    MHSI_QC_DB_SLOT *evt_slot;
    MHSI_QC_DB_SLOT *svc_slot;
    const MHSI_API_RELATIVE_MOVE *move;
    bool is_service_db_needed;
    bool is_alternative_search;
    MHSI_QC_REL_SEARCH_ALTERNATIVES_INFO alternatives_info;
} MHSI_QC_SEARCH_RELATIVE_DATA;

/*!
 *  @brief  Enumeration values identifying Search sessions states
 */
typedef enum
{
    MHSI_QC_SEARCH_SESSION_STATE_FREE           = 0,
    MHSI_QC_SEARCH_SESSION_STATE_ALLOCATED      = 1
}MHSI_QC_SEARCH_SESSION_STATE;

/*!
 *  @brief Structure containing information regarding a search session.
 */
typedef struct MHSI_QC_SEARCH_SESSION_MGMT_TAG
{
    MHSI_QC_SEARCH_SESSION_STATE session_state;
    uint32_t max_search_results_found;
    uint32_t db_state;
    MHSI_API_SEARCH_CALLBACK client_search_callback;
    void *reserved;
    MHSI_API_SEARCH_CRITERIA_TYPE criteria_type;
    SYSTEMUTIL_THR_Mutex_t search_session_mutex;
    union
    {
        MHSI_QC_SEARCH_NORMAL_DATA normal;
            /*!< Used with criteria_type MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES */
        MHSI_QC_SEARCH_RELATIVE_DATA relative;
            /*!< Used with criteria_type MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE */
    } search_data;
    bool update_pending;
    bool stop_pending;
}MHSI_QC_SEARCH_SESSION_MGMT;

/*!
 *  @brief Structure containing all information regarding service.
 */
typedef struct MHSI_INT_SERVICE_CRITERIA_TAG
{
    MHSI_API_INPUT_SERVICE_INFO *service_criteria;    /*!< Service Criteria given by client */
    MHSI_API_OUTPUT_SERVICE_INFO *output_info;      /*!< Output param bag information */
    MHSI_QC_IN_PARAM_INFO *in_param;            /*!< Input param parsed information */
}MHSI_INT_SERVICE_CRITERIA;

/*!
 *  @brief  structure holding the request fields for fetching complete event.
 */
typedef struct MHSI_QC_COMPLETE_EVENT_REQUEST_TAG
{
    uint32_t e_handle;          /*!< unique e_handle of particular segment */
    uint32_t seg_start_time;    /*!< epoch start time of the segment */
    uint32_t seg_end_time;      /*!< epoch end time of the segment */
    MHSI_QC_SEARCH_SESSION_MGMT *search_session; /*!< search session handle, useful to retrieve specific information
                                                      stored with search session while extracting event info */
    void *event_schema_fields;
    void *content_schema_fields;
    MHSI_QC_COMPLETE_EVENT_REQUEST_SERIES_CACHE cache;
}MHSI_QC_COMPLETE_EVENT_REQUEST;

/*!
 *  @brief  internal structure used as server group request
 */
typedef struct MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM_TAG
{
    MHSI_QC_EX_GROUP_REQUEST *group_request;
    MHSI_QC_COMPLETE_EVENT_REQUEST *res_e_handle;
    uint32_t *num_of_results;
    uint16_t episode_num;
}MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM;

/*!
 *  @brief  Enumeration values identifying service list sessions states
 */
typedef enum MHSI_QC_SERVICE_LIST_SESSION_STATE_TAG
{
    MHSI_QC_SERVICE_LIST_SESSION_STATE_FREE           = 0,
    MHSI_QC_SERVICE_LIST_SESSION_STATE_ALLOCATED      = 1
}MHSI_QC_SERVICE_LIST_SESSION_STATE;

/*!
 *  @brief  Type of queries that will be performed on ServiceDB
 *          for the purpose of crating service list.
 */
typedef enum MHSI_QC_SVC_LIST_QUERY_TYPE_TAG
{
    MHSI_QC_SVC_LIST_QUERY_TYPE_UNDEF,
    MHSI_QC_SVC_LIST_QUERY_TYPE_LCN_TRIPLET_BY_SERVICE_GROUP_ID,
    MHSI_QC_SVC_LIST_QUERY_TYPE_LASTVALUE
}MHSI_QC_SVC_LIST_QUERY_TYPE;

/*!
 *  @brief Structure containing information regarding a service list session.
 */
typedef struct MHSI_QC_SERVICE_LIST_SESSION_TAG
{
    MHSI_QC_SERVICE_LIST_SESSION_STATE state;
    MHSI_QC_DB_SLOT*    db_slot;
    MHSI_API_SERVICE_REQUEST_FIELDS request_fields;
    MHSI_QC_SVC_LIST_QUERY_TYPE query_type;

}MHSI_QC_SERVICE_LIST_SESSION;

/*!
 *  @brief Structure representing a list of input param bags.
 */
typedef struct MHSI_QC_IN_PARAM_BAG_LIST_TAG
{
    uint32_t                         num_params;
    MHSI_API_IN_PARAM_BAG_PARAMETER *param_bags;
    MHSI_QC_IN_PARAM_INFO           *parsed_params;
}MHSI_QC_IN_PARAM_BAG_LIST;

/**
 * QC Internal Function Prototypes
 */
MHSI_INT_STATUS MHSI_QC_InitSearchTask(void);

MHSI_INT_STATUS MHSI_QC_TermSearchTask(void);

void MHSI_QC_FileSlot_Reset(void);

void *MHSI_QC_MemMalloc(uint32_t size);

void MHSI_QC_MemFree(void *ptr);

MHSI_INT_STATUS MHSI_QC_Dir_DB_Callback(
                                    void* p_arg,
                                    int32_t argc,
                                    const char** str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void* result);

/** Cache related functions used when MHSI_USE_SERVICE_KEY_AS_REF is configured false (default). */
void MHSI_QC_AddCachePropertiesBySvcRef(
                           MHSI_QC_SERVICE_CACHE_ELEM                         *p_cache_elem,
                           const MHSI_API_SERVICE_REF                         *p_svc_ref,
                           uint16_t                                            lcn,
                           uint8_t                                             service_genre,
                           const MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS *p_props);

MHSI_INT_STATUS MHSI_QC_GetServiceHdlBySvcRef(const MHSI_API_SERVICE_REF *p_svc_ref,
                                              uint32_t                   *p_svc_hdl);

MHSI_INT_STATUS MHSI_QC_GetServiceRefByHdl(uint32_t              svc_hdl,
                                           MHSI_API_SERVICE_REF *p_svc_ref);

void MHSI_QC_UpdateServiceFlagsFromCacheByRef(const MHSI_API_SERVICE_REF *p_svc_ref,
                                              MHSI_API_SERVICE_FLAGS     *p_svc_flags);

/** Cache related functions used when MHSI_USE_SERVICE_KEY_AS_REF is configured true. */
void MHSI_QC_AddCachePropertiesBySvcKey(
                           MHSI_QC_SERVICE_CACHE_ELEM                         *p_cache_elem,
                           uint16_t                                            svc_key,
                           uint16_t                                            lcn,
                           uint8_t                                             service_genre,
                           const MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS *p_props);

MHSI_INT_STATUS MHSI_QC_GetServiceHdlBySvcKey(uint32_t  svc_key,
                                              uint32_t *p_svc_hdl);

MHSI_INT_STATUS MHSI_QC_GetLcnByHdl(uint32_t svc_hdl, uint16_t *lcn);

MHSI_INT_STATUS MHSI_QC_GetServiceKeyByHdl(uint32_t  svc_hdl,
                                           uint16_t *p_svc_key);

void MHSI_QC_UpdateServiceFlagsFromCacheByKey(uint32_t                svc_key,
                                              MHSI_API_SERVICE_FLAGS *p_svc_flags);

/** Generic cache related functions. */
void MHSI_QC_UpdateCacheSize(uint32_t cache_index);

MHSI_INT_STATUS MHSI_QC_AddServiceToCache(uint16_t                              num_of_services,
                                          const MHSI_API_SERVICE_PROPERTIES_EX *p_service_properties);

MHSI_INT_STATUS MHSI_QC_PopulateServiceCache(void);


MHSI_INT_STATUS MHSI_QC_Finalise_SLT(void);

MHSI_INT_STATUS MHSI_QC_EvtByDateTimeCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);

MHSI_INT_STATUS MHSI_QC_EvtByIDCallback(
                                    void* p_arg,
                                    int32_t argc,
                                    const char** str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void* results);

MHSI_INT_STATUS MHSI_QC_GetStringCallback(
                                    void* p_arg,
                                    int32_t argc,
                                    const char** str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void* results);

MHSI_INT_STATUS MHSI_QC_GetStringHandleCallback(
                                      void* p_arg,
                                      int32_t argc,
                                      const char** str_val,
                                      const int32_t* str_len,
                                      const int32_t* int_val,
                                      void* results);

MHSI_INT_STATUS MHSI_QC_EPGInfoBitsCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* results);

MHSI_INT_STATUS MHSI_QC_ContentIdentifierCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* results);

MHSI_INT_STATUS MHSI_QC_RecordReplayCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results);

MHSI_INT_STATUS MHSI_QC_EventContentIDCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results);

MHSI_INT_STATUS MHSI_QC_GetEventByDateTime(
                                            MHSI_API_EVENT_INFO* info,
                                            uint32_t serv_key,
                                            uint8_t num_of_events,
                                            uint32_t start_date_time,
                                            uint8_t* num_of_results);

MHSI_INT_STATUS MHSI_QC_GetEventByID(
                                            MHSI_API_EVENT_INFO* info,
                                            uint32_t serv_key,
                                            uint16_t event_id,
                                            uint8_t *results);

#ifdef ENABLE_IBSI_SUPPORT
MHSI_INT_STATUS MHSI_QC_GetIBSIEventByID(
                                        MHSI_API_IBSI_EVENT_INFO* ibsi_event_info,
                                        uint32_t serv_key,
                                        uint16_t event_id,
                                        uint8_t *results);
#endif

MHSI_INT_STATUS MHSI_QC_GetEPGInfoBits(
                                            MHSI_API_EPG_INFO_BITS* info,
                                            uint32_t serv_key,
                                            uint16_t event_id,
                                            uint8_t *results);

MHSI_INT_STATUS MHSI_QC_GetContentIdentifier(
                                            MHSI_API_CONTENT_IDENTIFIER* info,
                                            uint32_t serv_key,
                                            uint16_t event_id,
                                            uint8_t *results);

MHSI_INT_STATUS MHSI_QC_GetContentFragmentField(
                                            MHSI_API_GROUP_REQUEST_TYPE request,
                                            void* info,
                                            uint32_t serv_key,
                                            uint16_t event_id,
                                            uint8_t* num_of_results);

MHSI_INT_STATUS MHSI_QC_GetEventFragmentField(
                                    MHSI_API_EVENT_REQUEST_TYPE request_type,
                                    void* info,
                                    const void* input,
                                    uint32_t serv_key,
                                    uint16_t event_id,
                                    uint8_t* num_of_results);

MHSI_INT_STATUS MHSI_QC_GridWindow(
                            MHSI_API_GRID_EVENT_INFO* info,
                            const MHSI_API_EVENT_INPUT_GRID_WINDOW *grid_window,
                            uint8_t* num_of_results);

MHSI_INT_STATUS MHSI_QC_GetEventbyIDandTime(
                        const MHSI_API_EVENT_INPUT_BY_EVENT_ID_AND_TIME* evt_id_time,
                        uint32_t serv_key,
                        MHSI_API_EVENT_OUTPUT* output);

MHSI_INT_STATUS MHSI_QC_FetchDB(
                            MHSI_INT_FILE_TYPE db_type,
                            MHSI_QC_DB_SLOT** db_slot,
                            const MHSI_QC_SLOT_CRITERION* slot_crit,
                            MHSI_CC_FILE_INFO* file_info);

MHSI_INT_STATUS MHSI_QC_ShedDB(
                            MHSI_INT_FILE_TYPE db_type,
                            MHSI_QC_DB_SLOT* db_slot);

MHSI_INT_STATUS MHSI_QC_BindValues(
                            DBENGINE_API_DbContext* db_handle,
                            DBENGINE_API_Stmt* stmt,
                            int num_binds,
                            MHSI_QC_BIND *binds);

MHSI_INT_STATUS MHSI_QC_GetString(
                            MHSI_QC_STRING_TYPE string_type,
                            int32_t string_handle,
                            char* string,
                            SYSTEMSTRING_Handle* system_string,
                            uint16_t* str_len);

MHSI_INT_STATUS MHSI_QC_GetStringHandle(
                                    uint32_t event_seg_start_time,
                                    uint32_t e_handle,
                                    int32_t *gs_handle);

MHSI_INT_STATUS MHSI_QC_GetDefaultString(
                            MHSI_QC_STRING_TYPE string_type,
                            int32_t string_handle,
                            char* string,
                            SYSTEMSTRING_Handle* system_string,
                            uint16_t* str_len);

MHSI_INT_STATUS MHSI_QC_GetDefaultStringHandle(
                                    uint32_t event_seg_start_time,
                                    uint32_t e_handle,
                                    int32_t *gs_handle);

MHSI_INT_STATUS MHSI_QC_GetExtEventInfo(
                                        uint16_t event_id,
                                        uint32_t start_date_time,
                                        uint32_t serv_key,
                                        MHSI_API_EXT_EVENT_INFO* ext_event_info);

MHSI_INT_STATUS MHSI_QC_PurgeGridCache(void);

MHSI_INT_STATUS MHSI_QC_PrepStringStmt(
                                    MHSI_QC_DB_SLOT* slot,
                                    const MHSI_QC_QUERY* query);

MHSI_INT_STATUS MHSI_QC_FinaliseStringStmt(
                                    MHSI_QC_DB_SLOT* slot);

MHSI_INT_STATUS MHSI_QC_PrepEventStmt(
                                    MHSI_QC_DB_SLOT* slot,
                                    const MHSI_QC_QUERY* query);

MHSI_INT_STATUS MHSI_QC_FinaliseEventStmt(
                                    MHSI_QC_DB_SLOT* slot);

MHSI_INT_STATUS MHSI_QC_FinaliseStmt(
                                MHSI_INT_FILE_TYPE db_type,
                                MHSI_QC_DB_SLOT* slot);

MHSI_INT_STATUS MHSI_QC_OpenDB(
                            DBENGINE_API_DbContext** db_handle,
                            const char* file_name);

MHSI_INT_STATUS MHSI_QC_CloseDB(
                            DBENGINE_API_DbContext* db_handle);

MHSI_INT_STATUS MHSI_QC_LocateDatabase(
                                    const MHSI_QC_SLOT_CRITERION* slot_crit,
                                    MHSI_INT_FILE_TYPE db_type,
                                    MHSI_QC_DB_SLOT** db_slot);

MHSI_INT_STATUS MHSI_QC_RemoveFromDBList(
                                    MHSI_INT_FILE_TYPE db_type,
                                    const char* file_name,
                                    bool release_direct,
                                    bool file_slot_already_present);

MHSI_INT_STATUS MHSI_QC_DeleteDBList(
                                    MHSI_INT_FILE_TYPE db_type,
                                    MHSI_INT_STATUS delete_status_req);

MHSI_INT_STATUS MHSI_QC_LockChkVarMutex(void);

MHSI_INT_STATUS MHSI_QC_UnlockChkVarMutex(void);

MHSI_INT_STATUS MHSI_QC_LockDBMutex(
                                SYSTEMUTIL_THR_Mutex_t* db_mutex);

MHSI_INT_STATUS MHSI_QC_UnlockDBMutex(
                                SYSTEMUTIL_THR_Mutex_t* db_mutex);

MHSI_INT_STATUS MHSI_QC_LockCrtSlotMutex(void);

MHSI_INT_STATUS MHSI_QC_UnlockCrtSlotMutex(void);

bool MHSI_QC_IsSlotInCreationState(const char *file_name, MHSI_INT_FILE_TYPE db_type);

bool MHSI_QC_StringNICompare(
                            const char *str1,
                            const char *str2,
                            uint32_t length );


const char* MHSI_QC_DBErrorMsg(
                    DBENGINE_API_DbContext *db_handle);

/*!
 * @brief          callback function to get values of column types which as INTEGER, CHAR & BLOB.
 * @param[out]     void* - specifies the input argument given while calling callback function
 * @param[out]     int - represents num_line, which is number of columns
 * @param[out]     char** - represents strVal[], which is values of each CHAR columns
 * @param[out]     int* - represents strLen[], which is length of each CHAR column's string
 * @param[out]     int* - represents intVal[], which is values of each INT columns
 * @param[out]     int* - represents result, each result coming to callback function will be updated
 * @return         Returns the status of the request as MHSI_INT_STATUS.
 *                 Possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 */
typedef MHSI_INT_STATUS (*MHSI_QC_DB_PrepStmtCallBack)(
                                                void *pContext,
                                                int32_t num_line,
                                                const char** strVal,
                                                const int32_t *strLen,
                                                const int32_t *intVal,
                                                void *result);

MHSI_INT_STATUS MHSI_QC_DB_ExecPrepStmt(
                            DBENGINE_API_Stmt *pPrepStmt,
                            void *pArg,
                            void *results,
                            MHSI_QC_DB_PrepStmtCallBack xCallBack);

MHSI_INT_STATUS MHSI_QC_ChangeSegState(
                                            MHSI_QC_SEGMENT_STATE* state,
                                            MHSI_QC_SEGMENT_STATE intended_state,
                                            uint8_t* exec_count,
                                            bool* awaiting_release);

MHSI_INT_STATUS MHSI_QC_GetExpirationTime(
                                        uint32_t group_id,
                                        uint32_t* group_expiration_time);

MHSI_INT_STATUS MHSI_QC_ReleaseBinXMLFile(
                                        MHSI_INT_FILE_TYPE file_type);

MHSI_INT_STATUS MHSI_QC_ProcessBinXMLSchemaNSAFile(MHSI_INT_FILE_TYPE file_type);

MHSI_INT_STATUS MHSI_QC_InitBinXMLHelper(void);

MHSI_INT_STATUS MHSI_QC_InitServiceLineUp(void);

MHSI_INT_STATUS MHSI_QC_RemoveServiceLineUp(void);

MHSI_INT_STATUS MHSI_QC_TermBinXMLHelper(void);

MHSI_INT_STATUS MHSI_QC_InitialiseGrpDB(void);

MHSI_INT_STATUS MHSI_QC_FinaliseGroupDB(void);

MHSI_INT_STATUS MHSI_QC_GetEventInfoByCRID(
                                        MHSI_API_INPUT_GROUP_INFO_BY_CRID* info_by_crid,
                                        MHSI_API_CRID_AND_EVENT_INFO* evt_info,
                                        uint8_t* num_of_results);

MHSI_INT_STATUS MHSI_QC_GetListOfGroups(
                                const MHSI_API_INPUT_GRP_LIST_FOR_GRP_TYPE* group_type,
                                MHSI_API_GROUP_INFO* group_info,
                                uint8_t* num_of_results);

MHSI_INT_STATUS MHSI_QC_PostNewJobToSearchTask(
                                            const MHSI_QC_NEW_JOB_PAYLOAD *payload,
                                            uint32_t payload_size);

MHSI_API_STATUS MHSI_ErrorConvertIntToAPI(
                                MHSI_INT_STATUS status);

MHSI_INT_STATUS MHSI_QC_ValidateSearchHandle(
                        MHSI_API_SEARCH_HANDLE search_handle);

MHSI_API_STATUS MHSI_QC_SearchCreateSession(
                            MHSI_API_SEARCH_CALLBACK search_callback,
                            MHSI_API_SEARCH_HANDLE *search_handle);

MHSI_API_STATUS MHSI_QC_SearchDestroySession(MHSI_API_SEARCH_HANDLE search_handle);

MHSI_API_STATUS MHSI_QC_StartSearch(
                            const MHSI_API_SEARCH_CRITERIA* search_criteria,
                            MHSI_API_SEARCH_HANDLE search_handle);

MHSI_API_STATUS MHSI_QC_StopSearch(
                            MHSI_API_SEARCH_HANDLE search_handle);

MHSI_API_STATUS MHSI_QC_GetSearchResults(
                            MHSI_API_SEARCH_HANDLE search_handle,
                            MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                            const MHSI_API_SEARCH_RESULT *search_results);

MHSI_API_STATUS MHSI_QC_GetSearchResultsCount(
                            MHSI_API_SEARCH_HANDLE search_handle,
                            int32_t *result_count);

MHSI_API_STATUS MHSI_QC_MoveResults(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_RELATIVE_MOVE *move);

void MHSI_QC_REL_NotifyEventSegmentUpdate(
                            const MHSI_CC_UPDATED_FILE_INFO *file_info);

MHSI_INT_STATUS MHSI_QC_REL_CommenceSearchRelative(
                        const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl);

MHSI_INT_STATUS MHSI_QC_REL_GetSearchResultsRelative(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                        const MHSI_API_SEARCH_RESULT *search_results);

MHSI_API_STATUS MHSI_QC_REL_MoveSearchRelative(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_RELATIVE_MOVE *move);

MHSI_INT_STATUS MHSI_QC_REL_DetachIntermediateServicesDB(
                                        DBENGINE_API_DbContext* db_handle);

MHSI_INT_STATUS MHSI_QC_REL_AttachIntermediateServicesDB(
                                            DBENGINE_API_DbContext* db_handle);

MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpToStart(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data);

MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpToEnd(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data);

MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpFromCurrent(MHSI_QC_SEARCH_RELATIVE_DATA          *relative_data,
                                               const MHSI_API_RELATIVE_MOVE_POSITION *move_position,
                                               uint32_t                              *num_results);

MHSI_INT_STATUS MHSI_QC_REL_AZ_StartSearch(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data);

MHSI_INT_STATUS MHSI_QC_REL_AZ_StopSearch(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data);

MHSI_INT_STATUS MHSI_QC_REL_AZ_UpdateAZSearchPosition(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data);

MHSI_INT_STATUS MHSI_QC_SVCFLTR_FetchServiceDBName(const char **db_name);

MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBCreate(void);

MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBDestroy(void);

MHSI_INT_STATUS MHSI_QC_LockServiceDB(void);

MHSI_INT_STATUS MHSI_QC_UnlockServiceDB(void);

void MHSI_LockApiMutex(void);

void MHSI_UnlockApiMutex(void);


MHSI_INT_STATUS MHSI_QC_PrepEventStmtEx(MHSI_QC_DB_SLOT* slot,
                                        MHSI_QC_QUERY_TYPE_EX query_type);

MHSI_INT_STATUS MHSI_QC_FinaliseEventStmtEx(MHSI_QC_DB_SLOT* slot);

MHSI_INT_STATUS MHSI_QC_RetrieveRequisiteEventInfo(
                            const MHSI_QC_COMPLETE_EVENT_REQUEST *request,
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            uint32_t result_offset,
                            RETRIEVE_EVENT_DB_STATE evt_db_state,
                            MHSI_QC_DB_SLOT* allocated_evt_slot );

MHSI_INT_STATUS MHSI_QC_GetEHandleForGivenGIDUPID(
                                        MHSI_QC_EX_GROUP_REQUEST *group_request,
                                        MHSI_QC_COMPLETE_EVENT_REQUEST *res_e_handle,
                                        uint8_t *num_of_results);

MHSI_INT_STATUS MHSI_QC_GetEventsForGivenSeriesIDList(
                                        MHSI_QC_EX_GROUP_REQUEST *group_request,
                                        MHSI_QC_COMPLETE_EVENT_REQUEST *res_e_handle,
                                        uint32_t *series_list,
                                        uint32_t num_series,
                                        uint32_t *num_events);


void MHSI_QC_CleanupInputParams(MHSI_QC_IN_PARAM_INFO *in_param);

MHSI_INT_STATUS MHSI_QC_ParseInputParamBag(
                            MHSI_QC_IN_PARAM_INFO *in_param,
                            MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag,
                            uint8_t num_of_params);


MHSI_INT_STATUS MHSI_QC_ComputeSingleResultSize(
                            const MHSI_QC_IN_PARAM_INFO *in_param,
                            const MHSI_API_EVENT_REQUEST_FIELDS request_fields,
                            uint32_t *memory_size,
                            uint16_t *op_param_count);


MHSI_INT_STATUS MHSI_QC_ExtractBasedOnTimeEventID(
                                    MHSI_INT_EVENT_CRITERIA *int_event_criteria );

MHSI_INT_STATUS MHSI_QC_ExtractBasedOnGroupID(
                                    const MHSI_INT_EVENT_CRITERIA *int_event_criteria);

MHSI_INT_STATUS MHSI_QC_ExtractBasedOnShowID(
                                    const MHSI_INT_EVENT_CRITERIA *int_event_criteria);

MHSI_INT_STATUS MHSI_QC_ExtractBasedOnContentRef(
                                    const MHSI_INT_EVENT_CRITERIA *int_event_criteria);

MHSI_INT_STATUS MHSI_QC_ExtractBasedOnEventRef(
                                    const MHSI_INT_EVENT_CRITERIA *int_event_criteria);

MHSI_INT_STATUS MHSI_QC_FindInSearchCacheForEventInformation(MHSI_API_EVENT_INFO* info,
                                               uint32_t serv_key,
                                               uint16_t event_id);

MHSI_INT_STATUS MHSI_QC_FindInSearchICacheForBinxmlInformation(bool rec_reply,
                                            void* info,
                                            uint32_t serv_key,
                                            uint16_t event_id,
                                            uint8_t* num_of_results);

void MHSI_QC_REL_Strncat(char *str1,
                                const char *str2,
                                int caller_line);

void MHSI_QC_BuildAndExecDynamicSvcQuery(DBENGINE_API_DbContext* db_handle,
                                         MHSI_INT_SVC_QUERY_INFO *query_info,
                                         MHSI_API_SERVICE_REQUEST_FIELDS request_fields,
                                         MHSI_QC_DB_PrepStmtCallBack xCallBack);

MHSI_INT_STATUS MHSI_QC_GetSeriesIDListForGivenShow(
                                        uint32_t show_id,
                                        uint32_t *series_list,
                                        uint32_t *num_series);

void MHSI_QC_ReleaseAsyncIfAny(void);

MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBInsert(
                            uint32_t s_handle,
                            uint32_t db_sref_val,
                            const MHSI_INT_SERVICE_PROPERTIES *service_prop);

MHSI_INT_STATUS MHSI_QC_DynamicServiceDBCallback(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results);

uint32_t MHSI_QC_MapSvcFlagsSchemaToAPI(uint32_t binxml_flags,
                                        uint32_t new_cache_flags,
                                        uint32_t old_cache_flags,
                                        uint32_t mask);

void MHSI_QC_InitSvcListSession(void);

void MHSI_QC_AddFileToAsyncList(const char *file_name, MHSI_INT_FILE_TYPE file_type);

uint32_t MHSI_QC_ServiceGroupList_ComputeSingleResultMemory(
                                            MHSI_API_SERVICE_GROUP_REQUEST_FIELDS service_params,
                                            uint32_t *param_count);

void MHSI_QC_InitSvcGroupListSession(void);

MHSI_INT_STATUS MHSI_QC_FetchEventDBInfo(
                            uint32_t start_time,
                            uint32_t end_time,
                            uint32_t *num_of_dbinfo,
                            MHSI_QC_DB_MGMT **db_info);

#endif /* __INC_INT_QC__ */

