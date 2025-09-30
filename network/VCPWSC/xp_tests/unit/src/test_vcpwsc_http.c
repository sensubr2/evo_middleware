/*Includes*/

/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Intermodule includes */
#include "memman.h"
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemutil_ctx.h"
#include "systemutil_dlist.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "http_api_async.h"

/* Intramodule includes */
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_http.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"

/* Novaprova framework headers */
#include <np.h>
#include "np_mock_framework.h"

#include "mock_vcpwsc_http.h"

/*Defines*/
#define VCPWSC_DBG(params) //printf("vcpwsc_http.c %d> ", __LINE__); printf params; printf("\n");

#define VCPWSC_DESIRED_RESPONSE_FORMAT "application/JSON"
#define VCPWSC_USER_AGENT "NDS VCPWSC"

UBYTE Dummymalloc[500];

VCPWSC_HTTP_RESPONSE_NODE response_node_data;
VCPWSC_HTTP_RESPONSE_CHUNK response_chunk;
struct _SYSTEMUTIL_DLIST_LIST_NODE_TAG_ node;

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            VCPWSC_Init();
            /* Assiciate runtime mocks */
            np_mock_by_name("HTTP_API_Init", &NPM_HTTP_API_Init);
            np_mock_by_name("HTTP_API_ASYNC_Init", &NPM_HTTP_API_ASYNC_Init);
            np_mock_by_name("HTTP_API_ASYNC_CreateQueue", &NPM_HTTP_API_ASYNC_CreateQueue);
            np_mock_by_name("HTTP_API_ASYNC_Set_Inactivity_Timeout", &NPM_HTTP_API_ASYNC_Set_Inactivity_Timeout);
            np_mock_by_name("VCPWSC_SessionGetObjByHttpHandle", &NPM_VCPWSC_SessionGetObjByHttpHandle);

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
            np_unmock_by_name("HTTP_API_Init");
            np_unmock_by_name("HTTP_API_ASYNC_Init");
            np_unmock_by_name("HTTP_API_ASYNC_CreateQueue");
            np_unmock_by_name("HTTP_API_ASYNC_Set_Inactivity_Timeout");
            np_unmock_by_name("VCPWSC_SessionGetObjByHttpHandle");

            status = 0;
       }
       else
       {
            NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
            status = -2;
       }
       return (status);
}

static void test_VCPWSC_InitialiseHTTP_CheckforuninitialiseHTTP(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = HTTP_API_E_OK;

    return_value = HTTP_API_E_INTERNAL_ERROR;
    npf_status = NPF_API_returnAlways("HTTP_API_Init",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_InitialiseHTTP();
    NP_ASSERT_EQUAL(npf_status,NPF_STATUS_NOT_OK);
}

static void test_VCPWSC_InitialiseHTTP_CheckforvalidInitialiseHTTP(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = HTTP_API_E_INTERNAL_ERROR;

    return_value = HTTP_API_E_OK;
    npf_status = NPF_API_returnAlways("HTTP_API_Init",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = HTTP_API_E_OK;
    npf_status = NPF_API_returnAlways("HTTP_API_ASYNC_Init",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = HTTP_API_ASYNC_THR_PRIORITY_DEFAULT;
    npf_status = NPF_API_returnAlways("HTTP_API_ASYNC_CreateQueue",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = HTTP_API_E_OK;
    npf_status = NPF_API_returnAlways("HTTP_API_ASYNC_Set_Inactivity_Timeout",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_InitialiseHTTP();
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_OK);
}

static void test_VCPWSC_InitialiseHTTP_CheckforInitialiseHTTP_Fail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = HTTP_API_E_INTERNAL_ERROR;

    return_value = HTTP_API_E_INTERNAL_ERROR;
    npf_status = NPF_API_returnAlways("VCPWSC_SendHTTPRequest",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = HTTP_API_E_INTERNAL_ERROR;
    npf_status = NPF_API_returnAlways("HTTP_API_ASYNC_Init",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = HTTP_API_ASYNC_DEFAULT_INACTIVE_TIMEOUT;
    npf_status = NPF_API_returnAlways("HTTP_API_ASYNC_CreateQueue",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = HTTP_API_E_INTERNAL_ERROR;
    npf_status = NPF_API_returnAlways("HTTP_API_ASYNC_Set_Inactivity_Timeout",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_InitialiseHTTP();
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_NOT_OK);
}
static void test_VCPWSC_HTTPDataReceived_CheckforNULLmsg(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_STATUS return_value = VCPWSC_API_STATUS_OK;
    PL_VCPWSC_TASK_MSG mgs={0};

    npf_status = VCPWSC_HTTPDataReceived(&mgs);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_HTTPDataReceived_CheckforNULLmsg_payload(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_STATUS return_value = VCPWSC_API_STATUS_OK;
    PL_VCPWSC_TASK_MSG mgs;
    mgs.payload = NULL;

    npf_status = VCPWSC_HTTPDataReceived(&mgs);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}


static void test_VCPWSC_HTTPDataReceived_CheckforvalidHTTPData(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_STATUS return_value = VCPWSC_API_STATUS_OK;
    PL_VCPWSC_TASK_MSG mgs={0};
    VCPWSC_SESSION vcpwsc_session = {0};
    UBYTE session_handle;
    UBYTE buffer_res;

    VCPWSC_HTTP_RESPONSE http_response;
    vcpwsc_session.cancel_requested = TRUE;

    http_response.http_session_hdl = &session_handle;
    http_response.response_buffer = &buffer_res;
    mgs.payload = &http_response;

    return_value = VCPWSC_API_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways("VCPWSC_SessionGetObjByHttpHandle",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_HTTPDataReceived(&mgs);
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_OK);
}


