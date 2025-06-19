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
*  File Name           :  TriggerHandlerUT21.c                                 *
*  Author              :  Praveen P. S.                                    *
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

/* 
   EMM data Details - 
     action_type(1b), syntax_version(1b), fileversion(4b), girgit_action(1b), update_mode(1b),
     syntax_version(1b), project_type(1b), Project ID(4b),  project Version(4b), Theme ID(4b),
     Resolution modified(2b), start time(4b), end time(4b), locator.mode(1b), service_id(2b),
     transport_stream_id(2b), original_network_id(2b) 

     girgit_action         - LOAD_DU/REMOVE_DU/LOAD_THEME/REMOVE_THEME
     update_mode           - FORCE/SNOOZE/STANDBY
     project_type          -  BASE/DU/THEME/ODU
     Resolution_modified   - NONE/640X480P/720X480I/720X480P/720X576I/720X576P/1280X720P/1920X1080I/MAX_RESOLUTIONS
     locate_mode           - BAT/NIT/SERVICE_REF/URI_REF
*/

UBYTE emmCount21 = 0;
	UBYTE      LoadDU_21[] =   {   0x93, 0x32, 0x00, 0x00,   /* action_type,  size,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x14,   /* fileversion        */
						        0x00, 0x00,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x02,   /* cfg version */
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
								0x00, 0xA1, 0x17          /* original_network_id, urilen */
						     };

	UBYTE      removeDU_21[] = {   0x93, 0x32, 0x00, 0x00,   /* action_type,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x15,   /* fileversion         */
						        0x01, 0x00,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x02,   /* cfg version */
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
								0x00, 0xA1, 0x17          /* original_network_id, urilen */
						     };

GiM_STATUS TRIGGERHANDLERUT_sendLoadDU21(void);
GiM_STATUS TRIGGERHANDLERUT_sendRemoveDU21(void);
static GiM_STATUS TRIGGERHANDLERUT_uninit(ULONG);

GiM_STATUS TRIGGERHANDLER_callback_load21(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS  status      = GiM_ERROR;
	ULONG       client_id   = 0;
	UBYTE       list_size   = 0;

    if((E_GiM_TRIGGER_ACTION_DU == trigger_action) && (NULL != trigger_control))
	{
		status = TRIGGERHANDLER_UpdateConfigData(trigger_control->control.emm_trigger.control.skin_control.cfg_version,GIRGIT_ACTION_LOAD_DU,TRUE);
		status |= TRIGGERHANDLERUT_sendRemoveDU21();
	}
	else
	{
		status = TRIGGERHANDLERUT_uninit(client_id);
	}
	return status;
}

GiM_STATUS TRIGGERHANDLER_callback_remove21(_in_ E_GiM_TRIGGER_ACTION trigger_action, 
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS status           = GiM_ERROR;
	ULONG      client_id        = 0;

	if((E_GiM_TRIGGER_ACTION_DU == trigger_action) && (NULL != trigger_control))
	{
		status = TRIGGERHANDLERUT_uninit(client_id);
	}
	return status;
}

GiM_STATUS
TRIGGERHANDLERUT_TestCase21()
{
	GiM_STATUS  status      = GiM_ERROR;
	ULONG       client_id   = 0;
    USHORT     test_case_status = GiM_TEST_CASE_FAIL;

	GiM_DBG(("TRIGGERHANDLERUT_TestCase21"));
	status  = TRIGGERHANDLER_Init();
	status |= TRIGGERHANDLER_RegisterClient(&client_id);
	status |= TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_load21, E_GiM_TRIGGER_ACTION_DU);
  
    if(status == GiM_OK)
    {
	    status = TRIGGERHANDLERUT_sendLoadDU21();
        if(status == GiM_OK)
        {
	        test_case_status = GiM_TEST_CASE_PASS;
        }
    }
	GiM_DBG(("TRIGGERHANDLERUT_TestCase21 Return status::0x%x",test_case_status));
    return test_case_status;
}

GiM_STATUS TRIGGERHANDLERUT_sendLoadDU21()
{
    GiM_STATUS status           = GiM_ERROR;
	ULONG       client_id  = 0;

    status = TRIGGERHANDLER_HandleGirgitEMM((void *)LoadDU_21);
	if(GiM_ERROR == status)
	{
		status = TRIGGERHANDLERUT_uninit(client_id);
	}
    return status;
}

GiM_STATUS TRIGGERHANDLERUT_sendRemoveDU21()
{
    GiM_STATUS status           = GiM_ERROR;
	ULONG       client_id  = 0;

    
	status  = TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_remove21, E_GiM_TRIGGER_ACTION_DU);
    status |= TRIGGERHANDLER_HandleGirgitEMM((void *)removeDU_21);
	if(GiM_ERROR == status)
	{
		status = TRIGGERHANDLERUT_uninit(client_id);
	}
    return status;
}

static GiM_STATUS TRIGGERHANDLERUT_uninit(ULONG client_id)
{
	GiM_STATUS status = GiM_ERROR;

	status = TRIGGERHANDLER_UnRegisterTrigger(E_GiM_TRIGGER_ACTION_DU, client_id);
	status |= TRIGGERHANDLER_UnRegisterClient(client_id);
	TRIGGERHANDLER_UnInit();

	return status;
}
