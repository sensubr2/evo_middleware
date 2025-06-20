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
*  File Name           :  persistencetheme_testcase3.c                                 *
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


/* Load a new Theme and persist, while quering should have the list with new Theme */

static GIRGIT_CONTROL *f_girgit_control    = NULL;
static BOOLEAN        isThemeLoaded        = FALSE;
static BOOLEAN        isResourcePoolReady  = FALSE;
static ULONG           f_update_id;

static GiM_STATUS persistence_controller_status_cb(_in_ PERSISTENCE_NOTIFICATION event,
		    										     _in_ ULONG payload)
{
	PERSISTENCE_SKIN_LIST *skin_list = NULL;

	GiM_STATUS			  status     = GiM_ERROR;
	ULONG count = 0;
    BOOLEAN found = FALSE;

	switch (event)
	{
	case PERSISTENCE_NOTIFY_INIT_DONE:
		status = (GiM_STATUS) payload;
		if (GiM_OK == status)
		{
			PERSISTENCECONTROLLER_GetListOfUpdates();
		}
		else
		{
			Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_3, GiM_TEST_CASE_FAIL);
		}
		break;

	case PERSISTENCE_NOTIFY_LIST_DONE:
		if (0 != payload)
		{
			skin_list = (PERSISTENCE_SKIN_LIST *)payload;

			/* Check if persisted skin present */
			for (count = 0; count < skin_list->no_of_control; count++)
            {
				if ((f_girgit_control[count].control.skin_control.project_info.project_type ==
						skin_list->control_list[count].control.skin_control.project_info.project_type)&&
                    (f_girgit_control[count].control.skin_control.project_info.skin_id ==
						skin_list->control_list[count].control.skin_control.project_info.skin_id) &&
						(f_girgit_control[count].control.skin_control.girgit_action ==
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
		    Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_3, GiM_TEST_CASE_FAIL);
        }
		break;
	default:
		break;
	}

	return GiM_OK;
}

static GiM_STATUS
	getGirgitControl(THEME_CATALOG_CONTROL *theme_catalog_control, GIRGIT_CONTROL *girgit_control)
{
	GiM_STATUS status = GiM_ERROR;
	UBYTE      th_num = 0;
	if((NULL != theme_catalog_control) && (NULL != girgit_control))
	{
		status = GiM_Malloc((sizeof(GIRGIT_CONTROL)*(theme_catalog_control->num_themes)), &f_girgit_control);
		if(GiM_OK == status)
		{
			for(th_num = 0; th_num < theme_catalog_control->num_themes; th_num++)
			{
				if(th_num == 0)
				{
					girgit_control->type = GIRGIT_CONTROL_SKIN;
					status = GiM_MemCpy(&(girgit_control->control.skin_control),
										&(theme_catalog_control->theme_info[th_num].skin_control),
										sizeof(SKIN_CONTROL));
				}
				f_girgit_control[th_num].type = GIRGIT_CONTROL_SKIN;
				status = GiM_MemCpy(&(f_girgit_control[th_num].control.skin_control),
					                &(theme_catalog_control->theme_info[th_num].skin_control),
									sizeof(SKIN_CONTROL));
			}
		}
	}
	return status;
}

static GiM_STATUS
    GirgitThemeCatalogHandler_TestCase3(ULONG loader_handle, int loaderAction, int catalogStatus, int numOfThemes)
{
	GiM_STATUS               status                  = GiM_ERROR;
	THEME_CATALOG_CONTROL   *theme_catalog_control   = NULL;
	GIRGIT_CONTROL           girgit_control           = {0};
	GiM_LOADER              *loader             = NULL;

	status = GiM_Malloc((numOfThemes * sizeof(THEME_CATALOG_CONTROL)), &theme_catalog_control);
	if((GiM_OK == status) && (NULL != theme_catalog_control))
	{
		status = UPDATEMANAGER_GetThemeCatalog((void *)theme_catalog_control);
		if(GiM_OK == status)
		{
			status = getGirgitControl(theme_catalog_control, &girgit_control);
			if(GiM_OK == status)
			{
				status = LOADERFACTORY_CreateLoader(LOADER_SKIN,&girgit_control, &loader);
				if((GiM_OK == status) && (NULL != loader))
				{
                    f_update_id = loader->loader_handle;
					status = GiMAPIGirgitManagerLoadUpdate(loader->loader_handle);
					if(GiM_ERROR == status)
					{
						Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_3, GiM_TEST_CASE_FAIL);
					}
				}
			}
		}

	}
	return status;
}


static void girgitSkinLoaderstatushandler_TestCase3(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status)
{
	GiM_STATUS       ret_status         = GiM_ERROR;
	GiM_LOADER      *loader             = NULL;
	GIRGIT_CONTROL girgit_control		= {0};
	static UBYTE     current_status     = FALSE;

	if((TRUE == isResourcePoolReady) && (GiM_OK == status))
	{
		if(FALSE == current_status)
		{
			status = LOADERFACTORY_CreateLoader(LOADER_THEME_CATALOG,&girgit_control, &loader);
			if((GiM_OK == status) && (loader != NULL))
			{
				current_status = TRUE;
				status = GiMAPIGirgitManagerLoadUpdate(loader->loader_handle);
				if(GiM_ERROR == status)
				{
					Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_3, GiM_TEST_CASE_FAIL);
				}
			}
		}
		else if (isThemeLoaded == FALSE)
		{
            isThemeLoaded = TRUE;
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
				Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_3, GiM_TEST_CASE_FAIL);
			}
		}
        else
        {
            Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_3, GiM_TEST_CASE_PASS);
        }
	}
}

static void
girgitResourcePoolHandler_TestCase3(_in_ int resPoolStatus)
{
	isResourcePoolReady = FALSE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
		isResourcePoolReady = TRUE;
	}
}

STATUS PersistenceTheme_TestCase3()
{
	GiM_STATUS             status      = GiM_ERROR;
	ULONG                  file_handle = 0;
    RESOURCE_POOL_HANDLE   resource_pool_handle;

	GiM_DBG(("PersistenceTheme_TestCase3"));
    GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(girgitResourcePoolHandler_TestCase3);
	GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(girgitSkinLoaderstatushandler_TestCase3);
	GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(GirgitThemeCatalogHandler_TestCase3);

	status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);
	if(status == GiM_OK)
	{
		girgitResourcePoolHandler_TestCase3(GIRGIT_RP_READY);
		girgitSkinLoaderstatushandler_TestCase3(123, 0, GiM_OK);
	}

	status = 50000;

	GiM_DBG(("PersistenceTheme_TestCase3 Return_status:: 0x%x",status));
	return status;
	
}






