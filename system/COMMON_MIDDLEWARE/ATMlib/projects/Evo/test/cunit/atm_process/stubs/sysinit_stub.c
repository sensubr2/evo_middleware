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
#include "atm_test_common.h"
#include "atm_test_debug.h"

ATM_TEST_DEFINE_LOGGING_ID

SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChanged(SYSINIT_ComponentHandle componentHandle, 
												 SYSINIT_API_RunLevelNotification newRunLevel)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SYSINIT_API_NotifyRunLevelChanged)
	SYSTEM_STATUS stat = SYSINIT_STATUS_OK;
	stat = ATM_TEST_SYSTEMITC_API_PostEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		(void*)&newRunLevel, sizeof(newRunLevel));
	
	if (SYSTEM_STATUS_IS_OK(stat)) {
		ATM_TEST_LOG_REPORT_1("notified switch to runlevel %d", newRunLevel);
    stat = SYSINIT_STATUS_OK;
	}
	else {
		ATM_TEST_LOG_ERROR_1("ASSERT: ATM_TEST_SYSTEMITC_API_PostEvent failed; new_run_level: %d ", newRunLevel);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
SYSINIT_STATUS SYSINIT_API_ACTION_AddInterface(SYSINIT_ComponentHandle componentHandle,
											   SYSINIT_API_ACTION_REQUEST actionInterface)
{
	return SYSINIT_STATUS_OK;
}

/*---------------------------------------------------------------------------*/							
SYSINIT_STATUS SYSINIT_API_ACTION_RemoveInterface(SYSINIT_ComponentHandle componentHandle)
{
	return SYSINIT_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChangeFailure(SYSINIT_ComponentHandle componentHandle,
                                                       SYSINIT_API_RunLevelNotification attemptedRunLevel,
                                                       SYSTEM_EXCEPTION_Type reason)
{
	return SYSINIT_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSINIT_STATUS SYSINIT_API_ACTION_Param_GetDeviceHandle( SYSINIT_API_ACTION_PARAM_HANDLE paramHandle,
                                                         SYSTEMCOMMON_DEVICE_HANDLE * pDeviceHandle )
{
	return SYSINIT_STATUS_OK;
}

/*---------------------------------------------------------------------------*/			
SYSINIT_STATUS SYSINIT_API_ACTION_RequestCompleted( SYSINIT_ComponentHandle componentHandle,
                                                    SYSINIT_API_ACTION_REQUEST_HANDLE requestHandle,
                                                    SYSTEM_EXCEPTION_Type sysException )
{
	return SYSINIT_STATUS_OK;
}

SYSTEM_STATUS SYSINIT_API_GetVersionInformationString (const char *inputRequest,
                                                        SYSTEMSTRING_Handle *outputHandle)
{
	SYSTEM_STATUS status = SYSINIT_STATUS_NOT_OK;
	
	status = SYSTEMSTRING_Create((const uint8_t *)"A",
			(uint8_t)1U,
			SYSTEMSTRING_ENCODING_ISO_6937_DVB,
			SYSTEMLANG_ISO639_any,
			true,
			outputHandle);
	
	return SYSINIT_STATUS_OK;
}


