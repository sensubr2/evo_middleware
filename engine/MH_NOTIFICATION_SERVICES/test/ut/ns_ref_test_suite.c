#include "ns_test_internal.h"
#include "apippm.h"
#include "xtv1_037.h"
#include "streamstate.h"
#include "vwss_api_types.h"
#include "ref_notifications.h"


#include <fcntl.h>

CU_TestInfo get_playout_error_notification_test_suites[] = {
        {"01 - Ref Playout Notification -No Signal and CA ", Test_01_REF_Playout_Error_Notification},
        CU_TEST_INFO_NULL
    };

static int Init_Playout_Notification_Test_Suite()
{
    return 0;
}

static int Clean_Playout_Notification_Test_Suite()
{
    return 0;
}

CU_SuiteInfo * get_ref_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF Playout Error Notification : Basic]", Init_Playout_Notification_Test_Suite, Clean_Playout_Notification_Test_Suite, get_playout_error_notification_test_suites};
    return &this_suit_info;
}


/*Validate No Signaland CA Error  notification*/
void Test_01_REF_Playout_Error_Notification(void)
{
    char resp_buffer[JSON_RESP_BUFFER_SIZE]={0};
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;

    /* Valid notification*/
    if(! SYSTEM_STATUS_IS_OK(ret_status = Ref_Notification_FrameNotificationJSONResp(&resp_buffer)))
    {
        CU_FAIL("Test_01_REF_Playout_Error_Notification UT Failed !!!! Reason: Ref_Notification_FrameNotificationJSONResp failed");
    }
}



