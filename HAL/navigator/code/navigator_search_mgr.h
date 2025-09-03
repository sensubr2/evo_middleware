/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : NAVIGATOR
 *  Task/Module Name    :
 *  File Name           : navisearchmgr.h
 *  Author              : Raghavendra Vemappa
 *  Originated          :
 *
 *  Description         : Navigator Search sessions management file.
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

#ifndef NAV_SEARCHMGR_H_INCLUDED
#define NAV_SEARCHMGR_H_INCLUDED

#include "systemutil_xml.h"

/**************************************************
  Initialization methods
 *************************************************/

NAV_API_STATUS NAV_SEARCHMGR_Init( void );
NAV_API_STATUS NAV_SEARCHMGR_UnInit( void );


/*! @brief Handle to discovery manager session of the Navigator */
typedef NAV_ULONG NAV_SEARCHMGR_SESSION_INSTANCE;

#define SEARCH_PARAM_COUNT                      (6)

#define MAX_LEN_OF_SEARCH_BY_STR                (64)

#define MAX_LEN_OF_SORT_BY_STR                  (64)

#define MAX_LEN_OF_SORT_ORDER_STR               (20)

#define MAX_LEN_OF_OPERATOR_STR                 (20)

#define MAX_LEN_OF_LOG_OPERATOR_STR             (10)

#define NAV_MAX_SEARCH_PARAM_NAME               (30)

#define MAX_LEN_OF_LANGUAGE_STR                 (10)

#define NAV_MAX_SEARCH_SUB_STR_LEN              (128)

#define NAV_MAX_USHORT_TO_STR_LEN               (5)



typedef enum
{
    NAV_SEARCH_STATE_IDLE,           /* Default / Initial State of Searchr component */
    NAV_SEARCH_STATE_SESSION_CREATED,/* Successfully created the Searchr session */
    NAV_SEARCH_STATE_OPR_IN_PROGRESS,/* Search action request is sent successfully */
    NAV_SEARCH_STATE_RCVD_RSEP,      /* Received Action Response for earlier search request */
    NAV_SEARCH_STATE_PARSING_RESP,   /* Started parsing Action Response */
    NAV_SEARCH_STATE_UPDATED_SUCCESS_RESP,   /* Updated SUCCESS notification to application */
    NAV_SEARCH_STATE_UPDATED_FAILURE_RESP,   /* Updated FAILURE notification to application */
    NAV_SEARCH_STATE_MAX            /* Max Enum condition */
}NAV_SEARCH_STATES;

/* Search Action parameters */
typedef struct search_params
{
    NAV_UBYTE      param_name [SEARCH_PARAM_COUNT][NAV_MAX_SEARCH_PARAM_NAME];
    NAV_UBYTE     *param_value[SEARCH_PARAM_COUNT];
}SEARCH_PARAMS;

typedef struct search_resp_raw
{
    SYSTEMUTIL_XML_Document_t search_action_response;  /* Declared in IXML header files */
    /* Client Payload Specific parameters */
    NAV_ULONG             number_returned;
    NAV_ULONG             total_count;
    NAV_ULONG             update_id;
}SEARCH_RESP_RAW;

typedef struct _nav_search_client_callbacks
{
    NAV_SearchCallBackFn                       search_callback;
    NAV_GetSessionPropertiesCallBackFn         getsessionproperties_callback;
}NAV_SEARCH_CLIENT_CALLBACKS;

typedef struct _nav_search_session
{
    NAV_SEARCH_STATES             session_state;         /* Current state of session */
    NAV_ULONG                     search_session_id;     /* Unique number given to application */
    NAV_BOOL                      in_use;                /* status of the session */
    PARAMBAG_PARAMETER_BAG        session_parameters;    /* Search criteria, control url, type_of_device for this session */
    NAV_UPNP_INSTANCE             upnp_instance;        /* upnp instance */
    SEARCH_RESP_RAW               last_search_response; /* internal to Navigator, not given to application at any time */
    NAV_SEARCH_CLIENT_CALLBACKS   client_callbacks;
}NAV_SEARCH_SESSION;


/* Create Search Session */
typedef struct _nav_searchmgr_create_param
{
    NAV_OPERATION_HANDLE       session_handle;
    PARAMBAG_PARAMETER_BAG     parameter_bag;
    NAV_SearchCallBackFn       search_callback;
}NAV_SEARCHMGR_CREATE_PARAM;

/* Navigator internal payload for create session response*/
typedef struct  _nav_search_create_session_resp
{
    NAV_SEARCHMGR_SESSION_INSTANCE    sess_hdl;
    NAV_API_STATUS                    return_status;
}NAV_SEARCHMGR_CREATE_SESSION_RESP;

/* Navigator internal payload for create session response*/
typedef struct  _nav_search_destroy_session_resp
{
    NAV_API_STATUS                    return_status;
}NAV_SEARCHMGR_DESTROY_SESSION_RESP;

/* Navigator internal payload search request */
typedef struct _nav_searchmgr_search_param
{
    NAV_UBYTE                        index;
    NAV_SEARCH_STATES                session_state;
    NAV_OPERATION_HANDLE             session_handle;
    NAV_BOOL                         in_use;
    PARAMBAG_PARAMETER_BAG           parameter_bag;
    NAV_SEARCH_REQUEST               *search_request;
    NAV_SearchCallBackFn             search_callback;
    NAV_USER_COOKIE                  user_ctx;
    NAV_ACTION_RESULT_FORMAT         result_type; /*ULive01723356*/
}NAV_SEARCHMGR_SEARCH_PARAM;

/* Navigator internal payload for destory search session */
typedef struct  _nav_search_destroy_param
{
    NAV_OPERATION_HANDLE    search_handle;
}NAV_SEARCH_DESTROY_PARAM;



/* Navigator internal payload for UPnP call back handler functions*/
typedef struct  _nav_search_upnp_callback_param
{
    NAV_UINT32 event_type; /*Mapped to Upnp_EventType*/
    void *cookie;
    void *event;
}NAV_SEARCH_UPNP_CALLBACK_PARAM;

/* Navigator internal payload playlist request */
typedef struct _nav_searchmgr_playlist_param
{
    NAV_UBYTE                                  index;
    NAV_OPERATION_HANDLE                       session_handle;
    NAV_BOOL                                   in_use;
    NAV_GetSessionPropertiesCallBackFn         getsessionprop_callback;
    NAV_UBYTE                                  int_request_number;
    NAV_SESSION_PROPERTY                      *properties;
    NAV_USER_COOKIE                            user_ctx;
}NAV_SEARCHMGR_PLAYLIST_PARAM;

/* Navigator internal payload for Get session properties*/
typedef struct _nav_search_getsessionproperties_param
{
    NAV_OPERATION_HANDLE                       session_handle;
    NAV_SESSION_PROPERTY                      *properties;
    NAV_GetSessionPropertiesCallBackFn         getsessionprop_callback;
    NAV_USER_COOKIE                            user_ctx;
}NAV_SEARCH_GETSESSIONPROPERTIES_PL;

typedef struct sort_by_string
{
    NAV_PARAM_SORT_TYPE sort_by;
    NAV_UBYTE           sort_by_string_value[MAX_LEN_OF_SORT_BY_STR];
}SORT_BY_STRING;

typedef struct sort_order_string
{
    NAV_PARAM_SORT_ORDER sort_order;
    NAV_UBYTE            sort_order_string_value[MAX_LEN_OF_SORT_ORDER_STR];
}SORT_ORDER_STRING;

typedef struct search_by_string
{
    NAV_PARAM_SEARCH_CRITERIA search_by;
    NAV_UBYTE                 search_by_string_value[MAX_LEN_OF_SEARCH_BY_STR];
}SEARCH_BY_STRING;

typedef struct operator_string
{
    NAV_OPERATOR    opeartor;
    NAV_UBYTE       operator_string_value[MAX_LEN_OF_OPERATOR_STR];
}OPERATOR_STRING;

typedef struct logical_operator_string
{
    NAV_LOGICAL_OPERATOR    logical_opeartor;
    NAV_UBYTE               logical_op_string_value[MAX_LEN_OF_LOG_OPERATOR_STR];
}LOGICAL_OPERATOR_STRING;


typedef struct language_string
{
    NAV_LANGUAGE    language;
    NAV_UBYTE       language_string_value[MAX_LEN_OF_LANGUAGE_STR];
}LANGUAGE_STRING;


typedef struct search_criteria_params
{
    NAV_UBYTE *                 p_search_criteria;
    NAV_SEARCH_SEARCH_CRITERIA  pbag_search_criteria;
    NAV_SEARCH_REQD_ASSET_TYPE  pbag_asset_type;

    NAV_UBYTE *                 p_sort_criteria;
    NAV_SEARCH_SORT_CRITERIA    pbag_sort_criteria;

    NAV_UBYTE *                 p_filter_criteria;
    NAV_SEARCH_REQD_FILTERS     pbag_filter_criteria;

    NAV_SEARCHMGR_SEARCH_PARAM *p_search_param;
    NAV_SEARCH_CONFIGURATION    pbag_search_config;
}NAV_SEARCH_CRITERIA_PARAM_HDLR;

/***************************FUNCTION Declarations**************************/

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_CreateSession
 *
 ******************************************************************************/
/*!
 *  \brief This is the function used to create the search session
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG - ParamBag ID
 *  \param[in]: NAV_SearchCallBackFn - Function pointer to Application's searchr
 *                                     call back response function.
 *  \param[out]: NAV_OPERATION_HANDLE * - Pointer to hold new searchr session's
 *                                     handle
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully created new searchr session
 *            NAV_STATUS_NOT_OK - Failed to create new searchr session
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_CreateSession
( NAV_IN_OUT NAV_OPERATION_HANDLE *search_session_handle,
  NAV_IN     PARAMBAG_PARAMETER_BAG param_bag,
  NAV_IN     NAV_SearchCallBackFn search_CallBackFn);


/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_DestroySession
 *
 ******************************************************************************/
/*!
 *
 *  \brief This is the function used to destroy/reset the search session
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Searchr session handle
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully destroyed/reset searchr session
 *            NAV_STATUS_NOT_OK - Failed to delete searchr session
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_DestroySession(NAV_IN NAV_OPERATION_HANDLE search_session_handle);

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_Search
 *
 ******************************************************************************/
/*!
 *  \brief This is the function used to initate search operatoin.
 *
 *  \param[in]  search_session_handle   - search session handle
 *              param_bag - parameter bag containing parameters for search
 *              search_request - search request to sent
 *              user_ctx - request/response mappaer
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_ASYNC - Successfully initiated Search operation request
 *                 NAV_STATUS_NOT_OK - Failed to initiate Search operation request
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_Search
( NAV_IN  NAV_OPERATION_HANDLE search_session_handle,
  NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
  NAV_IN  NAV_SEARCH_REQUEST *app_search_request,
  NAV_IN  NAV_USER_COOKIE user_ctx);


/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_RemoveSimlSubSearchSesssion
 *
 *******************************************************************************/
/*!
 *  \brief    : This function resets/destroys the searchr sub-session using the
 *              given session handle.
 *              Searchr Sub-Session: Application can have 3 simultaneous search
 *              operation sessions in-progress with a single search session handle.
 *
 *  \param[in]: NAV_SEARCHMGR_SEARCH_PARAM * - Searchr sub-session handle
 *
 *  \return   : none
 *
 *******************************************************************************/

void NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(NAV_UBYTE l_index);


/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_SetSessionState
 *
 *******************************************************************************/
/*!
 *  \brief    : This function updates the current search session state into global
 *              searchr list to specified.
 *
 *  \param[in]: ULONG - searchr session handle
 *  \param[in]: NAV_SEARCH_STATES - new searchr session state
 *
 *  \return   : NAV_API_STATUS
 *                     NAV_STATUS_NOT_OK - Failed to update searchr session state
 *                     NAV_STATUS_NOT_OK - Successfully updated the session state
 *******************************************************************************/
void NAV_SEARCHMGR_SetSessionState (ULONG session_handle, NAV_SEARCH_STATES session_state);

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_DecodeSessionHdl
 *
 ******************************************************************************/
/*!
 *  \brief This function decodes the session handle passed and returns the
 *            address of the session slot alloted.
 *
 *  \param[in]: NAV_UBYTE - cookie index of search operation array
 *  \param[in]: NAV_SEARCHMGR_SEARCH_PARAM ** - double pointer to store session info
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_NOT_OK - If the session is invalid.
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_DecodeSessionHdl(NAV_ULONG s_index,
        NAV_SEARCHMGR_SEARCH_PARAM **sess_hdl);



NAV_API_STATUS NAV_SEARCHMGR_GetSearchCapabilities (  NAV_OPERATION_HANDLE search_session_handle,
                                                   NAV_UBYTE *cds_ctrl_url,
                                                   NAV_UBYTE *search_capabilities);

NAV_API_STATUS NAV_SEARCHMGR_GetSortCapabilities ( NAV_OPERATION_HANDLE search_session_handle,
                                               NAV_UBYTE *cds_ctrl_url,
                                               NAV_UBYTE *search_capabilities);

NAV_API_STATUS NAV_SEARCHMGR_CreateSearchRequest(
                                     NAV_SEARCHMGR_SEARCH_PARAM *search_parameters,
                                     SYSTEMUTIL_XML_Document_t *ActionDoc,
                                     NAV_UBYTE *ActionName);

NAV_API_STATUS NAV_SEARCHMGR_PrepareSearchCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr);

void NAV_SEARCHMGR_DestroyClonedRequest(NAV_SEARCH_REQUEST *p_search_request);

NAV_API_STATUS NAV_SEARCHMGR_DestroySearch(NAV_OPERATION_HANDLE session_handle,
                                                                                    NAV_USER_COOKIE user_cookie);

#endif
