/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <stdint.h>

#if (defined ENABLE_SYNC_AND_GO) && defined(ENABLE_MEDIA_GATEWAY)
#include <string.h>

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h"

#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"

/* System common headers */
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisienq.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_upnp.h"
#include "apicommon.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif


/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
/* Intermodule includes*/
#include "xt_t048.h"
#include "ca_core.h"
#include "httpserver_api.h"
#include "content_util.h"
#include "ms.h"
#include "sac_support.h"

/* Component Includes */
#include "coredbg.h"
#include "content_util.h"

#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_log.h"

#include "sac_support.h"
#include "api_upnp.h"
#ifndef ENABLE_VWS_SUPPORT
#include "ums_dm_mw_if.h"
#endif

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "ppm_session.h"
#endif

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

#include "hnsm_srv_transfer.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Include mocks files */
#include "mock_hnsm_srv_transfer.h"



/**************************************************************************************
									GLOBALS
 **************************************************************************************/


/**************************************************************************************
								STATIC FUNCTIONS DECLARATION
 **************************************************************************************/

/**************************************************************************************
								EXTERNAL FUNCTIONS
 **************************************************************************************/
/* Function used to register and de-register the handler for Session events */
static int set_up(void)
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

static void test_HNSMS_Transfer_ProcessTransferStartRequest( void )
{
    HNSM_INT_STATUS returnValue;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;	
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
	
   PL_REQUEST_START_CONTENT_TRANSFER test_payload = {0};	

   /* Redirect the actual function to mock function */
   np_mock_by_name("HNSMS_Transfer_CreateSession", &mock_HNSMS_Transfer_CreateSession);

    /*sync and go transfer*/
    test_payload.context_id = 4;
    strcpy(test_payload.content_id, "PEL:PVR://3221225477");
    test_payload.offset = 0;

    /* Setting mock HNSMS_Transfer_CreateSession */
    returnValue = HNSM_INT_STATUS_OK;

    npf_status = NPF_API_returnAlways("HNSMS_Transfer_CreateSession",
                        &returnValue,
                        sizeof(returnValue));	
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HNSMS_Transfer_ProcessTransferStartRequest( &test_payload);	
	/* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, HNSM_INT_STATUS_OK);
}


static void test_HNSMS_Transfer_ProcessTransferStartRequest_checkPayloadContextId( void )
{
   HNSM_INT_STATUS returnValue;
   HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;	
   NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
	
   PL_REQUEST_START_CONTENT_TRANSFER test_payload = {0};	

   /* Redirect the actual function to mock function */
   np_mock_by_name("HNSMS_Transfer_CreateSession", &mock_HNSMS_Transfer_CreateSession);

    /*sync and go transfer*/
    test_payload.context_id = CONTEXT_ID_INVALID;
    strcpy(test_payload.content_id, (UBYTE*) "PEL:PVR://3221225477");	
    test_payload.offset = 0;

    /* Setting mock HNSMS_Transfer_CreateSession */
    returnValue = HNSM_INT_STATUS_OK;

    npf_status = NPF_API_returnAlways("HNSMS_Transfer_CreateSession",
                        &returnValue,
                        sizeof(returnValue));	
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HNSMS_Transfer_ProcessTransferStartRequest( &test_payload);	
	/* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, HNSM_INT_STATUS_NOT_OK);
}

static void test_HNSMS_Transfer_ProcessTransferStartRequest_checkPayloadContentId( void )
{
   HNSM_INT_STATUS returnValue;
   HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;	
   NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
	
   PL_REQUEST_START_CONTENT_TRANSFER test_payload = {0};	

   /* Redirect the actual function to mock function */
   np_mock_by_name("HNSMS_Transfer_CreateSession", &mock_HNSMS_Transfer_CreateSession);

    /*sync and go transfer*/
    test_payload.context_id = 1;
    test_payload.content_id[0] = '\0';
    test_payload.offset = 0;

    /* Setting mock HNSMS_Transfer_CreateSession */
    returnValue = HNSM_INT_STATUS_OK;

    npf_status = NPF_API_returnAlways("HNSMS_Transfer_CreateSession",
                        &returnValue,
                        sizeof(returnValue));	
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HNSMS_Transfer_ProcessTransferStartRequest( &test_payload);	
	/* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, HNSM_INT_STATUS_NOT_OK);
}
#endif /* ENABLE_SYNC_AND_GO */

