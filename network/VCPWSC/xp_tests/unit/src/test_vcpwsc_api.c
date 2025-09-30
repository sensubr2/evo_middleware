
/*Includes*/
/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Intermodule includes */
#include "http_api_async.h"
#include "memman.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlocator.h"

#include "vcpwsc_init.h"
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"
/* Novaprova framework headers */
#include <np.h>
#include "np_mock_framework.h"

#include "mock_vcpwsc_api.h"

#define VCPWSC_DBG(params);

UBYTE Dummymalloc[500];
void *mallocaAddress = NULL;

static int set_up(void)
{
    int status = -1;

        /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            VCPWSC_Init();
            /* Assiciate runtime mocks */
            np_mock_by_name("VCPWSC_PostEvent", &NPM_VCPWSC_PostEvent);
            np_mock_by_name("VCPWSC_MemPoolAllocateMemory", &NPM_VCPWSC_MemPoolAllocateMemory);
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
            np_unmock_by_name("VCPWSC_PostEvent");
            np_unmock_by_name("VCPWSC_MemPoolAllocateMemory");
            status = 0;
       }
       else
       {
            NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
            status = -2;
       }
       return (status);
}

static void test_VCPWSC_API_SetServerLocation_CheckNullForVcpwscServerUrl(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    UBYTE *vcpws_Server_url = NULL;

    npf_status = VCPWSC_API_SetServerLocation(vcpws_Server_url);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_SetServerLocation_CheckNullForVcpwscServerUrl_length(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    UBYTE vcpws_Server_url = NULL;;

    npf_status = VCPWSC_API_SetServerLocation(&vcpws_Server_url);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_SetServerLocation_Checkmemory_unavailable(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    UBYTE *vcpws_Server_url="www.dbsproject.com";

    npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                    &mallocaAddress,
                                    sizeof(uint32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_API_SetServerLocation(vcpws_Server_url);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_MEMORY_UNAVAILABLE);
}

static void test_VCPWSC_API_SetServerLocation_ValidateVCPWSC_PostEvent(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = NOT_OK;
    PL_VCPWSC_TASK_MSG pl_msg = {0};
    UBYTE *vcpwsc_server_url;
    mallocaAddress =(uint32_t *)&Dummymalloc[0];
    npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                      &mallocaAddress,
                                      sizeof(uint32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    return_value = OK;
    npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_API_SetServerLocation(vcpwsc_server_url);
    NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_OK);
}

static void test_VCPWSC_API_SetServerLocation_NOTValidateVCPWSC_PostEvent(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG pl_msg = {0};
    uint32_t ServerUrl_NOT_OK =0x30000U;
    UBYTE *vcpwsc_server_url;

    mallocaAddress =(uint32_t *)&Dummymalloc[0];
    npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                      &mallocaAddress,
                                      sizeof(uint32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                      &ServerUrl_NOT_OK,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_API_SetServerLocation(vcpwsc_server_url);
    NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_NOT_OK);
}

static void test_VCPWSC_API_SendRequest_checkNULLRequestInfo(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_REQUEST_INFO  *request = NULL;
    VCPWSC_API_RESPONSE_CB  response;
    VCPWSC_API_HANDLE response_handle;

    npf_status = VCPWSC_API_SendRequest(request,response,&response_handle);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_SendRequest_checkNULLRequest_cb(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_REQUEST_INFO  *request;
    VCPWSC_API_RESPONSE_CB  response = NULL;
    VCPWSC_API_HANDLE response_handle;

    npf_status = VCPWSC_API_SendRequest(request,response,&response_handle);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_SendRequest_checkNULL_API_Handle(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_REQUEST_INFO  *request;
    VCPWSC_API_RESPONSE_CB  response;
    VCPWSC_API_HANDLE response_handle = NULL;

    npf_status = VCPWSC_API_SendRequest(request,response,&response_handle);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_SendRequest_checkNULLRequestInfoPARAM(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_REQUEST_INFO  request;
    VCPWSC_API_RESPONSE_CB  response;
    VCPWSC_API_HANDLE response_handle;
    request.param = NULL;

    npf_status = VCPWSC_API_SendRequest(&request,response,&response_handle);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_SendRequest_checkNULLRequestInfonum_param(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_REQUEST_INFO  request;
    VCPWSC_API_RESPONSE_CB  response;
    VCPWSC_API_HANDLE response_handle;
    request.num_params= NULL;

    npf_status = VCPWSC_API_SendRequest(&request,response,&response_handle);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}


static void test_VCPWSC_API_SendRequest_VOICE_COMMAND_Fail(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));

    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT;
            request_info.param[loop_cnt].param_data=NULL;
        }
        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_INVALID_PARAMETER);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_VERSION_ID_Fail(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));

    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_API_VERSION_ID;
            request_info.param[loop_cnt].param_data=NULL;
        }
        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_INVALID_PARAMETER);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_STB_ID_Fail(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));

    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_STB_ID;
            request_info.param[loop_cnt].param_data=NULL;
        }
        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_INVALID_PARAMETER);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_STB_CATALOG_ID_Fail(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));
    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_STB_CATALOG_ID;
            request_info.param[loop_cnt].param_data=NULL;
        }
        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_INVALID_PARAMETER);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_LANGUAGE_Fail(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));
    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_LANGUAGE;
            request_info.param[loop_cnt].param_data=NULL;
        }
        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_INVALID_PARAMETER);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_SendRequest_Fail(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));
    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_INVALID;
            request_info.param[loop_cnt].param_data=NULL;
        }
        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_INVALID_PARAMETER);
        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_Check_memory_unavilable(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    PL_VCPWSC_SEND_REQUEST_MSG  send_request;
    SYSTEM_STATUS return_value = NOT_OK;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;
    char* src = "abcdefg";

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));

    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT;
            request_info.param[loop_cnt].param_data= APIMalloc(VOICE_COMMAND_TEXT_MAX_LEN);
            strcpy_s(request_info.param[loop_cnt].param_data,VOICE_COMMAND_TEXT_MAX_LEN,src);
        }
        npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                          &mallocaAddress,
                                          sizeof(uint32_t));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_MEMORY_UNAVAILABLE);

        APIFree(request_info.param[loop_cnt].param_data);
        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_ValidateVCPWSC_API_PARAM_TYPE(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    SYSTEM_STATUS return_value = NOT_OK;
    uint16_t i;
    uint8_t *ptr = NULL;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    char* src = "abcdefg";
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));

    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT;
            request_info.param[loop_cnt].param_data= APIMalloc(VOICE_COMMAND_TEXT_MAX_LEN);
            strcpy_s(request_info.param[loop_cnt].param_data,VOICE_COMMAND_TEXT_MAX_LEN,src);
        }

        mallocaAddress =(uint32_t *)&Dummymalloc[0];
        npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                          &mallocaAddress,
                                          sizeof(uint32_t));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        return_value = VCPWSC_API_STATUS_OK;
        npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                          &return_value,
                                          sizeof(SYSTEM_STATUS));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_OK);

        APIFree(request_info.param[loop_cnt].param_data);
        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_ValidateVCPWSC_VERSION_ID(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    SYSTEM_STATUS return_value = NOT_OK;
    uint16_t i;
    uint8_t *ptr = NULL;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));

    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_API_VERSION_ID;
            request_info.param[loop_cnt].param_data=1U;
        }
        mallocaAddress =(uint32_t *)&Dummymalloc[0];
        npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                          &mallocaAddress,
                                          sizeof(uint32_t));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        return_value = VCPWSC_API_STATUS_OK;
        npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                          &return_value,
                                          sizeof(SYSTEM_STATUS));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_OK);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_ValidateVCPWSC_STB_ID(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    SYSTEM_STATUS return_value = NOT_OK;
    uint16_t i;
    uint8_t *ptr = NULL;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));
    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_STB_ID;
            request_info.param[loop_cnt].param_data= 12345678;
        }
        mallocaAddress =(uint32_t *)&Dummymalloc[0];
        npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                          &mallocaAddress,
                                          sizeof(uint32_t));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        return_value = VCPWSC_API_STATUS_OK;
        npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                          &return_value,
                                          sizeof(SYSTEM_STATUS));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_OK);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_ValidateVCPWSC_STB_CATALOG_ID(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    SYSTEM_STATUS return_value = NOT_OK;
    uint16_t i;
    uint8_t *ptr = NULL;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));
    if(request_info.param!=NULL)
    {

        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_STB_CATALOG_ID;
            request_info.param[loop_cnt].param_data=56735;
        }

        mallocaAddress =(uint32_t *)&Dummymalloc[0];
        npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                          &mallocaAddress,
                                          sizeof(uint32_t));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        return_value = VCPWSC_API_STATUS_OK;
        npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                         &return_value,
                                         sizeof(SYSTEM_STATUS));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_OK);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_ValidateVCPWSC_LANGUAGE(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    SYSTEM_STATUS return_value = NOT_OK;
    uint16_t i;
    uint8_t *ptr = NULL;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    VCPWSC_API_RESPONSE_CB   response_cbk;

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));

    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_LANGUAGE;
            request_info.param[loop_cnt].param_data="ENG";
        }

        mallocaAddress =(uint32_t *)&Dummymalloc[0];
        npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                           &mallocaAddress,
                                           sizeof(uint32_t));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        return_value = VCPWSC_API_STATUS_OK;
        npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                          &return_value,
                                          sizeof(SYSTEM_STATUS));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_OK);

        APIFree(request_info.param);
    }
}

static void test_VCPWSC_API_SendRequest_Invalid_PARAM_TYPE(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_HANDLE        request_handle;
    SYSTEM_STATUS return_value = NOT_OK;
    uint16_t i;
    uint8_t *ptr = NULL;
    uint32_t SendRequest_NOT_OK =0x30000U;
    VCPWSC_API_RESPONSE_CB   response_cbk;
    VCPWSC_API_REQUEST_PARAM api_request_param;
    VCPWSC_API_REQUEST_INFO request_info = {0};
    USHORT loop_cnt = 0;
    char* src = "abcdefg";

    request_info.num_params = 1;
    request_info.param = APIMalloc(1 * sizeof(VCPWSC_API_REQUEST_PARAM));
    if(request_info.param!=NULL)
    {
        for (loop_cnt = 0; loop_cnt < request_info.num_params; loop_cnt++)
        {
            request_info.param[loop_cnt].param_type = VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT;
            request_info.param[loop_cnt].param_data= APIMalloc(VOICE_COMMAND_TEXT_MAX_LEN);
            strcpy_s(request_info.param[loop_cnt].param_data,VOICE_COMMAND_TEXT_MAX_LEN,src);
        }

        mallocaAddress =(uint32_t *)&Dummymalloc[0];
        npf_status = NPF_API_returnAlways("VCPWSC_MemPoolAllocateMemory",
                                          &mallocaAddress,
                                          sizeof(uint32_t));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                          &SendRequest_NOT_OK,
                                          sizeof(SYSTEM_STATUS));
        NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

        status =    VCPWSC_API_SendRequest( &request_info,&response_cbk,&request_handle);
        NP_ASSERT_EQUAL(status, NPF_STATUS_NOT_OK);
        }
}

static void test_VCPWSC_API_CancelRequestVCPWSC_API_HANDLE_INVALID(void)
{
    NPF_STATUS              npf_status = NPF_STATUS_OK;
    npf_status = VCPWSC_API_CancelRequest(VCPWSC_API_HANDLE_INVALID);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_CancelRequest_CheckNull(void)
{
    NPF_STATUS              npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    npf_status = VCPWSC_API_CancelRequest(NULL);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_CancelRequest_ValidateVCPWSC_PostEvent(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = NOT_OK;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    PL_VCPWSC_TASK_MSG pl_msg = {0};
    VCPWSC_API_HANDLE request_handle;

    return_value = VCPWSC_API_STATUS_OK;
    npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_API_CancelRequest(&request_handle);
    NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_OK);
}

static void test_VCPWSC_API_CancelRequest_NOTValidateVCPWSC_PostEvent(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = NOT_OK;
    NPF_EXPECT_PARAM set_my_value_test_result = NPF_EXPECT_PARAM_NOT_CALLED;
    PL_VCPWSC_TASK_MSG pl_msg = {0};
    VCPWSC_API_HANDLE request_handle;
    uint32_t CancelRequest_NOT_OK =0x30000U;

    npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                      &CancelRequest_NOT_OK,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_API_CancelRequest(&request_handle);
    NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_NOT_OK);
}

static void test_VCPWSC_API_DestroyRequestVCPWSC_API_HANDLE_INVALID(void)
{
    NPF_STATUS              npf_status = NPF_STATUS_OK;
    npf_status = VCPWSC_API_DestroyRequest(VCPWSC_API_HANDLE_INVALID);
    NP_ASSERT_EQUAL(npf_status,VCPWSC_API_STATUS_INVALID_PARAMETER);
}

static void test_VCPWSC_API_DestroyRequest_ValidateVCPWSC_PostEven(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = NOT_OK;
    PL_VCPWSC_TASK_MSG pl_msg = {0};
    VCPWSC_API_HANDLE request_handle;

    return_value = VCPWSC_API_STATUS_OK;
    npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_API_DestroyRequest(&request_handle);
    NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_OK);
}

static void test_VCPWSC_API_DestroyRequest_NotValidateVCPWSC_PostEven(void)
{
    SYSTEM_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    NPF_STATUS   npf_status = NPF_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG pl_msg = {0};
    VCPWSC_API_HANDLE request_handle;
    uint32_t DestroyRequest_NOT_OK =0x30000U;

    npf_status = NPF_API_returnAlways("VCPWSC_PostEvent",
                                      &DestroyRequest_NOT_OK,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_API_DestroyRequest(&request_handle);
    NP_ASSERT_EQUAL(status, VCPWSC_API_STATUS_NOT_OK);
}

