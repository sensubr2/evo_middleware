#include "db_test_internal.h"

static char mydata[50] = "MyData";

#define CONTENT_VALID_PATH                       "/agg/content"

/* HTTP Server Callback function */
static void MyCallback(void *userData, uint32_t httpCode, int32_t respSize,
        const char* contentType,
        bool completed, const char *respBuffer, uint32_t respBufferSize)
{
    /* Print a log and continue */
    printf("%s - %d\n", __func__, __LINE__);
}

/* 01 - Ref API valid content search query  with normal english string*/
void Test_01_REF_CONTENT_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CONTENT_VALID_PATH,
            strlen(CONTENT_VALID_PATH),
            query, strlen(query), (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "source=ltv&q=five")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetContent(&req_params);
        if (!(return_status == DP_API_STATUS_NO_DATA || return_status == DP_API_STATUS_OK))
        {
            CU_FAIL("01 - DPA_JSON_REF_GetContent Failed !!!!");
        }
    }
}

/* 02 - Ref API valid content search query  with  special character*/
void Test_02_REF_CONTENT_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CONTENT_VALID_PATH,
            strlen(CONTENT_VALID_PATH),
            query, strlen(query), (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "source=ltv&q=@")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetContent(&req_params);
        if (!(return_status == DP_API_STATUS_NO_DATA || return_status == DP_API_STATUS_OK))
        {
            CU_FAIL("02 - DPA_JSON_REF_GetContent Failed - special character!!!!");
        }
    }
}


/* 03 - Ref API content search query with Invalid source*/
void Test_03_REF_CONTENT_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CONTENT_VALID_PATH,
            strlen(CONTENT_VALID_PATH),
            query, strlen(query), (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "source=xyz&q=five")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetContent(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("03 - DPA_JSON_REF_GRIDContent Failed - Invalid source!!!!");
        }
    }

}


/* 04 - Ref API content search query with empty  search string*/
void Test_04_REF_CONTENT_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CONTENT_VALID_PATH,
            strlen(CONTENT_VALID_PATH),
            query, strlen(query), (void *) mydata, MyCallback, HTTP_GET};

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "source=ltv&q=")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetContent(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("04 - DPA_JSON_REF_GRIDContent Failed - Invalid param!!!!");
        }
    }

}

