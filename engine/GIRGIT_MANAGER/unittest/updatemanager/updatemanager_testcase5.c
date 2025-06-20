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
*  Task/Module Name    :                                                      *
*  File Name           :  updatemanager_testcase5.c                           *
*  Author              :  Praveen P. Sabade                                   *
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
#include "type.h"
#include "apitype.h"

#include "memcfg.h"

#include "gimtypes.h"
#include "gimadapter.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"
#include "resourcepool.h"
#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "loaderfactory.h"
#include "gimadapter.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"
#include "updatemanager_testcase.h"
#include "triggerhandler.h"
#include "themecatalogloader.h"

typedef enum
    _E_UM_TEST_CASE_5_STATUS
    {
    	UM_TEST_CASE_5_STATUS_NONE,
    	UM_TEST_CASE_5_STATUS_BASE_LOADED,
    	UM_TEST_CASE_5_STATUS_BDU_LOADED,
    	UM_TEST_CASE_5_STATUS_THEME_LOADED,
		UM_TEST_CASE_5_STATUS_BDU_UNLOAD,
		UM_TEST_CASE_5_STATUS_THEME_UNLOAD
    }E_UM_TEST_CASE_5_STATUS;


/**********************************************************************************/
/* Load Base -> Du -> Derived Theme -> DU over Derived Theme */ 
/**********************************************************************************/

static BOOLEAN isThemeLoaded       = FALSE;
static BOOLEAN isDULoaded          = FALSE;

static void girgitUpdateHandler(_in_ ULONG updateID);
static void girgitSkinLoaderstatushandler(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status);
static GiM_STATUS getGirgitControl(THEME_CATALOG_CONTROL *theme_catalog_control, GIRGIT_CONTROL *girgit_control);
static GiM_STATUS girgitThemeCatalogHandler(ULONG loader_handle, int loaderAction, int catalogStatus, int numOfThemes);
static void updateManager_NotifyResult(USHORT testcaseStatus);

GiM_STATUS UpdateManager_TestCase5()
{
	ULONG status = GiM_ERROR;
    RESOURCE_POOL_HANDLE resource_pool_handle;

	GiM_DBG(("UpdateManager_TestCase5"));
	GiMAPIGirgitManagerRegisterGirgitUpdateHandler(girgitUpdateHandler);
	GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(girgitSkinLoaderstatushandler);	
	GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(girgitThemeCatalogHandler);
	
	status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);
	if(status == GiM_OK)
	{
		girgitSkinLoaderstatushandler(123, 0, LOADER_STATE_SUCCESS);
        status = 0xfffffffd;
	}
	else
	{
		updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
	}
	
	GiM_DBG(("UpdateManager_TestCase5 Return status::0x%x",status));	
	return status;
}

static void girgitUpdateHandler(_in_ ULONG updateID)
{
	GiM_STATUS status = GiM_ERROR;

	if(isDULoaded == FALSE)
	{
		status = GiMAPIGirgitManagerLoadUpdate(updateID);
	}
	else
	{
		status = GiMAPIGirgitManagerUnLoadUpdate(updateID);
	}

	if(status != GiM_ASYNCHRONOUS)
	{
		updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
	}
    else// if(status == GiM_OK)
    {
       // girgitSkinLoaderstatushandler(updateID, 0, GiM_OK);
    }
}

static void girgitSkinLoaderstatushandler(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status)
{
	static ULONG          file_version       = 0x00010500;
	GiM_LOADER           *thcatlog_loader    = NULL;
	UBYTE                *emm_data           = NULL;
	GIRGIT_CONTROL		  girgit_control     = {0};
	ULONG                 emm_data_size		 = 0;
	static int            current_status	 = UM_TEST_CASE_5_STATUS_NONE;

	if(LOADER_STATE_SUCCESS == status || GiM_OK == status)
	{
		current_status++;	

		switch(current_status)
		{
			case UM_TEST_CASE_5_STATUS_BASE_LOADED:
				file_version++;
                GiMUT_getControlFileData(&emm_data, &emm_data_size);
				GiMUT_getEMMData(GIRGIT_ACTION_LOAD_DU, GIRGIT_PROJECT_BASE_DU, file_version, emm_data);
				status = GiM_SendSelfEvent(GiM_EV_GIRGIT_EMM, emm_data, emm_data_size);
				status = GiM_Free(&emm_data);
			break;

			case UM_TEST_CASE_5_STATUS_BDU_LOADED:
                isDULoaded = TRUE;
				//status = LOADERFACTORY_CreateLoader(LOADER_THEME_CATALOG,&girgit_control, &thcatlog_loader);
				if((GiM_OK == status))// && (thcatlog_loader != NULL))
				{
					status = GiMAPIGirgitManagerLoadThemeCatalog(123);
					if(GiM_ASYNCHRONOUS != status)
					{
						updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
					}
				}
				break;		

			case UM_TEST_CASE_5_STATUS_THEME_LOADED:				
                GiMUT_getControlFileData(&emm_data, &emm_data_size);
				GiMUT_getEMMData(GIRGIT_ACTION_REMOVE_DU, GIRGIT_PROJECT_BASE_DU, file_version, emm_data);
				status = GiM_SendSelfEvent(GiM_EV_GIRGIT_EMM, emm_data, emm_data_size);
				status = GiM_Free(&emm_data);
				break;

			case UM_TEST_CASE_5_STATUS_BDU_UNLOAD:				
				//status = LOADERFACTORY_CreateLoader(LOADER_THEME_CATALOG,&girgit_control, &thcatlog_loader);
				if((GiM_OK == status))// && (thcatlog_loader != NULL))
				{
					status = GiMAPIGirgitManagerLoadThemeCatalog(123);
					if(GiM_ASYNCHRONOUS != status)
					{
						updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
					}
				}
				break;		

			case UM_TEST_CASE_5_STATUS_THEME_UNLOAD:
				updateManager_NotifyResult(GiM_TEST_CASE_PASS);
			break;
		}
	}
    else
    {
        updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
    }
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

static GiM_STATUS girgitThemeCatalogHandler(ULONG loader_handle, int loaderAction, int catalogStatus, int numOfThemes)
{
	GiM_STATUS					status                  = GiM_ERROR;
	GIRGIT_THEME_CATALOG		theme_catalog			= {0};
	GIRGIT_CONTROL				girgit_control          = {0};
	GiM_LOADER					*loader					= NULL;
	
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
						isThemeLoaded = TRUE;
						//Skin already loaded
						//status = GiMAPIGirgitManagerLoadUpdate(loader->loader_handle);
					}
					else
					{
						status = GiMAPIGirgitManagerUnLoadUpdate(loader->loader_handle);
					}

					if(GiM_ERROR == status)
					{
						updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
					}
                    else// if(status == GiM_OK)
                    {
                        girgitSkinLoaderstatushandler(loader->loader_handle, 0, GiM_OK);
                    }
				}
			}
		}
		
	}
	return status;
}

static void updateManager_NotifyResult(USHORT testcaseStatus)
{
    GiMAPIGirgitManagerRegisterGirgitUpdateHandler(NULL);
    GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(NULL);
    GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(NULL);
    Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_5, testcaseStatus);
}