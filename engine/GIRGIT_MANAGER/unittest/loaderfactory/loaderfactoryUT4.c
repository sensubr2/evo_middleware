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
*  Task/Module Name    :  LoaderFactory                                     *
*  File Name           :  LoaderFactoryUT1.c                                 *
*  Author              :  Venakta G                                    *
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

#include "resourcepool.h"

#include "memcfg.h"
#include "gimtypes.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "loaderfactory.h"

/*Get Loader(valid Loader ID) - success case*/

GiM_STATUS
    LoaderFactoryUT_TestCase4()
{
	GiM_STATUS status = GiM_ERROR;
	GIRGIT_CONTROL girgit_control = {0};
	GiM_LOADER* loader = NULL;
	GiM_LOADER* loader1 = NULL;

	status =  LOADERFACTORY_CreateLoader(LOADER_SKIN,&girgit_control,&loader);

	if(status == GiM_OK)
	{
		status = LOADERFACTORY_GetLoader(loader->loader_handle,&loader1);
	
		   if(status == GiM_OK)
			{
				if(loader1 != loader)
				{
					status = GiM_ERROR;
				}
			}

/*Uninit*/
		LOADERFACTORY_RemoveLoaderFromLoaderList(loader->loader_handle);
		loader = NULL;
	 }
    
	return status;
}

