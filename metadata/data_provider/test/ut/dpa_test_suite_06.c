#include "db_test_internal.h"


static void MyCallback(void *userData, uint32_t httpCode,
                             int32_t respSize, const char* contentType,
                             bool completed, const char *respBuffer,
                             uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    //do nothing
}


static char mydata[50] = "MyData";

void Test_06_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=25264&count=10";
    char                 panel_id[MAX_QUERY_SIZE] = "123";
    char                 path[MAX_QUERY_SIZE] = {0};

    sprintf(path,"%s%s%s",DPA_JSON_REQUEST_PATH_RECOMMEND,panel_id,REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path , strlen(path),
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetRecommendList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRecommendList Failed !!!!");
    }
}

void Test_06_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=25264&count=10";
    char                 path[MAX_QUERY_SIZE] = {0};

    sprintf(path,"%s%s",DPA_JSON_REQUEST_PATH_RECOMMEND,REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path , strlen(path),
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetRecommendList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRecommendList Failed !!!!");
    }
}

void Test_06_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10";
    char                 panel_id[MAX_QUERY_SIZE] = "123";
    char                 path[MAX_QUERY_SIZE] = {0};

    sprintf(path,"%s%s%s",DPA_JSON_REQUEST_PATH_RECOMMEND,panel_id,REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path , strlen(path),
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetRecommendList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRecommendList Failed !!!!");
    }
}

void Test_06_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=25264&count=40";
    char                 panel_id[MAX_QUERY_SIZE] = "123";
    char                 path[MAX_QUERY_SIZE] = {0};

    sprintf(path,"%s%s%s",DPA_JSON_REQUEST_PATH_RECOMMEND,panel_id,REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path , strlen(path),
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetRecommendList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRecommendList Failed !!!!");
    }
}

void Test_06_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=25264";
    char                 panel_id[MAX_QUERY_SIZE] = "123";
    char                 path[MAX_QUERY_SIZE] = {0};

    sprintf(path,"%s%s%s",DPA_JSON_REQUEST_PATH_RECOMMEND,panel_id,REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path , strlen(path),
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetRecommendList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRecommendList Failed !!!!");
    }
}

void Test_06_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=25264";
    char                 panel_id[MAX_QUERY_SIZE] = "123";
    char                 path[MAX_QUERY_SIZE] = {0};

    sprintf(path,"%s%s%s",DPA_JSON_REQUEST_PATH_RECOMMEND,panel_id,REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path , strlen(path),
                                        query, strlen(query), (void *)mydata, NULL};

    return_status = DPA_JSON_GetRecommendList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRecommendList Failed !!!!");
    }
}

void Test_06_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=25264";
    char                 panel_id[MAX_QUERY_SIZE] = "123";
    char                 path[MAX_QUERY_SIZE] = {0};

    sprintf(path,"%s%s%s",DPA_JSON_REQUEST_PATH_RECOMMEND,panel_id,REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path , strlen(path),
                                        query, strlen(query), NULL, MyCallback};

    return_status = DPA_JSON_GetRecommendList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRecommendList Failed !!!!");
    }
}

