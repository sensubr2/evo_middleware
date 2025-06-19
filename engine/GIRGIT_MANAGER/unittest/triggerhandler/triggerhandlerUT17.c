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
*  File Name           :  TriggerHandlerUT17.c                                *
*  Author              :  Praveen P. S.                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  send DU EMM with wrong ThemeID                      *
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
#include "girgitmanager.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"
	
#include "triggerhandlerUT.h"


static GiM_STATUS sendDUEMM17(void);

GiM_STATUS TRIGGERHANDLER_callback_load17(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS status = GiM_ERROR;
	/* This should not be hit in this scenario */
	return status;
}

/* Test case - send EMM for defferent ThemeID */
STATUS
TRIGGERHANDLERUT_TestCase17()
{
	GiM_STATUS  status      = GiM_ERROR;
	ULONG       client_id   = 0;
    USHORT      test_case_status = GiM_TEST_CASE_FAIL;

	GiM_DBG(("TRIGGERHANDLERUT_TestCase17"));
	status  = TRIGGERHANDLER_Init();
	status |= TRIGGERHANDLER_RegisterClient(&client_id);
	status |= TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_load17, E_GiM_TRIGGER_ACTION_DU);
    if(status == GiM_OK)
    {
	    status = sendDUEMM17();
        if(status == GiM_OK)
        {
	        test_case_status = GiM_TEST_CASE_PASS;
        }
    }
	GiM_DBG(("TRIGGERHANDLERUT_TestCase17 Return status::0x%x",test_case_status));
    return test_case_status;
}

static GiM_STATUS sendDUEMM17()
{
	GiM_STATUS      status     = GiM_ERROR;
    ULONG           client_id  = 0;
	UBYTE      loadDU17[] =   {   0x93, 0x32, 0x00, 0x00,   /* action_type,  size,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x10,   /* fileversion         */
						        0x00, 0x00,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x01,   /* cfg version */
								0x00, 0x01,				  /* project_info_syntax,  project_type      */
						        0x4D, 0x80, 0xDC, 0x75,   /* Project ID         */
								0x00, 0x00, 0x00, 0xF0,   /* project Version  */
								0x00, 0x00, 0x00, 0x55,   /* Skin ID  (wrong skin ID)       */
						        0x00, 0x03,               /* Resolution modified */
						        0x00, 0x00, 0x00, 0x00,   /* start time */
						        0xFF, 0xFF, 0xFF, 0xFF,   /* end time       */
						        0x00, 0x02,               /* locator syntax, locator mode */
								0x00, 0x00, 0x00, 0x00,   /* linkage_id */
						        0x00, 0x18, 0x00, 0x00,   /* service_id, transport_stream_id */
								0x00, 0xA1, 0x17          /* original_network_id, urilen */
						     };
		
	status = TRIGGERHANDLER_HandleGirgitEMM((void *)loadDU17);
	if(GiM_ERROR == status)
	{
		/* Failure is due to wrong ThemeID */
		status = TRIGGERHANDLER_UnRegisterTrigger(E_GiM_TRIGGER_ACTION_DU, client_id);
		status |= TRIGGERHANDLER_UnRegisterClient(client_id);
		TRIGGERHANDLER_UnInit();
	}
    return status;
}
