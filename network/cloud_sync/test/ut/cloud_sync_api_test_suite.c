#include <stdint.h>
#include "diag_log.h"
#include "apippm.h"
#include "threadpool_api.h"
#include "systemutil_ctx.h"
#include "safe_lib.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "nwm.h"
#include "dp_db_planner.h"
#include "cloud_sync.h"
#include "cloud_sync_test_internal.h"
#include "type.h"
#include <fcntl.h>

extern void VWS_NWM_NotifyConnectionStatus(VWS_NWM_CONN_STATUS conn_status);
static bool is_connected_notif_received = FALSE;
static bool is_pvr_mode_change_notif_received = FALSE;

CU_TestInfo cloud_sync_test_suites[] = {
           {"01 - CLOUD SYNC RESGISTER NOTIF HANDLER - register conn and pvr mode change handler", Test_02_Cloud_Sync_Register_Notif_Handler},
           {"02 - CLOUD SYNC CREATE SESSION - create_cloud_sync_sessions", Test_01_Cloud_Sync_Create_Session},
           {"03 - CLOUD SYNC VALIDATE CONN STATUS NOTIF - validate conn status notif", Test_03_Cloud_Sync_Validate_Conn_Status_Notif_Handler},
           {"04 - CLOUD SYNC VALIDATE PVR MODE CHANGE NOTIF - validate pvr mode change notif", Test_04_Cloud_Sync_Validate_Pvr_Mode_Change_Notif_Handler},
           {"05 - CLOUD SYNC VALIDATE SEND REQUEST - validate send request", Test_05_Cloud_Sync_Validate_SendRequest},
           CU_TEST_INFO_NULL
        };

static void HandleConnStatusPvrModeChangeNotif(void *notif);

static int init_cloud_sync_test_suite()
{
    return 0;
}

static int clean_cloud_sync_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_cloud_sync_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ CLOUD SYNC API TESTS]",
            init_cloud_sync_test_suite, clean_cloud_sync_test_suite,
            cloud_sync_test_suites};
    return &this_suit_info;
}

/* Test case to create max cloud sync sessions */
void Test_01_Cloud_Sync_Create_Session(void)
{
    CLOUD_SYNC_SESSION *cloud_sync_session[MAX_CLOUD_SYNC_SESSIONS + 1] = {NULL};
    uint8_t indx = 0;

    for (; indx < MAX_CLOUD_SYNC_SESSIONS; indx++)
    {
        CLOUD_SYNC_CreateSession(&cloud_sync_session[indx]);

        if (cloud_sync_session[indx] == NULL)
        {
            CU_FAIL("Cloud Session Creation Failed...!!!!");
        }
    }

    /* try to create session greater than max limit, this should fail. */
    CLOUD_SYNC_CreateSession(&cloud_sync_session[MAX_CLOUD_SYNC_SESSIONS]);
    if (cloud_sync_session[MAX_CLOUD_SYNC_SESSIONS] != NULL)
    {
        CU_FAIL("Cloud Session Creation Passed After Creating Max Sessions...!!!!");
    }

    for (indx = 0; indx < MAX_CLOUD_SYNC_SESSIONS; indx++)
    {
        if (SYSTEM_STATUS_OK != CLOUD_SYNC_FreeSession(cloud_sync_session[indx]))
        {
            CU_FAIL("Cloud Session Free Failed...!!!!");
        }
    }

    /* try to create session greater after freeing all the session to make sure there is no session leak during free. */
    CLOUD_SYNC_CreateSession(&cloud_sync_session[0]);
    if (cloud_sync_session[0] == NULL)
    {
        CU_FAIL("Cloud Session Creation Failed After Freeing All the  Sessions...!!!!");
    }

    if (SYSTEM_STATUS_OK != CLOUD_SYNC_FreeSession(cloud_sync_session[0]))
    {
        CU_FAIL("Cloud Session Free Failed...!!!!");
    }
}

/* Test case to register max notification handler */
void Test_02_Cloud_Sync_Register_Notif_Handler(void)
{
    uint8_t idx = 0;
    CLOUD_SYNC_CONN_STATUS_CB notif;

    notif.notif_cb = HandleConnStatusPvrModeChangeNotif;
    notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_CONN_STATUS | CLOUD_SYNC_NOTIF_TYPE_DVR_MODE;

    /* registeration for notification handler should not failed */
    for (; idx < CLOUD_SYNC_NOTIF_CLIENT_MAX; idx++)
    {
        if (SYSTEM_STATUS_OK != CLOUD_SYNC_RegisterNotifCallback(CLOUD_SYNC_NOTIF_CLIENT_VOD_DLD, &notif))
        {
            CU_FAIL("Cloud sync notification handler registeration failed...!!!!");
        }
    }
}

/* Test case to validate connection status notification */
void Test_03_Cloud_Sync_Validate_Conn_Status_Notif_Handler(void)
{
    /* As callbacks are already registered, no need to register callbacks, notify connected notification */
    VWS_NWM_NotifyConnectionStatus(VWS_NWM_CONN_STATUS_CONNECTED);

    if (!is_connected_notif_received)
    {
        CU_FAIL("Connected status not received....!!");
    }
}

/* Test case to validate connection status notification */
void Test_04_Cloud_Sync_Validate_Pvr_Mode_Change_Notif_Handler(void)
{
    /* As callbacks are already registered, no need to register callbacks, notify connected notification */
    CLOUD_SYNC_PvrModeChanged(DVR_SYSTEM_MODE_PVR);

    if (!is_pvr_mode_change_notif_received)
    {
        CU_FAIL("Pvr mode change notification not received....!!");
    }
}

/* Test case to vaidate cloud sync send request */
void Test_05_Cloud_Sync_Validate_SendRequest(void)
{
    CLOUD_SYNC_SESSION *sync_session = NULL;
    /* notify disconnected notification */
    VWS_NWM_NotifyConnectionStatus(VWS_NWM_CONN_STATUS_DISCONNECTED);

    CLOUD_SYNC_CreateSession(&sync_session);

    if (sync_session == NULL)
    {
        CU_FAIL("Session creation failed...!!");
    }

    if (SYSTEM_STATUS_OK == CLOUD_SYNC_SendRequest(sync_session))
    {
        CU_FAIL("Send request passed in disconncted mode...!! ");
    }

    /* notify connected notification */
    VWS_NWM_NotifyConnectionStatus(VWS_NWM_CONN_STATUS_CONNECTED);

    /* notify live mode */
    CLOUD_SYNC_PvrModeChanged(DVR_SYSTEM_MODE_LIVE);

    if (SYSTEM_STATUS_OK == CLOUD_SYNC_SendRequest(sync_session))
    {
        CU_FAIL("Send request passed in connected state but live mode ...!! ");
    }

    /* notify pvr mode */
    CLOUD_SYNC_PvrModeChanged(DVR_SYSTEM_MODE_PVR);

    if (SYSTEM_STATUS_OK != CLOUD_SYNC_SendRequest(sync_session))
    {
        CU_FAIL("Send request failed in connected state and live mode ...!! ");
    }

    if (SYSTEM_STATUS_OK != CLOUD_SYNC_FreeSession(sync_session))
    {
        CU_FAIL("Freeing of cloud session failed ...!! ");
    }
}

static void HandleConnStatusPvrModeChangeNotif(void *notif_payload)
{
    CLOUD_SYNC_CONN_PVR_MODE_CHANGE_NOTIF * notif = (CLOUD_SYNC_CONN_PVR_MODE_CHANGE_NOTIF *)notif_payload;
    if (notif->notif_type == CLOUD_SYNC_NOTIF_TYPE_CONN_STATUS)
    {
        is_connected_notif_received = TRUE;
    }
    else if (notif->notif_type == CLOUD_SYNC_NOTIF_TYPE_DVR_MODE)
    {
        is_pvr_mode_change_notif_received = TRUE;
    }
}
