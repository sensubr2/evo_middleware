/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name          :  NovaProva
*  Task/Module Name      :  ASR
*  File Name             :  test_voice_session.c
*  Author                :  sabarinath T
*  Originated            :  04/04/2017 16:00
*
*  Description           :  All NP test cases for api_voice_recog.c
*                        :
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
#include "corehdi.h"
#include "coredbg.h"

#include "vr_api.h"
#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "voicesession.h"
#include "voicesessionmgr.h"
#include "voicerecogtask.h"
#include "voicepluginevent.h"
#include "voicesourceevent.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Mock includes */
#include "mock_vr_api.h"

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Init required api's */
        VoiceSessionInit();
        
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}


static int tear_down(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}

static void test_VoiceSessionRequestObj_CheckNullSessionObj(void)
{
    STATUS status = NOT_OK;

    status = VoiceSessionRequestObj(NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_VoiceSessionRequestObj_CheckPositive(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    status = VoiceSessionRequestObj(&session_obj);
    NP_ASSERT_EQUAL(status, OK);
}

static void test_APIStartVoiceRecognition_CheckNegative(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    status = VoiceSessionRequestObj(&session_obj);

    session_obj = NULL;

    status = VoiceSessionRequestObj(&session_obj);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_VoiceSessionGetObjByReqId_CheckNullSessionObj(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->request_id = 1;

    status = VoiceSessionGetObjByReqId(1, NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_VoiceSessionGetObjByReqId_CheckInvalidReqId(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    status = VoiceSessionGetObjByReqId(VOICERECOG_INVALID_REQUEST_TAG, &session_obj);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_VoiceSessionGetObjByReqId_CheckPositive(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->request_id = 1;

    session_obj = NULL;

    status = VoiceSessionGetObjByReqId(1, &session_obj);
    NP_ASSERT_EQUAL(status, OK);
}

static void test_VoiceSessionGetObjByReqId_CheckNegative(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->request_id = 1;

    session_obj = NULL;

    status = VoiceSessionGetObjByReqId(2, &session_obj);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_VoiceSessionGetObjByResponseId_CheckNullSessionObj(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->response_id = 1;

    status = VoiceSessionGetObjByResponseId(1, NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_VoiceSessionGetObjByResponseId_CheckInvalidReqId(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    status = VoiceSessionGetObjByResponseId(VOICERECOG_INVALID_RESPONSE_TAG, &session_obj);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_VoiceSessionGetObjByResponseId_CheckPositive(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->response_id = 1;

    session_obj = NULL;

    status = VoiceSessionGetObjByResponseId(1, &session_obj);
    NP_ASSERT_EQUAL(status, OK);
}

static void test_VoiceSessionGetObjByResponseId_CheckNegative(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->response_id = 1;

    session_obj = NULL;

    status = VoiceSessionGetObjByResponseId(2, &session_obj);
    NP_ASSERT_EQUAL(status, NOT_OK);
}


static void test_VoiceSessionGetObjByReqHandle_CheckNullSessionObj(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->request_handle = 1;

    status = VoiceSessionGetObjByReqHandle(1, NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_VoiceSessionGetObjByReqHandle_CheckInvalidReqId(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    status = VoiceSessionGetObjByReqHandle(VOICE_SESSION_INVALID_HANDLE, &session_obj);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_VoiceSessionGetObjByReqHandle_CheckPositive(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->request_handle = 1;

    session_obj = NULL;

    status = VoiceSessionGetObjByReqHandle(1, &session_obj);
    NP_ASSERT_EQUAL(status, OK);
}

static void test_VoiceSessionGetObjByReqHandle_CheckNegative(void)
{
    STATUS status = NOT_OK;
    VOICE_SESSION *session_obj = NULL;

    VoiceSessionRequestObj(&session_obj);
    session_obj->request_handle = 1;

    session_obj = NULL;

    status = VoiceSessionGetObjByReqHandle(2, &session_obj);
    NP_ASSERT_EQUAL(status, NOT_OK);
}


