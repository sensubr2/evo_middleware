#include <string.h>
#include <stdio.h>

#include "db_test_internal.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "http_api_async.h"
#include "systemutil_handle.h"
#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ref_client_req_resp.h"
#include "ral.h"

#define MAX_REF_HTTP_RESPONSE_BUFFER_LEN 100

#define REF_RESPONSE_PAYLOAD_VALID "{\"channels\":[{\"name\":\"IP_Program_1\",\"logicalChannelNumber\":9991,\"id\":\"CHID_9991\"},{\"name\":\"IP_Program_2\",\"logicalChannelNumber\":9992,\"id\":\"CHID_9992\"},{\"name\":\"IP_Program_3\",\"logicalChannelNumber\":9993,\"id\":\"CHID_9993\"}]}"
#define REF_RESPONSE_PAYLOAD_INVALID_1 "\"channels\":[]" 
#define REF_RESPONSE_PAYLOAD_INVALID_2 NULL
#define REF_RESPONSE_PAYLOAD_BAD_REQUEST_400 "{\"id\":\"BAD_REQUEST\",\"errors\":[{\"description\":\"Some part of the request is missing or malformed\"}]}"
#define REF_RESPONSE_PAYLOAD_BAD_REQUEST_404 "{\"id\":\"NOT_FOUND\",\"errors\":[{\"description\":\"The endpoint '/some/path' was not found\"}]}"

#define REF_RESPONSE_HTTP_CODE_200 200U /* Standard response for successful HTTP requests */
#define REF_RESPONSE_HTTP_CODE_204 204U /* No Content */
#define REF_RESPONSE_HTTP_CODE_400 400U /* Bad Request */
#define REF_RESPONSE_HTTP_CODE_403 403U /* Forbidden */
#define REF_RESPONSE_HTTP_CODE_404 404U /* Not Found */




void CU_RefServiceListResponseCb(REF_API_Notify_Response_t *response)
{
    printf("In CU_RefServiceListResponseCb..\n");

	if (response->response_tag.service_list_response.numServices > 0)
		printf("Service List count [%d] is ready to populate in DB !!\n", response->response_tag.service_list_response.numServices);
	else
		printf("No services received or server request/response is improper !!\n");
	
	return;
}

void Test_01_REF_API_ProcessServiceListRequest(void)
{
	printf("\n\n======= Test_01_REF_API_ProcessServiceListRequest ========\n\n");
	
    SYSTEM_STATUS ref_status = REF_API_STATUS_FAILED;
    REF_API_Client_Handle ref_client_handle = 0;
    REF_API_Request_Handle ref_request_handle = 0;
	REF_API_Retrieval_Type_t ref_request_type = REF_API_RETRIEVAL_TYPE_SERVICE_LIST;

    if(REF_API_STATUS_OK != (ref_status = REF_API_Init()))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }

    /* Register client component with REF */
    if(REF_API_STATUS_OK != (ref_status = REF_API_Register_Client((char*)"RAL", &ref_client_handle)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }

    if(REF_API_STATUS_OK != (ref_status = REF_API_Create_RequestHandle(ref_client_handle, &ref_request_handle)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }

    if(REF_API_STATUS_OK != (ref_status = REF_API_Configure_Request(ref_request_handle, (void *) &ref_request_type)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }

    if(REF_API_STATUS_OK != (ref_status = REF_API_Perform_Request(ref_request_handle)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }
	
	CU_ASSERT_EQUAL(ref_status, REF_API_STATUS_OK);
    return;
}

void Test_02_REF_API_ProcessServiceListResponse_valid_payload(void)
{
	printf("\n\n======= Test_02_REF_API_ProcessServiceListResponse_valid_payload ========\n\n");
	
    SYSTEM_STATUS ref_status = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance reqDataInfo = {NULL,{REF_API_RETRIEVAL_TYPE_SERVICE_LIST,NULL,NULL,0,CU_RefServiceListResponseCb}};
    REF_API_Notify_Response_t tNotifyResponse = {0};

    tNotifyResponse.responseType = reqDataInfo.req_config_params.reqId;
    if(REF_API_STATUS_OK != (ref_status = REF_HandleResponseV2(&reqDataInfo, 
		                                                        REF_RESPONSE_PAYLOAD_VALID, 
		                                                        &tNotifyResponse, 
		                                                        REF_RESPONSE_HTTP_CODE_200)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }
	else
	{			
		reqDataInfo.req_config_params.callback(&tNotifyResponse);
	}
	
	CU_ASSERT_EQUAL(ref_status, REF_API_STATUS_OK);
	return;
}

void Test_03_REF_API_ProcessServiceListResponse_invalid_payload(void)
{
	printf("\n\n======= Test_03_REF_API_ProcessServiceListResponse_invalid_payload ========\n\n");
	
    SYSTEM_STATUS ref_status = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance reqDataInfo = {NULL,{REF_API_RETRIEVAL_TYPE_SERVICE_LIST,NULL,NULL,0,CU_RefServiceListResponseCb}};
    REF_API_Notify_Response_t tNotifyResponse = {0};

    tNotifyResponse.responseType = reqDataInfo.req_config_params.reqId;
    if(REF_API_STATUS_OK != (ref_status = REF_HandleResponseV2(&reqDataInfo, 
		                                                        REF_RESPONSE_PAYLOAD_INVALID_1, 
		                                                        &tNotifyResponse, 
		                                                        REF_RESPONSE_HTTP_CODE_200)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }
	else
	{			
		reqDataInfo.req_config_params.callback(&tNotifyResponse);
	}
	
	CU_ASSERT_EQUAL(ref_status, REF_API_STATUS_OK);
	return;
}

void Test_04_REF_API_ProcessServiceListResponse_http_code_204(void)
{
	printf("\n\n======= Test_04_REF_API_ProcessServiceListResponse_http_code_204 ========\n\n");
	
    SYSTEM_STATUS ref_status = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance reqDataInfo = {NULL,{REF_API_RETRIEVAL_TYPE_SERVICE_LIST,NULL,NULL,0,CU_RefServiceListResponseCb}};
    REF_API_Notify_Response_t tNotifyResponse = {0};

    tNotifyResponse.responseType = reqDataInfo.req_config_params.reqId;
    if(REF_API_STATUS_OK != (ref_status = REF_HandleResponseV2(&reqDataInfo, 
		                                                        REF_RESPONSE_PAYLOAD_INVALID_2, 
		                                                        &tNotifyResponse, 
		                                                        REF_RESPONSE_HTTP_CODE_204)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }
	else
	{			
		reqDataInfo.req_config_params.callback(&tNotifyResponse);
	}
	
	CU_ASSERT_EQUAL(ref_status, REF_API_STATUS_OK);
	return;
}

void Test_05_REF_API_ProcessServiceListResponse_http_code_400(void)
{
	printf("\n\n======= Test_05_REF_API_ProcessServiceListResponse_http_code_400 ========\n\n");
	
    SYSTEM_STATUS ref_status = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance reqDataInfo = {NULL,{REF_API_RETRIEVAL_TYPE_SERVICE_LIST,NULL,NULL,0,CU_RefServiceListResponseCb}};
    REF_API_Notify_Response_t tNotifyResponse = {0};

    tNotifyResponse.responseType = reqDataInfo.req_config_params.reqId;
    if(REF_API_STATUS_OK != (ref_status = REF_HandleResponseV2(&reqDataInfo, 
		                                                        REF_RESPONSE_PAYLOAD_BAD_REQUEST_400, 
		                                                        &tNotifyResponse, 
		                                                        REF_RESPONSE_HTTP_CODE_400)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }
	else
	{			
		reqDataInfo.req_config_params.callback(&tNotifyResponse);
	}
	
	CU_ASSERT_EQUAL(ref_status, REF_API_STATUS_OK);
	return;
}

void Test_06_REF_API_ProcessServiceListResponse_http_code_404(void)
{
	printf("\n\n======= Test_06_REF_API_ProcessServiceListResponse_http_code_404 ========\n\n");
	
    SYSTEM_STATUS ref_status = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance reqDataInfo = {NULL,{REF_API_RETRIEVAL_TYPE_SERVICE_LIST,NULL,NULL,0,CU_RefServiceListResponseCb}};
    REF_API_Notify_Response_t tNotifyResponse = {0};

    tNotifyResponse.responseType = reqDataInfo.req_config_params.reqId;
    if(REF_API_STATUS_OK != (ref_status = REF_HandleResponseV2(&reqDataInfo, 
		                                                        REF_RESPONSE_PAYLOAD_BAD_REQUEST_404, 
		                                                        &tNotifyResponse, 
		                                                        REF_RESPONSE_HTTP_CODE_404)))
    {
        printf("ERROR: ref_status 0x%x\n", ref_status);
    }
	else
	{			
		reqDataInfo.req_config_params.callback(&tNotifyResponse);
	}
	
	CU_ASSERT_EQUAL(ref_status, REF_API_STATUS_OK);
	return;
}

