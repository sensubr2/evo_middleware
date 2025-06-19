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

/*Set Loader Property(InValid Loader) - failure case*/

GiM_STATUS
    LoaderFactoryUT_TestCase13()
{
     GiM_STATUS status = GiM_ERROR;
   E_GiM_LOADER_PROPERTY loaderProperty = {0};

   loaderProperty = LOADER_PROPERTY_UPDATE_MODE;
   
   status = LOADERFACTORY_SetLoaderProperty(0,loaderProperty,GIRGIT_UPDATE_MODE_STANDBY);

   if(status == GiM_INVLID_HANDLE)
   {
	status = GiM_OK;
   }
   else
   {
	   status = GiM_ERROR;
   }

    return status;
}

