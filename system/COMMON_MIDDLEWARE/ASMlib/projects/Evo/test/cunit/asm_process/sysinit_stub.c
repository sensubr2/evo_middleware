/*
    Copyright (c) NDS Limited 2006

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

#include "sysinit_api.h"
#include "asm_test_common.h"
#include "asm_test_debug.h"

ASM_TEST_DEFINE_LOGGING_ID

SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChanged(SYSINIT_ComponentHandle componentHandle, SYSINIT_API_RunLevelNotification newRunLevel){
	SYSTEM_STATUS stat;
  
  DIAG_DECLARE_FUNCTION("SYSINIT_API_NotifyRunLevelChanged");

	stat = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged_CALLED,
		(void*)&newRunLevel, sizeof(newRunLevel));
	
	if (SYSTEM_STATUS_IS_OK(stat)) {
		ASM_TEST_LOG_LOW_REPORT_1("notified switch to runlevel %d", newRunLevel);
    stat = SYSINIT_STATUS_OK;
	}
	else {
		ASM_TEST_LOG_ERROR_1(" ASM_TEST_SYSTEMITC_API_PostEvent failed; new_run_level: %d", newRunLevel);
	}

	return stat;
}


