/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name        :  core
*  Task/Module Name    :  ASR
*  File Name           :  api_voice_recog.c
*  Author              :  Anto Pradiph
*
*  Description         :  Core interface to handle session management and response management for voice recognition
*                      :
*
******************************************************************************/
/******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   apradiph  $$Date:  feb 24 2017 15:16:56  $
*
******************************************************************************/
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/


#include <stdio.h>
#include <stdint.h>

/* Gerneral includes */
#include <pthread.h>
#include "xtvtypes.h"
#include "ucos.h"
#include "ucos_ii.h"

#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"

#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "rf4cegenericrw.h"
#include "hdishim_genericrw.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "api_voice_recog.h"
#include "api_cmm.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "coretask.h"
#include "apievent.h"
#include "coredbg.h"
#include "vr_api.h"
#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "voicerecogtask.h"

/*******************************************************************************
 *  Function Name : APIStartVoiceRecognition
 *  Description   : This API is to start voice recognition
 *  Parameters    : [in] VOICE_DATA_REQUEST *request_info - request info for voice recognition
 *                  [in] VOICE_RESPONSE_CB voice_data_cbk - callback for voice response
 *                  [out] ULONG *request_id - request ID assigned to the new request
 *
 *  Returns       : OK - Success
 *                  NOT_OK - On Failure
 *                  ILLEGAL_PARAMETER - Parameter check failure.
 ******************************************************************************/
STATUS APIStartVoiceRecognition(VOICE_DATA_REQUEST  *request_info,
                                VOICE_RESPONSE_CB   voice_data_cbk,
                                ULONG               *request_id)
{
    STATUS ret_status = NOT_OK;
    VOICE_PL_START_RECOGNITION payload = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIStartVoiceRecognition","ENTRY ..!!"));

    if ((NULL == request_info) || (NULL == request_id) || (NULL == voice_data_cbk))
    {
        ret_status = ILLEGAL_PARAMETER;
        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIStartVoiceRecognition",
            "Input is NULL, request_info[%p] request_id[%p] voice_data_cbk[%p]..!!",
            request_info, request_id, voice_data_cbk));
    }
    else
    {
        payload.request_info = request_info;
        payload.voice_data_cbk = voice_data_cbk;
        GenerateVoiceRequestID(request_id);
        payload.request_id = *request_id;

        ret_status = VoiceRecognitionSendSelfEventSync(
                                            VOICE_EV_START_RECOGNITION,
                                            (void *)&payload,
                                            sizeof(VOICE_PL_START_RECOGNITION));
        VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "APIStartVoiceRecognition","status[%d] *request_id[%d]",ret_status, *request_id));
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIStartVoiceRecognition","EXIT!!!"));
    return ret_status;
}

/*******************************************************************************
 *  Function Name : APIStopVoiceRecognition
 *  Description   : This API is to stop further voice data from device
 *  Parameters    : [in] ULONG request_id - request ID of voice recognition request
 *
 *  Returns       : OK - Success
 *                  NOT_OK - On Failure
 *                  ILLEGAL_PARAMETER - Parameter check failure.
 ******************************************************************************/
STATUS APIStopVoiceRecognition(ULONG request_id)
{
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIStopVoiceRecognition","ENTRY ..!!"));

    if (VOICERECOG_INVALID_REQUEST_TAG == request_id)
    {
        ret_status = ILLEGAL_PARAMETER;
        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIStopVoiceRecognition","request_id[%d] INVALID..!!"));
    }
    else
    {
        ret_status = VoiceRecognitionSendSelfEventSync(
                                            VOICE_EV_STOP_RECOGNITION,
                                            (void *)&request_id,
                                            sizeof(request_id));
    }
    VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "APIStopVoiceRecognition","status[%d] request_id[%d]", ret_status, request_id));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIStopVoiceRecognition","EXIT!!!"));
    return ret_status;
}


/*******************************************************************************
 *  Function Name : APIGetVoiceResponse
 *  Description   : This API is to get the voice response
 *  Parameters    : [in] ULONG response_id - response ID of the voice response
 *                  [out] VOICE_DATA_RESPONSE *response - voice response data

 *  Returns       : OK - Success
 *                  NOT_OK - On Failure
 *                  ILLEGAL_PARAMETER - Parameter check failure.
 ******************************************************************************/
STATUS APIGetVoiceResponse(ULONG response_id, VOICE_DATA_RESPONSE *response)
{
    STATUS ret_status = NOT_OK;
    VOICE_PL_RESPONSE_RECOGNITION payload = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetVoiceResponse","ENTRY ..!!"));

    if ((response == NULL) || (VOICERECOG_INVALID_RESPONSE_TAG == response_id))
    {
        ret_status = ILLEGAL_PARAMETER;
        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetVoiceResponse",
            "Input is Invalid, response[%p] response_id[%d]..!!", response, response_id));
    }
    else
    {
        payload.response_id = response_id;
        payload.response = response;
        ret_status = VoiceRecognitionSendSelfEventSync(
                                            VOICE_EV_RECOGNITION_RESPONSE,
                                            (void *)&payload,
                                            sizeof(VOICE_PL_RESPONSE_RECOGNITION));
        VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "APIGetVoiceResponse",
            "status[%d] response_id[%d] response_length[%d] response_type[%d] "
            "response_status[%d]", ret_status, response_id, response->response_length,
            response->response_type, response->response_status));
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetVoiceResponse","EXIT!!!"));
    return ret_status;
}


/*******************************************************************************
 *  Function Name : APICancelVoiceRecognition
 *  Description   : This API is to cancel the exsisting voice recognition request
 *  Parameters    : [in] ULONG request_id - request ID of voice recognition request
 *
 *  Returns       : OK - Success
 *                  NOT_OK - On Failure
 *                  ILLEGAL_PARAMETER - Parameter check failure.
 ******************************************************************************/
STATUS APICancelVoiceRecognition(ULONG request_id)
{
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICancelVoiceRecognition","ENTRY ..!!"));

    if (VOICERECOG_INVALID_REQUEST_TAG == request_id)
    {
        ret_status = ILLEGAL_PARAMETER;
        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APICancelVoiceRecognition","request_id[%d] INVALID..!!"));
    }
    else
    {
        ret_status = VoiceRecognitionSendSelfEventSync(
                                            VOICE_EV_CANCEL_RECOGNITION,
                                            (void *)&request_id,
                                            sizeof(request_id));
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "APICancelVoiceRecognition","status[%d] request_id[%d]", ret_status, request_id));
    }
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICancelVoiceRecognition","EXIT!!!"));
    return ret_status;
}

