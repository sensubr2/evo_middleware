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
*  Task/Module Name    :  Audio Data Source  core interface
*  File Name           :  test_audio_data_source.c
*  Author              :  Gaurav Sharma
*
*  Description         :  Unit Tests for Core interface to handle audio devices which act as data source for clients
*                      :
*
******************************************************************************/



/* Gerneral includes */
#include <pthread.h>
#include "ucos.h"
#include "ucos_ii.h"
#include "type.h"


/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "api_voice_recog.h"

#include "apixdbg.h"

/* Intramodule includes */
#include "coretask.h"
#include "apievent.h"
#include "coredbg.h"

#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "voicerecogtask.h"
#include "voicesourceevent.h"
#include "apirtc.h"
#include "rtc.h"
#include "voice_detector.h"
#include "audio_data_source_priv.h"
#include "audio_dev_interface.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/*Mocked header*/
#include "mock_ucos_opt.h"
#include "mock_audio_data_source.h"
#include "mock_opusvad.h"

extern STATUS SetAudioDataSourceInfo(USHORT index, AUDIO_DATA_SOURCE_INFO * info);
extern AUDIO_DATA_SOURCE_INFO * GetAudioDataSourceInfo(USHORT index);


/********************* Mocked Callback functions*********************************/

STATUS Mock_Callback_OK(USHORT event, ULONG client_id, void * data){
    return OK;
}

STATUS Mock_Callback_NOT_OK(USHORT event, ULONG client_id, void * data){
    return NOT_OK;
}


/**************************Test Cases for AudioDataBufferRequest()****************************/

/* Test Func - AudioDataBufferRequest
   Test scenario - To check for NULL client_info
*/

static void test_AudioDataBufferRequest_For_NULL_Client_Info(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                     voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 0;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(NULL,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/* Test Func - AudioDataBufferRequest
   Test scenario - To check for NULL voice_data buffer
*/

static void test_AudioDataBufferRequest_For_NULL_Voice_Data_Buffer(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 0;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff;

    /*Setting up precondition*/
    buff.read_offset = 10*1020;
    buff.write_offset = 10*1021;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_EMPTY;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,NULL,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}


/* Test Func - AudioDataBufferRequest
   Test scenario - To check when client_info has NULL buffer
*/

static void test_AudioDataBufferRequest_For_NULL_Client_Info_Buffer(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 0;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;

    /*Setting up precondition*/
    client_info.buffer = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/* Test Func - AudioDataBufferRequest
   Test scenario - To check when client_info buffer read_offset is equal to write_buffer
                    and client_info buffer data source is AUDIO_DATA_SOURCE_STATE_EMPTY
                    and client info buffer data accept if TRUE
*/
static void test_AudioDataBufferRequest_For_Buffer_State_Empty_test_1(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 0;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff;


    /*Setting up precondition*/
    buff.read_offset = 10*1024;
    buff.write_offset = 10*1024;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_EMPTY;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_EMPTY);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_EMPTY);
    NP_ASSERT_EQUAL(voice_data_length,0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}


/* Test Func - AudioDataBufferRequest
   Test scenario - To check when client_info buffer read_offset is equal to write_buffer
                    and client_info buffer data source is AUDIO_DATA_SOURCE_STATE_EMPTY
                    and client info buffer data accept if FALSE
*/

static void test_AudioDataBufferRequest_For_Buffer_State_Empty_test_2(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 0;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff;


    /*Setting up precondition*/
    buff.read_offset = 10*1024;
    buff.write_offset = 10*1024;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_EMPTY;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer = &buff;
    client_info.accept_data = FALSE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client_info buffer read_offset is equal to write_buffer
                    2. client_info buffer data source is not AUDIO_DATA_SOURCE_STATE_EMPTY
                    3. client info buffer data accept if not FALSE
                    4. voice data length is 0
                    5. client info buffer read offset is smaller AUDIO_DATA_BUFFER_MAX
*/

static void test_AudioDataBufferRequest_Read_Offset_Equal_Write_Offset_test_1(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX];
    USHORT                    voice_data_length = 0;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff;


    /*Setting up precondition*/
    buff.read_offset = 10*1024;
    buff.write_offset = 10*1024;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,0);
    NP_ASSERT_EQUAL(buff.read_offset,10*1024);
    NP_ASSERT_NOT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[buff.read_offset]),AUDIO_DATA_BUFFER_MAX-buff.read_offset),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client_info buffer read_offset is equal to write_buffer
                    2. client_info buffer data source is not AUDIO_DATA_SOURCE_STATE_EMPTY
                    3. client info buffer data accept if not FALSE
                    4. voice data length is not 0
                    5. client info buffer read offset+voice_data_length is smaller AUDIO_DATA_BUFFER_MAX
*/


static void test_AudioDataBufferRequest_Read_Offset_Equal_Write_Offset_test_2(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 4;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};


    /*Setting up precondition*/
    buff.read_offset = 10*1024;
    buff.write_offset = 10*1024;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,4);
    NP_ASSERT_EQUAL(buff.read_offset,10244);
    NP_ASSERT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[buff.read_offset]),voice_data_length),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client_info buffer read_offset is equal to write_buffer
                    2. client_info buffer data source is not AUDIO_DATA_SOURCE_STATE_EMPTY
                    3. client info buffer data accept if not FALSE
                    4. voice data length is not 0
                    5. client info buffer read offset+voice_data_length is greater than AUDIO_DATA_BUFFER_MAX
*/

static void test_AudioDataBufferRequest_Read_Offset_Equal_Write_Offset_test_3(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 11*1024;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};
    USHORT                    temp_offset=0;


    /*Setting up precondition*/
    buff.read_offset       = 10*1024;
    buff.write_offset      = 10*1024;
    temp_offset            = buff.read_offset;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer      = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,11*1024);
    NP_ASSERT_EQUAL(buff.read_offset,1024);
    NP_ASSERT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[temp_offset]),AUDIO_DATA_BUFFER_MAX-temp_offset),0);
    NP_ASSERT_EQUAL(memcmp( &(voice_data[AUDIO_DATA_BUFFER_MAX-temp_offset]),(void *)&(buff.data[0]),voice_data_length-(AUDIO_DATA_BUFFER_MAX-temp_offset)),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}


/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client_info buffer read_offset is smaller than write_buffer
                    2. client info buffer read offset+voice_data_length is smaller than buffer write offset
*/

static void test_AudioDataBufferRequest_Read_Offset_Smaller_Than_Write_Offset_test_1(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 1024;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};
    USHORT                    temp_offset=0;


    /*Setting up precondition*/
    buff.read_offset       = 8*1024;
    buff.write_offset      = 10*1024;
    temp_offset            = buff.read_offset;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer      = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,1024);
    NP_ASSERT_EQUAL(buff.read_offset,9*1024);
    NP_ASSERT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[temp_offset]),buff.read_offset-temp_offset),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}


/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client_info buffer read_offset is smaller than write_buffer
                    2. client info buffer data accept is FALSE
                    3. client info buffer read offset is smaller than buffer write offset
*/

static void test_AudioDataBufferRequest_Read_Offset_Smaller_Than_Write_Offset_test_2(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length =3*1024;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};
    USHORT                    temp_offset=0;


    /*Setting up precondition*/
    buff.read_offset       = 8*1024;
    buff.write_offset      = 10*1024;
    temp_offset            = buff.read_offset;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer      = &buff;
    client_info.accept_data = FALSE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,2*1024);
    NP_ASSERT_EQUAL(buff.read_offset,10*1024);
    NP_ASSERT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[temp_offset]),buff.read_offset-temp_offset),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client_info buffer read_offset is smaller than write_buffer
                    2. client info buffer data accept is not FALSE
*/

static void test_AudioDataBufferRequest_Read_Offset_Smaller_Than_Write_Offset_test_3(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length =3*1024;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};
    USHORT                    temp_offset=0;


    /*Setting up precondition*/
    buff.read_offset       = 8*1024;
    buff.write_offset      = 10*1024;
    temp_offset            = buff.read_offset;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer      = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_EMPTY);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_EMPTY);
    NP_ASSERT_EQUAL(voice_data_length,0);
    NP_ASSERT_EQUAL(buff.read_offset,8*1024);
    NP_ASSERT_NOT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[temp_offset]),buff.write_offset-buff.read_offset),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client info buffer read offset is greater than buffer write offset
                    2. client info buffer read offset+voice_data_length is smaller than AUDIO_DATA_BUFFER_MAX
*/

static void test_AudioDataBufferRequest_Read_Offset_Smaller_Than_Write_Offset_test_4(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 4;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};


    /*Setting up precondition*/
    buff.read_offset = 10*1024;
    buff.write_offset = 9*1024;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,4);
    NP_ASSERT_EQUAL(buff.read_offset,10244);
    NP_ASSERT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[buff.read_offset]),voice_data_length),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}
/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client info buffer read offset is greater than buffer write offset
                    2. client info buffer read offset+voice_data_length is greater than AUDIO_DATA_BUFFER_MAX
                    3. wrap aroung is smaller than client info buffer write offset
*/
static void test_AudioDataBufferRequest_Read_Offset_Greater_Than_Write_Offset_test_5(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 11*1024;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};
    USHORT                    temp_offset=0;


    /*Setting up precondition*/
    buff.read_offset       = 10*1024;
    buff.write_offset      = 9*1024;
    temp_offset            = buff.read_offset;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer      = &buff;
    client_info.accept_data = FALSE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,11*1024);
    NP_ASSERT_EQUAL(buff.read_offset,1024);
    NP_ASSERT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[temp_offset]),AUDIO_DATA_BUFFER_MAX-temp_offset),0);
    NP_ASSERT_EQUAL(memcmp( &(voice_data[AUDIO_DATA_BUFFER_MAX-temp_offset]),(void *)&(buff.data[0]),voice_data_length-(AUDIO_DATA_BUFFER_MAX-temp_offset)),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client info buffer read offset is greater than buffer write offset
                    2. client info buffer read offset+voice_data_length is greater than AUDIO_DATA_BUFFER_MAX
                    3. wrap aroung is greater than client info buffer write offset
                    4. client info buffer data accept is FALSE
*/
static void test_AudioDataBufferRequest_Read_Offset_Greater_Than_Write_Offset_test_6(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 11*1024;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};
    USHORT                    temp_offset=0;


    /*Setting up precondition*/
    buff.read_offset       = 10*1024;
    buff.write_offset      = 512;
    temp_offset            = buff.read_offset;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer      = &buff;
    client_info.accept_data = FALSE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_COMPLETED);
    NP_ASSERT_EQUAL(voice_data_length,10*1024+512);
    NP_ASSERT_EQUAL(buff.read_offset,512);
    NP_ASSERT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[temp_offset]),AUDIO_DATA_BUFFER_MAX-temp_offset),0);
    NP_ASSERT_EQUAL(memcmp( &(voice_data[AUDIO_DATA_BUFFER_MAX-temp_offset]),(void *)&(buff.data[0]),buff.write_offset),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}


/* Test Func - AudioDataBufferRequest
   Test scenario - To check when
                    1. client info buffer read offset is greater than buffer write offset
                    2. client info buffer read offset+voice_data_length is greater than AUDIO_DATA_BUFFER_MAX
                    3. wrap aroung is greater than client info buffer write offset
                    4. client info buffer data accept is TRUE
*/
static void test_AudioDataBufferRequest_Read_Offset_Greater_Than_Write_Offset_test_7(){

    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    CLIENT_INFO               client_info = {0};
    UBYTE                       voice_data[AUDIO_DATA_BUFFER_MAX] = {0};
    USHORT                    voice_data_length = 11*1024;
    AUDIO_DATA_SOURCE_STATE   state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buff= {0};
    USHORT                    temp_offset=0;


    /*Setting up precondition*/
    buff.read_offset       = 10*1024;
    buff.write_offset      = 512;
    temp_offset            = buff.read_offset;
    buff.data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
    memset(buff.data,'1',AUDIO_DATA_BUFFER_MAX);
    memset(voice_data,'0',AUDIO_DATA_BUFFER_MAX);
    client_info.buffer      = &buff;
    client_info.accept_data = TRUE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    status = AudioDataBufferRequest(&client_info,&voice_data,&voice_data_length,&state);
    NP_ASSERT_EQUAL(status, OK);

    NP_ASSERT_EQUAL(state,AUDIO_DATA_SOURCE_STATE_EMPTY);
    NP_ASSERT_EQUAL(buff.data_source_state,AUDIO_DATA_SOURCE_STATE_EMPTY);
    NP_ASSERT_EQUAL(voice_data_length,0);
    NP_ASSERT_EQUAL(buff.read_offset,10*1024);
    NP_ASSERT_NOT_EQUAL(memcmp( &voice_data,(void *)&(buff.data[temp_offset]),AUDIO_DATA_BUFFER_MAX-temp_offset),0);
    NP_ASSERT_NOT_EQUAL(memcmp( &(voice_data[AUDIO_DATA_BUFFER_MAX-temp_offset]),(void *)&(buff.data[0]),buff.write_offset),0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}


/**************************Test Cases for AudioDataSourceAttachClient()****************************/

/* Test Func - AudioDataSourceAttachClient
   Test scenario - To check for NULL Handle
*/

static void test_AudioDataSourceAttachClient_For_NULL_Handle(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_CB      callback = Mock_Callback_OK;
    AUDIO_DEVICE_TYPE         dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    ULONG                      client_id = 1;
    ULONG                      mock_handle_set = 11;
    ULONG                      mock_handle = 112;
    AUDIO_DATA_SOURCE_INFO    client_info_set = {0};
    AUDIO_DATA_SOURCE_INFO    *client_info_recieved = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/

    //resetting the client info
    client_info_set.client_info[0].buffer             = NULL;
    client_info_set.client_info[0].accept_data      = FALSE;
    client_info_set.client_info[0].client_id        = CLIENT_ID_INVALID;
    client_info_set.client_info[0].handle           = CLIENT_HANDLE_INVALID;
    client_info_set.client_info[0].callback         = NULL;

    status = SetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE,&client_info_set);
    NP_ASSERT_EQUAL(status, OK);


    /* Assiciate runtime mocks */
    np_mock_by_name("GenerateClientHandle", &NPM_GenerateClientHandle);
    np_mock_by_name("VAD_CreateSession", &NPM_VAD_CreateSession);

    /* Setup mock behaviour */
    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_CreateSession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_setParamAlways(
                        "GenerateClientHandle",
                        1,
                        &mock_handle_set,
                        sizeof(mock_handle_set));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_handle = 112;

    status = AudioDataSourceAttachClient(dev_type,client_id,callback,NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    /*audio data source details stored should not change*/
    client_info_recieved = GetAudioDataSourceInfo(0);
    NP_ASSERT_NOT_NULL(client_info_recieved);
    NP_ASSERT_NULL(client_info_recieved->client_info[0].buffer);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].accept_data,FALSE);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].client_id, CLIENT_ID_INVALID);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].handle, CLIENT_HANDLE_INVALID);
    NP_ASSERT_NULL(client_info_recieved->client_info[0].callback);

    np_unmock_by_name("GenerateClientHandle");
    np_unmock_by_name("VAD_CreateSession");
}

/* Test Func - AudioDataSourceAttachClient
   Test scenario - To check for NULL callback
*/
static void test_AudioDataSourceAttachClient_For_NULL_Callback(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_CB      callback = NULL;
    AUDIO_DEVICE_TYPE         dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    ULONG                      client_id = 1;
    ULONG                      mock_handle = 11;
    ULONG                      mock_handle_set = 112;
    AUDIO_DATA_SOURCE_INFO    client_info_set = {0};
    AUDIO_DATA_SOURCE_INFO    *client_info_recieved = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/

    //resetting the client info
    client_info_set.client_info[0].buffer           = NULL;
    client_info_set.client_info[0].accept_data      = FALSE;
    client_info_set.client_info[0].client_id        = CLIENT_ID_INVALID;
    client_info_set.client_info[0].handle           = CLIENT_HANDLE_INVALID;
    client_info_set.client_info[0].callback         = NULL;

    status = SetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE,&client_info_set);
    NP_ASSERT_EQUAL(status, OK);


    /* Assiciate runtime mocks */
    np_mock_by_name("GenerateClientHandle", &NPM_GenerateClientHandle);
    np_mock_by_name("VAD_CreateSession", &NPM_VAD_CreateSession);

    /* Setup mock behaviour */
    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_CreateSession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_setParamAlways(
                        "GenerateClientHandle",
                        1,
                        &mock_handle_set,
                        sizeof(mock_handle_set));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_handle = 112;

    status = AudioDataSourceAttachClient(dev_type,client_id,NULL,&mock_handle);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    /*audio data source details stored should not change*/
    client_info_recieved = GetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE);
    NP_ASSERT_NOT_NULL(client_info_recieved);
    NP_ASSERT_NULL(client_info_recieved->client_info[0].buffer);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].accept_data, FALSE);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].client_id, CLIENT_ID_INVALID);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].handle, CLIENT_HANDLE_INVALID);
    NP_ASSERT_NULL(client_info_recieved->client_info[0].callback);

    /*handle passed into the function should not change*/
    NP_ASSERT_EQUAL(mock_handle,112);

    np_unmock_by_name("GenerateClientHandle");
    np_unmock_by_name("VAD_CreateSession");
}


/* Test Func - AudioDataSourceAttachClient
   Test scenario - To check for Invalid Device Type
*/
static void test_AudioDataSourceAttachClient_For_Invalid_Device_Type(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_CB      callback = Mock_Callback_OK;
    AUDIO_DEVICE_TYPE         dev_type = 100;
    ULONG                      client_id = 1;
    ULONG                      mock_handle = 112;
    ULONG                      mock_handle_set = 11;
    AUDIO_DATA_SOURCE_INFO    client_info_set = {0};
    AUDIO_DATA_SOURCE_INFO    *client_info_recieved = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/

    //resetting the client info
    client_info_set.client_info[0].buffer             = NULL;
    client_info_set.client_info[0].accept_data      = FALSE;
    client_info_set.client_info[0].client_id        = CLIENT_ID_INVALID;
    client_info_set.client_info[0].handle           = CLIENT_HANDLE_INVALID;
    client_info_set.client_info[0].callback         = NULL;

    status = SetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE,&client_info_set);
    NP_ASSERT_EQUAL(status, OK);


    /* Assiciate runtime mocks */
    np_mock_by_name("GenerateClientHandle", &NPM_GenerateClientHandle);
    np_mock_by_name("VAD_CreateSession", &NPM_VAD_CreateSession);

    /* Setup mock behaviour */
    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_CreateSession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_setParamAlways(
                        "GenerateClientHandle",
                        1,
                        &mock_handle_set,
                        sizeof(mock_handle_set));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_handle = 112;

    status = AudioDataSourceAttachClient(dev_type,client_id,callback,&mock_handle);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    /*audio data source details stored should not change*/
    client_info_recieved = GetAudioDataSourceInfo(0);
    NP_ASSERT_NOT_NULL(client_info_recieved);
    NP_ASSERT_NULL(client_info_recieved->client_info[0].buffer);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].accept_data,FALSE);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].client_id, CLIENT_ID_INVALID);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].handle, CLIENT_HANDLE_INVALID);
    NP_ASSERT_NULL(client_info_recieved->client_info[0].callback);

    /*handle passed into the function should not change*/
    NP_ASSERT_EQUAL(mock_handle,112);

    np_unmock_by_name("GenerateClientHandle");
    np_unmock_by_name("VAD_CreateSession");
}



/* Test Func - AudioDataSourceAttachClient
   Test scenario - To check for VAD_CreateSession Failed
*/
static void test_AudioDataSourceAttachClient_For_VAD_CreateSession_NOT_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_CB      callback = Mock_Callback_OK;
    AUDIO_DEVICE_TYPE         dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    ULONG                      client_id = 1;
    ULONG                      mock_handle = 112;
    ULONG                      mock_handle_set = 11;
    AUDIO_DATA_SOURCE_INFO    client_info_set = {0};
    AUDIO_DATA_SOURCE_INFO    *client_info_recieved = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/

    //resetting the client info
    client_info_set.client_info[0].buffer             = NULL;
    client_info_set.client_info[0].accept_data      = FALSE;
    client_info_set.client_info[0].client_id        = CLIENT_ID_INVALID;
    client_info_set.client_info[0].handle           = CLIENT_HANDLE_INVALID;
    client_info_set.client_info[0].callback         = NULL;

    status = SetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE,&client_info_set);
    NP_ASSERT_EQUAL(status, OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GenerateClientHandle", &NPM_GenerateClientHandle);
    np_mock_by_name("VAD_CreateSession", &NPM_VAD_CreateSession);

    /* Setup mock behaviour */
    mock_return = NOT_OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_CreateSession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_setParamAlways(
                        "GenerateClientHandle",
                        1,
                        &mock_handle_set,
                        sizeof(mock_handle_set));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_handle = 112;

    status = AudioDataSourceAttachClient(dev_type,client_id,callback,&mock_handle);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*audio data source details stored should not change*/
    client_info_recieved = GetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE);
    NP_ASSERT_NOT_NULL(client_info_recieved);
    NP_ASSERT_NULL(client_info_recieved->client_info[0].buffer);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].accept_data, FALSE);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].client_id, CLIENT_ID_INVALID);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].handle, CLIENT_HANDLE_INVALID);
    NP_ASSERT_NULL(client_info_recieved->client_info[0].callback);

    /*handle passed into the function should not change*/
    NP_ASSERT_EQUAL(mock_handle,112);

    np_unmock_by_name("GenerateClientHandle");
    np_unmock_by_name("VAD_CreateSession");
}

/* Test Func - AudioDataSourceAttachClient
   Test scenario - To check for MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE reached
*/
static void test_AudioDataSourceAttachClient_For_Max_Client_Reached(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_CB      callback = Mock_Callback_OK;
    AUDIO_DEVICE_TYPE         dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    ULONG                      client_id = 1;
    ULONG                      mock_handle = 112;
    ULONG                      mock_handle_set = 11;
    AUDIO_DATA_SOURCE_INFO    client_info_set = {0};
    AUDIO_DATA_SOURCE_INFO    *client_info_recieved = NULL;
    USHORT                    ind = 0;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/

    //resetting the client info
    for(ind=0; ind < MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE; ind++)
    {
        client_info_set.client_info[ind].buffer           = NULL;
        client_info_set.client_info[ind].accept_data      = TRUE;
        client_info_set.client_info[ind].client_id        = ind+10;
        client_info_set.client_info[ind].handle           = ind;
        client_info_set.client_info[ind].callback         = NULL;
    }
    status = SetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE,&client_info_set);
    NP_ASSERT_EQUAL(status, OK);


    /* Assiciate runtime mocks */
    np_mock_by_name("GenerateClientHandle", &NPM_GenerateClientHandle);
    np_mock_by_name("VAD_CreateSession", &NPM_VAD_CreateSession);

    /* Setup mock behaviour */
    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_CreateSession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_setParamAlways(
                        "GenerateClientHandle",
                        1,
                        &mock_handle_set,
                        sizeof(mock_handle_set));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_handle = 112;

    status = AudioDataSourceAttachClient(dev_type,client_id,callback,&mock_handle);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*audio data source details stored should not change*/
    client_info_recieved = GetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE);
    NP_ASSERT_NOT_NULL(client_info_recieved);
    for(ind=0; ind < MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE; ind++)
    {
        NP_ASSERT_NULL(client_info_recieved->client_info[0].buffer);
        NP_ASSERT_EQUAL(client_info_recieved->client_info[0].accept_data, TRUE);
        NP_ASSERT_EQUAL(client_info_recieved->client_info[0].client_id, ind+10);
        NP_ASSERT_EQUAL(client_info_recieved->client_info[0].handle, ind);
        NP_ASSERT_NULL(client_info_recieved->client_info[0].callback);
    }

    /*handle passed into the function should not change*/
    NP_ASSERT_EQUAL(mock_handle,112);

    np_unmock_by_name("GenerateClientHandle");
    np_unmock_by_name("VAD_CreateSession");
}

/* Test Func - AudioDataSourceAttachClient
   Test scenario - Successfuly attach client
*/
static void test_AudioDataSourceAttachClient_For_Succefull_Client_Attach(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_CB      callback = Mock_Callback_OK;
    AUDIO_DEVICE_TYPE         dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    ULONG                      client_id = 1;
    ULONG                      mock_handle = 112;
    ULONG                      mock_handle_set = 11;
    AUDIO_DATA_SOURCE_INFO    client_info_set = {0};
    AUDIO_DATA_SOURCE_INFO    *client_info_recieved = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/

    //resetting the client info
    client_info_set.client_info[0].buffer           = NULL;
    client_info_set.client_info[0].accept_data      = FALSE;
    client_info_set.client_info[0].client_id        = CLIENT_ID_INVALID;
    client_info_set.client_info[0].handle           = CLIENT_HANDLE_INVALID;
    client_info_set.client_info[0].callback         = NULL;

    status = SetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE,&client_info_set);
    NP_ASSERT_EQUAL(status, OK);


    /* Assiciate runtime mocks */
    np_mock_by_name("GenerateClientHandle", &NPM_GenerateClientHandle);
    np_mock_by_name("VAD_CreateSession", &NPM_VAD_CreateSession);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_CreateSession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_setParamAlways(
                        "GenerateClientHandle",
                        1,
                        &mock_handle_set,
                        sizeof(mock_handle_set));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceAttachClient(dev_type,client_id,callback,&mock_handle);
    NP_ASSERT_EQUAL(status, OK);

    /*audio data source details stored should change*/
    client_info_recieved = GetAudioDataSourceInfo(AUDIO_DEVICE_TYPE_RF4CE);
    NP_ASSERT_NOT_NULL(client_info_recieved);
    NP_ASSERT_NOT_NULL(client_info_recieved->client_info[0].buffer);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].accept_data, TRUE);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].client_id, 1);
    NP_ASSERT_EQUAL(client_info_recieved->client_info[0].handle, 11);
    NP_ASSERT_NOT_NULL(client_info_recieved->client_info[0].callback);

    /*handle passed into the function should change*/
    NP_ASSERT_EQUAL(mock_handle,11);

    np_unmock_by_name("GenerateClientHandle");
    np_unmock_by_name("VAD_CreateSession"); 
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

/**************************Test Cases for AudioDataSourceRequestData()****************************/

/* Test Func - AudioDataSourceRequestData
   Test scenario - To check for Invalid Handle
*/

static void test_AudioDataSourceRequestData_For_Invalid_Handle(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceRequestData(handle,&data,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


/* Test Func - AudioDataSourceRequestData
   Test scenario - To check for NULL data
*/

static void test_AudioDataSourceRequestData_For_NULL_Data(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    AUDIO_DATA_SOURCE_HANDLE  handle = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_EMPTY;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceRequestData(handle,NULL,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


/* Test Func - AudioDataSourceRequestData
   Test scenario - To check for NULL data size
*/

static void test_AudioDataSourceRequestData_For_NULL_Data_Size(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    AUDIO_DATA_SOURCE_HANDLE  handle = 1;
    UBYTE                      data = 1;
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceRequestData(handle,&data,NULL,&data_source_state);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


/* Test Func - AudioDataSourceRequestData
   Test scenario - To check for NULL data source
*/

static void test_AudioDataSourceRequestData_For_NULL_Data_Source(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    AUDIO_DATA_SOURCE_HANDLE  handle = 1;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceRequestData(handle,&data,&size,NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


/* Test Func - AudioDataSourceRequestData
   Test scenario - GetClientInfoFromHandle set null client info
*/
static void test_AudioDataSourceRequestData_For_NULL_Client_Info(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    CLIENT_INFO               *client_info_mock = NULL;
    ULONG                      return_null = NULL;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("AudioDataBufferRequest", &NPM_AudioDataBufferRequest);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "AudioDataBufferRequest",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceRequestData(handle,&data,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("AudioDataBufferRequest");

    free(client_info_mock);
    client_info_mock = NULL;
}


/* Test Func - AudioDataSourceRequestData
   Test scenario - GetClientInfoFromHandle returns NOT_OK
*/
static void test_AudioDataSourceRequestData_For_GetClientInfoFromHandle_NOT_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = NOT_OK;
    AUDIO_DATA_SOURCE_HANDLE  handle = 1;
    CLIENT_INFO               *client_info_mock = NULL;
    ULONG                      return_null = NULL;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("AudioDataBufferRequest", &NPM_AudioDataBufferRequest);

    /* Setup mock behaviour */

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));

    NP_ASSERT_NOT_NULL(client_info_mock);

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "AudioDataBufferRequest",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceRequestData(handle,&data,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("AudioDataBufferRequest");

    free(client_info_mock);
    client_info_mock = NULL;
}


/* Test Func - AudioDataSourceRequestData
   Test scenario - client callback is NULL
*/

static void test_AudioDataSourceRequestData_For_Client_callback_NULL(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    CLIENT_INFO               *client_info_mock = NULL;
    ULONG                      return_null = NULL;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("AudioDataBufferRequest", &NPM_AudioDataBufferRequest);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));

    NP_ASSERT_NOT_NULL(client_info_mock);

    client_info_mock->callback = NULL;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "AudioDataBufferRequest",
                        &mock_return,
                        sizeof(mock_return));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 2;
    status = AudioDataSourceRequestData(handle,&data,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("AudioDataBufferRequest");

    free(client_info_mock);
    client_info_mock = NULL;
}


/* Test Func - AudioDataSourceRequestData
   Test scenario - AudioDataBufferRequest returns NOT_OK
*/

static void test_AudioDataSourceRequestData_For_AudioDataBufferRequest_NOT_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    CLIENT_INFO               *client_info_mock = NULL;
    ULONG                      return_null = NULL;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("AudioDataBufferRequest", &NPM_AudioDataBufferRequest);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));

    NP_ASSERT_NOT_NULL(client_info_mock);
    client_info_mock->callback = Mock_Callback_OK;
    client_info_mock->vad_info.vad_state = VAD_STATE_INVALID;
    client_info_mock->buffer   = &buffer;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = NOT_OK;

    npf_status = NPF_API_returnAlways(
                        "AudioDataBufferRequest",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 2;
    status = AudioDataSourceRequestData(handle,&data,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("AudioDataBufferRequest");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}


#if 0
/* Test Func - AudioDataSourceRequestData
   Test scenario - AudioDataBufferRequest set invalid data source state
*/

static void test_AudioDataSourceRequestData_For_AudioDataBufferRequest_Data_Source_State_Invalid(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    CLIENT_INFO               *client_info_mock = NULL;
    ULONG                      return_null = NULL;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("AudioDataBufferRequest", &NPM_AudioDataBufferRequest);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));

    NP_ASSERT_NOT_NULL(client_info_mock);
    client_info_mock->callback = Mock_Callback_OK;
    client_info_mock->vad_info.vad_state = VAD_STATE_INVALID;
    client_info_mock->buffer   = &buffer;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "AudioDataBufferRequest",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways(
                        "AudioDataBufferRequest",
                        4,
                        &data_source_state,
                        sizeof(data_source_state));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    data_source_state = AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE;

    handle = 2;

    status = AudioDataSourceRequestData(handle,&data,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("AudioDataBufferRequest");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}
#endif


/* Test Func - AudioDataSourceRequestData
   Test scenario - AudioDataBufferRequest client call back returns NOT_OK
*/

static void test_AudioDataSourceRequestData_For_Client_Callback_NOT_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    CLIENT_INFO               *client_info_mock = NULL;
    ULONG                      return_null = NULL;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_EMPTY;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("AudioDataBufferRequest", &NPM_AudioDataBufferRequest);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));

    NP_ASSERT_NOT_NULL(client_info_mock);
    client_info_mock->callback = Mock_Callback_NOT_OK;
    client_info_mock->buffer   = &buffer;
    client_info_mock->vad_info.vad_state = VAD_STATE_INVALID;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "AudioDataBufferRequest",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_setParamAlways(
                        "AudioDataBufferRequest",
                        4,
                        &data_source_state,
                        sizeof(data_source_state));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 2;

    status = AudioDataSourceRequestData(handle,&data,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("AudioDataBufferRequest");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}


/* Test Func - AudioDataSourceRequestData
   Test scenario - AudioDataBufferRequest client call back returns OK
*/

static void test_AudioDataSourceRequestData_For_Client_Callback_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    CLIENT_INFO               *client_info_mock = NULL;
    ULONG                      return_null = NULL;
    UBYTE                      data = 1;
    USHORT                    size = sizeof(UBYTE);
    AUDIO_DATA_SOURCE_STATE   data_source_state = AUDIO_DATA_SOURCE_STATE_INVALID;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("AudioDataBufferRequest", &NPM_AudioDataBufferRequest);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));

    NP_ASSERT_NOT_NULL(client_info_mock);
    client_info_mock->callback = Mock_Callback_OK;
    client_info_mock->buffer   = &buffer;
    client_info_mock->vad_info.vad_state = VAD_STATE_INVALID;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "AudioDataBufferRequest",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    data_source_state = AUDIO_DATA_SOURCE_STATE_EMPTY;
    npf_status = NPF_API_setParamAlways(
                        "AudioDataBufferRequest",
                        4,
                        &data_source_state,
                        sizeof(data_source_state));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    handle = 2;

    status = AudioDataSourceRequestData(handle,&data,&size,&data_source_state);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("AudioDataBufferRequest");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}

/**************************Test Cases for AudioDeviceHandleData()****************************/

/* Test Func - AudioDeviceHandleData
   Test scenario - To check for null Audio data
*/
static void test_AudioDeviceHandleData_For_Null_AudioSource(void){
    NPF_STATUS           npf_status = NPF_STATUS_NOT_OK;
    STATUS               status = NOT_OK;
    AUDIO_DEVICE_TYPE    dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    STATUS               mock_return = OK;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleData(dev_type, NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    np_unmock_by_name("HandleDeviceState");
}


/* Test Func - AudioDeviceHandleData
   Test scenario - To check for invalid Device type
*/
static void test_AudioDeviceHandleData_For_InvalidDeviceType(void){
    NPF_STATUS           npf_status = NPF_STATUS_NOT_OK;
    STATUS               status = NOT_OK;
    AUDIO_DATA           audio_data = {0};
    AUDIO_DEVICE_TYPE    dev_type = 3;
    STATUS               mock_return = OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleData(dev_type, &audio_data);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    np_unmock_by_name("HandleDeviceState");
}

/* Test Func - AudioDeviceHandleData
   Test scenario - HandleDeviceState returns NOT_OK
*/
static void test_AudioDeviceHandleData_For_HandleDeviceState_Failed(void){
    NPF_STATUS           npf_status = NPF_STATUS_NOT_OK;
    STATUS               status = NOT_OK;
    AUDIO_DATA           audio_data = {0};
    AUDIO_DEVICE_TYPE    dev_type = AUDIO_DEVICE_TYPE_BLUETOOTH;
    STATUS               mock_return = NOT_OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleData(dev_type, &audio_data);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("HandleDeviceState");
}

/* Test Func - AudioDeviceHandleData
   Test scenario - HandleDeviceState returns OK
*/
static void test_AudioDeviceHandleData_For_HandleDeviceState_Succeed(void){
    NPF_STATUS           npf_status = NPF_STATUS_NOT_OK;
    STATUS               status = NOT_OK;
    AUDIO_DATA           audio_data = {0};
    AUDIO_DEVICE_TYPE    dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    STATUS               mock_return = OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleData(dev_type, &audio_data);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("HandleDeviceState");
}


/**************************Test Cases for AudioDeviceConfirmFormat()****************************/

/* Test Func - AudioDeviceConfirmFormat
   Test scenario - To check for null AUDIO_FORMAT_CONFIRM
*/
static void test_AudioDeviceConfirmFormat_For_Null_AudioSource(void){
    NPF_STATUS           npf_status = NPF_STATUS_NOT_OK;
    STATUS               status = NOT_OK;
    AUDIO_DEVICE_TYPE    dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    STATUS               mock_return = OK;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceConfirmFormat(dev_type, NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    np_unmock_by_name("HandleDeviceState");
}


/* Test Func - AudioDeviceConfirmFormat
   Test scenario - To check for invalid Device type
*/
static void test_AudioDeviceConfirmFormat_For_InvalidDeviceType(void){
    NPF_STATUS            npf_status = NPF_STATUS_NOT_OK;
    STATUS                status = NOT_OK;
    AUDIO_FORMAT_CONFIRM  audio_format = {0};
    AUDIO_DEVICE_TYPE     dev_type = 3;
    STATUS                mock_return = OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceConfirmFormat(dev_type, &audio_format);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    np_unmock_by_name("HandleDeviceState");
}

/* Test Func - AudioDeviceConfirmFormat
   Test scenario - HandleDeviceState returns NOT_OK
*/
static void test_AudioDeviceConfirmFormat_For_HandleDeviceState_Failed(void){
    NPF_STATUS            npf_status = NPF_STATUS_NOT_OK;
    STATUS                status = NOT_OK;
    AUDIO_FORMAT_CONFIRM  audio_format = {0};
    AUDIO_DEVICE_TYPE     dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    STATUS                mock_return = NOT_OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceConfirmFormat(dev_type, &audio_format);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("HandleDeviceState");
}

/* Test Func - AudioDeviceConfirmFormat
   Test scenario - HandleDeviceState returns OK
*/
static void test_AudioDeviceConfirmFormat_For_HandleDeviceState_Succeed(void){
    NPF_STATUS            npf_status = NPF_STATUS_NOT_OK;
    STATUS                status = NOT_OK;
    AUDIO_FORMAT_CONFIRM  audio_format = {0};
    AUDIO_DEVICE_TYPE     dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    STATUS                mock_return = OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceConfirmFormat(dev_type, &audio_format);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("HandleDeviceState");
}

static void test_AudioDeviceConfirmFormat_For_HandleDeviceState_WrongDeviceType(void){
    NPF_STATUS            npf_status = NPF_STATUS_NOT_OK;
    STATUS                status = NOT_OK;
    AUDIO_FORMAT_CONFIRM  audio_format = {0};
    AUDIO_DEVICE_TYPE     dev_type = AUDIO_DEVICE_TYPE_BLUETOOTH;
    STATUS                mock_return = OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceConfirmFormat(dev_type, &audio_format);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("HandleDeviceState");
}

/**************************Test Cases for AudioDeviceHandleDataStopped()****************************/

/* Test Func - AudioDeviceHandleDataStopped
   Test scenario - To check for invalid Device type
*/
static void test_AudioDeviceHandleDataStopped_For_InvalidDeviceType(void){
    NPF_STATUS            npf_status = NPF_STATUS_NOT_OK;
    STATUS                status = NOT_OK;
    AUDIO_DEVICE_TYPE     dev_type = 100;
    STATUS                mock_return = OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleDataStopped(dev_type);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    np_unmock_by_name("HandleDeviceState");
}

/* Test Func - AudioDeviceHandleDataStopped
   Test scenario - HandleDeviceState returns NOT_OK
*/
static void test_AudioDeviceHandleDataStopped_For_HandleDeviceState_Failed(void){
    NPF_STATUS            npf_status = NPF_STATUS_NOT_OK;
    STATUS                status = NOT_OK;
    AUDIO_DEVICE_TYPE     dev_type = AUDIO_DEVICE_TYPE_BLUETOOTH;
    STATUS                mock_return = NOT_OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleDataStopped(dev_type);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("HandleDeviceState");
}

/* Test Func - AudioDeviceHandleDataStopped
   Test scenario - HandleDeviceState returns OK
*/
static void test_AudioDeviceHandleDataStopped_For_HandleDeviceState_Succeed(void){
    NPF_STATUS            npf_status = NPF_STATUS_NOT_OK;
    STATUS                status = NOT_OK;
    AUDIO_DEVICE_TYPE     dev_type = AUDIO_DEVICE_TYPE_RF4CE;
    STATUS                mock_return = OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleDataStopped(dev_type);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("HandleDeviceState");
}



/**************************Test Cases for AudioDeviceHandleTimerEvent()****************************/

/* Test Func - AudioDeviceHandleTimerEvent
   Test scenario - To check for null payload
*/
static void test_AudioDeviceHandleTimerEvent_For_NULL_Payload(void){
    STATUS      status = NOT_OK;
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleTimerEvent(NULL);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


/* Test Func - AudioDeviceHandleTimerEvent
   Test scenario - To check for Invalid Device Type
*/

static void test_AudioDeviceHandleTimerEvent_For_Invalid_Device_Type(void){
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    STATUS                   status = NOT_OK;
    AUDIO_DATA_SOURCE_TIMER  payload = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/
    payload.device_type = 100;

    status = AudioDeviceHandleTimerEvent(&payload);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


/* Test Func - AudioDeviceHandleTimerEvent
   Test scenario - timer id in payload does not match with the timer
                   id of stored device type
*/

static void test_AudioDeviceHandleTimerEvent_For_Timer_Id_Mismatch(void){
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    STATUS                   status = NOT_OK;
    AUDIO_DATA_SOURCE_TIMER  payload = {0};
    AUDIO_DATA_SOURCE_INFO   test_value = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/
    payload.device_type = 0;
    payload.timer_id = 0;
    test_value.timer_id = 10;
    status = SetAudioDataSourceInfo(0, &test_value);
    NP_ASSERT_EQUAL(status, OK);

    status = AudioDeviceHandleTimerEvent(&payload);
    NP_ASSERT_EQUAL(status, NOT_OK);
}


/* Test Func - AudioDeviceHandleTimerEvent
   Test scenario - HandleDeviceState returns NOT_OK;
*/

static void test_AudioDeviceHandleTimerEvent_For_HandleDeviceState_NOT_OK(void){
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    STATUS                   status = NOT_OK;
    STATUS                   mock_return = NOT_OK;
    AUDIO_DATA_SOURCE_TIMER  payload = {0};
    AUDIO_DATA_SOURCE_INFO   test_value = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/
    payload.device_type = 0;
    payload.timer_id = 10;
    test_value.timer_id = 10;
    status = SetAudioDataSourceInfo(0, &test_value);
    NP_ASSERT_EQUAL(status, OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleTimerEvent(&payload);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("HandleDeviceState");
}


/* Test Func - AudioDeviceHandleTimerEvent
   Test scenario - HandleDeviceState returns OK;
*/

static void test_AudioDeviceHandleTimerEvent_For_HandleDeviceState_OK(void){
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    STATUS                   status = NOT_OK;
    STATUS                   mock_status = OK;
    AUDIO_DATA_SOURCE_TIMER  payload = {0};
    AUDIO_DATA_SOURCE_INFO   test_value = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /*Setting up precondition*/
    payload.device_type = 0;
    payload.timer_id = 10;
    test_value.timer_id = 10;
    status = SetAudioDataSourceInfo(0, &test_value);
    NP_ASSERT_EQUAL(status, OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("HandleDeviceState", &NPM_HandleDeviceState);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnAlways(
                        "HandleDeviceState",
                        &mock_status,
                        sizeof(mock_status));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDeviceHandleTimerEvent(&payload);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("HandleDeviceState");
}

/**************************Test Cases for AudioDataSourceAccept()****************************/

/* Test Func - AudioDataSourceAccept
   Test scenario - To check for Invalid Handle
*/

static void test_AudioDataSourceAccept_For_Invalid_Handle(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);

    client_info_mock->accept_data = FALSE;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceAccept(CLIENT_HANDLE_INVALID,TRUE);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->accept_data,FALSE);

    np_unmock_by_name("GetClientInfoFromHandle");
    free(client_info_mock);
    client_info_mock = NULL;
}

/* Test Func - AudioDataSourceAccept
   Test scenario - GetClientInfoFromHandle set null client info
*/
static void test_AudioDataSourceAccept_For_NULL_Client_Info(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);

    client_info_mock->accept_data = FALSE;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceAccept(1,TRUE);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->accept_data,FALSE);

    free(client_info_mock);
    client_info_mock = NULL;
    np_unmock_by_name("GetClientInfoFromHandle");
}


/* Test Func - AudioDataSourceAccept
   Test scenario - GetClientInfoFromHandle returns NOT_OK
*/
static void test_AudioDataSourceAccept_For_GetClientInfoFromHandle_NOT_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = NOT_OK;
    ULONG                      return_null = NULL;
    AUDIO_DATA_SOURCE_HANDLE  handle = 1;
    CLIENT_INFO               *client_info_mock = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);

    /* Setup mock behaviour */

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);

    client_info_mock->accept_data = FALSE;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);


    status = AudioDataSourceAccept(handle,TRUE);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->accept_data,FALSE);

    np_unmock_by_name("GetClientInfoFromHandle");
    free(client_info_mock);
    client_info_mock = NULL;
}

/* Test Func - AudioDataSourceAccept
   Test scenario - GetClientInfoFromHandle returns OK and client info is not set as NULL
*/

static void test_AudioDataSourceAccept_For_Non_NULL_Client_Info(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);

    client_info_mock->accept_data = FALSE;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceAccept(2,TRUE);
    NP_ASSERT_EQUAL(status, OK);

    /*client info should be changed*/
    NP_ASSERT_EQUAL(client_info_mock->accept_data,TRUE);

    free(client_info_mock);
    client_info_mock = NULL;
    np_unmock_by_name("GetClientInfoFromHandle");
}

/**************************Test Cases for AudioDataSourceFlush()****************************/

/* Test Func - AudioDataSourceFlush
   Test scenario - To check for Invalid Handle
*/
static void test_AudioDataSourceFlush_For_Invalid_Handle(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);


    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;

    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);
    buffer.write_offset   = 1;
    buffer.read_offset    = 3;
    client_info_mock->buffer = &buffer;


    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = CLIENT_HANDLE_INVALID;

    status = AudioDataSourceFlush(handle);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,1);
    NP_ASSERT_EQUAL(client_info_mock->buffer->read_offset,3);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}

/* Test Func - AudioDataSourceFlush
   Test scenario - GetClientInfoFromHandle set null client info
*/
static void test_AudioDataSourceFlush_For_NULL_Client_Info(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);
    buffer.write_offset   = 1;
    buffer.read_offset    = 3;
    client_info_mock->buffer = &buffer;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);


    status = AudioDataSourceFlush(handle);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,1);
    NP_ASSERT_EQUAL(client_info_mock->buffer->read_offset,3);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}

/* Test Func - AudioDataSourceFlush
   Test scenario - GetClientInfoFromHandle returns NOT_OK
*/
static void test_AudioDataSourceFlush_For_GetClientInfoFromHandle_NOT_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = NOT_OK;
    AUDIO_DATA_SOURCE_HANDLE  handle = 1;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);
    buffer.write_offset   = 1;
    buffer.read_offset    = 3;
    client_info_mock->buffer = &buffer;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceFlush(handle);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,1);
    NP_ASSERT_EQUAL(client_info_mock->buffer->read_offset,3);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}

/* Test Func - AudioDataSourceFlush
   Test scenario - GetClientInfoFromHandle returns OK and client info is not set as NULL
*/

static void test_AudioDataSourceFlush_For_Non_NULL_Client_Info(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;

    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);

    buffer.write_offset   = 1;
    buffer.read_offset    = 3;
    client_info_mock->buffer = &buffer;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 2;

    status = AudioDataSourceFlush(2);
    NP_ASSERT_EQUAL(status, OK);

    /*client info should be reset*/
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,0);
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,0);
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,0);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}


/**************************Test Cases for AudioDataSourceDetachClient()****************************/

/* Test Func - AudioDataSourceDetachClient
   Test scenario - To check for Invalid Handle
*/

static void test_AudioDataSourceDetachClient_For_Invalid_Handle(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);


    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("VAD_DestroySession", &NPM_VAD_DestroySession);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_DestroySession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;

    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);
    buffer.write_offset   = 1;
    buffer.read_offset    = 3;
    client_info_mock->buffer = &buffer;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceDetachClient(CLIENT_HANDLE_INVALID);
    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,1);
    NP_ASSERT_EQUAL(client_info_mock->buffer->read_offset,3);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("VAD_DestroySession");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}

/* Test Func - AudioDataSourceDetachClient
   Test scenario - GetClientInfoFromHandle set null client info
*/
static void test_AudioDataSourceDetachClient_For_NULL_Client_Info(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("VAD_DestroySession", &NPM_VAD_DestroySession);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);
    buffer.write_offset   = 1;
    buffer.read_offset    = 3;
    client_info_mock->buffer = &buffer;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_DestroySession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceDetachClient(handle);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,1);
    NP_ASSERT_EQUAL(client_info_mock->buffer->read_offset,3);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("VAD_DestroySession");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}

/* Test Func - AudioDataSourceDetachClient
   Test scenario - GetClientInfoFromHandle returns NOT_OK
*/
static void test_AudioDataSourceDetachClient_For_GetClientInfoFromHandle_NOT_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = NOT_OK;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_SOURCE_HANDLE  handle = 11;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("VAD_DestroySession", &NPM_VAD_DestroySession);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;
    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);
    buffer.write_offset   = 1;
    buffer.read_offset    = 3;
    client_info_mock->buffer = &buffer;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_DestroySession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = AudioDataSourceDetachClient(2);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,1);
    NP_ASSERT_EQUAL(client_info_mock->buffer->read_offset,3);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("VAD_DestroySession");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}

/* Test Func - AudioDataSourceDetachClient
   Test scenario - VAD_DestroySession returns NOT_OK
*/
static void test_AudioDataSourceDetachClient_For_VAD_DestroySession_NOT_OK(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = NOT_OK;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    ULONG                      return_null = NULL;
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_BUFFER         buffer = {0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("VAD_DestroySession", &NPM_VAD_DestroySession);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;

    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO *) malloc (sizeof(CLIENT_INFO));
    NP_ASSERT_NOT_NULL(client_info_mock);

    buffer.write_offset   = 1;
    buffer.read_offset    = 3;
    client_info_mock->buffer        = &buffer;
    client_info_mock->accept_data   = TRUE ;
    client_info_mock->client_id     = 1 ;
    client_info_mock->handle        = 2 ;
    client_info_mock->callback      = Mock_Callback_OK ;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = NOT_OK;

    npf_status = NPF_API_returnAlways(
                        "VAD_DestroySession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 2;
    status = AudioDataSourceDetachClient(handle);
    NP_ASSERT_EQUAL(status, NOT_OK);

    /*client info should remain unchanged*/
    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,1);
    NP_ASSERT_EQUAL(client_info_mock->buffer->read_offset,3);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("VAD_DestroySession");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}


/* Test Func - AudioDataSourceDetachClient
   Test scenario - GetClientInfoFromHandle returns OK and client info is not set as NULL
*/

static void test_AudioDataSourceDetachClient_For_Non_NULL_Client_Info(void){
    NPF_STATUS                npf_status = NPF_STATUS_NOT_OK;
    STATUS                    status = NOT_OK;
    STATUS                    mock_return = ILLEGAL_PARAMETER;
    AUDIO_DATA_SOURCE_HANDLE  handle = CLIENT_HANDLE_INVALID;
    CLIENT_INFO               return_null = {0};
    CLIENT_INFO               *client_info_mock = NULL;
    AUDIO_DATA_BUFFER         buffer = {0};


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Assiciate runtime mocks */
    np_mock_by_name("GetClientInfoFromHandle", &NPM_GetClientInfoFromHandle);
    np_mock_by_name("VAD_DestroySession", &NPM_VAD_DestroySession);
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    /* Setup mock behaviour */
    npf_status = NPF_API_returnOnCondition(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    mock_return = OK;

    npf_status = NPF_API_returnAlways(
                        "GetClientInfoFromHandle",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 1;

    npf_status = NPF_API_setParamOnCondition(
                        "GetClientInfoFromHandle",
                        2,
                        &return_null,
                        sizeof(return_null),
                        1,
                        &handle,
                        sizeof(handle));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    client_info_mock = (CLIENT_INFO * )malloc (sizeof(CLIENT_INFO));
    buffer.write_offset             = 1;
    buffer.read_offset              = 3;
    client_info_mock->buffer        = &buffer ;
    client_info_mock->accept_data   = TRUE ;
    client_info_mock->client_id     = 1 ;
    client_info_mock->handle        = 2 ;
    client_info_mock->callback      = Mock_Callback_OK ;

    npf_status = NPF_API_setParamAlways(
                        "GetClientInfoFromHandle",
                        2,
                        &client_info_mock,
                        sizeof(ULONG));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "VAD_DestroySession",
                        &mock_return,
                        sizeof(mock_return));

    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    handle = 2;

    NP_ASSERT_EQUAL(client_info_mock->buffer->write_offset,1);
    NP_ASSERT_EQUAL(client_info_mock->buffer->read_offset,3);

    status = AudioDataSourceDetachClient(2);
    NP_ASSERT_EQUAL(status, OK);

    /*client info should be reset*/
    NP_ASSERT_NULL(client_info_mock->buffer);
    NP_ASSERT_EQUAL(client_info_mock->accept_data,FALSE);
    NP_ASSERT_EQUAL(client_info_mock->client_id,CLIENT_ID_INVALID);
    NP_ASSERT_EQUAL(client_info_mock->handle,CLIENT_HANDLE_INVALID);
    NP_ASSERT_NULL(client_info_mock->callback);

    np_unmock_by_name("GetClientInfoFromHandle");
    np_unmock_by_name("VAD_DestroySession");
    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

    free(client_info_mock);
    client_info_mock = NULL;
}
