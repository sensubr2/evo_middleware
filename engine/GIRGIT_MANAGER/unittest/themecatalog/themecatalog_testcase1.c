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
#include "nativeunittest.h"
#include "GiMUnitTest.h"
#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "resourcepool.h"
#include "loaderfactory.h"
#include "girgitmanager.h"
#include "updatemanager.h"
#include "themecatalogloader.h"

static GiM_STATUS
    GirgitThemeCatalogHandler(ULONG loader_handle, int loaderAction, int catalogStatus, int numOfThemes)
{
	GiM_STATUS               status                  = GiM_ERROR;
	USHORT                    test_case_status        = GiM_TEST_CASE_FAIL;
	THEME_CATALOG_CONTROL   *theme_catalog_control   = NULL;
	GIRGIT_THEME_CATALOG		theme_catalog			= {0};
	
	//status = GiM_Malloc((numOfThemes * sizeof(THEME_CATALOG_CONTROL)), &theme_catalog_control);
	
	theme_catalog.num_themes = numOfThemes;

    status = GiM_Malloc((theme_catalog.num_themes * sizeof(GIRGIT_THEME)), (void**)&(theme_catalog.girgit_themes));
     
	if(GiM_OK == status)
	{
		status = GiMAPIGirgitManagerGetThemeCatalog(&theme_catalog);
		if(GiM_OK == status)
		{
			test_case_status = GiM_TEST_CASE_PASS;
		}
	}

    GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(NULL);
	Notify_GiM_TestCase_Status(GiM_THEME_CATALOG_TEST_CASE_ID_1, test_case_status);
	return status;
}

GiM_STATUS 
    THEMECATALOG_testcase1()
{
    GiM_STATUS       status             = GiM_ERROR;
	ULONG            test_case_status   = GiM_TEST_CASE_FAIL;
	GiM_LOADER      *loader             = NULL;
	GIRGIT_CONTROL girgit_control = {0};

	//status = LOADERFACTORY_CreateLoader(LOADER_THEME_CATALOG,&girgit_control, &loader);
	//if((GiM_OK == status) && (loader != NULL))
	{
		GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(GirgitThemeCatalogHandler);
		status = GiMAPIGirgitManagerLoadThemeCatalog(123);
	}
	
	if(status == GiM_ASYNCHRONOUS)
	{
		status = 15000;
	}

	return status;
}

