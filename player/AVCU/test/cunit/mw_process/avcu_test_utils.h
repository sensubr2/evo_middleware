/*
    Copyright (c) Cisco 2015

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/


#ifndef _AVCU_TEST_UTILS_H_
#define _AVCU_TEST_UTILS_H_

#include "avcu_test_common.h"
#include "avcu_api.h"

SYSTEM_STATUS avcuTest_GetFrame (AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_FRAME *frame);
SYSTEM_STATUS avcuTest_AdvanceFrame (AVCU_API_CONTEXT_HANDLE contextHandle);

#endif
