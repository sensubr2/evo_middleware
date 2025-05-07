/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           : Apicdb.h
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         : Consists of various structures & function prototypes
*
******************************************************************************/

#ifndef APICDB_H_INCLUDED
#define APICDB_H_INCLUDED

/*! \file apicdb.h
 *
 * \brief API for Compact Database  module.
 *
 *  Consists of various structures & function prototypes
 */

/**************
 *  Defines         *
 **************/

/*! \ingroup apicdb_defines
 * @{
 */

/* can't help with these values - cannot define to standard defines of dbman as this is api header file */
#define CDB_MAX_EVENT_NAME_LENGTH            (64)
                 /*!< Maximum length of event name of Compact Database(CDB) */
#define CDB_MAX_EVENT_SYNOPSIS_LENGTH        (255)
                 /*!< Maximum length of event synopsis of Compact Database(CDB)  */
#define CDB_MAX_INPUT_STRING_LENGTH            (64)
                     /*!< maximum length of input string of Compact Database(CDB) */
#define NUM_OF_SEARCH_SESSIONS                (1)
                         /*!< Number of search sessions in Compact Database(CDB)*/
/*! \brief parameters for searching events of Compact Database(CDB) */
typedef enum _searchfields
{
    CDB_SF_EVENT_NAME           = 0x01,
    CDB_SF_EVENT_SYNOPSIS       = 0x02,
    CDB_SF_EVENT_GENRE          = 0x04,
    CDB_SF_EVENT_CONTENT        = 0x08,
    CDB_SF_EVENT_RATING         = 0x10,
    CDB_SF_EVENTS_AT_TIME       = 0x20,
    CDB_SF_EVENT_EXT_SYNOPSIS   = 0x40,
    CDB_SF_EVENTS_AT_DATE       = 0x80,
    CDB_SF_EVENT_RATING_MIN     = 0x100,
    CDB_SF_EVENT_RATING_MAX     = 0x200
}SEARCHFIELDS;

/*! \brief Type of Search To be Performed on Compact Database(CDB) */
typedef enum _searchtype
{
    CDB_NONE         = 0x00,
    CDB_WILD_CARD    = 0x01,
    CDB_WORD_MATCH   = 0x02,
    CDB_STARTS_WITH  = 0x03
}SEARCHTYPE;

/*! \brief parameters for sorting events of Compact Database(CDB) */
typedef enum _sortfields
{
    SORT_EVENT_NAME          = 0x1,
    SORT_EVENT_GENRE         = 0x2,
    SORT_EVENT_SYNOPSIS      = 0x3,
    SORT_EVENT_CONTENT       = 0x4,
    SORT_EVENT_RATING        = 0x5,
    SORT_EVENT_TIME          = 0x6,
    SORT_EVENT_EXT_SYNOPSIS  = 0x7
}SORTFIELD;

/*! \brief  Types of schema of Compact Database(CDB) */
typedef enum _schematype
{
    CDB_AZ_SCHEMA                       = 0x01,
    CDB_ADVSRCH_SCHEMA                  = 0x02,
    CDB_PROGRAM_GRID_SCHEMA             = 0x03,
    CDB_CUSTOM_SCHEMA                   = 0x04,
    CDB_PROGRAM_GRID_EXT_INFO_SCHEMA    = 0x05,
    CDB_PROGRAM_GRID_NGB_SARFT_SCHEMA   = 0x06,
    CDB_EMD_EVENTS_SCHEMA               = 0x07
}CDB_SCHEMA_TYPE;

/*! \brief  Parameters of schema fields of Compact Database(CDB) */
typedef enum _schema_fields
{
    CDB_SCHEMAFIELD_SERVICE_ID          = 0x001,
    CDB_SCHEMAFIELD_EVENT_ID            = 0x002,
    CDB_SCHEMAFIELD_EVENT_START_DAY     = 0x004,
    CDB_SCHEMAFIELD_EVENT_START_TIME    = 0x008,
    CDB_SCHEMAFIELD_EVENT_DURATION      = 0x010,
    CDB_SCHEMAFIELD_EVENT_GENRE         = 0x020,
    CDB_SCHEMAFIELD_EVENT_CONTENT       = 0x040,
    CDB_SCHEMAFIELD_EVENT_RATING        = 0x080,
    CDB_SCHEMAFIELD_EVENT_NAME          = 0x100,
    CDB_SCHEMAFIELD_EVENT_SYNOPSIS      = 0x200
}CDB_SCHEMA_FIELDS;

/*! \brief   Directions of search of Compact Database(CDB) */
typedef enum _search_direction
{
    DIRECTION_NONE,
    NEXT_RESULT_SET,
    PREV_RESULT_SET
}SEARCH_DIRECTION;

/*! \brief   eitsc storage commanads */
typedef enum eitsc_storage_command
{
    STORE_EITSC_IN_FLASH                = 0x00,
    LOAD_EITSC_FROM_FLASH               = 0x01,
    DELETE_EITSC_FROM_FLASH             = 0x02,
    GET_EITSC_FLASH_DB_ACCESS_STATUS    = 0x03,
    GET_EITSC_STORAGE_DATE_TIME         = 0x04
}EITSC_STORAGE_COMMAND;

/*! \brief   eitsc flash flash access data */
typedef enum _flash_access
{
    FLASH_NOT_ACCESSING     = 0x00,
    FLASH_ACCESSING         = 0x01,
    FLASH_ACCESS_COMPLETE   = 0x02
}EITSC_FLASH_ACCESS;

/*! \brief   eitsc flash operation */
typedef enum _cdb_eitsc_operations
{
    EIT_LOAD_FROM_FLASH   = 0,
    EIT_STORE_IN_FLASH    = 1
}EITSC_OPERATION;

/*! \brief   cdb/mhsi search status */
typedef enum _cdb_search_status
{
    CDB_SEARCH_STATUS_UNDEF             = 0, /*!< @brief Undefined Search Status. */
    CDB_SEARCH_STATUS_INITIATED         = 1, /*!< @brief Search Initiated.*/
    CDB_SEARCH_STATUS_PARTIAL           = 2, /*!< @brief Search in progress but partial
                                                                               results are available.*/
    CDB_SEARCH_STATUS_COMPLETED         = 3, /*!< @brief Search completed.*/
    CDB_SEARCH_STATUS_STOPPED           = 4, /*!< @brief Session has been stopped. */
    CDB_SEARCH_STATUS_INTERRUPTED       = 5, /*!< @brief Search Interrupted.*/
    CDB_SEARCH_STATUS_FAILED            = 6, /*!< @brief Search Failed.*/
    CDB_SEARCH_STATUS_INFO_NOT_FOUND    = 7, /*!< @brief Search info not found.*/
    CDB_SEARCH_STATUS_LAST_VALUE        = 8, /*!< @brief Last value of Search Status. */
}CDB_SEARCH_STATUS;    

/** @brief Enuemration listing the Search Results Sort Orders  */
typedef enum _sortorder
{
    SORTORDER_UNDEF,        /*!< @brief Undefined Result Sort Order. */
    SORTORDER_ASCENDING,    /*!< @brief Results sorted in Ascending Order. */
    SORTORDER_DESCENDING,   /*!< @brief Results sorted in Descending Order. */
    SORTORDER_LAST_VALUE    /*!< @brief Last Value of Result Sort Order. */
}SORTORDER;

/*! \brief   search status callback prototype for mhsi/cdb */
typedef STATUS (*CDB_SEARCH_CALLBACK)(TAG search_handle, CDB_SEARCH_STATUS search_status,
                                    USHORT num_results, void *user_data);

/*! \brief   eitsc flash return data */
typedef struct flash_return
{
    EITSC_STORAGE_COMMAND eitsc_command;
    union
    {
        NDS_TIME nds_time;
        EITSC_FLASH_ACCESS flash_access_status;
    }flash_data;
}EITSC_FLASH_COMMAND;

/*! \brief   Search criteria for Compact Database(CDB) */
typedef struct _cdb_search_criteria
{
    char *input_string;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
    SEARCHFIELDS search_combo;
    SORTFIELD sort_field;
    SEARCHTYPE type;
    SORTORDER order_type;
}CDB_SEARCH_CRITERIA;

/*! \brief   Search parameters for Compact Database(CDB) */
typedef struct _cdb_search_params
{
    CDB_SEARCH_CRITERIA *search_criteria;
    USHORT start_time_of_search;
    USHORT end_time_of_search;
    TAG *search_handle;
    NDS_TIME event_time;
}CDB_SEARCH_PARAMS;

/*! \brief   Search parameters for Compact Database(CDB) */
typedef struct _cdb_search_params_ex
{
    CDB_SEARCH_CRITERIA *search_criteria;
    USHORT start_time_of_search;
    USHORT end_time_of_search;
    TAG *search_handle;
    NDS_TIME event_time; /* start time */
    NDS_TIME event_end_time;
    CDB_SEARCH_CALLBACK search_callback;
    void *user_ctx;
    BOOLEAN group_duplicates;
    USHORT lang_handle;
    ULONG max_results_req;
}CDB_SEARCH_PARAMS_EX;


/*! \brief  search result output structure format */
typedef struct _search_result
{
    DVB_EVENT_REF event_reference;
    USHORT event_start_day;
    ULONG event_start_time;
    ULONG event_duration;
    UBYTE event_parental_rating;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE *event_name; /* Max 30 but should add one for null terminator */
    ULONG event_series_id;
    ULONG *reserver; /* reserved for future use, to return ROWID */
}CDB_SEARCH_RESULT;

/*!\brief   Status of advance search in CDB */
typedef struct _PL_ADVSEARCH_STATUS
{
    TAG search_handle;
    USHORT result_count;
    USHORT status;
}PL_ADVSEARCH_STATUS;

/*!\brief   Status of eitsc flash store or load using CDB */
typedef struct _PL_EITSC_FLASH_STATUS
{
    EITSC_OPERATION eit_operation;
    USHORT          status;
}PL_EITSC_FLASH_STATUS;

/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup apicdb_functions
 * @{
 */
/*******************************************************************************
 *
 *  Function Name : APICDBConfig
 *
 ******************************************************************************/
/*!
 *  \brief              Configure the database of Compact Database(CDB)
 *
 *  \param[in]       no_of_hours_to_store      Time taken to store
 *  \param[in]       schema_type               type of schema involved
 *  \param[in]       schema_fields             Parameters of schema field
 *  \param[in]       max_search_results        Maximum search result
 *
 *  \return            STATUS
 *
 ******************************************************************************/
extern STATUS APICDBConfig(USHORT no_of_hours_to_store, CDB_SCHEMA_TYPE schema_type, CDB_SCHEMA_FIELDS schema_fields, USHORT max_search_results);


/*******************************************************************************
 *
 *  Function Name : APICDBEventSearch
 *
 ******************************************************************************/
/*!
 *  \brief              Perform various search operations on Event Information database
 *
 *  \param[in]      *search_params         Parameters for searching in the database
 *  \param[in]      *reserved              reserved for future use
 *
 *  \return           STATUS
 *
 ******************************************************************************/
extern STATUS APICDBEventSearch(CDB_SEARCH_PARAMS *search_params, void *reserved);


/*******************************************************************************
 *
 *  Function Name : APICDBEventSearchEx
 *
 ******************************************************************************/
/*!
 *  \brief              Perform various search operations on Event Information database
 *
 *  \param[in]      *search_params         Parameters for searching in the database
 *  \param[in]      *reserved              reserved for future use
 *
 *  \return           STATUS
 *
 ******************************************************************************/
extern STATUS APICDBEventSearchEx(CDB_SEARCH_PARAMS_EX *search_params, void *reserved);


/*******************************************************************************
 *
 *  Function Name : APICDBCancelEventSearch
 *
 ******************************************************************************/
/*!
 *  \brief            Cancel the active search session
 *
 *  \param[in]    search_handle        Handler for searching through the database
 *
 *  \return          STATUS
 *
 ******************************************************************************/
extern STATUS APICDBCancelEventSearch(TAG search_handle);


/*******************************************************************************
 *
 *  Function Name : APICDBGetSearchResults
 *
 ******************************************************************************/
/*!
 *  \brief             Get the SearchResults
 *
 *  \param[in]        search_handle           Handler for searching through the database
 * \param[in,out]    *search_results          Pointer for storing searched results
 * \param[in]         search_direction        Specifies the direction of search
 * \param[in]         no_of_items_to_skip     The number of items to be skipped while search
 * \param[in,out]    *get_n_items             Pointer to get n number of items
 *
 *  \return           STATUS
 *
 ******************************************************************************/
extern STATUS APICDBGetSearchResults(TAG search_handle, CDB_SEARCH_RESULT *search_results,
            SEARCH_DIRECTION search_direction, USHORT no_of_items_to_skip, USHORT *get_n_items);


/*******************************************************************************
 *
 *  Function Name : APICDBGetSearchResultCount
 *
 ******************************************************************************/
/*!
 *  \brief              Get the previous SearchResult count
 *
 *  \param[in]      search_handle             Handler for searching through the database
 *  \param[out]    *result_count              Pointer for storing the count of search result
 *
 *  \return            STATUS
 *
 ******************************************************************************/
extern STATUS APICDBGetSearchResultCount(TAG search_handle, USHORT *result_count);

/*******************************************************************************
 *
 *  Function Name : APIEitscStorageControl
 *
 ******************************************************************************/
/*!
 *  \brief              Issue the eitsc storage control command
 *
 *  \param[in]     *flash_command             eitsc_command will issue the command to perform
 *  \param[out]    *flash_command             flash_data will return the data required if any.
 *
 *  \return            STATUS
 *
 ******************************************************************************/
extern STATUS APIEitscStorageControl(EITSC_FLASH_COMMAND  *flash_command);

/*! @} */

#endif

