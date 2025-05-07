/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : test_hdtvapi.c
*  Description     :
*  Author          :
*  Module/Component: core_4_0
*  Date            :
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

/* ....... COMPLETE FILE HEADER, SKIPPED HERE ....... */
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <semaphore.h>
#include <string.h>

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Include mocks files */
#include "servmon/code/mock_hdtv.h"
#include "servmon/code/mock_hdtvapi.h"

#ifdef ENABLE_AUTO_EDID_SUPPORT
void test_APISetAVPortResolution_with_2160_Auto_RefreshRate(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    STATUS              returnValue;
	BOOLEAN             auto_resolution_enabled;
    VIDEO_MODE          data;
	AV_OUTPUT_PORT      port;
	NPF_EXPECT_PARAM    HDTVGetEDIDPreferedRefreshRate_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
	NPF_EXPECT_PARAM    HDTVSetResolutionRequest_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
	NPF_EXPECT_PARAM    HDTVGetEDIDPreferedVideoMode_test_result = NPF_EXPECT_PARAM_NOT_CALLED;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	/* 2. Assiciate runtime mocks */
    np_mock_by_name("HDTVGetEDIDPreferedRefreshRate", &NPM_HDTVGetEDIDPreferedRefreshRate);
    np_mock_by_name("IsAutoResolutionEnabled", &NPM_IsAutoResolutionEnabled);
	np_mock_by_name("ConvertAPIPortToPort", &NPM_ConvertAPIPortToPort);
	np_mock_by_name("HDTVSetResolutionRequest", &NPM_HDTVSetResolutionRequest);
	np_mock_by_name("HDTVGetEDIDPreferedVideoMode", &NPM_HDTVGetEDIDPreferedVideoMode);

	returnValue = OK;
    npf_status = NPF_API_returnAlways(
                        "HDTVGetEDIDPreferedRefreshRate",
                        &returnValue,
                        sizeof(uint32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	data.resolution  = 9;
	data.refresh_rate = 2;
	npf_status = NPF_API_setParamAlways(
                        "HDTVGetEDIDPreferedRefreshRate",
                        2,
                        &data,
                        sizeof(VIDEO_MODE));
	NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	auto_resolution_enabled = FALSE;
    npf_status = NPF_API_returnAlways(
                        "IsAutoResolutionEnabled",
                        &auto_resolution_enabled,
                        sizeof(BOOLEAN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	npf_status = NPF_API_expectParamValueAlways(
                        "HDTVGetEDIDPreferedVideoMode",
                        &HDTVGetEDIDPreferedVideoMode_test_result,
                        0,
                        NULL,
                        0);
	NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	npf_status = NPF_API_expectParamValueAlways(
                        "HDTVSetResolutionRequest",
                        &HDTVSetResolutionRequest_test_result,
                        0,
                        NULL,
                        0);
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Call the function under test */
	port = HDMI_AV_PORT;
    returnValue = APISetAVPortResolution(port,data);
    NP_ASSERT_EQUAL(returnValue, OK);
	NP_ASSERT_EQUAL(HDTVSetResolutionRequest_test_result, NPF_EXPECT_PARAM_FUNCTION_CALLED);
	NP_ASSERT_EQUAL(HDTVGetEDIDPreferedVideoMode_test_result, NPF_EXPECT_PARAM_NOT_CALLED);


	/* Clean up mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	/* Remove mock assiciation */
    np_unmock_by_name("HDTVGetEDIDPreferedRefreshRate");
    np_unmock_by_name("IsAutoResolutionEnabled");
	np_unmock_by_name("ConvertAPIPortToPort");
	np_unmock_by_name("HDTVSetResolutionRequest");
	np_unmock_by_name("HDTVGetEDIDPreferedVideoMode");
}

void test_APISetAVPortResolution_with_2160_Auto_RefreshRate_in_Auto_mode(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    BOOLEAN             auto_resolution_enabled;
    VIDEO_MODE          data;
	STATUS              returnValue;
	AV_OUTPUT_PORT      port;
    NPF_EXPECT_PARAM    HDTVGetEDIDPreferedRefreshRate_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
	NPF_EXPECT_PARAM    HDTVSetResolutionRequest_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
	NPF_EXPECT_PARAM    HDTVGetEDIDPreferedVideoMode_test_result = NPF_EXPECT_PARAM_NOT_CALLED;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	/* 2. Assiciate runtime mocks */
    np_mock_by_name("HDTVGetEDIDPreferedRefreshRate", &NPM_HDTVGetEDIDPreferedRefreshRate);
    np_mock_by_name("IsAutoResolutionEnabled", &NPM_IsAutoResolutionEnabled);
	np_mock_by_name("ConvertAPIPortToPort", &NPM_ConvertAPIPortToPort);
	np_mock_by_name("HDTVSetResolutionRequest", &NPM_HDTVSetResolutionRequest);
	np_mock_by_name("HDTVGetEDIDPreferedVideoMode", &NPM_HDTVGetEDIDPreferedVideoMode);

	auto_resolution_enabled = TRUE;
    npf_status = NPF_API_returnAlways(
                        "IsAutoResolutionEnabled",
                        &auto_resolution_enabled,
                        sizeof(BOOLEAN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	npf_status = NPF_API_expectParamValueAlways(
                        "HDTVGetEDIDPreferedRefreshRate",
                        &HDTVGetEDIDPreferedRefreshRate_test_result,
                        0,
                        NULL,
                        0);
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	npf_status = NPF_API_expectParamValueAlways(
                        "HDTVGetEDIDPreferedVideoMode",
                        &HDTVGetEDIDPreferedVideoMode_test_result,
                        0,
                        NULL,
                        0);
	NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	npf_status = NPF_API_expectParamValueAlways(
                        "HDTVSetResolutionRequest",
                        &HDTVSetResolutionRequest_test_result,
                        0,
                        NULL,
                        0);
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Call the function under test */
	port = HDMI_AV_PORT;
	data.resolution  = 9;
	data.refresh_rate = 1;
    returnValue = APISetAVPortResolution(port,data);
    NP_ASSERT_EQUAL(returnValue, OK);
	NP_ASSERT_EQUAL(HDTVSetResolutionRequest_test_result, NPF_EXPECT_PARAM_FUNCTION_CALLED);
	NP_ASSERT_EQUAL(HDTVGetEDIDPreferedVideoMode_test_result, NPF_EXPECT_PARAM_FUNCTION_CALLED);
	NP_ASSERT_EQUAL(HDTVGetEDIDPreferedRefreshRate_test_result, NPF_EXPECT_PARAM_NOT_CALLED);

	/* Clean up mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	/* Remove mock assiciation */
    np_unmock_by_name("HDTVGetEDIDPreferedRefreshRate");
    np_unmock_by_name("IsAutoResolutionEnabled");
	np_unmock_by_name("ConvertAPIPortToPort");
	np_unmock_by_name("HDTVSetResolutionRequest");
	np_unmock_by_name("HDTVGetEDIDPreferedVideoMode");
}
#endif