#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/stat.h>

#include "pvr_vod_poster_dld_test_internal.h"

/* cmcf includes */
#include "diag_log.h"

#include "pvr_vod_poster_dld.h"

#include "nwm.h"

#include "dp_db_planner.h"

#include "http_api_async.h"

static const char *poster_url = "http://cdn.com/poster.png";
static bool is_vod_dld_event = false;

CU_TestInfo pvr_vod_poster_dld_test_suites[] = {
    {"01 - Vod poster dld in disconnected but pvr mode", Test_01_SendVodPosterDldReqInDisconnectedAndPVRMode},
    {"02 - Vod poster dld in connected but live mode", Test_02_SendVodPosterDldReqInConnectedAndLIVEMode},
    {"03 - Vod poster dld in disconnected and live mode", Test_03_SendVodPosterDldReqInDisconnectedAndLIVEMode},
    {"04 - Vod poster dld in connected and pvr mode", Test_04_SendVodPosterDldReqInConnectedAndPVRMode},
    {"05 - Pending Vod poster dld in connected and pvr mode", Test_05_SendPendingVodPosterDldReqInConnectedAndPVRMode},
    {"06 - Multiple Pending Vod poster dld in connected and pvr mode", Test_06_SendMultiplePendingVodPosterDldReqInConnectedAndPVRMode},
    {"07 - Vod poster dld error", Test_07_VodPosterDldErrorAndResetMediaUrlInDB},
    {"08 - Switching to TLC mode during BG Vod poster download", Test_08_SwitchToTLCModeDuringPosterDownloadInBG},
    {"09 - Switching to LIVE mode during BG Vod poster download", Test_09_SwitchToLIVEModeDuringPosterDownloadInBG},
    {"10 - Multiple Vod poster download requests", Test_10_MultipleVodPosterDownloadRequests},
    {"11 - Switching to TLC mode during multiple Vod poster download", Test_11_SwitchToTLCModeDuringMultiplePosterDownload},
    {"12 - Switching to LIVE mode during multiple Vod poster download", Test_12_SwitchToLIVEModeDuringMultiplePosterDownload},
    {"13 - First download failed during multiple pending vod poster download", Test_13_FirstDownloadFailedDuringMultiplePendingDownloadRequests},
    CU_TEST_INFO_NULL
};


static int init_pvr_vod_poster_dld_test_suite()
{
    return 0;
}

static int clean_pvr_vod_poster_dld_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_pvr_vod_poster_dld_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[VOD POSTER DLD TESTS]",
            init_pvr_vod_poster_dld_test_suite, clean_pvr_vod_poster_dld_test_suite,
            pvr_vod_poster_dld_test_suites};
    return &this_suit_info;
}

/* Test case to check poster download request is not sent in disconnected mode */
void Test_01_SendVodPosterDldReqInDisconnectedAndPVRMode(void)
{
    uint32_t prog_id = 0xFF;
    bool is_download_event = false;
    bool is_request_sent = true;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;

    printf("\n\n======= Test_01_SendVodPosterDldReqInDisconnectedAndPVRMode ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set disconnected status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set event data
    DBP_SetContent(1, &poster_url, &prog_id, true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id, sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, false);
}

/* Test case to check poster download request is not sent in disconnected mode */
void Test_02_SendVodPosterDldReqInConnectedAndLIVEMode(void)
{
    uint32_t prog_id = 0xFF;
    bool is_download_event = false;
    bool is_request_sent = true;
    uint32_t new_mode = DVR_SYSTEM_MODE_LIVE;

    printf("\n\n======= Test_02_SendVodPosterDldReqInConnectedAndLIVEMode ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    // set event data
    DBP_SetContent(1, &poster_url, &prog_id, true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id, sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, false);
}

/* Test case to check poster download request is not sent in disconnected mode */
void Test_03_SendVodPosterDldReqInDisconnectedAndLIVEMode(void)
{
    uint32_t prog_id = 0xFF;
    bool is_download_event = false;
    bool is_request_sent = true;
    uint32_t new_mode = DVR_SYSTEM_MODE_LIVE;

    printf("\n\n======= Test_03_SendVodPosterDldReqInDisconnectedAndLIVEMode ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set disconnected status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set event data
    DBP_SetContent(1, &poster_url, &prog_id, true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id, sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, false);
}

/* Test case to check poster is downloaded in connected and pvr mode */
void Test_04_SendVodPosterDldReqInConnectedAndPVRMode(void)
{
    uint32_t prog_id = 0xFF;
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    uint32_t new_mode = DVR_SYSTEM_MODE_LIVE;
    struct stat file_stat;

    printf("\n\n======= Test_04_SendVodPosterDldReqInConnectedAndPVRMode ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set event data
    DBP_SetContent(0, &poster_url, &prog_id, true);

    // set live mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    // set pvr mdoe
    new_mode = DVR_SYSTEM_MODE_PVR;
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set event data
    DBP_SetContent(1, &poster_url, &prog_id, true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id, sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, true);

    /* send poster data */
    HTTPCLIENT_API_SendData(HTTPCLIENT_API_GetUserData());

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/255_poster.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());
}

/* Test case to check pending poster is downloaded on switching to connected and pvr mode */
void Test_05_SendPendingVodPosterDldReqInConnectedAndPVRMode(void)
{
    uint32_t prog_id = 0x10;
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    struct stat file_stat;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;

    printf("\n\n======= Test_05_SendPendingVodPosterDldReqInConnectedAndPVRMode ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // Set pending events
    DBP_SetContent(1, &poster_url, &prog_id, true);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    /* send poster data */
    HTTPCLIENT_API_SendData(HTTPCLIENT_API_GetUserData());

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/16_poster.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());
}

/* Test case to check multiple pending poster are downloaded on switching to connected and pvr mode */
void Test_06_SendMultiplePendingVodPosterDldReqInConnectedAndPVRMode(void)
{
    uint32_t prog_id[] = {0x10, 0x11};
    static char *url[] = {"http://cdn.com/poster_16.png", "http://cdn.com/poster_17.png"};
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    struct stat file_stat;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;

    printf("\n\n======= Test_06_SendMultiplePendingVodPosterDldReqInConnectedAndPVRMode ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // Set pending events
    DBP_SetContent(5, &url, &prog_id, true);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    /* send poster data */
    HTTPCLIENT_API_SendData(HTTPCLIENT_API_GetUserData());

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/16_poster_16.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());

        /* send poster data */
    HTTPCLIENT_API_SendData(HTTPCLIENT_API_GetUserData());

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/17_poster_17.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());
}

void Test_07_VodPosterDldErrorAndResetMediaUrlInDB(void)
{
    uint32_t prog_id = 0x12;
    static char *url = "http://cdn.com/poster_18.png";
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    struct stat file_stat;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;
    const char *url_to_compare = NULL;
    int compare_status = -1;

    printf("\n\n======= Test_07_VodPosterDldErrorAndResetMediaUrlInDB ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set event data
    DBP_SetContent(0, &poster_url, &prog_id, true);

    // set live mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    // set pvr mdoe
    new_mode = DVR_SYSTEM_MODE_PVR;
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set event data
    DBP_SetContent(1, &poster_url, &prog_id, true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id, sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, true);

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/18_poster.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_ERROR);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());

    /* Reset download complete status */
    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED);

    url_to_compare = DBP_GetUpdateContent();

    /* As we are reseting the media URL to empty string in case of download error.
        comparing the updated URL with empty string to conform if database has been updated correctly. */

    compare_status = strcmp("", url_to_compare);

    CU_ASSERT_EQUAL(compare_status, 0);
 }


/* Test case to check the switching to TLC mode during poster download in BG */
void Test_08_SwitchToTLCModeDuringPosterDownloadInBG(void)
{
    uint32_t prog_id[] = {0x10, 0x11};
    static char *url[] = {"http://cdn.com/poster_16.png", "http://cdn.com/poster_17.png"};
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    struct stat file_stat;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;

    printf("\n\n======= Test_08_SwitchToTLCModeDuringPosterDownloadInBG ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // Set pending events
    DBP_SetContent(2, &url, &prog_id, true);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/16_poster_16.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    // set disconnected status. This would switch to TLC mode and cancel the ongoing requests.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED);
}

/* Test case to check the switching to LIVE mode during poster download in BG */
void Test_09_SwitchToLIVEModeDuringPosterDownloadInBG(void)
{
    uint32_t prog_id[] = {0x10, 0x11};
    static char *url[] = {"http://cdn.com/poster_16.png", "http://cdn.com/poster_17.png"};
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    struct stat file_stat;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;

    printf("\n\n======= Test_09_SwitchToLIVEModeDuringPosterDownloadInBG ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // Set pending events
    DBP_SetContent(2, &url, &prog_id, true);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/16_poster_16.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    // set LIVE mdoe
    new_mode = DVR_SYSTEM_MODE_LIVE;
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED);
}


void Test_10_MultipleVodPosterDownloadRequests(void)
{

    uint32_t prog_id = 0x10;
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    uint32_t new_mode = DVR_SYSTEM_MODE_LIVE;
    struct stat file_stat;
    static char *url[] = {"http://cdn.com/poster_16.png", "http://cdn.com/poster_18.png"};
    void *http_user_data_1;
    void *http_user_data_2;

    printf("\n\n======= Test_10_MultipleVodPosterDownloadRequests ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set event data
    DBP_SetContent(0, &poster_url, &prog_id, true);

    // set live mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    // set pvr mdoe
    new_mode = DVR_SYSTEM_MODE_PVR;
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set event data
    DBP_SetContent(1, &url[0], &prog_id, true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id, sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, true);

    http_user_data_1 = HTTPCLIENT_API_GetUserData();

    // set event data
    prog_id = 0x12;
    DBP_SetContent(1, &url[1], &prog_id, true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id, sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, true);

    http_user_data_2 = HTTPCLIENT_API_GetUserData();

    /* send poster data */
    HTTPCLIENT_API_SendData(http_user_data_1);

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/16_poster_16.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    /* send poster data */
    HTTPCLIENT_API_SendData(http_user_data_2);

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/18_poster_18.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(http_user_data_1);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(http_user_data_2);
}

/* Test case to check the switching during multiple poster download
    (I.e. one in BG and one in FG) */
void Test_11_SwitchToTLCModeDuringMultiplePosterDownload(void)
{
    uint32_t prog_id[] = {0x10, 0x12};
    static char *url[] = {"http://cdn.com/poster_16.png", "http://cdn.com/poster_18.png"};
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    struct stat file_stat;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;
    void *http_user_data_1;
    void *http_user_data_2;

    printf("\n\n======= Test_11_SwitchToTLCModeDuringMultiplePosterDownload ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // Set pending events
    DBP_SetContent(2, &url, &prog_id, true);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/16_poster_16.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    http_user_data_1 = HTTPCLIENT_API_GetUserData();

    /* Second FG download request */
    DBP_SetContent(1, &url[1], &prog_id[1], true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id[1], sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, true);

    http_user_data_2 = HTTPCLIENT_API_GetUserData();

    // set disconnected status. This would switch to TLC mode and cancel the ongoing requests.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(http_user_data_1);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(http_user_data_2);

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED);
}


/* Test case to check the switching during multiple poster download
    (I.e. one in BG and one in FG) */
void Test_12_SwitchToLIVEModeDuringMultiplePosterDownload(void)
{
    uint32_t prog_id[] = {0x10, 0x12};
    static char *url[] = {"http://cdn.com/poster_16.png", "http://cdn.com/poster_18.png"};
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    struct stat file_stat;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;
    void *http_user_data_1;
    void *http_user_data_2;

    printf("\n\n======= Test_12_SwitchToLIVEModeDuringMultiplePosterDownload ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // Set pending events
    DBP_SetContent(2, &url, &prog_id, true);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/16_poster_16.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    http_user_data_1 = HTTPCLIENT_API_GetUserData();

    /* Second FG download request */
    DBP_SetContent(1, &url[1], &prog_id[1], true);

    is_download_event = PVR_VOD_CheckAndRequestPosterDownload((uint8_t*)&prog_id[1], sizeof(prog_id), &is_request_sent);

    CU_ASSERT_EQUAL(is_download_event, true);

    CU_ASSERT_EQUAL(is_request_sent, true);

    http_user_data_2 = HTTPCLIENT_API_GetUserData();

    // set LIVE mode. This would switch to TLC mode and cancel the ongoing requests.
    new_mode = DVR_SYSTEM_MODE_LIVE;
    PVR_VOD_HandlePVRModeChangeNotification(&new_mode, sizeof(new_mode));

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(http_user_data_1);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(http_user_data_2);

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED);
}


/* Test case to check multiple pending poster are downloaded on switching to connected and pvr mode 
     but the first download returned error and second one succeeded.
*/
void Test_13_FirstDownloadFailedDuringMultiplePendingDownloadRequests(void)
{
    uint32_t prog_id[] = {0x10, 0x11};
    static char *url[] = {"http://cdn.com/poster_16.png", "http://cdn.com/poster_17.png"};
    bool is_download_event = false;
    bool is_request_sent = false;
    int download_status = 0;
    struct stat file_stat;
    uint32_t new_mode = DVR_SYSTEM_MODE_PVR;

    printf("\n\n======= Test_13_FirstDownloadFailedDuringMultiplePendingDownloadRequests ========\n\n");

    PVR_VOD_PosterDownloadInit();

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_DISCONNECTED);

    // Set pending events
    DBP_SetContent(2, &url, &prog_id, true);

    // set pvr mdoe
    PVR_VOD_HandlePVRModeChangeNotification((uint8_t*)&new_mode, sizeof(new_mode));

    // set connected status. This would trigger pending download request.
    VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS_CONNECTED);

    /* send poster data */
    HTTPCLIENT_API_SendData(HTTPCLIENT_API_GetUserData());

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/16_poster_16.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_ERROR);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());

    /* send poster data */
    HTTPCLIENT_API_SendData(HTTPCLIENT_API_GetUserData());

    //check poster file exists.
    download_status = stat("/tmp/vod_poster/17_poster_17.png" , &file_stat);

    CU_ASSERT_EQUAL(download_status, 0);

    HTTPCLIENT_API_SetDownloadCompleteStatus(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED);

    /* Noify download complete */
    HTTPCLIENT_API_NotifyDownloadComplete(HTTPCLIENT_API_GetUserData());
}
