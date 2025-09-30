/**********************************************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       :
*  File Name              : eitdb_norm.h
*  Author                 : Vimaladhithan G K
*  Originated             :
*
*  Description            : This file provides the required interface for accessing the EITDB component
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
**********************************************************************************************************/

#ifndef _EITDBIF_H
#define _EITDBIF_H

#ifdef __cplusplus
extern "C" {
#endif

#define _in_
#define _out_
#define _in_out_

#define EITDB_MAX_SORT_CRITERIA              (1)    /*!< @brief Maximum Sort criteria supported. */

typedef enum
{
    EITDB_PRESENT_EVENT,
    EITDB_FOLLOWING_EVENT
}EITDB_PRESENT_FOLLOWING;

/*! @} */
/*! @brief Handle to a EITDB session. */
typedef ULONG EITDB_SESSION_HANDLE;

/*! @brief Handle to a EITDB client user data. */
typedef ULONG EITDB_CLIENT_USER_DATA;

/*! @brief Handle to a EITDB client. */
typedef ULONG EITDB_CLIENT_HANDLE;

/*! @brief Handle to a EITDB result elem. */
typedef ULONG EITDB_RESULT_ELEM;

typedef enum _EITDB_SEARCH_STATUS
{
    EITDB_SEARCH_STATUS_UNDEF,                /*!< @brief Undefined Search Status. */
    EITDB_SEARCH_STATUS_INITIATED,            /*!< @brief Search Initiated.*/
    EITDB_SEARCH_STATUS_PARTIAL,              /*!< @brief Search in progress but partial
                                                         results are available.*/
    EITDB_SEARCH_STATUS_COMPLETED,            /*!< @brief Search completed.*/
    EITDB_SEARCH_STATUS_INTERRUPTED,          /*!< @brief Search Interrupted.*/
    EITDB_SEARCH_STATUS_FAILED,               /*!< @brief Search Failed.*/
    EITDB_SEARCH_STATUS_CLOSED,               /*!< @brief Session has been closed. */
    EITDB_SEARCH_STATUS_LAST_VALUE            /*!< @brief Last value of Search Status. */
}EITDB_SEARCH_STATUS;

/* Need to find the datatype and size of each property below */
typedef enum event_property
{
    E_EVENT_PROP_EVENT_NAME,
    E_EVENT_PROP_UPNP_CLASS,
    E_EVENT_PROP_EVENT_RES,
    E_EVENT_PROP_EVENT_RES_PROTOCOL_INFO,
    E_EVENT_PROP_EVENT_RES_DURATION,
    E_EVENT_PROP_EVENT_ID,
    E_EVENT_PROP_EVENT_ID_TYPE,
    E_EVENT_PROP_SERVICE_ID,
    E_EVENT_PROP_SERVICE_ID_TYPE,
    E_EVENT_PROP_SERVICE_NUMBER,
    E_EVENT_PROP_SERVICE_NAME,
    E_EVENT_PROP_EVENT_RATING,
    E_EVENT_PROP_EVENT_RATING_TYPE,
    E_EVENT_PROP_SERIES_ID,
    E_EVENT_PROP_SERIES_ID_TYPE,
    E_EVENT_PROP_EVENT_START_TIME,
    E_EVENT_PROP_EVENT_END_TIME,
    E_EVENT_PROP_EVENT_DESC,
    E_EVENT_PROP_EVENT_LONG_DESC,
    E_EVENT_PROP_EVENT_GENRE,
    E_EVENT_PROP_EVENT_SUB_GENRE,
    E_EVENT_PROP_SERVICE_PROVIDER,
    E_EVENT_PROP_PAY_PER_VIEW,
    E_EVENT_PROP_RECORDABLE,
    E_EVENT_PROP_X_FLAGS,
    E_EVENT_PROP_X_FLAG_IS_HD_EVENT,
    E_EVENT_PROP_X_FLAG_IS_LINKED,
    E_EVENT_PROP_X_FLAG_IS_IPPV,
    E_EVENT_PROP_X_FLAG_IS_OPPV,
    E_EVENT_PROP_X_FAV_CHANNEL_NUMBER,
    E_EVENT_PROP_X_SERVICE_TYPE,
    E_EVENT_PROP_X_CANONICAL_NAME,
    E_EVENT_PROP_X_CONTENT_FLAGS,
    E_EVENT_PROP_X_SERVICE_FLAGS,
    E_EVENT_PROP_X_SFLAG_MANUALLY_ADDED,
    E_EVENT_PROP_X_SFLAG_IN_BOUQUET,
    E_EVENT_PROP_X_SFLAG_HIDDEN_FROM_GUIDE,
    E_EVENT_PROP_X_PARENT_SERVICE_LOCATOR,
    E_EVENT_PROP_MAX_PROP,
    E_EVENT_PROP_INVALID_PROP
}EITDB_EVENT_PROPERTY;

/*! @brief Enuemration listing the Search Results Sort Orders exposed by EITDB. */
typedef enum EITDB_SORT_ORDER_
{
    EITDB_SORT_ORDER_ASCENDING,    /*!< @brief Results sorted in Ascending Order. */
    EITDB_SORT_ORDER_DESCENDING,   /*!< @brief Results sorted in Descending Order. */
}EITDB_SORT_ORDER;

/*! @brief Enumeration listing the possible operations on parameters. */
typedef enum eitdb_operator
{
    EITDB_PARAMETER_OPERATOR_UNDEF,                      /*!< @brief Undefined Parameter Operator. */
    EITDB_PARAMETER_OPERATOR_NONE,                       /*!< @brief No operator. */
    EITDB_PARAMETER_OPEN_PARANTHESIS,                    /*!< @brief open paranthesis Operator. */
    EITDB_PARAMETER_CLOSE_PARANTHESIS,                   /*!< @brief cose paranthesis Operator. */
    EITDB_PARAMETER_OPERATOR_EQUALS_TO,                  /*!< @brief Equals To Operator. */
    EITDB_PARAMETER_OPERATOR_NOT_EQUAL_TO,               /*!< @brief Not Equal To Operator. */
    EITDB_PARAMETER_OPERATOR_GREATER_THAN,               /*!< @brief Greater Than operator. */
    EITDB_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUALS_TO,  /*!< @brief Greater Than OR Equals To operator. */
    EITDB_PARAMETER_OPERATOR_LESS_THAN,                  /*!< @brief Lesser Than operator. */
    EITDB_PARAMETER_OPERATOR_LESS_THAN_OR_EQUALS_TO,     /*!< @brief Lesser Than OR Equals To operator. */
    EITDB_PARAMETER_OPERATOR_CONTAINS,
    EITDB_PARAMETER_OPERATOR_DOES_NOT_CONTAIN,
    EITDB_PARAMETER_OPERATOR_EXISTS,
    EITDB_PARAMETER_OPERATOR_DERIVED_FROM,
    EITDB_PARAMETER_OPERATOR_AND,                        /*!< @brief And operator. */
    EITDB_PARAMETER_OPERATOR_OR,                         /*!< @brief OR operator. */
    EITDB_PARAMETER_OPERATOR_LAST_VALUE                  /*!< @brief Last value of Parameter Operator type. */
}EITDB_OPERATOR;

/*! @brief Structure used to set variable length string. */
typedef struct EITDB_PLAIN_STRING_
{
    UBYTE       *pString;        /*!< @brief Pointer to the pString. */
    ULONG        string_len;     /*!< @brief Length of the pString in bytes. */
}EITDB_PLAIN_STRING;

/*! @brief Generic data structure used for setting aggregate data-type Search Parmeters or
    Result Fields. */
typedef struct EITDB_AGGREGATE_DATA_
{
    void    *pData;        /*!< @brief Pointer to the corresponding Aggregate data structure. */
    ULONG   data_len;       /*!< @brief Size of the Aggregate Data Structure in bytes. */
}EITDB_AGGREGATE_DATA;

/*! @brief Parameter bag for setting the search request */
typedef struct eitdb_parambag
{
    EITDB_EVENT_PROPERTY    prop_id;              /*!< @brief The Parameter Type to set. */
    EITDB_OPERATOR    operator;            /*!< @brief Operation that has to be used. */

    /*! @brief Parameter data that is used to set or retrieve Integer, String or Aggregate
        data to or from GSA. */
    union
    {
        ULONG                   int_value;        /*!< @brief Interger Data. */
        UBYTE*                  string_data;      /*!< @brief String Data. */
        EITDB_AGGREGATE_DATA    aggr_data;        /*!< @brief Aggregate Data. */
        EITDB_EVENT_PROPERTY          compare_prop;     /*!< @brief 'type' should be EITDB_PARAM_TYPE_COMPARE_OPERANDS
                                                      Will compare 2 searchable fields.*/
    }data;                                        /*!< @brief Data to set. */
}EITDB_PARAMBAG;


/*! @brief Structure used to set the Sort Criterion for a Search Session. */
typedef struct EITDB_SORT_CRITERION_
{
    EITDB_EVENT_PROPERTY       field_type;   /*!< @brief Field on which to sort the search results. */
    EITDB_SORT_ORDER     order_type;   /*!< @brief Order of the search results. */
}EITDB_SORT_CRITERION;


/*! @brief Structure used to set Multi-level Sort options for a Search Session. */
typedef struct EITDB_SORT_CRITERIA_LIST_
{
    EITDB_SORT_CRITERION criteria[EITDB_MAX_SORT_CRITERIA];  /*!< @brief Sort Criteria to be applied */
    ULONG num_sort_criterion;             /*!< @brief Number of Sort criteria Set */
}EITDB_SORT_CRITERIA_LIST;

/*! @brief Structure used to set search parameter.*/
typedef struct EITDB_SEARCH_PARAMETER_
{
    ULONG                       num_of_params;      /*!< @brief Number of parameters filled in the param bag. */
    EITDB_PARAMBAG      *pParam_bag;        /*!< @brief search param to be used for performing search operation */
}EITDB_SEARCH_PARAM;

/*This sturcture is used to store the data fecthed through 'EITDB_GetPropData'.
  The union contains the data strutures which are exposed through the function*/
typedef struct
{
    union
    {
        DVB_EVENT_REF *event_ref;
        NDS_TIME *time;
    }data;
}EITDB_COMMON_DATA;

typedef struct tag_eitdb_event_info
{
    DVB_EVENT_REF   event_ref;
    UBYTE           *event_name;
    UBYTE           *service_id;
    UBYTE           *service_id_type;
    UBYTE           *service_name;
    UBYTE           event_genre;
    UBYTE           event_sub_genre;
    UBYTE           event_rating;
    UBYTE           series_id_type;    
    USHORT          series_id;
    USHORT          logical_ch_num;
    NDS_TIME        event_start_time;
    NDS_TIME        event_end_time;
    UBYTE           *synopsis;
    UBYTE           *extended_synopsis;
    /*X_Flags to be decided to add or not*/
}EITDB_EVENT_INFO;

typedef struct
{
    DVB_EVENT_REF event_ref;    /*This is the event ref of the event*/
    BOOLEAN event_found;          /*This will be filled during the search*/
    NDS_TIME event_start_time;  /*This will be filled during the search. This will be used for
                                  sorting the events according to the event start time*/
}EITDB_EVENT_SEARCH_LIST;

/*Structure holding the search request*/
typedef struct tag_eitdb_window_req
{
    NDS_TIME    start_date_time;      /*Start time for search*/
    ULONG       window_duration;      /*End time for search*/
    ULONG       start_index;          /*Start index for search*/
    ULONG       required_num_results; /*Required number of results for search*/
}EITDB_WINDOW_REQ;

/*Structure to hold the data to sort the search in descending order. This stores the data per subtable*/
typedef struct
{
    USHORT mjd;                 /*Start day of the event present at start_evet_offset*/
    USHORT start_evt_offset;    /*Offset of the event found first for the given search query*/
    USHORT end_evt_offset;      /*Offset of the event found last for the given search query in the subtable*/
}EITDB_SORT_DATA;

/*This stores the number of events found per service during search*/
typedef struct tag_eitdb_service_info
{
    SERVICE_REF serv_ref;   /*Service Ref*/
    ULONG no_of_events;     /*No of events found for the service*/
}EITDB_SERVICE_INFO;

/*This stores the number of services which are reuired to search*/
typedef struct tag_eitdb_window_resp
{
    EITDB_SERVICE_INFO *eitdb_resp_serv;    /*List of services to search for*/
    ULONG num_services;                     /*Number of services*/
}EITDB_WINDOW_RESP;

/*This stores the number of services which are required to search*/
typedef struct tag_eitdb_num_of_services
{
    ULONG num_si_services;    	/*List of services through DVB SI*/
    ULONG num_non_si_services;  /*Number of services through CAL*/
}EITDB_NUM_OF_SERVICES;

/** @addtogroup search_operations */
/*! @{ */
/*******************************************************************************
*
*  Function Name : EITDB_SEARCH_STATUS_NOTIFY
*
*******************************************************************************/
/*!
    \brief Type of EITDB Search Status notify call-back function.

         This callback is used to notify EITDB the initiated search status and the
         current search count.

    \param[in] session_handle Handle to EITDB search session.
    \param[in] search_status Current status of the plug-in search session-complete
                           as defined in #EITDB_SEARCH_STATUS.
    \param[in] num_results Number of results available with the plug-in thus far.
    \param[in] user_data The user context given by clients in the Search-start API.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
typedef STATUS ( *EITDB_SEARCH_STATUS_NOTIFY) (
                                            _in_ EITDB_SESSION_HANDLE session_handle,
                                            _in_ EITDB_SEARCH_STATUS search_status,
                                            _in_ ULONG num_results,
                                            _in_ ULONG num_total_results,
                                            _in_ EITDB_CLIENT_USER_DATA user_data);

/*******************************************************************************
*
*  Function Name : EITDB_STOP_SEARCH_NOTIFY
*
*******************************************************************************/
/*!
    \brief Type of EITDB Search Stop status notify call back function.

         This call back is used to notity the status of EITDB search stop operation
         initiated by various clients.

    \param[in] session_handle Handle to EITDB search session.
    \param[in] search_status Status of EITDB search as defined in #EITDB_SEARCH_STATUS.
    \param[in] user_data The user context given by clients in the Search-stop API.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
typedef STATUS ( *EITDB_STOP_SEARCH_NOTIFY) (
                                        _in_ EITDB_SESSION_HANDLE session_handle,
                                        _in_ EITDB_SEARCH_STATUS search_status,
                                        _in_ EITDB_CLIENT_USER_DATA user_data);
/*! @} */

/** @addtogroup search_operations */
/*! @{ */
/*******************************************************************************
*
*  Function Name : EITDB_NOTIFY_UPDATE
*
*******************************************************************************/
/*!
    \brief Type of EITDB update notification to local clients.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
typedef STATUS ( *EITDB_NOTIFY_UPDATE) ();
/*! @} */
typedef struct
{
    EITDB_NOTIFY_UPDATE pCb_notify_update_cb;
    EITDB_SEARCH_STATUS_NOTIFY pCb_notify_search_stat_cb;
    EITDB_STOP_SEARCH_NOTIFY pCb_notify_search_stop_cb;
}EITDB_CLIENT_CBS;

/*! @brief Structure used to register a client to EITDB.*/
typedef struct _EITDB_CLIENT
{
    UBYTE client_id;
    UBYTE num_of_sessions_holding;
    EITDB_CLIENT_CBS client_cbs;
} EITDB_CLIENT;

/*The following structure is a session for a particular opration with EITDB
    All required parameters which needs to passed across EITDB functions should be added here*/
typedef struct
{
    UBYTE session_id;
    ULONG client_handle;                  /*This will be the client handle to which the session will belong*/
/*This will store the tag to list of services for which the search has to be performed in case service based search*/    
    MEMORY_TAG service_list_tag;
    MEMORY_TAG event_list_tag;
}EITDB_SESSION_DATA;
/** @addtogroup general_definitions */
/*! @{ */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_RegisterClient
*
*******************************************************************************/
/*!
    \brief Registers a client with EITDB

    \param[in]   p_client           The client to register
    \param[out]  p_clientHandle     Handle to the client.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    An error may occur when maximum supported clients are already registered.
*/

STATUS EITDB_RegisterClient ( _in_ EITDB_CLIENT_CBS *pClient_cbs, _out_ EITDB_CLIENT_HANDLE *pClient_handle );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_UnRegisterClient
*
*******************************************************************************/
/*!
    \brief Removes client from EITDB

    \param[in]   client_handle Handle to the client.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    All associated session will be released abruptly. Any more calls with this client handle will fail.
*/
STATUS EITDB_UnRegisterClient ( _in_ const EITDB_CLIENT_HANDLE client_handle );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_IsDBReady
*
*******************************************************************************/
/*!
    \brief Checks whether the DB is loaded into db manager and EITDB is ready to perform
      search operations.

    \param none

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/

BOOLEAN EITDB_IsDBReady ( );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_IsPropertySearchableandSortable
*
*******************************************************************************/
/*!
    \brief Checks whether a property is searchable or sortable within the database

    \param[in]  prop_id         property to be checked
    \param[out] searchable      whether the property is searchable
    \param[out] sortable        whether the property is sortable
    
    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
STATUS EITDB_IsPropertySearchableandSortable(EITDB_EVENT_PROPERTY prop_id, BOOLEAN* searchable, BOOLEAN* sortable);
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_CreateSession
*
*******************************************************************************/
/*!
    \brief Allows clients to create a session.

    \param[in]   client_handle      Handle to the client.
    \param[out]  pSession_handle    Handle to the session on which various operations
                                    (search/browse data transfer) are possible.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
STATUS EITDB_CreateSession ( _in_ const EITDB_CLIENT_HANDLE client_handle,  _out_ EITDB_SESSION_HANDLE *pSession_handle );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_ReleaseSession
*
*******************************************************************************/
/*!
    \brief Releases the session allocated for a client.

    \param[in] session_handle .

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
STATUS EITDB_ReleaseSession ( _in_ EITDB_SESSION_HANDLE session_handle);
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_StartSearch
*
*******************************************************************************/
/*!
    \brief This functions starts search based on the search param passed.

    \param[in]  session_handle      Handle to the client.
    \param[in]  p_searchParam       The parameter bag that stores the search criteria for that session.
    \param[out] isValid             out_param to notify is the search is valid.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
void EITDB_ValidateSearch ( _in_ EITDB_SESSION_HANDLE session_handle,
                                _in_ EITDB_SEARCH_PARAM *pSearch_param,
                                _out_ BOOLEAN* isValid);
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_StartSearch
*
*******************************************************************************/
/*!
    \brief This functions starts search based on the search param passed.

    \param[in]  session_handle              Handle to the client.
    \param[in]  p_searchParam               The parameter bag that stores the search criteria for that session.
    \param[in]  user_data                   the data to be passed when the callback function is called.
    \param[in]  required_num_results        required number of results from the search. Can be zero if using wildcard
    \param[out] total_num_results           total number of results matching the search criteria 
    \param[in]  sync                        Tells whether the search has to be performed sync or async
    
    \return OK on successful execution.
    \return ASYNC if result will be notified asynchronously
    \return other STATUS values if an error occured.
*/
STATUS EITDB_StartSearch ( _in_ const EITDB_SESSION_HANDLE session_handle,
                                _in_ BOOLEAN default_filter,
                                _in_ EITDB_SEARCH_PARAM *pSearch_param,
                                _in_ EITDB_SORT_CRITERIA_LIST *sort_criteria,
                                _in_ EITDB_CLIENT_USER_DATA user_data,
                                _in_ ULONG start_index,
                                _in_ ULONG required_num_results,
                                _out_ ULONG* total_num_results,
                                _in_ BOOLEAN sync);
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_StopSearch
*
*******************************************************************************/
/*!
    \brief Interrupts the ongoing search operation. The status of the stop operation would be notified
      by the callback function passed.

    \param[in] session_handle   Handle to the search session.
    \param[in] userData the data to be passed when the callback function is called.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
STATUS EITDB_StopSearch ( _in_ const EITDB_SESSION_HANDLE session_handle,
                                _in_ EITDB_CLIENT_USER_DATA user_data );
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_CloseSearch
*
*******************************************************************************/
/*!
    \brief This function is used to destroy all previous search results using the corresponding handle.
     If the same handle is passed to fetch any result will fail.

    \param[in] session_handle Handle to the session which should be closed.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
STATUS EITDB_CloseSearch ( _in_ const EITDB_SESSION_HANDLE session_handle );
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_GetResultEvents
*
*******************************************************************************/
/*!
    \brief Used to get all event_refs resulted from the search operation.

    \param[in]       session_handle     Handle to the session for which the result is needed.
    \param[in]       retrivelIndex      Index from which the result is requested.
    \param[_in_out_] pNum_elems         pointer to the number of elements required from the EITDB.
                                        The value will be modified if fewer results are found than requested.
    \param[_in_out_] pevent_refs        Memory to store the evet_refs are allocated by the caller, will
                                        be filled by EITDB and returned.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    This api should be called by clients after it receives the EITDB_SEARCH_STATUS_NOTIFY callback
    with sufficient results.
*/
STATUS EITDB_GetResultEvents ( _in_ const EITDB_SESSION_HANDLE session_handle,
                                   _in_ ULONG             retrivel_index,
                                   _in_out_ ULONG*        pNum_elems,
                                   _in_out_ DVB_EVENT_REF*   pEvent_ref);
/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_StartRetriveResultForEvent
*
*******************************************************************************/
/*!
    \brief This function is used to inform EITDB that clients would start to fetch results for that
      particular event_ref.

    \param[in] session_handle       Handle to the session for which result retrival is started.
    \param[in] event_ref            Event for which result retrival is started.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/
STATUS EITDB_StartRetriveResultForEvent (
                                _in_ const EITDB_SESSION_HANDLE session_handle,
                                _in_ DVB_EVENT_REF         *event_ref);
/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_StopRetriveResultForEvent
*
*******************************************************************************/
/*!
    \brief This function is used to inform EITDB that clients have completed the result retrival for that
    particular event_ref.

    \param[in] session_handle   Handle to the session for which result retrival is started.
    \param[in] event_ref        Event for which result retrival is started.

    \return OK on successful execution.
    \return other STATUS values if an error occured.
*/

STATUS EITDB_StopRetriveResultForEvent (
                                _in_ const EITDB_SESSION_HANDLE session_handle,
                                _in_ const DVB_EVENT_REF         event_ref);
/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_GetPropData
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the data property of all the search results.

    \param[in] session_handle   Handle to the session for which the result is needed.
    \param[in] event_ref        Event for which result retrival is started.    
    \param[in] prop_id          Id Property to get.
    \param[in] pData            Data for the requested property
                                The length field of the XDATA* parameter that is passed in by the caller is the available 
                                space for data as allocated by the caller and should not exceed the maximum length of the property.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    This api should be called by clients after calling the api EITDB_StartRetriveResultForEvent for that particular
    event_ref.
*/
STATUS EITDB_GetPropData (
                            _in_ const EITDB_SESSION_HANDLE session_handle,
                            _in_ ULONG instance,
                            _in_ DVB_EVENT_REF event_ref,
                            _in_ EITDB_EVENT_PROPERTY prop_id,
                            _out_ EITDB_COMMON_DATA *pData);

/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_GetPropString
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the string property of all the search results.

    \param[in] session_handle   Handle to the session for which the result is needed.
    \param[in] event_ref        Event for which result retrival is started.    
    \param[in] prop_id          Id Property to get.
    \param[in] buff_len         length of the string buffer pointed by pStr
    \param[out] pStr            String contained in the property, memory allocated is of maximum size of the property.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    This api should be called by clients after calling the api EITDB_StartRetriveResultForEvent for that particular
    event_ref.
*/
STATUS EITDB_GetPropString (
                            _in_ const EITDB_SESSION_HANDLE session_handle,
                            _in_ ULONG instance,
                            _in_ DVB_EVENT_REF event_ref,
                            _in_ EITDB_EVENT_PROPERTY prop_id,
                            _in_ ULONG buff_len,
                            _out_ UBYTE *pStr );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_GetPropLong
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the long property of all the search results.

    \param[in] session_handle   Handle to the session for which the result is needed.
    \param[in] event_ref        Event for which result retrival is started.
    \param[in] prop_id          Id Property to get.
    \param[in] pVal             The value of the given property.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    This api should be called by clients after calling the api EITDB_StartRetriveResultForEvent for that particular
    event_ref.
*/
STATUS EITDB_GetPropLong (
                            _in_ const EITDB_SESSION_HANDLE session_handle,
                            _in_ ULONG instance,
                            _in_ DVB_EVENT_REF event_ref,
                            _in_ EITDB_EVENT_PROPERTY prop_id,
                            _out_ ULONG *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_GetPropShort
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the shiort property of all the search results.

    \param[in] session_handle   Handle to the session for which the result is needed.
    \param[in] event_ref        Event for which result retrival is started.
    \param[in] prop_id          Id Property to get.
    \param[in] pVal             The value of the given property.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    This api should be called by clients after calling the api EITDB_StartRetriveResultForEvent for that particular
    event_ref.
*/
STATUS EITDB_GetPropShort (
                            _in_ const EITDB_SESSION_HANDLE session_handle,
                            _in_ ULONG instance,
                            _in_ DVB_EVENT_REF event_ref,
                            _in_ EITDB_EVENT_PROPERTY prop_id,
                            _out_ USHORT *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_GetPropByte
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the char property of all the search results.

    \param[in] session_handle   Handle to the session for which the result is needed.
    \param[in] event_ref        Event for which result retrival is started.
    \param[in] prop_id          Id Property to get.
    \param[in] pVal             The value of the given property.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    This api should be called by clients after calling the api EITDB_StartRetriveResultForEvent for that particular
    event_ref.
*/
STATUS EITDB_GetPropByte (
                            _in_ const EITDB_SESSION_HANDLE session_handle,
                            _in_ ULONG instance,                            
                            _in_ DVB_EVENT_REF event_ref,
                            _in_ EITDB_EVENT_PROPERTY prop_id,
                            _out_ UBYTE *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : EITDB_GetPropBool
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the bool property of all the search results.

    \param[in] session_handle   Handle to the session for which the result is needed.
    \param[in] event_ref        Event for which result retrival is started.
    \param[in] prop_id          Id Property to get.
    \param[in] pVal             The value of the given property.

    \return OK on successful execution.
    \return other STATUS values if an error occured.

    This api should be called by clients after calling the api EITDB_StartRetriveResultForEvent for that particular
    event_ref.
*/

STATUS EITDB_GetPropBool (
                            _in_ const EITDB_SESSION_HANDLE session_handle,
                            _in_ ULONG instance,                            
                            _in_ DVB_EVENT_REF event_ref,
                            _in_ EITDB_EVENT_PROPERTY prop_id,
                            _out_ BOOLEAN *pVal);

void EITDB_Init(void);

ULONG GetNumberOfEITDBServicesAdded(EITDB_NUM_OF_SERVICES *serv_num_details);

void FillEITDBServiceListParams(EITDB_PARAMBAG *svc_list_parambag,EITDB_NUM_OF_SERVICES *serv_num_details);

void InitEITDBSvcList(ULONG num_of_services);

void AddToEITDBSvcList(SERVICE_REF *serv_ref);

SERVICE_REF *GetEITDBServiceRef(ULONG service_idx,EITDB_NUM_OF_SERVICES *num_serv_breakup);

void EITDB_ConvertMJDtoYMD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day);

void EITDB_ConvertSecsToHMS(ULONG mutc,UBYTE *hour,UBYTE *min,UBYTE *sec);

void EITDB_CalculateNDSTimeDiff(NDS_TIME *time1,NDS_TIME *time2,LONG *sec_diff);

void EITDB_FreeSessionTags(EITDB_SESSION_DATA *session_data);

#define EITDB_FUNC_ENTRY()         EITDB_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Entry"))
#define EITDB_FUNC_EXIT(status)    EITDB_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,__FUNCTION__,"Exit Status: %X",status))

/*! @} */

#ifdef __cplusplus
}
#endif

#endif //_EITDBIF_H

