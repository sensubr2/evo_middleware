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
 *  File Name           : navigator_search_mgr.c
 *  Author              : Srikanta Agrawala / T.Keerthi Kumar
 *  Originated          :
 *
 *  Description         : This contains the Search manager implementations of
 *                      : the Navigator module.
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include <stdio.h>
#include <string.h>

#include "ucos.h"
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
#include "navigator_search_mgr.h"
#include "navigator_upnp.h"

#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"

#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"

#include "navt_port.h"
#include "navtools.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726 */


/********************************** MACROS ************************************/

/*************************** GLOBAL Parameters ********************************/
/* Navigator Messages Event Queue */
extern OS_EVENT *NAV_EV_QUEUE;

extern OS_EVENT *search_sync_sem; /*search semaphore */

/* Global list of Search Session Instances */
static NAV_SEARCH_SESSION l_search_session[NAV_MAX_SEARCH_SESSIONS];

/* Global list of Search Opertaion session instances */
/* Ref: Currently, Application can have NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS
 * simultaneous search operations in-progress with just one search session.
 */
static NAV_SEARCHMGR_SEARCH_PARAM g_simultaneous_search[NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS];


/************************ Internal Function Prototypes ************************/
static NAV_API_STATUS   NAV_SEARCHMGR_IsSessionValid( NAV_ULONG session_handle );


static NAV_API_STATUS  NAV_SEARCHMGR_CreateSessionHandler(
        NAV_OPERATION_HANDLE *search_session_handle,
        PARAMBAG_PARAMETER_BAG param_bag,
        NAV_SearchCallBackFn search_CallBackFn);

static NAV_API_STATUS NAV_SEARCHMGR_Searchhandler( NAV_INT_PAYLOAD_TYPE type,
        void *pParam, void *ret_handle );


static NAV_API_STATUS NAV_SEARCHMGR_DestroySessionHandler(NAV_OPERATION_HANDLE search_session_handle);

static NAV_SEARCHMGR_SEARCH_PARAM * NAV_SEARCHMGR_GetSubSessionInfo(NAV_ULONG session_handle);

typedef struct search_opr_hdlr
{
    NAV_OPERATION_HANDLE search_handle;
    PARAMBAG_PARAMETER_BAG app_pbag;
    NAV_SEARCH_REQUEST * p_app_request;
    NAV_USER_COOKIE user_ctx;
    NAV_SEARCH_SESSION * p_session;
    PARAMBAG_PARAMETER_BAG pbag_instance;
    NAV_SEARCH_REQUEST *p_search_request;
}NAV_SEARCH_INVOKE_HDLR;

typedef struct search_handle_info
{
    NAV_PARTIAL_DEVICE_INFO pbag_dev_info;
    NAV_SEARCH_CONFIGURATION pbag_search_config;
    NAV_SEARCH_SESSION * p_session;
    NAV_SEARCHMGR_SEARCH_PARAM * p_sml_session;
    SYSTEMUTIL_XML_Document_t action_doc;
    NAV_INT32 action_status;
}NAV_SEARCH_ACTION_HDLR;

typedef NAV_API_STATUS (*SearchHdlrSanity)(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

typedef NAV_API_STATUS (*SearchHdlr)(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

typedef NAV_API_STATUS (*GetSearchParamHdlr)(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

typedef NAV_API_STATUS (*SearchStartHdlr)(NAV_SEARCH_INVOKE_HDLR * p_hdlr);

static void NAV_SEARCHMGR_SemLock(void);

static void NAV_SEARCHMGR_SemUnLock(void);

static NAV_BOOL NAV_ACTION_IsDeviceTypeSupported(NAV_DEVICE_TYPE devType);

NAV_SEARCH_SESSION * NAV_SEARCHMGR_GetSessionInfo(NAV_ULONG session_handle);

static NAV_API_STATUS NAV_ACTION_DoDeviceTypeSanity(PARAMBAG_PARAMETER_BAG pbag_instance);

static NAV_API_STATUS NAV_SEARCHMGR_GetSearchSesionParams(NAV_SEARCH_INVOKE_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SearchParamSanity(NAV_SEARCH_INVOKE_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_CloneApplnRequest(NAV_SEARCH_INVOKE_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_NotifySearchAction(NAV_SEARCH_INVOKE_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_GetSearchActionParam(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SearchHdlrSanity(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FrameSearchRequst(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_InvokeSearchAction(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_GetPartialDevInfo(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_GetSearchSessionInfo(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_GetSmlSessionHdlr(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_GetSearchConfig(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SearchActionSanity(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SearchClientSanity(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SearchConfigSanity(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr);

NAV_API_STATUS NAV_SEARCHMGR_DestroySearchHandler(NAV_INT_PAYLOAD_TYPE type,
                                            void *pParam, void *ret_handle);

NAV_API_STATUS NAV_SEARCHMGR_GetSimultSearchHdl(NAV_OPERATION_HANDLE session_index,
        NAV_USER_COOKIE user_cookie, NAV_UBYTE *s_index);

static SearchHdlrSanity NAV_FP_SearchHdlrSanity[] =
                                    {
                                        NAV_SEARCHMGR_SearchActionSanity,
                                        NAV_SEARCHMGR_SearchClientSanity,
                                        NAV_SEARCHMGR_SearchConfigSanity,
                                        NULL
                                    };


static GetSearchParamHdlr NAV_FP_GetSearchParamHdlr[] =
                                    {
                                        NAV_SEARCHMGR_GetPartialDevInfo,
                                        NAV_SEARCHMGR_GetSearchSessionInfo,
                                        NAV_SEARCHMGR_GetSmlSessionHdlr,
                                        NAV_SEARCHMGR_GetSearchConfig,
                                        NULL
                                    };

static SearchHdlr NAV_FP_SearchHdlr[] =
                                    {
                                        NAV_SEARCHMGR_GetSearchActionParam,
                                        NAV_SEARCHMGR_SearchHdlrSanity,
                                        NAV_SEARCHMGR_FrameSearchRequst,
                                        NAV_SEARCHMGR_InvokeSearchAction,
                                        NULL
                                    };

static SearchStartHdlr NAV_FP_SearchStartHdlr[] =
                                    {
                                        NAV_SEARCHMGR_GetSearchSesionParams,
                                        NAV_SEARCHMGR_SearchParamSanity,
                                        NAV_SEARCHMGR_CloneApplnRequest,
                                        NAV_SEARCHMGR_NotifySearchAction,
                                        NULL
                                    };


/************************ Search Function Definitions ************************/

/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_RemoveSimlSubSearchSesssion
 *
 *******************************************************************************/
/*!
 *  \brief    : This function resets/destroys the search sub-session using the
 *              given session handle.
 *              Search Sub-Session: Application can have 3 simultaneous search
 *              operation sessions in-progress with a single search session handle.
 *
 *  \param[in]: NAV_SEARCHMGR_SEARCH_PARAM * - Search sub-session handle
 *
 *  \return   : none
 *
 *******************************************************************************/
void NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(NAV_UBYTE l_index)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_RemoveSimlSubSearchSesssion");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "index passed is %d", index));

    if(l_index < NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS)
    {
        NAV_SEARCHMGR_SemLock();
        g_simultaneous_search[l_index].in_use = NAV_FALSE;
        g_simultaneous_search[l_index].search_callback = NULL;
        g_simultaneous_search[l_index].user_ctx = NAV_INVALID_HANDLE;
        g_simultaneous_search[l_index].session_handle = NAV_INVALID_HANDLE;
        g_simultaneous_search[l_index].parameter_bag = PARAMBAG_INVALID_HANDLE;
        g_simultaneous_search[l_index].search_request = NULL;
        g_simultaneous_search[l_index].index = NAV_INVALID_INDEX;
        NAV_SEARCHMGR_SemUnLock();

    }
}


/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_IsSessionValid
 *
 *******************************************************************************/
/*!
 *  \brief    : This function verfies whether given search session handle is valid
 *              or not valid and updates to the caller accordingly.
 *
 *  \param[in]: NAV_ULONG - search session handle
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_INVALID_PARAMS - When given session handle is invalid
 *                 NAV_STATUS_OK - When given session handle is valid i.e. exist a
 *                                 valid search session
 *******************************************************************************/
static NAV_API_STATUS NAV_SEARCHMGR_IsSessionValid(NAV_IN NAV_ULONG session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;
    NAV_USHORT nav_index;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_IsSessionValid");
    for( nav_index = 0; nav_index < NAV_MAX_SEARCH_SESSIONS; nav_index++)
    {
        if( (session_handle == l_search_session[nav_index].search_session_id) &&
                (NAV_TRUE == l_search_session[nav_index].in_use) )
        {
            status = NAV_STATUS_OK;
            break;
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Session Validity Status:%d - SessionID:0x%x",
                status, session_handle));

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_DecodeSessionHdl
 *
 ******************************************************************************/
/*!
 *     \brief This function decodes the session handle passed and returns the address of
 *              the session slot alloted.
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
        NAV_SEARCHMGR_SEARCH_PARAM **sess_hdl)
{
    NAV_UBYTE session_index = (NAV_UBYTE)s_index;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_DecodeSessionHdl");
    NAV_LOG_ENTRY();

    if( (session_index < NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS) &&
            (session_index == g_simultaneous_search[session_index].index) &&
            (NAV_TRUE == g_simultaneous_search[session_index].in_use) )
    {
        *sess_hdl = &(g_simultaneous_search[session_index]);
        status = NAV_STATUS_OK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status = %d [Session ID:%x]", status, session_index));
    NAV_LOG_EXIT();

    return status;
}


/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_SetSessionState
 *
 *******************************************************************************/
/*!
 *  \brief    : This function updates the current search session state into global
 *                search list to specified.
 *
 *  \param[in]: ULONG - search session handle
 *  \param[in]: NAV_SEARCH_STATES - new search session state
 *
 *  \return   :
 *******************************************************************************/
static NAV_SEARCHMGR_SEARCH_PARAM * NAV_SEARCHMGR_GetSubSessionInfo(NAV_ULONG session_handle)
{
    NAV_UBYTE l_index = 0;
    NAV_SEARCHMGR_SEARCH_PARAM *p_session = NULL;

    for(l_index = 0; l_index < NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS; l_index++)
    {
        if((session_handle == g_simultaneous_search[l_index].session_handle) &&
           (NAV_TRUE == g_simultaneous_search[l_index].in_use))
        {
            NAV_SEARCHMGR_SemLock();
            p_session = &(g_simultaneous_search[l_index]);
            NAV_SEARCHMGR_SemUnLock();
            break;
        }
    }
    return p_session;
}

static void NAV_SEARCHMGR_SetSubSearchSessionState(NAV_ULONG session_handle,NAV_SEARCH_STATES session_state)
{
    NAV_SEARCHMGR_SEARCH_PARAM *p_session = NULL;

    if(session_state >= NAV_SEARCH_STATE_OPR_IN_PROGRESS)
    {
        p_session = NAV_SEARCHMGR_GetSubSessionInfo(session_handle);
        if(NULL != p_session)
            p_session->session_state = session_state;
    }
}

static void NAV_SEARCHMGR_SetSearchSessionState(ULONG session_handle, NAV_SEARCH_STATES session_state)
{
    NAV_SEARCH_SESSION * p_session = NULL;
    p_session = NAV_SEARCHMGR_GetSessionInfo(session_handle);
    if(NULL != p_session)
    {
        p_session->session_state = session_state;
    }
}

void NAV_SEARCHMGR_SetSessionState (ULONG session_handle, NAV_SEARCH_STATES session_state)
{
    NAV_SEARCHMGR_SetSubSearchSessionState(session_handle, session_state);
    NAV_SEARCHMGR_SetSearchSessionState(session_handle, session_state);
}


/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_CreateSessionHandler
 *
 *******************************************************************************/
/*!
 *  \brief    : This is the Navigator task handler function for creating a new
 *              search session instance.
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG - ParamBag ID
 *  \param[in]: NAV_SearchCallBackFn - Function pointer to Application's search
 *                                     call back response function.
 *  \param[out]: NAV_OPERATION_HANDLE * - Pointer to hold new search session's
 *                                     handle
 *
 *  \return   : NAV_API_STATUS
 *                      NAV_STATUS_NOT_OK - Failed to create search session
 *                      NAV_STATUS_OK - Successfully created search session
 *******************************************************************************/
#if 1
static NAV_API_STATUS NAV_SEARCHMGR_CopyPBagInstace(PARAMBAG_PARAMETER_BAG *p_dst_pbag, PARAMBAG_PARAMETER_BAG src_pbag)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    if(PARAMBAG_INVALID_HANDLE != src_pbag)
    {
        if(PARAMBAG_STATUS_OK != PARAMBAG_API_CopyParamBag(p_dst_pbag, src_pbag))
            nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}
#else
static NAV_API_STATUS NAV_SEARCHMGR_CopyPBagInstace(PARAMBAG_PARAMETER_BAG *p_dst_pbag, PARAMBAG_PARAMETER_BAG src_pbag)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(PARAMBAG_INVALID_HANDLE != src_pbag)
    {
        if(PARAMBAG_STATUS_OK == PARAMBAG_API_CopyParamBag(p_dst_pbag, src_pbag))
            nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}
#endif
static NAV_SEARCH_SESSION * NAV_SEARCHMGR_GetFreeSession(void)
{
    NAV_SEARCH_SESSION * p_session = NULL;
    NAV_UBYTE count = 0;

    for(count = 0; count < NAV_MAX_SEARCH_SESSIONS; count++)
    {
        if(NAV_FALSE == l_search_session[count].in_use)
        {
            memset(&(l_search_session[count]), 0, sizeof(NAV_SEARCH_SESSION));
            l_search_session[count].search_session_id = count | NAV_SESSION_MASK;
            l_search_session[count].in_use = NAV_TRUE;
            p_session = &(l_search_session[count]);
            break;
        }
    }
    return p_session;
}

static NAV_API_STATUS NAV_SEARCHMGR_CreateSearchSession(NAV_OPERATION_HANDLE *session_handle,
                                                        PARAMBAG_PARAMETER_BAG pbag,
                                                        NAV_SearchCallBackFn SearchCB)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SEARCH_SESSION * p_session = NULL;

    p_session = NAV_SEARCHMGR_GetFreeSession();
    if(NULL != p_session)
    {
        *session_handle = p_session->search_session_id;
        p_session->session_parameters = pbag;
        p_session->upnp_instance = NAV_INVALID_HANDLE;  /*CQ01461654*/
        p_session->client_callbacks.search_callback = SearchCB;
        p_session->client_callbacks.getsessionproperties_callback = NULL;
        NAV_SEARCHMGR_SetSessionState(p_session->search_session_id,NAV_SEARCH_STATE_SESSION_CREATED);
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static NAV_API_STATUS  NAV_SEARCHMGR_CreateSessionHandler(NAV_OPERATION_HANDLE *session_handle,
                                                          PARAMBAG_PARAMETER_BAG pbag,
                                                          NAV_SearchCallBackFn SearchCB)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG search_pbag = NAV_INVALID_HANDLE;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_CreateSessionHandler");

    if(NAV_TRUE == NAV_IsNavigationAllowed())
    {
        if(NAV_STATUS_OK == NAV_SEARCHMGR_CopyPBagInstace(&search_pbag, pbag))
        {
            nav_status = NAV_SEARCHMGR_CreateSearchSession(session_handle, search_pbag, SearchCB);
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to Copy SearchConfig Parambag"));
        }
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_CreateSession
 *
 ******************************************************************************/
/*!
 *  \brief This is the function used to create the search session
 *
 *  \param[in]: PARAMBAG_PARAMETER_BAG - ParamBag ID
 *  \param[in]: NAV_SearchCallBackFn - Function pointer to Application's search
 *                                     call back response function.
 *  \param[out]: NAV_OPERATION_HANDLE * - Pointer to hold new search session's
 *                                     handle
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully created new search session
 *            NAV_STATUS_NOT_OK - Failed to create new search session
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_CreateSession( NAV_IN_OUT NAV_OPERATION_HANDLE *search_session_handle,
        NAV_IN     PARAMBAG_PARAMETER_BAG param_bag,
        NAV_IN     NAV_SearchCallBackFn search_CallBackFn)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_CreateSession");
    NAV_LOG_ENTRY();

    status = NAV_SEARCHMGR_CreateSessionHandler(search_session_handle, param_bag, search_CallBackFn);
    if(NAV_STATUS_OK != status)
    { /* Update application search session instance */
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to create search session:%d", status));
    }

    NAV_LOG_EXIT();

    return status;
}


/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_DestroySessionHandler
 *
 *******************************************************************************/
/*!
 *  \brief    : This is the Navigator task handler function to destroy search session
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Search session handle
 *
 *  \return   : NAV_API_STATUS
 *                      NAV_STATUS_NOT_OK - Failed to create search session
 *                      NAV_STATUS_OK - Successfully created search session
 *
 *******************************************************************************/
static NAV_BOOL NAV_SEARCHMGR_IsSearchInProgress(NAV_OPERATION_HANDLE session_handle)
{
    NAV_BOOL ret_status = NAV_FALSE;
    NAV_UBYTE count = 0;

    for(count = 0; count < NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS; count++)
    {
        if(session_handle == g_simultaneous_search[count].session_handle)
        {
            ret_status = NAV_TRUE;
            break;
        }
    }
    return ret_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_DestroySessionHandler(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SEARCH_SESSION * p_session = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_DestroySessionHandler");

    if(NAV_TRUE != NAV_SEARCHMGR_IsSearchInProgress(session_handle))
    {
        p_session = NAV_SEARCHMGR_GetSessionInfo(session_handle);
        if(NULL != p_session)
        {
            if(PARAMBAG_STATUS_OK != PARAMBAG_API_ParameterBagDestroy(p_session->session_parameters))
            {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Failed to destroy Param Bag instance"));
            }
            memset(p_session, 0, sizeof(NAV_SEARCH_SESSION));
            nav_status = NAV_STATUS_OK;
        }
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_GetSimultSearchHdl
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
NAV_API_STATUS NAV_SEARCHMGR_GetSimultSearchHdl(NAV_OPERATION_HANDLE session_index,
        NAV_USER_COOKIE user_cookie, NAV_UBYTE *s_index)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_USHORT icount = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_GetSimultSearchHdl");

    for(icount = 0; icount<NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS; icount++)
    {
        if((session_index ==  g_simultaneous_search[icount].session_handle) &&
           (user_cookie == g_simultaneous_search[icount].user_ctx) &&
           (NAV_TRUE == g_simultaneous_search[icount].in_use))
        {
            (*s_index) = g_simultaneous_search[icount].index;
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
 *  Function Name : NAV_SEARCHMGR_DestroySearchHandler
 *
 ******************************************************************************/
/*!
 *
 *  \brief This is the function used to destroy/reset the search
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Search session handle
 *  \param[in]: NAV_USER_COOKIE - request/response mapper
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully destroyed/reset browser session
 *            NAV_STATUS_NOT_OK - Failed to delete browser session
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_DestroySearchHandler(NAV_INT_PAYLOAD_TYPE type,
                                            void *pParam, void *ret_handle)
{/*ULive01302845*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    PL_NAVIGATOR_DESTROY * data_payload = NULL;
    NAV_UBYTE simult_index = 0;

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint warnings*/
    data_payload = (PL_NAVIGATOR_DESTROY *)pParam;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_DestroySearchHandler");
    NAV_LOG_ENTRY();

    if(NULL != data_payload)
    {
        if(NAV_STATUS_OK != NAV_SEARCHMGR_GetSimultSearchHdl(data_payload->session_handle, data_payload->user_ctx, &simult_index))
        {
            NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(simult_index);
        }
        else
        {
            nav_status = NAV_STATUS_NOT_OK;
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                              "No valid Search session:[0x%x]",data_payload->session_handle));
        }
    }

    NAV_LOG_EXIT();
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_DestroySearch
 *
 ******************************************************************************/
/*!
 *
 *  \brief This is the function used to destroy/reset the search
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Search session handle
 *  \param[in]: NAV_USER_COOKIE - request/response mapper
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully destroyed/reset browser session
 *            NAV_STATUS_NOT_OK - Failed to delete browser session
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_DestroySearch(NAV_OPERATION_HANDLE session_handle,
                                                                                    NAV_USER_COOKIE user_cookie)
{/*ULive01302845*/
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_COMMON_SendDestroySyncPostEvent(session_handle, user_cookie, NAV_SEARCHMGR_DestroySearchHandler);
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_DestroySession
 *
 ******************************************************************************/
/*!
 *
 *  \brief This is the function used to destroy/reset the search session
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Search session handle
 *
 *  \return  NAV_API_STATUS
 *            NAV_STATUS_OK - Successfully destroyed/reset search session
 *            NAV_STATUS_NOT_OK - Failed to delete search session
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_DestroySession(NAV_IN NAV_OPERATION_HANDLE search_session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_DestroySession");
    NAV_LOG_ENTRY();

    do /* Destroy the Search session */
    {
        /* Verify whether Valid session exist for given session handle */
        status = NAV_SEARCHMGR_IsSessionValid(search_session_handle);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "No valid session present - [ID: %ld - Status:%d]",
                        search_session_handle, status));
            break; /* Break DO-WHILE loop */
        }

        /* Call the handler function */
        status = NAV_SEARCHMGR_DestroySessionHandler(search_session_handle);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to destroy Search session - [ID: %ld - Status:%d]",
                        search_session_handle, status));
            break; /* Break DO-WHILE loop */
        }

    }while(loop_cond);

    NAV_LOG_EXIT();

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_GetSessionInfo
 *
 *******************************************************************************/
/*!
 *  \brief    : This function parses through the global search session list corresponding
 *              to given session id and returns the corresponding session information.
 *
 *  \param[in]: NAV_ULONG - Search session ID
 *
 *  \return   : NULL - No corresponding active session for given ID
 *              NAV_SEARCH_SESSION* - Pointer to Search session Information
 *******************************************************************************/
NAV_SEARCH_SESSION * NAV_SEARCHMGR_GetSessionInfo(NAV_ULONG session_handle)
{
    NAV_SEARCH_SESSION * p_session = NULL;
    NAV_USHORT l_index = 0;

    for( l_index = 0; l_index < NAV_MAX_SEARCH_SESSIONS; l_index++)
    {
        if((session_handle == l_search_session[l_index].search_session_id) &&
           (NAV_TRUE == l_search_session[l_index].in_use))
        {
            NAV_SEARCHMGR_SemLock();
            p_session = &(l_search_session[l_index]);
            NAV_SEARCHMGR_SemUnLock();
            break;
        }
    }
    return p_session;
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
static NAV_SEARCHMGR_SEARCH_PARAM * NAV_SEARCHMGR_GetFreeSubSession(NAV_SEARCHMGR_SEARCH_PARAM *psearch_param)
{
    NAV_SEARCHMGR_SEARCH_PARAM * phdlr_info = NULL;
    NAV_UBYTE l_count = 0;

    for(l_count = 0; l_count < NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS; l_count++)
    {
        if(NAV_FALSE == g_simultaneous_search[l_count].in_use)
        {
            NAV_SEARCHMGR_SemLock();
            phdlr_info = &g_simultaneous_search[l_count];
            phdlr_info->in_use = NAV_TRUE;
            phdlr_info->index = l_count;
            phdlr_info->parameter_bag = psearch_param->parameter_bag;
            phdlr_info->search_callback = psearch_param->search_callback;
            phdlr_info->search_request = psearch_param->search_request;
            phdlr_info->session_handle = psearch_param->session_handle;
            phdlr_info->session_state = NAV_SEARCH_STATE_SESSION_CREATED;
            phdlr_info->user_ctx = psearch_param->user_ctx;
            phdlr_info->result_type = NAV_ACTION_GetResultFormat(psearch_param->parameter_bag); /*ULive01723356*/
            NAV_SEARCHMGR_SemUnLock();
            break;
        }
    }
    return phdlr_info;
}

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_Searchhandler
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the Navigator handler function used to initiate the search
 *              request with the device(particular server).
 *              Ref: Application can initiate 3 simultaneous search operation requests
 *                   with single search session handle.
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Search session handle
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_OK - Successfully destroyed/reset search session
 *                 NAV_STATUS_NOT_OK - Failed to delete search session
 ******************************************************************************/
static NAV_API_STATUS NAV_SEARCHMGR_GetPartialDevInfo(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAV_COMMON_GetAggParamFromParamBag(p_param->parameter_bag,
                            NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO, &(p_hdlr->pbag_dev_info));
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_GetSearchSessionInfo(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    p_hdlr->p_session = NAV_SEARCHMGR_GetSessionInfo(p_param->session_handle);
    if(NULL != p_hdlr->p_session)
        nav_status = NAV_STATUS_OK;

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_GetSmlSessionHdlr(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    p_hdlr->p_sml_session = NAV_SEARCHMGR_GetFreeSubSession(p_param);
    if(NULL != p_hdlr->p_sml_session)
        nav_status = NAV_STATUS_OK;

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_GetSearchConfig(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAV_COMMON_GetAggParamFromParamBag(p_param->parameter_bag,
                            NAV_PARAM_TYPE_SEARCH_CONFIGURATION, &(p_hdlr->pbag_search_config));
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_GetSearchActionParam(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE count = 0;

    while((NAV_FP_GetSearchParamHdlr[count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_GetSearchParamHdlr[count](p_param, p_hdlr);
        count++;
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_SearchActionSanity(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    p_param = p_param; /*To Avoid PC Lint warnings*/

    if(NAV_TRUE == NAV_IsNavigationAllowed())
    {
        if(NAV_TRUE == NAV_IsClientRegistered(&(p_hdlr->pbag_dev_info)))
            nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}


static NAV_BOOL NAV_SEARCHMGR_IsClientCheckRequired(NAV_PARTIAL_DEVICE_INFO * p_dev_info)
{
    return NAV_Verify_Manufacturer_Type(p_dev_info->manufacturer_name);
}

static NAV_API_STATUS NAV_SEARCHMGR_ValidateApplnMemSize(NAV_SEARCHMGR_SEARCH_PARAM *p_param)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_SEARCH_REQUEST * p_request = p_param->search_request;

    if((p_request->requested_count * sizeof(NAV_OBJECT)) > p_request->application_mem.allocate_size)
       nav_status = NAV_STATUS_NOT_OK;

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_ValidateApplnMemPtr(NAV_SEARCHMGR_SEARCH_PARAM *p_param)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    if(NULL == p_param->search_request->application_mem.allocated_memory)
       nav_status = NAV_STATUS_NOT_OK;

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_SearchClientSanity(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    if(NAV_TRUE == NAV_SEARCHMGR_IsClientCheckRequired(&(p_hdlr->pbag_dev_info)))
    {
        nav_status  = NAV_SEARCHMGR_ValidateApplnMemSize(p_param);
        nav_status |= NAV_SEARCHMGR_ValidateApplnMemPtr(p_param);
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_SearchConfigSanity(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    p_param = p_param; /*To Avoid PC Lint warnings*/

    if(NAV_LANGUAGE_INVALID == p_hdlr->pbag_search_config.search_lang)
        nav_status = NAV_STATUS_NOT_OK;

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_SearchHdlrSanity(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE count = 0;

    while((NAV_FP_SearchHdlrSanity[count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_SearchHdlrSanity[count](p_param, p_hdlr);
        count++;
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FrameSearchRequst(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NAV_STATUS_OK == NAV_XML_CreateDocument(&(p_hdlr->action_doc)))
    {
        if(NAV_STATUS_OK == NAV_SEARCHMGR_CreateSearchRequest(p_param, &(p_hdlr->action_doc),(NAV_UBYTE *)NAV_UPNP_ACTION_SEARCH_STRING))
        {
            nav_status = NAV_STATUS_OK;
        }
    }
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_InvokeSearchAction(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    p_param = p_param; /*To avoid PC Lint warnings*/

    p_hdlr->action_status = NAV_WRAPPER_InvokeAction(p_hdlr->pbag_dev_info.upnp_wrap_client_handle ,
                                                     p_hdlr->pbag_dev_info.cds_service_handle,
                                                     p_hdlr->p_sml_session->index, NAV_UPNP_ACTION_SEARCH_STRING,
                                                     p_hdlr->action_doc,
                                                     (SSM_UPNP_Client_Action_cb)NAV_SEARCHMGR_UpnpCallBack);
    if(NAV_EC_SUCCESS == p_hdlr->action_status)
    {
        NAV_SEARCHMGR_SetSessionState(p_hdlr->p_session->search_session_id,NAV_SEARCH_STATE_OPR_IN_PROGRESS);
        nav_status = NAV_STATUS_OK;
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_AllocHdlrMemory(NAV_SEARCH_ACTION_HDLR ** p_action_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SEARCH_ACTION_HDLR * p_hdlr = NULL;

    p_hdlr = NAV_PORT_malloc(sizeof(NAV_SEARCH_ACTION_HDLR));
    if(NULL != p_hdlr)
    {
        memset(p_hdlr, 0, sizeof(NAV_SEARCH_ACTION_HDLR));
        (*p_action_hdlr) = p_hdlr;
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static void NAV_SEARCHMGR_UpdateActionStatus(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    NAV_SEARCH_RESPONSE search_response;
    NAV_INT32 action_status = NAV_EC_CANCELED;

    search_response.containers_returned = 0;
    search_response.items_returned = 0;
    search_response.number_returned = 0;
    search_response.total_count = 0;
    search_response.p_dlna_object = (NAV_OBJECT *)(p_param->search_request->application_mem.allocated_memory);
    search_response.mrdvr_resp_handle = NAVT_INVALID_NUM;

    if(NULL != p_hdlr)
    {
        action_status = p_hdlr->action_status;
        if(NULL != p_hdlr->p_sml_session)
        {
            NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(p_hdlr->p_sml_session->index);
        }
    }

    (void)p_param->search_callback(p_param->session_handle,(& search_response),(NAV_SEARCH_NOTIFY_TYPE)NAV_STATUS_NOT_OK,
                                   NAV_API_TYPE_SEARCH, action_status, p_param->user_ctx);

}

static void NAV_SEARCHMGR_DestroyActionHdlr(NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    if(NULL != p_hdlr)
    {
        NAV_PORT_free(p_hdlr);
    }
}

static void NAV_SEARCHMGR_DestroySearchHdlrs(NAV_SEARCHMGR_SEARCH_PARAM *p_param, NAV_SEARCH_ACTION_HDLR * p_hdlr)
{
    if(NULL != p_param)
    {
        NAV_PORT_free(p_param);
    }
    NAV_SEARCHMGR_DestroyActionHdlr(p_hdlr);
}

NAV_API_STATUS NAV_SEARCHMGR_Searchhandler(NAV_INT_PAYLOAD_TYPE type,void *pParam, void *ret_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_SEARCHMGR_SEARCH_PARAM *p_search_param = (NAV_SEARCHMGR_SEARCH_PARAM *)pParam;
    NAV_SEARCH_ACTION_HDLR * p_action_hdlr = NULL;
    NAV_UBYTE count = 0;

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle; /*To avoid PC Lint warnings*/
    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_Searchhandler");
    NAV_LOG_ENTRY();

    nav_status = NAV_SEARCHMGR_AllocHdlrMemory(&p_action_hdlr);
    while((NAV_FP_SearchHdlr[count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_SearchHdlr[count](p_search_param, p_action_hdlr);
        count++;
    }
    if(NAV_STATUS_OK != nav_status)
    {
        NAV_SEARCHMGR_UpdateActionStatus(p_search_param, p_action_hdlr);
        NAV_SEARCHMGR_DestroyClonedRequest(p_search_param->search_request);
    }

    NAV_SEARCHMGR_DestroySearchHdlrs(p_search_param, p_action_hdlr);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d [count:%d]", nav_status, count));
    NAV_LOG_EXIT();
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_Search
 *
 ******************************************************************************/
/*!
 *  \brief This is the function used to initate search operatoin.
 *
 *  \param[in]  search_session_handle    - search session handle
 *                  param_bag                    - parameter bag containing parameters for search
 *                  search_request *           - pointer to search request to sent
 *                  user_ctx                       - request/response mappaer
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_ASYNC - Successfully initiated Search operation request
 *                 NAV_STATUS_NOT_OK - Failed to initiate Search operation request
 ******************************************************************************/
static NAV_BOOL NAV_ACTION_IsDeviceTypeSupported(NAV_DEVICE_TYPE devType)
{
    NAV_BOOL ret_status = NAV_FALSE;

    if((DLNA_DMC == devType) || (DLNA_DMP == devType))
        ret_status = NAV_TRUE;

    return ret_status;
}

static NAV_API_STATUS NAV_ACTION_DoDeviceTypeSanity(PARAMBAG_PARAMETER_BAG pbag_instance)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  pbag_device_type;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_ACTION_DoDeviceTypeSanity");
    if(PARAMBAG_INVALID_HANDLE != pbag_instance)
    {
        pbag_device_type.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pbag_device_type.data_type = PARAMBAG_PARAM_DATATYPE_INT;

        pbag_status = PARAMBAG_API_GetParameter(pbag_instance, &pbag_device_type, 1);
        if((PARAMBAG_STATUS_OK == pbag_status) && (PARAMBAG_PARAMETER_VALID == pbag_device_type.validity))
        {
            if(NAV_TRUE == NAV_ACTION_IsDeviceTypeSupported((NAV_DEVICE_TYPE)pbag_device_type.data.int_value))
                nav_status = NAV_STATUS_OK;
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"nav_status:%d", nav_status));
    return nav_status;
}


static void NAV_SEARCHMGR_InitSearchInvokeHdlr(NAV_SEARCH_INVOKE_HDLR *p_hdlr,
                                    NAV_OPERATION_HANDLE search_handle, PARAMBAG_PARAMETER_BAG pbag,
                                    NAV_SEARCH_REQUEST *app_request, NAV_USER_COOKIE user_ctx)
{
    p_hdlr->search_handle = search_handle;
    p_hdlr->app_pbag = pbag;
    p_hdlr->p_app_request = app_request;
    p_hdlr->user_ctx = user_ctx;
    p_hdlr->p_session = NULL;
    p_hdlr->pbag_instance = PARAMBAG_INVALID_HANDLE;
    p_hdlr->p_search_request = NULL;
}

static NAV_API_STATUS NAV_SEARCHMGR_GetSessionPBagInstance(NAV_SEARCH_INVOKE_HDLR * p_hdlr)
{
    if(NAV_INVALID_HANDLE == p_hdlr->app_pbag)
    {
        p_hdlr->pbag_instance = p_hdlr->p_session->session_parameters;
    }
    else
    {
        p_hdlr->pbag_instance = p_hdlr->app_pbag;
    }
    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_GetSearchSesionParams(NAV_SEARCH_INVOKE_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    p_hdlr->p_session = NAV_SEARCHMGR_GetSessionInfo(p_hdlr->search_handle);
    if(NULL != p_hdlr->p_session)
    {
        nav_status = NAV_SEARCHMGR_GetSessionPBagInstance(p_hdlr);
        /*p_hdlr->p_session->upnp_instance = NAV_WRAPPER_GetClientHandle();*/
    }
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_SearchParamSanity(NAV_SEARCH_INVOKE_HDLR * p_hdlr)
{
    return NAV_ACTION_DoDeviceTypeSanity(p_hdlr->pbag_instance);
}

static NAV_API_STATUS NAV_SEARCHMGR_CloneApplnRequest(NAV_SEARCH_INVOKE_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    p_hdlr->p_search_request = NAV_PORT_malloc(sizeof(NAV_SEARCH_REQUEST));
    if(NULL != p_hdlr->p_search_request)
    {
        memcpy(p_hdlr->p_search_request, p_hdlr->p_app_request, sizeof(NAV_SEARCH_REQUEST));
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_NotifySearchAction(NAV_SEARCH_INVOKE_HDLR * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SEARCHMGR_SEARCH_PARAM *payload = NULL;
    NAV_INT_PAYLOAD msg_payload;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_NotifySearchAction");

    memset(&msg_payload, 0, sizeof(NAV_INT_PAYLOAD));

    payload = NAV_PORT_malloc(sizeof(NAV_SEARCHMGR_SEARCH_PARAM));
    if(NULL != payload)
    {
        payload->session_handle    = p_hdlr->search_handle;
        payload->parameter_bag     = p_hdlr->pbag_instance;
        payload->search_request    = p_hdlr->p_search_request;
        payload->search_callback   = p_hdlr->p_session->client_callbacks.search_callback;
        payload->user_ctx          = p_hdlr->user_ctx;

        msg_payload.type           = NAV_INT_PAYLOAD_TYPE_SEARCH;
        msg_payload.pHandler_param = (void *) payload;
        msg_payload.handler        = NAV_SEARCHMGR_Searchhandler;

        if(OS_NO_ERR == OSQEasyPost(&msg_payload, sizeof(NAV_INT_PAYLOAD), NAV_EV_QUEUE,
                                    OSGetTaskID(), NAV_TASK_ID, NAV_EV_NEW_WORK))
        {
            nav_status = NAV_STATUS_ASYNC;
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"OSQEasyPost() Failure: Navigator Browse Event post"));
            NAV_PORT_free(payload);
        }
    }
    return nav_status;
}

void NAV_SEARCHMGR_DestroyClonedRequest(NAV_SEARCH_REQUEST *p_search_request)
{
    if(NULL != p_search_request)
        NAV_PORT_free(p_search_request);
}

NAV_API_STATUS NAV_SEARCHMGR_Search(NAV_OPERATION_HANDLE search_handle, PARAMBAG_PARAMETER_BAG pbag,
                                    NAV_SEARCH_REQUEST *app_request,NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_SEARCH_INVOKE_HDLR search_hdlr = {0};
    NAV_UBYTE count = 0;

    NAV_SEARCHMGR_InitSearchInvokeHdlr(&search_hdlr, search_handle, pbag,app_request, user_ctx);
    while((NAV_FP_SearchStartHdlr[count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_SearchStartHdlr[count](&search_hdlr);
        count++;
    }

    if(NAV_STATUS_ASYNC != nav_status)
        NAV_SEARCHMGR_DestroyClonedRequest(search_hdlr.p_search_request);

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_GetSearchCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to Get Search Capabilities of the server.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_GetSearchCapabilities(NAV_OPERATION_HANDLE search_session_handle,
                                                   NAV_UBYTE *cds_ctrl_url, NAV_UBYTE *search_capabilities)
{
#if 1
    search_session_handle = search_session_handle;  /*To avoid PC Lint warnings*/
    cds_ctrl_url = cds_ctrl_url;                    /*To avoid PC Lint warnings*/
    search_capabilities = search_capabilities;      /*To avoid PC Lint warnings*/

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_GetSearchCapabilities");
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Unsupported in Navigator"));
    return NAV_STATUS_OK;
#else
    NAV_BOOL        loop_cond = NAV_FALSE;
    int             upnp_status = NAV_EC_SUCCESS;   /* Should be of type "int" only and initialize to SUCCESS */
    NAV_API_STATUS  status = NAV_STATUS_OK;
    SYSTEMUTIL_XML_Document_t upnp_action_request = NULL;
    SYSTEMUTIL_XML_Document_t RespNodePtr = NULL;
    NAV_USHORT      nav_index = 0 ;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_GetSearchCapabilities");
    NAV_LOG_ENTRY();

    search_capabilities = search_capabilities;     /* To Supress PC Lint warnings*/

    do
    {
        /* Verify whether given session handle is valid / invalid and validate Object ID*/
        for( nav_index = 0; nav_index < NAV_MAX_SEARCH_SESSIONS; nav_index++ )
        {
            if(search_session_handle == l_search_session[nav_index].search_session_id)
                break; /* Break FOR loop */
        }

        if(nav_index >= NAV_MAX_SEARCH_SESSIONS)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Received Invalid Search arguments: session handle-0x%x OR Object ID",
                            search_session_handle));

            status = NAV_STATUS_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        /* Frame elements of UPNP SetParam Request  */
        upnp_action_request = UpnpMakeAction( "GetSearchCapabilities",
                                              cds_service_type,        /* Service type */
                                              0,                       /* Nr of arguments */
                                              NULL );                  /* arguments */
        if( NULL == upnp_action_request )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                             "Failed to frame Elements of UPNP set parameter Action Request[ErrorCode:%d]",
                             upnp_status));
            status = NAV_STATUS_NOT_OK;
            break; /* Break DO-WHILE loop */
        }

        upnp_status = UpnpSendAction(l_search_session[nav_index].upnp_instance,
                                     (const char *)cds_ctrl_url,
                                     cds_service_type,
                                     NULL,
                                     upnp_action_request,
                                     &RespNodePtr);


        if( NAV_EC_SUCCESS != upnp_status )
        {/* Failed to post UPNP Action request */
             NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to build UPNP LVP request [ErrorCode:%d]",
                        upnp_status));
             status = NAV_STATUS_NOT_OK;
        }
        else
        {/* Successfully sent UPNP Action Request */

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Successfully sent UPNP SetLVP action request..."));
            status = NAV_STATUS_OK;

        }

    }while ( loop_cond );

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status 0X%X",status));

    NAV_LOG_EXIT();
    return status;
#endif
}

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_GetSortCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to Get Sort Capabilities of the server.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_GetSortCapabilities(NAV_OPERATION_HANDLE search_session_handle,
                                                 NAV_UBYTE *cds_ctrl_url, NAV_UBYTE *sort_capabilities)
{
#if 1
    search_session_handle = search_session_handle; /*To avoid PC Lint warnings*/
    cds_ctrl_url = cds_ctrl_url;                   /*To avoid PC Lint warnings*/
    sort_capabilities = sort_capabilities;         /*To avoid PC Lint warnings*/

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_GetSortCapabilities");
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Sort Unsupported in Navigator"));
    return NAV_STATUS_OK;
#else

    NAV_BOOL        loop_cond = NAV_FALSE;
    int             upnp_status = NAV_EC_SUCCESS;   /* Should be of type "int" only and initialize to SUCCESS */
    NAV_API_STATUS  status = NAV_STATUS_OK;
    SYSTEMUTIL_XML_Document_t upnp_action_request = NULL;
    SYSTEMUTIL_XML_Document_t RespNodePtr = NULL;
    NAV_USHORT      nav_index = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_GetSortCapabilities");

    sort_capabilities = sort_capabilities;     /* To Supress PC Lint warnings*/

    do
    {
        /* Verify whether given session handle is valid / invalid and validate Object ID*/
        for( nav_index = 0; nav_index < NAV_MAX_SEARCH_SESSIONS; nav_index++ )
        {
            if(search_session_handle == l_search_session[nav_index].search_session_id)
                break; /* Break FOR loop */
        }

        if(nav_index >= NAV_MAX_SEARCH_SESSIONS)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
            "Received Invalid Search arguments: session handle-0x%x OR Object ID",
            search_session_handle));

            status = NAV_STATUS_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        /* Frame elements of UPNP SetParam Request  */
        upnp_action_request = UpnpMakeAction( "GetSortCapabilities",
                                               cds_service_type,        /* Service type */
                                               0,                       /* Nr of arguments */
                                               NULL );                  /* arguments */
        if( NULL == upnp_action_request )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                             "Failed to frame Elements of UPNP set parameter Action Request[ErrorCode:%d]",
                             upnp_status));
            status = NAV_STATUS_NOT_OK;
            break; /* Break DO-WHILE loop */
        }

        upnp_status = UpnpSendAction(l_search_session[nav_index].upnp_instance,
                                     (const char *)cds_ctrl_url,
                                     cds_service_type,
                                     NULL,
                                     upnp_action_request,
                                     &RespNodePtr);


        if( NAV_EC_SUCCESS != upnp_status )
        {/* Failed to post UPNP Action request */
             NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to build UPNP LVP request [ErrorCode:%d]",
                        upnp_status));
            status = NAV_STATUS_NOT_OK;
        }
        else
        {/* Successfully sent UPNP Action Request */

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Successfully sent UPNP SetLVP action request..."));
            status = NAV_STATUS_OK;

        }

    }while ( loop_cond );

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status 0X%X",status));
    NAV_LOG_EXIT();
    return status;
#endif
}

/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_SemLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAV_SEARCHMGR_SemLock(void)
{
    NAV_UBYTE  error_flag;
    NAV_Lock(search_sync_sem, OS_NO_TIMEOUT, &error_flag);
}

/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_SemUnLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAV_SEARCHMGR_SemUnLock(void)
{
    (void)NAV_UnLock(search_sync_sem);
}

