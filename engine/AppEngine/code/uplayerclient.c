/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  unified player related interfaces                   *
*  File Name           :  uplayerclient.c                                     *
*  Author              :  Guruprasad Jois                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Unified Player           *
*                                                                             *
*                      :                                                      *
******************************************************************************/

/* XTV includes */
#include "xtv1_037.h"
#include "uplayer.h"

/* Core includes */
#include "type.h"
#include "apitype.h"
#include "apicontext.h"

/* AppEngine */
#include "uplayerclient.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_UPLAYER_CLIENT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

STATUS UPLAYERCLIENT_StartSession(_in_ PLAYER_SESSION_START_PARAM *start_param,
    _out_ PLAYER_SESSION_HANDLE *session_handle)
{
    STATUS status = PLAYER_STATUS_ERROR;

    if ( (start_param->content_id == NULL) || (start_param->context_id == CONTEXT_ID_INVALID) )
    {
        EPGE_ERROR_DBG(("UPLAYERCLIENT_StartSession: Input param validation failed"));
        return status;
    }
    status = PLAYER_StartSession(*start_param, session_handle);

    EPGE_DBG(("UPLAYERCLIENT_StartSession status = %d", status));
    return status;
}

STATUS UPLAYERCLIENT_StopSession(_in_ PLAYER_SESSION_HANDLE session_handle,
    _in_ PLAYER_ERROR_REASON stop_reason)
{
    STATUS status = PLAYER_STATUS_ERROR;

    if (session_handle != ILLEGAL_SESSION_HANDLE)
    {
        status = PLAYER_StopSession(session_handle, PLAYER_STOP_MODE_DEFAULT, stop_reason);
    }

    EPGE_DBG(("UPLAYERCLIENT_StopSession status = %d", status));
    return status;
}

