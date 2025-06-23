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
*  File Name           :  persistencetheme_testcase4.c                                 *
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
#include "themecatalogloader.h"

/* Delete a theme from the list, query should not list the deleted theme */

typedef enum
_E_PC_TEST_CASE_4_STATUS
{
	PC_TEST_CASE_4_STATUS_NONE,
	PC_TEST_CASE_4_STATUS_BASE_LOADED,
	PC_TEST_CASE_4_STATUS_THEME_LOADED,
    PC_TEST_CASE_4_STATUS_THEME_UNLOADED
}E_PC_TEST_CASE_4_STATUS;

static GIRGIT_CONTROL *f_girgit_control     = NULL;
static BOOLEAN         isThemeLoaded        = FALSE;
static BOOLEAN         isResourcePoolReady  = FALSE;

static GiM_STATUS persistence_controller_status_cb(_in_ PERSISTENCE_NOTIFICATION event,
		    										     _in_ ULONG payload)
{
	PERSISTENCE_SKIN_LIST *skin_list = NULL;

	GiM_STATUS			  status     = GiM_ERROR;
	ULONG test_case_status = GiM_TEST_CASE_FAIL;
	ULONG count = 0;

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
			Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
		}
		break;

	case PERSISTENCE_NOTIFY_LIST_DONE:
		if (0 != payload)
		{
			skin_list = (PERSISTENCE_SKIN_LIST *)payload;

			/* Check if persisted skin deleted */
			test_case_status = GiM_TEST_CASE_PASS;
			for (count = 0; count < skin_list->no_of_control; count++)
            {
				if ((f_girgit_control[count].control.skin_control.project_info.project_type ==
						skin_list->control_list[count].control.skin_control.project_info.project_type)&&
                    (f_girgit_control[count].control.skin_control.project_info.skin_id ==
						skin_list->control_list[count].control.skin_control.project_info.skin_id) &&
						(f_girgit_control[count].control.skin_control.girgit_action ==
						skin_list->control_list[count].control.skin_control.girgit_action))
                    {
                        test_case_status = GiM_TEST_CASE_FAIL;
                        break;
                    }
             }
		}
		Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_4, (USHORT) test_case_status);
		break;

	default:
		break;
	}

	return GiM_OK;
}


static GiM_STATUS getGirgitControl(GIRGIT_CONTROL *girgit_control)
{
	GiM_STATUS status = GiM_ERROR;
    ULONG        theme_cat_loader_list[MAX_NUM_THEME_CATALOG_LOADERS] = {GiM_INVALID_HANDLE} ;
    GiM_LOADER  *gim_loader    = NULL;
    THEME_CATALOG_CONTROL* theme_catalog_control = NULL;

	status  = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_THEME_CATALOG,LOADER_STATE_SUCCESS,theme_cat_loader_list);

	status |= LOADERFACTORY_GetLoader(theme_cat_loader_list[0],&gim_loader);

	theme_catalog_control = &(((THEME_CATALOG_LOADER *)(gim_loader->loader))->theme_catalog_control);

	if((NULL != theme_catalog_control) && (NULL != girgit_control))
	{
		girgit_control->type = GIRGIT_CONTROL_SKIN;
		status = GiM_MemCpy(&(girgit_control->control.skin_control), 
			                &(theme_catalog_control->theme_info[0].skin_control), 
							sizeof(SKIN_CONTROL));
	}
	return status;
}

static GiM_STATUS
    GirgitThemeCatalogHandler_TestCase4(ULONG loader_handle, int loaderAction, int catalogStatus, int numOfThemes)
{
	GiM_STATUS               status                  = GiM_ERROR;
	THEME_CATALOG_CONTROL   *theme_catalog_control   = NULL;
	GIRGIT_CONTROL           girgit_control           = {0};
	GiM_LOADER              *loader             = NULL;
	GIRGIT_THEME_CATALOG		theme_catalog			= {0};

	//status = GiM_Malloc((numOfThemes * sizeof(THEME_CATALOG_CONTROL)), &theme_catalog_control);

	theme_catalog.num_themes = numOfThemes;

    status = GiM_Malloc((theme_catalog.num_themes * sizeof(GIRGIT_THEME)), (void**)&(theme_catalog.girgit_themes));
      
	if((GiM_OK == status))
	{	
		status = GiMAPIGirgitManagerGetThemeCatalog(&theme_catalog);

		if(GiM_OK == status)
		{
			status = getGirgitControl(&girgit_control);

			if(GiM_OK == status)
			{
				status = LOADERFACTORY_CreateLoader(LOADER_SKIN,&girgit_control, &loader);
				if((GiM_OK == status) && (NULL != loader))
				{
					if(FALSE == isThemeLoaded)
					{
						//status = GiMAPIGirgitManagerLoadUpdate(loader->loader_handle);
						if(GiM_ERROR == status)
						{
							Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
						}
					}
					else
					{
						status = GiMAPIGirgitManagerUnLoadUpdate(loader->loader_handle);
						if(GiM_ERROR == status)
						{
							Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
						}
					}
				}
			}
		}

	}
	return status;
}

static void girgitSkinLoaderstatushandler_TestCase4(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status)
{
	GiM_LOADER      *loader             = NULL;
	GiM_STATUS       ret_status         = GiM_ERROR;
	USHORT           test_case_status   = GiM_TEST_CASE_FAIL;
	GIRGIT_CONTROL girgit_control		= {0};
	static int       current_status     = PC_TEST_CASE_4_STATUS_NONE;

	if((TRUE == isResourcePoolReady) && (GiM_OK == status))
	{
		current_status++;
		switch(current_status)
		{
			case PC_TEST_CASE_4_STATUS_BASE_LOADED:
				//status = LOADERFACTORY_CreateLoader(LOADER_THEME_CATALOG,&girgit_control, &loader);
				if((GiM_OK == status))// && (loader != NULL))
				{
					status = GiMAPIGirgitManagerLoadThemeCatalog(123);
					if(GiM_ERROR == status)
					{
						Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
					}
				}
			break;
			case PC_TEST_CASE_4_STATUS_THEME_LOADED:
				isThemeLoaded = TRUE;
				//status = LOADERFACTORY_CreateLoader(LOADER_THEME_CATALOG,&girgit_control, &loader);
				if((GiM_OK == status))// && (loader != NULL))
				{
					status = GiMAPIGirgitManagerUnloadThemeCatalog(123);
					if(GiM_ERROR == status)
					{
						Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
					}
				}
			break;
			case PC_TEST_CASE_4_STATUS_THEME_UNLOADED:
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
					Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_4, (USHORT) test_case_status);
				}
			break;
		}
	}
}

static void girgitResourcePoolHandler_TestCase4(_in_ int resPoolStatus)
{
	isResourcePoolReady = FALSE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
		isResourcePoolReady = TRUE;
	}
}

STATUS PersistenceTheme_TestCase4()
{
	GiM_STATUS             status      = GiM_ERROR;
	ULONG                  file_handle = 0;
    RESOURCE_POOL_HANDLE   resource_pool_handle;

	GiM_DBG(("PersistenceTheme_TestCase4"));
    GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(girgitResourcePoolHandler_TestCase4);
	GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(girgitSkinLoaderstatushandler_TestCase4);
	GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(GirgitThemeCatalogHandler_TestCase4);

	status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);
	if(status == GiM_OK)
	{
		girgitResourcePoolHandler_TestCase4(GIRGIT_RP_READY);
		girgitSkinLoaderstatushandler_TestCase4(123, 0, GiM_OK);
	}

	status = 50000;

	GiM_DBG(("PersistenceTheme_TestCase4 Return_status:: 0x%x",status));
	return status;
}

