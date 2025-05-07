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
*  Project Name          :  CORE
*  Task/Module Name      :  opusvad interface
*  File Name             :  test_vad_opusadpcm.c
*  Author                :  Gaurav Sharma, Selvakumar
*  Originated            :  18/04/2017 
*
*  Description           :  File which have all the tests for vad_opusadpcm.c apis
*
*****************************************************/
/* Gerneral includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"

#include "apixdbg.h"

/* Intramodule includes */
#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"

#include "voice_detector.h"
#include "vad_internal.h"
#include "vad_opusadpcm.h"
#include "opusvad.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/*Mocked header*/
#include "mock_vad_opusadpcm.h"

/* Test Func - OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties)
   Test scenario - to check Handle argument as NULL (argument 1) and Property argument as NULL (argument 2)
*/
static void test_OPUSVADADPCM_Create_For_NULL_Handle_And_NULL_Prop(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    STATUS     status = NOT_OK;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_create", &NPM_opusvad_create);
    np_mock_by_name("opusvad_get_frame_size", &NPM_opusvad_get_frame_size);

    status = OPUSVADADPCM_Create(NULL, NULL );
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("opusvad_create");
    np_unmock_by_name("opusvad_get_frame_size");
}


/* Test Func - OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties)
   Test scenario - to check Handle argument as NULL (argument 1)
*/
static void test_OPUSVADADPCM_Create_For_NULL_Handle(void)
{
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    VAD_PROCESSOR_PROP        properties;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_create", &NPM_opusvad_create);
    np_mock_by_name("opusvad_get_frame_size", &NPM_opusvad_get_frame_size);

    status = OPUSVADADPCM_Create(NULL,&properties);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("opusvad_create");
    np_unmock_by_name("opusvad_get_frame_size");
}


/* Test Func - OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties)
   Test scenario - to check Property argument as NULL (argument 2)
*/
static void test_OPUSVADADPCM_Create_For_NULL_Prop(void)
{
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    VAD_HANDLE                 handle;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_create", &NPM_opusvad_create);
    np_mock_by_name("opusvad_get_frame_size", &NPM_opusvad_get_frame_size);

    status = OPUSVADADPCM_Create(&handle, NULL );
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("opusvad_create");
    np_unmock_by_name("opusvad_get_frame_size");
}


/* Test Func - OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties)
   Test scenario - to check proper input argument and hadnliing of errors from opusvad_create API
*/
static void test_OPUSVADADPCM_Create_opusvad_create_Fill_Error_Return_NULL(void)
{
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    VAD_HANDLE                 handle;
    VAD_PROCESSOR_PROP        properties;

    int        error;
    ULONG    opusvad_handle;
    ULONG    frame_size;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_create", &NPM_opusvad_create);
    np_mock_by_name("opusvad_get_frame_size", &NPM_opusvad_get_frame_size);

    /* Setup mock behaviour */
    opusvad_handle = 0;
    npf_status = NPF_API_returnAlways(
                        "opusvad_create",
                        &opusvad_handle,
                        sizeof(opusvad_handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    error = OPUSVAD_OPUS_ERROR;

    npf_status = NPF_API_setParamAlways(
                        "opusvad_create",
                        1,
                        &error,
                        sizeof(error));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    frame_size = 1024;
    npf_status = NPF_API_returnAlways(
                            "opusvad_get_frame_size",
                            &frame_size,
                            sizeof(frame_size));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    properties.max_size_supported = 0;
    status = OPUSVADADPCM_Create(&handle, &properties );

    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(properties.max_size_supported, 0);
    NP_ASSERT_EQUAL(handle, 0);

    np_unmock_by_name("opusvad_create");
    np_unmock_by_name("opusvad_get_frame_size");
}

/* Test Func - OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties)
   Test scenario - to check proper input argument and hadnliing of errors from opusvad_create API
*/
static void test_OPUSVADADPCM_Create_opusvad_create_Fill_OK_Return_NULL(void)
{
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    VAD_HANDLE                 handle;
    VAD_PROCESSOR_PROP        properties;

    int        error;
    ULONG    opusvad_handle;
    ULONG    frame_size;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_create", &NPM_opusvad_create);
    np_mock_by_name("opusvad_get_frame_size", &NPM_opusvad_get_frame_size);

    /* Setup mock behaviour */
    opusvad_handle = 0;
    npf_status = NPF_API_returnAlways(
                        "opusvad_create",
                        &opusvad_handle,
                        sizeof(opusvad_handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    error = OPUSVAD_OK;

    npf_status = NPF_API_setParamAlways(
                        "opusvad_create",
                        1,
                        &error,
                        sizeof(error));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    frame_size = 1024;
    npf_status = NPF_API_returnAlways(
                            "opusvad_get_frame_size",
                            &frame_size,
                            sizeof(frame_size));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    properties.max_size_supported = 0;
    status = OPUSVADADPCM_Create(&handle, &properties );

    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(properties.max_size_supported, 0);
    NP_ASSERT_EQUAL(handle, 0);

    np_unmock_by_name("opusvad_create");
    np_unmock_by_name("opusvad_get_frame_size");
}

/* Test Func - OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties)
   Test scenario - to check proper input argument and hadnliing of errors from opusvad_create API
*/
static void test_OPUSVADADPCM_Create_opusvad_create_Fill_Error_Return_Valid(void)
{
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    VAD_HANDLE                 handle;
    VAD_PROCESSOR_PROP        properties;

    int        error;
    ULONG    opusvad_handle;
    ULONG    frame_size;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_create", &NPM_opusvad_create);
    np_mock_by_name("opusvad_get_frame_size", &NPM_opusvad_get_frame_size);

    /* Setup mock behaviour */
    opusvad_handle = 1;
    npf_status = NPF_API_returnAlways(
                        "opusvad_create",
                        &opusvad_handle,
                        sizeof(opusvad_handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    error = OPUSVAD_ALLOC_FAILED;

    npf_status = NPF_API_setParamAlways(
                        "opusvad_create",
                        1,
                        &error,
                        sizeof(error));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    frame_size = 1024;
    npf_status = NPF_API_returnAlways(
                            "opusvad_get_frame_size",
                            &frame_size,
                            sizeof(frame_size));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    properties.max_size_supported = 0;
    status = OPUSVADADPCM_Create(&handle, &properties );

    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(properties.max_size_supported, 0);
    NP_ASSERT_EQUAL(handle, 0);

    np_unmock_by_name("opusvad_create");
    np_unmock_by_name("opusvad_get_frame_size");
}

/* Test Func - OPUSVADADPCM_Create(VAD_HANDLE *handle, VAD_PROCESSOR_PROP *properties)
   Test scenario - to check proper input argument and handling of errors from opusvad_create API
*/
static void test_OPUSVADADPCM_Create_opusvad_create_Fill_OK_Return_Valid(void)
{
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    VAD_HANDLE                 handle = 0;
    VAD_PROCESSOR_PROP        properties;

    int        error;
    ULONG    opusvad_handle;
    ULONG    frame_size;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_create", &NPM_opusvad_create);
    np_mock_by_name("opusvad_get_frame_size", &NPM_opusvad_get_frame_size);

    /* Setup mock behaviour */
    opusvad_handle = 0xAA;
    npf_status = NPF_API_returnAlways(
                        "opusvad_create",
                        &opusvad_handle,
                        sizeof(opusvad_handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    error = OPUSVAD_OK;

    npf_status = NPF_API_setParamAlways(
                        "opusvad_create",
                        1,
                        &error,
                        sizeof(error));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    frame_size = 1024;
    npf_status = NPF_API_returnAlways(
                            "opusvad_get_frame_size",
                            &frame_size,
                            sizeof(frame_size));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    properties.max_size_supported = 0;
    status = OPUSVADADPCM_Create(&handle, &properties );
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_NOT_EQUAL(properties.max_size_supported, 0);
    NP_ASSERT_EQUAL(handle, 0xAA);

    np_unmock_by_name("opusvad_create");
    np_unmock_by_name("opusvad_get_frame_size");
}

/* Test Func - OPUSVADADPCM_Destroy(VAD_HANDLE handle)
   Test scenario - to check Handle argument as NULL
*/
static void test_OPUSVADADPCM_Destroy_For_InValid_Handle(void)
{
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_destroy", &NPM_opusvad_destroy);

    status = OPUSVADADPCM_Destroy(VD_HANDLE_INVALID);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("opusvad_destroy");
}

/* Test Func - OPUSVADADPCM_Destroy(VAD_HANDLE handle)
   Test scenario - to check Handle as valid argument
*/
static void test_OPUSVADADPCM_Destroy_For_Valid_Handle_ReturnError(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      status = NOT_OK;
    VAD_HANDLE  handle = 0;

    ULONG       return_value = 1;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_destroy", &NPM_opusvad_destroy);

    return_value = OPUSVAD_OPUS_ERROR;
    npf_status = NPF_API_returnAlways(
                            "opusvad_destroy",
                            &return_value,
                            sizeof(return_value));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Destroy(handle);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("opusvad_destroy");
}

/* Test Func - OPUSVADADPCM_Destroy(VAD_HANDLE handle)
   Test scenario - to check Handle as valid argument
*/
static void test_OPUSVADADPCM_Destroy_For_Valid_Handle(void)
{
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    VAD_HANDLE                 handle = 1;

    ULONG                     return_value;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Associate runtime mocks */
    np_mock_by_name("opusvad_destroy", &NPM_opusvad_destroy);

    return_value = OPUSVAD_OK;
    npf_status = NPF_API_returnAlways(
                            "opusvad_destroy",
                            &return_value,
                            sizeof(return_value));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Destroy(handle);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("opusvad_destroy");
}


/**************************Test Cases for OPUSVADADPCM_Process()****************************/

/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for NULL param
*/

static void test_OPUSVADADPCM_Process_For_NULL_Param(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);


    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,NULL);
    NP_ASSERT_EQUAL(status, NOT_OK);


    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");

}

/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for NULL handle
*/

static void test_OPUSVADADPCM_Process_For_NULL_Handle(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = NULL;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 0;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);


    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_INVALID);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");

}


/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for NULL buffer
*/

static void test_OPUSVADADPCM_Process_For_NULL_Buffer(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = NULL;
    process_param.buffer_size = 0;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);


    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_INVALID);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}

/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for 0 buffer size
*/

static void test_OPUSVADADPCM_Process_For_Zero_Buffer_Size(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 0;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);


    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_INVALID);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}


/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for opusvad_process_audio_adpcm return NOT_OK
*/
static void test_OPUSVADADPCM_Process_For_opusvad_process_audio_adpcm_Return_NOT_OK(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 1;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    mock_return = 1;

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = 0;

    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_INVALID);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}


/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for opusvad_get_vad_result return NOT_OK
*/
static void test_OPUSVADADPCM_Process_For_opusvad_get_vad_result_Return_NOT_OK(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 1;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = 1;

    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = 0;

    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_INVALID);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}

/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for opusvad_get_vad_result set result as OPUSVAD_VAD_NONE
*/
static void test_OPUSVADADPCM_Process_For_opusvad_get_vad_result_Set_OPUSVAD_VAD_NONE(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 1;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OPUSVAD_VAD_NONE;
    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_INVALID);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}


/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for opusvad_get_vad_result set result as OPUSVAD_VAD_BOS
*/
static void test_OPUSVADADPCM_Process_For_opusvad_get_vad_result_Set_OPUSVAD_VAD_BOS(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 1;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OPUSVAD_VAD_BOS;
    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_BEGIN_OF_SPEECH);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}

/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for opusvad_get_vad_result set result as OPUSVAD_VAD_EOS
*/
static void test_OPUSVADADPCM_Process_For_opusvad_get_vad_result_Set_OPUSVAD_VAD_EOS(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 1;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OPUSVAD_VAD_EOS;
    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_END_OF_SPEECH);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}

/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for opusvad_get_vad_result set result as OPUSVAD_VAD_CONFIRMED
*/
static void test_OPUSVADADPCM_Process_For_opusvad_get_vad_result_Set_OPUSVAD_VAD_CONFIRMED(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 1;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OPUSVAD_VAD_CONFIRMED;
    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_CONFIRM_OF_SPEECH);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}


/* Test Func - OPUSVADADPCM_Process
   Test scenario - To check for opusvad_get_vad_result set result as invalid value
*/
static void test_OPUSVADADPCM_Process_For_opusvad_get_vad_result_Set_As_Invalid(void){
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    STATUS                  status = NOT_OK;
    VAD_HANDLE                 handle = 1;
    VAD_PROCESS_DATA_PARAM  process_param;
    int                     mock_return = 0;
    UBYTE                   buff[1] = {'1'};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Setup precondition */
    process_param.buffer = &buff;
    process_param.buffer_size = 1;
    process_param.detected_speech = VAD_INVALID;

    /* Assiciate runtime mocks */
    np_mock_by_name("opusvad_process_audio_adpcm", &NPM_opusvad_process_audio_adpcm);
    np_mock_by_name("opusvad_get_vad_result", &NPM_opusvad_get_vad_result);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "opusvad_process_audio_adpcm",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "opusvad_get_vad_result",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = 4;
    npf_status = NPF_API_setParamAlways(
                        "opusvad_get_vad_result",
                        2,
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = OPUSVADADPCM_Process(handle,&process_param);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(process_param.detected_speech, VAD_INVALID);

    np_unmock_by_name("opusvad_process_audio_adpcm");
    np_unmock_by_name("opusvad_get_vad_result");
}

