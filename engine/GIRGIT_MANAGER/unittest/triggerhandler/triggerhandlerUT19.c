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
*  File Name           :  TriggerHandlerUT19.c                                *
*  Author              :  Praveen P Sabade                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Duplcate DU EMM test                                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

/* ************************************ *
 *                      INCLUDE FILES                      *
* ************************************* */ 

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

GiM_STATUS sendLoadDUEMM19(void);
GiM_STATUS sendRemoveDUEMM19(void);
static GiM_STATUS GetPendingTrigger(UBYTE *);

GiM_STATUS TRIGGERHANDLER_callback_load19(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS  status     = GiM_ERROR;
	ULONG       client_id  = 0;
	UBYTE       list_size  = 0;
	
	if((E_GiM_TRIGGER_ACTION_DU == trigger_action) && (NULL != trigger_control))
	{
		status = GetPendingTrigger(&list_size);
		if((GiM_OK == status) && (list_size != 0))
		{
			status = TRIGGERHANDLER_UpdateConfigData(trigger_control->control.emm_trigger.control.skin_control.cfg_version,GIRGIT_ACTION_LOAD_DU,TRUE);
			status |= sendLoadDUEMM19();
		}		
	}
	return status;
}

GiM_STATUS TRIGGERHANDLER_callback_remove19(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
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

/* Test case - send EMM with smaller fileversion */
STATUS
TRIGGERHANDLERUT_TestCase19()
{
	GiM_STATUS  status      = GiM_ERROR;
	ULONG       client_id   = 0;
    USHORT      test_case_status = GiM_TEST_CASE_FAIL;

	status  = TRIGGERHANDLER_Init();
	status |= TRIGGERHANDLER_RegisterClient(&client_id);
	status |= TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_load19, E_GiM_TRIGGER_ACTION_DU);
   if(status == GiM_OK)
    {
	    status = sendLoadDUEMM19();
        if(status == GiM_OK)
        {
	        test_case_status = GiM_TEST_CASE_PASS;
        }
    }
    return test_case_status;
}

GiM_STATUS sendLoadDUEMM19(void)
{
	GiM_STATUS    status           = GiM_ERROR;
	ULONG         client_id        = 0;
    static UBYTE  emmCount19 = 0;
	UBYTE      loadDU19[] =   {   0x93, 0x32, 0x00, 0x00,   /* action_type,  size,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x07,   /* fileversion (lesser)        */
						        0x00, 0x00,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x01,   /* cfg version */
								0x00, 0x01,				  /* project_info_syntax,  project_type      */
						        0x4D, 0x80, 0xDC, 0x73,   /* Project ID         */
								0x00, 0x00, 0x00, 0xF0,   /* project Version  */
								0x00, 0x00, 0x00, 0x01,   /* Skin ID         */
						        0x00, 0x05,               /* Resolution modified */
						        0x00, 0x00, 0x00, 0x00,   /* start time */
						        0xFF, 0xFF, 0xFF, 0xFF,   /* end time       */
						        0x00, 0x02,               /* locator syntax, locator mode */
								0x00, 0x00, 0x00, 0x00,   /* linkage_id */
						        0x00, 0x18, 0x00, 0x00,   /* service_id, transport_stream_id */
								0x00, 0xA1, 0x17          /* original_network_id, urilen */
						     };
	if(emmCount19 == 0)
	{
        emmCount19++;
		status = TRIGGERHANDLER_HandleGirgitEMM((void *)loadDU19);
	}
	else
	{
	    status = TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_remove19, E_GiM_TRIGGER_ACTION_DU);
		status |= TRIGGERHANDLER_HandleGirgitEMM((void *)loadDU19);
		if(GiM_ERROR == status)
		{
			status = sendRemoveDUEMM19();
		}
	}
    return status;
}

GiM_STATUS sendRemoveDUEMM19(void)
{
	GiM_STATUS  status           = GiM_ERROR;
	ULONG       client_id        = 0;
	UBYTE      removeDU19[] = {   0x93, 0x32, 0x00, 0x00,   /* action_type,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x00,   /* fileversion         */
						        0x01, 0x00,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x01,   /* cfg version */
								0x00, 0x01,				  /* syntax_version,  project_type      */
						        0x4D, 0x80, 0xDC, 0x73,   /* Project ID         */
								0x00, 0x00, 0x00, 0xF0,   /* project Version  */
								0x00, 0x00, 0x00, 0x01,   /* Skin ID         */
						        0x00, 0x05,               /* Resolution modified */
						        0x00, 0x00, 0x00, 0x00,   /* start time */
						        0xFF, 0xFF, 0xFF, 0xFF,   /* end time       */
						        0x00, 0x02,               /* locator syntax, locator mode */
								0x00, 0x00, 0x00, 0x00,   /* linkage_id */
						        0x00, 0x18, 0x00, 0x00,   /* service_id, transport_stream_id */
								0x00, 0xA1, 0x17          /* original_network_id, urilen */
						     };
	status = TRIGGERHANDLER_HandleGirgitEMM((void *)removeDU19);
    return status;
}

static 
GiM_STATUS GetPendingTrigger(UBYTE *list_size)
{
        GiM_STATUS           status              = GiM_ERROR;
        ULONG                client_id           = -1;
        TRIGGER_CONTROL      *trigger_control    = NULL;
		E_GiM_TRIGGER_ACTION trigger_action      = E_GiM_TRIGGER_ACTION_DU;
	    
        /* Need to send EMM here */
        TRIGGERHANDLER_GetNumberOfPendingUpdates(client_id, trigger_action, list_size);

        if (0 != list_size)
        {
            status = GiM_Malloc(((*list_size) * sizeof(TRIGGER_CONTROL)), &trigger_control);

            if((GiM_OK == status) && (NULL != trigger_control))
            {
                /* Get pending trigger -one trigger */
                status = TRIGGERHANDLER_GetPendingTrigger(client_id,
                            E_GiM_TRIGGER_ACTION_DU | E_GiM_TRIGGER_ACTION_THEME, trigger_control, list_size);
            }
        }
		return status;
}
