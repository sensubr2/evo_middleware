/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Intermodule includes */
#include "memman.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemitc_api.h"
#include "http_api_async.h"

/* Intramodule includes */
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_http.h"
#include "vcpwsc_cfg.h"
#include "vcpwsc_mem.h"

/* Novaprova framework headers */
#include <np.h>
#include "np_mock_framework.h"

#include "mock_vcpwsc_mgr.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define VCPWSC_DBG(params) //printf("vcpwsc_mgr.c %d> ", __LINE__); printf params; printf("\n");

/*Defines*/
#define VCPWSC_API_VERSION_1_0    "v1"
#define VCPWSC_API_VERSION_2_0    "v2"

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            VCPWSC_Init();
            /* Assiciate runtime mocks */
            np_mock_by_name("VCPWSC_SendHTTPRequest", &NPM_VCPWSC_SendHTTPRequest);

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
            np_unmock_by_name("VCPWSC_SendHTTPRequest");

            status = 0;
       }
       else
       {
            NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
            status = -2;
       }
       return (status);
}

static void test_VCPWSC_IsVcpwsServerAddressSet_Validateserver_addr_set(void)
{
    PL_VCPWSC_TASK_MSG msg;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    VCPWSC_SetServerInfo(&msg);
    VCPWSC_GetServerUrl();
    npf_status = VCPWSC_IsVcpwsServerAddressSet();
    NP_ASSERT_EQUAL(npf_status,TRUE);
}

static void test_VCPWSC_IsVcpwsServerAddressSet_Fail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    VCPWSC_SetServerInfo(NULL);
    VCPWSC_GetServerUrl();
    npf_status = VCPWSC_IsVcpwsServerAddressSet();
    NP_ASSERT_EQUAL(npf_status,FALSE);
}

static void  test_VCPWSC_SessionGetObjByReqHandle_NULLserver_addr_set(void)
{
    NPF_STATUS npf_status = VCPWSC_API_STATUS_OK;

    npf_status = VCPWSC_SessionGetObjByReqHandle(NULL,NULL);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_NOT_OK);
}

static void  test_VCPWSC_SessionGetObjByReqHandle_Checkforvalidsession_obj(void)
{
    VCPWSC_API_HANDLE request_handle = VCPWSC_API_STATUS_OK;
    VCPWSC_SESSION *session_obj;
    VCPWSC_SetSessionStatusByReqReqHandle(request_handle, TRUE);
    NPF_STATUS npf_status = VCPWSC_API_STATUS_NOT_OK;

    npf_status = VCPWSC_SessionGetObjByReqHandle(request_handle,&session_obj);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_OK);
}

static void  test_VCPWSC_SessionGetObjByReqHandle_CheckforInvalidsession_obj(void)
{
    VCPWSC_API_HANDLE request_handle = VCPWSC_API_STATUS_OK;
    VCPWSC_SESSION *session_obj;
    VCPWSC_SetSessionStatusByReqReqHandle(request_handle, FALSE);
    NPF_STATUS npf_status = VCPWSC_API_STATUS_OK;

    npf_status = VCPWSC_SessionGetObjByReqHandle(request_handle,&session_obj);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_NOT_OK);
}

static void  test_VCPWSC_SessionGetObjByHttpHandle_CheckforNullsession_obj(void)
{
    NPF_STATUS npf_status = VCPWSC_API_STATUS_OK;

    npf_status = VCPWSC_SessionGetObjByHttpHandle(NULL,NULL);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_NOT_OK);
}

static void  test_VCPWSC_VALIDSessionGetObjByHttpHandle_CheckforValidsession_obj(void)
{
    HTTP_API_Handle_t *http_handle = VCPWSC_API_STATUS_OK;
    VCPWSC_API_HANDLE request_handle = VCPWSC_API_STATUS_OK;
    VCPWSC_SESSION *session_obj;
    VCPWSC_SetSessionStatusByReqReqHandle(request_handle, TRUE);
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    npf_status = VCPWSC_SessionGetObjByHttpHandle(http_handle,&session_obj);
    NP_ASSERT_EQUAL(npf_status,NPF_STATUS_OK);
}

static void  test_VCPWSC_SessionGetObjByHttpHandle_CheckforInvalidsession_obj(void)
{
    HTTP_API_Handle_t *http_handle=VCPWSC_API_STATUS_OK;
    VCPWSC_API_HANDLE request_handle = VCPWSC_API_STATUS_OK;
    VCPWSC_SESSION *session_obj;
    VCPWSC_SetSessionStatusByReqReqHandle(request_handle, FALSE);
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    npf_status = VCPWSC_SessionGetObjByHttpHandle(http_handle,&session_obj);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_NOT_OK);
}

static void  test_VCPWSC_SetServerInfo_CheckforNULL_msg(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    npf_status=VCPWSC_SetServerInfo(NULL);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void  test_VCPWSC_SetServerInfo_CheckforNull_msgpayload(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg={0};
    msg.payload =NULL;

    npf_status=VCPWSC_SetServerInfo(&msg);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void  test_VCPWSC_SetServerInfo_Validatevcpws_server_location(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg={0};
    UBYTE vcpws_server_location;
    msg.payload =&vcpws_server_location;
    npf_status=VCPWSC_SetServerInfo(&msg);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_OK);
}

static void  test_VCPWSC_SetServerInfo_Validatevcpws_server_location_Repeat(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg={0};
    UBYTE vcpws_server_location;
    uint16_t Location_Repeat;
    for(Location_Repeat=0;Location_Repeat<2;Location_Repeat++)
       {
            msg.payload =&vcpws_server_location;
            npf_status=VCPWSC_SetServerInfo(&msg);
       }
        NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_OK);
}

static void  test_VCPWSC_SetServerInfo_NotValidVcpws_server_location(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    uint16_t i;
    UBYTE *ptr = NULL;
    PL_VCPWSC_TASK_MSG msg;
    msg.payload = malloc(300);

    ptr = msg.payload;
    for(i=0;i<300;i++)
    ptr[i]=1;

    npf_status=VCPWSC_SetServerInfo(&msg);
    NP_ASSERT_EQUAL(npf_status,NPF_STATUS_NOT_OK);
    free(ptr);
}

static void  test_VCPWSC_sendRequest__CheckforNULL_msg(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    npf_status = VCPWSC_SendRequest(NULL);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void  test_VCPWSC_sendRequest__CheckforNULL_msgpayload(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg={0};
    msg.payload =NULL;

    npf_status = VCPWSC_SendRequest(NULL);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_SendRequest_CheckforValidvcpwsc_session(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_STATUS return_value = VCPWSC_API_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg ={0};
    VCPWSC_REQUEST_INFO  l_request_info;
    PL_VCPWSC_SEND_REQUEST_MSG pl_send_request;
    VCPWSC_API_HANDLE request_handle = VCPWSC_API_STATUS_OK;

    pl_send_request.request_info=&l_request_info;
    msg.payload=&pl_send_request;
    VCPWSC_SetSessionStatusByReqReqHandle(request_handle, FALSE);

    return_value = VCPWSC_API_STATUS_OK;
    npf_status = NPF_API_returnAlways("VCPWSC_SendHTTPRequest",
                                      &return_value,
                                      sizeof(VCPWSC_API_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_SendRequest(&msg);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_OK);
}

static void test_VCPWSC_SendRequestCheckforInValidvcpwsc_session(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_STATUS return_value = VCPWSC_API_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg ={0};
    VCPWSC_REQUEST_INFO  l_request_info;
    PL_VCPWSC_SEND_REQUEST_MSG pl_send_request;
    VCPWSC_API_HANDLE request_handle = VCPWSC_API_STATUS_OK;

    pl_send_request.request_info=&l_request_info;
    msg.payload=&pl_send_request;
    VCPWSC_SetSessionStatusByReqReqHandle(request_handle, TRUE);

    npf_status = VCPWSC_SendRequest(&msg);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_NOT_OK);
}

