
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* system includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"
#include "semaphore.h"
#include "time.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_internal.h"
#include "mhc_port.h"

/* MHC unit test includes */
#include "mhc_test_internal.h"
#include "mhc_mock_internal.h"

#define MHC_TEST_SESSION_TIMEOUT_SESSION_DESTROY    (5000)  /*!< Semaphore timeout for session destroy notification. */
#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)

/*------------------------------------------------------------------------
 *  Common function
 * -----------------------------------------------------------------------
 */
USHORT suite_client_session_init_func(void)
{
    MHC_API_CLIENT_INFO        client_info;
    MHC_API_STATUS             return_status;
    MHC_API_HANDLE             client_handle = MHC_API_INVALID_HANDLE;
    MHC_API_HANDLE             session_handle;
    MHC_API_SESSION_INFO       session_info;
    MHC_API_MEDIA_CONNECTION   media_conn;

    do
    {
        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;
        return_status = MHC_API_CLIENT_CreateClient(
                                &client_info,
                                &client_handle);
        if (MHC_API_STATUS_OK != return_status)
        {
            return -1;
        }

        MHC_Set_Client_Handle(client_handle);
        MHC_Get_MediaConn(&media_conn);

        session_info.app_id = MHC_APPLICATION_ID;
        session_info.app_pid = MHC_APPLICATION_PID;
        session_info.max_open_files = MHC_MAX_OPEN_FILES;
        session_info.media_connection = media_conn;
        session_info.extra_data_count = 0;
        session_info.extra_data = NULL;
        return_status = MHC_API_SESSION_CreateSession(
                                client_handle,
                               &session_handle,
                               &session_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            return -1;
        }
        MHC_Set_Session_Handle(session_handle);
    } while(false);

    return 0;
}

/*------------------------------------------------------------------------
 *  Common function
 * -----------------------------------------------------------------------
 */
USHORT suite_client_session_cleanup_func(void)
{
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT  event_received;

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        if (MHC_API_STATUS_OK !=  MHC_API_SESSION_DestroySession(session_handle))
        {
            return -1;
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
        if (MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS != event_received)
        {
            return -1;
        }

        MHC_Get_Client_Handle(&client_handle);
        if (MHC_API_STATUS_OK != MHC_API_CLIENT_DestroyClient(client_handle))
        {
            return -1;
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        if (MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS != event_received)
        {
            return -1;
        }
    } while(false);

    return 0;
}

/*------------------------------------------------------------------------
 *
 *  TESTCASE: Suite 5, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Create(void)
{
    MHC_API_STATUS             return_status;
    MHC_API_HANDLE             client_handle = 0;
    MHC_API_HANDLE             session_handle;
    MHC_API_SESSION_INFO       session_info;
    MHC_API_MEDIA_CONNECTION   media_conn;
    MHC_API_EVENT              event_received;
    MHC_API_SESSION_EXTRA_DATA data;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Create");
    do
    {
        MHC_Get_Client_Handle(&client_handle);
        MHC_Get_MediaConn(&media_conn);

        session_info.app_id = MHC_APPLICATION_ID;
        session_info.app_pid = MHC_APPLICATION_PID;
        session_info.max_open_files = MHC_MAX_OPEN_FILES;
        session_info.media_connection = media_conn;
        session_info.extra_data = &data;
        session_info.flags = 0;
        return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                &session_handle,
                                                &session_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_DestroySession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS);
    } while(false);
}
/*------------------------------------------------------------------------
 *
 *  TESTCASE: Suite 5, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Max_Create(void)
{
    MHC_API_STATUS             return_status;
    MHC_API_HANDLE             client_handle = MHC_API_INVALID_HANDLE;
    MHC_API_HANDLE             session_handle[MHC_MAX_SESSIONS + 1];
    MHC_API_SESSION_INFO       session_info;
    MHC_API_MEDIA_CONNECTION   media_conn;
    USHORT                     u32loop;
    MHC_API_EVENT              event_received;
    MHC_API_SESSION_EXTRA_DATA data;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Max_Create");
    do
    {
        MHC_Get_Client_Handle(&client_handle);
        MHC_Get_MediaConn(&media_conn);

        for (u32loop = 0; u32loop < MHC_MAX_SESSIONS; u32loop++)
        {
            session_info.app_id = MHC_APPLICATION_ID;
            session_info.app_pid = MHC_APPLICATION_PID;
            session_info.max_open_files = MHC_MAX_OPEN_FILES;
            session_info.media_connection = media_conn;
            session_info.extra_data = &data;
            session_info.flags = MHC_API_SESSION_FLAG_START;

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                    &session_handle[u32loop],
                                                    &session_info);
            MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
        }

        if (u32loop != MHC_MAX_SESSIONS)
        {
            MHC_ASSERT_EQUAL(MHC_API_STATUS_NOT_OK, MHC_API_STATUS_OK);
        }

        for (u32loop = 0; u32loop < MHC_MAX_SESSIONS; u32loop++)
        {
            return_status = MHC_API_SESSION_DestroySession(session_handle[u32loop]);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                           "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS);
        }
    } while(false);
}

/*------------------------------------------------------------------------
 *
 *  TESTCASE: Suite 5, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Invalid_Handle(void)
{
     MHC_API_STATUS            return_status;
     MHC_API_HANDLE            client_handle = MHC_API_INVALID_HANDLE;
     MHC_API_SESSION_INFO      session_info;

     MHC_LOG_FN_ENTRY("Test_MHC_Session_Invalid_Handle");
    MHC_Get_Client_Handle(&client_handle);

    session_info.app_id = MHC_APPLICATION_ID;
    session_info.app_pid = MHC_APPLICATION_PID;
    session_info.max_open_files = MHC_MAX_OPEN_FILES;
    session_info.media_connection = 1;
    session_info.extra_data_count = 0;
    session_info.extra_data = NULL;
    session_info.flags = MHC_API_SESSION_FLAG_START;

    return_status = MHC_API_SESSION_CreateSession(
                        client_handle,
                        NULL,
                        &session_info);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_PARAMETER);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 5, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Invalid_MediaConn(void)
{
    MHC_API_STATUS            return_status;
    MHC_API_HANDLE            client_handle = MHC_API_INVALID_HANDLE;
    MHC_API_SESSION_INFO      session_info;
    MHC_API_HANDLE            session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Invalid_MediaConn");
    MHC_Get_Client_Handle(&client_handle);

    session_info.app_id = MHC_APPLICATION_ID;
    session_info.app_pid = MHC_APPLICATION_PID;
    session_info.max_open_files = MHC_MAX_OPEN_FILES;
    session_info.media_connection = MHC_API_INVALID_MEDIA_CONNECTION;
    session_info.extra_data_count = 0;
    session_info.extra_data = NULL;
    session_info.flags = MHC_API_SESSION_FLAG_START;

    return_status = MHC_API_SESSION_CreateSession(
                        client_handle,
                        &session_handle,
                        &session_info);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_PARAMETER);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 5, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Invalid_Client_Handle(void)
{
    MHC_API_STATUS            return_status;
    MHC_API_SESSION_INFO      session_info;
    MHC_API_HANDLE            session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Invalid_Client_Handle");

    session_info.app_id = MHC_APPLICATION_ID;
    session_info.app_pid = MHC_APPLICATION_PID;
    session_info.max_open_files = MHC_MAX_OPEN_FILES;
    session_info.media_connection = 1;
    session_info.extra_data_count = 0;
    session_info.extra_data = NULL;
    session_info.flags = MHC_API_SESSION_FLAG_START;

    return_status = MHC_API_SESSION_CreateSession(
                            MHC_API_INVALID_HANDLE,
                            &session_handle,
                            &session_info);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 6, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_AssignConn()
{
    MHC_API_HANDLE  session_handle = MHC_API_INVALID_HANDLE;
    MHC_API_STATUS  return_status;
    MHC_API_EVENT   event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_AssignConn");

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 6, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Assign_Invalid_MediaConn(void)
{
    MHC_API_HANDLE           session_handle = MHC_API_INVALID_HANDLE;
    MHC_API_STATUS           return_status;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Assign_Invalid_MediaConn");

    MHC_Get_Session_Handle(&session_handle);
    return_status = MHC_API_SESSION_AssignConnection(
                            session_handle,
                            MHC_API_INVALID_MEDIA_CONNECTION);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_PARAMETER);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 6, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Assign_Invalid_Session(void)
{
    MHC_API_STATUS           return_status;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Assign_Invalid_Session");

    return_status = MHC_API_SESSION_AssignConnection(MHC_API_INVALID_HANDLE, 1);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 * TESTCASE: Suite 6, Testcase 4
 *------------------------------------------------------------------------
 */
void Test_MHC_Session_Resume_Session_McNotAvailable(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT  event_received;
    uint32_t       session_event_payload;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Resume_Session_McNotAvailable");

    MHC_Get_Session_Handle(&session_handle);

    /*
     * Session is assigned with hMC=0x1 which is not available currently and
     * hence session will be in suspended state. So resume session should fail &
     * state should be set back to SUSPENDED. As the session is in suspended state,
     * assigning new media connection should not fail.
     */
    return_status = MHC_API_SESSION_ResumeSession(session_handle);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                   "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

    MHC_Get_session_event_payload(event_received, &session_event_payload);

    /*
     * Media connection status check is not required during session resume
     * for Evolution profile. So, session resume will succeed.
     */
#ifdef EVOLUTION
    MHC_ASSERT_EQUAL(session_event_payload, MHC_API_STATUS_OK);
#else
    MHC_ASSERT_EQUAL(session_event_payload, MHC_API_STATUS_NOT_OK);
#endif

    /* Now we expect session to be in suspended state.
       So assigning new connection should not fail. */
    return_status = MHC_API_SESSION_AssignConnection(session_handle, 20u);

    /*
     * For evolution profile, resume session will succeed.
     * As session is in resume state, media connection can't be
     * assigned.
     */
#ifdef EVOLUTION
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_STATE);
#else
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
#endif

    MHC_LOG_FN_EXITV();
    return;
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 7, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_SuspendSession(void)
{
    MHC_API_STATUS return_status;
    MHC_API_EVENT  event_received;
    MHC_API_HANDLE session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_SuspendSession");

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 7, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Suspend_Invalid_Handle(void)
{
    MHC_API_STATUS         return_status;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Suspend_Invalid_Handle");

    return_status = MHC_API_SESSION_SuspendSession(MHC_API_INVALID_HANDLE);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 7, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_ReSuspend(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_ReSuspend");
    do
    {
        /* ALREADY SUSPENDED IN TESTCASE->Test_MHC_Session_SuspendSession*/
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);
    }while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 7, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Suspend_resumed_Session(void)
{
    MHC_API_STATUS return_status;
    MHC_API_EVENT  event_received;
    MHC_API_HANDLE session_handle;
    MHC_API_MEDIA_CONNECTION    media_connection;
    uint32_t payload = 0;

    DIAG_DECLARE_FUNCTION("Test_MHC_Session_Suspend_resumed_Session");
    do
    {
        MHC_Get_Session_Handle(&session_handle);

        MHC_Get_MediaConn(&media_connection);

        /*----------------------------------------------------------------------
         * as per prevous test the session was in suspended state. So before
         * before starting this test, resume the session first.
         *---------------------------------------------------------------------*/
        return_status = MHC_API_SESSION_AssignConnection(session_handle, media_connection);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Initialise media connection to resume session */
        MHC_MOCK_MC_SendUpdate (media_connection, 1, 1);
        OSTimeDly(1000u);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        /* -----------------suspend session with reason MC down-------------- */

        /* notify mhc about MC down */
        MHC_MOCK_MC_SendUpdate (media_connection, 1, 5); /* XCONN_STATE_STOPPED - 5 */

        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPENDED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPENDED);
        if (MHC_API_EVENT_SESSION_SUSPENDED == event_received)
        {
            /* also validate suspend reason is MHC_SESSION_FLAG_SUSPEND_XCONN_LOST */
            MHC_Get_session_event_payload(MHC_API_EVENT_SESSION_SUSPENDED,&payload);
            MHC_ASSERT_EQUAL(((uint32_t)payload), MHC_API_STATUS_MEDIA_CONNECTION_LOST);
            payload = 0; /* for next use */
        }

        /* -----------------------resume session------------------------  */

        /* notify mhc about MC up */
        MHC_MOCK_MC_SendUpdate (media_connection, 1, 1); /* XCONN_STATE_CREATED - 1*/

        return_status = MHC_API_SESSION_AssignConnection(session_handle, media_connection);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);
        if (MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS == event_received)
        {
            /* also validate suspend reason is MHC_SESSION_FLAG_SUSPEND_XCONN_LOST */
            MHC_Get_session_event_payload(MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS,&payload);
            MHC_ASSERT_EQUAL(((uint32_t)payload), MHC_API_STATUS_OK);
            payload = 0; /* for next use */
        }

        /* --------------------------suspend session -------------------- */

        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);
        if (MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS == event_received)
        {
            /* also validate suspend reason is MHC_API_STATUS_OK */
            MHC_Get_session_event_payload(MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS,&payload);
            MHC_ASSERT_EQUAL(((uint32_t)payload), MHC_API_STATUS_OK);
            payload = 0; /* for next use */
        }
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 7, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Suspend_Destroyed_Session(void)
{
    MHC_API_STATUS return_status;
    MHC_API_EVENT  event_received;
    MHC_API_HANDLE session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Suspend_Destroyed_Session");
    do
    {
        MHC_Get_Session_Handle(&session_handle);

        return_status = MHC_API_SESSION_DestroySession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS);
        if (MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS == event_received)
        {
            return_status = MHC_API_SESSION_SuspendSession(session_handle);
            MHC_ASSERT_EQUAL(return_status,
                            MHC_API_STATUS_INVALID_HANDLE);
        }
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 8, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_ResumeSession(void)
{
    MHC_API_STATUS              return_status;
    MHC_API_EVENT               event_received;
    MHC_API_HANDLE              session_handle;
    MHC_API_MEDIA_CONNECTION    media_connection;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_ResumeSession");
    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);
        if (MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS == event_received)
        {
            MHC_Get_MediaConn(&media_connection);
            return_status = MHC_API_SESSION_AssignConnection(
                                session_handle,
                                media_connection);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            return_status = MHC_API_SESSION_ResumeSession(session_handle);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                           "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);
        }
    }while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 8, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Resume_Invalid_Handle(void)
{
    MHC_API_STATUS return_status;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Resume_Invalid_Handle");
    return_status = MHC_API_SESSION_ResumeSession(MHC_API_INVALID_HANDLE);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 8, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Resume_Before_Suspend(void)
{
    MHC_API_HANDLE session_handle;
    MHC_API_STATUS return_status;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Resume_Before_Suspend");

    MHC_Get_Session_Handle(&session_handle);
    return_status = MHC_API_SESSION_ResumeSession(session_handle);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_STATE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 8, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Resume_twice_On_Same_Session(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_EVENT   event_received;
    MHC_API_HANDLE  session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Resume_twice_On_Same_Session");
    do
    {
        MHC_Get_Session_Handle(&session_handle);

        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);
        if (MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS == event_received)
        {
            return_status = MHC_API_SESSION_ResumeSession(session_handle);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            return_status = MHC_API_SESSION_ResumeSession(session_handle);
            if ( (MHC_API_STATUS_SESSION_RESUME_REQUEST_IN_PROGRESS != return_status) &&
                 (MHC_API_STATUS_INVALID_STATE != return_status) )
            {
                MHC_ASSERT_EQUAL(
                        return_status,
                        MHC_API_STATUS_SESSION_RESUME_REQUEST_IN_PROGRESS);
            }

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                           "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);
        }
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 9, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_DestroySession(void)
{
    MHC_API_HANDLE session_handle;
    MHC_API_STATUS return_status;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_DestroySession");
    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_DestroySession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS);
    } while(false);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 9, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Destroy_Invalid_Handle(void)
{
    MHC_API_STATUS return_status;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Destroy_Invalid_Handle");
    return_status = MHC_API_SESSION_DestroySession(MHC_API_INVALID_HANDLE);
    MHC_ASSERT_EQUAL(return_status,MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 9, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Destroy_Twice(void)
{
    MHC_API_STATUS            return_status;
    MHC_API_HANDLE            client_handle = MHC_API_INVALID_HANDLE;
    MHC_API_HANDLE            session_handle;
    MHC_API_SESSION_INFO      session_info;
    MHC_API_MEDIA_CONNECTION  media_conn;
    MHC_API_EVENT             event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Destroy_Twice");
    do
    {
        MHC_Get_Client_Handle(&client_handle);
        MHC_Get_MediaConn(&media_conn);

        session_info.app_id = MHC_APPLICATION_ID;
        session_info.app_pid = MHC_APPLICATION_PID;
        session_info.max_open_files = MHC_MAX_OPEN_FILES;
        session_info.media_connection = media_conn;
        session_info.flags = 0;
        session_info.max_open_files = 0;
        session_info.extra_data_count = 0;
        session_info.extra_data = NULL;

        return_status = MHC_API_SESSION_CreateSession(
                            client_handle,
                            &session_handle,
                            &session_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_DestroySession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_DestroySession(session_handle);
        if ( (MHC_API_STATUS_INVALID_HANDLE != return_status) &&
             (MHC_API_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS != return_status) )
        {
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS);
    } while(false);
}

