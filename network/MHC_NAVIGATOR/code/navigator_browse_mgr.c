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
 *  Project Name        : MH CORE
 *  Task/Module Name    : Navigator
 *  File Name           : navigator_browse_mgr.c
 *  Author              : T. Keerthi Kumar
 *  Originated          :
 *  Description         : This contains the Browse manager implementations of
 *                      : the Navigator module.
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726 */
#include <stdio.h>
#include <string.h>


#include "systemutil_ctx.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_browse_mgr.h"
#include "navigator_upnp.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "navigator_search_mgr.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/*************************** GLOBAL Parameters ********************************/
typedef enum _operation_type
{
    NAV_OPR_TYPE_INVALID = -1,
    NAV_OPR_TYPE_BROWSE,
    NAV_OPR_TYPE_SEARCH
}NAV_ACTION_OPERATION_TYPE_E;

/* Navigator Messages Event Queue */
extern OS_EVENT *NAV_EV_QUEUE;

extern OS_EVENT *browse_sync_sem; /*browse semaphore */

/* Global list of Browse Session Instances */
static NAV_BROWSE_SESSION l_browse_session[NAV_MAX_BROWSE_SESSIONS];

/* Global list of Browser Browse Opertaion session instances */
/* Ref: Currently, Application can have NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS
 * simultaneous browse operations in-progress with just one browse session. */
static NAV_BROWSEMGR_BROWSE_PARAM g_simultaneous_browse[NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS];

/* Global list of Browser playlist params Opertaion session instances */
/* Ref: Currently, Application can have NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS
 * simultaneous browse operations in-progress. */
static NAV_BROWSEMGR_PLAYLIST_PARAM g_simultaneous_playlist[NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS];

/************************ Internal FunctionPointer Prototypes ************************/
typedef NAV_API_STATUS (* cloneBrowseRequestFP)(NAV_BROWSE_REQUEST *src_request,
                                                NAV_BROWSE_REQUEST *dst_request);

typedef NAV_API_STATUS (* getBrowseHandlerInfoFP)(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                  NAV_BROWSE_ACTION_HANDLER *phdlr_info);

typedef NAV_API_STATUS (* ActionRequestStringFP)(NAV_BROWSE_ACTION_HANDLER *phdlr_info);

typedef NAV_API_STATUS (* ActionRequestCreateFP)(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                 BROWSE_PARAMS  *pbrowse_info);

typedef NAV_API_STATUS (* BrowseHandlerFP)(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                           NAV_BROWSE_ACTION_HANDLER *phdlr_info);

/************************ Internal Function Prototypes ************************/
extern NAV_API_STATUS NAV_BROWSEMGR_PlaylistSendRequest(
                                                NAV_PLYALIST_PARAMETERS *playlist_params,
                                                NAV_BROWSEMGR_PLAYLIST_PARAM * simult_pl_index,
                                                PARAMBAG_PARAMETER_BAG parameter_bag,
                                                NAV_ULONG  upnp_client_handle);

extern NAV_API_STATUS NAV_BROWSEMGR_Getplaylistparams(NAV_OPERATION_HANDLE sess_hdl,
                                                NAV_SESSION_PROPERTY *properties,
                                                NAV_GetSessionPropertiesCallBackFn GetPropertiesCB,
                                                NAV_USER_COOKIE user_ctx);

static NAV_API_STATUS  NAV_BROWSEMGR_CreateSessionHandler(
                                                NAV_OPERATION_HANDLE *browse_session_handle,
                                                PARAMBAG_PARAMETER_BAG param_bag,
                                                NAV_BrowseCallBackFn browse_CallBackFn);

NAV_API_STATUS NAV_BROWSEMGR_Browsehandler( NAV_INT_PAYLOAD_TYPE type,
                                            void *pParam, void *ret_handle);

NAV_API_STATUS NAV_BROWSEMGR_DestroySessionHandler(NAV_INT_PAYLOAD_TYPE type,
                                            void *pParam, void *ret_handle);

NAV_API_STATUS NAV_BROWSEMGR_DestroyBrowseHandler(NAV_INT_PAYLOAD_TYPE type,
                                            void *pParam, void *ret_handle);

static NAV_API_STATUS NAV_BROWSEMGR_UpdateClientHandle(NAV_ULONG session_handle, NAV_ULONG client_handle);

static NAV_API_STATUS NAV_BROWSEMGR_CloneBrowseObjectID(
                                                NAV_BROWSE_REQUEST *src_request,
                                                NAV_BROWSE_REQUEST *dst_request);

static NAV_API_STATUS NAV_BROWSEMGR_CloneBrowsePropertyFilters(
                                                NAV_BROWSE_REQUEST *src_request,
                                                NAV_BROWSE_REQUEST *dst_request);

static NAV_API_STATUS NAV_BROWSEMGR_CloneBrowsePlaylistFilter(
                                                NAV_BROWSE_REQUEST *src_request,
                                                NAV_BROWSE_REQUEST *dst_request);

static NAV_API_STATUS NAV_BROWSEMGR_GetPartialDeviceInfo(
                                                NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                NAV_BROWSE_ACTION_HANDLER *phdlr_info);

static NAV_API_STATUS NAV_BROWSEMGR_GetAcceptLanguageInfo(
                                                NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                NAV_BROWSE_ACTION_HANDLER *phdlr_info);

static NAV_API_STATUS NAV_BROWSEMGR_GetFreeSessionHandler(
                                                NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                NAV_BROWSE_ACTION_HANDLER *phdlr_info);
static NAV_API_STATUS NAV_BROWSEMGR_FillBrowseParams(
                                                NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                BROWSE_PARAMS  *pbrowse_info);

static NAV_API_STATUS NAV_BROWSEMGR_FillSearchParams(
                                                NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                BROWSE_PARAMS  *pbrowse_info);

static NAV_API_STATUS NAV_BROWSEMGR_GetBrowseHandlerInfo(
                                                NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                NAV_BROWSE_ACTION_HANDLER *phdlr_info);

static NAV_API_STATUS NAV_BROWSEMGR_UpdateSessionInfo(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                      NAV_BROWSE_ACTION_HANDLER *phdlr_info);

static NAV_API_STATUS NAV_BROWSEMGR_IsActionHandlingAllowed(
                                                NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                NAV_BROWSE_ACTION_HANDLER * phdlr_info);

static NAV_API_STATUS NAV_BROWSEMGR_InvokeBrowseOperation(
                                                NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                NAV_BROWSE_ACTION_HANDLER * paction_hdlr_info);

static NAV_BROWSE_SESSION * NAV_BROWSEMGR_GetFreeSession(void);

static NAV_BOOL NAV_BROWSEMGR_IsBrowseRequest(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param);

NAV_API_STATUS NAV_BROWSEMGR_FillBrowseStrParams(NAV_BROWSE_ACTION_HANDLER *phdlr_info);

static NAV_API_STATUS NAV_BROWSEMGR_FillSearchStrParams(NAV_BROWSE_ACTION_HANDLER *phdlr_info);

static void NAV_BROWSEMGR_DestroyBrowseRequest(NAV_BROWSE_REQUEST * browse_request);

static void NAV_BROWSEMGR_SemLock(void);

static void NAV_BROWSEMGR_SemUnLock(void);

NAV_API_STATUS NAV_BROWSEMGR_FrameXMLRequest(NAV_BROWSE_ACTION_HANDLER *phdlr_info,
                                                    BROWSE_PARAMS  *pbrowse_info);

static NAV_API_STATUS NAV_BROWSEMGR_GetSimultBrowseHdl(NAV_OPERATION_HANDLE session_index,
        NAV_USER_COOKIE user_cookie, NAV_ULONG *s_index);

static void NAV_BROWSEMGR_DestroyParambagInstance(PARAMBAG_PARAMETER_BAG pbag);
/************************ Internal FunctionPointer Handlers ************************/

static ActionRequestCreateFP NAV_FP_ActionRequestCreateFiller[] =
                                                            {
                                                                NAV_BROWSEMGR_FillBrowseParams,
                                                                NAV_BROWSEMGR_FillSearchParams,
                                                                NULL
                                                            };


static ActionRequestStringFP NAV_FP_ActionRequestStringFiller[] =
                                                            {
                                                                NAV_BROWSEMGR_FillBrowseStrParams,
                                                                NAV_BROWSEMGR_FillSearchStrParams,
                                                                NULL
                                                            };

static getBrowseHandlerInfoFP NAV_FP_GetBrowseHdlrParamInfo[] =
                                                            {
                                                                NAV_BROWSEMGR_GetPartialDeviceInfo,
                                                                NAV_BROWSEMGR_GetAcceptLanguageInfo,
                                                                NAV_BROWSEMGR_GetFreeSessionHandler,
                                                                NULL
                                                            };

static cloneBrowseRequestFP NAV_FP_CloneBrowseRequestHdlr[] =
                                                            {
                                                                NAV_BROWSEMGR_CloneBrowseObjectID,
                                                                NAV_BROWSEMGR_CloneBrowsePropertyFilters,
                                                                NAV_BROWSEMGR_CloneBrowsePlaylistFilter,
                                                                NULL
                                                            };

static BrowseHandlerFP NAV_FP_BrowseHandlingOperation[] =
                                                            {
                                                                NAV_BROWSEMGR_GetBrowseHandlerInfo,
                                                                NAV_BROWSEMGR_UpdateSessionInfo,    /*CQ01461654*/
                                                                NAV_BROWSEMGR_IsActionHandlingAllowed,
                                                                NAV_BROWSEMGR_InvokeBrowseOperation,
                                                                NULL
                                                             };

/************************ Browse Function Definitions ************************/

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static void NAV_BROWSEMGR_DestroyBrowseRequest(NAV_BROWSE_REQUEST * browse_request)
{
    if(NULL != browse_request)
    {
        if(NULL != browse_request->object_id)
        {
            NAV_PORT_free(browse_request->object_id);
            browse_request->object_id = NULL;
        }

        if(NULL != browse_request->property_filters.filter_type)
        {
            NAV_PORT_free(browse_request->property_filters.filter_type);
            browse_request->property_filters.filter_type = NULL;
        }

        if(NULL != browse_request->browse_filter.filter)
        {
            NAV_PORT_free(browse_request->browse_filter.filter);
            browse_request->browse_filter.filter = NULL;
        }

        NAV_PORT_free(browse_request);
        browse_request = NULL;
    }
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_ResetSimulSubSessionParams
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   :
 *
 *******************************************************************************/
void NAV_BROWSEMGR_ResetSimulSubSessionParams(NAV_BROWSEMGR_BROWSE_PARAM *psub_session)
{
    if(NULL != psub_session)
    {
        psub_session->in_use = NAV_FALSE;
        psub_session->browse_callback = NULL;
        psub_session->user_ctx = NAV_INVALID_HANDLE;
        psub_session->session_handle = NAV_INVALID_HANDLE;
        psub_session->parameter_bag = PARAMBAG_INVALID_HANDLE;
        psub_session->uniqueid_index = NAV_INVALID_ULONG_IDENTFIER;
        psub_session->session_state = NAV_BRWSR_STATE_IDLE;
        psub_session->browse_request = NULL;
    }
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion
 *
 *******************************************************************************/
/*!
 *  \brief    : This function resets/destroys the browser sub-session using the
 *              given session handle.
 *              Browser Sub-Session: Application can have 3 simultaneous browse
 *              operation sessions in-progress with a single browse session handle.
 *
 *  \param[in]: uniqueid_index  - Browser session identifier
 *
 *  \return   : none
 *
 *******************************************************************************/
void NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(NAV_ULONG uniqueid_index)
{
	NAV_UBYTE ssn_index;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion");
    NAV_LOG_ENTRY();

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Session identifier passed is 0x[%x]", uniqueid_index));

	ssn_index = GET_SSN_INDEX_OF_BROWSE_IDENTIFIER(uniqueid_index);
	
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Session to be destroed is %d", ssn_index));	
	
    if(ssn_index < NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS)
    {
        NAV_BROWSEMGR_SemLock();

		if(GET_BROWSE_HANDLING_TYPE_OF_BROWSE_IDENTIFIER(uniqueid_index)== BROWSE_HANDLING_TYPE_BROWSE_SESSION_BASED)
        {
			NAV_BROWSEMGR_DestroyParambagInstance(g_simultaneous_browse[ssn_index].parameter_bag);
            /*CQ1477913 : RootContainerBrowse*/
        NAV_BROWSEMGR_DestroyBrowseRequest(g_simultaneous_browse[ssn_index].browse_request);
        }
        NAV_BROWSEMGR_ResetSimulSubSessionParams(&g_simultaneous_browse[ssn_index]);
        NAV_BROWSEMGR_SemUnLock();
    }
    NAV_LOG_EXIT();
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_GetSessionInfo
 *
 *******************************************************************************/
/*!
 *  \brief    : This function parses through the global browse session list corresponding
 *              to given session id and returns the corresponding session information.
 *
 *  \param[in]: NAV_ULONG - Browse session ID
 *
 *  \return   : NULL - No corresponding active session for given ID
 *              NAV_BROWSE_SESSION * - Pointer to Browse session Information
 *******************************************************************************/
NAV_BROWSE_SESSION * NAV_BROWSEMGR_GetSessionInfo( NAV_ULONG session_handle)
{
    NAV_BROWSE_SESSION * p_session = NULL;
    NAV_UBYTE l_index = 0;

    for( l_index = 0; l_index < NAV_MAX_BROWSE_SESSIONS; l_index++)
    {
        if((session_handle == l_browse_session[l_index].browse_session_id) &&
           (NAV_TRUE == l_browse_session[l_index].in_use))
        {
            p_session = &l_browse_session[l_index];
            break;
        }
    }
    return p_session;
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_InitSessionParams
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   : NULL - When session allocation failed
 *              NAV_BROWSE_SESSION * - Pointer to allocated browse session
 *******************************************************************************/
/*RC: NAV_BROWSEMGR_InitSessionParams better to rename this as destroy or something*/
static void NAV_BROWSEMGR_InitSessionParams(NAV_BROWSE_SESSION * p_session)
{
    p_session->in_use = NAV_FALSE;
    p_session->browse_session_id = NAV_INVALID_HANDLE;
    p_session->upnp_instance = NAV_INVALID_HANDLE;
    p_session->client_callbacks.browse_callback = NULL;
    p_session->client_callbacks.getsessionproperties_callback = NULL;
    p_session->session_parameters = PARAMBAG_INVALID_HANDLE;
    p_session->session_state = NAV_BRWSR_STATE_IDLE;
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_GetFreeSession
 *
 *******************************************************************************/
/*!
 *  \brief    : This function allocates a new browse session slot to the caller.
 *              Also, this function stores the allocated session id in the session info.
 *
 *  \param[in]: None
 *
 *  \return   : NULL - When session allocation failed
 *              NAV_BROWSE_SESSION * - Pointer to allocated browse session
 *******************************************************************************/
static NAV_BROWSE_SESSION * NAV_BROWSEMGR_GetFreeSession(void)
{
    NAV_BROWSE_SESSION * p_session = NULL;
    NAV_UBYTE l_index = 0;

    for( l_index = 0; l_index < NAV_MAX_BROWSE_SESSIONS; l_index++)
    {
        if( NAV_FALSE == l_browse_session[l_index].in_use )
        {
            NAV_BROWSEMGR_InitSessionParams(&(l_browse_session[l_index]));
            l_browse_session[l_index].browse_session_id = l_index | NAV_SESSION_MASK;
            p_session = &l_browse_session[l_index];
            break;
        }
    }
    return p_session;
}


/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_DecodeSessionHdl
 *
 ******************************************************************************/
/*!
 *     \brief This function decodes the session handle passed and returns the address of
 *              the session slot alloted.
 *
 *  \param[in]: NAV_UBYTE - cookie index of browse operation array
 *  \param[in]: NAV_BROWSEMGR_BROWSE_PARAM ** - double pointer to store session info
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_NOT_OK - If the session is invalid.
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_DecodeSessionHdl(NAV_ULONG s_index,
        NAV_BROWSEMGR_BROWSE_PARAM **sess_hdl)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE session_index;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_DecodeSessionHdl");

	session_index = GET_SSN_INDEX_OF_BROWSE_IDENTIFIER(s_index);
    if((session_index < NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS) &&
       (s_index == g_simultaneous_browse[session_index].uniqueid_index) &&
       (NAV_TRUE == g_simultaneous_browse[session_index].in_use))
    {
        *sess_hdl = &(g_simultaneous_browse[session_index]);
        status = NAV_STATUS_OK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status = %d [Session ID:%x]", status, session_index));
    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_GetSimultBrowseHdl
 *
 ******************************************************************************/
/*!
 *     \brief This function decodes and gets the simultaneous browse handle taking browse session and
 *               user_ctx as input.
 *
 *  \param[in]: NAV_UBYTE - cookie index of browse operation array
 *  \param[in]: NAV_BROWSEMGR_BROWSE_PARAM ** - double pointer to store session info
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_NOT_OK - If the session is invalid.
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetSimultBrowseHdl(NAV_OPERATION_HANDLE session_index,
        NAV_USER_COOKIE user_cookie, NAV_ULONG *s_index)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_USHORT icount = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetSimultBrowseHdl");

    for(icount = 0; icount<NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS; icount++)
    {
        if((session_index ==  g_simultaneous_browse[icount].session_handle) &&
           (user_cookie == g_simultaneous_browse[icount].user_ctx) &&
           (NAV_TRUE == g_simultaneous_browse[icount].in_use))
        {
            (*s_index) = g_simultaneous_browse[icount].uniqueid_index;
            status = NAV_STATUS_OK;
            break;
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status = %d [Session ID:%x]", status, session_index));
    return status;
}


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
                                               NAV_BROWSEMGR_PLAYLIST_PARAM **sess_hdl)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    if( (session_index < NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS) &&
            (session_index == g_simultaneous_playlist[session_index].index) &&
            (NAV_TRUE == g_simultaneous_playlist[session_index].in_use) )
    {
        *sess_hdl = &(g_simultaneous_playlist[session_index]);
        status = NAV_STATUS_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_UpdActiveSessionState
 *
 *******************************************************************************/
/*!
 *  \brief    : This function updates the state field of currently in-progress
 *              browse sessions.
 *              Reference: Application can use one browser session handle and can
 *                         initate simultaneous browse operations (now, upto 3).
 *
 *  \param[in]: ULONG - browser session handle
 *  \param[in]: NAV_BROWSER_STATES - new browser session state
 *
 *  \return   : None
 *******************************************************************************/
void NAV_BROWSEMGR_UpdActiveSessionState(NAV_ULONG session_handle,
                                                NAV_BROWSER_STATES session_state)
{
    NAV_UBYTE l_index = 0;

    if(session_state >= NAV_BRWSR_STATE_OPR_IN_PROGRESS)
    {/*Session is active */
        for(l_index = 0; l_index < NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS; l_index++)
        {
            if(session_handle == g_simultaneous_browse[l_index].session_handle)
            {
                g_simultaneous_browse[l_index].session_state = session_state;
                break;
            }
        }
    }
}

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
void NAV_BROWSEMGR_SetSessionState (  NAV_ULONG session_handle,
                                      NAV_BROWSER_STATES session_state)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_SetSessionState");
    if((session_handle & NAV_SESSION_UNMASK) < NAV_MAX_BROWSE_SESSIONS)
    {
        NAV_BROWSEMGR_UpdActiveSessionState(session_handle, session_state);
        l_browse_session[(session_handle & NAV_SESSION_UNMASK)].session_state = session_state ;
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "Updating Browse Session state [ID: %x] state Change:[%d]",
                session_handle, session_state));
}

/*******************************************************************************
 *
 *  Function Name :
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   :
 *******************************************************************************/
/*RC: rename the function between init and this. Init session params should below
and default session parameter should do setting to default value.*/
static NAV_API_STATUS NAV_BROWSEMGR_SetDefaultSessionParams(NAV_BROWSE_SESSION * p_session,
                                                            PARAMBAG_PARAMETER_BAG pbag,
                                                            NAV_BrowseCallBackFn browse_CallBackFn)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG parmbag_copy;

    if(PARAMBAG_STATUS_OK == PARAMBAG_API_CopyParamBag(&parmbag_copy, pbag))
    {
        p_session->in_use             = NAV_TRUE;
        p_session->session_parameters = parmbag_copy;
        p_session->client_callbacks.browse_callback = browse_CallBackFn;
        p_session->client_callbacks.getsessionproperties_callback = NULL;
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_CreateSessionHandler
 *
 *******************************************************************************/
/*!
 *  \brief    : This is the Navigator task handler function for creating a new
 *              browser session instance.
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG - ParamBag ID
 *  \param[in]: NAV_BrowseCallBackFn - Function pointer to Application's browser
 *                                     call back response function.
 *  \param[out]: NAV_OPERATION_HANDLE * - Pointer to hold new browser session's
 *                                     handle
 *
 *  \return   : NAV_API_STATUS
 *                      NAV_STATUS_NOT_OK - Failed to create browse session
 *                      NAV_STATUS_OK - Successfully created browse session
 *******************************************************************************/
static NAV_API_STATUS  NAV_BROWSEMGR_CreateSessionHandler(
                                                NAV_OPERATION_HANDLE *browse_session_handle,
                                                PARAMBAG_PARAMETER_BAG pbag,
                                                NAV_BrowseCallBackFn browse_CallBackFn)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_SESSION * p_session = NULL;

        if(NULL != (p_session = NAV_BROWSEMGR_GetFreeSession()))
        {
            if(NAV_STATUS_OK == NAV_BROWSEMGR_SetDefaultSessionParams(p_session, pbag, browse_CallBackFn))
            {
                *browse_session_handle = p_session->browse_session_id;
                NAV_BROWSEMGR_SetSessionState(p_session->browse_session_id,NAV_BRWSR_STATE_SESSION_CREATED);
                nav_status = NAV_STATUS_OK;
            }
            else
            {
                NAV_BROWSEMGR_InitSessionParams(p_session);
            }
        }
    return nav_status;
}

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
NAV_API_STATUS NAV_BROWSEMGR_CreateSession(NAV_OPERATION_HANDLE *browse_session_handle,
                                           PARAMBAG_PARAMETER_BAG pbag,
                                           NAV_BrowseCallBackFn browse_CallBackFn)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_CreateSession");

    status = NAV_BROWSEMGR_CreateSessionHandler(browse_session_handle, pbag, browse_CallBackFn);
    if(NAV_STATUS_OK != status)
    { /* Update application browse session instance */
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to create browse session:%d", status));
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name :NAV_BROWSEMGR_DestroyParambagInstance
 *
 ******************************************************************************/
/*!
 *  \brief: This fucntion destroys the parambag whose identifier is rpovided as an input.
 *
 *  \param[in]: pbag: parambag identifier to be destroyed.
 *
 *  \return: None
 ******************************************************************************/
static void NAV_BROWSEMGR_DestroyParambagInstance(PARAMBAG_PARAMETER_BAG pbag)
{
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;
	
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_DestroyParambagInstance");

	if(pbag != PARAMBAG_INVALID_HANDLE)
	{
	    pbag_status = PARAMBAG_API_ParameterBagDestroy(pbag);
	}
	
	if(PARAMBAG_STATUS_OK != pbag_status)
	{
		NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
					  "Failed to destroy Browse ParamBag statu:[%d], parambag [%x]", pbag_status, pbag));
	}
}
/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]:
 *
 *  \return
 ******************************************************************************/
static void NAV_BROWSEMGR_ResetSessionParams(NAV_BROWSE_SESSION * p_session)
{
	NAV_BROWSEMGR_DestroyParambagInstance(p_session->session_parameters);

    NAV_BROWSEMGR_InitSessionParams(p_session);
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_DestroySessionHandler
 *
 *******************************************************************************/
/*!
 *  \brief    : This is the Navigator task handler function to destroy browser session
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Browser session handle
 *
 *  \return   : NAV_API_STATUS
 *                      NAV_STATUS_NOT_OK - Failed to create browse session
 *                      NAV_STATUS_OK - Successfully created browse session
 *
 *******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_DestroySessionHandler(NAV_INT_PAYLOAD_TYPE type, void *pParam, void *ret_handle)
{/*ULive01302845*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_BROWSE_SESSION * p_session = NULL;
    PL_NAVIGATOR_DESTROY_BROWSE * data_payload = NULL;

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint warnings*/
    data_payload = (PL_NAVIGATOR_DESTROY_BROWSE *)pParam;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_DestroySessionHandler");
    NAV_LOG_ENTRY();

    if(NULL != data_payload)
    {
        /* NOTE: Destroy API should always return SUCCESS notification to application, although
         * - Simultaneous Browse session is in-progress */
        p_session = NAV_BROWSEMGR_GetSessionInfo(data_payload->browse_handle);
        if(NULL != p_session)
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                              "Valid Browse session exist... Destroying session[0x%x] ",
                              data_payload->browse_handle));
            NAV_BROWSEMGR_SetSessionState(p_session->browse_session_id, NAV_BRWSR_STATE_IDLE);
            NAV_BROWSEMGR_ResetSessionParams(p_session);
        }
        else
        {
            nav_status = NAV_STATUS_NOT_OK;
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                              "No valid Browse session:[0x%x]",data_payload->browse_handle));
        }
    }

    NAV_LOG_EXIT();
    return nav_status;
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_DestroySessionHandler
 *
 *******************************************************************************/
/*!
 *  \brief    : This is the Navigator task handler function to destroy browser session
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Browser session handle
 *
 *  \return   : NAV_API_STATUS
 *                      NAV_STATUS_NOT_OK - Failed to create browse session
 *                      NAV_STATUS_OK - Successfully created browse session
 *
 *******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_DestroyBrowseHandler(NAV_INT_PAYLOAD_TYPE type, void *pParam, void *ret_handle)
{/*ULive01302845*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    PL_NAVIGATOR_DESTROY * data_payload = NULL;
    NAV_ULONG simult_index = 0;

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint warnings*/
    data_payload = (PL_NAVIGATOR_DESTROY *)pParam;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_DestroyBrowseHandler");
    NAV_LOG_ENTRY();

    if(NULL != data_payload)
    {
        if(NAV_STATUS_OK != NAV_BROWSEMGR_GetSimultBrowseHdl(data_payload->session_handle, data_payload->user_ctx, &simult_index))
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                              "No valid Browse session:[0x%x]",data_payload->session_handle));
        }
        else
        {
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(simult_index);
        }
    }

    NAV_LOG_EXIT();
    return nav_status;
}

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
NAV_API_STATUS NAV_BROWSEMGR_DestroySession(NAV_OPERATION_HANDLE session_handle)
{/*ULive01302845*/
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_COMMON_SendDestroySyncPostEvent(session_handle, 0, NAV_BROWSEMGR_DestroySessionHandler);
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_DestroyBrowse
 *
 ******************************************************************************/
/*!
 *
 *  \brief This is the function used to destroy/reset the browse session
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Browser session handle
 *  \param[in]: NAV_USER_COOKIE - request/response mapper
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully destroyed/reset browser session
 *            NAV_STATUS_NOT_OK - Failed to delete browser session
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_DestroyBrowse(NAV_OPERATION_HANDLE session_handle,
                                                                                                             NAV_USER_COOKIE user_cookie)
{/*ULive01302845*/
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_COMMON_SendDestroySyncPostEvent(session_handle, user_cookie, NAV_BROWSEMGR_DestroyBrowseHandler);
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/

static NAV_BOOL NAV_BROWSEMGR_IsClientRegistered(NAV_BROWSE_ACTION_HANDLER * phdlr_info)
{
    NAV_BOOL ret_status = NAV_FALSE;

    if(0 != phdlr_info->pdevice_info->upnp_wrap_client_handle)
        ret_status = NAV_TRUE;
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/

static NAV_BOOL NAV_BROWSEMGR_IsAppResourceAllowed(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                         NAV_BROWSE_ACTION_HANDLER * phdlr_info)
{
    NAV_BOOL ret_status = NAV_TRUE;
    NAV_USHORT app_req_count= pbrowse_param->browse_request->requested_count;
    NAV_ULONG  app_alloced_mem_size = pbrowse_param->browse_request->application_mem.allocate_size;

    if(NAV_TRUE == NAV_Verify_Manufacturer_Type(phdlr_info->pdevice_info->manufacturer_name))
    {/*Only for Mediashare (TVersity) App provides memory*/
        if((app_req_count * sizeof(NAV_OBJECT)) > app_alloced_mem_size)
            ret_status = NAV_FALSE;
        if(NULL == pbrowse_param->browse_request->application_mem.allocated_memory)
            ret_status = NAV_FALSE;
    }
    return ret_status;
}

static NAV_BOOL NAV_BROWSEMGR_IsActionStateAllowed(NAV_OPERATION_HANDLE session_handle)
{
    NAV_BOOL ret_val = NAV_FALSE;
    NAV_BROWSE_SESSION * p_session = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_IsActionStateAllowed");

    p_session = NAV_BROWSEMGR_GetSessionInfo(session_handle);
    if(NULL != p_session)
    {
        if((p_session->session_state > NAV_BRWSR_STATE_IDLE) && (p_session->session_state < NAV_BRWSR_STATE_MAX))
        {
            ret_val = NAV_TRUE;
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Browse action is not supported in this state:%d",
                             p_session->session_state));
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Invalid Browse Session Handle..."));
    }
    return ret_val;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_IsActionHandlingAllowed(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                              NAV_BROWSE_ACTION_HANDLER * phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_IsActionHandlingAllowed");
    do
    {
        if(NAV_TRUE != NAV_IsNavigationAllowed())
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"BrowseOperation is not allowed"));
            break;
        }
        if(NAV_TRUE != NAV_BROWSEMGR_IsClientRegistered(phdlr_info))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Navigator Client is not registered"));
            break;
        }
        if(NAV_TRUE != NAV_BROWSEMGR_IsAppResourceAllowed(browse_params, phdlr_info))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Appln Result Storage memory is not configured"));
            break;
        }
        if(NAV_TRUE != NAV_BROWSEMGR_IsActionStateAllowed(phdlr_info->psub_session_instance->session_handle))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Browse action is not allowed in this Session State [%d]",
                            phdlr_info->psub_session_instance->session_state));
            break;
        }
        nav_status = NAV_STATUS_OK;
    }while(loop_cond);

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_AllocMemoryForHdlr(NAV_BROWSE_ACTION_HANDLER **pbrowse_hdlr)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_ACTION_HANDLER *phdlr_info = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_AllocMemoryForHdlr");

    do
    {
        phdlr_info = NAV_PORT_malloc(sizeof(NAV_BROWSE_ACTION_HANDLER));
        if(NULL == phdlr_info)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandlerInfo"));
            break;
        }
        memset(phdlr_info, 0, sizeof(NAV_BROWSE_ACTION_HANDLER));
        (*pbrowse_hdlr) = phdlr_info;

        phdlr_info->pdevice_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == phdlr_info->pdevice_info)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandler PartialDevInfo"));
            break;
        }
        phdlr_info->paccept_lang = NAV_PORT_malloc(NAV_MAX_STR_LEN);
        if(NULL == phdlr_info->paccept_lang)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandler AcceptLan"));
            break;
        }
        nav_status = NAV_STATUS_OK;
    }while(loop_cond);

    return nav_status;
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPartialDeviceInfo(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                           NAV_BROWSE_ACTION_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_COMMON_GetAggParamFromParamBag(browse_params->parameter_bag,
                                                    NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                                    phdlr_info->pdevice_info);
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_GetAcceptLanguageInfo(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                            NAV_BROWSE_ACTION_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER param_acpt_lang;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetAcceptLanguageInfo");

    param_acpt_lang.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
    param_acpt_lang.data_type = PARAMBAG_PARAM_DATATYPE_STRING;
    param_acpt_lang.data.string_data.string = phdlr_info->paccept_lang;

    pbag_status = PARAMBAG_API_GetParameter(browse_params->parameter_bag, &param_acpt_lang, 1);
    if((PARAMBAG_STATUS_OK == pbag_status)&&(PARAMBAG_PARAMETER_VALID == param_acpt_lang.validity))
    {
        nav_status = NAV_STATUS_OK;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Parambag Fetching failed: %d", pbag_status));
    }
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name :NAV_BROWSEMGR_GenerateBrowseIdentifier
 *
 ******************************************************************************/
/*!
 *  \brief: This fuicntion generates a unique value that represents browse request.
 *
 *  \param[in]: ssn_index: Index in the simultanous browse session to which this request belongs.
 *
 *  \return: Unique identifer for browse request.
 *
 ******************************************************************************/
static NAV_ULONG NAV_BROWSEMGR_GenerateBrowseIdentifier(NAV_UBYTE ssn_index, NAV_UBYTE browse_handling_type, NAV_UBYTE server_type)
{
    static NAV_ULONG unique_num = 0;
    NAV_ULONG ssn_id;
    
    unique_num++;
    ssn_id = (NAV_ULONG)(((unique_num << BROWSE_SSN_IDENTIFIER_UNIQUENUM_SHIFT) & ~BROWSE_SSN_IDENTIFIER_UNIQUENUM_MASK) 
                    | ((NAV_ULONG)(ssn_index << BROWSE_SSN_IDENTIFIER_INDEX_SHIFT) & ~BROWSE_SSN_IDENTIFIER_INDEX_MASK)
                    | ((NAV_ULONG)(server_type << BROWSE_SSN_IDENTIFIER_DEVICE_TYPE_SHIFT) & ~BROWSE_SSN_IDENTIFIER_DEVICE_TYPE_MASK)
                    | ((NAV_ULONG)(browse_handling_type << BROWSE_SSN_IDENTIFIER_BROWSE_HANDLING_TYPE_SHIFT) & ~BROWSE_SSN_IDENTIFIER_BROWSE_HANDLING_TYPE_MASK));

    return ssn_id;
}



/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_GetFreeSubSession
 *
 *******************************************************************************/
/*!
 *  \brief    : This function gets the free simulataneous browse session.
 *              Browser Sub-Session is required to map the response with the request
 *              params for the case of session based browse. 
 *
 *  \param[in]: NAV_BROWSEMGR_BROWSE_PARAM * - Browse params with input values like
 *              client cb funciton, client cookie informaation.
 *
 *  \return   : NAV_BROWSEMGR_BROWSE_PARAM * - actual pointer to the simultaneous browse
 *             session. This is not currently protected which is wrong.
 *******************************************************************************/
NAV_BROWSEMGR_BROWSE_PARAM * NAV_BROWSEMGR_GetFreeSubSession(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param, 
																		NAV_UBYTE browse_handling_type,
																		NAV_UBYTE server_type)
{
    NAV_BROWSEMGR_BROWSE_PARAM * phdlr_info = NULL;
    NAV_UBYTE l_count = 0;
    for(l_count = 0; l_count < NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS; l_count++)
    {
        if(NAV_FALSE == g_simultaneous_browse[l_count].in_use)
        {
            phdlr_info = &g_simultaneous_browse[l_count];
            phdlr_info->in_use = NAV_TRUE;
            phdlr_info->browse_callback = pbrowse_param->browse_callback;
            phdlr_info->user_ctx = pbrowse_param->user_ctx;
            phdlr_info->session_handle = pbrowse_param->session_handle;
            phdlr_info->browse_request = pbrowse_param->browse_request;
            phdlr_info->parameter_bag = pbrowse_param->parameter_bag;
            phdlr_info->uniqueid_index = NAV_BROWSEMGR_GenerateBrowseIdentifier(l_count, browse_handling_type, server_type);
            phdlr_info->session_state = NAV_BRWSR_STATE_SESSION_CREATED;
            phdlr_info->result_type = NAV_ACTION_GetResultFormat(pbrowse_param->parameter_bag);/*ULive01723356*/
            break;
        }
    }
    return phdlr_info;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetFreeSessionHandler(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                          NAV_BROWSE_ACTION_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
	
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetFreeSessionHandler");
	/*CQ1477913 : RootContainerBrowse*/
    NAV_BROWSEMGR_SemLock();
	/*server type informaiton is not required for browse seision based implemtnation*/
    phdlr_info->psub_session_instance = NAV_BROWSEMGR_GetFreeSubSession(browse_params, BROWSE_HANDLING_TYPE_BROWSE_SESSION_BASED, NAV_SERVER_TYPE_INVALID);
    if(NULL != phdlr_info->psub_session_instance)
    {
		NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Got free browse subsession : identifier 0x[%x]", 
			phdlr_info->psub_session_instance->uniqueid_index));
        nav_status = NAV_STATUS_OK;
    }
    NAV_BROWSEMGR_SemUnLock();

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetBrowseHandlerInfo(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                         NAV_BROWSE_ACTION_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetBrowseHandlerInfo");

    while((NAV_FP_GetBrowseHdlrParamInfo[l_count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_GetBrowseHdlrParamInfo[l_count](browse_params, phdlr_info);
        l_count++;
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status: %d [%d]", nav_status, l_count));
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_UpdateClientHandle
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_UpdateClientHandle(NAV_ULONG session_handle, NAV_ULONG client_handle)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_SESSION * p_session = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_UpdateClientHandle");

    p_session = NAV_BROWSEMGR_GetSessionInfo(session_handle);
    if(NULL != p_session)
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Storing UPNP ControlPoint ID 0x%x in browse session 0x%x", client_handle, session_handle));
        p_session->upnp_instance = client_handle;
        nav_status = NAV_STATUS_OK;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "Received invalid Browse SessionHandle:0x%x", session_handle));
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_UpdateSessionInfo
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_UpdateSessionInfo(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                      NAV_BROWSE_ACTION_HANDLER *phdlr_info)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAV_BROWSEMGR_UpdateClientHandle(browse_params->session_handle, phdlr_info->pdevice_info->upnp_wrap_client_handle);

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_AppendElements(NAV_BROWSE_ACTION_HANDLER *phdlr_info,
                                                   BROWSE_PARAMS  *pbrowse_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_UBYTE p_index = 0;
    SYSTEMUTIL_XML_Element_t xml_element = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_AppendElements");
    nav_status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)phdlr_info->xml_action_request,
                                                 (const NAV_UBYTE *)phdlr_info->action_name,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_NAME_STR,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_CDS_VALUE_STR,
                                                 &xml_element);
    if(NAV_STATUS_OK == nav_status)
    {
        while((p_index < BROWSE_PARAM_COUNT)&&(NAV_STATUS_OK == nav_status))
        {

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Appending[%d]: ParamName[%s] ParamValue[%s]",
                p_index,pbrowse_info->param_name[p_index], pbrowse_info->param_value[p_index]));

            nav_status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)xml_element,
                                                               pbrowse_info->param_name[p_index],
                                                               pbrowse_info->param_value[p_index], NULL);
            p_index++;
        }
    }
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/

static NAV_ACTION_OPERATION_TYPE_E NAV_BROWSEMGR_GetOperationIndex(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param)
{
    NAV_ACTION_OPERATION_TYPE_E ret_index = NAV_OPR_TYPE_INVALID;

    if(NAV_TRUE == NAV_BROWSEMGR_IsBrowseRequest(pbrowse_param))
        ret_index = NAV_OPR_TYPE_BROWSE;
    else
        ret_index = NAV_OPR_TYPE_SEARCH;

    return ret_index;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_FillBrowseParams(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                     BROWSE_PARAMS  *pbrowse_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAV_BROWSEMGR_CreateBrowseRequest(pbrowse_param, pbrowse_info);

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_FillSearchParams(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                     BROWSE_PARAMS  *pbrowse_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_BROWSEMGR_CreateSearchRequest(pbrowse_param, pbrowse_info, NULL, 0);
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_FillBrowseStrParams(NAV_BROWSE_ACTION_HANDLER *phdlr_info)
{
    NAV_STRCPY(phdlr_info->action_name,NAV_UPNP_ACTION_BROWSE_STRING);
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_FillSearchStrParams(NAV_BROWSE_ACTION_HANDLER *phdlr_info)
{
    NAV_STRCPY(phdlr_info->action_name,NAV_UPNP_ACTION_SEARCH_STRING);
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_FillBrowseOprParams(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                        NAV_BROWSE_ACTION_HANDLER *phdlr_info,
                                                        BROWSE_PARAMS  *pbrowse_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ACTION_OPERATION_TYPE_E opr_index = NAV_OPR_TYPE_INVALID;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_FillBrowseOprParams");
    NAV_LOG_ENTRY();

    opr_index = NAV_BROWSEMGR_GetOperationIndex(pbrowse_param);
    if(NAV_OPR_TYPE_INVALID != opr_index)
    {
        if(NAV_STATUS_OK == NAV_FP_ActionRequestCreateFiller[opr_index](pbrowse_param, pbrowse_info))
        {
            nav_status = NAV_FP_ActionRequestStringFiller[opr_index](phdlr_info);
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status: %d [Operation Type:%d]",
                    nav_status, opr_index));
    NAV_LOG_EXIT();
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_FrameXMLRequest(NAV_BROWSE_ACTION_HANDLER *phdlr_info,
                                                    BROWSE_PARAMS  *pbrowse_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_FrameXMLRequest");

    if(NAV_STATUS_OK == NAV_XML_CreateDocument(&(phdlr_info->xml_action_request)))
    {
        nav_status = NAV_BROWSEMGR_AppendElements(phdlr_info, pbrowse_info);
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to create XML Action Request"));
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_FrameBrowseRequest(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                       NAV_BROWSE_ACTION_HANDLER *phdlr_info)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    BROWSE_PARAMS browse_info ;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_FrameBrowseRequest");
    memset(&browse_info, 0, sizeof(BROWSE_PARAMS));
    do
    {
        if(NAV_STATUS_OK != NAV_BROWSEMGR_FillBrowseOprParams(pbrowse_param, phdlr_info, &browse_info))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"BROWSEMGR_FillBrowseOprParams failed"));
            break;
        }
        if(NAV_STATUS_OK != NAV_BROWSEMGR_FrameXMLRequest(phdlr_info, &browse_info))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"BROWSEMGR_FrameXMLRequest failed"));
            break;
        }
        if(NAV_STATUS_OK != NAV_Set_AcceptLanguage_Property(phdlr_info->paccept_lang))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Set_AcceptLanguage failed"));
            break;
        }
        nav_status = NAV_STATUS_OK;
    }while(loop_cond);

    NAV_BROWSEMGR_DestroyMemoryOfDstParams(&browse_info);
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Framing Browse request Status:%d", nav_status));
    return nav_status;
}
#ifdef ENABLE_EXTD_DBG
static void NAV_COMMON_PrintXMLDocument(SYSTEMUTIL_XML_Document_t xml_doc)
{
    NAV_UBYTE * p_display_str = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_COMMON_PrintXMLDocument");

    p_display_str = SYSTEMUTIL_XML_PrintDocument(xml_doc);
    if(NULL != p_display_str)
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"XML Document\r\n%s\r\n", p_display_str));
        NAV_XML_FreeCallbackMemory(p_display_str);
        p_display_str = NULL;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_LOW_REPORT,"Unable to PRINT XML document..."));
    }
}
#endif
/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_InvokeAction(NAV_BROWSE_ACTION_HANDLER * phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_InvokeAction");

    phdlr_info->action_status = NAV_WRAPPER_InvokeAction(phdlr_info->pdevice_info->upnp_wrap_client_handle,
                                             phdlr_info->pdevice_info->cds_service_handle,
                                             phdlr_info->psub_session_instance->uniqueid_index,
                                             (const char *)phdlr_info->action_name,
                                             phdlr_info->xml_action_request,
                                             (SSM_UPNP_Client_Action_cb)NAV_SOAP_UpnpCallBack);
    if( NAV_EC_SUCCESS == phdlr_info->action_status)
    {
        NAV_BROWSEMGR_SetSessionState(phdlr_info->psub_session_instance->session_handle,
                                      NAV_BRWSR_STATE_OPR_IN_PROGRESS);
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Successfully initiated Browse Action..."));
        nav_status = NAV_STATUS_OK;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"UPNP Invoke action failed [%d]", phdlr_info->action_status));
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static void NAV_BROWSEMGR_DestroyBrowseHandlerInfo(NAV_BROWSE_ACTION_HANDLER * paction_hdlr_info)
{
    if(NULL != paction_hdlr_info)
    {
        if(NULL != paction_hdlr_info->pdevice_info)
            NAV_PORT_free(paction_hdlr_info->pdevice_info);

        if(NULL != paction_hdlr_info->paccept_lang)
            NAV_PORT_free(paction_hdlr_info->paccept_lang);

        NAV_PORT_free(paction_hdlr_info);
    }
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static NAV_ULONG NAV_BROWSEMGR_GetSessionIndex(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                               NAV_BROWSE_ACTION_HANDLER * phdlr_info)
{
    NAV_ULONG index_val = NAV_INVALID_ULONG_IDENTFIER;

    if((NULL != phdlr_info) && (NULL != phdlr_info->psub_session_instance))
    {
        index_val = phdlr_info->psub_session_instance->uniqueid_index;
    }
    else if(NULL != pbrowse_param)
    {
        index_val = pbrowse_param->uniqueid_index;
    }
    return index_val;
}


/******************************************************************************
 *
 *  Function Name :NAV_BROWSEMGR_UpdateBrowseHdlrStatus
 *
 ******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   :
 ******************************************************************************/
static void NAV_BROWSEMGR_UpdateBrowseHdlrStatus(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param,
                                                 NAV_BROWSE_ACTION_HANDLER * phdlr_info)
{
    NAV_INT32 action_status = NAV_EC_CANCELED;
    NAV_ULONG index_val = NAV_INVALID_ULONG_IDENTFIER;
    NAV_BROWSE_RESPONSE browse_response;

    memset(&browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));
    if(NULL != phdlr_info)
    {
        action_status = phdlr_info->action_status;
        browse_response.type = NAV_COMMON_GetActionTypeFromDeviceInformation(phdlr_info->pdevice_info);
    }

    browse_response.p_dlna_object = pbrowse_param->browse_request->application_mem.allocated_memory;

    (void)pbrowse_param->browse_callback(pbrowse_param->session_handle,(& browse_response),
                                        (NAV_BROWSE_NOTIFY_TYPE)NAV_STATUS_NOT_OK,
                                        NAV_API_TYPE_BROWSE, action_status, pbrowse_param->user_ctx);

    index_val = NAV_BROWSEMGR_GetSessionIndex(pbrowse_param, phdlr_info);
    if(NAV_INVALID_ULONG_IDENTFIER != index_val)
    {
        NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(index_val);
    }
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   :
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_InvokeBrowseOperation(NAV_BROWSEMGR_BROWSE_PARAM *browse_params,
                                                      NAV_BROWSE_ACTION_HANDLER * paction_hdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_InvokeBrowseOperation");

    if(NAV_STATUS_OK == NAV_BROWSEMGR_FrameBrowseRequest(browse_params, paction_hdlr_info))
    {
        nav_status = NAV_BROWSEMGR_InvokeAction(paction_hdlr_info);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Failed to frame Browse request"));
    }
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_Browsehandler
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the Navigator handler function used to initiate the browse
 *              request with the device(particular server).
 *              Ref: Application can initiate 3 simultaneous browse operation requests
 *                   with single browse session handle.
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Browser session handle
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_OK - Successfully destroyed/reset browser session
 *                 NAV_STATUS_NOT_OK - Failed to delete browser session
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_Browsehandler(NAV_INT_PAYLOAD_TYPE type, void *pParam, void *ret_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_BROWSEMGR_BROWSE_PARAM *browse_params = (NAV_BROWSEMGR_BROWSE_PARAM *)pParam;
    NAV_BROWSE_ACTION_HANDLER * paction_hdlr_info = NULL;
    NAV_UBYTE l_index = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_Browsehandler");
    NAV_LOG_ENTRY();

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint warnings*/

    nav_status = NAV_BROWSEMGR_AllocMemoryForHdlr(&paction_hdlr_info);
    while((NAV_FP_BrowseHandlingOperation[l_index] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_BrowseHandlingOperation[l_index](browse_params, paction_hdlr_info);
        l_index++;
    }

    if(NAV_STATUS_OK != nav_status)
        NAV_BROWSEMGR_UpdateBrowseHdlrStatus(browse_params, paction_hdlr_info);

    NAV_BROWSEMGR_DestroyBrowseHandlerInfo(paction_hdlr_info);
    NAV_COMMON_DestroyEventHdlrPayload(browse_params);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d",nav_status));
    NAV_LOG_EXIT();
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_GetParambagInstance
 *
 ******************************************************************************/
/*!
 *  \brief: 	This fucntion returns the parambag identifier to be used for extracting any parameter
 *			provided by caller for realising browse fucntionality.
 *  \param[in]: app_pbag: Application rpovided aprambag.
 *                   p_session_info: Pointer to the cleint browse session.
 *  \return: PARAMBAG_PARAMETER_BAG: parambag identifier that can be used further for fetching 
 *			any parameter.
 ******************************************************************************/
static PARAMBAG_PARAMETER_BAG NAV_BROWSEMGR_GetParambagInstance(PARAMBAG_PARAMETER_BAG app_pbag,
                                                        NAV_BROWSE_SESSION * p_session_info)
{
    PARAMBAG_PARAMETER_BAG pbag_instance = PARAMBAG_INVALID_HANDLE;
	PARAMBAG_PARAMETER_BAG psource_parambag = PARAMBAG_INVALID_HANDLE;

    if(PARAMBAG_INVALID_HANDLE == app_pbag)
        psource_parambag = p_session_info->session_parameters;
    else
        psource_parambag = app_pbag;

	/*Shjould not deal with APP rpovided parambag; APP should be liberal to destroy its parambag
	anytime; so always amintain own copy.*/
	/*if parambag is not copied, handle would still be null which will be checked for at the caller side*/
	(void)PARAMBAG_API_CopyParamBag(&pbag_instance, psource_parambag);

    return pbag_instance;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
/*RC: Avoid direct use of MACROS(i.e. NAV_MAX_STR_LEN) within code */
static NAV_API_STATUS NAV_BROWSEMGR_DoAppRequestSanity(NAV_BROWSE_REQUEST *app_browse_request)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_DoAppRequestSanity");
    if(NULL != app_browse_request)
    {
        if((NULL != app_browse_request->object_id) &&
           (NAV_STRLEN(app_browse_request->object_id) < NAV_MAX_STR_LEN))
        {
            nav_status = NAV_STATUS_OK;
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"nav_status:%d", nav_status));
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_BOOL NAV_BROWSEMGR_IsDeviceTypeSupported(NAV_DEVICE_TYPE dev_type)
{
    NAV_BOOL ret_status = NAV_FALSE;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_IsDeviceTypeSupported");

    if((DLNA_DMC == dev_type) || (DLNA_DMP == dev_type))
        ret_status = NAV_TRUE;
    else
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
            "Received Device Type is not supported [%d]", dev_type));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
/*RC: Use NAV_ACTION_DoDeviceTypeSanity() */
static NAV_API_STATUS NAV_BROWSEMGR_DoDeviceTypeSanity(PARAMBAG_PARAMETER_BAG pbag_instance)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  pbag_device_type;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_DoDeviceTypeSanity");
    if(PARAMBAG_INVALID_HANDLE != pbag_instance)
    {
        pbag_device_type.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pbag_device_type.data_type = PARAMBAG_PARAM_DATATYPE_INT;

        pbag_status = PARAMBAG_API_GetParameter(pbag_instance, &pbag_device_type, 1);
        if((PARAMBAG_STATUS_OK == pbag_status) && (PARAMBAG_PARAMETER_VALID == pbag_device_type.validity))
        {
            if(NAV_TRUE == NAV_BROWSEMGR_IsDeviceTypeSupported((NAV_DEVICE_TYPE)pbag_device_type.data.int_value))
                nav_status = NAV_STATUS_OK;
        }
        else
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,"Parambag Fetching failed: %d", pbag_status));
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", nav_status));
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
/*RC: Check with Saravanan for having redundent check of NAV_BROWSEMGR_DoDeviceTypeSanity(): required/not required*/
static NAV_API_STATUS NAV_BROWSEMGR_DoBrowseSanityCheck(NAV_BROWSE_REQUEST *app_browse_request,
                                          PARAMBAG_PARAMETER_BAG pbag_instance)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status  = NAV_BROWSEMGR_DoAppRequestSanity(app_browse_request);
    nav_status |= NAV_BROWSEMGR_DoDeviceTypeSanity(pbag_instance);

    return nav_status;
}

/************************ Clone Browse Request parameters **********************/
/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_CloneBrowseRequestInstance(NAV_BROWSE_REQUEST *src_request,
                                         NAV_BROWSE_REQUEST **dst_request)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_BROWSE_REQUEST *browse_request = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_CloneBrowseRequestInstance");

    browse_request = (NAV_BROWSE_REQUEST *)NAV_PORT_malloc(sizeof(NAV_BROWSE_REQUEST));
    if(NULL != browse_request)
    {
        memset(browse_request, 0, sizeof(NAV_BROWSE_REQUEST));
        memcpy(browse_request, src_request, sizeof(NAV_BROWSE_REQUEST));
        *dst_request = browse_request;
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"MemoryAllocation Failed for BrowseRequest"));
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_CloneBrowseObjectID(NAV_BROWSE_REQUEST *src_request,
                                         NAV_BROWSE_REQUEST *dst_request)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_CloneBrowseObjectID");

    dst_request->object_id = (NAV_UBYTE *)NAV_PORT_malloc(NAV_STRLEN(src_request->object_id) + 1);
    if(NULL != dst_request->object_id)
    {
        NAV_STRCPY(dst_request->object_id,src_request->object_id);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"MemoryAlloc Failed for Browse ObjId"));
        nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
/*RC: LOW:
 * 1. Always use only one level of indirection
 * E.g. Instead of using dst_request->property_filters pass prop_filters as argument to sub-level function
 * and handle within */
static NAV_API_STATUS NAV_BROWSEMGR_CloneBrowsePropertyFilters(NAV_BROWSE_REQUEST *src_request,
                                                               NAV_BROWSE_REQUEST *dst_request)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_USHORT icount = 0;
    NAV_UBYTE src_filter_count = src_request->property_filters.no_of_values;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_CloneBrowsePropertyFilters");

    memset(&(dst_request->property_filters), 0, sizeof(dst_request->property_filters));

    if(NULL != src_request->property_filters.filter_type)
    {
        dst_request->property_filters.filter_type = (NAV_PARAM_FILTER_TYPE *)NAV_PORT_malloc(src_filter_count * (sizeof(NAV_UINT32)));
        if(NULL != dst_request->property_filters.filter_type)
        {
            for(icount = 0; icount < src_filter_count; icount++)
            {
                dst_request->property_filters.filter_type[icount] = src_request->property_filters.filter_type[icount];
            }
            dst_request->property_filters.no_of_values = src_filter_count;
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"MemoryAllocation Failed for Browse Filters"));
            nav_status = NAV_STATUS_NOT_OK;
        }
    }
    return nav_status;
}

static NAV_API_STATUS NAV_BROWSEMGR_CloneBrowsePlaylistFilter(NAV_BROWSE_REQUEST *src_request,
                                                              NAV_BROWSE_REQUEST *dst_request)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_USHORT src_filter_count = src_request->browse_filter.number_of_filters;
    NAV_USHORT icount = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_CloneBrowsePlaylistFilter");

    memset(&(dst_request->browse_filter), 0, sizeof(dst_request->browse_filter));

    if(NULL != src_request->browse_filter.filter)
    {
        dst_request->browse_filter.filter = (NAV_USHORT *)NAV_PORT_malloc(src_filter_count * (sizeof(NAV_USHORT)));
        if(NULL != dst_request->browse_filter.filter)
        {
            for(icount = 0; icount < src_filter_count; icount++)
            {
                dst_request->browse_filter.filter[icount] = src_request->browse_filter.filter[icount];
            }
            dst_request->browse_filter.number_of_filters = src_filter_count;
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"MemoryAllocation Failed for Playlist Browse Filters"));
            nav_status = NAV_STATUS_NOT_OK;
        }
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_CloneBrowseRequest(NAV_BROWSE_REQUEST *src_request,
                                         NAV_BROWSE_REQUEST **dst_request)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_CloneBrowseRequest");

    nav_status = NAV_BROWSEMGR_CloneBrowseRequestInstance(src_request, dst_request);
    /*Ref: In abv statement we completed Shallow copy of appln browse request */
    /*Ref: In following Handlers we perform deep copy for elements of appln browse request */
    while((NAV_FP_CloneBrowseRequestHdlr[l_count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_CloneBrowseRequestHdlr[l_count](src_request, (*dst_request));
        l_count++;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "ReturnStatus %d", nav_status));
    return nav_status;
}

/************************ Post Browse Event notification **********************/
/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_NotifyBrowseEvent(NAV_OPERATION_HANDLE browse_handle,
                                        PARAMBAG_PARAMETER_BAG pbag,
                                        NAV_BROWSE_REQUEST * browse_request,
                                        NAV_BROWSE_SESSION * p_session_info,
                                        NAV_USER_COOKIE user_ctx)
{
    OS_STATUS os_status = OS_FAILURE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BROWSEMGR_BROWSE_PARAM * event_payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_NotifyBrowseEvent");

    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    event_payload = NAV_PORT_malloc(sizeof(NAV_BROWSEMGR_BROWSE_PARAM));
    if(NULL != event_payload)
    {
        event_payload->session_handle   = browse_handle;
        event_payload->parameter_bag    = pbag;
        event_payload->browse_request   = browse_request;
        event_payload->browse_callback  = p_session_info->client_callbacks.browse_callback;
        event_payload->user_ctx         = user_ctx;
		event_payload->uniqueid_index   = NAV_INVALID_ULONG_IDENTFIER;

        nav_task_payload.type           = NAV_INT_PAYLOAD_TYPE_BROWSE;
        nav_task_payload.pHandler_param = (void *) event_payload;
        nav_task_payload.handler        = NAV_BROWSEMGR_Browsehandler;

        os_status = OSQEasyPost(&nav_task_payload, sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE, OSGetTaskID(),NAV_TASK_ID, NAV_EV_NEW_WORK);
        if(OS_NO_ERR == os_status)
        {
            nav_status = NAV_STATUS_ASYNC;
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Posting Event NAV_INT_PAYLOAD_TYPE_BROWSE failed (%d - handle:0x%x)",
                        os_status, event_payload->session_handle));
            NAV_PORT_free(event_payload);
        }
    }

    return nav_status;
}
/************************ Destroy Browse Request **********************/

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
NAV_API_STATUS NAV_BROWSEMGR_Browse(  NAV_OPERATION_HANDLE browse_handle,
                                      PARAMBAG_PARAMETER_BAG pbag,
                                      NAV_BROWSE_REQUEST *app_browse_request,
                                      NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_SESSION * p_session = NULL;
    NAV_BROWSE_REQUEST * browse_request = NULL;
    PARAMBAG_PARAMETER_BAG pbag_instance = PARAMBAG_INVALID_HANDLE;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_Browse");
    do
    {
        if(NULL == (p_session = NAV_BROWSEMGR_GetSessionInfo(browse_handle)))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Invalid BrowseSession handle"));
            break;
        }
        /*RC: Reuse NAV_BROWSEMGR_GetParambagInstance() function */
        pbag_instance = NAV_BROWSEMGR_GetParambagInstance(pbag, p_session);
		if(pbag_instance == PARAMBAG_INVALID_HANDLE)
		{
			/*unable to get own copy*/
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_BROWSEMGR_GetParambagInstance failed"));
			break;
		}

        if(NAV_STATUS_OK != NAV_BROWSEMGR_DoBrowseSanityCheck(app_browse_request, pbag_instance))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_BROWSEMGR_DoBrowseSanityCheck failed"));
            break;
        }
        if(NAV_STATUS_OK == NAV_BROWSEMGR_CloneBrowseRequest(app_browse_request, &browse_request))
        {
            nav_status = NAV_BROWSEMGR_NotifyBrowseEvent(browse_handle, pbag_instance, browse_request,
                                                         p_session, user_ctx);
        }
     }while(loop_cond);

    if(NAV_STATUS_ASYNC != nav_status)
	{
		NAV_BROWSEMGR_DestroyParambagInstance(pbag_instance);
        NAV_BROWSEMGR_DestroyBrowseRequest(browse_request);
	}

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return Status %d", nav_status));

    return nav_status;
}

/********************* De-allocate memory for Destination Parameters ****************/
/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_DestroyMemoryOfDstParams
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
void NAV_BROWSEMGR_DestroyMemoryOfDstParams(BROWSE_PARAMS * dst_params)
{
    NAV_UBYTE l_count = 0;

    while(l_count < BROWSE_PARAM_COUNT)
    {
        if(NULL != dst_params->param_name[l_count])
        {
            NAV_PORT_free((void *) dst_params->param_name[l_count]);
        }

        if(NULL != dst_params->param_value[l_count])
        {
            NAV_PORT_free((void *) dst_params->param_value[l_count]);
        }
        l_count++;
    }
}

/*  CQ886958: Mediashare Phase2 Implementation  */
/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_GetSessionPropertiesHandler
 *
 ******************************************************************************/
 /*!
 *     \brief This is the handler function used to get the properties of a session.
 *
 *     \param[in] browse_handle - Handle to the session.
 *     \param[in_out] properties -  properties whose values to be queried
 *     \param[in] num_properties_requested - number of properties requested
 *     \param[in] GetParmeter_Callback - callback which will be called after GetSessionProperties
 *     \param[in] user_ctx  - This is used to map request/response identification
 *
 *     \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed *
 *                           3. NAV_STATUS_OK - If Success
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetSessionPropertiesHandler(NAV_OPERATION_HANDLE sess_hdl,
                                                               NAV_SESSION_PROPERTY *p_prop_session,
                                                               NAV_USHORT num_properties_requesed,
                                                               NAV_GetSessionPropertiesCallBackFn GetPropertiesCB,
                                                               NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_USHORT nav_i = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetSessionPropertiesHandler");

    for(nav_i=0; nav_i < num_properties_requesed; nav_i++)
    {
        switch(p_prop_session[nav_i].type)
        {
            case NAV_SESSION_PROPERTY_BROWSE_SEARCH_GET_REQUIRED_METADATA:
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "NAV_SESSION_PROPERTY_BROWSE_SEARCH_GET_REQUIRED_METADATA Unsupported"));
            break;

            case NAV_SESSION_PROPERTY_BROWSE_PLAYLIST_PARAMS:
            /*i.e To get the TOTAL number of items and index of particular item */
            status =  NAV_BROWSEMGR_Getplaylistparams(sess_hdl, &(p_prop_session[nav_i]), GetPropertiesCB, user_ctx );
            break;

            default:
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Received UnSupported Property Session Type:%d",
                                p_prop_session[nav_i].type));
            status = NAV_STATUS_INVALID_PARAMS;
        }
    }

    return (status);
}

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
NAV_API_STATUS NAV_BROWSEMGR_GetSessionProperties(NAV_OPERATION_HANDLE  browse_handle,
                                                  NAV_SESSION_PROPERTY *properties,
                                                  NAV_USHORT prop_count,
                                                  NAV_GetSessionPropertiesCallBackFn GetParmeterCB,
                                                  NAV_USER_COOKIE user_ctx)
{
   NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;
   NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetSessionProperties");

   if(NULL != NAV_BROWSEMGR_GetSessionInfo(browse_handle))
   {
       status = NAV_BROWSEMGR_GetSessionPropertiesHandler(browse_handle, properties, prop_count,
                                                          GetParmeterCB, user_ctx);
   }
   else
   {
       NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Incorrect Session Handle:[0x%x]", browse_handle));
   }
   return status;
}

/*******************************************************************************
 *
 *  Function Name :
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   :
 *
 *******************************************************************************/
static void NAV_BROWSEMGR_DestroyPlaylistProperty(NAV_SESSION_PROPERTY * p_prop)
{
    NAV_PLYALIST_PARAMETERS *p_playlist_param = NULL;

    if(NULL != p_prop)
    {
        /*CQ 1126327 - [IL] - STB gets reboots after selecting 200104 Error on a specific scenario.*/
        p_playlist_param = (NAV_PLYALIST_PARAMETERS *)p_prop->data.aggr_data.data;

        if(NULL != p_playlist_param->name_of_file.string)
            NAV_PORT_free(p_playlist_param->name_of_file.string);

        if(NULL != p_playlist_param->parent_object_id.string)
            NAV_PORT_free(p_playlist_param->parent_object_id.string);

        if(NULL != p_playlist_param)
            NAV_PORT_free(p_playlist_param);

        NAV_PORT_free(p_prop);
    }
}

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
void NAV_BROWSEMGR_RemoveSimlPlaylistSession(NAV_UBYTE icount)
{
    if(icount < NAV_MAX_PLAYLIST_REQUESTS)
    {
        if((icount == g_simultaneous_playlist[icount].index) &&
           (NAV_TRUE == g_simultaneous_playlist[icount].in_use))
        {
            NAV_BROWSEMGR_SemLock();

            NAV_BROWSEMGR_DestroyPlaylistProperty(g_simultaneous_playlist[icount].properties);
            g_simultaneous_playlist[icount].properties = NULL;
            g_simultaneous_playlist[icount].index = NAV_INVALID_INDEX;
            g_simultaneous_playlist[icount].in_use = NAV_FALSE;
            g_simultaneous_playlist[icount].getsessionprop_callback= NULL;
            g_simultaneous_playlist[icount].user_ctx = NAV_INVALID_HANDLE;
            g_simultaneous_playlist[icount].session_handle = NAV_INVALID_HANDLE;
            g_simultaneous_playlist[icount].int_request_number = NAV_INVALID_HANDLE;

            NAV_BROWSEMGR_SemUnLock();
        }
    }
}


/******************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief    :
*
*  \param[in]:
*
*  \return   :
******************************************************************************/
static NAV_BROWSEMGR_PLAYLIST_PARAM * NAV_BROWSEMGR_GetFreePlaylistSubSession(
                                        NAV_BROWSE_GETSESSIONPROPERTIES_PL *get_prop_param,
                                        NAV_USHORT request_count )
{
    NAV_BROWSEMGR_PLAYLIST_PARAM * phdlr_info = NULL;
    NAV_UBYTE l_count = 0;

    NAV_BROWSEMGR_SemLock();
    for(l_count = 0; l_count < NAV_MAX_PLAYLIST_REQUESTS; l_count++)
    {
        if(NAV_FALSE == g_simultaneous_playlist[l_count].in_use)
        {
            g_simultaneous_playlist[l_count].in_use = NAV_TRUE;
            g_simultaneous_playlist[l_count].getsessionprop_callback = get_prop_param->getsessionprop_callback;
            g_simultaneous_playlist[l_count].user_ctx = get_prop_param->user_ctx;
            g_simultaneous_playlist[l_count].session_handle = get_prop_param->session_handle;
            g_simultaneous_playlist[l_count].index = l_count;
            g_simultaneous_playlist[l_count].int_request_number = (NAV_UBYTE)request_count;
            g_simultaneous_playlist[l_count].properties = get_prop_param->properties;
            phdlr_info = &(g_simultaneous_playlist[l_count]);
            break;
        }
    }
    NAV_BROWSEMGR_SemUnLock();
    return phdlr_info;
}

/******************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief    :
*
*
*  \param[in]:
*
*
*  \return   :
*
*
******************************************************************************/
static void NAV_BROWSEMGR_UpdatePlaylistBrowseStatus(NAV_BROWSE_GETSESSIONPROPERTIES_PL *p_prop_session,
                                                     NAV_PLAYLIST_ACTION_HANDLER  *p_playlist_hdlr)
{
    NAV_PLYALIST_PARAMETERS *rcvd_param = (NAV_PLYALIST_PARAMETERS *)p_prop_session->properties->data.aggr_data.data;
    NAV_PLYALIST_CALLBACK_DATA *playlist_response = (NAV_PLYALIST_CALLBACK_DATA *)rcvd_param->application_mem.allocated_memory;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_UpdatePlaylistBrowseStatus");

    p_prop_session->properties->type = NAV_SESSION_PROPERTY_BROWSE_PLAYLIST_PARAMS;
    p_prop_session->properties->status = NAV_QUERY_STATUS_NOT_OK;
    p_prop_session->properties->data.aggr_data.data_len = sizeof(NAV_PLYALIST_CALLBACK_DATA);
    playlist_response->total_count = 0;  /* Failure update at application memory area */
    playlist_response->index_of_file = 0;/* Failure update at application memory area */

    if(NAV_STATUS_OK != p_prop_session->getsessionprop_callback(NAV_SESSION_TYPE_BROWSE_SESSION,
                                                                p_prop_session->session_handle,
                                                                p_prop_session->properties, 1))
    {
         NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to update Playlist response to application"));
    }

    if((NULL != p_playlist_hdlr) && (NULL !=  p_playlist_hdlr->p_playlist_info))
         NAV_BROWSEMGR_RemoveSimlPlaylistSession(p_playlist_hdlr->p_playlist_info->index);
}

/******************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief    :
*
*
*  \param[in]:
*
*
*  \return   :
*
*
******************************************************************************/
static void NAV_BROWSEMGR_GetPlaylistHdlrInfo(NAV_PLAYLIST_ACTION_HANDLER  * p_playlist_hdlr,
                                              NAV_BROWSE_GETSESSIONPROPERTIES_PL *p_prop_session,
                                              NAV_USHORT request_count)
{
    p_playlist_hdlr->p_session_info = NAV_BROWSEMGR_GetSessionInfo(p_prop_session->session_handle);
    p_playlist_hdlr->p_playlist_info = NAV_BROWSEMGR_GetFreePlaylistSubSession(p_prop_session, request_count);
    p_playlist_hdlr->p_session_property = p_prop_session;
    p_playlist_hdlr->request_count = request_count;
}

/******************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief    :
*
*
*  \param[in]:
*
*
*  \return   :
*
*
******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_DoPlaylistHdlrSanity(NAV_PLAYLIST_ACTION_HANDLER *p_playlist_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_DoPlaylistHdlrSanity");

    do
    {
        if(NULL == p_playlist_hdlr)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received p_playlist_hdlr is NULL"));
            break;
        }

        if(NULL == p_playlist_hdlr->p_session_info)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Playlist p_session_info is NULL"));
            break;
        }

        if(NULL == p_playlist_hdlr->p_playlist_info)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Playlist p_playlist_info is NULL"));
            break;
        }

        if(NULL == p_playlist_hdlr->p_session_property)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Playlist p_session_property is NULL"));
            break;
        }
        nav_status = NAV_STATUS_OK;
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return Status:%d", nav_status));

    return nav_status;
}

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
                                                 NAV_USHORT request_count )
{
    NAV_PLAYLIST_ACTION_HANDLER playlist_hdlr;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_PLYALIST_PARAMETERS *playlist_param = NULL;

    NAV_BROWSEMGR_GetPlaylistHdlrInfo(&playlist_hdlr, get_prop_param, request_count);

    if(NAV_STATUS_OK == NAV_BROWSEMGR_DoPlaylistHdlrSanity(&playlist_hdlr))
    {
        if(NAV_STATUS_OK == NAV_BROWSEMGR_DoDeviceTypeSanity(playlist_hdlr.p_session_info->session_parameters))
        {
            playlist_param  = (NAV_PLYALIST_PARAMETERS *)playlist_hdlr.p_playlist_info->properties->data.aggr_data.data;
            nav_status  = NAV_BROWSEMGR_PlaylistSendRequest(playlist_param, playlist_hdlr.p_playlist_info,
                                                            playlist_hdlr.p_session_info->session_parameters,
                                                            playlist_hdlr.p_session_info->upnp_instance);
        }
    }
    if(NAV_STATUS_OK != nav_status)
        NAV_BROWSEMGR_UpdatePlaylistBrowseStatus(get_prop_param, &playlist_hdlr);

    return nav_status;
}

/******************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief    :
*
*  \param[in]:
*
*  \return   :
******************************************************************************/
static void NAV_BROWSEMGR_DestroyPlaylistHdlrPayload(NAV_BROWSE_GETSESSIONPROPERTIES_PL *payload)
{
    if(NULL != payload)
    {
        NAV_PORT_free(payload);
    }
}

/******************************************************************************
*
*  Function Name : NAV_BROWSEMGR_GenericPlaylisthandler
*
******************************************************************************/
/*!
*  \brief    : This is the Navigator function which handles playlist params
*              request sent by application.
*
*  \param[in]: type       - payload type
*              pParam     - parameters for playlist search params
*              ret_handle - return payload for synchronous response
*
*  \return   : NAV_API_STATUS
*                 NAV_STATUS_OK - Successfully sent playlist requests
*                 NAV_STATUS_NOT_OK - Failed to send playlist requests
******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_GenericPlaylisthandler(NAV_INT_PAYLOAD_TYPE type, void *pParam, void *ret_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_GETSESSIONPROPERTIES_PL *payload = (NAV_BROWSE_GETSESSIONPROPERTIES_PL *)pParam;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GenericPlaylisthandler");
    NAV_LOG_ENTRY();

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint warnings*/

    if(NULL != payload)
    {
        status = NAV_BROWSEMGR_GetPlaylistHandler(payload, NAV_PLAYLIST_TOTAL_PARAM_REQUEST);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Sending the Playlist Request Failed"));
        }
    }
    NAV_BROWSEMGR_DestroyPlaylistHdlrPayload(pParam);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", status));
    NAV_LOG_EXIT();
    return status;
}

/******************************************************************************
*
*  Function Name : NAV_BROWSEMGR_IsBrowseRequest
*
******************************************************************************/
/*!
*  \brief    : This function verifies whether given request instance is for Browse
*              operation or not and updates to the caller.
*
*  \param[in]: NAV_BROWSEMGR_BROWSE_PARAM * : Pointer to Browse parameter structure
*
*  \return   : NAV_BOOL
*                   NAV_TRUE: If Given a Browse request
*                   NAV_FALSE:If given is not a Browse request
******************************************************************************/
static NAV_BOOL NAV_BROWSEMGR_IsBrowseRequest(NAV_BROWSEMGR_BROWSE_PARAM *pbrowse_param)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if((0 != pbrowse_param->browse_request->browse_filter.number_of_filters) &&
       (NULL != pbrowse_param->browse_request->browse_filter.filter))
    {/* Given instance is for SEARCH request and not for BROWSE operation */
        ret_status = NAV_FALSE;
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_SemLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAV_BROWSEMGR_SemLock(void)
{
    NAV_UBYTE  error_flag;
    NAV_Lock(browse_sync_sem, OS_NO_TIMEOUT, &error_flag);
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_SemUnLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAV_BROWSEMGR_SemUnLock(void)
{
    (void)NAV_UnLock(browse_sync_sem);
}

