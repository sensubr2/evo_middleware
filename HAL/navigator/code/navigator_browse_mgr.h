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
 *  File Name           : navibrowsemgr.h
 *  Author              : Raghavendra Vemappa
 *  Originated          :
 *
 *  Description         : Navigator Browse sessions management file.
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

#ifndef NAV_BROWSEMGR_H_INCLUDED
#define NAV_BROWSEMGR_H_INCLUDED

#include "systemutil_xml.h"

/**************************************************
  Initialization methods
 *************************************************/

NAV_API_STATUS NAV_BROWSEMGR_Init( void );
NAV_API_STATUS NAV_BROWSEMGR_UnInit( void );


/*! @brief Handle to discovery manager session of the Navigator */
typedef NAV_ULONG NAV_BROWSEMGR_SESSION_INSTANCE;

#define BROWSE_PARAM_COUNT ( 6 )

#define NAV_PLAYLIST_NUM_OF_PARAMS_TO_BE_PARSED  (1)

#define NAV_MAX_PLAYLIST_REQUESTS      (NAV_PLAYLIST_NUM_OF_PARAMS_TO_BE_PARSED * 2)

#define NAV_PLAYLIST_TOTAL_PARAM_REQUEST     (1)

#define NAV_PLAYLIST_INDEX_PARAM_REQUEST     (2)

#define NAV_DEVICE_ID_DELIMETER "##"

/*! @brief Following macros define parameters used during request formation */
#define NAV_BROWSE_FLAG_STR             "BrowseFlag"

#define NAV_BROWSE_METADATA_STR         "BrowseMetadata"

#define NAV_BROWSE_DIRECT_CHILDREN_STR  "BrowseDirectChildren"

/*CQ1477913 : RootContainerBrowse*/
#define NAV_BROWSE_DEFAULT_BROWSE_FLAG   NAV_BROWSE_METADATA_STR
#define NAV_BROWSE_START_INDEX_VAL      "0"

#define NAV_ACTION_NAME_STR_LEN         (50)


typedef enum
{
    NAV_BRWSR_STATE_IDLE,           /* Default / Initial State of Browser component */
    NAV_BRWSR_STATE_SESSION_CREATED,/* Successfully created the Browser session */
    NAV_BRWSR_STATE_OPR_IN_PROGRESS,/* Browse action request is sent successfully */
    NAV_BRWSR_STATE_RCVD_RSEP,      /* Received Action Response for earlier browse request */
    NAV_BRWSR_STATE_PARSING_RESP,   /* Started parsing Action Response */
    NAV_BRWSR_STATE_UPDATED_SUCCESS_RESP,   /* Updated SUCCESS notification to application */
    NAV_BRWSR_STATE_UPDATED_FAILURE_RESP,   /* Updated FAILURE notification to application */
    NAV_BRWSR_STATE_MAX            /* Max Enum condition */
}NAV_BROWSER_STATES;

typedef enum
{
    NAV_UNSUPPORTED_MIME_TYPE,
    NAV_SUPPORTED_MIME_TYPE
}MIME_TYPES_SUPPORTENESS_CHECK;

typedef struct obj_handler
{
    NAV_OBJECT_TYPE obj_type;
    DLNA_RESULT (* handler)(SYSTEMUTIL_XML_Node_t ixmlNode, NAV_GENERIC_OBJECT * object);
}OBJECT_HANDLER;

typedef struct obj_string
{
    NAV_OBJECT_TYPE obj_type;
    NAV_UBYTE obj_string_value[128];
}OBJECT_STRING;

/* Browse Action parameters */
typedef struct browse_params
{
    NAV_UBYTE     *param_name[BROWSE_PARAM_COUNT];
    NAV_UBYTE     *param_value[BROWSE_PARAM_COUNT];
}BROWSE_PARAMS;

typedef struct browse_resp_raw
{
    SYSTEMUTIL_XML_Document_t browse_action_response;  /* Declared in IXML header files */
    /* Client Payload Specific parameters */
    NAV_ULONG             number_returned;
    NAV_ULONG             total_count;
}BROWSE_RESP_RAW;

typedef struct _nav_browse_client_callbacks
{
    NAV_BrowseCallBackFn                       browse_callback;
    NAV_GetSessionPropertiesCallBackFn         getsessionproperties_callback;
}NAV_BROWSE_CLIENT_CALLBACKS;

typedef struct _nav_browse_session
{
    NAV_BROWSER_STATES            session_state;         /* Current state of session */
    NAV_ULONG                     browse_session_id;     /* Unique number given to application */
    NAV_BOOL                      in_use;                /* status of the session */
    PARAMBAG_PARAMETER_BAG        session_parameters;    /* Search criteria, control url, type_of_device for this session */
    NAV_UPNP_INSTANCE             upnp_instance;        /* upnp instance */
    BROWSE_RESP_RAW               last_browse_response; /* internal to Navigator, not given to application at any time */
    NAV_BROWSE_CLIENT_CALLBACKS   client_callbacks;
}NAV_BROWSE_SESSION;


/* Create Browse Session */
typedef struct _nav_browsemgr_create_param
{
    NAV_OPERATION_HANDLE       session_handle;
    PARAMBAG_PARAMETER_BAG     parameter_bag;
    NAV_BrowseCallBackFn       browse_callback;
}NAV_BROWSEMGR_CREATE_PARAM;

/* Navigator internal payload for create session response*/
typedef struct  _nav_browse_create_session_resp
{
    NAV_BROWSEMGR_SESSION_INSTANCE    sess_hdl;
    NAV_API_STATUS                    return_status;
}NAV_BROWSEMGR_CREATE_SESSION_RESP;

/* Navigator internal payload for create session response*/
typedef struct  _nav_browse_destroy_session_resp
{
    NAV_API_STATUS                    return_status;
}NAV_BROWSEMGR_DESTROY_SESSION_RESP;


/* Navigator internal payload browse request */
typedef struct _nav_browsemgr_browse_param
{
    NAV_ULONG                        uniqueid_index;
    NAV_BROWSER_STATES               session_state;
    NAV_OPERATION_HANDLE             session_handle;
    NAV_BOOL                         in_use;
    PARAMBAG_PARAMETER_BAG           parameter_bag;
    NAV_BROWSE_REQUEST              *browse_request;
    NAV_BrowseCallBackFn             browse_callback;
    NAV_USER_COOKIE                  user_ctx;
    NAV_ACTION_RESULT_FORMAT         result_type; /*ULive01723356*/
}NAV_BROWSEMGR_BROWSE_PARAM;

/*ULive01302845*/
typedef struct _pl_navigator_destroy_browse
{
    NAV_ULONG browse_handle;
}PL_NAVIGATOR_DESTROY_BROWSE;

typedef struct _pl_navigator_destroy_browse_response
{
   NAV_ULONG return_status;
}PL_NAVIGATOR_DESTROY_BROWSE_RESPONSE;

/* Navigator internal payload for destory browse session */
typedef struct  _nav_browse_destroy_param
{
    NAV_OPERATION_HANDLE    browse_handle;
}NAV_BROWSE_DESTROY_PARAM;


typedef struct _nav_browsmgr_getsessionproperties_param
{
    NAV_OPERATION_HANDLE                        session_handle;
    NAV_SESSION_PROPERTY                       *properties;
    NAV_USHORT                                  num_properties_requested;
    NAV_GetSessionPropertiesCallBackFn          getsessionprop_callback;
    NAV_USER_COOKIE                             user_ctx;
}NAV_BROWSEMGR_GETSESSIONPROPERTIES_PARAM;


/* Navigator internal payload for UPnP call back handler functions*/
typedef struct  _nav_browse_upnp_callback_param
{
    NAV_UINT32 event_type; /*Mapped to Upnp_EventType*/
    void *cookie;
    void *event;
}NAV_BROWSE_UPNP_CALLBACK_PARAM;

/* Navigator internal payload playlist request */
typedef struct _nav_browsemgr_playlist_param
{
    NAV_UBYTE                                  index;
    NAV_OPERATION_HANDLE                       session_handle;
    NAV_BOOL                                   in_use;
    NAV_GetSessionPropertiesCallBackFn         getsessionprop_callback;
    NAV_UBYTE                                  int_request_number;
    NAV_SESSION_PROPERTY                      *properties;
    NAV_USER_COOKIE                            user_ctx;
}NAV_BROWSEMGR_PLAYLIST_PARAM;

/* Navigator internal payload for Get session properties*/
typedef struct _nav_browse_getsessionproperties_param
{
    NAV_OPERATION_HANDLE                       session_handle;
    NAV_SESSION_PROPERTY                      *properties;
    NAV_GetSessionPropertiesCallBackFn         getsessionprop_callback;
    NAV_USER_COOKIE                            user_ctx;
}NAV_BROWSE_GETSESSIONPROPERTIES_PL;


typedef struct playlist_criteria_param
{
	NAV_UBYTE request_number;
	NAV_UBYTE * criteria_str;
	NAV_PARAM_SORT_ORDER sort_order;
	NAV_PLYALIST_PARAMETERS * playlist_params;
}NAV_PARAM_PLAYLIST_CRITERIA;

typedef struct action_req_params
{
    NAV_UBYTE *              object_id;
    NAV_BROWSE_REQUEST_TYPE  req_type;         /*Browse*/
    NAV_REQD_FILTERS         filter_object;
    NAV_USHORT               starting_index;
    NAV_USHORT               requested_count;
    NAV_PARAM_SORT_CRITERIA  sort_criteria;
	NAV_PARAM_PLAYLIST_CRITERIA search_criteria;  /*Playlist*/
}NAV_ACTION_REQ_PARAMS;


typedef enum action_req_param_index
{
    PARAM_INDEX_NONE 			= -1,
    PARAM_INDEX_OBJECT_ID 		=  0,
    PARAM_INDEX_BROWSE_FLAG 	=  1,  /*BROWSE*/
    PARAM_INDEX_SEARCH_CRITERIA =  1,  /*PLAYLIST*/
    PARAM_INDEX_FILTER,
    PARAM_INDEX_STARTING_ID,
    PARAM_INDEX_REQESTED_COUNT,
    PARAM_INDEX_SORT_CRITERIA,
    PARAM_INDEX_MAX 			= BROWSE_PARAM_COUNT
}ACTION_REQ_PARAM_INDEX_E;

/*RC: Use common convention 'pdevice_info' as 'p_device_info'*/
typedef struct browse_handle_info
{
    NAV_PARTIAL_DEVICE_INFO *pdevice_info;
    NAV_UBYTE * paccept_lang;
    NAV_BROWSEMGR_BROWSE_PARAM * psub_session_instance;
    SYSTEMUTIL_XML_Document_t xml_action_request;
    NAV_BYTE action_name[NAV_ACTION_NAME_STR_LEN];
    NAV_INT32 action_status;
}NAV_BROWSE_ACTION_HANDLER;


typedef struct playlist_handle_info
{
    NAV_BROWSEMGR_PLAYLIST_PARAM * p_playlist_info;
    NAV_BROWSE_SESSION * p_session_info;
    NAV_BROWSE_GETSESSIONPROPERTIES_PL *p_session_property;
    NAV_USHORT request_count;
}NAV_PLAYLIST_ACTION_HANDLER;

/***************************FUNCTION Declarations**************************/

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_CreateSession
 *
 ******************************************************************************/
/*!
 *  \brief This is the function used to create the browse session
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG - ParamBag ID
 *  \param[in]: NAV_BrowseCallBackFn - Function pointer to Application's browser
 *                                     call back response function.
 *  \param[out]: NAV_OPERATION_HANDLE * - Pointer to hold new browser session's
 *                                     handle
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully created new browser session
 *            NAV_STATUS_NOT_OK - Failed to create new browser session
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_CreateSession
( NAV_IN_OUT NAV_OPERATION_HANDLE *browse_session_handle,
  NAV_IN     PARAMBAG_PARAMETER_BAG param_bag,
  NAV_IN     NAV_BrowseCallBackFn browse_CallBackFn);


/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_DestroySession
 *
 ******************************************************************************/
/*!
 *
 *  \brief This is the function used to destroy/reset the browse session
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Browser session handle
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully destroyed/reset browser session
 *            NAV_STATUS_NOT_OK - Failed to delete browser session
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_DestroySession(NAV_IN NAV_OPERATION_HANDLE browse_session_handle);

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_Browse
 *
 ******************************************************************************/
/*!
 *  \brief This is the function used to initate browse operatoin.
 *
 *  \param[in]  browse_session_handle   - browse session handle
 *              param_bag - parameter bag containing parameters for browse
 *              browse_request - browse request to sent
 *              user_ctx - request/response mappaer
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_ASYNC - Successfully initiated Browse operation request
 *                 NAV_STATUS_NOT_OK - Failed to initiate Browse operation request
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_Browse
( NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
  NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
  NAV_IN  NAV_BROWSE_REQUEST *app_browse_request,
  NAV_IN  NAV_USER_COOKIE user_ctx);



/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_GetFreeSubSession
 *
 *******************************************************************************/
/*!
 *  \brief    : This function gets the free simulataneous browse session.
 *              Browser Sub-Session is required to map the response with the request
 *              params for the case of session based browse. For stream object
 *              implementation, this is required to merge to thje existing code.
 *
 *  \param[in]: NAV_BROWSEMGR_BROWSE_PARAM * - Browse params with input values like
 *              client cb funciton, client cookie informaation.
 *
 *  \return   : NAV_BROWSEMGR_BROWSE_PARAM * - actual pointer to the simultaneous browse
 *             session. This is not currently protected which is wrong.
 *******************************************************************************/
/*CQ1477913 : RootContainerBrowse*/
NAV_BROWSEMGR_BROWSE_PARAM * NAV_BROWSEMGR_GetFreeSubSession(
                                                    NAV_IN NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                    NAV_IN NAV_UBYTE browse_handling_type,
                                                    NAV_IN NAV_UBYTE server_type);

/*******************************************************************************
 *
 *  Function Name : NAV_BROSEMGR_RemoveSimlSubBrwsrSesssion
 *
 *******************************************************************************/
/*!
 *  \brief    : This function resets/destroys the browser sub-session using the
 *              given session handle.
 *              Browser Sub-Session: Application can have 3 simultaneous browse
 *              operation sessions in-progress with a single browse session handle.
 *
 *  \param[in]: NAV_BROWSEMGR_BROWSE_PARAM * - Browser sub-session handle
 *
 *  \return   : none
 *
 *******************************************************************************/
void NAV_BROSEMGR_RemoveSimlSubBrwsrSesssion(NAV_OPERATION_HANDLE session_handle);


/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_SetSessionState
 *
 *******************************************************************************/
/*!
 *  \brief    : This function updates the current browse session state into global
 *              browser list to specified.
 *
 *  \param[in]: NAV_ULONG - browser session handle
 *  \param[in]: NAV_BROWSER_STATES - new browser session state
 *
 *  \return   : None
 *******************************************************************************/
void NAV_BROWSEMGR_SetSessionState( NAV_ULONG session_handle,
                                    NAV_BROWSER_STATES session_state );


/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_DecodeSessionHdl
 *
 ******************************************************************************/
/*!
 *  \brief This function decodes the session handle passed and returns the
 *            address of the session slot alloted.
 *
 *  \param[in]: NAV_UBYTE - cookie index of browse operation array
 *  \param[in]: NAV_BROWSEMGR_BROWSE_PARAM ** - double pointer to store session info
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_NOT_OK - If the session is invalid.
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_DecodeSessionHdl(NAV_ULONG session_index,
        NAV_BROWSEMGR_BROWSE_PARAM **sess_hdl);


/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_DecodePlaylistHdl
 *
 ******************************************************************************/
/*!
 *     \brief This function decodes the playlist handle passed and returns the
 *            address of the playlist array slot alloted.
 *
 *  \param[in]: NAV_UBYTE - cookie index of browse operation array
 *  \param[in]: NAV_BROWSEMGR_BROWSE_PARAM ** - double pointer to store playlist info
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_NOT_OK - If the session is invalid.
 ******************************************************************************/

NAV_API_STATUS NAV_BROWSEMGR_DecodePlaylistHdl(NAV_UBYTE session_index,
                                            NAV_BROWSEMGR_PLAYLIST_PARAM **sess_hdl);

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_GenericPlaylisthandler
 *
 ******************************************************************************/
/*!
 *  \brief This function handles playlist requests sent by application
 *
 *  \param[in]: type - cookie index of browse operation array
 *  \param[in]: pParam - double pointer to store session info
 *  \param[in]: ret_handle - for synchronous response
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_NOT_OK - If the session is invalid.
 ******************************************************************************/

NAV_API_STATUS NAV_BROWSEMGR_GenericPlaylisthandler(NAV_INT_PAYLOAD_TYPE type,
                                                void *pParam, void *ret_handle);
/******************************************************************************
*
*  Function Name : NAV_BROWSEMGR_GetSessionProperties
*
******************************************************************************/
/*!
*     \brief This is the function used to get the properties of a given session.
*
*     \param[in] browse_handle - Handle to the session.
*     \param[in_out] properties -  properties whose values to be queried
*     \param[in] num_properties_requested - number of properties requested
*     \param[in] GetParmeter_Callback - callback which will be called after GetSessionProperties
*     \param[in] user_ctx  - This is used to map request/response identification
*
*      \return  Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*                           1. NAV_STATUS_ASYNC - If succesful and result will be returned asynchronously
*                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
*                               Navigator are not destroyed
*                           3. NAV_STATUS_NOT_OK - If Success
******************************************************************************/

NAV_API_STATUS NAV_BROWSEMGR_GetSessionProperties
                              (NAV_IN         NAV_OPERATION_HANDLE  browse_handle,
                               NAV_IN_OUT  NAV_SESSION_PROPERTY *properties,
                               NAV_IN          NAV_USHORT num_properties_requesed,
                               NAV_IN          NAV_GetSessionPropertiesCallBackFn GetParmeter_Callback,
                               NAV_IN          NAV_USER_COOKIE user_ctx);


/******************************************************************************
*
*  Function Name : NAV_BROWSEMGR_GetPlaylistHandler
*
******************************************************************************/
/*!
*  \brief    : This is the Navigator function which handles playlist params
*              request sent by application.
*
*  \param[in]: get_prop_param    - get_session_properties payload
*              request_count     - type of request sent
*
*  \return   : NAV_API_STATUS
*                 NAV_STATUS_OK - Successfully sent playlist requests
*                 NAV_STATUS_NOT_OK - Failed to send playlist requests
******************************************************************************/

NAV_API_STATUS NAV_BROWSEMGR_GetPlaylistHandler( NAV_BROWSE_GETSESSIONPROPERTIES_PL *get_prop_param,
                                                  NAV_USHORT request_count );

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_RemoveSimlPlaylistSession
 *
 *******************************************************************************/
/*!
 *  \brief    : This function resets/destroys the playlist sub-session using the
 *              given session handle.
 *              playlist sub-session: Application sends only 1 request but
 *              Navigator sends two requests to UPnP, to maitain this we need
 *              map request with responses, this will be done by
 *              g_simultaneous_playlist array
 *
 *  \param[in]: icount - Index of the g_simultaneous_playlist array
 *
 *  \return   : none
 *
 *******************************************************************************/

void NAV_BROWSEMGR_RemoveSimlPlaylistSession(NAV_UBYTE icount);

NAV_BROWSE_SESSION * NAV_BROWSEMGR_GetSessionInfo(NAV_ULONG session_handle);

NAV_API_STATUS NAV_BROWSEMGR_Prepareplaylistpld(NAV_OPERATION_HANDLE sess_hdl,
                                                NAV_SESSION_PROPERTY *properties,
                                                NAV_GetSessionPropertiesCallBackFn GetPropCB,
                                                NAV_USER_COOKIE user_ctx,
                                                NAV_BROWSE_GETSESSIONPROPERTIES_PL **payload);

NAV_API_STATUS NAV_BROWSEMGR_CreateBrowseRequest(NAV_BROWSEMGR_BROWSE_PARAM *browse_parameters,
                                                 BROWSE_PARAMS  *browse_params );

NAV_API_STATUS NAV_BROWSEMGR_CreateSearchRequest(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                 BROWSE_PARAMS * dst_params,
                                                 NAV_PLYALIST_PARAMETERS *playlist_params,
                                                 NAV_UBYTE request_number);

void NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(NAV_ULONG uniqueid_index);

void NAV_BROWSEMGR_DestroyMemoryOfDstParams(BROWSE_PARAMS * dst_params);

NAV_API_STATUS NAV_BROWSEMGR_DestroyBrowse(NAV_OPERATION_HANDLE session_handle,
                                                                                                             NAV_USER_COOKIE user_cookie);

void NAV_BROWSEMGR_ResetSimulSubSessionParams(NAV_BROWSEMGR_BROWSE_PARAM *psub_session);

void NAV_BROWSEMGR_UpdActiveSessionState(NAV_ULONG session_handle, NAV_BROWSER_STATES session_state);

#endif
