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



void Test_05_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", "/pps/households/456/catalog", 28,
                                        NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

void Test_05_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&filter:state=RECORDING&filter:state=RECORDED";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", "/pps/households/456/catalog", 28,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}


void Test_05_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&filter:state=BOOKED";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", "/pps/households/456/catalog", 28,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}



void Test_05_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&filter:state=BOOKED&sort=startTime";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", "/pps/households/456/catalog", 28,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}



void Test_05_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "facetSort=count&filter:type=LINEAR-RECORDING&filter:state=BOOKED&sort=startTime";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", "/pps/households/456/catalog", 28,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}






