#include "vws_test_internal.h"
#include "apippm.h"
#include "xtv1_037.h"
#include "streamstate.h"


#include <fcntl.h>

CU_TestInfo get_playout_notification_test_suites[] = {
        {"01 - Ref Playout Notification - EOF event", Test_01_REF_Playout_Notification},
        {"02 - Ref Playout Notification - BOF event", Test_02_REF_Playout_Notification},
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

CU_SuiteInfo * get_playout_notification_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF Playout Notification : Basic]", Init_Playout_Notification_Test_Suite, Clean_Playout_Notification_Test_Suite, get_playout_notification_test_suites};
    return &this_suit_info;
}


/*Validate EOF notification*/
void Test_01_REF_Playout_Notification(void)
{
    SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS notification = {0};

    notification.locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
    notification.locator.loc.xtv_prog_id = 1;

    notification.notification = E_XPVR_NOTIFY_REACHED_END;
    notification.speed=0;
    notification.position=500;
    notification.stream_type=STREAM_TYPE_PLAYBACK;

    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_FrameNotificationJSONResp((void *)&notification)))
    {
        CU_FAIL("Test_01_REF_Playout_Notification UT Failed !!!! Reason: VWSS_SP_Ref_Devices_FrameNotificationJSONResp failed");
    }
}

/*Validate BOF notification*/
void Test_02_REF_Playout_Notification(void)
{
    SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS notification = {0};

    notification.locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
    notification.locator.loc.xtv_prog_id = 1;

    notification.notification = E_XPVR_NOTIFY_REACHED_BEGIN;
    notification.speed=0;
    notification.position=0;
    notification.stream_type=STREAM_TYPE_PLAYBACK;

    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_FrameNotificationJSONResp((void *)&notification)))
    {
        CU_FAIL("Test_02_REF_Playout_Notification UT Failed !!!! Reason: VWSS_SP_Ref_Devices_FrameNotificationJSONResp failed");
    }
}


