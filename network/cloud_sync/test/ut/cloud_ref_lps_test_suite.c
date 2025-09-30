#include "system_common.h"
#include "cloudsync.h"
#include "cloud_sync_test_internal.h"
#include "linear_booking_lps.h"

#include "type.h"
#include <fcntl.h>


#define PVR_CONTENT_IDENTIFIER  "PED:PVR://12-398516595"

CU_SuiteInfo * get_ref_lps_api_tests(void);


CU_TestInfo ref_lps_test_suites[] = {
        {"01 - REF BOOKINGS UPDATE - Request Process API -- test linear booking init",Test_01_01_REF_LPS},
        {"02 - REF BOOKINGS UPDATE - Request Process API -- test forming the LPS request",    Test_01_02_REF_LPS},
        {"03 - REF BOOKINGS UPDATE - Request Process API -- test sending the request to LPS", Test_01_03_REF_LPS},
        CU_TEST_INFO_NULL
        };

SYSTEMUTIL_CTX_Context f_ctx;


static int init_ref_lps_test_suite(void)
{
    return 0;
}

static int clean_ref_lps_test_suite(void)
{
    return 0;
}

CU_SuiteInfo * get_ref_lps_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ REF LPS: Basic]",
            init_ref_lps_test_suite, clean_ref_lps_test_suite,
            ref_lps_test_suites};
    return &this_suit_info;
}




/* Test successful init of LPS linear booking module*/
void Test_01_01_REF_LPS(void)
{
    if (!SYSTEM_STATUS_IS_OK(LINEAR_BOOKING_Init()))
    {
        CU_FAIL(
                "LINEAR_BOOKING_Init Failed !!!!");
    }
}


/* Test successful init of LPS linear booking module*/
void Test_01_02_REF_LPS(void)
{
    LINEAR_BOOKING_DB_PROPS_VALUES db_props = {0};
    strcpy_s(db_props.content_identifier, CLOUDSYNC_STRING_LENGTH_128B, PVR_CONTENT_IDENTIFIER);

    db_props.event_start_time = 123456;
    db_props.event_duration = 300;
    db_props.booking_status = 1;
    db_props.booking_type = 1;
    db_props.content_status = 1;
    db_props.rec_reason = 1;

    strcpy_s(db_props.service_key, CLOUDSYNC_STRING_LENGTH_32B, "511");

    db_props.rec_start_time = 123458;
    db_props.rec_duration = 270;
    db_props.signup_hdl = 1;

    if (NULL == LINEAR_BOOKING_LPS_FormRequest(&db_props, CLOUD_SYNC_GetContext(), true, true))
    {
        CU_FAIL(
                "LINEAR_BOOKING_LPS_FormRequest Failed !!!!");
    }
}



/* Test successful init of LPS linear booking module*/
void Test_01_03_REF_LPS(void)
{
    uint8_t path[256] = {'\0'};

    if (!SYSTEM_STATUS_IS_OK( LINEAR_BOOKING_LPS_GetSyncPath(PVR_CONTENT_IDENTIFIER, path, 256)))
    {
        CU_FAIL(
                "LINEAR_BOOKING_LPS_GetSyncPath Failed !!!!");
    }
}

