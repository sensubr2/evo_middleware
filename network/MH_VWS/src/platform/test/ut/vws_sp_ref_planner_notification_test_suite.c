#include "vws_test_internal.h"
#include "apippm.h"

#include <fcntl.h>

CU_TestInfo get_planner_notification_test_suites[] = {
        {"01 - Ref Planner Notification - Add event", Test_01_REF_Planner_Notification},
        {"02 - Ref Planner Notification - Delete event", Test_02_REF_Planner_Notification},
        {"03 - Ref Planner Notification - Start event", Test_03_REF_Planner_Notification},
        {"04 - Ref Planner Notification - Stop event", Test_04_REF_Planner_Notification},
        {"05 - Ref Planner Notification - PDL download", Test_05_REF_Planner_Notification},
        {"06 - Ref Planner Notification - PDL download with Invalid reason", Test_06_REF_Planner_Notification},
#ifdef ENABLE_SYNC_AND_GO
        {"07 - Ref Planner Notification - Transcode Add Event", Test_05_REF_Planner_Notification},
        {"08 - Ref Planner Notification - Transcode Update Event", Test_06_REF_Planner_Notification},
        {"09 - Ref Planner Notification - Transcode Delete Event", Test_07_REF_Planner_Notification},
#endif
        CU_TEST_INFO_NULL
    };

static int Init_Planner_Notification_Test_Suite()
{
    return 0;
}

static int Clean_Planner_Notification_Test_Suite()
{
    return 0;
}

CU_SuiteInfo * get_planner_notification_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF Planner notifications : Basic]", Init_Planner_Notification_Test_Suite, Clean_Planner_Notification_Test_Suite, get_planner_notification_test_suites};
    return &this_suit_info;
}

void Test_01_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://1";
    PPM_API_UPDATE_NOTIFICATION_INFO pyld_event_notification_info = {0};

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_UPDATE;
    payload.payload.update_payload.content_identifier = &content_id;
    pyld_event_notification_info.event_notification_type = PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED;
    pyld_event_notification_info.data.booking_type.type = PPM_API_BOOKING_TYPE_RECORD;
    payload.payload.update_payload.event_notification_info = &pyld_event_notification_info;


    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Add event notification is not taken care");
    }
}

void Test_02_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://1";
    PPM_API_UPDATE_NOTIFICATION_INFO pyld_event_notification_info = {0};

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_UPDATE;
    payload.payload.update_payload.content_identifier = &content_id;
    pyld_event_notification_info.event_notification_type = PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED;
    pyld_event_notification_info.data.booking_type.type = PPM_API_BOOKING_TYPE_RECORD;
    payload.payload.update_payload.event_notification_info = &pyld_event_notification_info;


    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Delete event notification is not taken care");
    }
}

void Test_03_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://1";

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_RECORD;
    payload.payload.rec_payload.content_identifier = &content_id;
    payload.payload.rec_payload.rec_notification_type = PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED;

    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Start event notification is not taken care");
    }
}

void Test_04_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://1";

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_RECORD;
    payload.payload.rec_payload.content_identifier = &content_id;
    payload.payload.rec_payload.rec_notification_type = PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED;

    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Stop event notification is not taken care");
    }
}

void Test_05_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://1";

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_SESSION_STATUS;
    payload.payload.session_payload.content_identifier = &content_id;
    payload.payload.session_payload.session_type = PPM_API_SESSION_TYPE_DOWNLOAD;
    payload.payload.session_payload.reason = PPM_API_SESSION_STATUS_STARTED;

    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: PDL download event is not taken care");
    }
}

void Test_06_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://1";

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_SESSION_STATUS;
    payload.payload.session_payload.content_identifier = &content_id;
    payload.payload.session_payload.session_type = PPM_API_SESSION_TYPE_DOWNLOAD;
    payload.payload.session_payload.reason = PPM_API_SESSION_STATUS_REDIRECT_ATTEMPT;

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: PDL download with Invalid reason is not taken care");
    }
}
#ifdef ENABLE_SYNC_AND_GO
void Test_07_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://1";
    PPM_API_UPDATE_NOTIFICATION_INFO pyld_event_notification_info = {0};

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_UPDATE;
    payload.payload.update_payload.content_identifier = &content_id;
    pyld_event_notification_info.event_notification_type = PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED;
    pyld_event_notification_info.data.property_changed = PPM_API_PROPERTY_CHANGED_TRANSCODE_BOOKING_STATUS;
    pyld_event_notification_info.extra_data[0] = 0xC0000003;
    payload.payload.update_payload.event_notification_info = &pyld_event_notification_info;

    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Valid transcode Notification not handled !!!");
    }
}

void Test_08_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://1";
    PPM_API_UPDATE_NOTIFICATION_INFO pyld_event_notification_info = {0};

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_UPDATE;
    payload.payload.update_payload.content_identifier = &content_id;
    pyld_event_notification_info.event_notification_type = PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED;
    pyld_event_notification_info.data.property_changed = PPM_API_PROPERTY_CHANGED_TRANSCODE_BOOKING_STATUS;
    pyld_event_notification_info.extra_data[0] = 0xC0000003;
    payload.payload.update_payload.event_notification_info = &pyld_event_notification_info;

    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Valid transcode Notification not handled !!!");
    }
}

void Test_09_REF_Planner_Notification(void)
{
    PPM_API_NOTIFICATION_PAYLOAD  payload = {0};
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "PEL:PVR://3221225475";
    PPM_API_UPDATE_NOTIFICATION_INFO pyld_event_notification_info = {0};

    /* Invalid notification */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Input param validation is not taken care");
    }
    payload.type = PPM_API_NOTIFICATION_TYPE_UPDATE;
    payload.payload.update_payload.content_identifier = &content_id;
    pyld_event_notification_info.event_notification_type = PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED;
    payload.payload.update_payload.event_notification_info = &pyld_event_notification_info;

    /* Valid notification */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(&payload)))
    {
        CU_FAIL("VWSS_SP_Ref_NotifyPlannerUpdate UT Failed !!!! Reason: Valid transcode Notification not handled !!!");
    }
}
#endif

