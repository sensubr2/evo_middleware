#include "db_test_internal.h"

static char mydata[50] = "MyData";

#define GRID_VALID_PATH                       "/agg/grid"

/* HTTP Server Callback function */
static void MyCallback(void *userData, uint32_t httpCode, int32_t respSize,
        const char* contentType,
        bool completed, const char *respBuffer, uint32_t respBufferSize)
{
    /* Print a log and continue */
    printf("%s - %d\n", __func__, __LINE__);
}

/* 01 - Ref API valid grid query */
void Test_01_REF_GRID_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            GRID_VALID_PATH,
            strlen(GRID_VALID_PATH),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback, HTTP_GET};

    return_status = DPA_JSON_REF_GetGRIDContent(&req_params);

    if (!(return_status == DP_API_STATUS_NO_DATA || return_status == DP_API_STATUS_OK))
    {
        CU_FAIL("01 - DPA_JSON_REF_GetGRIDContent Failed !!!!");
    }
}

/* 02 - Ref API valid grid query */
void Test_02_REF_GRID_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            GRID_VALID_PATH,
            strlen(GRID_VALID_PATH),
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "limit=21&duration=14400&startDateTime=2017-03-20T01:10:00Z&locator=5")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetGRIDContent(&req_params);
        if (!(return_status == DP_API_STATUS_NO_DATA || return_status == DP_API_STATUS_OK))
        {
            CU_FAIL("02 - DPA_JSON_REF_GetGRIDContent Failed !!!!");
        }
    }
}

/* 03 - Ref API grid query with negative duration*/
void Test_03_REF_GRID_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            GRID_VALID_PATH,
            strlen(GRID_VALID_PATH),
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "duration=-14400")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetGRIDContent(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("03 - DPA_JSON_REF_GetGRIDContent Failed - Invalid negative duration!!!!");
        }
    }

}

/* 04 - Ref API grid query with negative limit*/
void Test_04_REF_GRID_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            GRID_VALID_PATH,
            strlen(GRID_VALID_PATH),
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "limit=-10")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetGRIDContent(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("04 - DPA_JSON_REF_GetGRIDContent Failed - Invalid negative limit!!!!");
        }
    }

}

/* 05 - Ref API valid pagination grid query */
void Test_05_REF_GRID_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            GRID_VALID_PATH,
            strlen(GRID_VALID_PATH),
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "locator=5&offset=2")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetGRIDContent(&req_params);
        if (!(return_status == DP_API_STATUS_NO_DATA || return_status == DP_API_STATUS_OK))
        {
            CU_FAIL("05 - DPA_JSON_REF_GetGRIDContent Failed -- valid pagination grid query!!!!");
        }
    }

}

/* 06 - Ref API valid pagination grid query  with negative offset*/
void Test_06_REF_GRID_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            GRID_VALID_PATH,
            strlen(GRID_VALID_PATH),
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "locator=5&offset=-2")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetGRIDContent(&req_params);
        if (!(return_status == DP_API_STATUS_NO_DATA || return_status == DP_API_STATUS_OK))
        {
            CU_FAIL("06 - DPA_JSON_REF_GetGRIDContent Failed -- valid pagination grid query  with negative offset!!!!");
        }
    }

}

/* 07 - Ref API grid query  with invalid negative offset*/
void Test_07_REF_GRID_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            GRID_VALID_PATH,
            strlen(GRID_VALID_PATH),
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "limit=21&locator=0&offset=-22")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetGRIDContent(&req_params);
        if (SYSTEM_STATUS_IS_OK(return_status))
        {
            CU_FAIL("07 - DPA_JSON_REF_GetGRIDContent Failed -- Invalid negative offset!!!!");
        }
    }

}


