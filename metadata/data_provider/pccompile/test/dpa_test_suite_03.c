#include "db_test_internal.h"


static void MyCallback(void *userData,
                                                 uint32_t httpCode, int32_t respSize, const char* contentType,
                                                 bool completed, const char *respBuffer,
                                                 uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    //do nothing
}


static char mydata[50] = "MyData";



void Test_03_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_03_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "facet=broadcastDateTime~1399672200000~1399672200000,1399608000000~1399672200000&count=0";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_03_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "facet=broadcastDateTime~1399672200000~1399672200000,1399608000000~1399672200000&count=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}


