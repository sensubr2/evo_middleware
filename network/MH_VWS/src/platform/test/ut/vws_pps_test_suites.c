#include "vws_test_internal.h"
#include "vwss_api_types.h"

#undef THREAD_POOL_ENABLE

/* PPS URL for bookings */
#define PPS_BOOKING "/pps/households/456/bookings"
#define PPS_REMINDER "/pps/households/456/reminders"
#define PPS_PDL_BOOKING_PATH "/pps/households/456/pdl"
#define PPS_DELETE "/pps/households/456/catalog/PEL:PVR://1"
#define PPS_RECURRENCE_PATH    "/pps/households/456/catalog/PEL:PVR://1/recurrence"
#define PPS_RECURRENCE_EPISODES_PATH    "/pps/households/456/catalog/PEL:PVR://1/recurrence/episodes"
#define PPS_RECURRENCE_BOOKINGS_PATH    "/pps/households/456/catalog/PEL:PVR://1/recurrence/bookings"
#define PPS_RECURRENCE_RECORDINGS_PATH    "/pps/households/456/catalog/PEL:PVR://1/recurrence/recordings"
#define PPS_CATALOG_KEEP_UPDATE "/pps/households/456/catalog/PEL:PVR://1/keep"
#define PPS_FETCH_PVR_INFO_WITH_DEVICE_ID "/pps/households/456/catalog/pvr/5"
#define PPS_FETCH_PVR_INFO_WITHOUT_DEVICE_ID "/pps/households/456/catalog/pvr/"
#define PPS_FETCH_ALL_PVRS_INFO "/pps/households/456/catalog/pvrs"
#define PPS_FETCH_PVR_INFO_WITH_DEFAULT_DEVICE_ID "/pps/households/456/catalog/pvr/default"
#define PPS_UPDATE_QUEUE_POS_VALID_PATH "/pps/households/456/catalog/PEL:PVR://7/transcodes/PEL:PVR://3221225478/queuePosition/2"
#define PPS_UPDATE_QUEUE_POS_INVALID_PATH "/pps/households/456/catalog/PEL:PVR://7/trans/PEL:PVR://3221225478/queuePosition/2"

#define PPS_MANAGEMENT_PATH "/pps/households/456/catalog/PEL:PVR://1/management"
#define PPS_INVALID_MANAGEMENT_PATH "/pps/households/456/catalog/PEL:PVR://1/manage"
#define PPS_CATALOG_LASTVIEWEDPOS_UPDATE "/pps/households/456/catalog/PEL:PVR://1/viewed/USER1/lastPosition"
#define PPS_CATALOG_LASTVIEWEDPOS_UPDATE_WITHOUT_PROFILEID "/pps/households/456/catalog/PEL:PVR://1/viewed/lastPosition"
#define PPS_TRANSCODE_BOOKING_VALID_PATH "/pps/households/456/catalog/PEL:PVR://1/transcodes"
#define PPS_TRANSCODE_BOOKING_INVALID_PATH "/pps/households/456/catalog/PEL:PVR://1/transcodeItems"
#define PPS_TRANSCODE_DELETE_ONE_VALID_PATH "/pps/households/456/catalog/PEL:PVR://1/transcodes/PEL:PVR://123"
#define PPS_TRANSCODE_DELETE_ONE_INVALID_PATH "/pps/households/456/catal/PEL:PVR://1/transcodeItems/PEL:PVR://123"
#define PPS_TRANSCODE_DELETE_ALL_VALID_PATH "/pps/households/456/catalog/PEL:PVR://1/transcodes"
#define PPS_TRANSCODE_DELETE_ALL_INVALID_PATH "/pps/household/4/catalog/PEL:PVR://1/transcodeItems"


#define PPS_STOP_PAYLOAD "stop"
#define PPS_INVALID_STOP_PAYLOAD "stp"
#define PPS_PATH_MAX_LEN 256

#define HTTP_METHOD_POST  "POST"
#define HTTP_METHOD_DELETE "DELETE"
#define HTTP_METHOD_PUT    "PUT"
#define HTTP_METHOD_GET  "GET"

#define PPS_REMOVE_BOOKMARK_PATH_LEN     (100)

/* PPS URL for bookmarks */
#define PPS_BOKMARKS "/pps/households/123/PEL:PVR://4/bookmarks"

#define TBR_PAYLOAD "{\"startTime\" : \"2014-08-24T23:00:00Z\",\"endTime\" : \"2014-08-24T23:45:00Z\",\"dvbChannel\" : \"dvb://A603.1.1F5\",\"pvr\" : \"nPVR\"}"
#define EVENT_PAYLOAD "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\"}"
#define REMINDER_EVENT_PAYLOAD "{\"dvbEvent\": \"dvb://d05.1.8;eb\",\"checkConflicts\" : \"NONE\", \"metadata\": { \"eventInfo\": { \"eName\": \"Pro Wrestling League \", \"eStartTime\": 1457434800,\"eDuration\": 7560000}}}"
#define INVALID_PAYLOAD "{dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\"}"

#define PAYLOAD_WITH_LOCK_OPTION "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"lock\" : true}"
#define PAYLOAD_WITH_KEEP_OPTION "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"keep\" : false}"
#define PAYLOAD_WITH_KEEP_OPTION_2 "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"keep\" : fal}"
#define PAYLOAD_WITH_METADATA   "{\"dvbEvent\":\"dvb://d05.1.4;a0db\", \"checkConflicts\":\"NONE\", \"metadata\":{ \"eventInfo\": {\"eName\":\"Subah Ka Bouncer\", \
                                          \"eStartTime\":1463097600, \"eDuration\":600000,\"shortSynopsis\":\"Short synopsis of the event\", \"media\": [{ \"uri\": \"http://localhost:8081/NDS/posters/color/Logo001_eng.svg\" }]}}}"
#define PAYLOAD_WITH_METADATA_WITH_OUT_MEDIA   "{\"dvbEvent\":\"dvb://d05.1.4;a0db\", \"checkConflicts\":\"NONE\", \"metadata\":{ \"eventInfo\": {\"eName\":\"Subah Ka Bouncer\", \
                                          \"eStartTime\":1463097600, \"eDuration\":600000}}}"
#define PAYLOAD_WITH_METADATA_TWO_MEDIA_URLS   "{\"dvbEvent\":\"dvb://d05.1.4;a0db\", \"checkConflicts\":\"NONE\", \"metadata\":{ \"eventInfo\": {\"eName\":\"Subah Ka Bouncer\", \
                                                  \"eStartTime\":1463097600, \"eDuration\":600000, \"media\": [{ \"uri\": \"http://localhost:8081/NDS/posters/color/Logo001_eng.svg\" }, \
                                                  { \"uri\": \"http://localhost:8081/NDS/posters/color/Logo001_eng1.svg\" }]}}}"
#define PAYLOAD_WITH_METADATA_WITHOUT_SHORT_SYNOPSIS   "{\"dvbEvent\":\"dvb://d05.1.4;a0db\", \"checkConflicts\":\"NONE\", \"metadata\":{ \"eventInfo\": {\"eName\":\"Subah Ka Bouncer\", \
                                          \"eStartTime\":1463097600, \"eDuration\":600000, \"media\": [{ \"uri\": \"http://localhost:8081/NDS/posters/color/Logo001_eng.svg\" }]}}}"

#define PAYLOAD_WITH_RECURENCE_OPTION "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"recurrence\" : \"SERIES\"}"
#define PAYLOAD_WITH_INVALID_RECURENCE "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"recurrence\" : \"SHOWNF\"}"
#define PAYLOAD_WITH_TITLE "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"title\" : \"EVO_PROG1\"}"

#define PAYLOAD_WITH_BOOKMARK_INFO "{\"uri\" : \"/ccs/devices/123/snapshot/bfsjllbjllsnap_id9.bmp\",\"annotation\" : \"My Favourite Action Scene\",\"position\" : 25}"
#define PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_POS  "{\"uri\" : \"/ccs/devices/123/snapshot/bfsjllbjllsnap_id9.bmp\",\"annotation\" : \"My Favourite Action Scene\"}"
#define PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_ANNOT "{\"uri\" : \"/ccs/devices/123/snapshot/bfsjllbjllsnap_id9.bmp\",\"position\" : 25}"
#define PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_URI "{\"annotation\" : \"My Favourite Action Scene\",\"position\" : 25}"


#define PAYLOAD_WITH_CHECK_CONFLICT_NONE "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"checkConflicts\" : \"NONE\"}"
#define PAYLOAD_WITH_CHECK_CONFLICT_MANUAL "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"checkConflicts\" : \"MANUAL\"}"
#define PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"checkConflicts\" : \"AUTOMATIC\"}"
#define PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC_GUARANTEED "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"checkConflicts\" : \"AUTOMATIC/GUARANTEED\"}"
#define PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC_REBOOK "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\",\"pvr\" : \"nPVR\",\"checkConflicts\" : \"AUTOMATIC/REBOOK\"}"

#define PAYLOAD_WITH_EVENT_START_TIME_CHANNEL "{\"eventStartTime\" : \"2015-06-30T12:10:00Z\",\"eventChannel\" : \"dvb://A603.1.1F5\"}"
#define PAYLOAD_WITH_EVENT_START_TIME_WITHOUT_CHANNEL "{\"eventStartTime\" : \"2015-06-30T12:10:00Z\"}"
#define PAYLOAD_WITH_EVENT_CHANNEL_WITHOUT_START_TIME "{\"eventChannel\" : \"dvb://A603.1.1F5\"}"

#define SHED_INST_ID_PAYLOAD_WITH_DVB_QUADRATS "{\"scheduleInstanceId\" : \"dvb://a603.1.1f4;405C~dvb://a603.1.1f4;405C\"}"
#define SHED_INST_ID_PAYLOAD_WITH_OPAQUE_STRINGS "{\"scheduleInstanceId\" : \"programid://1578657167~programid://591275193\"}"
#define SHED_INST_ID_INVALID_PAYLOAD "{\"scheduleInstanceId\" : \"ABC\"}"
#define SHED_INST_ID_PAYLOAD_WITH_DVB_TRIPLETS_AND_INVALID_FORMAT "{\"scheduleInstanceId\" : \"dvb://a603.1.1f4\"}"

#define CATALOG_KEEP_UPDATE_PAYLOAD_WITH_KEEP_TRUE "{\"keep\" : true }"
#define CATALOG_KEEP_UPDATE_PAYLOAD_WITH_KEEP_FALSE "{\"keep\" : false }"
#define CATALOG_LASTVIEWEDPOS_UPDATE_PAYLOAD "{\"lastPosition\" : \"01:20:00\" }"
#define CATALOG_LASTVIEWEDPOS_UPDATE_PAYLOAD_WITHOUT_VALUE "{\"lastPosition\" : }"
#define PDL_PAYLOAD_WITH_VALID_PARAMS "{\"contentId\": \"programid://1495423~programid://1495423\",\"contentinstancedelivery\": { \
        \"uri\": \"http://10.225.86.166/content/osn/MOVIE/osn-STST0003000000000333-201310050218340000.nff\",\
        \"physicalContentId\": \"newco-NEWC0300000000007420-201503141024210000.nff\",\
        \"fileSize\": 32413414},\"content\": {\"title\": \"Speed Test\",\"duration\": 10500002,\"synopsis\": \"Not Available\"}}"

#define PDL_PAYLOAD_WITH_OUT_CONT_INST_DELIVERY "{\"contentId\": \"programid://1495423~programid://1495423\"}"
#define PDL_PAYLOAD_WITH_OUT_URI "{\"contentId\": \"programid://1495423~programid://1495423\",\"contentinstancedelivery\": {\"fileSize\": 32413414}"

#define SERIES_BOOKING_PAYLOAD "{\"dvbEvent\" : \"dvb://A603.1.1F5;7A\", \"recurrence\" : \"SERIES\"}"
#define SERIES_UPDATE_PAYLOAD "{\"recurrence\" : \"SERIES\"}"
#define PPS_RECURRENCE_UNLINK_PAYLOAD "{\"recurrence\" : \"NONE\"}"
#define TRANSCODE_BOOKING_PAYLOAD "{\"transcodeProfile\" : \"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\" }"
#define PPS_TRANSCODE_BOOKING_QUERY_WITH_AUDIO "audioLanguages=eng"
#define PPS_TRANSCODE_BOOKING_QUERY_WITH_AUDIOS "audioLanguages=swe,eng,fra,ukr,rus"
#define PPS_TRANSCODE_BOOKING_QUERY_WITH_INVALID_AUDIOS "audioLanguages=swe,123,fr,ukr,rus"

CU_TestInfo pps_test_suite[] = {
    {"01 - PPS - Request Process API", Test_01_01_PPS},
    {"02 - PPS - Request Process API", Test_01_02_PPS},
#ifdef ENABLE_RCE_SUPPORT
    {"03 - PPS - Request Process API", Test_01_03_PPS},
#endif
    {"04 - PPS - Deletes Booked Event", Test_01_04_PPS},
    {"05 - PPS - Book Event By schedule_instance id which has dvb quadrats", Test_01_05_PPS},
    {"06 - PPS - Book Event By schedule_instance id which has opaque strings", Test_01_06_PPS},
    {"07 - PPS - Book Event By schedule_instance id which has invalid payload", Test_01_07_PPS},
    {"08 - PPS - Book Event By schedule_instance id which has invalid payload and only dvb triplet information", Test_01_08_PPS},
    {"09 - PPS - Catalog keep update with keep payload true", Test_01_09_PPS},
    {"10 - PPS - Catalog keep update with keep payload fasle", Test_01_10_PPS},
    {"11 - PPS - GET PVR information with device id",Test_01_11_PPS},
    {"12 - PPS - GET PVR information with out  device id",Test_01_12_PPS},
    {"13 - PPS - GET All PVR's information",Test_01_13_PPS},
    {"14 - PPS - Stop an ongoing record", Test_01_14_PPS},
    {"15 - PPS - Booking series events", Test_01_15_PPS},
    {"16 - PPS - Updating normal event to series event", Test_01_16_PPS},
    {"17 - PPS - Unlinking episode from series", Test_01_17_PPS},
    {"18 - PPS - Catalog update last viewed position", Test_01_18_PPS},
    {"19 - PPS - Catalog update last viewed position without userprofile ID param", Test_01_19_PPS},
    {"20 - PPS - Catalog update last viewed Position without last position value in payload", Test_01_20_PPS},
    {"21 - PPS - Delete bookings and recordings of a series", Test_01_21_PPS},
    {"22 - PPS - Delete bookings of a series", Test_01_22_PPS},
    {"23 - PPS - Delete recordings of a series", Test_01_23_PPS},
    {"24 - PPS - PDL booking with valid params", Test_01_24_PPS},
    {"25 - PPS - PDL booking without ContentInstancedelivery", Test_01_25_PPS},
    {"26 - PPS - PDL booking without download uri", Test_01_26_PPS},
#ifdef ENABLE_SYNC_AND_GO
    {"27 - PPS - Transcode booking with valid path without Audio", Test_01_27_PPS},
    {"28 - PPS - Transcode booking with in valid path", Test_01_28_PPS},
    {"29 - PPS - Delete transcode one from catalog - valid path", Test_01_29_PPS},
    {"30 - PPS - Delete transcode one from catalog - invalid path", Test_01_30_PPS},
    {"31 - PPS - Delete transcode all from catalog - valid path", Test_01_31_PPS},
    {"32 - PPS - Delete transcode all from catalog - invalid path", Test_01_32_PPS},
    {"33 - PPS - Update Transcode Queue pos - valid path", Test_01_33_PPS},
    {"34 - PPS - Update Transcode Queue pos - invalid path", Test_01_34_PPS},
#endif
    {"35 - PPS - Get PVR information with default device ID", Test_01_35_PPS},
    {"36 - PPS - POST Book reminder with requried params", Test_01_36_PPS},
    {"37 - PPS - Booking an event with dvbEvent and metadata", Test_01_37_PPS},
    {"38 - PPS - Booking an event with dvbEvent and metadata with media", Test_01_38_PPS},
    {"39 - PPS - Booking an event with dvbEvent and metadata with two media urls", Test_01_39_PPS},
    {"40 - PPS - Booking an event with dvbEvent and metadata without short synopsis", Test_01_40_PPS},
#ifdef ENABLE_SYNC_AND_GO
    {"41 - PPS - Transcode booking with valid path and Audio", Test_01_41_PPS},
    {"42 - PPS - Transcode booking with valid path and Multi Audio", Test_01_42_PPS},
    {"43 - PPS - Transcode booking with valid path and Invalid Audio", Test_01_43_PPS},
#endif
    CU_TEST_INFO_NULL
};

static bool isCallbackCalled = false;
static int *user_test_data;

static void VWSSSPCallback( void *userData,
                        uint32_t httpCode, int32_t respSize, const char* contentType,
                        bool completed, const char *additionalHeader, const char *respBuffer,
                        uint32_t respBufferSize, bool redirect)
{
    isCallbackCalled = true;
    user_test_data = (int *)userData;
    //do nothing
}

static char mydata[50] = "MyData";

static int init_pps_test_suite()
{
    return 0;
}

static int clean_pps_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_pps_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[PPS : Basic]", init_pps_test_suite, clean_pps_test_suite, pps_test_suite};
    return &this_suit_info;
}

void Test_01_01_PPS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, TBR_PAYLOAD, strlen(TBR_PAYLOAD),
                                                (void *)mydata,
                                                VWSSSPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {0};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "/pps/householdsxxx/456/bookings";
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    strcpy(test_param.method,"Ganesh");
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with invalid payload syntax */
    test_param = request_params;
    test_param.payload = INVALID_PAYLOAD;
    test_param.payload_length = strlen(INVALID_PAYLOAD);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: payload with wrong event id ");
    }

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

    /* Check callback is called or not */
    sleep(2);
    if(!isCallbackCalled)
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback is not called ");
    }

    /* Check the user data received in callback have proper data */
    if(isCallbackCalled)
    {
        if(strcmp(user_test_data, mydata))
        {
            CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: User data value is chnaged ");
        }
    }
}

void Test_01_02_PPS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = { HTTP_METHOD_POST, PPS_BOOKING,
                                              strlen(PPS_BOOKING),
                                              NULL, 0, EVENT_PAYLOAD, strlen(EVENT_PAYLOAD),
                                              (void *)mydata,
                                              VWSSSPCallback };
    VWSS_SP_REQUEST_PARAMS test_param = {0};

    /* passing with valid dvb event payload */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Valid payload failed !!!");
    }

    /* passing with valid keep payload */
    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_KEEP_OPTION;
    test_param.payload_length = strlen(PAYLOAD_WITH_KEEP_OPTION);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with valid keep option failed !!!");
    }

    /* passing with valid lock payload */
    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_LOCK_OPTION;
    test_param.payload_length = strlen(PAYLOAD_WITH_LOCK_OPTION);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with valid lock option failed !!!");
    }

    /* passing with invalid keep payload */
    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_KEEP_OPTION_2;
    test_param.payload_length = strlen(PAYLOAD_WITH_KEEP_OPTION_2);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with wrong keep option passed !!! ");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_RECURENCE_OPTION;
    test_param.payload_length = strlen(PAYLOAD_WITH_RECURENCE_OPTION);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with valid recurrence option failed!!!");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_INVALID_RECURENCE;
    test_param.payload_length = strlen(PAYLOAD_WITH_INVALID_RECURENCE);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with invalid recurrence option passed!!!");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_TITLE;
    test_param.payload_length = strlen(PAYLOAD_WITH_TITLE);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with valid title failed!!!");
    }
    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_CHECK_CONFLICT_NONE;
    test_param.payload_length = strlen(PAYLOAD_WITH_CHECK_CONFLICT_NONE);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with checkConflict NONE failed ");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_CHECK_CONFLICT_MANUAL;
    test_param.payload_length = strlen(PAYLOAD_WITH_CHECK_CONFLICT_MANUAL);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with checkConflict MANUAL failed ");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC;
    test_param.payload_length = strlen(PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with checkConflict AUTOMATIC failed ");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC_GUARANTEED;
    test_param.payload_length = strlen(PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC_GUARANTEED);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with checkConflict AUTOMATIC_GUARANTEED failed ");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC_REBOOK;
    test_param.payload_length = strlen(PAYLOAD_WITH_CHECK_CONFLICT_AUTOMATIC_REBOOK);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with checkConflict AUTOMATIC_REBOOK failed ");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_EVENT_START_TIME_CHANNEL;
    test_param.payload_length = strlen(PAYLOAD_WITH_EVENT_START_TIME_CHANNEL);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed for event start time and channel!!!!  ");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_EVENT_START_TIME_WITHOUT_CHANNEL;
    test_param.payload_length = strlen(PAYLOAD_WITH_EVENT_START_TIME_WITHOUT_CHANNEL);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with missing mandatory param(channel) passed! ");
    }

    test_param = request_params;
    test_param.payload = PAYLOAD_WITH_EVENT_CHANNEL_WITHOUT_START_TIME;
    test_param.payload_length = strlen(PAYLOAD_WITH_EVENT_CHANNEL_WITHOUT_START_TIME);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: payload with missing mandatory param(event start time) passed! ");
    }
}

#ifdef ENABLE_RCE_SUPPORT
/* Below is the test case for add bookmark and Remove Bookmark */
void Test_01_03_PPS(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_UNKNOWN_ERROR;
    uint8_t delete_bokmark_path[PPS_REMOVE_BOOKMARK_PATH_LEN] = {0};
    VWSS_SP_REQUEST_PARAMS request_params = { HTTP_METHOD_POST, PPS_BOKMARKS,
                                              strlen(PPS_BOKMARKS),
                                              NULL, 0, PAYLOAD_WITH_BOOKMARK_INFO, strlen(PAYLOAD_WITH_BOOKMARK_INFO),
                                              (void *)mydata,
                                              VWSSSPCallback };
    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

   /* Add bookmark test cases */
   if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
   {
       CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!!");
   }

   request_params.payload = PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_POS;
   request_params.payload_length = strlen(PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_POS);

   test_param = request_params;

   status = VWSS_SP_PPS_ProcessRequest(&test_param);

   CU_ASSERT_EQUAL(status,VWSS_API_STATUS_ERROR);

   request_params.payload = PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_ANNOT;
   request_params.payload_length = strlen(PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_ANNOT);

   test_param = request_params;

   status = VWSS_SP_PPS_ProcessRequest(&test_param);

   CU_ASSERT_EQUAL(status,VWSS_API_STATUS_OK);

   request_params.payload = PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_URI;
   request_params.payload_length = strlen(PAYLOAD_WITH_BOOKMARK_INFO_WITHOUT_URI);

   test_param = request_params;

   status = VWSS_SP_PPS_ProcessRequest(&test_param);

   CU_ASSERT_EQUAL(status,VWSS_API_STATUS_OK);

   /* Remove Bookmark test cases */

   sprintf(delete_bokmark_path,"%s/23",PPS_BOKMARKS);

   request_params.path = delete_bokmark_path;
   request_params.path_length = strlen(delete_bokmark_path);
   printf("delete_bokmark_path len = %s  | %d \n",delete_bokmark_path,strlen(delete_bokmark_path));
   strcpy(request_params.method,HTTP_METHOD_DELETE);
   request_params.payload = NULL;
   request_params.payload_length = 0;

   test_param = request_params;

   status = VWSS_SP_PPS_ProcessRequest(&test_param);

   CU_ASSERT_EQUAL(status,VWSS_API_STATUS_OK);
 }
#endif

void Test_01_04_PPS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_DELETE,
                                               strlen(PPS_DELETE),
                                                NULL, 0, NULL, NULL,
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_05_PPS(void)
{
    /*Book Event By schedule_instance id which has dvb quadrats*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, SHED_INST_ID_PAYLOAD_WITH_DVB_QUADRATS,
                                                strlen(SHED_INST_ID_PAYLOAD_WITH_DVB_QUADRATS),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_06_PPS(void)
{
    /*Book Event By schedule_instance id which has opaque strings*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, SHED_INST_ID_PAYLOAD_WITH_OPAQUE_STRINGS,
                                                strlen(SHED_INST_ID_PAYLOAD_WITH_OPAQUE_STRINGS),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_07_PPS(void)
{
    /*Book Event By schedule_instance id which has invalid payload*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, SHED_INST_ID_INVALID_PAYLOAD,
                                                strlen(SHED_INST_ID_INVALID_PAYLOAD),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: invalid payload input is passed !!! BLOCKER ");
    }

}

void Test_01_08_PPS(void)
{
    /*PPS - Book Event By schedule_instance id which has invalid payload and only dvb triplet information*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, SHED_INST_ID_PAYLOAD_WITH_DVB_TRIPLETS_AND_INVALID_FORMAT,
                                                strlen(SHED_INST_ID_PAYLOAD_WITH_DVB_TRIPLETS_AND_INVALID_FORMAT),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: invalid payload input is passed !!! BLOCKER ");
    }

}

void Test_01_09_PPS(void)
{
    /* PPS - Update protected flag to true to existing event */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, PPS_CATALOG_KEEP_UPDATE,
                                               strlen(PPS_CATALOG_KEEP_UPDATE),
                                                NULL, 0, CATALOG_KEEP_UPDATE_PAYLOAD_WITH_KEEP_TRUE,
                                                strlen(CATALOG_KEEP_UPDATE_PAYLOAD_WITH_KEEP_TRUE),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed while updating keep flag(true)!!!!");
    }
}

void Test_01_10_PPS(void)
{
    /* PPS - Update protected flag to false to existing event */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, PPS_CATALOG_KEEP_UPDATE,
                                               strlen(PPS_CATALOG_KEEP_UPDATE),
                                                NULL, 0, CATALOG_KEEP_UPDATE_PAYLOAD_WITH_KEEP_FALSE,
                                                strlen(CATALOG_KEEP_UPDATE_PAYLOAD_WITH_KEEP_FALSE),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed while updating keep flag(false) !!!! ");
    }
}

void Test_01_11_PPS(void)
{
    /*PPS - GET PVR information with device id*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, PPS_FETCH_PVR_INFO_WITH_DEVICE_ID,
                                               strlen(PPS_FETCH_PVR_INFO_WITH_DEVICE_ID),
                                                NULL, 0, NULL,
                                                0,
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_12_PPS(void)
{
    /*PPS - GET PVR information with out  device id*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, PPS_FETCH_PVR_INFO_WITHOUT_DEVICE_ID,
                                               strlen(PPS_FETCH_PVR_INFO_WITHOUT_DEVICE_ID),
                                                NULL, 0, NULL,
                                                0,
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Invalid params function gets passed !!! BLOCKER ");
    }

}

void Test_01_13_PPS(void)
{
    /*PPS - GET All PVR's information*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, PPS_FETCH_ALL_PVRS_INFO,
                                               strlen(PPS_FETCH_ALL_PVRS_INFO),
                                                NULL, 0, NULL,
                                                0,
                                                (void *)mydata,
                                                VWSSSPCallback};

    /*Status is not OK as the implemetation is not done*/
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!!Status is OK as the implemetation is not done !!! BLOCKER ");
    }

}

void Test_01_14_PPS(void)
{
    /*PPS - Stop ongoing recording related test cases*/

    char path[PPS_PATH_MAX_LEN] = {0};
    char pld[PPS_PATH_MAX_LEN] = {0};
    strcpy(pld, PPS_STOP_PAYLOAD);

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_MANAGEMENT_PATH,
                                               strlen(PPS_MANAGEMENT_PATH),
                                                NULL, 0, pld,
                                                strlen(PPS_STOP_PAYLOAD),
                                                (void *)mydata,
                                                VWSSSPCallback};

    strcpy(path, PPS_INVALID_MANAGEMENT_PATH);
    strcpy(pld, PPS_STOP_PAYLOAD);
    request_params.path = path;
    request_params.path_length = strlen(path);
    request_params.payload = pld;
    request_params.payload_length = strlen(pld);

    /*Invalid Test - Should fail*/
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Invalid stop request passed!!! BLOCKER !!!!! ");
    }

    strcpy(path, PPS_MANAGEMENT_PATH);
    strcpy(pld, PPS_STOP_PAYLOAD);
    request_params.path = path;
    request_params.path_length = strlen(path);
    request_params.payload = pld;
    request_params.payload_length = strlen(pld);

    /*Valid Test - Should Succeed*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Valid stop request failed!!! BLOCKER !!!!! ");
    }

    strcpy(path, PPS_INVALID_MANAGEMENT_PATH);
    strcpy(pld, PPS_INVALID_STOP_PAYLOAD);
    request_params.path = path;
    request_params.path_length = strlen(path);
    request_params.payload = pld;
    request_params.payload_length = strlen(pld);

    /*Invalid Test - Should fail*/
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Invalid stop request passed!!! BLOCKER !!!!! ");
    }

    strcpy(path, PPS_MANAGEMENT_PATH);
    strcpy(pld, PPS_INVALID_STOP_PAYLOAD);
    request_params.path = path;
    request_params.path_length = strlen(path);
    request_params.payload = pld;
    request_params.payload_length = strlen(pld);

    /*Invalid Test - Should fail*/
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Invalid stop request passed!!! BLOCKER !!!!! ");
    }

}

void Test_01_15_PPS(void)
{
    /*PPS - Booking Series Event*/
    char payload[PPS_PATH_MAX_LEN] = {0};

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING), NULL, 0,
                                               SERIES_BOOKING_PAYLOAD,
                                               strlen(SERIES_BOOKING_PAYLOAD),
                                               (void *)mydata, VWSSSPCallback};

    /* Valid test case */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Delete recurrence failed. ");
    }

    /* In Valid test case passing payload with out dvbEvent/ScheduleinstanceID */
    strcpy(payload, SERIES_UPDATE_PAYLOAD);
    request_params.payload = payload;
    request_params.payload_length = strlen(payload);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Delete recurrence failed. ");
    }
}

void Test_01_16_PPS(void)
{
    /*PPS - Updating Normal event to series*/
    char pld[PPS_PATH_MAX_LEN] = {0};

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_RECURRENCE_PATH,
                                               strlen(PPS_RECURRENCE_PATH), NULL, 0,
                                               SERIES_UPDATE_PAYLOAD,
                                               strlen(SERIES_UPDATE_PAYLOAD),
                                               (void *)mydata, VWSSSPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Delete recurrence failed. ");
    }
}

void Test_01_17_PPS(void)
{
    /*PPS - Unlink Series event from Series*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_RECURRENCE_PATH,
                                               strlen(PPS_RECURRENCE_PATH), NULL, 0,
                                               PPS_RECURRENCE_UNLINK_PAYLOAD,
                                               strlen(PPS_RECURRENCE_UNLINK_PAYLOAD),
                                               (void *)mydata, VWSSSPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Delete recurrence failed. ");
    }
}

void Test_01_18_PPS(void)
{
    /* PPS - Update Last Viewed Position of a pvr content */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, PPS_CATALOG_LASTVIEWEDPOS_UPDATE,
                                               strlen(PPS_CATALOG_LASTVIEWEDPOS_UPDATE),
                                                NULL, 0, CATALOG_LASTVIEWEDPOS_UPDATE_PAYLOAD,
                                                strlen(CATALOG_LASTVIEWEDPOS_UPDATE_PAYLOAD),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed while updating LastViewed Position!!!!");
    }
}

void Test_01_19_PPS(void)
{
    /* PPS - Try to Update Last Viewed Position of a pvr content without passing the userprofile ID*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, PPS_CATALOG_LASTVIEWEDPOS_UPDATE_WITHOUT_PROFILEID,
                                               strlen(PPS_CATALOG_LASTVIEWEDPOS_UPDATE_WITHOUT_PROFILEID),
                                                NULL, 0, CATALOG_LASTVIEWEDPOS_UPDATE_PAYLOAD,
                                                strlen(CATALOG_LASTVIEWEDPOS_UPDATE_PAYLOAD),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT passed without manadatory userprofileID param!!!!");
    }
}

void Test_01_20_PPS(void)
{
    /* PPS - Try to Update Last Viewed Position of a pvr content without last viewed position value in payload */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, PPS_CATALOG_LASTVIEWEDPOS_UPDATE,
                                               strlen(PPS_CATALOG_LASTVIEWEDPOS_UPDATE),
                                                NULL, 0, CATALOG_LASTVIEWEDPOS_UPDATE_PAYLOAD_WITHOUT_VALUE,
                                                strlen(CATALOG_LASTVIEWEDPOS_UPDATE_PAYLOAD_WITHOUT_VALUE),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT passed without last viewed position value in payload!!!!");
    }
}

void Test_01_21_PPS(void)
{
    /*PPS - Delete bookings and recordings of a series*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_RECURRENCE_EPISODES_PATH,
                                               strlen(PPS_RECURRENCE_EPISODES_PATH), NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata, VWSSSPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Delete all in series failed. ");
    }
}

void Test_01_22_PPS(void)
{
    /*PPS - Delete bookings of a series*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_RECURRENCE_BOOKINGS_PATH,
                                               strlen(PPS_RECURRENCE_BOOKINGS_PATH), NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata, VWSSSPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Delete bookings in series failed. ");
    }
}

void Test_01_23_PPS(void)
{
    /*PPS - Delete recordings of a series*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_RECURRENCE_RECORDINGS_PATH,
                                               strlen(PPS_RECURRENCE_RECORDINGS_PATH), NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata, VWSSSPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Delete recordings in series failed. ");
    }
}

void Test_01_24_PPS(void)
{
    /*PPS - PDL booking with valid params*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_PDL_BOOKING_PATH,
                                               strlen(PPS_PDL_BOOKING_PATH), NULL, 0,
                                               PDL_PAYLOAD_WITH_VALID_PARAMS,
                                               strlen(PDL_PAYLOAD_WITH_VALID_PARAMS),
                                               (void *)mydata, VWSSSPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: PDL Booking failed ");
    }
}

void Test_01_25_PPS(void)
{
    /*PPS - PDL booking without ContentInstancedelivery*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_PDL_BOOKING_PATH,
                                               strlen(PPS_PDL_BOOKING_PATH), NULL, 0,
                                               PDL_PAYLOAD_WITH_OUT_CONT_INST_DELIVERY,
                                               strlen(PDL_PAYLOAD_WITH_OUT_CONT_INST_DELIVERY),
                                               (void *)mydata, VWSSSPCallback};


    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: PDL Booking Passed with out mandatory params ");
    }
}

void Test_01_26_PPS(void)
{
    /*PPS - PDL booking without download uri*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_PDL_BOOKING_PATH,
                                               strlen(PPS_PDL_BOOKING_PATH), NULL, 0,
                                               PDL_PAYLOAD_WITH_OUT_URI,
                                               strlen(PDL_PAYLOAD_WITH_OUT_URI),
                                               (void *)mydata, VWSSSPCallback};


    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: PDL Booking Passed with out mandatory params ");
    }
}

#ifdef ENABLE_SYNC_AND_GO
void Test_01_27_PPS(void)
{
    /* PPS - Transcode Booking */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_TRANSCODE_BOOKING_VALID_PATH,
                                               strlen(PPS_TRANSCODE_BOOKING_VALID_PATH),
                                               NULL, 0,
                                               TRANSCODE_BOOKING_PAYLOAD,
                                               strlen(TRANSCODE_BOOKING_PAYLOAD),
                                               (void *)mydata, VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode Booking failed for valid path.....");
    }
}

void Test_01_28_PPS(void)
{
    /* PPS - Transcode Booking with invalid profile ID */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_TRANSCODE_BOOKING_INVALID_PATH,
                                               strlen(PPS_TRANSCODE_BOOKING_INVALID_PATH),
                                               NULL, 0,
                                               TRANSCODE_BOOKING_PAYLOAD,
                                               strlen(TRANSCODE_BOOKING_PAYLOAD),
                                               (void *)mydata, VWSSSPCallback};


    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode Booking failed for invalid path.....");
    }
}
void Test_01_29_PPS(void)
{
    /* PPS - Transcode delete one item from catalog - valid param */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_TRANSCODE_DELETE_ONE_VALID_PATH,
                                               strlen(PPS_TRANSCODE_DELETE_ONE_VALID_PATH), NULL, 0,
                                               NULL, 0, (void *)mydata, VWSSSPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode delete item failed for valid path.....");
    }
}

void Test_01_30_PPS(void)
{
    /* PPS - Transcode delete one item from catalog - invalid param */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_TRANSCODE_DELETE_ONE_INVALID_PATH,
                                               strlen(PPS_TRANSCODE_DELETE_ONE_INVALID_PATH), NULL, 0,
                                               NULL, 0, (void *)mydata, VWSSSPCallback};


    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode delete item failed for invalid path.....");
    }
}

void Test_01_31_PPS(void)
{
    /* PPS - Transcode delete all items from catalog - valid param */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_TRANSCODE_DELETE_ALL_VALID_PATH,
                                               strlen(PPS_TRANSCODE_DELETE_ALL_VALID_PATH), NULL, 0,
                                               NULL, 0, (void *)mydata, VWSSSPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode delete all failed for valid path.....");
    }
}

void Test_01_32_PPS(void)
{
    /* PPS - Transcode delete all items from catalog - invalid param */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_DELETE, PPS_TRANSCODE_DELETE_ALL_INVALID_PATH,
                                               strlen(PPS_TRANSCODE_DELETE_ALL_INVALID_PATH), NULL, 0,
                                               NULL, 0, (void *)mydata, VWSSSPCallback};


    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode delete all failed for invalid path.....");
    }
}

void Test_01_33_PPS(void)
{
    /* PPS - Update Transcode Queue pos  - valid path*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, PPS_UPDATE_QUEUE_POS_VALID_PATH,
                                               strlen(PPS_UPDATE_QUEUE_POS_VALID_PATH),
                                                NULL, 0, NULL,0,
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed while updating transcode queue pos!!!!");
    }
}

void Test_01_34_PPS(void)
{
    /* PPS - Update Transcode Queue pos  - invalid path*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, PPS_UPDATE_QUEUE_POS_INVALID_PATH,
                                               strlen(PPS_UPDATE_QUEUE_POS_INVALID_PATH),
                                                NULL, 0,  NULL, 0 ,
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest passed even with invalid path of queue pos update!!!!");
    }
}

void Test_01_41_PPS(void)
{
    /* PPS - Transcode Booking with audio language. Test_01_27_PPS without audio language */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_TRANSCODE_BOOKING_VALID_PATH,
                                               strlen(PPS_TRANSCODE_BOOKING_VALID_PATH),
                                               PPS_TRANSCODE_BOOKING_QUERY_WITH_AUDIO,
                                               strlen(PPS_TRANSCODE_BOOKING_QUERY_WITH_AUDIO),
                                               TRANSCODE_BOOKING_PAYLOAD,
                                               strlen(TRANSCODE_BOOKING_PAYLOAD),
                                               (void *)mydata, VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode Booking failed for valid path.....");
    }
}

void Test_01_42_PPS(void)
{
    /* PPS - Transcode Booking with multiple audio languages */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_TRANSCODE_BOOKING_VALID_PATH,
                                               strlen(PPS_TRANSCODE_BOOKING_VALID_PATH),
                                               PPS_TRANSCODE_BOOKING_QUERY_WITH_AUDIOS,
                                               strlen(PPS_TRANSCODE_BOOKING_QUERY_WITH_AUDIOS),
                                               TRANSCODE_BOOKING_PAYLOAD,
                                               strlen(TRANSCODE_BOOKING_PAYLOAD),
                                               (void *)mydata, VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode Booking failed for valid path.....");
    }
}

void Test_01_43_PPS(void)
{
    /* PPS - Transcode Booking with invalid audio language */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_TRANSCODE_BOOKING_VALID_PATH,
                                               strlen(PPS_TRANSCODE_BOOKING_VALID_PATH),
                                               PPS_TRANSCODE_BOOKING_QUERY_WITH_INVALID_AUDIOS,
                                               strlen(PPS_TRANSCODE_BOOKING_QUERY_WITH_INVALID_AUDIOS),
                                               TRANSCODE_BOOKING_PAYLOAD,
                                               strlen(TRANSCODE_BOOKING_PAYLOAD),
                                               (void *)mydata, VWSSSPCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!! Reason: Transcode Booking with invalid audio code...");
    }
}
#endif

void Test_01_35_PPS(void)
{
    /*PPS - GET PVR information with default device ID*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, PPS_FETCH_PVR_INFO_WITH_DEFAULT_DEVICE_ID,
                                               strlen(PPS_FETCH_PVR_INFO_WITH_DEFAULT_DEVICE_ID),
                                                NULL, 0, NULL,
                                                0,
                                                (void *)mydata,
                                                VWSSSPCallback};

    /*Status is not OK as the implemetation is not done*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_PPS_ProcessRequest UT Failed !!!!Status is OK as the implemetation is not done !!! BLOCKER ");
    }

}

void Test_01_36_PPS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_REMINDER,
                                               strlen(PPS_REMINDER),
                                                NULL, 0, REMINDER_EVENT_PAYLOAD, strlen(REMINDER_EVENT_PAYLOAD),
                                                (void *)mydata,
                                                VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&test_param)))
    {
        CU_FAIL("TS-Test_01_36_PPS: VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}

void Test_01_37_PPS(void)
{
        /*Book Event By dvblocator and metadata*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, PAYLOAD_WITH_METADATA,
                                                strlen(PAYLOAD_WITH_METADATA),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_38_PPS(void)
{
    /*Book Event By dvblocator and metadata with out media*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, PAYLOAD_WITH_METADATA_WITH_OUT_MEDIA,
                                                strlen(PAYLOAD_WITH_METADATA_WITH_OUT_MEDIA),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_39_PPS(void)
{
        /*Book Event By dvblocator and metadata with two media urls*/

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, PAYLOAD_WITH_METADATA_TWO_MEDIA_URLS,
                                                strlen(PAYLOAD_WITH_METADATA_TWO_MEDIA_URLS),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_40_PPS(void)
{
        /*Book Event By dvblocator and metadata without short synopsis */

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST, PPS_BOOKING,
                                               strlen(PPS_BOOKING),
                                                NULL, 0, PAYLOAD_WITH_METADATA_WITHOUT_SHORT_SYNOPSIS,
                                                strlen(PAYLOAD_WITH_METADATA_WITHOUT_SHORT_SYNOPSIS),
                                                (void *)mydata,
                                                VWSSSPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_PPS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}


