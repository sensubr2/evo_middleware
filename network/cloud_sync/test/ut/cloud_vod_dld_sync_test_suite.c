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
#include "vod_dld_sync.h"

CU_TestInfo cloud_vod_dld_sync_test_suites[] = {
           {"01 - CLOUD VOD DLD SYNC - Sync deleted enteries with cloud ", Test_01_Cloud_Vod_Dld_Sync_Deleted_Enteries},
            CU_TEST_INFO_NULL
        };

static int init_cloud_vod_dld_sync_test_suite()
{
    return 0;
}

static int clean_cloud_vod_dld_sync_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_cloud_vod_dld_sync_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ CLOUD VOD DLD SYNC TESTS]",
            init_cloud_vod_dld_sync_test_suite, clean_cloud_vod_dld_sync_test_suite,
            cloud_vod_dld_sync_test_suites};
    return &this_suit_info;
}


/* Test case to sync deleted enteries */
void Test_01_Cloud_Vod_Dld_Sync_Deleted_Enteries(void)
{
    if (SYSTEM_STATUS_OK != VOD_DLD_SYNC_Init())
    {
        CU_FAIL("VOD_DLD_SYNC_Init failed...!!!!");
    }

    VWS_NWM_NotifyConnectionStatus(VWS_NWM_CONN_STATUS_DISCONNECTED);

    sleep(1);

    CLOUD_SYNC_PvrModeChanged(DVR_SYSTEM_MODE_LIVE);

    sleep(1);

    /* set the number of enteries to 5 */
    DBP_SetContentCountEx(5);

    /* notify connected status */
    VWS_NWM_NotifyConnectionStatus(VWS_NWM_CONN_STATUS_CONNECTED);

    sleep(1);

    /* notyify pvr mode change */
    CLOUD_SYNC_PvrModeChanged(DVR_SYSTEM_MODE_PVR);

    sleep(1);

    /* check if sync session created */
    if (FALSE == VOD_DLD_SYNC_IsSessionActive(VOD_DLD_SYNC_SESS_TYPE_SYNC_DELETE_TABLE_ENTERIES_TO_CLOUD))
    {
        CU_FAIL("No cloud sync session available....!!");
    }
    else
    {
        printf("\n Valid Cloud Sync Session Found ...!! \n");
    }

    if (SYSTEM_STATUS_OK != HTTP_API_MOCK_RequestHeaderCallback())
    {
        CU_FAIL("HTTP_API_MOCK_RequestHeaderCallback failed...!!");
    }

    if (SYSTEM_STATUS_OK != HTTP_API_MOCK_RequestWriteCallback())
    {
        CU_FAIL("HTTP_API_MOCK_RequestWriteCallback failed...!!");
    }

    if (SYSTEM_STATUS_OK != HTTP_API_MOCK_RequestDldCompCallback())
    {
        CU_FAIL("HTTP_API_MOCK_RequestWriteCallback failed...!!");
    }

    sleep(1);

    if (5 != DBP_GetDeletedCount())
    {
        CU_FAIL("DBP_GetDeletedCount... number of deleted enteries are not as expected...!!");
    }

    if (TRUE == VOD_DLD_SYNC_IsSessionActive(VOD_DLD_SYNC_SESS_TYPE_SYNC_DELETE_TABLE_ENTERIES_TO_CLOUD))
    {
        CU_FAIL("sync not destoryed completely....!!");
    }
    else
    {
        printf("\n Download Sync Test Case Passed ...!! \n");
    }
}

