/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iris-sdk
*  Task/Module Name    :  iris-test-framework
*  File Name           :  iris-test-framework-stub.c
*  Originated          :
*  Description         :
*
******************************************************************************/

#include "iris-test-framework.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

void IRIS_TEST_FRAMEWORK_SendMessage(IRIS_TEST_FW_MSG event_msg)
{

}

#ifdef ENABLE_IRIS_TEST_FRAMEWORK
bool IRIS_TEST_FRAMEWORK_IsServiceRunning(void)
{
    return true;
}

void IRIS_TEST_FRAMEWORK_GetDeviceEventMsg(E_IRIS_TEST_FW_DEVICE_EVENT event, uint32_t msg_length, char* msg)
{

}

void IRIS_TEST_FRAMEWORK_ResetTestData(void)
{

}

void IRIS_TEST_FRAMEWORK_RegisterMWProbeMsgCb(IRIS_TEST_FRAMEWORK_ProbeMsgListener mw_probe_cb)
{

}

void IRIS_TEST_FRAMEWORK_UnRegisterMWProbeMsgCb(void)
{

}
#endif /* ENABLE_IRIS_TEST_FRAMEWORK */