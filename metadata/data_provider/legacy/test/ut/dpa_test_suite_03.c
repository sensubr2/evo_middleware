#include "db_test_internal.h"

static char mydata[50] = "MyData";

#define GRID_WINDOW         "1441000800000~1441006200000"
#define SERVICE_LIST_QUERY  "region=0&serviceList=dvb://00AC.000B.1F3F,dvb://00AC.000B.2F50&count=1"
#define FILTER_LIST_QUERY   "region=0&serviceList=filter=type~25&count=5"


static void MyCallback(void *userData,
                                                 uint32_t httpCode, int32_t respSize, const char* contentType,
                                                 bool completed, const char *respBuffer,
                                                 uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    //do nothing
}

/* 01 - schedule  - Null Query */
void Test_03_01_DPA(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    char path[100] = {0}, grid_window[64] = GRID_WINDOW;

    strcat(path,DPA_JSON_REQUEST_PATH_EVENT);
    strcat(path,grid_window);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        NULL, 0, NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 02 - schedule - no grid window  */
void Test_03_02_DPA(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_EVENT, DPA_JSON_REQUEST_PATH_EVENT_LEN,
                                        NULL, 0, NULL, 0,(void *)mydata, MyCallback};


    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_MANDATORY_PARAMETER);

}

/* 03 - schedule  - serviceList and count*/
void Test_03_03_DPA(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    char path[100] = {0}, grid_window[64] = GRID_WINDOW;
    char query[MAX_QUERY_SIZE] = SERVICE_LIST_QUERY;

    strcat(path,DPA_JSON_REQUEST_PATH_EVENT);
    strcat(path,grid_window);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* 03 - schedule  - filter and count*/
void Test_03_04_DPA(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    char path[100] = {0}, grid_window[64] = GRID_WINDOW;
    char query[MAX_QUERY_SIZE] = FILTER_LIST_QUERY;

    strcat(path,DPA_JSON_REQUEST_PATH_EVENT);
    strcat(path,grid_window);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}


