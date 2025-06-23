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
*  File Name            :  girgitfontdataresource.c                                     *
*  Author               :  Venkata G                                           *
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
#include "xtv1_037.h"
#include "apisienq.h"
#include "device.h"
#include "apisvm.h"
#include "apigui.h"
#include "appmgr.h"
#include "gimtypes.h"
#include "gimutil.h"
#include "resourcepoolutil.h"
#include "girgitresourcepack.h"
#include "girgitfontdata.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define RP_DBG(params)  RP_GIRGITRESOURCE_DBG(params)
#else
    #define RP_DBG(params)
#endif

static void GetAppFontFromFontDataResource(_in_ GIRGIT_FONT_DATA_RESOURCE *font_data_resource, _out_ APP_FONT *app_font);

RP_STATUS GIRGITFONTDATA_RegisterFonts(RESOURCE_SCHEMA* resourceschema)
{
    RP_STATUS status = RP_ERROR;
    RESOURCEMAP_ENTRY *res_map = NULL;
    RESOURCEDATA resource_data = {{0}};
       APP_FONT app_font = {0};

    if((resourceschema != NULL) &&
            (resourceschema->resourceschema_id == RESOURCE_SCHEMA_GIRGIT_FONT_DATA))
    {
        res_map = resourceschema->resource_map;

        while(res_map != NULL)
        {
            status = GIRGITRESOURCE_GetResourceData(resourceschema,res_map,&resource_data);
            if(status == RP_OK)
            {
                GetAppFontFromFontDataResource(&resource_data.font_data_girgit_resource,&app_font);
                status = APPMGRRegisterFontEx (&app_font);
                GIRGITFONTDATA_FreeFontSpecificData(resource_data.font_data_girgit_resource.font_type,resource_data.font_data_girgit_resource.font_specific_data);
            }
            res_map = res_map->next;
        }
    }
    return status;
}

RP_STATUS GIRGITFONTDATA_UnregisterFonts(_in_ RESOURCE_SCHEMA* resourceschema)
{
    RP_STATUS status = RP_ERROR;
    RESOURCEMAP_ENTRY *res_map = NULL;
    RESOURCEDATA resource_data = {{0}};
    APP_FONT app_font = {0};

    if((resourceschema != NULL) &&
            (resourceschema->resourceschema_id == RESOURCE_SCHEMA_GIRGIT_FONT_DATA))
    {
        res_map = resourceschema->resource_map;
        status = RP_OK;

        while(res_map != NULL)
        {
            status = GIRGITRESOURCE_GetResourceData(resourceschema,res_map,&resource_data);
            if(status == RP_OK)
            {
                GetAppFontFromFontDataResource(&resource_data.font_data_girgit_resource,&app_font);
                APPMGRUnRegisterFont(&app_font);
                GIRGITFONTDATA_FreeFontSpecificData(resource_data.font_data_girgit_resource.font_type,resource_data.font_data_girgit_resource.font_specific_data);
            }
            res_map = res_map->next;
        }
    }
    return status;
}

void GIRGITFONTDATA_FreeFontSpecificData(UBYTE font_type,void* font_specific_data)
{
    PROCESSED_FONT_DATA *font_data = NULL;
    ULONG processed_data_index = 0;

    if(font_specific_data != NULL)
    {
        switch(font_type)
        {
            case TYPE_FFS_EXT_FONT:
            case TYPE_SINOTYPE_FONT:
                RESOURCEPOOL_FREE(font_specific_data);
                break;

            case TYPE_PANORAMA_EXT_FONT:
                font_data = font_specific_data;
                for(processed_data_index = 0;processed_data_index < font_data->no_of_preprocessedData;processed_data_index++)
                {
                    RESOURCEPOOL_FREE(((OTFData*)font_data->processed_data[processed_data_index].data)->sub_array);
                    RESOURCEPOOL_FREE(((OTFData*)font_data->processed_data[processed_data_index].data)->pos_array);
                    RESOURCEPOOL_FREE(font_data->processed_data[processed_data_index].data);
                }
                RESOURCEPOOL_FREE(font_data);
                break;
        }
    }
}

void* GIRGITFONTDATA_ParsePanoramaProcessedData(UBYTE* data,ULONG *data_offset)
{
    PROCESSED_FONT_DATA *font_speific_data = NULL;
    ULONG offset = 0;
    USHORT sub_length = 0;
    USHORT pos_length = 0;
    ULONG processed_data_index = 0;
    ULONG otf_array_index = 0;
    void *oft_sub_ptr = NULL;
    void *oft_pos_ptr = NULL;

    font_speific_data = (PROCESSED_FONT_DATA*)RESOURCEPOOL_MALLOC(sizeof(PROCESSED_FONT_DATA));

    if(font_speific_data != NULL)
    {
        ResourcePoolUtil_GetLongFromByteArray(data+offset,&font_speific_data->no_of_preprocessedData);
        offset +=sizeof(ULONG);
        RP_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: no_of_preprocessedData = 0x%x",font_speific_data->no_of_preprocessedData));

        for(processed_data_index = 0;processed_data_index < font_speific_data->no_of_preprocessedData;processed_data_index++)
        {
            ResourcePoolUtil_GetLongFromByteArray(data+offset,(ULONG*)&font_speific_data->processed_data[processed_data_index].type);
            offset +=sizeof(ULONG);
            RP_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: process_type = 0x%x",font_speific_data->processed_data[processed_data_index].type));

            /*processed data size*/
            offset +=sizeof(ULONG);

            if(font_speific_data->processed_data[processed_data_index].type == PREPROCESS_TYPE_OTF)
            {
                font_speific_data->processed_data[processed_data_index].data = RESOURCEPOOL_MALLOC(sizeof(OTFData));
                if(font_speific_data->processed_data[processed_data_index].data != NULL)
                {
                    ResourcePoolUtil_GetShortFromByteArray(data+offset,&sub_length);
                    offset +=sizeof(USHORT);

                    oft_sub_ptr= RESOURCEPOOL_MALLOC(sub_length);
                    if(oft_sub_ptr != NULL)
                    {
                        ((OTFData*)font_speific_data->processed_data[processed_data_index].data)->sub_array = (OTF_RANGE*)oft_sub_ptr;
                        ((OTFData*)font_speific_data->processed_data[processed_data_index].data)->subarray_length = sub_length/sizeof(OTF_RANGE);
                        RP_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: subarray_length = 0x%x", sub_length/sizeof(OTF_RANGE)));
                        sub_length +=offset;

                        for(otf_array_index =0; offset < sub_length;otf_array_index++)
                        {
                            ResourcePoolUtil_GetShortFromByteArray(data+offset,&((unsigned short*)oft_sub_ptr)[otf_array_index]);
                            offset +=sizeof(USHORT);
                        }

                        for(otf_array_index =0; otf_array_index < ((OTFData*)font_speific_data->processed_data[processed_data_index].data)->subarray_length;otf_array_index++)
                        {
                            RP_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: sub_array :: start_val = 0x%x \t end_val = 0x%x",
                                ((OTF_RANGE)(((OTFData*)font_speific_data->processed_data[processed_data_index].data)->sub_array[otf_array_index])).start_val,
                                ((OTF_RANGE)(((OTFData*)font_speific_data->processed_data[processed_data_index].data)->sub_array[otf_array_index])).end_val));
                        }

                        ResourcePoolUtil_GetShortFromByteArray(data+offset,&pos_length);
                        offset +=sizeof(USHORT);

                        oft_pos_ptr= RESOURCEPOOL_MALLOC(pos_length);
                        if(oft_pos_ptr != NULL)
                        {
                            ((OTFData*)font_speific_data->processed_data[processed_data_index].data)->pos_array = (OTF_RANGE*)oft_pos_ptr;
                            ((OTFData*)font_speific_data->processed_data[processed_data_index].data)->posarray_length = pos_length/sizeof(OTF_RANGE);
                            RP_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: posarray_length = 0x%x", pos_length/sizeof(OTF_RANGE)));
                            pos_length +=offset;

                            for(otf_array_index =0; offset < pos_length;otf_array_index++)
                            {
                                ResourcePoolUtil_GetShortFromByteArray(data+offset,&((unsigned short*)oft_pos_ptr)[otf_array_index]);
                                offset +=sizeof(USHORT);
                            }

                            for(otf_array_index =0; otf_array_index < ((OTFData*)font_speific_data->processed_data[processed_data_index].data)->posarray_length;otf_array_index++)
                            {
                                RP_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: pos_array :: start_val = 0x%x \t end_val = 0x%x",
                                    ((OTF_RANGE)(((OTFData*)font_speific_data->processed_data[processed_data_index].data)->pos_array[otf_array_index])).start_val,
                                    ((OTF_RANGE)(((OTFData*)font_speific_data->processed_data[processed_data_index].data)->pos_array[otf_array_index])).end_val));
                            }
                        }
                        else
                        {
                            GIRGITFONTDATA_FreeFontSpecificData(TYPE_PANORAMA_EXT_FONT,font_speific_data);
                            RP_ERROR_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: malloc failed"));
                            break;
                        }
                    }
                    else
                    {
                        GIRGITFONTDATA_FreeFontSpecificData(TYPE_PANORAMA_EXT_FONT,font_speific_data);
                        RP_ERROR_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: malloc failed"));
                        break;
                    }
                }
                else
                {
                    GIRGITFONTDATA_FreeFontSpecificData(TYPE_PANORAMA_EXT_FONT,font_speific_data);
                    RP_ERROR_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: malloc failed"));
                    break;
                }
            }
            else
            {
                RP_ERROR_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: unsupported process type"));
            }
        }
    }
    else
    {
        GIRGITFONTDATA_FreeFontSpecificData(TYPE_PANORAMA_EXT_FONT,font_speific_data);
        RP_ERROR_DBG(("GIRGITFONTDATA_ParsePanoramaProcessedData :: malloc failed"));
    }
    return (void*)font_speific_data;
}

static void GetAppFontFromFontDataResource(_in_ GIRGIT_FONT_DATA_RESOURCE *font_data_resource, _out_ APP_FONT *app_font)
{
    RP_DBG(("GetAppFontFromFontDataResource"));

    RP_DBG(("font_type[%d] char_set[%d] point_size[%d]", font_data_resource->font_type, font_data_resource->char_set,font_data_resource->point_size));
    RP_DBG(("font_name[%s]  font_data[0x%x] font_data_size[%d] language_id [%d]",
        font_data_resource->font_name, font_data_resource->font_data, font_data_resource->font_data_size, font_data_resource->language_id));

    app_font->coreFont        = NULL;
    app_font->coreFontData    = font_data_resource->font_data;
    app_font->coreFontSize    = font_data_resource->font_data_size;
    app_font->fontName        = &font_data_resource->font_name[0];
    app_font->dynamicRegister = FALSE;
    app_font->langCharset     = font_data_resource->char_set;
    app_font->visibleCharset  = font_data_resource->char_set;
    app_font->pointSize       = font_data_resource->point_size;
    app_font->font_type       = font_data_resource->font_type;
    app_font->fontFamily      = &font_data_resource->font_name[0];
    app_font->fontStyle       = 0;
    app_font->language_id = font_data_resource->language_id;
    app_font->fontSpecficData = font_data_resource->font_specific_data;
}

