
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* system / includes */
#include "type.h"
#include "ucos.h"
#include "semaphore.h"

#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "device.h"
#include "hdifront.h"
#include "hdidemux.h"

#include "apitype.h"
#include "apidbm.h"
#include "apievent.h"
#include "apimhc.h"
#include "apisvm.h"

/* MHC includes */
#include "mhc_port.h"
#include "mhc_utils.h"
#include "mhc_test_internal.h"
#include "mhc_mock_section.h"
#include "mhc_mock_sfm.h"
#include "sfm_api.h"
#include "sfm_api_mpeg.h"

#include "coredbg.h"

#undef USE_POSIX_CLOCK

#define MHC_DIAG_ID                                               (g_mhc_cuint_logging_id)
#define MHC_TEST_COMMON_INTERFACE_DEFAULT_SECTION_TIMEOUT         (500u)                     /* Default section timeout */

#if 1
static OS_EVENT *f_mhc_test_common_interface_module_event_sem =NULL;
static OS_EVENT *f_mhc_test_common_interface_client_event_sem =NULL;
static OS_EVENT *f_mhc_test_common_interface_session_event_sem =NULL;
static OS_EVENT *f_mhc_test_common_interface_sys_event_sem = NULL;
#else
static sem_t test_sem_mhc;
#endif
static MHC_API_HANDLE       g_session_handle;

static MHC_API_EVENT        g_event_status;          /* module event */
static MHC_API_EVENT        g_session_event_status;  /* session event */
static MHC_API_EVENT        g_client_event_status;   /* client event */
static MHC_API_MODULE_DATA  g_mhc_module_payload ;
static MHC_API_STATUS       g_mhc_return_payload_status;

/* SFM Mock section data */
static MHC_MOCK_SECTION_DATA                    *f_p_mhc_test_common_interface_section_data;
static MHC_MOCK_SECTION_DATA                    *f_p_mhc_test_common_interface_ac_data;

static MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO  f_monitor_module_notify_payload;
static uint8_t                                  f_mhc_test_common_interface_sec_number;            /* Section index to be sent from f_mhc_test_common_interface_section_data. */
static uint8_t                                  f_mhc_test_common_interface_max_sections;          /* Maximum section number. */
static bool                                     f_mhc_test_common_interface_ac_sent;
static MHC_API_MODULE_DATA                      f_mhc_test_common_interface_module_data;

/***********************************************************************
 * unit test also may need to validate the payload of received event
 * So, here is the declaration of all possible event payloads
 * It can be extended on need basis
 ***********************************************************************/

static uint32_t         g_pl_session_AC_acquired;      /* payload for  MHC_API_EVENT_SESSION_AC_ACQUIRED */
static MHC_API_STATUS   g_pl_session_destroy_request;  /* payload for  MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS */
static MHC_API_STATUS   g_pl_session_suspend_request;  /* payload for  MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS */
static MHC_API_STATUS   g_pl_session_resume_request;   /* payload for  MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS */
static uint32_t         g_pl_session_AC_ver_changed;   /* payload for  MHC_API_EVENT_SESSION_AC_VERSION_CHANGED */
static MHC_API_STATUS   g_pl_session_suspended;        /* payload for  MHC_API_EVENT_SESSION_SUSPENDED */

/* CQ: 898656 */
extern OS_EVENT* g_mhc_cunit_sem;

static uint32_t         f_mhc_test_common_interface_module_payload;

/*------------------------------------------------------------------------
 *
 * common functions
 * -----------------------------------------------------------------------
 */

/**
 * @brief System callback registered for media connection stop activity status.
 *
 * @param[in] media_connection  Media connection closed.
 * @param[in] system_event      System event.
 * @param[in] event_payload     Event payload.
 * @param[in] payload_length    Payload length.
 */
static void MHC_test_common_interface_SystemCallback(MHC_API_MEDIA_CONNECTION media_connection,
                                                     MHC_API_SYSTEM_EVENT     system_event,
                                                     void *                   event_payload,
                                                     uint16_t                 payload_length)
{
    MHC_LOG_FN_ENTRY("MHC_test_common_interface_SystemCallback");

    MHC_TEST_UNREFERENCED_PARAMETER(media_connection);
    MHC_TEST_UNREFERENCED_PARAMETER(event_payload);
    MHC_TEST_UNREFERENCED_PARAMETER(payload_length);

    if (MHC_API_SYSTEM_EVT_MEDIA_CONN_STOPPED_OK == system_event)
    {
        if (NULL != f_mhc_test_common_interface_sys_event_sem)
        {
            (void)OSSemPost(f_mhc_test_common_interface_sys_event_sem);
        }
    }
    else
    {
        MHC_LOG_ERROR(("MC stop event not OK. Event: %u", system_event));
    }

    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 *    Function Name : SEM_UNLOCK
 *****************************************************************************/
 /*!
 *    \brief        Post  for the semaphore pended.
 *
 *    \param[in]    p_sem   Semaphore to be released.
 *
 *    \return
 *****************************************************************************/
static void SEM_UNLOCK(OS_EVENT *p_sem)
{
    if (NULL != p_sem)
    {
        OSSemPost(p_sem);
    }
}

/******************************************************************************
 *    Function Name : SEM_LOCK(1000);
 *****************************************************************************/
 /*!
 *    \brief        Pend on semaphore until the event is received or timeout
 *                  specified by the user.
 *
 *    \param[in]    p_sem                   Semaphore to be locked.
 *    \param[in]    timeout_in_milliseconds Timeout in milliseconds.
 *
 *    \retval       #MHC_API_STATUS_OK      If semaphore lock is successful.
 *    \retval       #MHC_API_STATUS_NOT_OK  If semaphore lock failed.
 *****************************************************************************/
static MHC_API_STATUS SEM_LOCK(OS_EVENT    *p_sem,
                               USHORT timeout_in_milliseconds)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;
    USHORT          timeout = timeout_in_milliseconds;
    UBYTE           err;

    MHC_LOG_FN_ENTRY("SEM_LOCK");

    OSSemPend(p_sem, timeout, &err);
    if (0u != err)
    {
        MHC_LOG_ERROR(("OSSemPend() failed. Error=%u", err));
        return_status = MHC_API_STATUS_NOT_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_Get_MediaConn
 *****************************************************************************/
 /*!
 *  \brief         Gets media connection from middleware for live connection only.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void MHC_Get_MediaConn(MHC_API_MEDIA_CONNECTION *media_conn)
{
    ULONG  xconnection;
    STATUS ret_status;

    MHC_LOG_FN_ENTRY("MHC_Get_MediaConn");

    ret_status = APIGetXConnectionByType(&xconnection,0);
    if (OK == ret_status)
    {
        *media_conn = xconnection;
    }
    else
    {
        *media_conn = 1;
    }
    MHC_TEST_LOG_TRACE(("MHC_GET_Media:xcon%ld medi_conn:%ld",xconnection,*media_conn));

    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 *  Function Name : MHC_Get_Module_Payload
 *****************************************************************************/
 /*!
 *  \brief         Can be quired to get  the payload received by the event from MHC
 *
 *  \param[in]
 *  \return
 *
 *****************************************************************************/
void MHC_Get_Module_Payload(MHC_API_MODULE_DATA *payload)
{
    *payload = g_mhc_module_payload;
}

/******************************************************************************
 *  Function Name : MHC_Set_Monitor_Module_Notify_Payload
 *****************************************************************************/
 /*!
 *  \brief      Sets the payload received by the event from MHC
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
/* ULive00877918 */
void MHC_Set_Monitor_Module_Notify_Payload(MHC_API_TAG payload)
{

    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    f_monitor_module_notify_payload =
                    *((MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO *)payload);

    OSSemPost(g_mhc_cunit_sem);
}

/******************************************************************************
 *  Function Name : MHC_Get_Monitor_Module_Notify_Payload
 *****************************************************************************/
 /*!
 *  \brief      Gets the payload received by the event from MHC
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
/* ULive00877918 */
void MHC_Get_Monitor_Module_Notify_Payload(
                MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO *   payload)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    *payload = f_monitor_module_notify_payload;
    memset(&f_monitor_module_notify_payload, 0, sizeof (f_monitor_module_notify_payload));

    OSSemPost(g_mhc_cunit_sem);
}

/******************************************************************************
 *    Function Name : MHC_Get_Module_Payload_RetVal
 *****************************************************************************/
 /*!
 *    \brief         To get the payload which is a return value.
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
void MHC_Get_Module_Payload_RetVal(MHC_API_STATUS* payload)
{
    *payload = g_mhc_return_payload_status;
    g_mhc_return_payload_status = 0u;
}

 /******************************************************************************
  *  Function Name : MHC_Get_Updated_Event
  *****************************************************************************/
  /*!
  *  \brief       To get the event received from MHC
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MHC_Get_Updated_Event(MHC_API_EVENT *event_status)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    *event_status = g_event_status;
    g_event_status = 0u;

    OSSemPost(g_mhc_cunit_sem);
}

 /******************************************************************************
  *  Function Name : MHC_Set_Updated_Event
  *****************************************************************************/
  /*!
  *  \brief       To set the event received from MHC,which can be used across functions.
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MHC_Set_Updated_Event(MHC_API_EVENT event_status)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    g_event_status = event_status;

    OSSemPost(g_mhc_cunit_sem);

}

/******************************************************************************
 *  Function Name : MHC_Set_Module_Payload
 *****************************************************************************/
 /*!
 *  \brief       Set module event payload on event MHC_API_EVENT_MODULE_OPENED.
 *
 *  \param[in]
 *
 *  \return
 *****************************************************************************/
static void MHC_Set_Module_Open_Payload(MHC_API_TAG payload)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    memcpy(&f_mhc_test_common_interface_module_data,
           (MHC_API_MODULE_DATA *)payload,
           sizeof(MHC_API_MODULE_DATA));

    OSSemPost(g_mhc_cunit_sem);
}

/******************************************************************************
 *  Function Name : MHC_Get_Module_Open_Payload
 *****************************************************************************/
 /*!
 *  \brief       To get the module MHC_API_EVENT_MODULE_OPENED event payload.
 *
 *  \param[in]
 *
 *  \return
 *****************************************************************************/
void MHC_Get_Module_Open_Payload(MHC_API_MODULE_DATA *p_module_payload)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    memcpy(p_module_payload, &f_mhc_test_common_interface_module_data, sizeof(MHC_API_MODULE_DATA));

    OSSemPost(g_mhc_cunit_sem);
}

/******************************************************************************
 *  Function Name : MHC_Get_EventPayload
 *****************************************************************************/
 /*!
 *  \brief       To get the module event payload.
 *
 *  \param[in]
 *
 *  \return
 *****************************************************************************/
void MHC_Get_EventPayload(uint32_t   *p_event_payload)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    *p_event_payload = f_mhc_test_common_interface_module_payload;
    f_mhc_test_common_interface_module_payload = 0u;

    OSSemPost(g_mhc_cunit_sem);
}

 /******************************************************************************
  *  Function Name : MHC_Get_Updated_session_Event
  *****************************************************************************/
  /*!
  *  \brief       To get the Session event received from MHC
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MHC_Get_Updated_session_Event(MHC_API_EVENT *session_event_status)
{
     UBYTE err;

     OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    *session_event_status = g_session_event_status;
    g_client_event_status = 0u;

    OSSemPost(g_mhc_cunit_sem);
}

 /******************************************************************************
  *  Function Name : MHC_Set_Updated_session_Event
  *****************************************************************************/
  /*!
  *  \brief       To set the session event received from MHC,which can be used across functions.
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MHC_Set_Updated_session_Event(MHC_API_EVENT session_event_status)
{
     UBYTE err;

     OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

     g_session_event_status = session_event_status;

     OSSemPost(g_mhc_cunit_sem);
}

 /******************************************************************************
  *  Function Name : MHC_Get_Updated_Client_Event
  *****************************************************************************/
  /*!
  *  \brief       To get the client event received from MHC
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MHC_Get_Updated_Client_Event(MHC_API_EVENT *event_status)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    *event_status = g_client_event_status;
    g_client_event_status = 0u;

    OSSemPost(g_mhc_cunit_sem);
}

 /******************************************************************************
  *  Function Name : MHC_Set_Updated_Client_Event
  *****************************************************************************/
  /*!
  *  \brief       To set the client event received from MHC,which can be used across functions.
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MHC_Set_Updated_Client_Event(MHC_API_EVENT event_status)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    g_client_event_status = event_status;

    OSSemPost(g_mhc_cunit_sem);
}

/** @link MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent() MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent() @endlink */
MHC_API_EVENT MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(USHORT timeout,
                                                            char  *p_reason)
{
    MHC_API_EVENT  event_received = 0u;
    MHC_API_STATUS return_status;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent");

    MHC_TEST_LOG_TRACE(("Waiting for session event: %s[timeout: %u]!!!",
                        p_reason,
                        timeout));

    return_status = MHC_TEST_COMMON_INTERFACE_LockSessionEventSem(timeout);
    if (MHC_API_STATUS_OK == return_status)
    {
        MHC_Get_Updated_session_Event(&event_received);
    }

    MHC_LOG_FN_EXITX(event_received);
    return event_received;
}

/** @link MHC_TEST_COMMON_INTERFACE_WaitForClientEvent() MHC_TEST_COMMON_INTERFACE_WaitForClientEvent() @endlink */
MHC_API_EVENT MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(USHORT timeout,
                                                           char  *p_reason)
{
    MHC_API_EVENT  event_received = 0u;
    MHC_API_STATUS return_status;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_WaitForClientEvent");

    MHC_TEST_LOG_TRACE(("Waiting for client event: %s[timeout: %u]!!!",
                        p_reason,
                        timeout));

    return_status = MHC_TEST_COMMON_INTERFACE_LockClientEventSem(timeout);
    if (MHC_API_STATUS_OK == return_status)
    {
        MHC_Get_Updated_Client_Event(&event_received);
    }

    MHC_LOG_FN_EXITX(event_received);
    return event_received;
}

/** @link MHC_TEST_COMMON_INTERFACE_WaitForEvent() MHC_TEST_COMMON_INTERFACE_WaitForEvent() @endlink */
MHC_API_EVENT MHC_TEST_COMMON_INTERFACE_WaitForEvent(USHORT timeout,
                                                     char   *p_reason)
{
    MHC_API_EVENT  event_received = 0u;
    MHC_API_STATUS return_status;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_WaitForEvent");

    MHC_TEST_LOG_TRACE(("Waiting for module event: %s[timeout: %u]!!!",
                        p_reason,
                        timeout));

    return_status = MHC_TEST_COMMON_INTERFACE_LockModuleEventSem(timeout);
    if (MHC_API_STATUS_OK == return_status)
    {
        MHC_Get_Updated_Event(&event_received);
    }

    MHC_LOG_FN_EXITB(event_received);
    return event_received;
}

 /******************************************************************************
  *  Function Name : MHC_Get_session_event_payload
  *****************************************************************************/
  /*!
  *  \brief       To pick the payload data for the relavent session event
  *               received from MHC,from cunit buffers.
  *
  *  \param[in]   session_event - to which payload requested
  *
  *  \param[in]   payload - pointer to where the payload to be assigned
  *  \return
  *****************************************************************************/
void MHC_Get_session_event_payload(
                MHC_API_EVENT session_event,
                uint32_t* payload)
{
    UBYTE err;

    OSSemPend(g_mhc_cunit_sem, OS_NO_TIMEOUT, &err);

    switch( session_event)
    {
        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
            *payload = g_pl_session_AC_acquired;
            break;

        case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
            *payload = g_pl_session_destroy_request;
            break;

        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
            *payload = g_pl_session_suspend_request;
            break;

        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
            *payload = g_pl_session_resume_request;
            break;

        case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
            *payload = g_pl_session_AC_ver_changed;
            break;

        case MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC:
            /* not required as of now; set dummy */
            *payload = 0;
            break;

        case MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS:
            /* not required as of now; set dummy */
            *payload = 0;
            break;

        case MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS:
            /* not required as of now; set dummy */
            *payload = 0;
            break;

        case MHC_API_EVENT_SESSION_SUSPENDED:
            *payload = g_pl_session_suspended;
            break;

        default:
            *payload = 0;
            break;
    }

    OSSemPost(g_mhc_cunit_sem);
}

/******************************************************************************
 *    Function Name : MHC_Set_Session_Handle
 *****************************************************************************/
 /*!
 *    \brief         Set the handle recieved from after creating the session
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
void MHC_Set_Session_Handle(MHC_API_HANDLE session_handle)
{
    MHC_LOG_FN_ENTRY("MHC_Set_Session_Handle");

    MHC_TEST_LOG_TRACE(("Set:session_handle:0x%08X", session_handle));
    g_session_handle = session_handle;

    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 *    Function Name : MHC_Get_Session_Handle
 *****************************************************************************/
 /*!
 *    \brief         Get the handle recieved from after creating the session
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
void MHC_Get_Session_Handle(MHC_API_HANDLE* session_handle)
{
    MHC_LOG_FN_ENTRY("MHC_Get_Session_Handle");

    MHC_TEST_LOG_TRACE(("Get:session_handle:0x%08X", g_session_handle));
    *session_handle = g_session_handle;

    MHC_LOG_FN_EXITV();
}

/** @link MHC_TEST_COMMON_INTERFACE_LockSessionEventSem() MHC_TEST_COMMON_INTERFACE_LockSessionEventSem() @endlink */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_LockSessionEventSem(USHORT timeout_in_milliseconds)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_LockSessionEventSem");

    return_status = SEM_LOCK(f_mhc_test_common_interface_session_event_sem,
                             timeout_in_milliseconds);
    if (MHC_API_STATUS_OK != return_status)
    {
        MHC_LOG_ERROR(("Failed to lock session semaphore. Status = 0x%08X", return_status));
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/** @link MHC_TEST_COMMON_INTERFACE_LockClientEventSem() MHC_TEST_COMMON_INTERFACE_LockClientEventSem() @endlink */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_LockClientEventSem(USHORT timeout_in_milliseconds)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_LockClientEventSem");

    return_status = SEM_LOCK(f_mhc_test_common_interface_client_event_sem,
                             timeout_in_milliseconds);
    if (MHC_API_STATUS_OK != return_status)
    {
        MHC_LOG_ERROR(("Failed to lock client semaphore. Status = 0x%08X", return_status));
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/** @link MHC_TEST_COMMON_INTERFACE_LockModuleEventSem() MHC_TEST_COMMON_INTERFACE_LockModuleEventSem() @endlink */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_LockModuleEventSem(USHORT timeout_in_milliseconds)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_LockModuleEventSem");

    return_status = SEM_LOCK(f_mhc_test_common_interface_module_event_sem,
                             timeout_in_milliseconds);
    if (MHC_API_STATUS_OK != return_status)
    {
        MHC_LOG_ERROR(("Failed to lock module semaphore. Status = 0x%08X", return_status));
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/** @link MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem() MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem() @endlink */
void MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem(void)
{
    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem");

    SEM_UNLOCK(f_mhc_test_common_interface_session_event_sem);

    MHC_LOG_FN_EXITV();
}

/** @link MHC_TEST_COMMON_INTERFACE_UnLockClientEventSem() MHC_TEST_COMMON_INTERFACE_UnLockClientEventSem() @endlink */
void MHC_TEST_COMMON_INTERFACE_UnLockClientEventSem(void)
{
    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_UnLockClientEventSem");

    SEM_UNLOCK(f_mhc_test_common_interface_client_event_sem);

    MHC_LOG_FN_EXITV();
}

/** @link MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem() MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem() @endlink */
void MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem(void)
{
    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem");

    SEM_UNLOCK(f_mhc_test_common_interface_module_event_sem);

    MHC_LOG_FN_EXITV();
}

/** @link Test_MHC_Scenario_Listener() Test_MHC_Scenario_Listener() @endlink */
void Test_MHC_Scenario_Listener(uint32_t            user_contex,
                                MHC_API_HANDLE_TYPE handle_type,
                                MHC_API_HANDLE      handle,
                                MHC_API_EVENT       event,
                                MHC_API_TAG         payload)
{
    MHC_LOG_FN_ENTRY("Test_MHC_Scenario_Listener");

    MHC_TEST_UNREFERENCED_PARAMETER(user_contex);

    switch (handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:
        {
            MHC_TEST_LOG_TRACE(("CLIENT_EVENT handle 0x%08X Event 0x%08X", handle, event));
            switch (event)
            {
                case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("CLIENT_EVENT handle 0x%08X Event MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS", handle));
                    MHC_Set_Updated_Client_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockClientEventSem();
                }
                break;

                case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
                {
                    MHC_TEST_LOG_TRACE(("CLIENT_EVENT handle 0x%08X Event MHC_API_EVENT_CLIENT_APPLICATION_FOUND", handle));
                    MHC_Set_Updated_Client_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockClientEventSem();
                }
                break;

                case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
                {
                    MHC_TEST_LOG_TRACE(("CLIENT_EVENT handle 0x%08X Event MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND", handle));
                    MHC_Set_Updated_Client_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockClientEventSem();
                }
                break;

                default:
                break;
            }

        }
        break;

        case MHC_API_HANDLE_TYPE_SESSION:
        {
           MHC_TEST_LOG_TRACE(("SESSION_EVENT handle 0x%08X Event 0x%08X", handle, event));
            switch (event)
            {
                case MHC_API_EVENT_SESSION_AC_ACQUIRED:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_SESSION_AC_ACQUIRED"));
                    MHC_Set_Updated_session_Event(event);

                    /* load 8bit payload */
                    g_pl_session_AC_acquired = (uint32_t)payload;
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS"));
                    MHC_Set_Updated_session_Event(event);

                    /* load 32bit payload */
                    g_pl_session_destroy_request = (uint32_t) payload;
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS"));
                    MHC_Set_Updated_session_Event(event);

                    /* load 32bit payload */
                    g_pl_session_suspend_request = (uint32_t) payload;
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS"));
                    MHC_Set_Updated_session_Event(event);

                    /* load 32bit payload */
                    g_pl_session_resume_request = (uint32_t) payload;
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_SESSION_AC_VERSION_CHANGED"));
                    MHC_Set_Updated_session_Event(event);

                    /* load 8bit payload */
                    g_pl_session_AC_ver_changed = (uint32_t)payload;
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                /* ULive00877918 */
                case MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC"));
                    MHC_Set_Updated_session_Event(event);

                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                /* ULive00877918 */
                case MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS"));
                    MHC_Set_Updated_session_Event(event);
                    MHC_Set_Monitor_Module_Notify_Payload(payload);
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS"));
                    MHC_Set_Updated_session_Event(event);
                    MHC_Set_Monitor_Module_Notify_Payload(payload);
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_SESSION_AC_TIMED_OUT"));
                    MHC_Set_Updated_session_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                case MHC_API_EVENT_SESSION_SUSPENDED:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_SESSION_SUSPENDED"));
                    MHC_Set_Updated_session_Event(event);

                    /* load 32bit payload */
                    g_pl_session_suspended = (uint32_t) payload;
                    MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem();
                }
                break;

                default:
                break;
            }
        }
        break;

        case MHC_API_HANDLE_TYPE_MODULE:
        {
            MHC_TEST_LOG_TRACE(("MODULE_EVENT handle 0x%08X Event 0x%08X",handle,event));
            switch (event)
            {
                case MHC_API_EVENT_MODULE_OPENED:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_OPENED"));
                    MHC_Set_Updated_Event(event);
                    MHC_Set_Module_Open_Payload(payload);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_TIMED_OUT:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_TIMED_OUT"));
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS"));
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_ACQUISITION_FAILED"));
                    MHC_Set_Updated_Event(event);
                    f_mhc_test_common_interface_module_payload = (uint32_t) payload;
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS"));
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_VERSION_CHANGED:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_VERSION_CHANGED"));
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS:
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS"));
                case MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS:
                {
                    if (event == MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS)
                    {
                        MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS"));
                    }
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_LOG_TRACE(("Set the event to 0x%X",MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS));
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS"));
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS"));
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_MONITOR_NOTIFY_STATUS:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_MONITOR_NOTIFY_STATUS"));
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC"));
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                case MHC_API_EVENT_MONITORED_MODULE_NOT_FOUND:
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_EVENT_MONITORED_MODULE_NOT_FOUND"));
                    MHC_Set_Updated_Event(event);
                    MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem();
                }
                break;

                default:
                break;
            }
        }
        break;

        case MHC_API_HANDLE_TYPE_START:
        case MHC_API_HANDLE_TYPE_END:
        default:
           MHC_TEST_LOG_TRACE(("Invalid Handle Type From MHC" ));
            break;
    }
}

/******************************************************************************
 *    Function Name : MHC_test_common_interface_SfmUserRequestHandler
 *****************************************************************************/
 /**
  *    @brief      This function handles user SFM section request.
  *
  *    @param[in]      request_handle            Handle of request
  *    @param[in]      media_connection_handle   Media connection handle.
  *    @param[in]      p_filter_params           Input filter parameters for filtering sections.
  *    @param[out]     p_total_items             Total sections returned for the SFM request.
  *    @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_common_interface_SfmUserRequestHandler(SFM_API_REQUEST_HANDLE                 request_handle,
                                                            MCM_MEDIACONN_HANDLE                   media_connection_handle,
                                                            SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                            uint32_t                              *p_total_items,
                                                            MHC_MOCK_SFM_SECTION                  *p_sections)
{
    MHC_INT_SECTION_HEADER  section_header;
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                bits_processed = 0u;
    uint8_t                 table_id;
    uint16_t                module_id;
    uint16_t                app_id;

    MHC_LOG_FN_ENTRY("MHC_test_common_interface_SfmUserRequestHandler");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);

    /* Done on purpose */
    p_filter_params = p_filter_params;

    p_sections[0].ms_delay       = MHC_TEST_COMMON_INTERFACE_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id       = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id    = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if (false == f_mhc_test_common_interface_ac_sent)
                            {
                                f_mhc_test_common_interface_ac_sent = true;

                                p_sections[0].p_section_data        = f_p_mhc_test_common_interface_ac_data->section_data;
                                p_sections[0].section_length        = f_p_mhc_test_common_interface_ac_data->section_size;
                                p_sections[0].ms_delay              = 200u;
                                p_sections[0].status                = SFM_API_STATUS_OK;
                            }
                            break;

                        case 11u:
                            if (true == f_mhc_test_common_interface_ac_sent)
                            {
                                if (f_mhc_test_common_interface_sec_number < f_mhc_test_common_interface_max_sections)
                                {
                                    /* Get section header & compare against expected */
                                    MHC_UTILS_ExtractSectionInfo(f_p_mhc_test_common_interface_section_data[f_mhc_test_common_interface_sec_number].section_data,
                                                                 &bits_processed,
                                                                 &section_header);

                                    if ((section_header.app_id    == app_id) &&
                                        (section_header.module_id == module_id))
                                    {
                                        p_sections[0].p_section_data = f_p_mhc_test_common_interface_section_data[f_mhc_test_common_interface_sec_number].section_data;
                                        p_sections[0].section_length = f_p_mhc_test_common_interface_section_data[f_mhc_test_common_interface_sec_number].section_size;
                                        p_sections[0].status         = SFM_API_STATUS_OK;
                                        f_mhc_test_common_interface_sec_number++;
                                    }
                                }
                            }
                            break;

                        default:
                            break;
                    }
                    break;

                default:
                    break;
            }
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();

}

/******************************************************************************
 *    Function Name : MHC_Client_Session_With_ACflag
 *****************************************************************************/
 /*!
 *    \brief      This function creates client and create sessions and stores the handle for future use.
 *                   If Set_ACflag is true it will pump section for application container.
 *
 *    \param[in]        Set_ACflag ->enables AC
 *
 *    \return
 *****************************************************************************/
MHC_API_STATUS MHC_Client_Session_With_ACflag(bool Set_ACflag)
{
    MHC_API_CLIENT_INFO         client_info;
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_HANDLE              client_handle = MHC_API_INVALID_HANDLE;
    MHC_API_HANDLE              session_handle = MHC_API_INVALID_HANDLE;
    MHC_API_SESSION_INFO        session_info;
    MHC_API_MEDIA_CONNECTION    media_conn;
    MHC_API_SESSION_EXTRA_DATA  data;
    MHC_API_EVENT               event_received;
    bool                        AC_Ver_Change_flag;
    bool                        Mod_ID_Change_flag;

    MHC_LOG_FN_ENTRY("MHC_Client_Session_With_ACflag");

    MHC_TEST_LOG_TRACE(("In function MHC_Client_Session_With_ACflag"));
    do
    {
        if (true == Set_ACflag)
        {
            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_common_interface_ac_data);
            if (NULL == f_p_mhc_test_common_interface_ac_data)
            {
                MHC_LOG_ERROR(("Failed to get AC section buffer"));
                break;
            }
        }

        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,
                                                    &client_handle);
        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_TEST_LOG_TRACE(("In fun MHC_Client_Session_With_ACflag MHC_API_CLIENT_CreateClient success"));
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            session_info.app_id           = MHC_APPLICATION_ID;
            session_info.app_pid          = MHC_APPLICATION_PID;
            session_info.max_open_files   = MHC_MAX_OPEN_FILES;
            session_info.media_connection = media_conn;

            if (true == Set_ACflag)
            {
                session_info.flags                 = MHC_API_SESSION_FLAG_ACQUIRE_AC;
                session_info.extra_data            = &data;
                session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
                session_info.extra_data->data      = 0;
                session_info.extra_data_count      = 1u;
            }
            else
            {
                session_info.flags            = 0;
                session_info.extra_data       = NULL;
                session_info.extra_data_count = 0u;
            }

            if (true == Set_ACflag)
            {
                AC_Ver_Change_flag = false;
                Mod_ID_Change_flag = false;

                f_mhc_test_common_interface_sec_number         = 0u;
                f_mhc_test_common_interface_max_sections       = 1u;
                f_mhc_test_common_interface_ac_sent            = false;

                f_p_mhc_test_common_interface_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
                MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                             Mod_ID_Change_flag,
                                                             0u,                /* Last section number */
                                                             NULL,
                                                             &f_p_mhc_test_common_interface_ac_data->section_data[0],
                                                             &f_p_mhc_test_common_interface_ac_data->section_size);

                /* Register user SFM request filter callback */
                MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_common_interface_SfmUserRequestHandler);
            }

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                          &session_handle,
                                                          &session_info);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_Set_Session_Handle(session_handle);

                MHC_TEST_LOG_TRACE(("In fun MHC_Client_Session_With_ACflag MHC_API_SESSION_CreateSession Success"));
                if (true == Set_ACflag)
                {
                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                                   "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                    if (MHC_API_EVENT_SESSION_AC_ACQUIRED == event_received)
                    {
                        return_status = MHC_API_STATUS_OK;
                    }
                    else
                    {
                        MHC_LOG_ERROR(("Event received: 0x%08X, Expected(MHC_API_EVENT_SESSION_AC_ACQUIRED): 0x%08X",
                                       event_received,
                                       MHC_API_EVENT_SESSION_AC_ACQUIRED));
                        return_status = MHC_API_STATUS_NOT_OK;
                    }
                }
                else
                {
                    return_status = MHC_API_STATUS_OK;
                }
            }
            else
            {
                MHC_TEST_LOG_TRACE(("In fun MHC_Client_Session_With_ACflag MHC_API_SESSION_CreateSession failed"));
            }

            if (true == Set_ACflag)
            {
                /* Unregister SFM user request callback */
                MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_common_interface_SfmUserRequestHandler);
            }
        }
        else
        {
            MHC_TEST_LOG_TRACE(("In fun MHC_Client_Session_With_ACflag MHC_API_CLIENT_CreateClient failed"));
            return_status = MHC_API_STATUS_NOT_OK;
        }

        if (true == Set_ACflag)
        {
            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                           f_p_mhc_test_common_interface_ac_data);
        }
    } while (0);

    if (MHC_API_STATUS_OK != return_status)
    {
        if (MHC_API_INVALID_HANDLE != session_handle)
        {
            if (MHC_API_STATUS_OK == MHC_API_SESSION_DestroySession(session_handle))
            {
                MHC_Set_Session_Handle(MHC_API_INVALID_HANDLE);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(3000u,
                                                                               "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
                if (MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS == event_received)
                {
                    MHC_TEST_LOG_TRACE(("Destroyed session handle on test failure"));
                }
            }
        }
        if (MHC_API_INVALID_HANDLE != client_handle)
        {
            if (MHC_API_STATUS_OK == MHC_API_CLIENT_DestroyClient(client_handle))
            {
                MHC_Set_Client_Handle(MHC_API_INVALID_HANDLE);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(2000u,
                                                                              "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
                if (MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS == event_received)
                {
                    MHC_TEST_LOG_TRACE(("Destroyed client handle on test failure"));
                }
            }
        }
    }
    MHC_LOG_ERROR(("End of fun:-MHC_Client_Session_With_ACflag retval= 0x%X",return_status));
    return return_status;
}

/******************************************************************************
 *    Function Name : MHC_Client_Session_Cleanup
 *****************************************************************************/
 /*!
 *    \brief      This function destroys the session and then client.
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
MHC_API_STATUS MHC_Client_Session_Cleanup(void)
{
    MHC_API_STATUS return_status,final_ret_status = MHC_API_STATUS_OK;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("MHC_Client_Session_Cleanup");

    MHC_Get_Session_Handle(&session_handle);
    MHC_LOG_ERROR(("Destroying session handle 0x%08X", session_handle));

    return_status = MHC_API_SESSION_DestroySession(session_handle);
    if (MHC_API_STATUS_OK !=  return_status)
    {
        MHC_TEST_LOG_TRACE(("in Fun:-MHC_Client_Session_Cleanup:- MHC_API_SESSION_DestroySession failed"));
        final_ret_status = MHC_API_STATUS_NOT_OK;
    }
    else
    {
        MHC_TEST_LOG_TRACE(("in Fun:-MHC_Client_Session_Cleanup:- MHC_API_SESSION_DestroySession passed"));
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
        if (MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS != event_received)
        {
            MHC_TEST_LOG_TRACE(("in Fun:-MHC_Client_Session_Cleanup:-failed to get the event MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS"));
            final_ret_status = MHC_API_STATUS_NOT_OK;
        }
        else
        {
            MHC_TEST_LOG_TRACE(("in Fun:-MHC_Client_Session_Cleanup:-Got the event MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS"));
        }
    }
    MHC_TEST_LOG_TRACE(("cleanup done:session:ret:0x%08X 0x%08X 0x%08X",return_status,session_handle,event_received));

    MHC_Get_Client_Handle(&client_handle);
    return_status = MHC_API_CLIENT_DestroyClient(client_handle);
    MHC_TEST_LOG_TRACE(("MHC_API_CLIENT_DestroyClient ret_status:0x%08X",return_status));
    if (MHC_API_STATUS_OK !=  return_status)
    {
        MHC_TEST_LOG_TRACE(("in Fun:-MHC_Client_Session_Cleanup:- MHC_API_CLIENT_DestroyClient failed"));
        final_ret_status = MHC_API_STATUS_NOT_OK;
    }
    else
    {
        MHC_TEST_LOG_TRACE(("in Fun:-MHC_Client_Session_Cleanup:- MHC_API_CLIENT_DestroyClient passed"));
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        if (MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS != event_received)
        {
            MHC_TEST_LOG_TRACE(("in Fun:-MHC_Client_Session_Cleanup:- failed to get the event MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS"));
            final_ret_status = MHC_API_STATUS_NOT_OK;
        }
        else
        {
            MHC_TEST_LOG_TRACE(("in Fun:-MHC_Client_Session_Cleanup:- Got the event MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS"));
        }
    }
    MHC_TEST_LOG_TRACE(("clean up return status:0x%08X",final_ret_status));
    return final_ret_status;
}

/******************************************************************************
 *    Function Name : MHC_Delete_Module
 *****************************************************************************/
 /*!
 *    \brief      This function deletes the opened module.
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
MHC_API_STATUS MHC_Delete_Module(MHC_API_HANDLE module_handle)
{
    MHC_API_STATUS return_status;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("MHC_Delete_Module");
    do
    {
        return_status = MHC_API_MODULE_DeleteModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS);
    } while(false);

    return return_status;
}

/*
 * Extend to customize module params like
 * version, last_section_no, block size
 */
MHC_API_STATUS MHC_Open_ModuleByNameEx(
        MHC_API_HANDLE *module_handle,
        uint16_t    application_id,
        uint16_t    module_id,
        uint8_t     version_number,
        uint32_t    last_section_number,
        uint16_t    section_block_size)
{
    MHC_API_STATUS              return_status;
    MHC_API_HANDLE              session_handle;
    MHC_API_EVENT               event_received;
    uint32_t                    total_sections;
    USHORT                      timeout;

    MHC_LOG_FN_ENTRY("MHC_Open_ModuleByNameEx");
    do
    {
        MHC_Get_Session_Handle(&session_handle);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_common_interface_section_data);
        if (NULL == f_p_mhc_test_common_interface_section_data)
        {
            MHC_LOG_ERROR(("Failed to get module buffer"));
            CU_FAIL("Failed to get module buffer");
            break;
        }

        /* Register user SFM request filter callback */
        f_mhc_test_common_interface_ac_sent      = true;
        f_mhc_test_common_interface_sec_number   = 0u;

        /* Create section data to be sent through user request handler */
        MHC_MOCK_MODULE_CreateSectionData(application_id,
                                          module_id,
                                          0xA5u,
                                          NULL,
                                          version_number,
                                          last_section_number,
                                          section_block_size,
                                          (section_block_size/2u),
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_common_interface_section_data[0],
                                          &total_sections);

        f_mhc_test_common_interface_max_sections = total_sections;
        timeout = (total_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_common_interface_SfmUserRequestHandler);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);
        if (MHC_API_EVENT_MODULE_OPENED != event_received)
        {
            return_status = MHC_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = MHC_API_STATUS_OK;
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_common_interface_section_data);

        /* Section transfer completed */
        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_common_interface_SfmUserRequestHandler);
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}



/******************************************************************************
 *    Function Name : MHC_Open_ModuleByName
 *****************************************************************************/
 /*!
 *    \brief      This function first opens the module by name. And then it will pump the
 *                  relavent MHC sections via mock to check MHC event for successful module open.
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
MHC_API_STATUS MHC_Open_ModuleByName(MHC_API_HANDLE *module_handle)
{
    MHC_API_STATUS              return_status;

    /* default values - to make current test cases happy! */
    uint16_t    application_id = 1;
    uint16_t    module_id = 11;
    uint8_t     version_number = 5;
    uint32_t    last_section_number = 5;
    uint16_t    section_block_size = 2048;

    return_status = MHC_Open_ModuleByNameEx(
                module_handle,
                application_id,
                module_id,
                version_number,
                last_section_number,
                section_block_size);

    return return_status;
}

/** @link MHC_TEST_COMMON_INTERFACE_Init() MHC_TEST_COMMON_INTERFACE_Init() @endlink */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_Init(void)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_Init");

    f_mhc_test_common_interface_module_event_sem = OSSemCreate(0);
    if (f_mhc_test_common_interface_module_event_sem == NULL)
    {
        MHC_LOG_ERROR(("Failed to create semaphore (f_mhc_test_common_interface_event_sem)"));
    }
    else if (NULL == (f_mhc_test_common_interface_session_event_sem = OSSemCreate(0)))
    {
        MHC_LOG_ERROR(("Failed to create session event semaphore"));
    }
    else if (NULL == (f_mhc_test_common_interface_client_event_sem = OSSemCreate(0)))
    {
        MHC_LOG_ERROR(("Failed to create client event semaphore"));
    }
    else if (MHC_API_STATUS_OK != MHC_API_Listener_Register(MHC_test_common_interface_SystemCallback))
    {
        MHC_LOG_ERROR(("Callback registration for system events failed"));
    }
    else
    {
        f_mhc_test_common_interface_sys_event_sem = OSSemCreate(0);
        if (NULL == f_mhc_test_common_interface_sys_event_sem)
        {
            MHC_LOG_ERROR(("Failed to create semaphore for system events"));
        }
        else
        {
            status = MHC_API_STATUS_OK;
        }
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/** @link MHC_TEST_COMMON_INTERFACE_Term() MHC_TEST_COMMON_INTERFACE_Term() @endlink */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_Term(void)
{
    MHC_API_STATUS status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_Term");

    MHC_LOG_FN_EXITX(status);
    return status;
}

/** @link MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent() MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent() @endlink */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent(void)
{
    MHC_API_STATUS  status = MHC_API_STATUS_OK;
    UBYTE           err;

    MHC_LOG_FN_ENTRY("MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent");

    /* Wait infinitely for getting MC stop acknowledgment */
    OSSemPend(f_mhc_test_common_interface_sys_event_sem, 0u, &err);
    if (0 != err)
    {
        MHC_LOG_ERROR(("Failed waiting for MC stop notification"));
        status = MHC_API_STATUS_NOT_OK;
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}
