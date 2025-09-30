#include "db_test_internal.h"
#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "xtvtypes.h"
#include "dpa_json_pps_internal.h"
#include "dpa_json_pps.h"
#include "dpp_pvr_api.h"
#include "dp_mock_pps.h"
#include "dpa_json.h"
extern PPS_PCDB_CATALOG_PROP catalog[NUM_CATALOG_ITEMS];

#define PPS_PATH_REQ_BASE_PATH    "/pps/households/123/"

#define PPS_BOOKING "/pps/households/456/bookings"
#define PPS_BOOKING_REM "/pps/households/456/reminders"
#define PPS_BOOKING_REM_INVALID "/pps/households/456/remindersss"

#define PPS_DELETE_EVENT "pps/households/456/catalog/595"
#define PPS_DELETE_BOOKINGS_RETAIN_RECORDING_SIGNUP "pps/households/456/catalog/595/recurrence/bookings"
#define PPS_DELETE_RECORDING_RETAIN_BOOKING_SIGNUP "pps/households/456/catalog/595/recurrence/recordings"
#define PPS_DELETE_BOOKING_RECORDING_RETAIN_SIGNUP "pps/households/456/catalog/595/recurrence/episodes"
#define PPS_DELETE_ALL_EPISODE "pps/households/456/catalog/595/recurrence"


#define EVENT_PAYLOAD "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\"}"

static char mydata[50] = "MyData";

static void MyCallback(void *userData,
                                                 uint32_t httpCode, int32_t respSize, const char* contentType,
                                                 bool completed, const char *respBuffer,
                                                 uint32_t respBufferSize)
{
    //do nothing
}


/*01 - located prog not available in catalog, validate DP_PPS_GetLocatedProgramInfo*/
void Test_04_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item;

    return_status = DP_PPS_GetLocatedProgramInfo((XPROGRAM_ID)(NUM_CATALOG_ITEMS+1), &catalog_item);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/*02 - located record prog property validation, validate DP_PPS_GetLocatedProgramInfo*/
void Test_04_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item;

    return_status = DP_PPS_GetLocatedProgramInfo((XPROGRAM_ID)REC_CATALOG_PROG_ID, &catalog_item);

    CU_ASSERT_EQUAL(strcmp((char*)catalog_item.title,(char*)catalog[REC_CATALOG_PROG_ID].title), 0);    /*validate title*/
    CU_ASSERT_EQUAL(catalog_item.booking_start_time, catalog[REC_CATALOG_PROG_ID].start_time);          /*validate start time*/
    CU_ASSERT_EQUAL(catalog_item.booking_duration, catalog[REC_CATALOG_PROG_ID].duration);              /*validate start duration*/
    CU_ASSERT_EQUAL(strcmp((char*)catalog_item.type,DP_PPS_CONTENT_TYPE_RECORDING), 0);                 /*validate type*/
    CU_ASSERT_EQUAL(catalog_item.keep, catalog[REC_CATALOG_PROG_ID].keep);                              /*validate keep flag*/
}

/*03 - located PDL prog property validation, validate DP_PPS_GetLocatedProgramInfo*/
void Test_04_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item;

    return_status = DP_PPS_GetLocatedProgramInfo((XPROGRAM_ID)PDL_CATALOG_PROG_ID, &catalog_item);

    CU_ASSERT_EQUAL(strcmp((char*)catalog_item.title,(char*)catalog[PDL_CATALOG_PROG_ID].title), 0);    /*validate title*/
    CU_ASSERT_EQUAL(strcmp((char*)catalog_item.type,DP_PPS_CONTENT_TYPE_PDL), 0);                       /*validate type*/
    CU_ASSERT_EQUAL(catalog_item.keep, catalog[PDL_CATALOG_PROG_ID].keep);                              /*validate keep flag*/
    CU_ASSERT_EQUAL(catalog_item.playable, catalog[PDL_CATALOG_PROG_ID].playable);                      /*validate keep flag*/
}

/*04 - located reminder prog property validation, validate DP_PPS_GetLocatedProgramInfo*/
void Test_04_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item;

    return_status = DP_PPS_GetLocatedProgramInfo((XPROGRAM_ID)REMINDER_CATALOG_PROG_ID, &catalog_item);

    CU_ASSERT_EQUAL(strcmp((char*)catalog_item.title,(char*)catalog[REMINDER_CATALOG_PROG_ID].title), 0);    /*validate title*/
    CU_ASSERT_EQUAL(catalog_item.booking_start_time, catalog[REMINDER_CATALOG_PROG_ID].start_time);          /*validate start time*/
    CU_ASSERT_EQUAL(strcmp((char*)catalog_item.type,DP_PPS_CONTENT_TYPE_REMINDER), 0);                      /*validate type*/
}

/*05 - validate GET {root}/catalog*/
void Test_04_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                path[100] = {0};

    strcat(path,PPS_PATH_REQ_BASE_PATH);
    strcat(path,"catalog");

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        NULL, 0, NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_PPSGetList(&req_params);
    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
}

/*06 - validate GET {root}/reminders*/
void Test_04_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                path[100] = {0};

    strcat(path,PPS_PATH_REQ_BASE_PATH);
    strcat(path,"reminders");

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        NULL, 0, NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_PPSGetList(&req_params);
    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
}

/*07 - validate GET {root}/pdl*/
void Test_04_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                path[100] = {0};

    strcat(path,PPS_PATH_REQ_BASE_PATH);
    strcat(path,"pdl");

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        NULL, 0, NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_PPSGetList(&req_params);
    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
}

/*08 - invalid request GET {root}?filter:type=PDL*/
void Test_04_08_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                path[100] = {0};
    char                query[100] = {0};

    strcat(path,PPS_PATH_REQ_BASE_PATH);
    strcat(query,"filter:type=PDL");

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        query, strlen(query), NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_PPSGetList(&req_params);
    CU_ASSERT_NOT_EQUAL(return_status,DP_API_STATUS_OK);
}

/*09 - validatet GET {root}/catalog?filter:type=PDL*/
void Test_04_09_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                path[100] = {0};
    char                query[100] = {0};

    strcat(path,PPS_PATH_REQ_BASE_PATH);
    strcat(path,"catalog");
    strcat(query,"filter:type=PDL");

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};

    return_status = DPA_JSON_PPSGetList(&req_params);
    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
}

/*10 - validatet GET {root}/catalog?filter:state=RECORDING*/
void Test_04_10_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                path[100] = {0};
    char                query[100] = {0};

    strcat(path,PPS_PATH_REQ_BASE_PATH);
    strcat(path,"catalog");
    strcat(query,"filter:state=RECORDING");

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        query, strlen(query), NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_PPSGetList(&req_params);
    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
}



void Test_05_01_PPS(void)
{
    DPA_JSON_REQUEST_PARAMS request_params =  {METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, EVENT_PAYLOAD, strlen(EVENT_PAYLOAD),
                                                (void *)mydata,
                                                MyCallback};
    DPA_JSON_REQUEST_PARAMS test_param = {0};
    char msg[100]={0};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetServiceList(NULL,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessPostRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetServiceList(&test_param,msg)))
    {
        CU_FAIL("GetMetaData UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetServiceList(&test_param,msg)))
    {
        CU_FAIL("GetMetaData UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "/pps/householdsxxx/456/bookings";
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetServiceList(&test_param,msg)))
    {
        CU_FAIL("GetMetaData UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = PPS_BOOKING_REM_INVALID;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_GetServiceList(&test_param,msg)))
    {
        CU_FAIL("GetMetaData UT Failed !!!! Reason: Path param validation is not taken care");
    }
}

void Test_05_02_PPS(void)
{
    DPA_JSON_REQUEST_PARAMS request_params =  {METHOD_DELETE, PPS_DELETE_EVENT,
                                               strlen(PPS_DELETE_EVENT),
                                               NULL, 0, NULL, 0,
                                               (void *)mydata,
                                               MyCallback};
    DPA_JSON_REQUEST_PARAMS test_param = {0};
    char msg[100]={0};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(NULL,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }
    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "pps/householdsxxx/456/catalog/595";
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    test_param = request_params;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
}


void Test_05_03_PPS(void)
{
    DPA_JSON_REQUEST_PARAMS request_params =  {METHOD_DELETE, PPS_DELETE_BOOKINGS_RETAIN_RECORDING_SIGNUP,
                                               strlen(PPS_DELETE_BOOKINGS_RETAIN_RECORDING_SIGNUP),
                                               NULL, 0, NULL, 0,
                                               (void *)mydata,
                                               MyCallback};
    DPA_JSON_REQUEST_PARAMS test_param = {0};
    char msg[100]={0};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(NULL,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }
    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "pps/householdsxxx/456/catalog/595";
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    test_param = request_params;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
}

void Test_05_04_PPS(void)
{
    DPA_JSON_REQUEST_PARAMS request_params =  {METHOD_DELETE, PPS_DELETE_RECORDING_RETAIN_BOOKING_SIGNUP,
                                               strlen(PPS_DELETE_RECORDING_RETAIN_BOOKING_SIGNUP),
                                               NULL, 0, NULL, 0,
                                               (void *)mydata,
                                               MyCallback};
    DPA_JSON_REQUEST_PARAMS test_param = {0};
    char msg[100]={0};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(NULL,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }
    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "pps/householdsxxx/456/catalog/595";
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    test_param = request_params;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
}

void Test_05_05_PPS(void)
{
    DPA_JSON_REQUEST_PARAMS request_params =  {METHOD_DELETE, PPS_DELETE_BOOKING_RECORDING_RETAIN_SIGNUP,
                                               strlen(PPS_DELETE_BOOKING_RECORDING_RETAIN_SIGNUP),
                                               NULL, 0, NULL, 0,
                                               (void *)mydata,
                                               MyCallback};
    DPA_JSON_REQUEST_PARAMS test_param = {0};
    char msg[100]={0};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(NULL,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }
    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "pps/householdsxxx/456/catalog/595";
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    test_param = request_params;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
}

void Test_05_06_PPS(void)
{
    DPA_JSON_REQUEST_PARAMS request_params =  {METHOD_DELETE, PPS_DELETE_ALL_EPISODE,
                                               strlen(PPS_DELETE_ALL_EPISODE),
                                               NULL, 0, NULL, 0,
                                               (void *)mydata,
                                               MyCallback};
    DPA_JSON_REQUEST_PARAMS test_param = {0};
    char msg[100]={0};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(NULL,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }
    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "pps/householdsxxx/456/catalog/595";
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    test_param = request_params;
    if(SYSTEM_STATUS_IS_OK(DPA_JSON_PPSProcessDeleteRequest(&test_param,msg)))
    {
        CU_FAIL("DPA_JSON_PPSProcessDeleteRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
}


