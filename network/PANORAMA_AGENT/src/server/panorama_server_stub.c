/*
Copyright (c) NDS Limited 2005-2008

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <string.h>
#include "panorama_agent.h"
#include "sysinit_api.h"

SYSTEM_STATUS PANORAMA_AGENT_GetVersionString(char *pStaticVersionString)
{
	strcpy(pStaticVersionString, "PANORAMA_AGENT_STUB");
	return PANORAMA_AGENT_STATUS_OK;
}

SYSINIT_STATUS PANORAMA_AGENT_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle)
{
	SYSINIT_API_RunLevelNotification rln;

	switch( newstate )
	{
	case SYSINIT_RunLevelRequestInitialise:
		rln = SYSINIT_API_RunLevelNotificationInitialised;
		break;
	case SYSINIT_RunLevelRequestPrepare:
		rln = SYSINIT_API_RunLevelNotificationPrepared;
		break;
	case SYSINIT_RunLevelRequestActive:
		rln = SYSINIT_API_RunLevelNotificationActive;
		break;
	case SYSINIT_RunLevelRequestPVR:
		rln = SYSINIT_API_RunLevelNotificationPVR;
		break;
	case SYSINIT_RunLevelRequestStandby:
		rln = SYSINIT_API_RunLevelNotificationStandby;
		break;
	case SYSINIT_RunLevelRequestShutdown:
		rln = SYSINIT_API_RunLevelNotificationShutdown;
		break;
	default:
		rln = SYSINIT_API_RunLevelNotificationUndef;
		break;
	}

	return SYSINIT_API_NotifyRunLevelChanged( handle, rln );
}

