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
*  File Name       : test_cdi_hd.c
*  Description     : 
*  Author          : 
*  Module/Component: Graphics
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
#include <common.h>
#include "cdi_blitter.h"
#include "cdi.h"

/* Include mocks files */
#include "davinci/code/mock_cdi_iframesurface.h"
#include "davinci/code/mock_cdi_hd.h"
#include "cdi/blender/code/mock_cdi_blender.h"

void test_setInputResolution_1080i_iframereconfigure_supported(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    int32_t             returnValue = ERR_DAVINCI_OK;
    Dimension           data  = {0,0}; 
    NPF_EXPECT_PARAM    iframesurface_reconfigure_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
	NPF_DEBUG_PRINT("Entered test_setInputResolution"); 

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	/* 2. Assiciate runtime mocks */
    np_mock_by_name("iframesurface_getSurfaceDimension", &NPM_iframesurface_getSurfaceDimension);
    np_mock_by_name("iframesurface_reconfigure", &NPM_iframesurface_reconfigure);
	np_mock_by_name("setCdiDeviceAttributes", &NPM_setCdiDeviceAttributes);
	np_mock_by_name("CORE_SetScreenDimension", &NPM_CORE_SetScreenDimension);
    np_mock_by_name("clearAnimPlane", &NPM_clearAnimPlane);
	np_mock_by_name("clearBackBuffer", &NPM_clearBackBuffer);

	data.width  = 1920;
	data.height = 1080;
    npf_status = NPF_API_setParamAlways(
                        "iframesurface_getSurfaceDimension",
                        1,
                        &data,
                        sizeof(Dimension));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	npf_status = NPF_API_expectParamValueAlways(
                        "iframesurface_reconfigure",
                        &iframesurface_reconfigure_test_result,
                        0,
                        NULL,
                        0);
						
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
    /* Call the function under test */
    returnValue = setInputResolution(GRAPHICS_RESOLUTION_HD_1080i); 
    NP_ASSERT_EQUAL(returnValue, 0);
	NP_ASSERT_EQUAL(iframesurface_reconfigure_test_result, NPF_EXPECT_PARAM_FUNCTION_CALLED);
	
	/* Clean up mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	/* Remove mock assiciation */
    np_unmock_by_name("iframesurface_getSurfaceDimension");
    np_unmock_by_name("iframesurface_reconfigure");
	np_unmock_by_name("setCdiDeviceAttributes");
	np_unmock_by_name("CORE_SetScreenDimension");
	np_unmock_by_name("clearAnimPlane");
	np_unmock_by_name("clearBackBuffer");   
}

void test_setInputResolution_1080i_iframereconfigure_Notsupported(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    int32_t             returnValue = ERR_DAVINCI_OK;
    Dimension           data  = {0,0}; 
    NPF_EXPECT_PARAM    iframesurface_reconfigure_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
	NPF_DEBUG_PRINT("Entered test_setInputResolution"); 

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	/* 2. Assiciate runtime mocks */
    np_mock_by_name("iframesurface_getSurfaceDimension", &NPM_iframesurface_getSurfaceDimension);
    np_mock_by_name("iframesurface_reconfigure", &NPM_iframesurface_reconfigure);
	np_mock_by_name("setCdiDeviceAttributes", &NPM_setCdiDeviceAttributes);
	np_mock_by_name("CORE_SetScreenDimension", &NPM_CORE_SetScreenDimension);
    np_mock_by_name("clearAnimPlane", &NPM_clearAnimPlane);
	np_mock_by_name("clearBackBuffer", &NPM_clearBackBuffer);

	data.width  = 1280;
	data.height = 1080;
    npf_status = NPF_API_setParamAlways(
                        "iframesurface_getSurfaceDimension",
                        1,
                        &data,
                        sizeof(Dimension));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	npf_status = NPF_API_expectParamValueAlways(
                        "iframesurface_reconfigure",
                        &iframesurface_reconfigure_test_result,
                        0,
                        NULL,
                        0);
						
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
    /* Call the function under test */
    returnValue = setInputResolution(GRAPHICS_RESOLUTION_HD_1080i); 
    NP_ASSERT_EQUAL(returnValue, 0);
	NP_ASSERT_EQUAL(iframesurface_reconfigure_test_result, NPF_EXPECT_PARAM_NOT_CALLED);
	
	/* Clean up mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	/* Remove mock assiciation */
    np_unmock_by_name("iframesurface_getSurfaceDimension");
    np_unmock_by_name("iframesurface_reconfigure");
	np_unmock_by_name("setCdiDeviceAttributes");
	np_unmock_by_name("CORE_SetScreenDimension");
	np_unmock_by_name("clearAnimPlane");
	np_unmock_by_name("clearBackBuffer");
}

void test_setOutputResolution_2160p_when_input1080i(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    int32_t             returnValue = ERR_DAVINCI_OK;
    int32_t             data  = 0;
	Dimension           dimension_data  = {0,0};
    NPF_EXPECT_PARAM    iframesurface_reconfigure_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    NPF_EXPECT_PARAM    cdisurface_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
	NPF_DEBUG_PRINT("Entered test_setInputResolution"); 

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	/* 2. Assiciate runtime mocks */
    np_mock_by_name("iframesurface_getSurfaceDimension", &NPM_iframesurface_getSurfaceDimension);
    np_mock_by_name("iframesurface_reconfigure", &NPM_iframesurface_reconfigure);
	np_mock_by_name("setCdiDeviceAttributes", &NPM_setCdiDeviceAttributes);
	np_mock_by_name("CORE_SetScreenDimension", &NPM_CORE_SetScreenDimension);
    np_mock_by_name("clearAnimPlane", &NPM_clearAnimPlane);
	np_mock_by_name("clearBackBuffer", &NPM_clearBackBuffer);
	np_mock_by_name("clearPrimaryHDOutputSurface", &NPM_clearPrimaryHDOutputSurface);
    
	np_mock_by_name("cdiblender_isHDBlenderAvailable", &NPM_cdiblender_isHDBlenderAvailable);
	np_mock_by_name("CdiReconfigureHDOutputSurface", &NPM_CdiReconfigureHDOutputSurface);

    // Mock behaviour
	dimension_data.width  = 1920;
	dimension_data.height = 1080;
    npf_status = NPF_API_setParamAlways(
                        "iframesurface_getSurfaceDimension",
                        1,
                        &dimension_data,
                        sizeof(Dimension));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
    data = 1;
    npf_status = NPF_API_returnAlways(
                        "cdiblender_isHDBlenderAvailable",
                        &data,
                        sizeof(uint32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    // Expectation block						

    // Call the function under test
    returnValue = setInputResolution(GRAPHICS_RESOLUTION_HD_1080i); 
    NP_ASSERT_EQUAL(returnValue, 0);

    /* Call the function under test */
    returnValue = setOutputResolution(GRAPHICS_RESOLUTION_HD_ULTRAP); 
    uint32_t outputResolution = getOutputResolution();

    // Verification block
    NP_ASSERT_EQUAL(returnValue, 0);
	NP_ASSERT_EQUAL(outputResolution, GRAPHICS_RESOLUTION_HD_ULTRAP);
	
	/* Clean up mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
    /* Remove mock assiciation */
    np_unmock_by_name("iframesurface_getSurfaceDimension");
    np_unmock_by_name("iframesurface_reconfigure");
	np_unmock_by_name("setCdiDeviceAttributes");
	np_unmock_by_name("CORE_SetScreenDimension");
	np_unmock_by_name("clearAnimPlane");
	np_unmock_by_name("clearBackBuffer");
	np_unmock_by_name("clearPrimaryHDOutputSurface");
	np_unmock_by_name("cdiblender_isHDBlenderAvailable");
	np_unmock_by_name("CdiReconfigureHDOutputSurface");
}

