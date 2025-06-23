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
*  File Name           :  TriggerHandlerUT22.c                                 *
*  Author              :  Praveen P. Sabade.                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Test Case for DU Diagnostics Data                   *
*                      : - Send DU EMM Notification                           *
*                        - Check the DU Diagnostics Data.                     *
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
#include "girgitconfig.h"
#include "girgitparser.h"
	
#include "triggerhandlerUT.h"


UBYTE load_du_emm_22[] =	{   0x93, 0x2E, 0x00, 0x00,   /* action_type,  size,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x15,   /* fileversion        */
						        0x00, 0x00,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x01,   /* cfg version */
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

UBYTE remove_du_emm_22[] = {	0x93, 0x2E, 0x00, 0x00,   /* action_type,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x16,   /* fileversion         */
						        0x01, 0x00,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x01,   /* cfg version */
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


static GiM_STATUS TRIGGERHANDLERUT_uninit(ULONG client_id);

/* ************************************************************* *
 * ************************************************************* */
static GiM_STATUS
	TRIGGERHANDLERUT_ValidateDUDiagnosticsData(GiM_SKIN_DIAGNOSTICS du_diag_data)
{
	GiM_STATUS     status         = GiM_ERROR;
	GIRGIT_CONTROL girgit_control = {0};

	status = GIRGITPARSER_ParseControlContent(load_du_emm_22+sizeof(USHORT), sizeof(load_du_emm_22)-sizeof(UBYTE), &girgit_control);
	if(GiM_OK == status)
	{
			/* validate DU Diagnostics Data */
			if( (du_diag_data.cfg_ver       != girgit_control.control.skin_control.cfg_version)             ||
				(du_diag_data.girgit_action != girgit_control.control.skin_control.girgit_action)           ||
				//(du_diag_data.curr_update_mode   != girgit_control.control.skin_control.update_mode)             ||
				(du_diag_data.start_time    != girgit_control.control.skin_control.project_info.start_time) ||
				(du_diag_data.end_time      != girgit_control.control.skin_control.project_info.end_time)   //||
				//(du_diag_data.curr_tuning_mode   != girgit_control.control.skin_control.girgit_locator.mode)
			   )
		{
			status = GiM_ERROR;
		}
	}

	return status;
}

/* ************************************************************* *
 * ************************************************************* */
GiM_STATUS
	TRIGGERHANDLER_callback_remove22(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS status = GiM_ERROR;
	ULONG      client_id        = 0;

	if((E_GiM_TRIGGER_ACTION_DU == trigger_action) && (NULL != trigger_control))
	{
		status = TRIGGERHANDLERUT_uninit(client_id);
	}
	return status;
}

/* ************************************************************* *
 * ************************************************************* */
GiM_STATUS 
	TRIGGERHANDLERUT_SendRemoveDUEMM22()
{
	GiM_STATUS status = GiM_ERROR;

	status = TRIGGERHANDLER_HandleGirgitEMM((void *)remove_du_emm_22);

	return status;
}

/* ************************************************************* *
 * ************************************************************* */
GiM_STATUS
	TRIGGERHANDLER_callback_load22(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS			status				= GiM_ERROR;
	ULONG				client_id			= 0;
	UBYTE				list_size			= 0;
	GiM_SKIN_DIAGNOSTICS	du_diag_data		= {0};
    USHORT				test_case_status	= GiM_TEST_CASE_FAIL;

	if((E_GiM_TRIGGER_ACTION_DU == trigger_action) && (NULL != trigger_control))
	{
		status = UPDATEMANAGER_GetSkinDiagnostics((void *)&du_diag_data);
		if(GiM_OK == status)
		{
			status = TRIGGERHANDLER_UpdateConfigData(trigger_control->control.emm_trigger.control.skin_control.cfg_version,GIRGIT_ACTION_LOAD_DU,TRUE);
			if(GiM_OK == status)
			{
				status = UPDATEMANAGER_GetSkinDiagnostics(&du_diag_data);
				if(GiM_OK == status)
				{
					status = TRIGGERHANDLERUT_ValidateDUDiagnosticsData(du_diag_data);
					if(GiM_OK == status)
					{
						test_case_status = GiM_TEST_CASE_PASS;
					}
				}
			}
		}
	}
	else
	{
		status = TRIGGERHANDLERUT_uninit(client_id);
	}

	return test_case_status;
}

/* ************************************************************* *
 * ************************************************************* */
GiM_STATUS 
	TRIGGERHANDLERUT_SendLoadDUEMM22()
{
	GiM_STATUS  status     = GiM_ERROR;

	status = TRIGGERHANDLER_HandleGirgitEMM((void *)load_du_emm_22);

	return status;
}

/* ************************************************************* *
 * ************************************************************* */
GiM_STATUS
	TRIGGERHANDLERUT_TestCase22()
{
	GiM_STATUS  status           = GiM_ERROR;
	ULONG       client_id        = 0;
    USHORT      test_case_status = GiM_TEST_CASE_FAIL;

	GiM_DBG(("TRIGGERHANDLERUT_TestCase22"));
	status  = TRIGGERHANDLER_Init();
	status |= TRIGGERHANDLER_RegisterClient(&client_id);
	status |= TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_load22, E_GiM_TRIGGER_ACTION_DU);

	if(GiM_OK == status)
	{
		status = TRIGGERHANDLERUT_SendLoadDUEMM22();
		if(GiM_OK == status)
		{
	        test_case_status = GiM_TEST_CASE_PASS;
			status |= TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_remove22, E_GiM_TRIGGER_ACTION_DU);
			status = TRIGGERHANDLERUT_SendRemoveDUEMM22();
		}
	}
	GiM_DBG(("TRIGGERHANDLERUT_TestCase22 Return status::0x%x",test_case_status));
	return test_case_status;
}

/* ************************************************************* *
 * ************************************************************* */
static GiM_STATUS TRIGGERHANDLERUT_uninit(ULONG client_id)
{
	GiM_STATUS status = GiM_ERROR;

	status = TRIGGERHANDLER_UnRegisterTrigger(E_GiM_TRIGGER_ACTION_DU, client_id);
	status |= TRIGGERHANDLER_UnRegisterClient(client_id);
	TRIGGERHANDLER_UnInit();

	return status;
}