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
*  File Name             :  test_voicedatabuffer.c
*  Author                :  sabarinath T
*  Originated            :  04/04/2017 16:00
*
*  Description           :  All NP test cases for voicedatabuffer.c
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
#include "audio_dev_interface.h"
#include "audio_data_source.h"
#include "voicerecogtask.h"
#include "voicedatabuffer.h"
#include "process_rf4ce_generic_rw.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Mock includes */
#include "mock_ucos_opt.h"
#include "mock_process_rf4ce_generic_rw.h"

extern RF4CE_GENERIC_RW_DATA_BUFFER *GetRF4CEGenericRWDataBuff(void);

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

static void test_ProcessRf4ceBufferData_CheckBufferNotAvailable(void)
{
    STATUS status = NOT_OK;
    BOOLEAN return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;
        
    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = 0;
    pf_rf4ce_genrwdata_buff->write_offset = 0;

    return_value = OK;
    npf_status = NPF_API_returnAlways("ProcessRF4CEGenericRWData",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = ProcessRf4ceBufferData();
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 0);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 0);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_ProcessRf4ceBufferData_CheckBufferAvailable(void)
{
    STATUS status = NOT_OK;
    BOOLEAN return_value;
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

    status = ProcessRf4ceBufferData();
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 1);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_ProcessRf4ceBufferData_CheckRF4CEGenericRWDataFail(void)
{
    STATUS status = NOT_OK;
    BOOLEAN return_value;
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

    status = ProcessRf4ceBufferData();
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 1);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_ProcessRf4ceBufferData_CheckWrapperRoundCase(void)
{
    STATUS status = NOT_OK;
    BOOLEAN return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;
        
    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = RF4CE_GENERIC_RW_DATA_BUFFER_MAX;
    pf_rf4ce_genrwdata_buff->write_offset = 1;

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("ProcessRF4CEGenericRWData",
                                        &return_value,
                                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = ProcessRf4ceBufferData();
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 1);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_CopyRF4CEGernericRWDataToBuffer_CheckPositive(void)
{
    STATUS status = NOT_OK;
    BOOLEAN return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_genrw = {0};
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = 0;
    pf_rf4ce_genrwdata_buff->write_offset = 0;

    status = CopyRF4CEGernericRWDataToBuffer(&rf4ce_genrw);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 0);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_CopyRF4CEGernericRWDataToBuffer_CheckBufferNotAvailable(void)
{
    STATUS status = NOT_OK;
    BOOLEAN return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_genrw = {0};
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = RF4CE_GENERIC_RW_DATA_BUFFER_MAX;
    pf_rf4ce_genrwdata_buff->write_offset = RF4CE_GENERIC_RW_DATA_BUFFER_MAX-1;

    status = CopyRF4CEGernericRWDataToBuffer(&rf4ce_genrw);
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, RF4CE_GENERIC_RW_DATA_BUFFER_MAX);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, RF4CE_GENERIC_RW_DATA_BUFFER_MAX-1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

static void test_CopyRF4CEGernericRWDataToBuffer_CheckWrapperRoundCase(void)
{
    STATUS status = NOT_OK;
    BOOLEAN return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_genrw = {0};
    RF4CE_GENERIC_RW_DATA_BUFFER *pf_rf4ce_genrwdata_buff = NULL;

    /* Assiciate runtime mocks */
    np_mock_by_name("OSSemPend", &NPM_OSSemPend);
    np_mock_by_name("OSSemPost", &NPM_OSSemPost);

    pf_rf4ce_genrwdata_buff = GetRF4CEGenericRWDataBuff();
    pf_rf4ce_genrwdata_buff->read_offset = 1;
    pf_rf4ce_genrwdata_buff->write_offset = RF4CE_GENERIC_RW_DATA_BUFFER_MAX;

    status = CopyRF4CEGernericRWDataToBuffer(&rf4ce_genrw);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->read_offset, 1);
    NP_ASSERT_EQUAL(pf_rf4ce_genrwdata_buff->write_offset, 1);

    np_unmock_by_name("OSSemPend");
    np_unmock_by_name("OSSemPost");
}

