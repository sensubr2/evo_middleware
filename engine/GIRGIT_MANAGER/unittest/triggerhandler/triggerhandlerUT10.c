/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :  Trigger Handler                                     *
*  File Name           :  TriggerHandlerUT10.c                                *
*  Author              :  Gokulakrishnan R                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#include "gimtypes.h"
#include "gimadapter.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "resourcepool.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"

#include "triggerhandlerUT.h"

GiM_STATUS TRIGGERHANDLER_callback_load10(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	return GiM_OK;
}

STATUS
    TRIGGERHANDLERUT_TestCase10(void)
{
    GiM_STATUS      status      = GiM_ERROR;
    ULONG       client_id   = -1;
    GIRGIT_URI  uri         = {0};
	UBYTE       uriString[] = "GirgitManager";
	USHORT test_case_status  = GiM_TEST_CASE_FAIL;

	GiM_DBG(("TRIGGERHANDLERUT_TestCase10"));
	status = GiM_StrLen(uriString, (USHORT *)&uri.uriLen);
	status |= GiM_Malloc(uri.uriLen, (void **)&(uri.URI));
	if(GiM_OK == status)
	{
		GiM_StrCpy(uri.URI, uriString);
	}
	status = TRIGGERHANDLER_Init();
    status |= TRIGGERHANDLER_RegisterClient(&client_id);
	status |= TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_load10, E_GiM_TRIGGER_ACTION_THEME);
    status |= TRIGGERHANDLER_HandleGirgitURL(&uri);
	
	status = GiM_Free((void **)&uri.URI);
    if(status == GiM_OK)
    {
        test_case_status = GiM_TEST_CASE_PASS;
    }

	status = TRIGGERHANDLER_UnRegisterTrigger(E_GiM_TRIGGER_ACTION_DU, client_id);
	status |= TRIGGERHANDLER_UnRegisterClient(client_id);
	GiM_DBG(("TRIGGERHANDLERUT_TestCase10 Return status::0x%x",test_case_status));
    return test_case_status;
}

