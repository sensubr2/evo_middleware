/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : core-xcon-resmon-mock.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*
*  Description      : Mock Implementation of CORE svm_xcon_resmon.h functions
*                     used by IRIS-IMPL
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library includes */
#include <sys/time.h>               /* For 'struct timezone' and 'struct timeval */

/* General includes for Evo middleware*/
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "service_common.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "xtvtypes.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "coredbg.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "apicontext.h"
#include "context.h"
#include "intevent.h"
#include "dvb.h"
#include "apisienq.h"
#include "sienq.h"
#include "svmcmpnt.h"
#include "svmxconn.h"
#include "coretask.h"

/* CORE includes */
// #include "rtc.h"
#include "svm_xcon_resmon.h"

/* CMCF includes */
#include "systemitc_api.h"

#include "core-xcon-resmon-mock.h"

#include "iris-impl-test-suite.h"
#include "iris-impl-test-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

typedef enum _E_CORE_XCON_MOCK_TEST_EVENT
{
    E_CORE_XCON_MOCK_TEST_EVENT_NONE = 0,
    E_CORE_XCON_MOCK_TEST_EVENT_SCD_CONFIGURE,
    E_CORE_XCON_MOCK_TEST_EVENT_SCD_RUNNING,
    E_CORE_XCON_MOCK_TEST_EVENT_SCD_STOP,
    E_CORE_XCON_MOCK_TEST_EVENT_SCD_FREE,
    E_CORE_XCON_MOCK_TEST_EVENT_LAST
} E_CORE_XCON_MOCK_TEST_EVENT;

typedef struct
{
    E_CORE_XCON_MOCK_TEST_EVENT type;
} CORE_XCON_MOCK_TEST_EVENT;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
const CLIENT_HANDLER_LIST Client_SVM_XCON_RESMON = {0};

static SVM_XCON_RESMON_HANDLE f_resmon_handle;
static SVM_XCON_RESMON_EVENT_CB f_resmon_notify_cb;

static ULONG f_actual_num_opportunities = 0;
static SVM_XCON_RESMON_OPPORTUNITY* f_p_xcon_opportunities = NULL;

static NOTIFICATION_CLIENT_LIST f_xcon_notif_cli_list;
static XCONNECTION f_current_xconn = XCONNECTION_INVALID;
static XCONN_CONNECT_RESULT f_xcon_connect_result = XCONN_CONNECT_RESULT_OKAY;

static SYSTEMITC_API_QUEUE f_dai_mwif_mock_test_queue;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void DaiMwIfMock_PostEvent(E_CORE_XCON_MOCK_TEST_EVENT cdi_mock_test_event_type);
static IRIS_IMPL_STATUS DaiMwIfMock_VerifyNoScdXconnectionCalls(void);

static int32_t GetTestEventTimeout(void);

/* ========================================================================= */
/*                   IRIS-WRAPPER GLOBAL API FUNCTIONS                       */
/* ========================================================================= */

/*============================================================================*/
STATUS SVM_XCON_RESMON_AddMonitor(SVM_XCON_RESMON_MONITOR_PARAMS *p_monitor_params,
                                  SVM_XCON_RESMON_EVENT_CB event_listener,
                                  SVM_XCON_RESMON_HANDLE *p_resmon_handle)
{
    SVM_XCON_RESMON_EVENT resmon_event;

    f_resmon_handle = 1;
    *p_resmon_handle = f_resmon_handle;
    f_resmon_notify_cb = event_listener;

    resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_OPPORTUNITIES_UPDATED;
    f_resmon_notify_cb(*p_resmon_handle, &resmon_event);

    return OK;
}

/*============================================================================*/
STATUS SVM_XCON_RESMON_GetOpportunities(SVM_XCON_RESMON_HANDLE resmon_handle,
                                        ULONG max_entries,
                                        SVM_XCON_RESMON_OPPORTUNITY *p_xcon_opportunities,
                                        ULONG *p_actual_entries)
{
    int loop_idx = 0;

    *p_actual_entries = f_actual_num_opportunities;

    for (loop_idx = 0; loop_idx < f_actual_num_opportunities; loop_idx++)
    {
        p_xcon_opportunities[loop_idx].strategy = f_p_xcon_opportunities[loop_idx].strategy;
        p_xcon_opportunities[loop_idx].service_ref.original_network_id =
                            f_p_xcon_opportunities[loop_idx].service_ref.original_network_id;
        p_xcon_opportunities[loop_idx].service_ref.transport_stream_id =
                            f_p_xcon_opportunities[loop_idx].service_ref.transport_stream_id;
        p_xcon_opportunities[loop_idx].service_ref.service_id =
                            f_p_xcon_opportunities[loop_idx].service_ref.service_id;
        p_xcon_opportunities[loop_idx].sharing_xconnection =
                            f_p_xcon_opportunities[loop_idx].sharing_xconnection;
        p_xcon_opportunities[loop_idx].sharing_xcon_type =
                            f_p_xcon_opportunities[loop_idx].sharing_xcon_type;
    }

    return OK;
}

/*============================================================================*/
STATUS SVM_XCON_RESMON_RemoveMonitor(SVM_XCON_RESMON_HANDLE resmon_handle)
{
    return OK;
}

/*============================================================================*/
XSTATUS XMW_LOCATOR_MakeEvent(XBOOL valid_event_id,
                              MW_EVENT_REF mw_event_ref,
                              XLOCATOR *dvb_event_ref)
{
    return XSTATUS_OK;
}

/*============================================================================*/
XSTATUS XMW_LOCATOR_MakeNull(_out_ XLOCATOR *pNull_locator)
{
    return XSTATUS_OK;
}

/*============================================================================*/
XSTATUS CORE_CONN_Configure(XCONNID                  conn_id,
                            const XLOCATOR           *src_cfg,
                            const XLOCATOR           *dest_cfg,
                            XCONNECTION              *new_connection,
                            XCONNECTION              existing_connection,
                            XRESOURCE_TYPE           resource_to_share,
                            NOTIFICATION_CLIENT_LIST *client_list)
{
    UBYTE idx;

    f_xcon_notif_cli_list = *client_list;
    static XCONNECTION f_xcon_static_counter = 3;
    f_current_xconn = f_xcon_static_counter++;
    *new_connection = f_current_xconn;

    DaiMwIfMock_PostEvent(E_CORE_XCON_MOCK_TEST_EVENT_SCD_CONFIGURE);

    for(idx = 0u; idx < f_xcon_notif_cli_list.num_clients; idx++)
    {
        if(NULL != (f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_connected)(
                                                                    *new_connection, f_xcon_connect_result);
        }
    }

    return XSTATUS_ASYNCHRONOUS;
}

/*============================================================================*/
XSTATUS XMW_CONN_Run(XCONNECTION xconnection)
{
    UBYTE idx;

    DaiMwIfMock_PostEvent(E_CORE_XCON_MOCK_TEST_EVENT_SCD_RUNNING);

    for(idx = 0; idx < f_xcon_notif_cli_list.num_clients; idx++)
    {
        if(NULL != (f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_running))
        {
            (void)(*f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_running)(
                                                                    xconnection, XCONN_RUN_RESULT_OKAY);
        }
    }

    return XSTATUS_ASYNCHRONOUS;
}

/*============================================================================*/
XSTATUS XMW_CONN_Stop(XCONNECTION xconnection, XSTOP_MODE stop_mode)
{
    UBYTE idx;

    DaiMwIfMock_PostEvent(E_CORE_XCON_MOCK_TEST_EVENT_SCD_STOP);

    for(idx = 0; idx < f_xcon_notif_cli_list.num_clients; idx++)
    {
        if(NULL != (f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_stopped))
        {
            (void)(*f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_stopped)(
                                                                    xconnection, XCONN_STOP_RESULT_OKAY);
        }
    }

    return XSTATUS_ASYNCHRONOUS;
}

/*============================================================================*/
XSTATUS XMW_CONN_FreeConn(XCONNECTION xconnection)
{
    UBYTE idx;

    DaiMwIfMock_PostEvent(E_CORE_XCON_MOCK_TEST_EVENT_SCD_FREE);

    for(idx = 0; idx < f_xcon_notif_cli_list.num_clients; idx++)
    {
        if(NULL != (f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_disconnected))
        {
            (void)(*f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_disconnected)(
                                                                    xconnection, XCONN_DISCONNECT_RESULT_OKAY);
        }
    }

    return XSTATUS_ASYNCHRONOUS;
}


/* ========================================================================= */
/*                         MOCK CONTROL FUNCTIONS                            */
/* ========================================================================= */

/*============================================================================*/
void CORE_XCON_MOCK_TriggerResmonRelease()
{
    SVM_XCON_RESMON_EVENT resmon_event;

    resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE;
    resmon_event.payload.xconnection = f_current_xconn;
    f_resmon_notify_cb(f_resmon_handle, &resmon_event);
}

/*============================================================================*/
void CORE_XCON_MOCK_TriggerResmonOpportunity()
{
    SVM_XCON_RESMON_EVENT resmon_event;

    resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_OPPORTUNITIES_UPDATED;
    f_resmon_notify_cb(f_resmon_handle, &resmon_event);
}

/*============================================================================*/
void CORE_XCON_MOCK_SetConnectResult(XCONN_CONNECT_RESULT reason)
{
    f_xcon_connect_result = reason;
}

/*============================================================================*/
void CORE_XCON_MOCK_SetOpportunities(uint32_t num_of_opportunities,
                            SVM_XCON_RESMON_OPPORTUNITY* p_xcon_opportunities)
{
    f_actual_num_opportunities = num_of_opportunities;
    f_p_xcon_opportunities = p_xcon_opportunities;
}

/*============================================================================*/
void CORE_XCON_MOCK_XconNotifyStopped(XCONN_STOP_RESULT stop_result)
{
    UBYTE idx;

    if(f_current_xconn != XCONNECTION_INVALID)
    {
        for(idx = 0; idx < f_xcon_notif_cli_list.num_clients; idx++)
        {
            if(NULL != (f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_stopped))
            {
                (void)(*f_xcon_notif_cli_list.hndlr_list[idx].xconn_notify_handler.xconn_notify_stopped)(
                                                                        f_current_xconn, stop_result);
            }
        }
    }
}

/*============================================================================*/
IRIS_IMPL_STATUS CORE_XCON_MOCK_WaitForScdConfigure(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    uintptr_t event_type;
    CORE_XCON_MOCK_TEST_EVENT cdi_mock_test_event;
    size_t payload_size = sizeof(CORE_XCON_MOCK_TEST_EVENT);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PendEvent(&f_dai_mwif_mock_test_queue,
                                                    GetTestEventTimeout())))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_PendEvent() failed");
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&f_dai_mwif_mock_test_queue,
                                                       &event_type,
                                                       (void*) &cdi_mock_test_event,
                                                       &payload_size)))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_ReadEvent() failed");
    }
    else if (E_CORE_XCON_MOCK_TEST_EVENT_SCD_CONFIGURE!= cdi_mock_test_event.type)
    {
        TEST_LOG_ERROR("Received E_CORE_XCON_MOCK_TEST_EVENT_TYPE %d but expected %d",
                        cdi_mock_test_event.type,
                        E_CORE_XCON_MOCK_TEST_EVENT_SCD_CONFIGURE);
    }
    else
    {
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS CORE_XCON_MOCK_WaitForScdRunning(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    uintptr_t event_type;
    CORE_XCON_MOCK_TEST_EVENT cdi_mock_test_event;
    size_t payload_size = sizeof(CORE_XCON_MOCK_TEST_EVENT);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PendEvent(&f_dai_mwif_mock_test_queue,
                                                    GetTestEventTimeout())))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_PendEvent() failed");
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&f_dai_mwif_mock_test_queue,
                                                       &event_type,
                                                       (void*) &cdi_mock_test_event,
                                                       &payload_size)))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_ReadEvent() failed");
    }
    else if (E_CORE_XCON_MOCK_TEST_EVENT_SCD_RUNNING != cdi_mock_test_event.type)
    {
        TEST_LOG_ERROR("Received E_CORE_XCON_MOCK_TEST_EVENT_TYPE %d but expected %d",
                        cdi_mock_test_event.type,
                        E_CORE_XCON_MOCK_TEST_EVENT_SCD_RUNNING);
    }
    else
    {
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS CORE_XCON_MOCK_WaitForScdStop(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    uintptr_t event_type;
    CORE_XCON_MOCK_TEST_EVENT cdi_mock_test_event;
    size_t payload_size = sizeof(CORE_XCON_MOCK_TEST_EVENT);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PendEvent(&f_dai_mwif_mock_test_queue,
                                                    GetTestEventTimeout())))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_PendEvent() failed");
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&f_dai_mwif_mock_test_queue,
                                                        &event_type,
                                                        (void*) &cdi_mock_test_event,
                                                        &payload_size)))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_ReadEvent() failed");
    }
    else if (E_CORE_XCON_MOCK_TEST_EVENT_SCD_STOP != cdi_mock_test_event.type)
    {
        TEST_LOG_ERROR("Received E_CORE_XCON_MOCK_TEST_EVENT_TYPE %d but expected %d",
                        cdi_mock_test_event.type,
                        E_CORE_XCON_MOCK_TEST_EVENT_SCD_STOP);
    }
    else
    {
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS CORE_XCON_MOCK_WaitForScdFree(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    uintptr_t event_type;
    CORE_XCON_MOCK_TEST_EVENT cdi_mock_test_event;
    size_t payload_size = sizeof(CORE_XCON_MOCK_TEST_EVENT);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PendEvent(&f_dai_mwif_mock_test_queue,
                                                    GetTestEventTimeout())))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_PendEvent() failed");
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&f_dai_mwif_mock_test_queue,
                                                       &event_type,
                                                       (void*) &cdi_mock_test_event,
                                                       &payload_size)))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_ReadEvent() failed");
    }
    else if (E_CORE_XCON_MOCK_TEST_EVENT_SCD_FREE != cdi_mock_test_event.type)
    {
        TEST_LOG_ERROR("Received E_CORE_XCON_MOCK_TEST_EVENT_TYPE %d but expected %d",
                        cdi_mock_test_event.type,
                        E_CORE_XCON_MOCK_TEST_EVENT_SCD_FREE);
    }
    else
    {
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS CORE_XCON_MOCK_Init(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&f_dai_mwif_mock_test_queue)))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_CreateEventQueue() failed");
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS CORE_XCON_MOCK_Term(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    ret_stat = DaiMwIfMock_VerifyNoScdXconnectionCalls();
    if (!SYSTEM_STATUS_IS_OK(ret_stat))
    {
        TEST_LOG_ERROR("DaiMwIfMock_VerifyNoScdXconnectionCalls() FAILED");
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_DeleteEventQueue(&f_dai_mwif_mock_test_queue)))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_DeleteEventQueue() failed");
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    return ret_stat;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static int32_t GetTestEventTimeout(void)
{
    if (TEST_IsDebuggerAttached())
    {
        return SYSTEMITC_API_PEND_FOREVER;
    }
    else
    {
        return TEST_EVENT_WAIT_TIMEOUT_MS;
    }
}

/*---------------------------------------------------------------------------*/
static void DaiMwIfMock_PostEvent(E_CORE_XCON_MOCK_TEST_EVENT cdi_mock_test_event_type)
{
    CORE_XCON_MOCK_TEST_EVENT cdi_mock_test_event;

    cdi_mock_test_event.type = cdi_mock_test_event_type;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PostEvent(&f_dai_mwif_mock_test_queue, cdi_mock_test_event.type,
                                                  &cdi_mock_test_event, sizeof(cdi_mock_test_event))))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_PostEvent() failed");
    }
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS DaiMwIfMock_VerifyNoScdXconnectionCalls(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    SYSTEM_STATUS call_stat = SYSTEMITC_NOT_OK;
    uintptr_t event_type;
    CORE_XCON_MOCK_TEST_EVENT cdi_mock_test_event = {0};
    size_t payload_size = sizeof(CORE_XCON_MOCK_TEST_EVENT);
    uint32_t timeout_ms = 0u;

    /* If there are any events not processed by test, return ERROR */
    while (TRUE)
    {
        call_stat = SYSTEMITC_API_PendEvent(&f_dai_mwif_mock_test_queue, timeout_ms);
        if (SYSTEM_STATUS_IS_OK(call_stat))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;

            call_stat = SYSTEMITC_API_ReadEvent(&f_dai_mwif_mock_test_queue, &event_type,
                                         &cdi_mock_test_event, &payload_size);
            if (!SYSTEM_STATUS_IS_OK(call_stat))
            {
                TEST_LOG_ERROR("SYSTEMITC_API_ReadEvent() FAILED, status 0x%08X", call_stat);
            }
            else
            {
                TEST_LOG_ERROR("Unprocessed event of type %d", cdi_mock_test_event.type);
            }
        }
        else
        {
            if (SYSTEMITC_TIMEOUT != call_stat)
            {
                TEST_LOG_ERROR("SYSTEMITC_API_PendEvent() FAILED, status 0x%08X", call_stat);
                ret_stat = IRIS_IMPL_STATUS_FAILED;
            }

            break;
        }
    }

    return ret_stat;
}

