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
*  File Name           :  NS_tms_test_suite.c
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
#include "tms.h"
#include "tms_internal.h"
#include "netutils.h"


/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global static varaibles
 ****************************************************************************/
extern uint8_t  f_ns_logging_id;

CU_TestInfo f_ns_tms_test_suite[] = {
    {"01 - TMS - IP change", Test_01_01_tms_ipChange},
    {"02 - TMS - Create Account", Test_01_02_tms_createAccount},
    CU_TEST_INFO_NULL
};

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static int init_ns_tms_test_suite(void);
static int clean_ns_tms_test_suite(void);
static void Test_NS_tms_MSG_EVENT_LISTENER_CB( void *event_msg, uint32_t  msg_size,
                                            uint32_t  prv_data );

/*****************************************************************************
 Function definitions
 ****************************************************************************/
static int init_ns_tms_test_suite(void)
{
    uint32_t event = TMS_EVENT_INIT;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE]={0};

    TMS_Init();
    Test_InitStateHandler(event,(uint8_t *)pl);
    return 0;
}

static int clean_ns_tms_test_suite(void)
{
    return 0;
}

CU_SuiteInfo* get_ns_tms_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[NS : tms]", init_ns_tms_test_suite, clean_ns_tms_test_suite, f_ns_tms_test_suite};
    return &this_suit_info;
}

void Test_01_01_tms_ipChange(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    uint32_t event = TMS_EVENT_NW_UPDATE;
    TMS_MESSAGE message={0};

	message.prv_data = NU_IP_EV_IPADDR_NEW_IP;

    if (!SYSTEM_STATUS_IS_OK(status = Test_RunningStateHandler(event,(uint8_t *)&message)))
    {
        CU_FAIL("Failed to handle IP change");
    }

    return;
}

void Test_01_02_tms_createAccount(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    TMS_LOGIN_ENTRY tmslogin = {0};

    if (!SYSTEM_STATUS_IS_OK(status = TMS_CreateAccount(DEVICE_TYPE_NONE,&tmslogin)))
    {
        CU_FAIL("Failed to create account for Device type none");
    }

    if (!SYSTEM_STATUS_IS_OK(status = TMS_CreateAccount(DEVICE_TYPE_STB,&tmslogin)))
    {
        CU_FAIL("Failed to create account for STB");
    }
    return;
}

