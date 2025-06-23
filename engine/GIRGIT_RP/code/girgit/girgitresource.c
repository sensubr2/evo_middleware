/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name         :  Resource Pool                                      *
*  Task/Module Name     :  Girgit                                        *
*  File Name            :  girgitresource.c                                     *
*  Author               :  Pranay J                                           *
*  Originated           :                                                     *
*                                                                             *
*  Description          :                                                     *
*                                                                             *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. Clearcase for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#include <string.h>
#include "resourcepool.h"

#include "gimtypes.h"
#include "gimutil.h"
#include "girgitresourcepack.h"
#include "resourcepoolutil.h"
#include "girgitfontdata.h"

#if (defined _DEBUG  || defined WIN32)
    #define RP_DBG(params)  RP_GIRGITRESOURCE_DBG(params)
#else
    #define RP_DBG(params)
#endif

RP_STATUS GIRGITRESOURCE_GetResourceData(_in_ RESOURCE_SCHEMA* resourceschema,RESOURCEMAP_ENTRY* resource,RESOURCEDATA* resource_data)
{
    RP_STATUS return_status = RP_ERROR;
    ULONG data_offset = 0;

    if((resourceschema != NULL) &&
        (resource != NULL) &&
        (resource_data != NULL))
    {
        switch(resourceschema->resourceschema_id)
        {
            case RESOURCE_SCHEMA_GIRGIT_URL :
                resource_data->url_girgit_resource.url_type = resource->resource[0];
                resource_data->url_girgit_resource.url_byte = &(resource->resource[1]);
                resource_data->url_girgit_resource.size = resource->size - 1;
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_FONT :
                resource_data->font_girgit_resource.font_file_name = &(resource->resource[0]);
                resource_data->font_girgit_resource.font_file_name_size = (resource->size - 3);
                resource_data->font_girgit_resource.font_size = resource->resource[resource->size - 3];
                resource_data->font_girgit_resource.ascent = resource->resource[resource->size - 2];
                resource_data->font_girgit_resource.descent = resource->resource[resource->size - 1];
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_COLOR:
                GiMUtil_GetLongFromByteArray(resource->resource, (UBYTE*)&(resource_data->color_girgit_resource.rgbx));
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_STRING :
                memcpy((void *)resource_data->string_girgit_resource.lang_code.lang, (void *)resource->resource, sizeof(ISO639));
                resource_data->string_girgit_resource.size = (USHORT)(resource->size - 3);
                resource_data->string_girgit_resource.string_char = (resource->resource + 3);
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_IMAGE :
                resource_data->image_girgit_resource.cache_priority = resource->resource[IMAGE_RESOURCE_DATA_OFFSET_CACHE_PRIORITY];
                resource_data->image_girgit_resource.image_type = resource->resource[IMAGE_RESOURCE_DATA_OFFSET_IMAGE_TYPE];
                data_offset = 2; /*cache Priority, image type*/

                if(resourceschema->syntax_version >= IMAGE_RESOURCE_SYNTAX_VERSION_MIRROR_TYPE)
                {
                    resource_data->image_girgit_resource.mirror_type = resource->resource[IMAGE_RESOURCE_DATA_OFFSET_MIRROR_TYPE];
                    data_offset++; /* mirror  Type   */
                }

                if(resourceschema->syntax_version >= IMAGE_RESOURCE_SYNTAX_VERSION_PALLETE_SOURCE)
                {
                    resource_data->image_girgit_resource.pallete_source = resource->resource[IMAGE_RESOURCE_DATA_OFFSET_PALLETE_SOURCE];
                    data_offset++; /* Pallete Source  */
                }

                resource_data->image_girgit_resource.size = resource->size - data_offset;
                resource_data->image_girgit_resource.data = (resource->resource + data_offset);
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_SCREEN :
                resource_data->screen_girgit_resource.resource_data = resource->resource;
                resource_data->screen_girgit_resource.size = resource->size;
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_ANIMATIONMAP :
                resource_data->animationmap_girgit_resource.resource_data = resource->resource;
                resource_data->animationmap_girgit_resource.size = resource->size;
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_ANIMATIONSCHEME :
                resource_data->animationscheme_girgit_resource.resource_data = resource->resource;
                resource_data->animationscheme_girgit_resource.size = resource->size;
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_STYLE :
                resource_data->style_girgit_resource.resource_data = resource->resource;
                resource_data->style_girgit_resource.size = resource->size;
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_GROUP:
                resource_data->group_girgit_resource.resource_data = resource->resource;
                resource_data->group_girgit_resource.size = resource->size;
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_CONTEXT :
                resource_data->context_girgit_resource.resource_data = resource->resource;
                resource_data->context_girgit_resource.size = resource->size;
                return_status = RP_OK;
                break;

            case RESOURCE_SCHEMA_GIRGIT_FONT_DATA:
                return_status = RP_OK;
                resource_data->font_data_girgit_resource.font_type = resource->resource[0];
                resource_data->font_data_girgit_resource.char_set = resource->resource[1];
                resource_data->font_data_girgit_resource.point_size = resource->resource[2];
                resource_data->font_data_girgit_resource.font_name_size= resource->resource[3];
                resource_data->font_data_girgit_resource.font_specific_data = NULL;
                data_offset += 4;

                memcpy(resource_data->font_data_girgit_resource.font_name,&resource->resource[data_offset],resource_data->font_data_girgit_resource.font_name_size);
                resource_data->font_data_girgit_resource.font_name[resource_data->font_data_girgit_resource.font_name_size]='\0';
                data_offset += resource_data->font_data_girgit_resource.font_name_size;

                ResourcePoolUtil_GetLongFromByteArray(&resource->resource[data_offset], &(resource_data->font_data_girgit_resource.font_data_size)) ;
                data_offset += sizeof(uint32_t);
                resource_data->font_data_girgit_resource.font_data= &(resource->resource[data_offset]);
                data_offset += resource_data->font_data_girgit_resource.font_data_size;

                if((resource_data->font_data_girgit_resource.font_type == TYPE_FFS_EXT_FONT) ||
                    (resource_data->font_data_girgit_resource.font_type == TYPE_SINOTYPE_FONT))
                {
                    resource_data->font_data_girgit_resource.font_specific_data = RESOURCEPOOL_MALLOC(sizeof(UBYTE));
                    if(resource_data->font_data_girgit_resource.font_specific_data == NULL)
                    {
                        return_status = RP_ERROR;
                    }
                    else
                    {
                        *((UBYTE*)resource_data->font_data_girgit_resource.font_specific_data) = resource->resource[data_offset];
                        data_offset += sizeof(UBYTE);
                    }
                }

                if(resource_data->font_data_girgit_resource.font_type == TYPE_PANORAMA_FONT)
                {
                    ResourcePoolUtil_GetLongFromByteArray(&resource->resource[data_offset],&(resource_data->font_data_girgit_resource.language_id));
                    data_offset += sizeof(uint32_t);
                }

                if(resource_data->font_data_girgit_resource.font_type == TYPE_PANORAMA_EXT_FONT)
                {
                    ResourcePoolUtil_GetLongFromByteArray(&resource->resource[data_offset],&(resource_data->font_data_girgit_resource.language_id));
                    data_offset += sizeof(uint32_t);
                    resource_data->font_data_girgit_resource.font_specific_data = GIRGITFONTDATA_ParsePanoramaProcessedData(&resource->resource[data_offset],&data_offset);
                    if(resource_data->font_data_girgit_resource.font_specific_data == NULL)
                    {
                        return_status = RP_ERROR;
                    }
                }
                break;

            default:
                break;
        }
    }

    return return_status;
}

