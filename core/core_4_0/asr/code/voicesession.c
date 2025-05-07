/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    ASR
*  File Name           :    voicesession.c
*  Author              :    Vasundhara Kamat
*  Originated          :    14/03/2017 13:35:55
*
*  Description         :    Implements the session related functionality for Voice recognition
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   Mar 14 2017 15:39:58  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"

/* Intermodule includes */
#include "coredbg.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "api_voice_recog.h"

/* Intramodule includes */
#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "voicesession.h"


/* Session object pool */
static VOICE_SESSION f_voice_session_list[VOICE_MAX_NUM_REQUESTS];

/*Method to initialize the VR Engine */
static void VREngineInit(void);

static void VREngineInit(void)
{
    VR_PLUGINMGR_API_Init();
    /* Initializing the NUANCE client */
    NUANCE_Init();
}
/******************************************************************************
 *
 *  Function Name : VoiceSessionInit
 *  Description   : Initialise Voice session object
 *  Params        : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void VoiceSessionInit(void)
{
    USHORT obj_list_indx = 0;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceSessionInit","ENTRY!!!"));

    for (obj_list_indx = 0; obj_list_indx < VOICE_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        f_voice_session_list[obj_list_indx].response_len = 0;
        f_voice_session_list[obj_list_indx].in_use = FALSE;
        f_voice_session_list[obj_list_indx].session_state = VOICE_SESSION_INVALID;
        f_voice_session_list[obj_list_indx].streaming_state = VOICE_STREAMING_INVALID;
        f_voice_session_list[obj_list_indx].request_id = VOICERECOG_INVALID_REQUEST_TAG;
        f_voice_session_list[obj_list_indx].request_handle = VOICE_SESSION_INVALID_HANDLE;
        f_voice_session_list[obj_list_indx].response_id = VOICERECOG_INVALID_RESPONSE_TAG;
        f_voice_session_list[obj_list_indx].response_handle = VOICE_SESSION_INVALID_HANDLE;
        f_voice_session_list[obj_list_indx].response_state = VOICE_RESPONSE_INVALID;
        f_voice_session_list[obj_list_indx].callback = NULL;
        f_voice_session_list[obj_list_indx].src_handle = VOICE_SESSION_INVALID_HANDLE;
        f_voice_session_list[obj_list_indx].is_valid_audio = FALSE;
        memset(&f_voice_session_list[obj_list_indx].request_param, 0, sizeof(VOICE_REQUEST_INFO));
    }

    VREngineInit();

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceSessionInit","EXIT!!!"));
}


/******************************************************************************
 *
 *  Function Name : VoiceSessionRequestObj
 *  Description   : Gets the session object
 *  Params        : [IN] session_obj- session object handle
 *  Returns       : OK : success
 *                  NOT_OK : failure
 *
 ******************************************************************************/
STATUS VoiceSessionRequestObj(VOICE_SESSION **session_obj)
{
    USHORT obj_list_indx = 0;
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceSessionRequestObj","ENTRY!!!"));

    if( NULL != session_obj )
    {
        for (obj_list_indx = 0; obj_list_indx < VOICE_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if (FALSE == f_voice_session_list[obj_list_indx].in_use)
            {
                f_voice_session_list[obj_list_indx].in_use = TRUE;

                /* Get request identifier */
                *session_obj = &f_voice_session_list[obj_list_indx];
                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionGetObjByReqHandle","create Session Obj"));
                ret_status = OK;
                break;
            }
        }
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }

    if (OK != ret_status)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionRequestObj","Voice session request obj FAIL ret_status[%d]",ret_status));
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceSessionRequestObj","EXIT!!!"));

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : VoiceSessionGetObjByReqId
 *  Description   : Gets session object by session id
 *  Params        : [IN] req_id- session id
 *                  [OUT] session_obj- session object
 *  Returns       : OK : success
 *                  NOT_OK : failure
 *                  ILLEGAL_PARAMETER : wrong argument
 *
 ******************************************************************************/
STATUS VoiceSessionGetObjByReqId(ULONG req_id, VOICE_SESSION **session_obj)
{
    USHORT obj_list_indx = 0;
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceSessionGetObjByReqId","ENTRY!!!"));

    if( NULL != session_obj )
    {
        for (obj_list_indx = 0; obj_list_indx < VOICE_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if ((TRUE == f_voice_session_list[obj_list_indx].in_use) && (f_voice_session_list[obj_list_indx].request_id == req_id))
            {
                *session_obj = &f_voice_session_list[obj_list_indx];
                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionGetObjByReqHandle","Got Session Obj req_id[%d]",req_id));
                ret_status  = OK;
                break;
            }
        }
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }

    if (OK != ret_status )
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionGetObjByReqId","Voice session object not found req id [%d] ret_status[%d]",req_id,ret_status));
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceSessionGetObjByReqId","EXIT!!!"));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : VoiceSessionGetObjByResponseId
 *  Description   : Gets session object by session id
 *  Params        : [IN] response_id- session id
 *                  [OUT] session_obj- session object
 *  Returns       : OK : success
 *                  NOT_OK : failure
 *                  ILLEGAL_PARAMETER : wrong argument
 *
 ******************************************************************************/
STATUS VoiceSessionGetObjByResponseId(ULONG response_id, VOICE_SESSION **session_obj)
{
    USHORT obj_list_indx = 0;
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceSessionGetObjByResponseId","ENTRY!!!"));

    if( NULL != session_obj )
    {
        for (obj_list_indx = 0; obj_list_indx < VOICE_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if ((TRUE == f_voice_session_list[obj_list_indx].in_use) && (f_voice_session_list[obj_list_indx].response_id == response_id))
            {
                *session_obj = &f_voice_session_list[obj_list_indx];
                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionGetObjByResponseId","Got Session Obj response_id[%d]",response_id));
                ret_status  = OK;
                break;
            }
        }
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }

    if (OK != ret_status )
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionGetObjByResponseId","Voice session object not found response id[%d] ret_status[%d]",response_id,ret_status));
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceSessionGetObjByResponseId","EXIT!!!"));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : VoiceSessionGetObjByReqHandle
 *  Description   : Gets session object by request handle
 *  Params        : [IN] req_handle- request handle
 *                  [OUT] session_obj- session object
 *  Returns       : OK : success
 *                  NOT_OK : failure
 *                  ILLEGAL_PARAMETER : wrong argument
 *
 ******************************************************************************/
STATUS VoiceSessionGetObjByReqHandle(ULONG request_handle, VOICE_SESSION **session_obj)
{
    USHORT obj_list_indx = 0;
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceSessionGetObjByReqHandle","ENTRY!!!"));

    if( NULL != session_obj )
    {
        for (obj_list_indx = 0; obj_list_indx < VOICE_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if ((TRUE == f_voice_session_list[obj_list_indx].in_use) && (f_voice_session_list[obj_list_indx].request_handle == request_handle))
            {
                *session_obj = &f_voice_session_list[obj_list_indx];
                VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionGetObjByReqHandle","Got Session Obj request_handle[%d]",request_handle));
                ret_status  = OK;
                break;
            }
        }
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }

    if (OK != ret_status )
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionGetObjByReqHandle","Voice session object not found request_handle[%d] ret_status[%d]",request_handle,ret_status));
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceSessionGetObjByReqHandle","EXIT!!!"));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ReleaseCaHepcSessionObj
 *  Description   : Releases session object
 *
 *  Params        : [IN] session_obj- session handle
 *  Returns       : None
 *
 ******************************************************************************/
void VoiceSessionReleaseObj(VOICE_SESSION *session_obj)
{
    USHORT obj_list_indx = 0;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VoiceSessionReleaseObj","ENTRY!!!"));

    for (obj_list_indx = 0; obj_list_indx < VOICE_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if (session_obj == &f_voice_session_list[obj_list_indx])
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VoiceSessionReleaseObj","Voice session Released req id [%d]",session_obj->request_id));
            session_obj->response_len = 0;
            session_obj->in_use = FALSE;
            session_obj->session_state = VOICE_SESSION_INVALID;
            session_obj->streaming_state = VOICE_STREAMING_INVALID;
            session_obj->request_id = VOICERECOG_INVALID_REQUEST_TAG;
            session_obj->request_handle = VOICE_SESSION_INVALID_HANDLE;
            session_obj->response_id = VOICERECOG_INVALID_RESPONSE_TAG;
            session_obj->response_handle = VOICE_SESSION_INVALID_HANDLE;
            session_obj->response_state = VOICE_RESPONSE_INVALID;
            session_obj->callback = NULL;
            session_obj->src_handle = VOICE_SESSION_INVALID_HANDLE;
            session_obj->is_valid_audio = FALSE;
            memset(&session_obj->request_param, 0, sizeof(VOICE_REQUEST_INFO));
            break;
        }
    }

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VoiceSessionReleaseObj","EXIT!!!"));
}


