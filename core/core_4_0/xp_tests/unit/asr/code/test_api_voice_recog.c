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
*  File Name             :  test_api_voice_recog.c
*  Author                :  Vasundhara Kamat
*  Originated            :  11/03/2017 16:00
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
#include "apievent.h"
#include "coredbg.h"
#include "vr_api.h"
#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "voicerecogtask.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Mock includes */
#include "mock_ucos_opt.h"

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Init required api's */

        /* Assiciate runtime mocks */
        np_mock_by_name("OSQEasyPostSyncTimeout", &NPM_OSQEasyPostSyncTimeout);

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
        /* Unmock the function runtime */
        np_unmock_by_name("OSQEasyPostSyncTimeout");

        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}

static void VoiceResponseCbk(ULONG request_id, VOICE_RESPONSE *response)
{

}

static void test_APIStartVoiceRecognition_CheckNullForRequestInfo(void)
{
    STATUS status = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;

    status = APIStartVoiceRecognition(NULL, VoiceResponseCbk, &request_id);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_APIStartVoiceRecognition_CheckNullForRequestCb(void)
{
    STATUS status = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    VOICE_DATA_REQUEST request_info = {0};

    status = APIStartVoiceRecognition(&request_info, NULL, &request_id);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_APIStartVoiceRecognition_CheckNullForRequestID(void)
{
    STATUS status = NOT_OK;
    VOICE_DATA_REQUEST request_info = {0};

    status = APIStartVoiceRecognition(&request_info, VoiceResponseCbk, NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


static void test_APIStartVoiceRecognition_CheckPositive(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    VOICE_DATA_REQUEST request_info = {0};
    VOICE_PL_START_RECOGNITION payload = {0};
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.request_info = &request_info;
    payload.request_id = 1;
    payload.voice_data_cbk = VoiceResponseCbk;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &payload,
                                                sizeof(VOICE_PL_START_RECOGNITION));

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIStartVoiceRecognition(&request_info, VoiceResponseCbk, &request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_NOT_EQUAL(request_id, VOICERECOG_INVALID_REQUEST_TAG);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}


static void test_APIStartVoiceRecognition_CheckNegative(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    VOICE_DATA_REQUEST request_info = {0};
    VOICE_PL_START_RECOGNITION payload = {0};
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.request_info = &request_info;
    payload.request_id = 1;
    payload.voice_data_cbk = VoiceResponseCbk;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &payload,
                                                sizeof(VOICE_PL_START_RECOGNITION));
    returned_payload.status = NOT_OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIStartVoiceRecognition(&request_info, VoiceResponseCbk, &request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_NOT_EQUAL(request_id, VOICERECOG_INVALID_REQUEST_TAG);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_APIStartVoiceRecognition_CheckMsgPostFail(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    VOICE_DATA_REQUEST request_info = {0};
    VOICE_PL_START_RECOGNITION payload = {0};
    RDA_PL_SYNC_RETURN returned_payload = {0};
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;

    /* Setup mock behaviour */
    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.request_info = &request_info;
    payload.request_id = 1;
    payload.voice_data_cbk = VoiceResponseCbk;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &payload,
                                                sizeof(VOICE_PL_START_RECOGNITION));
    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIStartVoiceRecognition(&request_info, VoiceResponseCbk, &request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_NOT_EQUAL(request_id, VOICERECOG_INVALID_REQUEST_TAG);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}


static void test_APIStopVoiceRecognition_CheckInvalidReqId(void)
{
    STATUS status = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;

    status = APIStopVoiceRecognition(request_id);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


static void test_APIStopVoiceRecognition_CheckPositive(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_id = 1;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &request_id,
                                                sizeof(request_id));

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIStopVoiceRecognition(request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}


static void test_APIStopVoiceRecognition_CheckNegative(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_id = 1;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &request_id,
                                                sizeof(request_id));

    returned_payload.status = NOT_OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIStopVoiceRecognition(request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_APIStopVoiceRecognition_CheckPostFail(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_id = 1;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &request_id,
                                                sizeof(request_id));

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIStopVoiceRecognition(request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_APIGetVoiceResponse_CheckInvalidResponseId(void)
{
    STATUS status = NOT_OK;
    ULONG response_id = VOICERECOG_INVALID_RESPONSE_TAG;
    VOICE_DATA_RESPONSE response;

    status = APIGetVoiceResponse(response_id, &response);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_APIGetVoiceResponse_CheckNullResponse(void)
{
    STATUS status = NOT_OK;
    ULONG response_id = 1;
    VOICE_DATA_RESPONSE response;

    status = APIGetVoiceResponse(response_id, NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_APIGetVoiceResponse_CheckPostive(void)
{
    ULONG response_id = 1;
    VOICE_DATA_RESPONSE response;
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    VOICE_PL_RESPONSE_RECOGNITION payload = {0};;

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.response_id = response_id;
    payload.response = &response;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &payload,
                                                sizeof(VOICE_PL_RESPONSE_RECOGNITION));

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIGetVoiceResponse(response_id, &response);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_APIGetVoiceResponse_CheckNegative(void)
{
    ULONG response_id = 1;
    VOICE_DATA_RESPONSE response;
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    VOICE_PL_RESPONSE_RECOGNITION payload = {0};;

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.response_id = response_id;
    payload.response = &response;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &payload,
                                                sizeof(VOICE_PL_RESPONSE_RECOGNITION));

    returned_payload.status = NOT_OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIGetVoiceResponse(response_id, &response);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_APIGetVoiceResponse_CheckPostFail(void)
{
    ULONG response_id = 1;
    VOICE_DATA_RESPONSE response;
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    VOICE_PL_RESPONSE_RECOGNITION payload = {0};;

    /* Setup mock behaviour */
    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.response_id = response_id;
    payload.response = &response;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &payload,
                                                sizeof(VOICE_PL_RESPONSE_RECOGNITION));

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIGetVoiceResponse(response_id, &response);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_APICancelVoiceRecognition_CheckInvalidReqId(void)
{
    STATUS status = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;

    status = APICancelVoiceRecognition(request_id);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}

static void test_APICancelVoiceRecognition_CheckPositive(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_id = 1;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &request_id,
                                                sizeof(request_id));

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APICancelVoiceRecognition(request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);

}


static void test_APICancelVoiceRecognition_CheckNegative(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_id = 1;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &request_id,
                                                sizeof(request_id));

    returned_payload.status = NOT_OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APICancelVoiceRecognition(request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_APICancelVoiceRecognition_CheckPostFail(void)
{
    STATUS status = NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    ULONG request_id = VOICERECOG_INVALID_REQUEST_TAG;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    RDA_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_id = 1;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &request_id,
                                                sizeof(request_id));

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(RDA_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APICancelVoiceRecognition(request_id);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

