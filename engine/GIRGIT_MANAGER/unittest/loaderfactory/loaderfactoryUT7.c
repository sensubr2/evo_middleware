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

/*GetActiveLoader(Active loader not present) - failure case*/

GiM_STATUS
    LoaderFactoryUT_TestCase7()
{
   GiM_STATUS status = GiM_ERROR;
   GiM_LOADER* loader = NULL;
   GiM_LOADER* active_loader = NULL;
   GIRGIT_CONTROL girgit_control = {0};

   status =  LOADERFACTORY_CreateLoader(LOADER_SKIN,&girgit_control,&loader);

   if(status == GiM_OK)
   {
	status |= LOADERFACTORY_GetActiveLoader(&active_loader);

	if(status == GiM_ERROR)
	{
		status = GiM_OK;
	}

/*Uninit*/
     LOADERFACTORY_RemoveLoaderFromLoaderList(loader->loader_handle);
     loader = NULL;
   }
    return status;
}

