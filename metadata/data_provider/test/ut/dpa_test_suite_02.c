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


/* 01 - Content List - Null Query (Full Content List) */
void Test_02_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 02 - Content List - Query is count=10 */
void Test_02_02_DPA(void)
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

/* 03 - Content List - Query is count=10 and Valid Locator */
void Test_02_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10&locator=8/832/7568";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 04 - Content List - Query is count=10 and Invalid Locator */
void Test_02_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10&locator=835/832/7568";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 05 - Content List - Query is count=10 and Valid Locator in backward direction */
void Test_02_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10&locator=832/832/7568&direction=backward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 06 - Content List - Query is count=10 and Valid Locator in backward direction with crossover condition */
void Test_02_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10&locator=4/832/7568&direction=backward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 07 - Content List - Query is count=10 and Sort the contents according to time */
void Test_02_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&sort=broadcastDateTime";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 08 - Content List - Query is count=10 and filter by genre and skipindex */
void Test_02_08_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&skipIndex=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 09 - Content List - Query is count=10 and filter by deliverytype */
void Test_02_09_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&deliveryType=1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 10 - Content List - Query is count=10 and filter by serviceId */
void Test_02_10_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&serviceId=500";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 11 - Content List - Query is count=10 and filter by parentalrating */
void Test_02_11_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&parentalRating=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 12 - Content List - Query is count=10 with corousel false and f/w direction */
void Test_02_12_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&carousel=false&direction=forward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 13 - Content List - Query is count=10 with corousel true and f/w direction */
void Test_02_13_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&carousel=true&direction=forward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 14 - Content List - Query is count=10 with corousel true and b/w direction */
void Test_02_14_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&carousel=true&direction=backward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 15 - Content List - Filter the results for particular service */
void Test_02_15_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&serviceList=500";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 16 - Content List - Filter the results by serach criteria */
void Test_02_16_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&searchCriterion=hello";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 17 - Content List - Filter the results by tariff type pay */
void Test_02_17_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&tariff=pay";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 18 - Content List - Filter the results by tariff type free */
void Test_02_18_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&tariff=free";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 19 - Content List - Filter the results by lang and region */
void Test_02_19_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&lang=eng&region=25264";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 20 - Content List - Filter the results by count and region */
void Test_02_20_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&region=25264";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 21 - Content List - Filter the results by count,region,lang and sorting */
void Test_02_21_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&lang=eng&region=25264&sort=title";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}


/* Test cases added for US8502(multiple DB prepare starements) 
       22,23 content static queries and 
       24 content dynamic query */

/* 22 - Content List(static query) - Filter the results by region and single servicelist */
void Test_02_22_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "region=25264&serviceList=500";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 23 - Content List(static query) - Filter the results by region and multiple servicelist */
void Test_02_23_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "region=25264&serviceList=500,501";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

/* 24 - Content List(dynamic query) - Filter the results by region servicelist and genre */
void Test_02_24_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "region=25264&serviceList=500&genre=1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

