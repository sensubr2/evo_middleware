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
*  Project Name        :  NDS Notification Service CUNIT
*  Task/Module Name    :
*  File Name           :  NS_ppm_test_suite.c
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
*  $Revision:   1.0  $$Author:     $$Date:   Mar 08 2014 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/

/* NS Test includes */
#include "ns_test_internal.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global static varaibles
 ****************************************************************************/
extern uint8_t  f_ns_logging_id;

bool isReminderNotificationReceived = FALSE;
CU_TestInfo ns_ppm_test_suite[] = {
        {"01 - NS - Reminder Notification Event", Test_01_01_NS_PPMReminderEvent},
        CU_TEST_INFO_NULL
    };

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static int init_ns_ppm_test_suite(void);
static int clean_ns_ppm_test_suite(void);
static void Test_NS_PPM_MSG_EVENT_LISTENER_CB( void *event_msg, uint32_t  msg_size,
                                            uint32_t  prv_data );

/*****************************************************************************
 Function definitions
 ****************************************************************************/
static int init_ns_ppm_test_suite(void)
{
    return 0;
}

static int clean_ns_ppm_test_suite(void)
{
    return 0;
}

CU_SuiteInfo* get_ns_ppm_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[NS : PPM]", init_ns_ppm_test_suite, clean_ns_ppm_test_suite, ns_ppm_test_suite};
    return &this_suit_info;
}

void Test_01_01_NS_PPMReminderEvent(void)
{
    NS_STATUS status;
    uint32_t prv_data = 0xFFEE;
    NS_MSG_EVENT_LISTENER_H listener_h = {0};

    status = APINSRegsiterEventListener( TMS_MSG_TARGET_ID_REMINDER,
                                       Test_NS_PPM_MSG_EVENT_LISTENER_CB, prv_data,
                                        &listener_h );
    if(status != NS_STATUS_OK)
    {
        CU_FAIL("APINSRegsiterEventListener UT Failed !!!! Reason: Valid Params passed...Check your code");
    }
    else
    {
        /* Trigger Reminder Notification event */
        NS_TestUtil_SendReminderNotification();
        sleep(2);
        if(isReminderNotificationReceived == FALSE)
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

static void Test_NS_PPM_MSG_EVENT_LISTENER_CB( void *event_msg, uint32_t  msg_size,
                                            uint32_t  prv_data )
{
    NS_EVENT_NOTIFY_PAYLOAD *event = (NS_EVENT_NOTIFY_PAYLOAD *)event_msg;

    NS_DBG_FN_ENTRY("Test_NS_PPM_MSG_EVENT_LISTENER_CB");

    NS_DBG_INFO(("Test_NS_PPM_MSG_EVENT_LISTENER_CB Entered"));

    NS_DBG_RESULTS(("\n##############################################################"));
    NS_DBG_RESULTS(("Function ID => %d ",event->function_id));
    NS_DBG_RESULTS(("Private data=> 0x%X ", prv_data ));
    NS_DBG_RESULTS(("Message buffer size => %d", event->buffer_size ));
    NS_DBG_RESULTS(("Message buffer => %s", event->buffer ));

    switch(event->function_id)
    {
        case TMS_MSG_TARGET_ID_REMINDER:
            isReminderNotificationReceived = TRUE;
            NS_DBG_RESULTS(("TMS_MSG_TARGET_ID_REMINDER Received"));
            break;

        default:
            NS_DBG_RESULTS(("Unknown Event Received"));
            break;
    }
    NS_DBG_RESULTS(("##############################################################\n\n"));

    return;
}
