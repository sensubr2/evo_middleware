/*****************************************************************************
*  Copyright (c) 2011  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHCEngine
*  Task/Module Name    :  EPGEngine
*  File Name           :  natrputil.c
*  Author              :  Shailesh Alva
*  Originated          :  02/06/2011
*
*  Description         :  Implementation of interfaces to interact with Resource pool 2.0
*                      :  component.
*
*******************************************************************************
*                                                                             *
*  Last Modification  (Modification History)                                  *
*                                                                             *
*******************************************************************************/
#include "type.h"

#include "apitype.h"
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "natrputil.h"
#ifdef FEATURE_RESOURCE_POOL
#include "resourcepool.h"
#endif

/********************************************************************************************
  *
  *  Function Name : NATRPUTIL_natReadImageResourceData
  *
  *  Description   : Reads the image data from Resource pool.Supports both old GIRGIT_1_0 and new
  *                  new RESOURCEPOOL 2.0.
  *
  *  Arguments     : RESOURCE_PARAMS *resourceParams IN: Resource parameters
  *                : IMAGE_RESOURCE_DATA *imageData  OUT:Image resource data.
  *
  *  Returns       : OK
  *                : ERROR
  ******************************************************************************************/

STATUS NATRPUTIL_natReadImageResourceData(_in_  const RESOURCE_PARAMS *resourceParams, _out_ IMAGE_RESOURCE_DATA *imageData)
{
    STATUS status = ERROR;
#ifdef FEATURE_RESOURCE_POOL
    RESOURCEDATA resourceData = {{0}};
#endif
#ifdef FEATURE_GIRGIT_1_0
    APPMGR_CB_READ_RESOURCE_DATA resourceReadData = {0};

    if (resourceParams->resourcePoolID == RESOURCE_POOL_ID_GIRGIT_1_0)
    {
        resourceReadData.type = resourceParams->resourceSchemaID;
        resourceReadData.id = resourceParams->resourceID;
        status = APPMGRInvokeOperation(APPMGR_CB_READ_RESOURCE, &resourceReadData);

        imageData->size = resourceReadData.size;
        imageData->data = resourceReadData.data;
        imageData->cachePriority = resourceReadData.extra_info;
    }else
#endif
    {
#ifdef FEATURE_RESOURCE_POOL
        status = RPAPIGetResource(resourceParams->resourcePoolID,
                                  resourceParams->resourceSchemaID,
                                  resourceParams->resourceID,
                                  &resourceData);
        if (resourceParams->resourceSchemaID == RESOURCE_SCHEMA_GIRGIT_IMAGE)
        {
            imageData->size = resourceData.image_girgit_resource.size;
            imageData->data = resourceData.image_girgit_resource.data;
            imageData->cachePriority = resourceData.image_girgit_resource.cache_priority;
            imageData->mirror_type = resourceData.image_girgit_resource.mirror_type;
            imageData->pallete_source = resourceData.image_girgit_resource.pallete_source;			
        }
        /* Custom resource created by Application and can be image resource */
        else if (resourceParams->resourceSchemaID == RESOURCE_SCHEMA_CUSTOM)
        {
             imageData->size = resourceData.custom_resource.size;
             imageData->data = resourceData.custom_resource.resource_data;
             imageData->cachePriority = 0; /* No caching support for custom images */
        }
#endif
    }

    if (imageData->data == NULL || imageData->size == 0)
    {
        status = ERROR;
    }
    return status;
}

