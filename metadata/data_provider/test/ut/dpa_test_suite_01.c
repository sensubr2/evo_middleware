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

/* 01 - Service List - Null Query (Full Service List) */
void Test_01_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 02 - Service List - Services with count=10 */
void Test_01_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 03 - Service List - Services with Valid Locator */
void Test_01_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10&locator=10/58/4246";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 04 - Service List - Services with Invalid Locator */
void Test_01_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10&locator=65/58/4246";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 05 - Service List - Services with Valid Locator in backward direction */
void Test_01_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10&locator=58/58/4246&direction=backward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 06 - Service List - Services with Valid Locator in forward direction */
void Test_01_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10&locator=4/58/4246&direction=forward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 07 - Service List - Services with filter type 1 */
void Test_01_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "filter=type~1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 08 - Service List - Services with Filter Adult true */
void Test_01_08_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE               query[MAX_QUERY_SIZE] = "filter=adult~true";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 09 - Service List - Services with Filter Adult false */
void Test_01_09_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "filter=adult~false";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 10 - Service List - Services with IsPlayable */
void Test_01_10_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE               query[MAX_QUERY_SIZE] = "isPlayable";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 11 - Service List - Services with Search By Name-Euro[Anywhere in middle] */
void Test_01_11_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "q=name~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 12 - Service List - Services with Search By Name-Euro[Start with given name] */
void Test_01_12_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE               query[MAX_QUERY_SIZE] = "qs=name~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 13 - Service List - Services with Search By Description-Euro[Anywhere in middle] */
void Test_01_13_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "q=description~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 14 - Service List - Services with Search By Description-Euro[Start with given description] */
void Test_01_14_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "qs=description~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 15 - Service List - Services with Search By Default i.e,Name-Euro[Start with given name] */
void Test_01_15_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "q=Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 16 - Service List - Services with Search By Default i.e,Name-Euro[Anywhere in middle] */
void Test_01_16_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "qs=Euro";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 17 - Service List - Services with ServiceList=dvb://AC.2.190 */
void Test_01_17_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "serviceList=dvb://AC.2.190";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 18 - Service List - Services with Sort by LCN[ASC] */
void Test_01_18_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "sort=logicalChannelNumber";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 19 - Service List - Services with Sort by LCN[DESC] */
void Test_01_19_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "sort=-logicalChannelNumber";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 20 - Service List - Services with Count with SkipIndex-1 */
void Test_01_20_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "count=10&skipIndex=1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* Test cases added for US8502(multiple DB prepare starements) 
    21 - 25 all service static queries and 
    26 - 27 dynamic queries */
    
/* 21 - Service List(static query) - Services with region=25264 */
void Test_01_21_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=26264";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 22 - Service List(static query) - Services with region and genre filter */
void Test_01_22_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&filter=genre~4";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 23 - Service List(static query) - Services with region and type filter */
void Test_01_23_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&filter=type~1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 24 - Service List(static query) - Services with region and type and genre filter */
void Test_01_24_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&filter=genre~4&filter=type~1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 25 - Service List(static query) - Services with region and single serviceList */
void Test_01_25_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&serviceList=500";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 26 - Service List(dynamic query) - Services with region and 2 type filters */
void Test_01_26_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&filter=type~25&filter=type~1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 27 - Service List(dynamic query) - Services with region and 2 genre filters */
void Test_01_27_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&filter=genre~4&filter=genre~5";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* DP Service 3rd party services Packer Test Cases */
/* 28 - Service List(static query) - Services with region, count and 3rd party services filter as FALSE */
void Test_01_28_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&count=100&filter=thirdPartyServices~false";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 29 - Service List(static query) - Services with region, count and 3rd party services filter as TRUE */
void Test_01_29_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&count=100&filter=thirdPartyServices~true";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 30 - Service List(static query) - Services with region, count and 3rd party services filter mis-spelled */
void Test_01_30_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&count=100&filter=xxxxx~true";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 31 - Service List(static query) - Services with region, count and 3rd party services[xxx] and type filter */
void Test_01_31_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&count=100&filter=type~25&filter=thirdPartyServices~xxx";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

/* 32 - Service List(dynamic query) - Services with region, count and 3rd party services[TRUE] and type filter */
void Test_01_32_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "region=25264&count=100&filter=type~25&filter=thirdPartyServices~true";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

