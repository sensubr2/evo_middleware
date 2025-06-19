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
*  File Name           :  TriggerHandlerUT9.c                                 *
*  Author              :  Praveen P Sabade                                    *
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
#include "girgitconfig.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "resourcepool.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"
#include "girgitparser.h"

#include "api_ffs.h"
#include "triggerhandlerUT.h"


GiM_STATUS sendLoadDU6(void);
GiM_STATUS sendRemoveDU6(void);

GiM_STATUS TRIGGERHANDLER_callback_load6(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS status = GiM_ERROR;
	
	if((E_GiM_TRIGGER_ACTION_DU == trigger_action) && (NULL != trigger_control))
	{
		status = TRIGGERHANDLER_UpdateConfigData(trigger_control->control.emm_trigger.control.skin_control.cfg_version,GIRGIT_ACTION_LOAD_DU,TRUE);
	    status |= sendRemoveDU6();
	}
	return status;
}

GiM_STATUS TRIGGERHANDLER_callback_remove6(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS status           = GiM_ERROR;
	ULONG      client_id        = 0;

	if((E_GiM_TRIGGER_ACTION_DU == trigger_action) && (NULL != trigger_control))
	{
		status = TRIGGERHANDLER_UnRegisterTrigger(E_GiM_TRIGGER_ACTION_DU, client_id);
		status |= TRIGGERHANDLER_UnRegisterClient(client_id);
		TRIGGERHANDLER_UnInit();
	}
	return status;
}

STATUS
    TRIGGERHANDLERUT_TestCase6(void)
{
    GiM_STATUS      status        = GiM_ERROR;
	ULONG           client_id     = 0;
    USHORT      test_case_status = GiM_TEST_CASE_FAIL;

	GiM_DBG(("TRIGGERHANDLERUT_TestCase6"));
	status = TRIGGERHANDLER_Init();
    status |= TRIGGERHANDLER_RegisterClient(&client_id);
	status |= TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_load6, E_GiM_TRIGGER_ACTION_DU);
    if(status == GiM_OK)
    {
	    status = sendLoadDU6();
        if(status == GiM_OK)
        {
	        test_case_status = GiM_TEST_CASE_PASS;
        }
    }
	GiM_DBG(("TRIGGERHANDLERUT_TestCase6 Return status::0x%x",test_case_status));
    return test_case_status;
}

/* Send Load DU EMM */
GiM_STATUS sendLoadDU6()
{
	GiM_STATUS status = GiM_ERROR;
	UBYTE      loadDU[] =   {   0x93, 0x2E, 0x00, 0x00,   /* action_type,  size,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x05,   /* fileversion         */
						        0x00, 0x02,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x03,   /* cfg version */
								0x00, 0x01,				  /* project_info_syntax,  project_type      */
						        0x4D, 0x80, 0xDC, 0x73,   /* Project ID         */
								0x00, 0x00, 0x00, 0xF0,   /* project Version  */
								0x00, 0x00, 0x00, 0x01,   /* Skin ID         */
						        0x00, 0x03,               /* Resolution modified */
						        0x00, 0x00, 0x00, 0x00,   /* start time */
						        0xFF, 0xFF, 0xFF, 0xFF,   /* end time       */
						        0x00, 0x02,               /* locator syntax, locator mode */
								0x00, 0x00, 0x00, 0x00,   /* linkage_id */
						        0x00, 0x18, 0x00, 0x00,   /* service_id, transport_stream_id */
								0x00, 0xA1          /* original_network_id, urilen */
						     };

	/* send Load DU EMM with update mode = STANDBY/REBOOT */
	status = TRIGGERHANDLER_HandleGirgitEMM(loadDU);
    return status;
}

/* Send Remove DU EMM */
GiM_STATUS sendRemoveDU6()
{
	GiM_STATUS status     = GiM_ERROR;
	ULONG client_id = 0;
	UBYTE      removeDU[] = {   0x93, 0x2E, 0x00, 0x00,   /* action_type,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x06,   /* fileversion         */
						        0x01, 0x02,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x03,   /* cfg version */
								0x00, 0x01,				  /* syntax_version,  project_type      */
						        0x4D, 0x80, 0xDC, 0x73,   /* Project ID         */
								0x00, 0x00, 0x00, 0xF0,   /* project Version  */
								0x00, 0x00, 0x00, 0x01,   /* Skin ID         */
						        0x00, 0x03,               /* Resolution modified */
						        0x00, 0x00, 0x00, 0x00,   /* start time */
						        0xFF, 0xFF, 0xFF, 0xFF,   /* end time       */
						        0x00, 0x02,               /* locator syntax, locator mode */
								0x00, 0x00, 0x00, 0x00,   /* linkage_id */
						        0x00, 0x18, 0x00, 0x00,   /* service_id, transport_stream_id */
								0x00, 0xA1          /* original_network_id, urilen */
						     };

	/* send Remove DU EMM with update mode = STANDBY/REBOOT */
	status = TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_remove6, E_GiM_TRIGGER_ACTION_DU);
	status |= TRIGGERHANDLER_HandleGirgitEMM(removeDU);
    return status;
}

