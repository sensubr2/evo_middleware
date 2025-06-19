/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Notification Service
*  Task/Module Name    :
*  File Name           :  NS_Client.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Nov 27 2013 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include "ns_test_internal.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

#define SEND_NOTIFICATION_AFTER_MS  (10*1000)
#define CONFILCT_TEST_STRING        "Hi !!!!!This is Test PPS event string"
#define CA_OSD4_MSG                 "4"
#define CA_OSD_CLEAR_MSG            "0"

typedef enum
{
    TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST_HANDLE_ID,
    TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS_HANDLE_ID,
    TMS_MSG_TARGET_ID_PVR_UPDATE_HANDLE_ID,

    TMS_MSG_TARGET_ID_CONFLICT_BOOKING_TUNER_HANDLE_ID,
    TMS_MSG_TARGET_ID_CONFLICT_BOOKING_DISK_HANDLE_ID,
    TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER_HANDLE_ID,
    TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK_HANDLE_ID,

    TMS_MSG_TARGET_ID_SETTINGS_UPDATE_FAVORITES_HANDLE_ID,
    TMS_MSG_TARGET_ID_SETTINGS_UPDATE_BLOCKED_HANDLE_ID,

    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM_HANDLE_ID,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST_HANDLE_ID,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK_HANDLE_ID,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_LOCKED_RECORDING_HANDLE_ID,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_LOCKED_SERVICE_HANDLE_ID,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_LOCKED_RATING_HANDLE_ID,
    TMS_MSG_TARGET_ID_MAX_HANDLE_ID,
}TMS_MSG_TARGET_HANDLE_ID_ENUM;

/*****************************************************************************
 Global varaibles
 ****************************************************************************/
extern uint8_t  f_ns_logging_id;

bool isSignalLockMsgReceived = FALSE;
bool isSignalLostMsgReceived = FALSE;
bool isServiceListUpdateMsgReceived  = FALSE;
bool isScheduleListUpdateMsgReceived  = FALSE;
bool isPFUpdateMsgReceived  = FALSE;
bool isNetworkStatusMsgReceived  = FALSE;
bool isCaMsgReceived  = FALSE;
bool isItvTriggerRecieved = FALSE;

uint32_t test_privdata  = FALSE;
CU_TestInfo ns_api_test_suites[] = {
        {"01 - NS - Signal Lock Event", Test_01_01_NS_API_SignalLockEvent},
        {"02 - NS - Signal Lost Event", Test_01_02_NS_API_SignalLostEvent},
        {"03 - NS - ServiceList Update Event", Test_01_03_NS_API_ServiceListUpdateEvent},
        {"04 - NS - ScheduleList Update Event", Test_01_04_NS_API_ScheduleListUpdateEvent},
        {"05 - NS - PF Update Event", Test_01_05_NS_API_PFUpdateEvent},
        {"06 - NS - Network Status Event", Test_01_06_NS_API_NetworkStatusEvent},
        {"07 - NS - CA Status Event", Test_01_07_NS_API_CaStatusEvent},
        {"08 - NS - ITV trigger event", Test_01_01_NS_API_ITVTriggerEvent},
        CU_TEST_INFO_NULL
    };

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static int init_ns_test_suite(void);
static int clean_ns_test_suite(void);
static void Test_NS_MSG_EVENT_LISTENER_CB( void *event_msg, uint32_t  msg_size,
                                            uint32_t  prv_data );


/*****************************************************************************
 Function definitions
 ****************************************************************************/
static int init_ns_test_suite(void)
{
    return 0;
}

static int clean_ns_test_suite(void)
{
    return 0;
}

CU_SuiteInfo * get_ns_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[NS : API]", init_ns_test_suite, clean_ns_test_suite, ns_api_test_suites};
    return &this_suit_info;
}

void Test_01_01_NS_API_SignalLockEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xFFEE;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    /* Validate input/ output parameters */
    /* Register with NULL Callback. This should not pass*/
    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK,
                                       NULL, prv_data,
                                        &listener_h );
    if(status == NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Input param validation is not taken care(CB as NULL)");
    }

    /* Register with NULL Listener. This should not pass*/
    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK,
                                       Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                        NULL );
    if(status == NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Input param validation is not taken care(Handle as NULL)");
    }

    /* Trigger Signal lock event without registering. This should not pass */
    NS_TestUtil_SendSignalLockEvent();
    sleep(2);
    if(isSignalLockMsgReceived == TRUE)
    {
        CU_FAIL("Event received to callback without registering");
    }

    /* Register with valid params */
    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK,
                                       Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                        &listener_h );
    if(status != NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
    }
    else
    {
        isSignalLockMsgReceived = FALSE;
        /* Trigger Signal lock event */
        NS_TestUtil_SendSignalLockEvent();
        sleep(2);
        if(isSignalLockMsgReceived == FALSE)
        {
            CU_FAIL("Event not received to Client");
        }

        status = APINSUnRegsiterEventListener(listener_h);
        if(status != NS_STATUS_OK)
        {
            CU_FAIL("APINSUnRegsiterEventListener UT Failed !!!! Reason: Valid handle passed and returns NOT OK...Expected as OK");
        }
    }

    return;
}

void Test_01_02_NS_API_SignalLostEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xAABB;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST,
                                       Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                        &listener_h );
    if(status != NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
    }

    else
    {
        /* Trigger Signal lost event */
        NS_TestUtil_SendSignalLostEvent();
        sleep(2);
        if(isSignalLostMsgReceived == FALSE)
        {
            CU_FAIL("Event not received to Client");
        }

        /* Check the private data reacevied in the callback */
        if(test_privdata != 0xAABB)
        {
            CU_FAIL("Invalid private data received in event callback");
        }

        status = APINSUnRegsiterEventListener(listener_h);
        if(status != NS_STATUS_OK)
        {
            CU_FAIL("APINSUnRegsiterEventListener UT Failed !!!! Reason: Valid handle passed and returns NOT OK...Expected as OK");
        }
    }
    return;
}

void Test_01_03_NS_API_ServiceListUpdateEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xFFEE;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST,
                                   Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                    &listener_h );
    if(status != NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
    }
    else
    {
        /* Trigger Service List Update event*/
        NS_TestUtil_SendServiceListUpdate();
        sleep(2);
        if (isServiceListUpdateMsgReceived == FALSE)
        {
            CU_FAIL("Event not received to Client");
        }

        status = APINSUnRegsiterEventListener(listener_h);
        if(status != NS_STATUS_OK)
        {
            CU_FAIL("APINSUnRegsiterEventListener UT Failed !!!! Reason: Valid handle passed and returns NOT OK...Expected as OK");
        }
    }
    return;
}

void Test_01_04_NS_API_ScheduleListUpdateEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xFFEE;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS,
                                   Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                    &listener_h );
    if(status != NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
    }
    else
    {
        /* Trigger Schedule List Update event*/
        NS_TestUtil_SendScheduleListUpdate();
        sleep(2);
        if (isScheduleListUpdateMsgReceived == FALSE)
        {
            CU_FAIL("Event not received to Client");
        }

        status = APINSUnRegsiterEventListener(listener_h);
        if(status != NS_STATUS_OK)
        {
            CU_FAIL("APINSUnRegsiterEventListener UT Failed !!!! Reason: Valid handle passed and returns NOT OK...Expected as OK");
        }
    }
    return;
}

void Test_01_05_NS_API_PFUpdateEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xFFEE;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM,
                                   Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                    &listener_h );
    if(status != NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
    }
    else
    {
        /* Trigger PF Update event*/
        NS_TestUtil_SendPFUpdate();
        sleep(2);
        if (isPFUpdateMsgReceived == FALSE)
        {
            CU_FAIL("Event not received to Client");
        }

        status = APINSUnRegsiterEventListener(listener_h);
        if(status != NS_STATUS_OK)
        {
            CU_FAIL("APINSUnRegsiterEventListener UT Failed !!!! Reason: Valid handle passed and returns NOT OK...Expected as OK");
        }
    }
    return;
}

void Test_01_06_NS_API_NetworkStatusEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xFFEE;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_NETWORK_STATUS,
                                   Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                    &listener_h );
    if(status != NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
    }
    else
    {
        /* Trigger Network Connected event*/
        NS_TestUtil_SendNetworkConnectedEvent();
        sleep(2);
        if (isNetworkStatusMsgReceived == FALSE)
        {
            CU_FAIL("Event not received to Client");
        }

        isNetworkStatusMsgReceived = FALSE;
        /* Trigger Network Not Connected event*/
        NS_TestUtil_SendNetworkNotConnectedEvent();
        sleep(2);
        if (isNetworkStatusMsgReceived == FALSE)
        {
            CU_FAIL("Event not received to Client");
        }

        status = APINSUnRegsiterEventListener(listener_h);
        if(status != NS_STATUS_OK)
        {
            CU_FAIL("APINSUnRegsiterEventListener UT Failed !!!! Reason: Valid handle passed and returns NOT OK...Expected as OK");
        }
    }
    return;
}

void Test_01_07_NS_API_CaStatusEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xFFEE;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE,
                                   Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                    &listener_h);
    if(status != NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
    }
    else
    {
        /* Trigger CA status OSD 4 event*/
        NS_TestUtil_SendCaStatusOSD4Event();
        sleep(2);
        if (isCaMsgReceived == FALSE)
        {
            CU_FAIL("CA OSD4 message not received to Client");
        }

        isCaMsgReceived = FALSE;
        /* Trigger CA clear message*/
        NS_TestUtil_SendCaStatusClearEvent();
        sleep(2);
        if (isCaMsgReceived == FALSE)
        {
            CU_FAIL("CA clear message not received to Client");
        }

        status = APINSUnRegsiterEventListener(listener_h);
        if(status != NS_STATUS_OK)
        {
            CU_FAIL("APINSUnRegsiterEventListener UT Failed !!!! Reason: Valid handle passed and returns NOT OK...Expected as OK");
        }
    }
    return;
}

void Test_01_01_NS_API_ITVTriggerEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xFFEE;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_INTERACTIVE_FILE_AVAILABLE,
                                         Test_NS_MSG_EVENT_LISTENER_CB, prv_data,
                                         &listener_h);
    if(status != NS_STATUS_OK)
        {
            CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
        }
    else
        {
            /* Trigger CA status OSD 4 event*/
            NS_TestUtil_SendItvTriggerEvent();
            sleep(2);
            if (isItvTriggerRecieved == FALSE)
            {
                CU_FAIL("CA OSD4 message not received to Client");
            }

            isItvTriggerRecieved = FALSE;

            /*unregister the test listner*/
            status = APINSUnRegsiterEventListener(listener_h);
            {
                CU_FAIL("APINSUnRegsiterEventListener UT Failed !!!! Reason: Valid handle passed and returns NOT OK...Expected as OK");
            }
        }
}

static void Test_NS_MSG_EVENT_LISTENER_CB( void *event_msg, uint32_t  msg_size,
                                            uint32_t  prv_data )
{
    NS_EVENT_NOTIFY_PAYLOAD *event = (NS_EVENT_NOTIFY_PAYLOAD *)event_msg;

    NS_DBG_FN_ENTRY("Test_NS_MSG_EVENT_LISTENER_CB");

    NS_DBG_INFO(("Test_NS_MSG_EVENT_LISTENER_CB Entered"));

    NS_DBG_RESULTS(("\n##############################################################"));
    NS_DBG_RESULTS(("Function ID => %d ",event->function_id));
    NS_DBG_RESULTS(("Private data=> 0x%X ", prv_data ));
    NS_DBG_RESULTS(("Message buffer size => %d", event->buffer_size ));
    NS_DBG_RESULTS(("Message buffer => %s", event->buffer ));

    switch(event->function_id)
    {
        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK:
            isSignalLockMsgReceived = TRUE;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK Received"));
        break;

        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST:
            isSignalLostMsgReceived = TRUE;
            test_privdata = prv_data;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST Received"));
        break;

        case TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST:
            isServiceListUpdateMsgReceived = TRUE;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST Received"));
            break;

        case TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS:
            isScheduleListUpdateMsgReceived = TRUE;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS Received"));
            break;

        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM:
            isPFUpdateMsgReceived = TRUE;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM Received"));
            break;

        case TMS_MSG_TARGET_ID_NETWORK_STATUS:
            isNetworkStatusMsgReceived = TRUE;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_NETWORK_STATUS Received"));
            break;

        case TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE:
            isCaMsgReceived = TRUE;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE Received"));
            break;

        case TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE:
            isItvTriggerRecieved = TRUE;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE Received"));
            break;
        default:
            NS_DBG_RESULTS(("Unknown Event Received"));
            break;
    }
    NS_DBG_RESULTS(("##############################################################\n\n"));

    return;
}

