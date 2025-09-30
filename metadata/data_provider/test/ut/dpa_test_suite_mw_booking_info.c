#include "db_test_internal.h"
#include "dpa_json_mw_booking_info.h"

/* invalid paths */
#define PATH_1    "/middleware/bookingInfo"

#define PATH_2    "/middleware/bookingInfo?channelId=2"
#define PATH_3    "/middleware/bookingInfo?channelId=A"
#define PATH_4    "/middleware/bookingInfo?channelId="
#define PATH_5    "/middleware/bookingInfo?channelId"
#define PATH_6    "/middleware/bookingInfo?ChannelId=2"

#define PATH_7    "/middleware/bookingInfo?startTime=1512546123"
#define PATH_8    "/middleware/bookingInfo?startTime=A"
#define PATH_9    "/middleware/bookingInfo?startTime="
#define PATH_10   "/middleware/bookingInfo?startTime"
#define PATH_11   "/middleware/bookingInfo?StartTime"
#define PATH_12   "/middleware/bookingInfo?Starttime"

#define PATH_13   "/middleware/bookingInfo?channelId&startTime"
#define PATH_14   "/middleware/bookingInfo?startTime&channelId"

#define PATH_15   "/middleware/bookingInfo?channelId=10&startTime"
#define PATH_16   "/middleware/bookingInfo?channelId&startTime=1234"

/* valid path */
#define PATH_17 "/middleware/bookingInfo?channelId=10&startTime=1232323456"

static char mydata[50] = "MyData";

static void callBack(void *userData,uint32_t httpCode,
                       int32_t respSize, const char* contentType,
                       bool completed, const char *respBuffer,
                       uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    //do nothing
}

void Test_01_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_1, strlen(PATH_1),
            NULL, 0, (void *) mydata, callBack };

    printf("asdf1");
    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_01_MWBookingInfo Failed !!!!");
    }
    printf("asdf2");
}

void Test_02_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_2, strlen(PATH_2),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_02_MWBookingInfo Failed !!!!");
    }
}

void Test_03_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_3, strlen(PATH_3),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_03_MWBookingInfo Failed !!!!");
    }
}

void Test_04_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_4, strlen(PATH_4),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_04_MWBookingInfo Failed !!!!");
    }
}

void Test_05_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_5, strlen(PATH_5),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_05_MWBookingInfo Failed !!!!");
    }
}

void Test_06_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_6, strlen(PATH_6),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_06_MWBookingInfo Failed !!!!");
    }
}

void Test_07_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_7, strlen(PATH_7),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_07_MWBookingInfo Failed !!!!");
    }
}

void Test_08_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_8, strlen(PATH_8),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_08_MWBookingInfo Failed !!!!");
    }
}

void Test_09_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_9, strlen(PATH_9),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_09_MWBookingInfo Failed !!!!");
    }
}

void Test_10_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_10, strlen(PATH_10),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_10_MWBookingInfo Failed !!!!");
    }
}

void Test_11_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_11, strlen(PATH_11),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_11_MWBookingInfo Failed !!!!");
    }
}

void Test_12_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_12, strlen(PATH_12),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_12_MWBookingInfo Failed !!!!");
    }
}

void Test_13_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_13, strlen(PATH_13),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_13_MWBookingInfo Failed !!!!");
    }
}

void Test_14_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_14, strlen(PATH_14),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_14_MWBookingInfo Failed !!!!");
    }
}

void Test_15_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_15, strlen(PATH_15),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_15_MWBookingInfo Failed !!!!");
    }
}

void Test_16_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_16, strlen(PATH_16),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_16_MWBookingInfo Failed !!!!");
    }
}

void Test_17_MWBookingInfo(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", PATH_17, strlen(PATH_17),
            NULL, 0, (void *) mydata, callBack };

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_GetBookingInfo(&req_params)))
    {
        CU_FAIL("Test_17_MWBookingInfo Failed !!!!");
    }
}
