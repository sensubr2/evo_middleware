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
*  File Name             :  test_voicesessionmgr.c
*  Author                :  Vasundhara Kamat
*  Originated            :  11/03/2017 16:00
*
*  Description           :  All NP test cases for api_voice_recog.c
*                        :
*
******************************************************************************/
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/


/* General includes */
#include <string.h>
#include "type.h"

/* Gerneral includes */
#include "xtvtypes.h"
#include "ucos.h"

/* Intermodule includes */
#include "coredbg.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "api_voice_recog.h"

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
#include "mock_audio_data_source.h"

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Init required api's */
        VoiceSessionInit();
        AudioDataSourceInit();
        /* Assiciate runtime mocks */
        np_mock_by_name("VR_API_ProcessResponse", &NPM_VR_API_ProcessResponse);
        np_mock_by_name("VR_API_ConnectionRequest", &NPM_VR_API_ConnectionRequest);
        np_mock_by_name("VR_API_CreateResponseHandle", &NPM_VR_API_CreateResponseHandle);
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
        np_unmock_by_name("VR_API_ProcessResponse");
        np_unmock_by_name("VR_API_ConnectionRequest");
        np_unmock_by_name("VR_API_CreateResponseHandle");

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


static void test_ActionVRResponse_InvalidSession(void)
{
    STATUS status = NOT_OK;
    VR_API_RESPONSE_CB_INFO cb_info;

    status = HandleVrPluginEvents(VOICE_EV_VR_RESPONSE,&cb_info);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_ActionVRResponse_PartialResponse(void)
{
    STATUS status = NOT_OK;
    VR_API_RESPONSE_CB_INFO cb_info = {1,1};
    VOICE_SESSION *session = NULL;
    VR_API_STATUS return_value = VR_API_STATUS_NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VR_API_HANDLE request_handle;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    VR_API_RESPONSE_PARSE_INFO response;

    /*Setup mock behavior*/
    VoiceSessionRequestObj(&session);
    session->request_handle = 1;


    return_value = VR_API_STATUS_PARTIAL_RESPONSE;
    npf_status = NPF_API_returnAlways("VR_API_ProcessResponse",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_handle = 1;
    npf_status = NPF_API_expectParamValueAlways("VR_API_ProcessResponse",
                                                &set_my_value_test_result,
                                                1,
                                                &request_handle,
                                                sizeof(request_handle));

    response.response_id = 1;
    response.response_size= 100;
    npf_status = NPF_API_setParamAlways("VR_API_ProcessResponse",
                                        2,
                                        &response,
                                        sizeof(VR_API_RESPONSE_PARSE_INFO));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleVrPluginEvents(VOICE_EV_VR_RESPONSE,&cb_info);

    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_NOT_EQUAL(session->response_id, VOICERECOG_INVALID_RESPONSE_TAG);
    NP_ASSERT_EQUAL(session->response_state, VOICE_RESPONSE_PARTIAL);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
    VoiceSessionReleaseObj(session);
}

static void test_ActionVRResponse_CompleteResponse(void)
{
    STATUS status = NOT_OK;
    VR_API_RESPONSE_CB_INFO cb_info = {1,1};
    VOICE_SESSION *session = NULL;
    VR_API_STATUS return_value = VR_API_STATUS_NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VR_API_HANDLE request_handle;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    VR_API_RESPONSE_PARSE_INFO response;

    /*Setup mock behavior*/
    VoiceSessionRequestObj(&session);
    session->request_handle = 1;
    session->callback = VoiceResponseCbk;

    return_value = VR_API_STATUS_OK;
    npf_status = NPF_API_returnAlways("VR_API_ProcessResponse",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_handle = 1;
    npf_status = NPF_API_expectParamValueAlways("VR_API_ProcessResponse",
                                                &set_my_value_test_result,
                                                1,
                                                &request_handle,
                                                sizeof(request_handle));

    response.response_id = 1;
    response.response_size= 100;
    npf_status = NPF_API_setParamAlways("VR_API_ProcessResponse",
                                        2,
                                        &response,
                                        sizeof(VR_API_RESPONSE_PARSE_INFO));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleVrPluginEvents(VOICE_EV_VR_RESPONSE,&cb_info);

    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_NOT_EQUAL(session->response_id, VOICERECOG_INVALID_RESPONSE_TAG);
    NP_ASSERT_EQUAL(session->response_state, VOICE_RESPONSE_COMPLETED);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
    VoiceSessionReleaseObj(session);
}

static void test_ActionVRResponse_ErrorResponse(void)
{
    STATUS status = NOT_OK;
    VR_API_RESPONSE_CB_INFO cb_info = {1,1};
    VOICE_SESSION *session = NULL;
    VR_API_STATUS return_value = VR_API_STATUS_NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VR_API_HANDLE request_handle;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    VR_API_RESPONSE_PARSE_INFO response;

    /*Setup mock behavior*/
    VoiceSessionRequestObj(&session);
    session->request_handle = 1;

    return_value = VR_API_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways("VR_API_ProcessResponse",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    request_handle = 1;
    npf_status = NPF_API_expectParamValueAlways("VR_API_ProcessResponse",
                                                &set_my_value_test_result,
                                                1,
                                                &request_handle,
                                                sizeof(request_handle));

    response.response_id = 1;
    response.response_size= 100;
    npf_status = NPF_API_setParamAlways("VR_API_ProcessResponse",
                                        2,
                                        &response,
                                        sizeof(VR_API_RESPONSE_PARSE_INFO));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleVrPluginEvents(VOICE_EV_VR_RESPONSE,&cb_info);

    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(session->response_id, VOICERECOG_INVALID_RESPONSE_TAG);
    NP_ASSERT_EQUAL(session->response_state, VOICE_RESPONSE_INVALID);
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
    VoiceSessionReleaseObj(session);
}

static void test_ActionVRFinalResponse_InvalidSession(void)
{
    STATUS status = NOT_OK;
    VR_API_FINAL_RESPONSE cb_info;

    status = HandleVrPluginEvents(VOICE_EV_VR_FINAL_RESPONSE,&cb_info);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_ActionVRFinalResponse_Positive(void)
{
    STATUS status = NOT_OK;
    VR_API_FINAL_RESPONSE cb_info = {1,VR_API_STATUS_OK};
    VOICE_SESSION *session = NULL;
    VR_API_STATUS return_value = VR_API_STATUS_NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VR_API_HANDLE request_handle;


    /*Setup mock behavior*/
    VoiceSessionRequestObj(&session);
    session->request_handle = 1;
    session->callback = VoiceResponseCbk;

    status = HandleVrPluginEvents(VOICE_EV_VR_FINAL_RESPONSE,&cb_info);

    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(session->session_state, VOICE_SESSION_COMPLETED);
    VoiceSessionReleaseObj(session);
}

static void test_ActionVoiceStart_InvalidSession(void)
{
    STATUS status = NOT_OK;
    ULONG request_id;

    status = HandleAudioSourceEvents(VOICE_EV_VOICE_START,&request_id);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_ActionVoiceStart_Positive(void)
{
    STATUS status = NOT_OK;
    ULONG request_id = 1;
    VOICE_SESSION *session = NULL;
    VR_API_STATUS return_value = VR_API_STATUS_NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VR_API_HANDLE request_handle = 1;
    VR_API_BUFFER_HANDLE response_handle = 1;

    /*Setup mock behavior*/
    VoiceSessionRequestObj(&session);
    session->request_id = 1;
    session->callback = VoiceResponseCbk;

    return_value = VR_API_STATUS_OK;
    npf_status = NPF_API_returnAlways("VR_API_ConnectionRequest",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways("VR_API_ConnectionRequest",
                                        2,
                                        &request_handle,
                                        sizeof(VR_API_HANDLE));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = VR_API_STATUS_OK;
    npf_status = NPF_API_returnAlways("VR_API_CreateResponseHandle",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways("VR_API_CreateResponseHandle",
                                        2,
                                        &response_handle,
                                        sizeof(VR_API_HANDLE));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    status = HandleAudioSourceEvents(VOICE_EV_VOICE_START,&request_id);

    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_NOT_EQUAL(session->request_handle, VOICERECOG_INVALID_REQUEST_TAG);
    NP_ASSERT_NOT_EQUAL(session->response_handle, VOICERECOG_INVALID_RESPONSE_TAG);
    NP_ASSERT_EQUAL(session->streaming_state, VOICE_STREAMING_INVALID);

    VoiceSessionReleaseObj(session);

}

static void test_ActionVoiceStart_SendReqFail(void)
{
    STATUS status = NOT_OK;
    ULONG request_id = 1;
    VOICE_SESSION *session = NULL;
    VR_API_STATUS return_value = VR_API_STATUS_NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VR_API_HANDLE request_handle = 1;
    VR_API_BUFFER_HANDLE response_handle = 1;

    /*Setup mock behavior*/
    VoiceSessionRequestObj(&session);
    session->request_id = 1;
    session->callback = VoiceResponseCbk;

    return_value = VR_API_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways("VR_API_ConnectionRequest",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways("VR_API_ConnectionRequest",
                                        2,
                                        &request_handle,
                                        sizeof(VR_API_HANDLE));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = VR_API_STATUS_OK;
    npf_status = NPF_API_returnAlways("VR_API_CreateResponseHandle",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways("VR_API_CreateResponseHandle",
                                        2,
                                        &response_handle,
                                        sizeof(VR_API_HANDLE));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    status = HandleAudioSourceEvents(VOICE_EV_VOICE_START,&request_id);

    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(session->response_handle, VOICERECOG_INVALID_RESPONSE_TAG);
    NP_ASSERT_EQUAL(session->streaming_state, VOICE_STREAMING_INVALID);

    VoiceSessionReleaseObj(session);

}


static void test_ActionVoiceStart_CreateRespHandleFail(void)
{
    STATUS status = NOT_OK;
    ULONG request_id = 1;
    VOICE_SESSION *session = NULL;
    VR_API_STATUS return_value = VR_API_STATUS_NOT_OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VR_API_HANDLE request_handle = 1;
    VR_API_BUFFER_HANDLE response_handle = VOICERECOG_INVALID_RESPONSE_TAG;

    /*Setup mock behavior*/
    VoiceSessionRequestObj(&session);
    session->request_id = 1;
    session->callback = VoiceResponseCbk;

    return_value = VR_API_STATUS_OK;
    npf_status = NPF_API_returnAlways("VR_API_ConnectionRequest",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways("VR_API_ConnectionRequest",
                                        2,
                                        &request_handle,
                                        sizeof(VR_API_HANDLE));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = VR_API_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways("VR_API_CreateResponseHandle",
                                        &return_value,
                                        sizeof(VR_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways("VR_API_CreateResponseHandle",
                                        2,
                                        &response_handle,
                                        sizeof(VR_API_HANDLE));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    status = HandleAudioSourceEvents(VOICE_EV_VOICE_START,&request_id);

    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_NOT_EQUAL(session->request_handle, VOICERECOG_INVALID_REQUEST_TAG);
    NP_ASSERT_EQUAL(session->response_handle, VOICERECOG_INVALID_RESPONSE_TAG);
    NP_ASSERT_EQUAL(session->streaming_state, VOICE_STREAMING_INVALID);

    VoiceSessionReleaseObj(session);

}

static void test_ActionStartVoiceRecognition_Positive(void)
{
    STATUS status = NOT_OK;
    ISO639 language = { 'e','n','g' };
    VOICE_PL_START_RECOGNITION payload = {0};
    VOICE_DATA_REQUEST  request_info = {0};
    ULONG request_id;
    STATUS return_value;
    VOICE_SESSION *session = NULL;
    VOICE_DATA_REQUEST_PARAM *request_param = NULL;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    np_mock_by_name("AudioDataSourceAttachClient", &NPM_AudioDataSourceAttachClient);

    request_info.num_params = 8;
    request_param = request_info.param = (VOICE_DATA_REQUEST_PARAM *)APIMalloc(request_info.num_params * sizeof(VOICE_DATA_REQUEST_PARAM));

    request_param->param_type = VOICE_DATA_PARAM_TYPE_PREF_LANGUAGE_MODEL;
    request_param->param_data = (void *) &language;
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_INTERIM_RESPONSE;
    request_param->param_data = (void *)1;
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_APP_NAME;
    request_param->param_data = (void *) "STB-EPG-App";
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_APP_VERSION;
    request_param->param_data = (void *) "0.0.0.000";
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_DEVICE_MODEL;
    request_param->param_data = (void *) "0xff";
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_NETWORK_TYPE;
    request_param->param_data = (void *) "Ethernet";
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_DEVICE_SUBMODEL;
    request_param->param_data = (void *) "0xff";
    request_param++;

    /*Setup mock behavior*/
    payload.request_info = &request_info;
    payload.voice_data_cbk = VoiceResponseCbk;
    GenerateVoiceRequestID(&request_id);
    payload.request_id = request_id;

    return_value = OK;
    npf_status = NPF_API_returnAlways("NPM_AudioDataSourceAttachClient",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleVrAppEvents(VOICE_EV_START_RECOGNITION,&payload);

    status = VoiceSessionGetObjByReqId(request_id, &session);

    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(strcmp( &session->request_param.app_name,(void *)"STB-EPG-App"),0);
    NP_ASSERT_EQUAL(strcmp( &session->request_param.app_version,(void *)"0.0.0.000"),0);
    NP_ASSERT_EQUAL(strcmp( &session->request_param.device_model,(void *)"0xff"),0);
    NP_ASSERT_EQUAL(strcmp( &session->request_param.network_type,(void *)"Ethernet"),0);
    NP_ASSERT_EQUAL(strcmp( &session->request_param.device_submodel,(void *)"0xff"),0);

    np_unmock_by_name("AudioDataSourceAttachClient");

    VoiceSessionReleaseObj(session);

}

static void test_ActionStartVoiceRecognition_Negative(void)
{
    STATUS status = NOT_OK;
    ISO639 language = { 'e','n','g' };
    VOICE_PL_START_RECOGNITION payload = {0};
    VOICE_DATA_REQUEST  request_info = {0};
    ULONG request_id;
    STATUS return_value;
    VOICE_SESSION *session = NULL;
    VOICE_DATA_REQUEST_PARAM *request_param = NULL;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    np_mock_by_name("AudioDataSourceAttachClient", &NPM_AudioDataSourceAttachClient);

    request_info.num_params = 8;
    request_param = request_info.param = (VOICE_DATA_REQUEST_PARAM *)APIMalloc(request_info.num_params * sizeof(VOICE_DATA_REQUEST_PARAM));

    request_param->param_type = VOICE_DATA_PARAM_TYPE_PREF_LANGUAGE_MODEL;
    request_param->param_data = (void *) &language;
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_INTERIM_RESPONSE;
    request_param->param_data = (void *)1;
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_APP_NAME;
    request_param->param_data = (void *) NULL;
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_APP_VERSION;
    request_param->param_data = (void *) NULL;
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_DEVICE_MODEL;
    request_param->param_data = (void *) NULL;
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_NETWORK_TYPE;
    request_param->param_data = (void *) NULL;
    request_param++;

    request_param->param_type = VOICE_DATA_PARAM_TYPE_DEVICE_SUBMODEL;
    request_param->param_data = (void *) NULL;
    request_param++;

    /*Setup mock behavior*/
    payload.request_info = &request_info;
    payload.voice_data_cbk = VoiceResponseCbk;
    GenerateVoiceRequestID(&request_id);
    payload.request_id = request_id;

    return_value = OK;
    npf_status = NPF_API_returnAlways("NPM_AudioDataSourceAttachClient",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleVrAppEvents(VOICE_EV_START_RECOGNITION,&payload);

    status = VoiceSessionGetObjByReqId(request_id, &session);

    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(strcmp( (void *)"STB-EPG-App",&session->request_param.app_name),1);
    NP_ASSERT_EQUAL(strcmp( (void *)"0.0.0.000",&session->request_param.app_version),1);
    NP_ASSERT_EQUAL(strcmp( (void *)"0xff",&session->request_param.device_model),1);
    NP_ASSERT_EQUAL(strcmp( (void *)"Ethernet",&session->request_param.network_type),1);
    NP_ASSERT_EQUAL(strcmp( (void *)"0xff",&session->request_param.device_submodel),1);

    np_unmock_by_name("AudioDataSourceAttachClient");

    VoiceSessionReleaseObj(session);

}

