#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* API includes */
#include "apippm.h"
#include "apircm.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_rcm.h"

#include "rcm_session.h"
#include "rcm_log.h"

#include "Basic.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

typedef struct {
    unsigned char c_ident[EPGE_MAX_LOCATOR_URI_LENGTH];
} C_IDENT;

static PPM_API_CLIENT_HANDLE g_client_handle = PPM_API_INVALID_HANDLE;
static RCM_API_CONFLICT_HANDLE g_conflict_handle = RCM_API_INVALID_HANDLE;
static RCM_API_CONFLICT_INFO g_conflict_info = { 0 };

/*---------------------------------------------------------------------------*/
static RCM_API_STATUS null_conflict_listener (
                RCM_API_CONFLICT_HANDLE    conflict_handle,
                RCM_API_CONFLICT_INFO     *conflict_info)
{
    return RCM_API_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
/* suit init */
static int init_rcm_reminder_test_suit(void)
{
    int retVal = 0;
    PPM_Init();
    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("RCM_TEST_SUIT", &g_client_handle))
    {
        retVal = 1;
    }

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_rcm_reminder_test_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(g_client_handle))
        retVal = 1;

    return retVal;
}

/*---------------------------------------------------------------------------*/
static void test_new_reminder_conflict_False(void)
{
    BOOLEAN conflict_exists = FALSE;
    RCM_LOCAL_BOOKING_INFO rcm_booking_info = { 0 };

    rcm_booking_info.xtv_booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    rcm_booking_info.booked_xtv_prog_id = 99;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_LOCAL_CheckAndRaiseBookingConflict(&rcm_booking_info, &conflict_exists));
    CU_ASSERT_EQUAL(FALSE, conflict_exists);
}

/*---------------------------------------------------------------------------*/
static BOOLEAN b_start_time_reminder_conflict_listener_notified = false;
static RCM_API_STATUS start_time_reminder_conflict_listener (
                RCM_API_CONFLICT_HANDLE    conflict_handle,
                RCM_API_CONFLICT_INFO     *conflict_info)
{
    b_start_time_reminder_conflict_listener_notified = TRUE;

    memcpy(&g_conflict_info, conflict_info, sizeof(RCM_API_CONFLICT_INFO));
    g_conflict_handle = conflict_handle;

    return RCM_API_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static void test_reminder_starttime_conflict_discard_initiator(void)
{
    BOOLEAN conflict_exists = FALSE;
    RCM_LOCAL_BOOKING_INFO rcm_booking_info = { 0 };
    uint32_t no_of_items = 0;
    RCM_API_CONFLICTED_LIST_ITEM conf_items[10] = { 0 };

    C_IDENT content_identifier[10] = { 0 };
    int l_indx = 0;

    for (l_indx = 0; l_indx < 10; l_indx++)
    {
        conf_items[l_indx].content_identifier =
            &(content_identifier[l_indx].c_ident);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_RegisterConflictListener(g_client_handle, 1235,
                                                     start_time_reminder_conflict_listener));

    rcm_booking_info.xtv_booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    rcm_booking_info.booked_xtv_prog_id = 100;

    memset(&g_conflict_info, 0x00, sizeof(RCM_API_CONFLICT_INFO));
    b_start_time_reminder_conflict_listener_notified = FALSE;
    g_conflict_handle = RCM_API_INVALID_HANDLE;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_LOCAL_CheckAndRaiseBookingConflict(&rcm_booking_info,
                                                   &conflict_exists));
    CU_ASSERT_EQUAL(TRUE, conflict_exists);

    /* Wait for processing time */
    OSTimeDly(10);

    /* make sure conflict callback is received */
    CU_ASSERT_EQUAL(TRUE, b_start_time_reminder_conflict_listener_notified);
    if (TRUE == b_start_time_reminder_conflict_listener_notified)
    {
        CU_ASSERT_EQUAL(RCM_API_CONFLICT_NOTIFICATION_TYPE_OPENED,
                        g_conflict_info.conf_notification_type);
        CU_ASSERT_EQUAL(1235, g_conflict_info.user_tag);
        CU_ASSERT_EQUAL(RCM_API_CONFLICT_TYPE_REMIDERS_STARTTIME,
                        g_conflict_info.conflict_type);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetNumberOfConflictedItems(g_client_handle,
                                                       g_conflict_handle,
                                                       &no_of_items));

    CU_ASSERT_EQUAL(4U, no_of_items);

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetConflictedItems(g_client_handle,
                                               g_conflict_handle, 0,
                                               &no_of_items,
                                               conf_items));

    CU_ASSERT_STRING_EQUAL(conf_items[0].content_identifier, "PEL:PVR://100");
    CU_ASSERT_STRING_EQUAL(conf_items[1].content_identifier, "PEL:PVR://255");
    CU_ASSERT_STRING_EQUAL(conf_items[2].content_identifier, "PEL:PVR://254");
    CU_ASSERT_STRING_EQUAL(conf_items[3].content_identifier, "PEL:PVR://253");

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_INITIATING,
                    conf_items[0].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_START_TIME,
                    conf_items[1].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_START_TIME,
                    conf_items[2].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_START_TIME,
                    conf_items[3].item_type);

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_CommitConflictResolution(g_client_handle, g_conflict_handle,
                                                     RCM_API_CONFLICT_RESOLUTION_CANCEL));

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_DestroyConflict(g_client_handle, g_conflict_handle));
}

/*---------------------------------------------------------------------------*/
static RCM_API_TEST_CONFLICT_STATUS g_test_status;
static RCM_API_STATUS test_reminder_starttime_conflict_status(
                            RCM_API_CONFLICT_HANDLE conflict_handle,
                            RCM_API_TEST_CONFLICT_STATUS conflict_status)
{
    CU_ASSERT_EQUAL(g_conflict_handle, conflict_handle);
    g_test_status = conflict_status;
}

static void test_reminder_starttime_conflict_cancel_conflicting_item(void)
{
    BOOLEAN conflict_exists = FALSE;
    RCM_LOCAL_BOOKING_INFO rcm_booking_info = { 0 };
    uint32_t no_of_items = 0;
    RCM_API_CONFLICTED_LIST_ITEM conf_items[10] = { 0 };
    unsigned char *array_c_identifiers[10] = { NULL };

    C_IDENT content_identifier[10] = { 0 };
    int l_indx = 0;

    for (l_indx = 0; l_indx < 10; l_indx++)
    {
        conf_items[l_indx].content_identifier =
            &(content_identifier[l_indx].c_ident);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_RegisterConflictListener(g_client_handle, 2345,
                                                     start_time_reminder_conflict_listener));

    rcm_booking_info.xtv_booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    rcm_booking_info.booked_xtv_prog_id = 100;

    memset(&g_conflict_info, 0x00, sizeof(RCM_API_CONFLICT_INFO));
    b_start_time_reminder_conflict_listener_notified = FALSE;
    g_conflict_handle = RCM_API_INVALID_HANDLE;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_LOCAL_CheckAndRaiseBookingConflict(&rcm_booking_info, &conflict_exists));
    CU_ASSERT_EQUAL(TRUE, conflict_exists);

    /* Wait for processing time */
    OSTimeDly(10);

    /* make sure conflict callback is received */
    CU_ASSERT_EQUAL(TRUE, b_start_time_reminder_conflict_listener_notified);
    if (TRUE == b_start_time_reminder_conflict_listener_notified)
    {
        CU_ASSERT_EQUAL(RCM_API_CONFLICT_NOTIFICATION_TYPE_OPENED,
                        g_conflict_info.conf_notification_type);
        CU_ASSERT_EQUAL(2345, g_conflict_info.user_tag);
        CU_ASSERT_EQUAL(RCM_API_CONFLICT_TYPE_REMIDERS_STARTTIME,
                        g_conflict_info.conflict_type);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetNumberOfConflictedItems(g_client_handle,
                                                       g_conflict_handle,
                                                       &no_of_items));

    CU_ASSERT_EQUAL(4U, no_of_items);

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetConflictedItems(g_client_handle,
                                               g_conflict_handle, 0,
                                               &no_of_items,
                                               conf_items));

    CU_ASSERT_STRING_EQUAL(conf_items[1].content_identifier, "PEL:PVR://255");
    CU_ASSERT_STRING_EQUAL(conf_items[2].content_identifier, "PEL:PVR://254");
    CU_ASSERT_STRING_EQUAL(conf_items[3].content_identifier, "PEL:PVR://253");
    CU_ASSERT_STRING_EQUAL(conf_items[0].content_identifier, "PEL:PVR://100");

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_START_TIME,
                    conf_items[1].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_START_TIME,
                    conf_items[2].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_START_TIME,
                    conf_items[3].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_INITIATING,
                    conf_items[0].item_type);

    array_c_identifiers[0] = conf_items[1].content_identifier;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_AddItemsToConflictResolution(g_client_handle,
                                                         g_conflict_handle, 1,
                                                         array_c_identifiers));

    g_test_status = RCM_API_CONFLICT_STATUS_START;
    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_TestConflictResolution(g_client_handle,
                                                   g_conflict_handle,
                                                   test_reminder_starttime_conflict_status));
    /* Wait for processing time */
    OSTimeDly(10);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_STATUS_RESOLVED, g_test_status);

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_RegisterConflictListener(g_client_handle, 1235,
                                                     null_conflict_listener));

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_CommitConflictResolution(g_client_handle,
                                                     g_conflict_handle,
                                                     RCM_API_CONFLICT_RESOLUTION_MANUAL));

    /* RCM session should be internally destroyed by now - verify by operatring on it */
    CU_ASSERT_EQUAL(RCM_API_STATUS_INVALID_HANDLE,
                    RCM_API_GetNumberOfConflictedItems(g_client_handle,
                                                       g_conflict_handle,
                                                       &no_of_items));

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_DestroyConflict(g_client_handle, g_conflict_handle));
}


/*---------------------------------------------------------------------------*/
static void test_new_reminder_starttime_conflict_validate_conflict(void)
{
    BOOLEAN conflict_exists = FALSE;
    RCM_LOCAL_BOOKING_INFO rcm_booking_info = { 0 };
    uint32_t no_of_items = 0;
    RCM_API_CONFLICTED_LIST_ITEM conf_items[10] = { 0 };
    RCM_CONFLICT_SESSION_INFO *conflict_session = NULL;

    g_conflict_handle = RCM_API_INVALID_HANDLE;
    b_start_time_reminder_conflict_listener_notified = FALSE;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_RegisterConflictListener(g_client_handle, 1235,
                                                     start_time_reminder_conflict_listener));

    rcm_booking_info.xtv_booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    rcm_booking_info.booked_xtv_prog_id = 100;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_LOCAL_CheckAndRaiseBookingConflict(&rcm_booking_info, &conflict_exists));
    CU_ASSERT_EQUAL(TRUE, conflict_exists);

    /* Wait for processing time */
    OSTimeDly(10);

    /* make sure conflict callback is received */
    CU_ASSERT_EQUAL(TRUE, b_start_time_reminder_conflict_listener_notified);

    if (TRUE == b_start_time_reminder_conflict_listener_notified)
    {
        CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                        RCM_SESSION_GetSession(g_conflict_handle, &conflict_session));

        CU_ASSERT_EQUAL(0xC0F1, conflict_session->target.local.xrcm_conflict_handle);
        CU_ASSERT_EQUAL(0xC0F1, conflict_session->target.local.xrcm_session_handle);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_DestroyConflict(g_client_handle, g_conflict_handle));
}

/*---------------------------------------------------------------------------*/
static void test_reminder_overlap_conflict_discard_initiator(void)
{
    BOOLEAN conflict_exists = FALSE;
    RCM_LOCAL_BOOKING_INFO rcm_booking_info = { 0 };
    uint32_t no_of_items = 0;
    RCM_API_CONFLICTED_LIST_ITEM conf_items[10] = { 0 };

    C_IDENT content_identifier[10] = { 0 };
    int l_indx = 0;

    for (l_indx = 0; l_indx < 10; l_indx++)
    {
        conf_items[l_indx].content_identifier =
            &(content_identifier[l_indx].c_ident);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_RegisterConflictListener(g_client_handle, 1235,
                                                     start_time_reminder_conflict_listener));

    rcm_booking_info.xtv_booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    rcm_booking_info.booked_xtv_prog_id = 101;

    memset(&g_conflict_info, 0x00, sizeof(RCM_API_CONFLICT_INFO));
    b_start_time_reminder_conflict_listener_notified = FALSE;
    g_conflict_handle = RCM_API_INVALID_HANDLE;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_LOCAL_CheckAndRaiseBookingConflict(&rcm_booking_info,
                                                   &conflict_exists));
    CU_ASSERT_EQUAL(TRUE, conflict_exists);

    /* Wait for processing time */
    OSTimeDly(10);

    /* make sure conflict callback is received */
    CU_ASSERT_EQUAL(TRUE, b_start_time_reminder_conflict_listener_notified);
    if (TRUE == b_start_time_reminder_conflict_listener_notified)
    {
        CU_ASSERT_EQUAL(RCM_API_CONFLICT_NOTIFICATION_TYPE_OPENED,
                        g_conflict_info.conf_notification_type);
        CU_ASSERT_EQUAL(1235, g_conflict_info.user_tag);
        CU_ASSERT_EQUAL(RCM_API_CONFLICT_TYPE_REMIDERS_OVERLAP,
                        g_conflict_info.conflict_type);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetNumberOfConflictedItems(g_client_handle,
                                                       g_conflict_handle,
                                                       &no_of_items));

    CU_ASSERT_EQUAL(4U, no_of_items);

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetConflictedItems(g_client_handle,
                                               g_conflict_handle, 0,
                                               &no_of_items,
                                               conf_items));

    CU_ASSERT_STRING_EQUAL(conf_items[1].content_identifier, "PEL:PVR://255");
    CU_ASSERT_STRING_EQUAL(conf_items[2].content_identifier, "PEL:PVR://254");
    CU_ASSERT_STRING_EQUAL(conf_items[3].content_identifier, "PEL:PVR://253");
    CU_ASSERT_STRING_EQUAL(conf_items[0].content_identifier, "PEL:PVR://101");

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[1].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[2].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[3].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_INITIATING,
                    conf_items[0].item_type);

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_CommitConflictResolution(g_client_handle, g_conflict_handle,
                                                     RCM_API_CONFLICT_RESOLUTION_CANCEL));

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_DestroyConflict(g_client_handle, g_conflict_handle));
}

/*---------------------------------------------------------------------------*/
static void test_reminder_overlap_conflict_cancel_conflicting_item(void)
{
    BOOLEAN conflict_exists = FALSE;
    RCM_LOCAL_BOOKING_INFO rcm_booking_info = { 0 };
    uint32_t no_of_items = 0;
    RCM_API_CONFLICTED_LIST_ITEM conf_items[10] = { 0 };
    unsigned char *array_c_identifiers[10] = { NULL };

    C_IDENT content_identifier[10] = { 0 };

    int l_indx = 0;

    for (l_indx = 0; l_indx < 10; l_indx++)
    {
        conf_items[l_indx].content_identifier =
            &(content_identifier[l_indx].c_ident);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_RegisterConflictListener(g_client_handle, 3456,
                                                     start_time_reminder_conflict_listener));

    rcm_booking_info.xtv_booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    rcm_booking_info.booked_xtv_prog_id = 101;

    memset(&g_conflict_info, 0x00, sizeof(RCM_API_CONFLICT_INFO));
    b_start_time_reminder_conflict_listener_notified = FALSE;
    g_conflict_handle = RCM_API_INVALID_HANDLE;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_LOCAL_CheckAndRaiseBookingConflict(&rcm_booking_info, &conflict_exists));
    CU_ASSERT_EQUAL(TRUE, conflict_exists);

    /* Wait for processing time */
    OSTimeDly(10);

    /* make sure conflict callback is received */
    CU_ASSERT_EQUAL(TRUE, b_start_time_reminder_conflict_listener_notified);
    if (TRUE == b_start_time_reminder_conflict_listener_notified)
    {
        CU_ASSERT_EQUAL(RCM_API_CONFLICT_NOTIFICATION_TYPE_OPENED,
                        g_conflict_info.conf_notification_type);
        CU_ASSERT_EQUAL(3456, g_conflict_info.user_tag);
        CU_ASSERT_EQUAL(RCM_API_CONFLICT_TYPE_REMIDERS_OVERLAP,
                        g_conflict_info.conflict_type);
    }

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetNumberOfConflictedItems(g_client_handle,
                                                       g_conflict_handle,
                                                       &no_of_items));

    CU_ASSERT_EQUAL(4U, no_of_items);

    ///////////////////////////////////////////////////////////////////////////
    memset(content_identifier, 0x00, (10*sizeof(C_IDENT)));
    no_of_items = 3;
    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetConflictedItems(g_client_handle,
                                               g_conflict_handle, 1,
                                               &no_of_items,
                                               conf_items));

    CU_ASSERT_STRING_EQUAL(conf_items[0].content_identifier, "PEL:PVR://255");
    CU_ASSERT_STRING_EQUAL(conf_items[1].content_identifier, "PEL:PVR://254");
    CU_ASSERT_STRING_EQUAL(conf_items[2].content_identifier, "PEL:PVR://253");

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[0].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[1].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[2].item_type);

    CU_ASSERT_EQUAL(3, no_of_items);

    ///////////////////////////////////////////////////////////////////////////
    memset(content_identifier, 0x00, (10*sizeof(C_IDENT)));
    no_of_items = 1;
    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetConflictedItems(g_client_handle,
                                               g_conflict_handle, 1,
                                               &no_of_items,
                                               conf_items));

    CU_ASSERT_STRING_EQUAL(conf_items[0].content_identifier, "PEL:PVR://255");

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[0].item_type);

    CU_ASSERT_EQUAL(1, no_of_items);

    ///////////////////////////////////////////////////////////////////////////
    memset(content_identifier, 0x00, (10*sizeof(C_IDENT)));
    no_of_items = 1;
    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetConflictedItems(g_client_handle,
                                               g_conflict_handle, 0,
                                               &no_of_items,
                                               conf_items));

    CU_ASSERT_STRING_EQUAL(conf_items[0].content_identifier, "PEL:PVR://101");

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_INITIATING,
                    conf_items[0].item_type);

    CU_ASSERT_EQUAL(1, no_of_items);

    ///////////////////////////////////////////////////////////////////////////
    memset(content_identifier, 0x00, (10*sizeof(C_IDENT)));
    no_of_items = 3;
    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetConflictedItems(g_client_handle,
                                               g_conflict_handle, 1,
                                               &no_of_items,
                                               conf_items));

    CU_ASSERT_STRING_EQUAL(conf_items[0].content_identifier, "PEL:PVR://255");
    CU_ASSERT_STRING_EQUAL(conf_items[1].content_identifier, "PEL:PVR://254");
    CU_ASSERT_STRING_EQUAL(conf_items[2].content_identifier, "PEL:PVR://253");

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[0].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[1].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[2].item_type);

    CU_ASSERT_EQUAL(3, no_of_items);

    ///////////////////////////////////////////////////////////////////////////
    no_of_items = 4;
    memset(content_identifier, 0x00, (10*sizeof(C_IDENT)));
    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_GetConflictedItems(g_client_handle,
                                               g_conflict_handle, 0,
                                               &no_of_items,
                                               conf_items));

    CU_ASSERT_STRING_EQUAL(conf_items[1].content_identifier, "PEL:PVR://255");
    CU_ASSERT_STRING_EQUAL(conf_items[2].content_identifier, "PEL:PVR://254");
    CU_ASSERT_STRING_EQUAL(conf_items[3].content_identifier, "PEL:PVR://253");
    CU_ASSERT_STRING_EQUAL(conf_items[0].content_identifier, "PEL:PVR://101");

    CU_ASSERT_EQUAL(4, no_of_items);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[1].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[2].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_BOOKING_CONFLICTING,
                    conf_items[3].item_type);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_ITEM_TYPE_INITIATING,
                    conf_items[0].item_type);

    array_c_identifiers[0] = conf_items[1].content_identifier;

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_AddItemsToConflictResolution(g_client_handle,
                                                         g_conflict_handle, 1,
                                                         array_c_identifiers));

    g_test_status = RCM_API_CONFLICT_STATUS_START;
    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_TestConflictResolution(g_client_handle,
                                                   g_conflict_handle,
                                                   test_reminder_starttime_conflict_status));
    /* Wait for processing time */
    OSTimeDly(10);

    CU_ASSERT_EQUAL(RCM_API_CONFLICT_STATUS_RESOLVED, g_test_status);

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_CommitConflictResolution(g_client_handle, g_conflict_handle,
                                                     RCM_API_CONFLICT_RESOLUTION_MANUAL));

    /* RCM session should be internally destroyed by now - verify by operatring on it */
    CU_ASSERT_EQUAL(RCM_API_STATUS_INVALID_HANDLE,
                    RCM_API_GetNumberOfConflictedItems(g_client_handle,
                                                       g_conflict_handle,
                                                       &no_of_items));

    CU_ASSERT_EQUAL(RCM_API_STATUS_OK,
                    RCM_API_DestroyConflict(g_client_handle, g_conflict_handle));
}

/*---------------------------------------------------------------------------*/
static CU_TestInfo rcm_test_reminders[] = {
    {"[RCM : ReminderTests]  : test_new_reminder_conflict_False]",
     test_new_reminder_conflict_False},
    {"[RCM : ReminderTests]  : test_new_reminder_starttime_conflict_validate_conflict]",
     test_new_reminder_starttime_conflict_validate_conflict},
    {"[RCM : ReminderTests]  : test_reminder_starttime_conflict_discard_initiator",
     test_reminder_starttime_conflict_discard_initiator},
    {"[RCM : ReminderTests]  : test_reminder_starttime_conflict_cancel_conflicting_item",
     test_reminder_starttime_conflict_cancel_conflicting_item},
    {"[RCM : ReminderTests]  : test_reminder_overlap_conflict_discard_initiator",
     test_reminder_overlap_conflict_discard_initiator},
    {"[RCM : ReminderTests]  : test_reminder_overlap_conflict_cancel_conflicting_item",
     test_reminder_overlap_conflict_cancel_conflicting_item},

    CU_TEST_INFO_NULL
};

CU_SuiteInfo *get_rcm_reminder_conflict_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[ReminderTests]", init_rcm_reminder_test_suit,
        cleanup_rcm_reminder_test_suit, rcm_test_reminders
    };
    return &this_suit_info;
}

