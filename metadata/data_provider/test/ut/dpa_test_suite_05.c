#include "db_test_internal.h"

#define METHOD_GET   "GET"

static void DPCallback(void *userData,
                                                 uint32_t httpCode, int32_t respSize, const char* contentType,
                                                 bool completed, const char *respBuffer,
                                                 uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    //do nothing
}


static char mydata[50] = "MyData";

/* Test case to check all invalid data validation */
void Test_05_00_DPA(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        NULL, 0, (void *)mydata, DPCallback};

    DPA_JSON_REQUEST_PARAMS test_param = {0};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetPPSList(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = req_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetPPSList(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = req_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetPPSList(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = req_params;
    test_param.path = "/pps/householdsxxx/456/bookings";
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetPPSList(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Invalid path param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = req_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetPPSList(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with valid params */
    test_param = req_params;
    if(!SYSTEM_STATUS_IS_OK(DPA_JSON_GetPPSList(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}


void Test_05_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        NULL, 0, (void *)mydata, DPCallback};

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

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                           strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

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

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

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

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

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

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Gets the list of recordings from db*/
void Test_05_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Gets the list of reminders from db*/
void Test_05_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                        strlen("/pps/households/456/reminders"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Gets the list of bookings from db*/
void Test_05_08_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                        strlen("/pps/households/456/bookings"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings for Invalid path(booking instead of bookings)*/
void Test_05_09_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/booking",
                                          strlen("/pps/household/456/booking"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings for Invalid path(household instead of households)*/
void Test_05_10_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/household/456/bookings",
                                          strlen("/pps/household/456/bookings"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings for Invalid path(pp instead of pps)*/
void Test_05_11_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pp/households/456/bookings",
                                          strlen("/pp/households/456/bookings"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}


/* Trying to get list of reminders for Invalid path(reminder instead of reminders)*/
void Test_05_12_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminder",
                                          strlen("/pps/household/456/reminder"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders for Invalid path(household instead of households)*/
void Test_05_13_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/household/456/reminders",
                                          strlen("/pps/household/456/reminders"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders for Invalid path(pp instead of pps)*/
void Test_05_14_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pp/households/456/reminders",
                                          strlen("/pp/households/456/reminders"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings for Invalid path(recording instead of recordings)*/
void Test_05_15_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recording",
                                          strlen("/pps/household/456/recording"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings for Invalid path(household instead of households)*/
void Test_05_16_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/household/456/recordings",
                                          strlen("/pps/household/456/recordings"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings for Invalid path(pp instead of pps)*/
void Test_05_17_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pp/households/456/recordings",
                                          strlen("/pp/households/456/recordings"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings using catalog path and booked state*/
void Test_05_18_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders using catalog path and active state*/
void Test_05_19_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=REMINDER&filter:state=ACTIVE";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with valid filter contentId*/
void Test_05_20_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:contentId=12345~12345";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with invalid filter contentId (cntId)*/
void Test_05_21_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:cntId=12345~12345";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with valid filter scheduleInstance*/
void Test_05_22_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:scheduleInstance=dvb://1.1.1:123~dvb://1.1.1:123";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with invalid filter scheduleInstance (schInstance)*/
void Test_05_23_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:schInstance=dvb://1.1.1:123~dvb://1.1.1:456";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with valid filter genre (single)*/
void Test_05_24_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:genre=5";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with valid filter genre with subgenre(single)*/
void Test_05_25_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:genre=5~1";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}


/* Trying to get list of reminders with valid filter genre (multiple)*/
void Test_05_26_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:genre=5~1&filter:genre=1~2";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with invalid filter genre (single) - gnr*/
void Test_05_27_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:gnr=5";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with valid filter genre (single)*/
void Test_05_28_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:genre=5:1";


    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

	/*This query should run succesfully in degraded mode with only valid genre and no subgenre*/
    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with invalid filter genre (single) - no value*/
void Test_05_29_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:genre";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/*Trying to get list of reminders with invalid filter genre (single) - no value*/
void Test_05_30_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:genre=";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with valid filter series (single)*/
void Test_05_31_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:series=123";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with valid filter series (multiple)*/
void Test_05_32_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:series=1234&filter:series=4567";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with filter empty series*/
void Test_05_33_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:series=";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with invalid filter series - srs*/
void Test_05_34_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:srs=1234";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with valid filter played - true*/
void Test_05_35_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:played=true";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with valid filter played - false*/
void Test_05_36_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:played=false";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with invalid filter played - pld*/
void Test_05_37_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:pld=false";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of catalog items using catalog path and valid sort option - startTime (forward)*/
void Test_05_38_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&sort=startTime";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of catalog items using catalog path and valid sort option - startTime (reverse)*/
void Test_05_39_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&sort=-startTime";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with valid sort option - created (forward)*/
void Test_05_40_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=created";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with valid sort option - created (reverse)*/
void Test_05_41_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-created";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of catalog items using catalog path and valid sort option - title (forward)*/
void Test_05_42_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&sort=title";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of catalog items using catalog path and valid sort option - title (reverse)*/
void Test_05_43_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&sort=-title";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with valid sort option - lastPlayed (forward)*/
void Test_05_44_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=lastPlayed";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with valid sort option - lastPlayed (reverse)*/
void Test_05_45_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-lastPlayed";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with valid sort option - endAvailability (forward)*/
void Test_05_46_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=endAvailability";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with valid sort option - endAvailability (reverse)*/
void Test_05_47_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-endAvailability";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with valid sort option - genre (forward)*/
void Test_05_48_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=genre";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with valid sort option - genre (reverse)*/
void Test_05_49_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-genre";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with valid sort option - expiration (forward)*/
void Test_05_50_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=expiration";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with valid sort option - expiration (reverse)*/
void Test_05_51_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-expiration";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of catalog items using catalog path and valid sort option - multiple*/
void Test_05_52_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&filter:state=BOOKED&sort=-startTime,title";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of bookings with valid sort option - multiple*/
void Test_05_53_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:genre=5&filter:played=true&sort=-created,lastPlayed";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of recordings with valid sort option - multiple*/
void Test_05_54_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:contentId=12345~12345&filter:series=123&sort=-endAvailability,genre";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with valid sort option - multiple*/
void Test_05_55_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:series=&sort=-created,lastPlayed,expiration";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}



/* Trying to get list of catalog items using catalog path and invalid sort option - srt=startTime*/
void Test_05_56_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&filter:state=BOOKED&srt=startTime";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Trying to get list of reminders with invalid sort option - sort=strTime*/
void Test_05_57_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "filter:type=LINEAR-RECORDING&filter:state=BOOKED&sort=strTime,expiration";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/reminders",
                                            strlen("/pps/households/456/reminders"),
                                        query, strlen(query), (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed !!!!");
    }
}

/* Get Catalog item Viewed properties */
void Test_05_58_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog/PEL:PVR://1/viewed/USER1",
                                            strlen("/pps/households/456/catalog/PEL:PVR://1/viewed/USER1"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed to get catalog item viewed property!!!!");
    }
}

/* Try to get Catalog item Viewed properties without userprofile id*/
void Test_05_59_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog/PEL:PVR://1/viewed",
                                            strlen("/pps/households/456/catalog/PEL:PVR://1/viewed"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList passed when mandatory param profile id not passed!!!!");
    }
}

/* Get Catalog Query with filter state as FAILED */
void Test_05_60_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:state=FAILED", 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList failed when state quered as FAILED!!!!");
    }
}

/* Get Catalog Query with filter type as Recording and state as FAILED */
void Test_05_61_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:type=LINEAR-RECORDING&filter:state=FAILED", 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList failed when state quered as FAILED and Type as LINEAR-RECORDING!!!!");
    }
}

/* Get Catalog Query with filter type as Recording and state as WRONG_FAILED */
void Test_05_62_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:type=LINEAR-RECORDING&filter:state=WRONG_FAILED", 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList failed when state quered as WRONG_FAILED!!!!");
    }
}

/* Get Series recurrence Info */
void Test_05_63_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog/PEL:PVR://1/recurrence",
                                            strlen("/pps/households/456/catalog/PEL:PVR://1/recurrence"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed to get recurrence info!!!!");
    }
}

/* Get Series recurrence Info for invalid recurrence(recuence) keyword */
void Test_05_64_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog/PEL:PVR://1/recuence",
                                            strlen("/pps/households/456/catalog/PEL:PVR://1/recuence"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed to get recurrence info with invalid recurrence keyword!!!!");
    }
}

/* Get PDL Info with PDL in path */
void Test_05_65_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/pdl",
                                            strlen("/pps/households/456/pdl"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed to get PDL info with valid path!!!!");
    }
}

/* Get PDL Info with catalog,PDL as type and BOOKED as state */
void Test_05_66_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:type=PDL&filter:state=BOOKED",
                                        strlen("filter:type=PDL&filter:state=BOOKED"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed to get PDL info with valid type and state!!!!");
    }
}

/* Get PDL Info with catalog,BOOKED as state */
void Test_05_67_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:state=BOOKED",
                                        strlen("filter:state=BOOKED"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed to get PDL info with valid state!!!!");
    }
}

/* Get PDL Info with catalog,DOWNLOADING as state and sort by title */
void Test_05_68_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:state=DOWNLOADING",
                                        strlen("filter:state=DOWNLOADING"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Failed to get PDL info with valid state and sort !!!!");
    }
}

/* Get PDL Info with WRONG_PDL in path */
void Test_05_69_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/WRONG_pdl",
                                            strlen("/pps/households/456/WRONG_pdl"),
                                        NULL, 0, (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Passed to get PDL info with invalid path!!!!");
    }
}

/* Get PDL Info with WRONG_PDL in query */
void Test_05_70_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:type=WRONG_PDL&filter:state=BOOKED",
                                        strlen("filter:type=PDL&filter:state=BOOKED"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList Passed to get PDL info with invalid query!!!!");
    }
}

#ifdef ENABLE_SYNC_AND_GO
/*GET catalog with transcodeItems param*/
void Test_05_71_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "transcodeItems=true",
                                        strlen("transcodeItems=true"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting catalog info with transcodeItem=true!!!!");
    }
}

/*GET catalog with transcodeItems and transcodeState param*/
void Test_05_72_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "transcodeItems=true&filter:transcodeState=BOOKED",
                                        strlen("transcodeItems=true&filter:transcodeState=BOOKED"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting catalog info with transcodeItem=true and filter:transcodeState=BOOKED!!!!");
    }
}

/*GET catalog with wrong transcodeItems (transcodeItem) param*/
void Test_05_73_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "transcodeItem=true",
                                        strlen("transcodeItem=true"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting catalog info with wrong transcodeItem=true passed!!!!");
    }
}

/*GET catalog with wrong transcodeState (transcodingState) param*/
void Test_05_74_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:transcodingState=BOOKED",
                                        strlen("filter:transcodingState=BOOKED"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting catalog info with wrong transcodeState (transcodingState) param passed!!!!");
    }
}

/*GET catalog with wrong transcodeProfile (transcodingProfile) param*/
void Test_05_75_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:transcodingProfile=Prf1",
                                        strlen("filter:transcodingProfile=Prf1"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting catalog info with wrong transcodeProfile (transcodingProfile) param passed!!!!");
    }
}

/*GET catalog with wrong value for transcodeItems (1) param*/
void Test_05_76_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "transcodeItems=1",
                                        strlen("transcodeItems=1"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting catalog info with wrong value for transcodeItems (1) param passed !!!!");
    }
}

/*GET catalog with transcodeProfile*/
void Test_05_77_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:transcodeProfile=Prf1",
                                        strlen("filter:transcodeProfile=Prf1"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting catalog with transcodeProfile failed!!!!");
    }
}

/*GET catalog with value for transcodeProfile and transcodeState*/
void Test_05_78_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/catalog",
                                            strlen("/pps/households/456/catalog"),
                                        "filter:transcodeProfile=Prf1&filter:transcodeState=BOOKED",
                                        strlen("filter:transcodeProfile=Prf1&filter:transcodeState=BOOKED"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting catalog with transcodeProfile and transcodeState failed!!!!");
    }
}

/*GET bookings transcodeProfile and transcodeState*/
void Test_05_79_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/bookings",
                                            strlen("/pps/households/456/bookings"),
                                        "filter:transcodeProfile=Prf1&filter:transcodeState=TRANSCODING",
                                        strlen("filter:transcodeProfile=Prf1&filter:transcodeState=TRANSCODING"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting bookings with transcodeProfile and transcodeState failed!!!!");
    }
}

/*GET pdl with transcodeItems true*/
void Test_05_80_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/pdl",
                                            strlen("/pps/households/456/pdl"),
                                        "transcodeItems=true",
                                        strlen("transcodeItems=true"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting pdl with transcodeItems true failed!!!!");
    }
}

/*GET recordings with transcodeItems true and transcodeState*/
void Test_05_81_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "";

    DPA_JSON_REQUEST_PARAMS req_params = {METHOD_GET, "/pps/households/456/recordings",
                                            strlen("/pps/households/456/recordings"),
                                        "transcodeItems=true&filter:transcodeState=BOOKED",
                                        strlen("transcodeItems=true&filter:transcodeState=BOOKED"),
                                        (void *)mydata, DPCallback};

    return_status = DPA_JSON_GetPPSList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetPPSList getting recordings with transcodeItems true and transcodeState failed!!!!");
    }
}
#endif


