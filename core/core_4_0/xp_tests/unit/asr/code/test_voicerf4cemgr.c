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
*  File Name             :  test_voicerf4cemgr.c
*  Author                :  sabarinath T
*  Originated            :  04/04/2017 16:00
*
*  Description           :  All NP test cases for voicerf4cemgr.c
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

#include "voicerecogtask.h"
#include "voicerf4ceevent.h"
#include "process_rf4ce_generic_rw.h"
#include "voicerf4cemgr.h"
#include "voicedatabuffer.h"
#include "audio_data_source_common.h"
#include "audio_dev_interface.h"
#include "voice_detector.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Mock includes */
#include "mock_cmi_cmm.h"
#include "mock_ucos_opt.h"
#include "mock_voicerf4cemgr.h"
#include "mock_process_rf4ce_generic_rw.h"
#include "mock_shim_genericrw.h"
#include "mock_audio_data_source.h"

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Init required api's */
        VoiceDataBufferInitalize();

        np_mock_by_name("ProcessRF4CEGenericRWData", &NPM_ProcessRF4CEGenericRWData);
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
        np_unmock_by_name("ProcessRF4CEGenericRWData");
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}

static void test_CoreRF4CEGenericRWData_CheckNULL(void)
{
    HDI_STATUS status = NOT_OK;

    status = CoreRF4CEGenericRWData(NULL);
    NP_ASSERT_EQUAL(status, PARAMETER_ERROR);
}

static void test_CoreRF4CEGenericRWData_CheckPositive(void)
{
    HDI_STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_genrw = {0};
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = 0;
    pf_rf4ce_genrwdata_buff->write_offset = 0;

    status = CoreRF4CEGenericRWData(&rf4ce_genrw);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 0);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_CoreRF4CEGenericRWData_CheckNegative(void)
{
    HDI_STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_genrw = {0};
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = RF4CE_GENERIC_RW_DATA_BUFFER_MAX;
    pf_rf4ce_genrwdata_buff->write_offset = RF4CE_GENERIC_RW_DATA_BUFFER_MAX-1;

    status = CoreRF4CEGenericRWData(&rf4ce_genrw);
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, RF4CE_GENERIC_RW_DATA_BUFFER_MAX);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, RF4CE_GENERIC_RW_DATA_BUFFER_MAX-1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_HandleRF4CEEvents_CheckInvalidEvent(void)
{
    STATUS status = NOT_OK;

    status = HandleRF4CEEvents(0xFF, NULL);
    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataError(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;
        
    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = 0;
    pf_rf4ce_genrwdata_buff->write_offset = 1;

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("ProcessRF4CEGenericRWData",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA,NULL);
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 1);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataPositive(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;
        
    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = 0;
    pf_rf4ce_genrwdata_buff->write_offset = 1;

    return_value = OK;
    npf_status = NPF_API_returnAlways("ProcessRF4CEGenericRWData",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA,NULL);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 1);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");

}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataConfirmWrongAudioFormat(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};
    
    /* Assiciate runtime mocks */
    np_mock_by_name("AudioDeviceConfirmFormat", &NPM_AudioDeviceConfirmFormat);
    np_mock_by_name("CMIMemoryLock", &NPM_CMIMemoryLock);
    np_mock_by_name("CMIMemoryRelease", &NPM_CMIMemoryRelease);
    np_mock_by_name("ConfirmRF4CEGenericRWData", &NPM_ConfirmRF4CEGenericRWData);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryLock",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryRelease",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("AudioDeviceConfirmFormat",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_CONFIRM,&pld);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("AudioDeviceConfirmFormat");
    np_unmock_by_name("CMIMemoryLock");
    np_unmock_by_name("CMIMemoryRelease");
    np_unmock_by_name("ConfirmRF4CEGenericRWData");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataConfirmMemoryInvalid(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};

    /* Assiciate runtime mocks */
    np_mock_by_name("AudioDeviceConfirmFormat", &NPM_AudioDeviceConfirmFormat);
    np_mock_by_name("CMIMemoryLock", &NPM_CMIMemoryLock);
    np_mock_by_name("CMIMemoryRelease", &NPM_CMIMemoryRelease);
    np_mock_by_name("ConfirmRF4CEGenericRWData", &NPM_ConfirmRF4CEGenericRWData);

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("CMIMemoryLock",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("CMIMemoryRelease",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("AudioDeviceConfirmFormat",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_CONFIRM,&pld);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("AudioDeviceConfirmFormat");
    np_unmock_by_name("CMIMemoryLock");
    np_unmock_by_name("CMIMemoryRelease");
    np_unmock_by_name("ConfirmRF4CEGenericRWData");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataConfirmPositive(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};

    /* Assiciate runtime mocks */
    np_mock_by_name("AudioDeviceConfirmFormat", &NPM_AudioDeviceConfirmFormat);
    np_mock_by_name("CMIMemoryLock", &NPM_CMIMemoryLock);
    np_mock_by_name("CMIMemoryRelease", &NPM_CMIMemoryRelease);
    np_mock_by_name("ConfirmRF4CEGenericRWData", &NPM_ConfirmRF4CEGenericRWData);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryLock",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryRelease",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("AudioDeviceConfirmFormat",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_CONFIRM,&pld);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("AudioDeviceConfirmFormat");
    np_unmock_by_name("CMIMemoryLock");
    np_unmock_by_name("CMIMemoryRelease");
    np_unmock_by_name("ConfirmRF4CEGenericRWData");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataWriteNegative(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};

    /* Assiciate runtime mocks */
    np_mock_by_name("HDISHIM_RF_GenericRWWriteData", &NPM_HDISHIM_RF_GenericRWWriteData);
    np_mock_by_name("CMIMemoryLock", &NPM_CMIMemoryLock);
    np_mock_by_name("CMIMemoryRelease", &NPM_CMIMemoryRelease);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryLock",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryRelease",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("HDISHIM_RF_GenericRWWriteData",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_WRITE, &pld);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("HDISHIM_RF_GenericRWWriteData");
    np_unmock_by_name("CMIMemoryLock");
    np_unmock_by_name("CMIMemoryRelease");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataWritePositive(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};

    /* Assiciate runtime mocks */
    np_mock_by_name("HDISHIM_RF_GenericRWWriteData", &NPM_HDISHIM_RF_GenericRWWriteData);
    np_mock_by_name("CMIMemoryLock", &NPM_CMIMemoryLock);
    np_mock_by_name("CMIMemoryRelease", &NPM_CMIMemoryRelease);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryLock",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryRelease",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("HDISHIM_RF_GenericRWWriteData",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_WRITE, &pld);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("HDISHIM_RF_GenericRWWriteData");
    np_unmock_by_name("CMIMemoryLock");
    np_unmock_by_name("CMIMemoryRelease");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataAudioNegative(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};

    /* Assiciate runtime mocks */
    np_mock_by_name("AudioDeviceHandleData", &NPM_AudioDeviceHandleData);
    np_mock_by_name("CMIMemoryLock", &NPM_CMIMemoryLock);
    np_mock_by_name("CMIMemoryRelease", &NPM_CMIMemoryRelease);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryLock",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryRelease",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("AudioDeviceHandleData",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_AUDIO, &pld);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("AudioDeviceHandleData");
    np_unmock_by_name("CMIMemoryLock");
    np_unmock_by_name("CMIMemoryRelease");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataAudioPositive(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};

    /* Assiciate runtime mocks */
    np_mock_by_name("AudioDeviceHandleData", &NPM_AudioDeviceHandleData);
    np_mock_by_name("CMIMemoryLock", &NPM_CMIMemoryLock);
    np_mock_by_name("CMIMemoryRelease", &NPM_CMIMemoryRelease);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryLock",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("CMIMemoryRelease",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("AudioDeviceHandleData",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_AUDIO, &pld);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("AudioDeviceHandleData");
    np_unmock_by_name("CMIMemoryLock");
    np_unmock_by_name("CMIMemoryRelease");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataStopNegative(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};

    /* Assiciate runtime mocks */
    np_mock_by_name("AudioDeviceHandleDataStopped", &NPM_AudioDeviceHandleDataStopped);

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("AudioDeviceHandleDataStopped",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_STOP, NULL);
    NP_ASSERT_EQUAL(status, NOT_OK);

    np_unmock_by_name("AudioDeviceHandleDataStopped");
}

static void test_HandleRF4CEEvents_CheckRF4CEGenericRWDataStopPositive(void)
{
    STATUS status = NOT_OK;
    STATUS return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VOICE_PL_DATA pld = {0};

    /* Assiciate runtime mocks */
    np_mock_by_name("AudioDeviceHandleDataStopped", &NPM_AudioDeviceHandleDataStopped);

    return_value = OK;
    npf_status = NPF_API_returnAlways("AudioDeviceHandleDataStopped",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HandleRF4CEEvents(EV_RF4CE_GENERIC_RW_DATA_STOP, NULL);
    NP_ASSERT_EQUAL(status, OK);

    np_unmock_by_name("AudioDeviceHandleDataStopped");
}

