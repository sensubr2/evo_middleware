#include "db_test_internal.h"

#define CHANNEL_VALID                       "/channels/dvb://ac.1.1"
#define CHANNEL_VALID_LEN                   25
#define CHANNEL_INVALID                     "/channels/123"
#define CHANNEL_INVALID_LEN                 13


static void MyCallback(void *userData,
                                                 uint32_t httpCode, int32_t respSize, const char* contentType,
                                                 bool completed, const char *respBuffer,
                                                 uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    /*do nothing*/
}


static char mydata[50] = "MyData";

/* 01 - Channel List - Correct Path /Channels */
void Test_01_01_REF_CHANNELS_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_REF_CHANNELS,
        DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN,
        NULL, 0, NULL, 0, (void *)mydata, MyCallback, HTTP_GET};

    return_status = DPA_JSON_REF_GetChannelsList(&req_params);

/* The function can return an error in case the db is empty */
    /* if db is empty,then return value will be set as DP_API_STATUS_NO_DATA  and is valid*/

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
    }
}


/* 02 - Channel List - Correct path, but Path length is 0 */
void Test_01_02_REF_CHANNELS_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_REF_CHANNELS, 0,
                                        NULL, 0, NULL, 0, (void *)mydata, MyCallback, HTTP_GET};

    return_status = DPA_JSON_REF_GetChannelsList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status)){
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}


/* 03 - Channel List - Path is NULL */
void Test_01_03_REF_CHANNELS_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", NULL, DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN,
                                        NULL, 0, NULL, 0, (void *)mydata, MyCallback, HTTP_GET};

    return_status = DPA_JSON_REF_GetChannelsList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status)){
        CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
     }
}

/* 04 - Channel List - invalid method PUT */
void Test_01_04_REF_CHANNELS_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"PUT", DPA_JSON_REQUEST_PATH_REF_CHANNELS,
        DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN,
        NULL, 0, NULL, 0, (void *)mydata, MyCallback, HTTP_PUT};
    return_status = DPA_JSON_REF_GetChannelsList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status)){
        CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
     }
}


/* 05 - Channel List - CallBack  NULL */
void Test_01_05_REF_CHANNELS_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_REF_CHANNELS,
        DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN,
        NULL, 0, NULL, 0, (void *)mydata, NULL, HTTP_GET};
    return_status = DPA_JSON_REF_GetChannelsList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status)){
        CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
    }
}


/* 06 - Channel List - Req Param  NULL */
void Test_01_06_REF_CHANNELS_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {NULL};

    return_status = DPA_JSON_REF_GetChannelsList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status)){
        CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
    }
}

/* 07 - Channel List - Valid request wrt pagination */
void Test_01_07_REF_CHANNELS_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_CHANNELS,
            DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "limit=20")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "locator=10")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "channelType=sd")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "channelType=sd,hd")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "channelType=sd,hd,uhd")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }

}

/* 08 - Channel List - Invalid request wrt pagination */
void Test_01_08_REF_CHANNELS_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_CHANNELS,
            DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "limit=300")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "offset=-300")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "channelType=")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "channelTy")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "channelType=sd,xx")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "channelType=sd,hd,3d,uhd,xxx")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
}

void Test_01_09_REF_VALID_CHANNELS_NO_QUERY_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CHANNEL_VALID,
            CHANNEL_VALID_LEN,
            NULL, 0, NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_REF_GetChannelsList(&req_params);

    if (return_status != DP_API_STATUS_NO_DATA)
    {
        CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
    }
}


void Test_01_10_REF_VALID_CHANNELS_VALID_QUERY_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CHANNEL_VALID,
            CHANNEL_VALID_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "limit=20")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_REF_GetChannelsList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER){
            CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
        }
    }
}

void Test_01_11_REF_INVALID_CHANNELS_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CHANNEL_INVALID,
            CHANNEL_INVALID_LEN,
            query, 0, NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_REF_GetChannelsList(&req_params);
    if(SYSTEM_STATUS_IS_OK(return_status)){
        CU_FAIL("DPA_JSON_REF_GetChannelsList Failed !!!!");
    }
}
