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
*  Project Name          :  PIP & Future enhancement for CORE 4.0
*  Task/Module Name      :  SERVICE MONITOR
*  File Name             :  context.c
*  Author                :  Nitin Srivastava
*  Originated            :  09/03/2012 16:00
*
*  Description           :  File which have all the information related to Default Context
*                        :
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

#include <stdio.h>
#include <stdint.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_av.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apihdtv.h"
#include "apicontext.h"

/* Intermodule includes */
#include "tv_core.h"
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "coredbg.h"
#include "ed_edid.h"
#include "hdtv.h"
#include "svmcontext.h"
#include "pes.h"


/* Intramodule includes */
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#include "servctrl.h"
#include "context.h"
#include "svmopctl.h"
#include "svmar.h"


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
        InitialiseContexts();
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


static void test_APIInitialiseContext_CheckNullForContext(void)
{
    STATUS status = NOT_OK;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    status = APIInitialiseContext(NULL, &context_id);

    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


static void test_APIInitialiseContext_CheckNullForContextID(void)
{
    STATUS status = NOT_OK;
    CONTEXT context;

    status = APIInitialiseContext(&context, NULL);

    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


static void test_APIInitialiseContext_CheckMaxContextAvailibilty(void)
{
    STATUS status = NOT_OK;
    CONTEXT context;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    USHORT slot = 0;

    for (slot = 0; slot < (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT); slot++)
    {
        context_id = CONTEXT_ID_INVALID;
        status = APIInitialiseContext(&context, &context_id);
        NP_ASSERT_EQUAL(status, OK);
        NP_ASSERT_NOT_EQUAL(context_id, CONTEXT_ID_INVALID);
    }
    context_id = CONTEXT_ID_INVALID;
    status = APIInitialiseContext(&context, &context_id);

    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(context_id, CONTEXT_ID_INVALID);
}


static void test_APIGetNoOfContexts_CheckNullForMaxNoContexts(void)
{
    STATUS status = NOT_OK;
    USHORT used_no_contexts;

    status = APIGetNoOfContexts(NULL, &used_no_contexts);

    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


static void test_APIGetNoOfContexts_CheckNullForUsedNoContexts(void)
{
    STATUS status = NOT_OK;
    USHORT max_no_contexts;

    status = APIGetNoOfContexts(&max_no_contexts, NULL);

    NP_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
}


static void test_APIGetNoOfContexts_CheckNoOfContextsPositive(void)
{
    STATUS status = NOT_OK;
    USHORT max_no_contexts;
    USHORT used_no_contexts;
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    SVM_PL_USED_CONTEXT payload = {NULL};
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    SVM_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.used_no_contexts = &used_no_contexts;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                &set_my_value_test_result,
                                                1,
                                                &payload,
                                                sizeof(SVM_PL_USED_CONTEXT));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(SVM_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIGetNoOfContexts(&max_no_contexts, &used_no_contexts);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(max_no_contexts, (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT));
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}


static void test_APIGetNoOfContexts_CheckNoOfContextsNegative(void)
{
    STATUS status = NOT_OK;
    USHORT max_no_contexts;
    USHORT used_no_contexts;
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    SVM_PL_USED_CONTEXT payload = {NULL};
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    SVM_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */

    return_value = OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.used_no_contexts = &used_no_contexts;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                    &set_my_value_test_result,
                                                    1,
                                                    &payload,
                                                    sizeof(SVM_PL_USED_CONTEXT));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    returned_payload.status = NOT_OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(SVM_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIGetNoOfContexts(&max_no_contexts, &used_no_contexts);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(max_no_contexts, (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT));
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_APIGetNoOfContexts_MessagePostFail(void)
{
    STATUS status = NOT_OK;
    USHORT max_no_contexts;
    USHORT used_no_contexts;
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = NOT_OK;
    SVM_PL_USED_CONTEXT payload = {NULL};
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    SVM_PL_SYNC_RETURN returned_payload = {0};

    /* Setup mock behaviour */

    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("OSQEasyPostSyncTimeout",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    payload.used_no_contexts = &used_no_contexts;
    npf_status = NPF_API_expectParamValueAlways("OSQEasyPostSyncTimeout",
                                                    &set_my_value_test_result,
                                                    1,
                                                    &payload,
                                                    sizeof(SVM_PL_USED_CONTEXT));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    returned_payload.status = OK;
    npf_status = NPF_API_setParamAlways("OSQEasyPostSyncTimeout",
                                        8,
                                        &returned_payload,
                                        sizeof(SVM_PL_SYNC_RETURN));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = APIGetNoOfContexts(&max_no_contexts, &used_no_contexts);

    /* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(max_no_contexts, (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT));
    NP_ASSERT_EQUAL(set_my_value_test_result, NPF_EXPECT_PARAM_OK);
}

static void test_GetDefaultContextDecoder_CheckPrimary(void)
{
    DEVICE_NO decoder = INVALID_DEVICE;

    decoder = GetDefaultContextDecoder();

    NP_ASSERT_NOT_EQUAL(decoder, INVALID_DEVICE);
}


static void test_ActionGetUsedContexts_CheckMaxUsedContexts(void)
{
    STATUS status = NOT_OK;
    USHORT used_no_contexts;
    CONTEXT context;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    USHORT slot = 0;
    SVM_PL_USED_CONTEXT pload;

    for (slot = 0; slot < (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT); slot++)
    {
        context_id = CONTEXT_ID_INVALID;
        status = APIInitialiseContext(&context, &context_id);
        NP_ASSERT_EQUAL(status, OK);
        NP_ASSERT_NOT_EQUAL(context_id, CONTEXT_ID_INVALID);
    }

    pload.used_no_contexts = &used_no_contexts;
    status = ActionGetUsedContexts(&pload);
    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(used_no_contexts, (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT));
}


