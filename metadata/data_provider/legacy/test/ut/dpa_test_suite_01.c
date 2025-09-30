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

/* 01 - Service List - Null Query */
void Test_01_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        NULL, 0, NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 02 - Service List - Services with region */
void Test_01_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=0";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);

}

/* 03 - Service List - Services with region & count */
void Test_01_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=0&count=5";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);

}

/* 04 - Service List - Services with valid Locator */
void Test_01_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=0&count=10&locator=00AC.0001.0004";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* 05 - Service List - Services with invalid Locator*/
void Test_01_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=0&count=10&locator=35AC.01.0004";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* 06 - Service List - Services with Valid Locator in forward direction */
void Test_01_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "region=0&count=10&locator=00AC.0001.0004&direction=forward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* 07 - Service List - Services with filter type 1 */
void Test_01_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&filter=type~1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 08 - Service List - Services with Search By Name-MPEG[start] */
void Test_01_08_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&searchCriterion=name~MPEG";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 09 - Service List - Services with Search By Name-Euro[start] */
void Test_01_09_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE               query[MAX_QUERY_SIZE] = "region=24696&searchCriterion=name~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 10 - Service List - Services with Search By Description-Euro[Anywhere in middle] */
void Test_01_10_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&searchCriterion=description~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 11 - Service List - Services with ServiceList=AC.2.190 */
void Test_01_11_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&serviceList=AC.2.190";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 12 - Service List - Services with Count with SkipIndex-1 */
void Test_01_12_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&count=10&skipIndex=1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_MANDATORY_PARAMETER);
}

/* 13 - Service List(static query) - Services with region and genre filter */
void Test_01_13_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&filter=genre~4";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 14 - Service List(static query) - Services with region and type and genre filter */
void Test_01_14_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&filter=genre~4&filter=type~1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 15 - Service List(dynamic query) - Services with region and 2 type filters */
void Test_01_15_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&filter=type~25&filter=type~1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* 16 - Service List(dynamic query) - Services with region and 2 genre filters */
void Test_01_16_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=24696&filter=genre~4&filter=genre~5";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

