#include "vws_test_internal.h"
#include "vwss_sp_ref_volume_notification.h"

CU_TestInfo get_volume_notification_test_suites[] = {
        {"01 - Ref Volume Notification - volume change", Test_01_REF_Volume_Notification},
        {"02 - Ref Volume Notification - mute state change", Test_02_REF_Volume_Notification},
        CU_TEST_INFO_NULL
    };

static int Init_Volume_Notification_Test_Suite()
{
    return 0;
}

static int Clean_Volume_Notification_Test_Suite()
{
    return 0;
}

CU_SuiteInfo * get_volume_notification_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF Volume notifications : Basic]", Init_Volume_Notification_Test_Suite, Clean_Volume_Notification_Test_Suite, get_volume_notification_test_suites};
    return &this_suit_info;
}

/*validate volume change notification*/
void Test_01_REF_Volume_Notification(void)
{
    BYTE left_level = 20;
    BYTE right_level = 20;
    BOOLEAN mute_state = FALSE;
    SP_REF_VOLUME_NOTIFICATION_TYPE notification_type = SP_REF_NOTIFICATION_TYPE_INVALID;

    /*validate invalid notification type*/
    if (OK == VWSS_SP_Ref_NotifyVolumeState(left_level, right_level, mute_state,notification_type))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyVolumeState UT Failed !!!! Reason: Input param validation is not taken care");
    }

    APISetVolume(left_level,right_level);
    notification_type = SP_REF_NOTIFICATION_TYPE_VOLUME_CHANGE;

    /*proper notification*/
    if (OK != VWSS_SP_Ref_NotifyVolumeState(left_level, right_level, mute_state, notification_type))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyVolumeState UT Failed !!!! Reason: valid notification is not taken care");
    }
}

/*validate mute state change notification*/
void Test_02_REF_Volume_Notification(void)
{
    BYTE left_level = 0;
    BYTE right_level = 0;
    BOOLEAN mute_state = TRUE;
    SP_REF_VOLUME_NOTIFICATION_TYPE notification_type = SP_REF_NOTIFICATION_TYPE_INVALID;

    /*validate invalid notification type*/
    if (OK == VWSS_SP_Ref_NotifyVolumeState(left_level, right_level, mute_state, notification_type))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyVolumeState UT Failed !!!! Reason: Input param validation is not taken care");
    }

    APISetMuteStatus(mute_state);

    notification_type = SP_REF_NOTIFICATION_TYPE_MUTE_STATE_CHANGE;

    /*proper notification*/
    if (OK != VWSS_SP_Ref_NotifyVolumeState(left_level, right_level, mute_state, notification_type))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyVolumeState UT Failed !!!! Reason: valid notification is not taken care");
    }
}


