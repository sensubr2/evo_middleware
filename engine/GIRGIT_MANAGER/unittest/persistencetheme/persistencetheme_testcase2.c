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
*  Task/Module Name    :                                      *
*  File Name           :  persistencetheme_testcase2.c                                 *
*  Author              :  Prithvi R                                   *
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
#include "gimutil.h"
#include "gimadapter.h"
#include "girgitconfig.h"
#include "girgitcontrol.h"
#include "girgitparser.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "loaderfactory.h"
#include "triggerhandler.h"
#include "girgitmanager.h"
#include "persistencecontroller.h"
#include "updatemanager.h"
#include "persistencetheme_testcase.h"



/* Load a new DU and persist, while quering should have the list with new DU */

static GIRGIT_CONTROL f_girgit_control    = {{0}};
static BOOLEAN        isResourcePoolReady = FALSE;
static ULONG           f_update_id;
static BOOLEAN isDULoaded   = FALSE;

static void girgitUpdateHandler_TestCase2(_in_ ULONG updateID)
{
	GiM_STATUS status = GiM_ERROR;
    f_update_id = updateID;
    status = GiMAPIGirgitManagerLoadUpdate(updateID);

	if(status == GiM_ERROR)
	{
		Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_2, GiM_TEST_CASE_FAIL);
	}
}

static GiM_STATUS persistence_controller_status_cb(_in_ PERSISTENCE_NOTIFICATION event,
		    										     _in_ ULONG payload)
{
	PERSISTENCE_SKIN_LIST *skin_list = NULL;

	GiM_STATUS					status				= GiM_ERROR;
	ULONG						count				= 0;
    BOOLEAN						found				= FALSE;
	PERSISTENCE_INIT_PAYLOAD	*payload_pointer	= (PERSISTENCE_INIT_PAYLOAD *) payload;
	PERSISTENCE_INIT_PAYLOAD	pay					= *payload_pointer;

	switch (event)
	{
	case PERSISTENCE_NOTIFY_INIT_DONE:
		status = pay.init_status;
		if (GiM_OK == status)
		{
			GiM_DBG(("persistence_controller_status_cb:: PERSISTENCE_NOTIFY_INIT_DONE"));
			PERSISTENCECONTROLLER_GetListOfUpdates();
		}
		else
		{
			Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_2, GiM_TEST_CASE_FAIL);
		}
		break;

	case PERSISTENCE_NOTIFY_LIST_DONE:
		if (0 != payload)
		{
			skin_list = (PERSISTENCE_SKIN_LIST *)payload;

			/* Check if persisted skin present */
			GiM_DBG(("persistence_controller_status_cb:: PERSISTENCE_NOTIFY_LIST_DONE"));
			for (count = 0; count < skin_list->no_of_control; count++)
            {
				
				GiM_DBG(("project_type = 0x%x, 0x%x",f_girgit_control.control.skin_control.project_info.project_type,skin_list->control_list[count].control.skin_control.project_info.project_type));
				GiM_DBG(("skin_id = 0x%x, 0x%x",f_girgit_control.control.skin_control.project_info.skin_id,skin_list->control_list[count].control.skin_control.project_info.skin_id));
				GiM_DBG(("girgit_action = 0x%x, 0x%x",f_girgit_control.control.skin_control.girgit_action,skin_list->control_list[count].control.skin_control.girgit_action));

				if ((f_girgit_control.control.skin_control.project_info.project_type ==
						skin_list->control_list[count].control.skin_control.project_info.project_type)&&
                    (f_girgit_control.control.skin_control.project_info.skin_id ==
						skin_list->control_list[count].control.skin_control.project_info.skin_id) &&
						(f_girgit_control.control.skin_control.girgit_action ==
						skin_list->control_list[count].control.skin_control.girgit_action))
                    {
                        found = TRUE;
                        status = GiMAPIGirgitManagerUnLoadUpdate(f_update_id);
	                    if(status == GiM_ERROR)
	                    {
		                    Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_2, GiM_TEST_CASE_FAIL);
	                    }
                        break;
                    }
             }
		}
        if(found == FALSE)
        {
		    Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_2, GiM_TEST_CASE_FAIL);
        }
		break;

	default:
		break;
	}

	return GiM_OK;
}


static void girgitResourcePoolHandler_TestCase2(_in_ int resPoolStatus)
{
	isResourcePoolReady = FALSE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
		isResourcePoolReady = TRUE;
	}
}

static void girgitSkinLoaderstatushandler_TestCase2(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status)
{
	GiM_STATUS       ret_status         = GiM_ERROR;
	GiM_LOADER      *loader             = NULL;
	static ULONG     file_version       = 0x00030200;
	static UBYTE     current_status     = FALSE;
	UBYTE           *emm_data           = NULL;
	ULONG            emm_data_size;

	if((TRUE == isResourcePoolReady) && ((GiM_OK == status) || (LOADER_STATE_SUCCESS == status)))
	{
		if(FALSE == current_status)
		{
			GiM_DBG(("girgitSkinLoaderstatushandler_TestCase2::Posting EMM"));
			GiMUT_getControlFileData(&emm_data, &emm_data_size);
			GiMUT_getEMMData(GIRGIT_ACTION_LOAD_DU, SKIN_BASE_DU, file_version, emm_data);
			if(GiM_OK == (status = GIRGITPARSER_ParseControlContent(emm_data+sizeof(USHORT), emm_data_size-sizeof(UBYTE), &f_girgit_control)))
			{
				current_status = TRUE;
				status = GiM_SendSelfEvent(GiM_EV_GIRGIT_EMM, emm_data, emm_data_size);
				status = GiM_Free(&emm_data);
			}
		}
		else if(isDULoaded == FALSE)
        {
            isDULoaded = TRUE;
			GiM_DBG(("girgitSkinLoaderstatushandler_TestCase2::Persistence Controller Init"));
			if (GiM_ASYNCHRONOUS != PERSISTENCECONTROLLER_Init(persistence_controller_status_cb))
			{
				ret_status = GiM_ERROR;
			}
			else
			{
				ret_status = GiM_OK;
			}

			if (GiM_ERROR == ret_status)
			{
				Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_2, GiM_TEST_CASE_FAIL);
			}
		}
        else
        {
            Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_2, GiM_TEST_CASE_PASS);
        }
	}
}

STATUS PersistenceTheme_TestCase2()
{
	GiM_STATUS             status      = GiM_ERROR;
	ULONG                  file_handle = 0;
    RESOURCE_POOL_HANDLE   resource_pool_handle;
	
	GiM_DBG(("PersistenceTheme_TestCase2"));
	/* Delete the catalog.bin file, this file stores the skin info */
    GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(girgitResourcePoolHandler_TestCase2);
	GiMAPIGirgitManagerRegisterGirgitUpdateHandler(girgitUpdateHandler_TestCase2);
	GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(girgitSkinLoaderstatushandler_TestCase2);

	status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);
	if(status == GiM_OK)
	{
		girgitResourcePoolHandler_TestCase2(GIRGIT_RP_READY);
		girgitSkinLoaderstatushandler_TestCase2(123, 0, GiM_OK);
	}

	status = 60000;
	
	GiM_DBG(("PersistenceTheme_TestCase2 Return_status:: 0x%x",status));
	return status;
}
