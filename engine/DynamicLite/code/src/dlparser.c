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
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Dynamic Lite Parser                                 *
*  File Name           :  dlparser.c                                          *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Parsing of Ads               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author: pranayj         $$Date:                       *
*                                                                             *
******************************************************************************/

/* Dynamic Lite Includes */
#include "dltypes.h"
#include "dlparser.h"
#include "dynamiclite.h"
#include "dldatabase.h"
#include "dlutil.h"
#include "dllog.h"

#if (defined _DEBUG || defined WIN32)
    #define DL_DBG(params)  DL_DLPARSER_DBG(params)
#else
    #define DL_DBG(params)
#endif

#define GET_FIRST_NIBBLE_OF_SHORT(x)            ((x)>>12)
#define GET_LAST_THREE_NIBBLES_OF_SHORT(x)      ((x)&0x0fff)
#define GET_N_BYTES_OF_LONG(x,l,r)              (((x)<<(l*8))>>((l+r)*8))
#define GET_NTH_BIT_FROM_BYTE(n,x)              (((x)>>(8-n))&1)
#define GET_NTH_NIBBLE(x,n)                     (((x)>>(n*4))&0x0F)

#define DL_INVAILID_ENCODING_PROFILE            0x7FFFFFFF
#define DL_VIDEO_RESOLUTION_START_BIT           22
#define DL_VIDEO_RESOLUTION_END_BIT             24
#define GET_BITS_FIELD(x,start_bit,end_bit)   (((x)>>start_bit)&((1<<(end_bit-start_bit+1))-1))

static UBYTE *f_region_data = NULL;

/*------------------------ Static Declarations ----------------------*/

static DL_STATUS ProcessCampaignData(_in_ UBYTE* data,
                                     _in_ ULONG data_length,
                                     _out_ USHORT* campaign_length);

static DL_STATUS ProcessTemplateData(_in_ UBYTE* data,
                                     _in_ ULONG data_length,
                                     _out_ USHORT* template_length);

static DL_STATUS ProcessCampaignAssetData(_in_ UBYTE* data,
                                  _in_ ULONG data_length,
                                  _out_ UBYTE* num_of_assets,
                                  _out_ DL_CAMPAIGN_ASSET_INFO*** campaign_asset_list,
                                  _out_ USHORT *asset_data_length);

static DL_STATUS ProcessTemplateAssetData(_in_ UBYTE* data,
                                  _in_ ULONG data_length,
                                  _out_ UBYTE* num_of_assets,
                                  _out_ DL_ASSET*** template_asset_list,
                                  _out_ USHORT *asset_data_length);

static DL_STATUS ProcessVideoAsset(_in_ UBYTE* video_asset_data,
                                  _in_ ULONG data_length,
                                  _in_out_ DL_VIDEO_ASSET* video_asset);

static DL_STATUS ProcessImageAsset(_in_ UBYTE* image_asset_data,
                                   _in_ ULONG data_length,
                                   _in_out_ DL_IMAGE_ASSET* image_asset,
                                   _out_ ISO639* lang_code);

static DL_STATUS ProcessTextAsset(_in_ UBYTE* text_asset_data,
                                  _in_ ULONG data_length,
                                  _in_out_ DL_TEXT_ASSET* text_asset,
                                  _out_ ISO639* lang_code);

static DL_STATUS ProcessCampaignDescriptors(_in_ UBYTE* context_data,
                                            _in_ ULONG data_length,
                                            _out_ DL_CAMPAIGN *campaign,
                                            _out_ BOOLEAN *is_campaign_applicable);

static DL_STATUS ProcessAdtData(_in_ UBYTE *adt_data , _in_ USHORT adt_length,
                                _in_ DL_ADT_DESCRIPTOR *adt_descriptor);

static DL_STATUS ProcessCaAttribute(_in_ UBYTE *ca_attribute_data,
                                    _in_ DL_ATTRIBUTE *attribute_locator,
                                    _in_ USHORT ca_attribute_locator_size);

static DL_STATUS ProcessStbAttribute(_in_ UBYTE *stb_attribute_data,
                                     _in_ DL_ATTRIBUTE *attribute_locator,
                                     _in_ USHORT stb_attribute_locator_size);

static DL_STATUS ProcessTargetProfileData(_in_ UBYTE *target_profile_data,
                                          _in_ USHORT target_profile_length,
                                          _in_ DL_TARGET_PROFILE_DESCRIPTOR *target_profile_descriptor);

static DL_STATUS PrepareProfileDatabase(_in_ DL_ADT_DESCRIPTOR *adt_descriptor,
                                        _in_ DL_TARGET_PROFILE_DESCRIPTOR *target_profile_descriptor);

static DL_STATUS ReadProfileAttribute(_in_ DL_ADT_DESCRIPTOR *adt_descriptor, _in_ ULONG attribute_id,
                                        _out_ DL_EXPRESSION_OPERAND *operand);

static DL_STATUS PushExpressionOperand(_in_ DL_EXPRESSION_STACK *expression_stack,
                                               _in_ DL_EXPRESSION_OPERAND* operand);

static DL_STATUS PopExpressionOperand(_in_ DL_EXPRESSION_STACK *expression_stack,
                                            _out_ DL_EXPRESSION_OPERAND* operand);

static DL_STATUS EvaluateProfileExpression(_in_ DL_ADT_DESCRIPTOR *adt_descriptor,
                                    _in_ DL_PROFILE_LIST profile_list, _out_ ULONG *is_valid);

static DL_STATUS PerformOperation(_in_ DL_EXPRESSION_STACK *expression_stack ,
                                  _in_ UBYTE operator);

static DL_STATUS ReadContextAttribute(_in_ UBYTE *data,
                                        _in_ DL_CONTEXT_ATTRIBUTE *context_attribute,
                                        _in_ USHORT attribute_id,
                                        _out_ DL_EXPRESSION_OPERAND *operand);

static BOOLEAN IsCampaignExpired(_in_ NDS_TIME *campaign_end_time);

static DL_STATUS ProcessAssets(_in_ UBYTE* asset_data, _in_ ULONG data_length,
                               _in_ DL_ASSET *dl_asset);


/* Compares Context Descriptor Genre with Event & Service Genre and return if obtained */
static UBYTE GetApplicableGenre(_in_ UBYTE *data, _in_ DL_CONTEXT_ATTRIBUTE *context_attribute);


static BOOLEAN IsAssetApplicable(_in_ DL_ASSET* dl_asset);

static BOOLEAN IsCampaignModified(_in_ DL_CAMPAIGN *existing_campaign,
    _in_ DL_CAMPAIGN *new_campaign);

static BOOLEAN IsAssetsModified(_in_ DL_CAMPAIGN_ASSET_INFO** existing_asset_list,
    _in_ DL_CAMPAIGN_ASSET_INFO** new_asset_list, _in_ UBYTE num_assets);

static BOOLEAN IsAssetTypeSupported(ULONG asset_type);

static void UpdateCampaignNode (_in_ DL_CAMPAIGN *existing_campaign, 
                                       _in_ DL_CAMPAIGN *new_campaign);


BOOLEAN IsAssetLanguageValid(_in_ ISO639 asset_language);

DL_STATUS ReadCARegionBits(void);

static BOOLEAN IsWildCharEvaluationSupported(_in_ DL_ATTRIBUTE_LOCATOR* attribute_locator);


/*------------------------ Function Definations ----------------------*/

DL_STATUS DLPARSER_ProcessTargetProfileModule(_in_ UBYTE* file_data,
                                              _in_ ULONG file_size)
{
    DL_STATUS status = DL_OK;
    USHORT descriptor_length = 0;
    ULONG offset = 0;
    DL_ADT_DESCRIPTOR adt_descriptor = {0};
    DL_TARGET_PROFILE_DESCRIPTOR target_profile_descriptor = {0};
    UBYTE table_index = 0;
    DL_TARGET_PROFILE_DESC_TYPE profile_descriptor_type;

    DL_ENTRY_DBG(("DL_ProcessTargetProfileModule"));

    if ((file_data == NULL) || (file_size == 0))
    {
        DL_ERROR_DBG(("DLPARSER_ProcessTargetProfileModule : Invalid Parameters "
                        "file_data = [%x] file_size[%d]",file_data,file_size));
        return DL_ERROR;
    }

    DLDATABASE_ResetProfileDatabase();

    for(table_index = 0; (table_index < DL_MAX_NUM_ADT_DESCRIPTORS) && (status == DL_OK);
            table_index++)
    {
        profile_descriptor_type = file_data[offset];
        offset++;

        switch(profile_descriptor_type)
        {
            case DL_TARGET_PROFILE_DESC_TYPE_ADT:
                DLUTIL_GetShortFromByteArray((file_data + offset), &descriptor_length);
                offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                DL_DBG(("DLPARSER_ProcessTargetProfileModule : adt_length = [%x]",
                            descriptor_length));

                if ((offset + descriptor_length) <= file_size)
                {
                    status = ProcessAdtData((file_data + offset), descriptor_length,
                        &adt_descriptor);
                    offset = offset + descriptor_length;
                    DL_DBG(("DL_ProcessTargetProfileModule : ProcessAdtData "
                                "status = [%d] offset = [%d]", status,offset));
                }
                else
                {
                    status = DL_ERROR;
                    DL_ERROR_DBG(("DL_ProcessTargetProfileModule ADT Length is "
                                    "greater than file size"));
                }
                break;

            case DL_TARGET_PROFILE_DESC_TYPE_TPT:
                DLUTIL_GetShortFromByteArray((file_data + offset), &descriptor_length);
                offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                DL_DBG(("DLPARSER_ProcessTargetProfileModule : adt_length = [%x]",
                            descriptor_length));
                if((offset + descriptor_length) <= file_size)
                {
                    status = ProcessTargetProfileData((file_data + offset),
                        descriptor_length, &target_profile_descriptor);
                    offset = offset + descriptor_length;
                    DL_DBG(("DL_ProcessTargetProfileModule : ProcessTargetProfileData"
                            " status [%d] offset [%d]", status, offset));
                }
                else
                {
                    status = DL_ERROR;
                    DL_ERROR_DBG(("DL_ProcessTargetProfileModule Target profile "
                                    "length Length is greater than file size"));
                }
                break;

            default:
                status = DL_ERROR;
                DL_ERROR_DBG(("DLPARSER_ProcessTargetProfileModule : Invalid profile_descriptor_type "));
                break;
        }
    }

    if (status == DL_OK)
    {
        status = PrepareProfileDatabase(&adt_descriptor, &target_profile_descriptor);
        DL_DBG(("DL_ProcessTargetProfileModule : PrepareProfileDatabase status [%d]",
                    status));
    }

    /* Free the Dynamically allocated memory. */
    DLUTIL_Free((void **)&(adt_descriptor.attribute_list));
    DLUTIL_Free((void **)&(target_profile_descriptor.profile_list));
    DLUTIL_Free((void **)&f_region_data);

    DL_DBG(("DLPARSER_ProcessTargetProfileModule : status = [%d]",status));
    DL_EXIT_DBG(("DL_ProcessTargetProfileModule"));

    return status;
}

DL_STATUS DLPARSER_ProcessCampaignManifest(_in_ UBYTE* file_data, _in_ ULONG file_size)
{
    DL_STATUS status = DL_ERROR;
    ULONG length = 0;
    ULONG offset = 0;
    USHORT campaign_length = 0;

    DL_ENTRY_DBG(("DLPARSER_ProcessCampaignManifest"));

    if((file_data != NULL)&&(file_size != 0))
    {
        DLUTIL_GetUnsignedIntFromByteArray(file_data, &length);
        offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

        if(length + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES == file_size)
        {
            status = DL_OK;
            DLDATABASE_MakeCampaignDatabaseInvalid();
            while((status == DL_OK) && (offset < file_size))
            {
                status = ProcessCampaignData((file_data + offset),(file_size - offset),&campaign_length);
                offset = offset + campaign_length;
            }
            DLDATABASE_RemoveInvalidNodesFromCampaignDatabase();
        }
        else
        {
            DL_ERROR_DBG(("DLPARSER_ProcessCampaignManifest : length of the manifest != actual file size "));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLPARSER_ProcessCampaignManifest : Invalid Input parameters file_data[0x%x], file_size[%d]",
                    file_data,file_size));
    }

    DL_DBG(("DLPARSER_ProcessCampaignManifest : status = [%d]",status));
    DL_EXIT_DBG(("DLPARSER_ProcessCampaignManifest"));

    return status;
}

DL_STATUS DLPARSER_ProcessTemplateManifest(_in_ UBYTE* file_data, _in_ ULONG file_size)
{
    DL_STATUS status = DL_OK;
    ULONG length = 0;
    ULONG offset = 0;
    USHORT template_length = 0;

    DL_ENTRY_DBG(("DLPARSER_ProcessTemplateManifest"));

    if((file_data != NULL)&&(file_size != 0))
    {
        DLUTIL_GetUnsignedIntFromByteArray(file_data, &length);
        offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

        DL_DBG(("DLPARSER_ProcessTemplateManifest : length = %d ,  file_size = %d", length, file_size));

        if(length + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES == file_size)
        {
            status = DL_OK;
            DLDATABASE_MakeTemplateDatabaseInvalid();
            while((status == DL_OK) && (offset < file_size))
            {
                status = ProcessTemplateData((file_data + offset),(file_size - offset),&template_length);
                offset = offset + template_length;
            }
            DLDATABASE_RemoveInvalidNodesFromTemplateDatabase();
            DLDATABASE_UpdateTemplateInfoInCampaignDatabase();
        }
        else
        {
            DL_ERROR_DBG(("DLPARSER_ProcessTemplateManifest : length of the manifest != actual file size "));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLPARSER_ProcessTemplateManifest : Invalid Input parameters file_data[0x%x], file_size[%d]",
                    file_data,file_size));
    }

    DL_DBG(("DLPARSER_ProcessTemplateManifest : status = [%d]",status));
    DL_EXIT_DBG(("DLPARSER_ProcessTemplateManifest"));

    return status;
}

DL_STATUS DLPARSER_ProcessICIFile(UBYTE* file_data, ULONG file_size)
{
    DL_STATUS status = DL_ERROR;
    ULONG offset = 0;
    USHORT num_assets = 0;
    USHORT asset_iterator = 0;
    ULONG asset_id = 0;
    UBYTE loc_format = 0;
    UBYTE loc_length = 0;
    UBYTE file_name_length = 0;
    DL_ASSET* asset = NULL;

    DL_ENTRY_DBG(("DLPARSER_ProcessICIFile"));

    if((file_data != NULL)&&(file_size != 0))
    {
        DLUTIL_GetShortFromByteArray(file_data,&num_assets);
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

        DL_DBG(("DLPARSER_ProcessICIFile : num_assets [%d]",num_assets));

        for(asset_iterator = 0; (asset_iterator < num_assets) && (offset < file_size); asset_iterator++)
        {
            DLUTIL_GetUnsignedIntFromByteArray((file_data + offset), &asset_id);
            offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

            /* Skip Num Locators - assuming 1 */
            offset++;

            loc_format = file_data[offset];
            offset++;

            loc_length = file_data[offset];
            offset++;

            DL_DBG(("DLPARSER_ProcessICIFile : asset_id [%d] loc_format[%d] loc_length[%d]",
                        asset_id,loc_format,loc_length));

            if(loc_format == 0x00)
            {
                file_name_length = file_data[offset];
                offset++;

                asset = DLDATABASE_GetAssetFromAssetDatabase(asset_id);

                if(asset != NULL)
                {
                    if (DL_ASSET_TYPE_VIDEO == asset->asset_type)
                    {
                        asset->asset.video_asset->file_name = file_data + offset;
                        asset->asset.video_asset->file_name_length = file_name_length;
                        DL_DBG(("DLPARSER_ProcessICIFile : Video Asset filename updated : file_name [%s]",
                                    asset->asset.video_asset->file_name));
                    }
                    else if (DL_ASSET_TYPE_IMAGE == asset->asset_type)
                    {
                        asset->asset.image_asset->file_name = file_data + offset;
                        asset->asset.image_asset->file_name_length = file_name_length;

                        DL_DBG(("DLPARSER_ProcessICIFile : Image Asset filename updated : file_name [%s]",
                                    asset->asset.image_asset->file_name));
                    }
                }

                offset = offset + file_name_length;
            }
            else
            {
                DL_DBG(("DLPARSER_ProcessICIFile : Invalid locator format : asset_id [%d]",asset_id));
                offset = offset + loc_length;
            }
        }
        if((asset_iterator == num_assets) && (offset == file_size))
        {
            status = DL_OK;
        }
    }
    else
    {
        DL_DBG(("DLPARSER_ProcessICIFile : Invalid Input parameters file_data = %ld, file_size [%d]",
                file_data,file_size));
    }

    DL_DBG(("DLPARSER_ProcessICIFile : status = [%d]",status));
    DL_EXIT_DBG(("DLPARSER_ProcessICIFile"));

    return status;
}

DL_STATUS DLPARSER_EvaluateContextExpression(_in_ DL_CAMPAIGN_CONTEXT_NODE* context_node,
                                           _in_ DL_CONTEXT_ATTRIBUTE *context_attribute,
                                           _out_ BOOLEAN *is_valid)
{
    DL_STATUS status = DL_OK;
    UBYTE expression_index = 0;
    USHORT attribute_id = 0;
    USHORT short_variable_value = 0;
    UBYTE operator = 0;
    DL_EXPRESSION_OPERAND attribute_value = {0};
    DL_EXPRESSION_STACK expression_stack;
    UBYTE expression_data_type = 0;

    expression_stack.top = -1;
    attribute_value.wild_char_support = FALSE;

    while((expression_index < context_node->exp_length) && (status == DL_OK))
    {
        expression_data_type = context_node->expression[expression_index];
        expression_index++;

        DL_DBG(("DLPARSER_EvaluateContextExpression : expression_data_type[%d]",expression_data_type));

        switch(expression_data_type)
        {
            case DL_EXPRESSION_OPERATOR_DATA_TYPE:
                operator = context_node->expression[expression_index];
                expression_index++;
                status = PerformOperation(&expression_stack,operator);
                DL_DBG(("DLPARSER_EvaluateContextExpression : operator[%d] status[%d]",operator,status));
                break;

            case DL_EXPRESSION_ATTRIBUTE_DATA_TYPE:
                DLUTIL_GetShortFromByteArray(context_node->expression + expression_index,&attribute_id);
                expression_index = expression_index + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                status = ReadContextAttribute(context_node->expression + expression_index,
                                                context_attribute, attribute_id, &attribute_value);
                if(status == DL_OK)
                {
                    status = PushExpressionOperand(&expression_stack,&attribute_value);
                }
                DL_DBG(("DLPARSER_EvaluateContextExpression : attribute_id[%d] status[%d]",attribute_id,status));
                break;

            case DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE:
                DLUTIL_GetShortFromByteArray( context_node->expression + expression_index,&short_variable_value);
                expression_index = expression_index + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                attribute_value.data_type = DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE;
                attribute_value.data.ulong_value = short_variable_value;
                status = PushExpressionOperand(&expression_stack,&attribute_value);
                DL_DBG(("DLPARSER_EvaluateContextExpression : short_variable_value[%d] status[%d]",short_variable_value,status));
                break;

            case DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE:
                DLUTIL_MemCpy(attribute_value.data.byte_array,context_node->expression + expression_index,
                                           context_node->expression[expression_index] + 1);
               expression_index = expression_index + context_node->expression[expression_index] + 1;
               attribute_value.data_type = DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE;
               status = PushExpressionOperand(&expression_stack,&attribute_value);
               break;

            case DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE:
            case DL_EXPRESSION_8_BIT_UNSIGNED_INT_DATA_TYPE:
            case DL_EXPRESSION_BOOLEAN_DATA_TYPE:
            default:
                status = DL_ERROR;
                DL_DBG(("DLPARSER_EvaluateContextExpression : Expression Byte not Handled"));
                break;

        }
    }
    if(status == DL_OK)
    {
        status = PopExpressionOperand(&expression_stack, &attribute_value);
        if(status == DL_OK)
        {
            *is_valid = (BOOLEAN)attribute_value.data.ulong_value;
            DL_DBG(("DLPARSER_EvaluateContextExpression : is_valid[%d]", *is_valid));
        }
    }

    DL_DBG(("DLPARSER_EvaluateContextExpression : is_valid[%d] status[%d]", *is_valid, status));
    return status;
}

DL_STATUS DLPARSER_GetContextAttributeValue(_in_ DL_CAMPAIGN_CONTEXT_NODE* context_node,
                                            _in_ DL_CONTEXT_ATTRIBUTE *context_attribute,
                                            _in_ DL_CONTEXT_ATTRIBUTE_TYPE context_attribute_type,
                                            _out_ BOOLEAN *found)
{
    DL_STATUS status = DL_ERROR;
    UBYTE expression_index = 0;
    USHORT attribute_id = 0;
    USHORT short_variable_value = 0;
    UBYTE expression_data_type = 0;

    if ((context_attribute != NULL) && (found != NULL))
    {
        *found = FALSE;
        status = DL_OK;

        while((expression_index < context_node->exp_length) && (status == DL_OK) && (*found == FALSE))
        {
            expression_data_type = context_node->expression[expression_index];
            expression_index++;

            if(context_attribute_type == attribute_id)
            {
                *found = TRUE; /* Get data and exit loop */
            }

            switch(expression_data_type)
            {
                case DL_EXPRESSION_OPERATOR_DATA_TYPE:
                    expression_index++;
                    break;

                case DL_EXPRESSION_ATTRIBUTE_DATA_TYPE:
                    DLUTIL_GetShortFromByteArray(context_node->expression + expression_index, &attribute_id);
                    expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                    break;

                case DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE:
                    DLUTIL_GetShortFromByteArray(context_node->expression + expression_index, &short_variable_value);
                    expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                    switch(attribute_id)
                    {
                        case DL_CONTEXT_ATTRIBUTE_TYPE_TIME:
                            context_attribute->nds_time.mutc = (short_variable_value * DL_SECONDS_PER_MINUTE); /* seconds */
                            break;

                        case DL_CONTEXT_ATTRIBUTE_TYPE_ZONE_ID:
                            context_attribute->zone_id = short_variable_value;
                            break;

                        case DL_CONTEXT_ATTRIBUTE_TYPE_GENRE:
                            context_attribute->event_genre = short_variable_value;
                            break;

                        default:
                            DL_DBG(("PushContextAttribute : Unexpected Context attribute"));
                            break;
                    }
                    break;

                case DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE:
                    expression_index++;
                    switch(attribute_id)
                    {
                        case DL_CONTEXT_ATTRIBUTE_TYPE_SERVICE_LOC:
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index,
                                                (USHORT*)&(context_attribute->srv_loc.loc.srv_ref.original_network_id));
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index,
                                                (USHORT*)&(context_attribute->srv_loc.loc.srv_ref.transport_stream_id));
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index,
                                                (USHORT*)&(context_attribute->srv_loc.loc.srv_ref.service_id));
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            break;

                        case DL_CONTEXT_ATTRIBUTE_TYPE_EVENT_LOC:
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index,
                                                (USHORT*)&(context_attribute->evt_loc.loc.evt_ref.original_network_id));
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index,
                                                (USHORT*)&(context_attribute->evt_loc.loc.evt_ref.transport_stream_id));
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index,
                                                (USHORT*)&(context_attribute->evt_loc.loc.evt_ref.service_id));
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index,
                                                (USHORT*)&(context_attribute->evt_loc.loc.evt_ref.event_id));
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            break;

                        default:
                            DL_DBG(("PushContextAttribute : Unexpected Context attribute"));
                            break;
                    }
                   break;

                case DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE:
                case DL_EXPRESSION_8_BIT_UNSIGNED_INT_DATA_TYPE:
                case DL_EXPRESSION_BOOLEAN_DATA_TYPE:
                default:
                    status = DL_ERROR;
                    DL_DBG(("DLPARSER_EvaluateContextExpression : Expression Byte not Handled"));
                    break;
            }
        }
    }
    else
    {
        DL_ERROR_DBG(("DLPARSER_GetContextAttributeValue : Invalid argument"));
    }

    DL_DBG(("DLPARSER_GetContextAttributeValue: *found[%d] status[%d]",*found,status));
    return status;
}

/*------------------------ Static Function Definations ----------------------*/
static void UpdateCampaignNode (DL_CAMPAIGN *existing_campaign, DL_CAMPAIGN *new_campaign)
{
    DL_CAMPAIGN_CONTEXT_NODE* existing_context_node = NULL;
    DL_CAMPAIGN_CONTEXT_NODE* new_context_node = NULL;
    UBYTE asset_iterator;

    existing_campaign->start_address = new_campaign->start_address;

    existing_context_node = (DL_CAMPAIGN_CONTEXT_NODE*)existing_campaign->campaign_context_node;
    new_context_node = (DL_CAMPAIGN_CONTEXT_NODE*)new_campaign->campaign_context_node;

    while(existing_context_node != NULL && new_context_node != NULL)
    {
        existing_context_node->expression = new_context_node->expression;

        existing_context_node = existing_context_node->next;
        new_context_node = new_context_node->next;
    }

    for (asset_iterator = 0; asset_iterator < existing_campaign->num_assets; asset_iterator++)
    {
        existing_campaign->asset_list[asset_iterator]->link = 
            new_campaign->asset_list[asset_iterator]->link;

        if (existing_campaign->asset_list[asset_iterator]->dl_asset->asset_type == DL_ASSET_TYPE_TEXT)
        {
            existing_campaign->asset_list[asset_iterator]->dl_asset->asset.text_asset->text = 
                new_campaign->asset_list[asset_iterator]->dl_asset->asset.text_asset->text;
        }
    }
}

static DL_STATUS ProcessCampaignData(UBYTE* data,_in_ ULONG data_length, _out_ USHORT* campaign_length)
{
    DL_STATUS status = DL_ERROR;
    USHORT offset = 0;
    USHORT short_data = 0;
    USHORT syntax_version = 0;
    ULONG extension_class_id = 0;
    USHORT main_descriptor_length = 0;
    USHORT campaign_type = 0;
    ULONG campaign_id = 0;
    UBYTE campaign_version = 0;
    USHORT context_descriptor_length = 0;
    BOOLEAN is_campaign_applicable = FALSE;
    DL_CAMPAIGN_LIST_NODE*  new_campaign_node = NULL;
    DL_CAMPAIGN* existing_campaign = NULL;
    UBYTE application_id = 0;
    USHORT asset_data_length = 0;
    BOOLEAN is_campaign_expired = FALSE;

    if((data != NULL)&&(data_length != 0)&&(campaign_length != NULL))
    {
        DLUTIL_GetShortFromByteArray(data,&short_data);
        syntax_version = GET_FIRST_NIBBLE_OF_SHORT(short_data);
        DL_DBG(("ProcessCampaignData : syntax_version [%d]",syntax_version));

        *campaign_length = GET_LAST_THREE_NIBBLES_OF_SHORT(short_data);
        DL_DBG(("ProcessCampaignData : campaign_length [%d]",*campaign_length));
        *campaign_length += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

        if((syntax_version == DL_CAMPAIGN_SYNTAX_VERSION) && (*campaign_length <= data_length))
        {
            campaign_version = data[offset];
            offset++;
            DL_DBG(("ProcessCampaignData : campaign_version [%d]",campaign_version));

            application_id = data[offset];
            offset++;

            if(application_id == DL_CAMPAIGN_APPLICATION_ID)
            {
                DLUTIL_GetUnsignedIntFromByteArray((data + offset), &campaign_id);
                offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                DL_DBG(("ProcessCampaignData : campaign_id [%d]",campaign_id));

                new_campaign_node = DLDATABASE_CreateTempCampaignNode();
                if(new_campaign_node != NULL)
                {
                    new_campaign_node->campaign.start_address = data;
                    new_campaign_node->campaign.campaign_id = campaign_id;
                    new_campaign_node->campaign.camp_version = campaign_version;

                    extension_class_id = data[offset];
                    offset++;

                    DLUTIL_GetShortFromByteArray((data + offset),
                                        &(new_campaign_node->campaign.start_time.mjd));
                    offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                    DLUTIL_GetUnsignedIntFromByteArray((data + offset),
                                                        &(new_campaign_node->campaign.start_time.mutc));

                    DLUTIL_ConvertBCDTimetoMUTC(&(new_campaign_node->campaign.start_time.mutc));
                    offset = offset + 3;
                    DL_DBG(("ProcessCampaignData : campaign start_time MJD[0x%x] MUTC[0x%x]",
                            new_campaign_node->campaign.start_time.mjd,new_campaign_node->campaign.start_time.mutc));

                    DLUTIL_GetShortFromByteArray((data + offset),
                                        &(new_campaign_node->campaign.end_time.mjd));
                    offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                    DLUTIL_GetUnsignedIntFromByteArray((data + offset),
                                                        &(new_campaign_node->campaign.end_time.mutc));

                    DLUTIL_ConvertBCDTimetoMUTC(&(new_campaign_node->campaign.end_time.mutc));

                    DL_DBG(("ProcessCampaignData : campaign end_time MJD[0x%x] MUTC[0x%x]",
                            new_campaign_node->campaign.end_time.mjd,new_campaign_node->campaign.end_time.mutc));

                    offset = offset + 3;

                    is_campaign_expired = IsCampaignExpired(&(new_campaign_node->campaign.end_time));

                    if(is_campaign_expired == FALSE)
                    {
                        status = ProcessCampaignAssetData((data + offset),(*campaign_length - offset),
                                    &new_campaign_node->campaign.num_assets,
                                    &new_campaign_node->campaign.asset_list,&asset_data_length);

                        if((status == DL_OK) && (new_campaign_node->campaign.num_assets != 0))
                        {
                            offset += asset_data_length;
                            /*Skip Main Descriptor*/
                            DLUTIL_GetShortFromByteArray((data + offset),&main_descriptor_length);
                            main_descriptor_length = GET_LAST_THREE_NIBBLES_OF_SHORT(main_descriptor_length);
                            offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES + main_descriptor_length;

                            if(extension_class_id == DL_CAMPAIGN_EXTENSION_CLASS_ID)
                            {
                                DLUTIL_GetShortFromByteArray((data + offset),&campaign_type);
                                campaign_type = GET_FIRST_NIBBLE_OF_SHORT(campaign_type);
                                new_campaign_node->campaign.campaign_type = campaign_type;

                                DLUTIL_GetShortFromByteArray((data + offset),&context_descriptor_length);
                                context_descriptor_length = GET_LAST_THREE_NIBBLES_OF_SHORT(context_descriptor_length);
                                offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                                if((campaign_type == DL_CAMPAIGN_EPG_BANNER_TYPE) || (campaign_type == DL_CAMPAIGN_POPUP_TYPE))
                                {
                                    status = ProcessCampaignDescriptors((data + offset),
                                                (*campaign_length - offset),
                                                (DL_CAMPAIGN *)&(new_campaign_node->campaign),
                                                &is_campaign_applicable);
                                    offset = offset + context_descriptor_length;
                                }
                                else
                                {
                                    DL_DBG(("ProcessCampaignData : Campaign type not supported : campaign_type = %d",campaign_type));
                                    status = DL_ERROR;
                                }
                            }
                            else
                            {
                                DL_DBG(("ProcessCampaignData : extension_class_id not supported : extension_class_id = %ld",extension_class_id));
                                status = DL_ERROR;
                            }
                        }
                        else if((status == DL_OK) && (new_campaign_node->campaign.num_assets == 0))
                        {
                            offset = *campaign_length;
                            DL_DBG(("ProcessCampaignData : Not required. status[0x%x] num_assets[%d]",status,new_campaign_node->campaign.num_assets));
                        }
                        else
                        {
                            DL_DBG(("ProcessCampaignData : Failed to ProcessCampaignAssetData status[0x%x] num_assets[%d]",status,new_campaign_node->campaign.num_assets));
                        }
                    }
                    else
                    {
                        status = DL_OK;
                        offset = *campaign_length;
                        DL_DBG(("ProcessCampaignData : Campaign Expired"));
                    }

                    if(offset == *campaign_length)
                    {
                        if ((is_campaign_applicable == TRUE) && (status == DL_OK))
                        {
                            existing_campaign = DLDATABASE_GetCampaignFromCampaignDatabase(campaign_id);

                            if((existing_campaign != NULL) &&
                                (IsCampaignModified(existing_campaign, &new_campaign_node->campaign) == FALSE))
                            {
                                DL_DBG(("ProcessCampaignData : Existing Campaign[%d] retained", existing_campaign->campaign_id));
                                UpdateCampaignNode(existing_campaign,&new_campaign_node->campaign); 
                                DLDATABASE_DeleteCampaignNode(&new_campaign_node);
                                existing_campaign->is_campaign_valid = TRUE;
                            }
                            else
                            {
                                DL_DBG(("ProcessCampaignData : New Campaign or Updated Campaign"));

                                new_campaign_node->campaign.is_campaign_valid = TRUE;
                                DLDATABASE_AddCampaignNodeToCampaignDatabase(new_campaign_node);
                            }
                        }
                        else
                        {
                            DL_DBG(("ProcessCampaignData : Campaign not applicable status[%d]", status));
                            status = DL_OK;
                            DLDATABASE_DeleteCampaignNode(&new_campaign_node);
                        }
                    }
                    else
                    {
                        DL_DBG(("ProcessCampaignData : Invalid campaign offset[%d] *camp_len[%d]", offset, *campaign_length));
                        status = DL_ERROR;
                        DLDATABASE_DeleteCampaignNode(&new_campaign_node);
                    }
                }
                else
                {
                    DL_FATAL_DBG(("ProcessCampaignData : Failed to create campaign node : campaign_id = %d",campaign_id));
                    status = DL_ERROR;
                }
            }
            else
            {
                status = DL_OK;   /* skip current campaign */
            }
        }
        else if ((syntax_version != DL_CAMPAIGN_SYNTAX_VERSION) && (*campaign_length <= data_length))
        {
            DL_DBG(("ProcessCampaignData : Skip current campaign with syntax_version[%d]", syntax_version));
            status = DL_OK; /* Syntax_version reserved for future use */
        }
        else
        {
            DL_DBG(("ProcessCampaignData : Invalid Campaign Data\n"));
        }
    }
    else
    {
        DL_DBG(("ProcessCampaignData : Invalid Input parameters data = %ld, data_length = %ld",data,data_length));
    }

    return status;

}

static DL_STATUS ProcessTemplateData(UBYTE* data,_in_ ULONG data_length, _out_ USHORT* template_length)
{
    DL_STATUS status = DL_OK;
    USHORT offset = 0;
    USHORT short_data = 0;
    USHORT syntax_version = 0;
    ULONG template_id = 0;
    ULONG template_instance_id = 0;
    UBYTE template_version = 0;
    DL_TEMPLATE_LIST_NODE*  new_template_node = NULL;
    DL_TEMPLATE* existing_template = NULL;
    USHORT asset_data_length = 0;

    if((data != NULL) && (data_length != 0) && (template_length != NULL))
    {
        status = DL_ERROR;
        DLUTIL_GetShortFromByteArray(data,&short_data);
        syntax_version = GET_FIRST_NIBBLE_OF_SHORT(short_data);
        DL_DBG(("ProcessTemplateData : syntax_version [%d]",syntax_version));

        *template_length = GET_LAST_THREE_NIBBLES_OF_SHORT(short_data);
        DL_DBG(("ProcessTemplateData : template_length [%d]",*template_length));
        *template_length += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

        if((syntax_version == DL_TEMPLATE_SYNTAX_VERSION) && (*template_length <= data_length))
        {
            template_version = data[offset];
            offset++;
            DL_DBG(("ProcessTemplateData : template_version [%d]",template_version));

            DLUTIL_GetUnsignedIntFromByteArray((data + offset), &template_id);
            offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
            DL_DBG(("ProcessTemplateData : template_id [%d]",template_id));

            DLUTIL_GetUnsignedIntFromByteArray((data + offset), &template_instance_id);
            offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
            DL_DBG(("ProcessTemplateData : template_instance_id [%d]",template_instance_id));

            existing_template = DLDATABASE_GetTemplateFromTemplateDatabase(template_instance_id);

            if((existing_template == NULL) ||
                (existing_template->template_version != template_version))
            {
                DL_DBG(("ProcessTemplateData : New Template or Updated Template"));

                new_template_node = DLDATABASE_CreateTempTemplateNode();
                if(new_template_node != NULL)
                {
                    new_template_node->dl_template.template_instance_id = template_instance_id;
                    new_template_node->dl_template.template_id= template_id;
                    new_template_node->dl_template.template_version = template_version;

                    status = ProcessTemplateAssetData((data + offset),(*template_length - offset),
                                &new_template_node->dl_template.num_assets,
                                &new_template_node->dl_template.asset_list,&asset_data_length);

                    if((status == DL_OK) && (new_template_node->dl_template.num_assets != 0))
                    {
                        offset += asset_data_length;
                    }
                    else if((status == DL_OK) && (new_template_node->dl_template.num_assets == 0))
                    {
                        offset = *template_length;
                        status = DL_ERROR;
                        DL_DBG(("ProcessTemplateData : Not required. status[0x%x] num_assets[%d]",status,new_template_node->dl_template.num_assets));
                    }
                    else
                    {
                        DL_DBG(("ProcessTemplateData : Failed to ProcessTemplateAssetData status[0x%x] num_assets[%d]",status,new_template_node->dl_template.num_assets));
                    }

                    if(offset == *template_length)
                    {
                        if (status == DL_OK)
                        {
                            new_template_node->dl_template.is_template_valid = TRUE;
                            DLDATABASE_AddTemplateNodeToTemplateDatabase(new_template_node);
                        }
                        else
                        {
                            DL_DBG(("ProcessTemplateData : Template not applicable status[%d]", status));
                            status = DL_OK;
                            DLDATABASE_DeleteTemplateNode(&new_template_node);
                        }
                    }
                    else
                    {
                        DL_DBG(("ProcessTemplateData : Invalid template offset[%d] *template_len[%d]", offset, *template_length));
                        status = DL_ERROR;
                        DLDATABASE_DeleteTemplateNode(&new_template_node);
                    }
                }
                else
                {
                    DL_FATAL_DBG(("ProcessTemplateData : Failed to create Template node : template_instance_id = %d",template_instance_id));
                    status = DL_ERROR;
                }
            }
            else
            {
                DL_DBG(("ProcessTemplateData : Template already exists : template_instance_id = %d",template_instance_id));
                existing_template->is_template_valid = TRUE;
                status = DL_OK;
            }
        }
        else if((syntax_version != DL_TEMPLATE_SYNTAX_VERSION) && (*template_length <= data_length))
        {
            DL_DBG(("ProcessTemplateData : Invalid Systax Versionb = %d\n",syntax_version));
            status = DL_OK; /* Syntax_version reserved for future use */
        }
        else
        {
            DL_DBG(("ProcessTemplateData : Invalid Template Data\n"));
        }
    }
    else
    {
        DL_DBG(("ProcessTemplateData : Invalid Input parameters data = %ld, data_length = %ld",data,data_length));
    }

    return status;

}

static BOOLEAN IsAssetTypeSupported(ULONG asset_type)
{
    BOOLEAN is_supported = TRUE;
    switch (asset_type)
    {
        case DL_ASSET_TYPE_VIDEO:
        case DL_ASSET_TYPE_IMAGE:
        case DL_ASSET_TYPE_TEXT:
            break;
        default:
            is_supported = FALSE;
            break;
    }

    DL_DBG(("IsAssetTypeSupported: asset_type[%d], is_supported[%d]", asset_type, is_supported));
    return is_supported;
}

static DL_STATUS ProcessAssets(_in_ UBYTE* asset_data, _in_ ULONG data_length,_in_ DL_ASSET *dl_asset)
{

    DL_STATUS status = DL_ERROR;
    ISO639 lang_code = {{0}};

    switch(dl_asset->asset_type)
    {
       case DL_ASSET_TYPE_VIDEO:
           status = ProcessVideoAsset(asset_data, data_length,
                       dl_asset->asset.video_asset);
           break;

       case DL_ASSET_TYPE_IMAGE:
           status = ProcessImageAsset(asset_data, data_length,
                       dl_asset->asset.image_asset,&lang_code);
           break;

       case DL_ASSET_TYPE_TEXT:
           status = ProcessTextAsset(asset_data,data_length,
                       dl_asset->asset.text_asset,&lang_code);

           if(status == DL_OK)
           {
               dl_asset->fetch_status = DL_ASSET_FETCH_STATUS_ACQUIRED;
           }
           break;

       default:
           DL_DBG(("ProcessAssets : Unsupported asset asset_type "));
           break;
    }
    dl_asset->lang_code=lang_code;
    DL_DBG(("ProcessAssets : : lang_code = %c%c%c",lang_code.lang[0], lang_code.lang[1],lang_code.lang[2]));
    DL_DBG(("ProcessAssets :  status = %d",status));
    return status;

}
static DL_STATUS ProcessCampaignAssetData(_in_ UBYTE* data, _in_ ULONG data_length,
                        _out_ UBYTE* num_of_assets, _out_ DL_CAMPAIGN_ASSET_INFO*** campaign_asset_list,_out_ USHORT *asset_data_length)
{
    DL_STATUS status = DL_ERROR;
    USHORT offset = 0;
    UBYTE total_num_assets = 0;
    UBYTE asset_index = 0;
    ULONG asset_id = 0;
    USHORT asset_length = 0;
    ULONG asset_type = DL_ASSET_TYPE_INVALID;
    DL_ASSET_LIST_NODE* new_asset_node  = NULL;
    DL_CAMPAIGN_ASSET_INFO* campaign_asset_info = NULL;
    DL_ASSET* dl_asset = NULL;

    if((data != NULL) && (data_length != 0) && (num_of_assets != NULL) && (campaign_asset_list != NULL))
    {
        total_num_assets = data[offset];

        if(total_num_assets != 0)
        {
            offset++;
            DL_DBG(("ProcessCampaignAssetData : Number of assets [%d]",total_num_assets));

            status = DLUTIL_Malloc((total_num_assets * sizeof(DL_CAMPAIGN_ASSET_INFO *)), (void**)campaign_asset_list);

            for( ;(asset_index < total_num_assets) && (status == DL_OK); asset_index++)
            {
                DLUTIL_GetUnsignedIntFromByteArray(data+offset, &asset_id);
                offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                DLUTIL_GetShortFromByteArray((data + offset), &asset_length);
                asset_length = GET_LAST_THREE_NIBBLES_OF_SHORT(asset_length);
                offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                asset_type = (DL_ASSET_TYPE)data[offset];
                if (IsAssetTypeSupported(asset_type) == TRUE)
                {
                    dl_asset = DLDATABASE_GetAssetFromAssetDatabase(asset_id);
                    if(dl_asset == NULL)
                    {
                        new_asset_node = DLDATABASE_CreateTempAssetNode(asset_type);
                        if(new_asset_node != NULL)
                        {
                            new_asset_node->asset.asset_id = asset_id;
                            DL_DBG(("ProcessCampaignAssetData : New asset : asset_id = %ld, asset_type = %d",
                                    asset_id,asset_type));

                           status=ProcessAssets(data + offset,data_length - offset,&new_asset_node->asset);

                            if(status == DL_OK)
                            {
                                if ((IsAssetApplicable(&new_asset_node->asset) == TRUE) &&
                                    ((status = DLUTIL_Malloc(sizeof(DL_CAMPAIGN_ASSET_INFO),(void**)&campaign_asset_info))==DL_OK))
                                {
                                    new_asset_node->asset.num_references++;
                                    (*campaign_asset_list)[*num_of_assets] = campaign_asset_info;
                                    (*campaign_asset_list)[*num_of_assets]->dl_asset = &(new_asset_node->asset);
                                    (*campaign_asset_list)[*num_of_assets]->is_showed = FALSE;
                                    *num_of_assets = *num_of_assets + 1;
                                    DLDATABASE_AddAssetNodeToAssetDatabase(new_asset_node);
                                }
                                else
                                {
                                    DL_DBG(("ProcessCampaignAssetData : Deleting node with asset_id = %ld", asset_id));
                                    DLDATABASE_DeleteAssetNode(&new_asset_node);
                                }
                            }
                            else
                            {
                                DL_DBG(("ProcessCampaignAssetData : Deleting node with asset_id = %ld", asset_id));
                                DLDATABASE_DeleteAssetNode(&new_asset_node);
                            }
                        }
                        else
                        {
                            DL_DBG(("ProcessCampaignAssetData : Unable to allocate memory for new asset "));
                            status = DL_ERROR;
                        }
                    }
                    else
                    {
                        DL_DBG(("ProcessCampaignAssetData : Asset[%ld] already exists ", dl_asset->asset_id));
                        status=ProcessAssets(data + offset,data_length - offset,dl_asset);

                        if ((IsAssetApplicable(dl_asset) == TRUE) &&
                            ((status = DLUTIL_Malloc(sizeof(DL_CAMPAIGN_ASSET_INFO),(void**)&campaign_asset_info))==DL_OK))

                        {
                            dl_asset->num_references++;
                            (*campaign_asset_list)[*num_of_assets] = campaign_asset_info;
                            (*campaign_asset_list)[*num_of_assets]->dl_asset = dl_asset;
                            (*campaign_asset_list)[*num_of_assets]->is_showed = FALSE;
                            *num_of_assets = *num_of_assets + 1;
                        }
                        else
                        {
                            DL_DBG(("ProcessCampaignAssetData : asset_id = %ld not applicable", asset_id));
                        }
                    }
                }
                else
                {
                    /*  Skip this asset, in future new asset type maybe require supported.
                        returning DL_OK so that the other campaigns will be processed.
                     */
                    status = DL_OK;
                    DL_DBG(("ProcessCampaignAssetData : skip asset with asset_type[%d]", asset_type));
                }

                offset = offset + asset_length;

                if(offset > data_length)
                {
                    status = DL_ERROR;
                    break;
                }
            }

            *asset_data_length = offset;
        }
        else
        {
            /*  Some issues in the HE wherein the number of assets is 0 for a campaign.
                returning DL_OK so that the other campaigns will be processed.
             */
            status = DL_OK;
            DL_DBG(("ProcessCampaignAssetData : total_num_assets is 0"));
        }
    }
    else
    {
        DL_DBG(("ProcessCampaignAssetData : Invalid Input parameters data = %ld, data_length = %ld",data,data_length));
    }

    return status;
}

static DL_STATUS ProcessTemplateAssetData(_in_ UBYTE* data, _in_ ULONG data_length,
                        _out_ UBYTE* num_of_assets, _out_ DL_ASSET*** tempalte_asset_list,_out_ USHORT *asset_data_length)
{
    DL_STATUS status = DL_ERROR;
    USHORT offset = 0;
    UBYTE total_num_assets = 0;
    UBYTE asset_index = 0;
    ULONG asset_id = 0;
    USHORT asset_length = 0;
    ULONG asset_type = DL_ASSET_TYPE_INVALID;
    DL_ASSET_LIST_NODE* new_asset_node  = NULL;
    DL_ASSET* dl_asset = NULL;
    ISO639 lang_code = {{0}};

    if((data != NULL) && (data_length != 0) && (num_of_assets != NULL) && (tempalte_asset_list != NULL))
    {
        total_num_assets = data[offset];
        offset++;
        DL_DBG(("ProcessTemplateAssetData : Number of assets [%d]",total_num_assets));

        status = DLUTIL_Malloc((total_num_assets * sizeof(DL_ASSET *)), (void**)tempalte_asset_list);

        for( ;(asset_index < total_num_assets) && (status == DL_OK); asset_index++)
        {
            DLUTIL_GetUnsignedIntFromByteArray(data+offset, &asset_id);
            offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

            DLUTIL_GetShortFromByteArray((data + offset), &asset_length);
            asset_length = GET_LAST_THREE_NIBBLES_OF_SHORT(asset_length);
            offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

            asset_type = (DL_ASSET_TYPE)data[offset];
            if (IsAssetTypeSupported(asset_type) == TRUE)
            {
                dl_asset = DLDATABASE_GetAssetFromAssetDatabase(asset_id);
                if(dl_asset == NULL)
                {
                    new_asset_node = DLDATABASE_CreateTempAssetNode(asset_type);
                    if(new_asset_node != NULL)
                    {
                        new_asset_node->asset.asset_id = asset_id;
                        DL_DBG(("ProcessTemplateAssetData : New asset : asset_id = %ld, asset_type = %d",
                                asset_id,asset_type));

                        switch(asset_type)
                        {
                            case DL_ASSET_TYPE_VIDEO:
                                status = ProcessVideoAsset((data + offset), (data_length - offset),
                                            new_asset_node->asset.asset.video_asset);
                                break;

                            case DL_ASSET_TYPE_IMAGE:
                                status = ProcessImageAsset((data + offset), (data_length - offset),
                                            new_asset_node->asset.asset.image_asset,&lang_code);
                                break;

                            case DL_ASSET_TYPE_TEXT:
                                status = ProcessTextAsset((data + offset), (data_length - offset),
                                            new_asset_node->asset.asset.text_asset,&lang_code);

                                if(status == DL_OK)
                                {
                                    new_asset_node->asset.fetch_status = DL_ASSET_FETCH_STATUS_ACQUIRED;
                                }
                                break;

                            default:
                                DL_DBG(("ProcessTemplateAssetData : Unsupported asset asset_type "));
                                status = DL_ERROR;
                                break;
                        }

                        if(status == DL_OK)
                        {
                            new_asset_node->asset.lang_code = lang_code;
                            if((IsAssetApplicable(&new_asset_node->asset) == TRUE))
                            {
                                (*tempalte_asset_list)[*num_of_assets] = &(new_asset_node->asset);
                                new_asset_node->asset.num_references++;
                                *num_of_assets = *num_of_assets + 1;
                                DLDATABASE_AddAssetNodeToAssetDatabase(new_asset_node);
                            }
                        }
                        else
                        {
                            DLDATABASE_DeleteAssetNode(&new_asset_node);
                        }
                    }
                    else
                    {
                        DL_DBG(("ProcessTemplateAssetData : Unable to allocate memory for new asset "));
                        status = DL_ERROR;
                    }
                }
                else
                {
                    DL_DBG(("ProcessTemplateAssetData : Asset already exists "));
                    status=ProcessAssets(data + offset,data_length - offset,dl_asset);
                    if(IsAssetApplicable(dl_asset) == TRUE)
                    {
                        (*tempalte_asset_list)[*num_of_assets] = dl_asset;
                        dl_asset->num_references++;
                        *num_of_assets = *num_of_assets + 1;
                    }
                    else
                    {
                        status = DL_OK;
                    }
                }
            }
            else
            {
                /*  Skip this asset, in future new asset type maybe require supported.
                    returning DL_OK so that the other campaigns will be processed.
                 */
                status = DL_OK;
                DL_DBG(("ProcessTemplateAssetData : skip asset with asset_type[%d]", asset_type));
            }

            offset = offset + asset_length;

            if(offset > data_length)
            {
                status = DL_ERROR;
                break;
            }
        }

        *asset_data_length = offset;
    }
    else
    {
        DL_DBG(("ProcessTemplateAssetData : Invalid Input parameters data = %ld, data_length = %ld",data,data_length));
    }

    return status;
}

static DL_STATUS ProcessVideoAsset(_in_ UBYTE* video_asset_data, _in_ ULONG data_length,
                                _in_out_ DL_VIDEO_ASSET* video_asset)
{
    DL_STATUS status = DL_OK;
    ULONG offset = 0;
    DL_VIDEO_RESOLUTION video_resolution = DL_VIDEO_RESOLUTION_1080_I;

    if((video_asset_data != NULL) && (data_length !=0) && (video_asset != NULL))
    {
        /*Skip Asset Type */
        offset++;

        /*Skip Asset data length */
        offset++;

        DLUTIL_GetUnsignedIntFromByteArray((video_asset_data + offset), &(video_asset->encoding_profile));
        offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DL_DBG(("ProcessVideoAsset : encoding_profile = 0x%x", video_asset->encoding_profile));

        DLUTIL_GetUnsignedIntFromByteArray((video_asset_data + offset), &(video_asset->duration_seconds));
        offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DL_DBG(("ProcessVideoAsset : duration_seconds = %d", video_asset->duration_seconds));

        /* skip duration frames */
        offset++;

        /* skip frame rate */
        offset++;

        video_asset->is_persistable = TRUE;
        if (DL_INVAILID_ENCODING_PROFILE != video_asset->encoding_profile)
        {
            video_resolution = (DL_VIDEO_RESOLUTION)GET_BITS_FIELD(video_asset->encoding_profile,\
                DL_VIDEO_RESOLUTION_START_BIT, DL_VIDEO_RESOLUTION_END_BIT);

            switch (video_resolution)
            {
                case DL_VIDEO_RESOLUTION_480_I:
                case DL_VIDEO_RESOLUTION_576_I:
                    video_asset->is_hd = FALSE;
                    break;

                case DL_VIDEO_RESOLUTION_720_P:
                case DL_VIDEO_RESOLUTION_1080_I:
                case DL_VIDEO_RESOLUTION_1080_P:
                    video_asset->is_hd = TRUE;
                    break;

                default:
                    DL_DBG(("ProcessVideoAsset: Invalid resolution setting in HE"));
                    break;
            }
        }
        else
        {
            DL_DBG(("ProcessVideoAsset: Invalid encoding profile setting in HE"));
        }

        DL_DBG(("ProcessVideoAsset : is_hd = %d", video_asset->is_hd));
        video_asset->file_name = NULL;
        video_asset->file_name_length = 0;
    }
    else
    {
        DL_DBG(("ProcessVideoAsset : Invalid Input parameters data = %ld, data_length = %ld",
                video_asset_data,data_length));
        status = DL_ERROR;
    }

    return status;
}

static DL_STATUS ProcessImageAsset(_in_ UBYTE* image_asset_data, _in_ ULONG data_length,
                                _in_out_ DL_IMAGE_ASSET* image_asset,_out_ ISO639* lang_code)
{
    DL_STATUS status = DL_ERROR;
    ULONG offset = 0;

    if((image_asset_data != NULL) && (data_length !=0) && (image_asset != NULL) && (lang_code != NULL))
    {
        /*Skip Asset Type */
        offset++;

        /*Skip Asset data length */
        offset++;

        image_asset->is_hd = GET_NTH_BIT_FROM_BYTE(1,(image_asset_data[offset]));
        DL_DBG(("ProcessImageAsset : is_hd = %d",image_asset->is_hd));

        image_asset->is_pallette_file_used  = GET_NTH_BIT_FROM_BYTE(2,(image_asset_data[offset]));
        DL_DBG(("ProcessImageAsset : is_pallette_file_used = %d",image_asset->is_pallette_file_used));

#ifdef FEATURE_NGBH_SUPPORT
        image_asset->is_persistable = TRUE;
#else
        image_asset->is_persistable = GET_NTH_BIT_FROM_BYTE(3,(image_asset_data[offset]));
#endif
        DL_DBG(("ProcessImageAsset : is_persistable = %d",image_asset->is_persistable));

        offset++;

        image_asset->image_type = image_asset_data[offset];
        offset++;

        status = DLUTIL_MemCpy((void*)(lang_code->lang),(void*)(image_asset_data + offset), 3);
        offset = offset + 3;
        DL_DBG(("ProcessImageAsset : lang_code.lang [%c%c%c]",
                lang_code->lang[0],lang_code->lang[1],lang_code->lang[2]));

        DLUTIL_GetShortFromByteArray((image_asset_data + offset), &(image_asset->width));
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DL_DBG(("ProcessImageAsset : width = %d",image_asset->width));

        DLUTIL_GetShortFromByteArray((image_asset_data + offset), &(image_asset->height));
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DL_DBG(("ProcessImageAsset : height = %d",image_asset->height));

        DLUTIL_GetShortFromByteArray((image_asset_data + offset), &(image_asset->duration));
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DL_DBG(("ProcessImageAsset : duration = %d",image_asset->duration));

        image_asset->file_name = NULL;
        image_asset->file_name_length = 0;
    }
    else
    {
        DL_DBG(("ProcessImageAsset : Invalid Input parameters data = %ld, data_length = %ld",
                image_asset_data,data_length));
    }

    return status;
}

static DL_STATUS ProcessTextAsset(_in_ UBYTE* text_asset_data, _in_ ULONG data_length,
                                _in_out_ DL_TEXT_ASSET* text_asset,_out_ ISO639* lang_code)
{
    DL_STATUS status = DL_ERROR;
    ULONG offset = 0;
    UBYTE text_length = 0;

    if((text_asset_data != NULL) && (data_length != 0) && (text_asset != NULL) && (lang_code != NULL))
    {
        /*Skip Asset Type */
        offset++;

        /*Skip Asset data length */
        offset++;

        status = DLUTIL_MemCpy((void*)(lang_code->lang),(void*)(text_asset_data + offset), 3);
        offset = offset + 3;
        DL_DBG(("ProcessImageAsset : lang_code.lang [%c%c%c]",
                lang_code->lang[0],lang_code->lang[1],lang_code->lang[2]));


        text_length = text_asset_data[offset];
        offset++;
        DL_DBG(("ProcessTextAsset : text_length = 0x%x",text_length));

        text_asset->text = text_asset_data + offset;
        text_asset->text_length = text_length;
    }
    else
    {
        DL_DBG(("ProcessTextAsset : Invalid Input parameters data = %ld, data_length = %ld",
                text_asset_data,data_length));
    }

    return status;
}

static DL_STATUS ProcessCampaignDescriptors(_in_ UBYTE* context_data,_in_ ULONG data_length,
                                        _out_ DL_CAMPAIGN *campaign, _in_out_ BOOLEAN *is_campaign_applicable)
{
    DL_STATUS status = DL_ERROR;
    USHORT offset = 0;
    USHORT subscriber_id_offset = 0;
    DL_CAMPAIGN_DESC_TYPE descriptor_type = 0;
    ULONG duration = 0;
    ULONG asset_id = 0;
    ULONG campaign_subscriber_id = 0;
    ULONG subscriber_id = 0;
    USHORT profile_id = 0;
    UBYTE count = 0;
    UBYTE linkage_length = 0;
    UBYTE descriptor_length = 0;
    UBYTE expression_length = 0;
    UBYTE num_of_subscribers = 0;
    BOOLEAN is_profile_desc_found = FALSE;
    BOOLEAN is_subscriber_desc_found = FALSE;

    DL_CAMPAIGN_CONTEXT_NODE* new_campaign_context_node = NULL;

    if((context_data != NULL) && (data_length != 0) && (campaign != NULL) && (is_campaign_applicable != NULL))
    {
        status = DL_OK;
        *is_campaign_applicable = FALSE;
        while((status == DL_OK) && (offset < data_length))
        {
            descriptor_type = (DL_CAMPAIGN_DESC_TYPE)context_data[offset];
            offset++;
            descriptor_length = context_data[offset];
            offset++;

            switch(descriptor_type)
            {
                case DL_CAMPAIGN_DESC_TYPE_PROFILE:
                    is_profile_desc_found = TRUE;
                    if(*is_campaign_applicable == FALSE)
                    {
                        DLUTIL_GetShortFromByteArray((context_data + offset), &profile_id);
                        *is_campaign_applicable = DLDATABASE_IsProfileApplicable(profile_id);
                        DL_DBG(("ProcessCampaignDescriptors : DL_CAMPAIGN_DESC_TYPE_PROFILE profile_id [0x%x] is_campaign_applicable [0x%x]",
                                profile_id,*is_campaign_applicable));
                    }
                    offset += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                    break;

                case DL_CAMPAIGN_DESC_TYPE_CONTEXT:
                    expression_length =  context_data[offset];
                    DL_DBG(("ProcessCampaignDescriptors : DL_CAMPAIGN_DESC_TYPE_CONTEXT expression_length  = %d",expression_length));
                    DLUTIL_Malloc(sizeof(DL_CAMPAIGN_CONTEXT_NODE), (void*)&new_campaign_context_node);
                    if(new_campaign_context_node !=  NULL)
                    {
                        new_campaign_context_node->exp_length = expression_length;

                        new_campaign_context_node->expression = (context_data + offset + 1);

                        /* Add New node as the head of campaign context list */
                        new_campaign_context_node->next = campaign->campaign_context_node;
                        campaign->campaign_context_node = new_campaign_context_node;
                    }
                    new_campaign_context_node =  NULL;
                    offset += descriptor_length;
                    break;

                case DL_CAMPAIGN_DESC_TYPE_PLAYOUT:
                    /* skip maxImpressions and maxImpressionsInTimePeriod */
                    offset += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                    /* Minutes */
                    DLUTIL_GetShortFromByteArray((context_data + offset), &campaign->popup_desc.ad_repeat_time);
                    offset += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                    /*Skip timePeriodInDays*/
                    offset++;
                    DL_DBG(("ProcessCampaignDescriptors : Playout Seperation[%d]",campaign->popup_desc.ad_repeat_time));
                    break;

                case DL_CAMPAIGN_DESC_TYPE_LINKAGE:
                    DL_DBG((" LINKAGE DESC in campaign manifest"));
                    DLUTIL_GetUnsignedIntFromByteArray((context_data + offset), &asset_id);
                    offset = offset + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                    /* +1 to skip linkage type */
                    linkage_length = context_data[offset + 1];


                    /* LinkageType and Length is added along with Data */
                    linkage_length += 2;

                    for (count = 0; count < campaign->num_assets; count++)
                    {
                        if ((asset_id == DL_INVALID_ASSET_ID) || (asset_id == campaign->asset_list[count]->dl_asset->asset_id))
                        {
                            campaign->asset_list[count]->link = context_data + offset;
                            campaign->asset_list[count]->link_length = linkage_length;
                            DL_DBG(("ProcessCampaignDescriptors : url[%s] asset_id[%d]",
                                            campaign->asset_list[count]->link, asset_id));
                        }
                    }
                    offset += linkage_length;
                    break;

                case DL_CAMPAIGN_DESC_TYPE_POPUP:
                    /* workaround to extract 24 bits from last 4 bytes */
                    offset--;

                    DLUTIL_GetUnsignedIntFromByteArray((context_data + offset), &duration);
                    campaign->popup_desc.display_duration = GET_N_BYTES_OF_LONG(duration,1,0);
                    offset += DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                    DL_DBG(("ProcessCampaignDescriptors : Auto Trigger Duration[%d]",campaign->popup_desc.display_duration));
                    break;

                case DL_CAMPAIGN_DESC_TYPE_AMS:
                     campaign->is_ams_enabled= TRUE;
                     DL_DBG(("ProcessCampaignDescriptors : AMS enabled [%d]",campaign->is_ams_enabled));
                     break;

                case DL_CAMPAIGN_DESC_TYPE_SUBSCRIBER:
                    is_subscriber_desc_found = TRUE;

                    num_of_subscribers = context_data[offset] & 0x3F;
                    subscriber_id_offset = offset + 1;
                    subscriber_id = DLUTIL_GetSubscriberId();

                    DL_DBG(("ProcessCampaignDescriptors : Subscriber id[%d] Num Of Subscribers[%d]",
                        subscriber_id, num_of_subscribers));

                    if ((1 + (num_of_subscribers * DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES)) == descriptor_length)
                    {
                        for (count = 0; ((count <= num_of_subscribers) && (*is_campaign_applicable == FALSE)) ;
                            count++)
                        {
                            DLUTIL_GetUnsignedIntFromByteArray(context_data + subscriber_id_offset, &campaign_subscriber_id);
                            subscriber_id_offset += DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            *is_campaign_applicable = (campaign_subscriber_id == subscriber_id);
                            DL_DBG(("ProcessCampaignDescriptors : Targeted Subscriber id[%d] is_campaign_applicable[%d]",
                                campaign_subscriber_id, *is_campaign_applicable));
                        }
                    }
                    else
                    {
                        status = DL_ERROR;
                        DL_ERROR_DBG(("ProcessCampaignDescriptors : Invalid DL_CAMPAIGN_DESC_TYPE_SUBSCRIBER payload"));
                    }

                    offset += descriptor_length;
                    break;

                default:
                    /* Skip unsupported descriptor: new descriptor maybe require supported in future*/
                    offset += descriptor_length;
                    DL_DBG(("ProcessCampaignDescriptors : Invalid descriptor type[%d]", descriptor_type));
                    break;
            }
        }

        if(is_profile_desc_found == FALSE && is_subscriber_desc_found == FALSE)
        {
            /*  No profile desc in campaign --> the campaign is applicable for all profiles */
            *is_campaign_applicable = TRUE;
        }
    }
    else
    {
        DL_DBG(("ProcessCampaignDescriptors : Invalid Input parameters data = %ld, data_length = %ld",
                context_data,data_length));
    }

    return status;
}

static DL_STATUS ProcessAdtData(_in_ UBYTE *adt_data , _in_ USHORT adt_length,
                                _in_ DL_ADT_DESCRIPTOR *adt_descriptor)
{
    DL_STATUS status = DL_ERROR;
    USHORT attribute_index = 0;
    USHORT offset = 0;
    USHORT attribute_locator_size = 0;

    DL_DBG(("ProcessAdtData : adt_length = [%x]",adt_length));

    if ((adt_data == NULL) || (adt_descriptor == NULL))
    {
        DL_DBG(("ProcessAdtData : adt_data or adt_descriptor is NULL"));
        return DL_ERROR;
    }

    /* Version of ADT */
    adt_descriptor->version = adt_data[offset];
    offset++;

    /* HE attribute Version --Currently Not supported  */
    offset++;

    /* Number of attributes in ADT */
    DLUTIL_GetShortFromByteArray((adt_data + offset),
        &(adt_descriptor->num_of_attributes));
    offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

    status = DLUTIL_Malloc((adt_descriptor->num_of_attributes) * sizeof(DL_ATTRIBUTE),
                        (void*)&(adt_descriptor->attribute_list));

    DL_DBG(("ProcessAdtData : Num of Attributes = [0x%x]",adt_descriptor->num_of_attributes));

    for (attribute_index = 0;
        ((attribute_index < adt_descriptor->num_of_attributes) && (status == DL_OK));
        attribute_index++)
    {
        /* Attribute ID */
        DLUTIL_GetShortFromByteArray((adt_data + offset),
            &(adt_descriptor->attribute_list[attribute_index].attribute_id));
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

        /* Attribute Data Type */
        adt_descriptor->attribute_list[attribute_index].attribute_data_type =
                adt_data[offset];
        offset++;

        /* Attribute Locator Type */
        adt_descriptor->attribute_list[attribute_index].attribute_locator.locator_type =
            adt_data[offset];
        offset++;

        /* Attribute Locator Size */
        DLUTIL_GetShortFromByteArray((adt_data + offset), &attribute_locator_size);
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

        DL_DBG(("ProcessAdtData : attribute_locator_type = [0x%x] attribute_data_type[%d]",
                    adt_descriptor->attribute_list[attribute_index].attribute_locator.locator_type,
                    adt_descriptor->attribute_list[attribute_index].attribute_data_type));

        switch (adt_descriptor->attribute_list[attribute_index].attribute_locator.locator_type)
        {
            case DL_ATTRIBUTE_LOCATOR_TYPE_CA:
                status = ProcessCaAttribute((adt_data + offset),
                    &(adt_descriptor->attribute_list[attribute_index]),
                    attribute_locator_size);
                break;

            case DL_ATTRIBUTE_LOCATOR_TYPE_STB:
                status = ProcessStbAttribute((adt_data + offset),
                    &(adt_descriptor->attribute_list[attribute_index]),
                    attribute_locator_size);
                break;

            default:
                status = DL_ERROR;
                DL_DBG(("parseADT: wrong Attribute loactor Type"));
                break;
        }

        /* Set DL_INVALID_ATTRIBUTE_ID for unsupported Attribute */
        if(status != DL_OK)
        {
            adt_descriptor->attribute_list[attribute_index].attribute_id = DL_INVALID_ATTRIBUTE_ID;
            status = DL_OK;
        }

        offset = offset + attribute_locator_size;
        if(offset > adt_length)
        {
            DL_DBG(("ProcessAdtData : adt_length does not match with the actual"
                    " length parsed"));
            DL_DBG(("ProcessAdtData : actual length parsed = [%d]",offset));
            status = DL_ERROR;
        }
    }

    DL_DBG(("ProcessAdtData : status = [%d]",status));
    return status;
}

static DL_STATUS ProcessCaAttribute(_in_ UBYTE *ca_attribute_data,
                                    _in_ DL_ATTRIBUTE *attribute,
                                    _in_ USHORT ca_attribute_locator_size)
{
    DL_STATUS status = DL_ERROR;
    ULONG offset = 0;
    UBYTE supplimentary_data[DL_MAX_SUPPLIMENTRY_DATA] = {0};
    USHORT region_start_location = 0;
    USHORT verifier_id = 0;
    UBYTE length = 0;
    ULONG temp = 0;
    DL_ATTRIBUTE_VALUE *attribute_value = &(attribute->attribute_locator.attribute_value);

    /* Verifier ID of CA Attribute */
    DLUTIL_GetShortFromByteArray((ca_attribute_data + offset),&verifier_id);
    attribute->attribute_locator.locator.verifier_id = verifier_id;
    offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

    switch(verifier_id)
    {
        case DL_CA_ATTRIBUTE_SERVICE_ID:
            attribute_value->ui16_data = 0;
            status = DL_OK;
            DL_DBG(("ProcessCaAttribute : DL_CA_ATTRIBUTE_SERVICE_ID [0x%x]",attribute_value->ui16_data ));
            break;

        case DL_CA_ATTRIBUTE_BOUQUET_ID:
            status = DLUTIL_GetBouquetID(&attribute_value->ui16_data);
            if (status != DL_OK)
            {
                attribute_value->ui16_data = 0xFFFF;
                status = DL_OK;
                DL_ERROR_DBG(("ProcessCaAttribute : Not able to Read Bouquet Id from Card"));
            }
            DL_DBG(("ProcessCaAttribute : DL_CA_ATTRIBUTE_BOUQUET_ID [0x%x] status = [0x%x]",
                                        attribute_value->ui16_data,status));
            break;

        case DL_CA_ATTRIBUTE_ZIP_CODE:
            attribute_value->byte_array[0] = 8; /* Size of zip code */
            status = DLUTIL_GetZipCode(&attribute_value->byte_array[1]);
            if (status != DL_OK)
            {
                DLUTIL_MemSet((void *)&attribute_value->byte_array[1], 0xFF, attribute_value->byte_array[0]);
                status = DL_OK;
                DL_ERROR_DBG(("ProcessCaAttribute : Not able to Read Zip Code from Card"));
            }
            DL_DBG(("ProcessCaAttribute : DL_CA_ATTRIBUTE_ZIP_CODE [%c%c%c%c%c%c%c%c]",
                        attribute_value->byte_array[1],attribute_value->byte_array[2],
                        attribute_value->byte_array[3],attribute_value->byte_array[4],
                        attribute_value->byte_array[5],attribute_value->byte_array[6],
                        attribute_value->byte_array[7],attribute_value->byte_array[8]));
            break;

        case DL_CA_ATTRIBUTE_REGION_BITS:
            status = DL_OK;

            DLUTIL_MemCpy(supplimentary_data, (ca_attribute_data + offset),
                ca_attribute_locator_size - 2);

            if (f_region_data == NULL)
            {
                status = ReadCARegionBits();
            }

            if((status == DL_OK) && (f_region_data != NULL))
            {
                DLUTIL_GetShortFromByteArray(supplimentary_data,&region_start_location);
                length = supplimentary_data[2];

                DL_DBG(("ProcessCaAttribute : DL_CA_ATTRIBUTE_REGION_BITS start [0x%x] length [0x%x]",region_start_location,length));
                status = DLUTIL_GetRegionBits(region_start_location,length,f_region_data,
                                            &attribute_value->byte_array[1]);
                attribute_value->byte_array[0] = length / 8;
                if(length%8 != 0)
                {
                    attribute_value->byte_array[0] += 1;
                }

                for(length=0;length<attribute_value->byte_array[0];length++)
                {
                    DL_DBG(("ProcessCaAttribute : DL_CA_ATTRIBUTE_REGION_BITS[0x%x] =  0x%x",length,attribute_value->byte_array[length + 1]));
                }
            }

            if(status != DL_OK)
            {
                attribute_value->byte_array[0] = 0;
                status = DL_OK;
                DL_ERROR_DBG(("ProcessCaAttribute : Not able to Read CA Region Bits from Card"));
            }
            else if (attribute->attribute_data_type != DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE)
            {
                /* Region bit will be received in any datatype depending on number of allocated bits
                 * Bytearray will be considered in expression evaluation.
                 */
                DL_DBG(("ProcessCaAttribute : Data type [%d]",attribute->attribute_data_type));

                for(length=0; length<attribute_value->byte_array[0]; length++)
                {
                    temp |= (attribute_value->byte_array[length + 1] << (length*8));
                }

                switch(attribute->attribute_data_type)
                {
                    case DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE:
                        attribute_value->ui32_data = temp;
                        break;

                    case DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE:
                        attribute_value->ui16_data = (USHORT)temp;
                        break;

                    case DL_EXPRESSION_8_BIT_UNSIGNED_INT_DATA_TYPE:
                    case DL_EXPRESSION_BOOLEAN_DATA_TYPE:
                        attribute_value->ui8_data = (UBYTE)temp;
                        break;

                    default:
                        DL_DBG(("ProcessStbAttribute : Wrong Data type [%d]",attribute->attribute_data_type));
                        break;
                }
            }
            break;

        case DL_CA_ATTRIBUTE_REMAINING_ENTITLEMENT_EXPIRATION_DAYS:
            attribute_value->ui16_data = DLUTIL_GetRemainingEntitlementExpirationDays();
            status = DL_OK;

            DL_DBG(("ProcessCaAttribute : DL_CA_ATTRIBUTE_ENTITLEMENT_EXPIRATION_DATE [0x%x]",
                attribute_value->ui16_data ));
            break;

        default:
            DL_DBG(("ProcessCaAttribute : Wrong Verifier ID"));
            break;
    }
    return status;
}

static DL_STATUS ProcessStbAttribute(_in_ UBYTE *stb_attribute_data,
                                     _in_ DL_ATTRIBUTE *attribute,
                                     _in_ USHORT stb_attribute_locator_size)
{
    DL_STATUS status = DL_OK;
    ULONG offset = 0;
    ISO639 epg_language = {0};
    DL_ATTRIBUTE_VALUE *attribute_value = &(attribute->attribute_locator.attribute_value);

    /* Property ID of STB Attribute */
    attribute->attribute_locator.locator.property_id = stb_attribute_data[offset];
    offset++;

    switch(attribute->attribute_locator.locator.property_id)
    {
    case DL_STB_ATTRIBUTE_TYPE_HD_EPG:
#ifdef FEATURE_HDSUPPORT
        attribute_value->ui8_data = TRUE;
#else
        attribute_value->ui8_data = FALSE;
#endif
        DL_DBG(("ProcessStbAttribute : DL_STB_ATTRIBUTE_TYPE_HD_EPG [0x%x]",attribute_value->ui8_data));
        break;

    case DL_STB_ATTRIBUTE_TYPE_HAS_DISK:
        attribute_value->ui8_data = DLUTIL_HasDisk();
        DL_DBG(("ProcessStbAttribute : DL_STB_ATTRIBUTE_TYPE_HAS_DISK [0x%x]",attribute_value->ui8_data));
        break;

        /* Not Supported */
    case DL_STB_ATTRIBUTE_TYPE_HYBRID_BOX:
        attribute_value->ui8_data = 0;
        DL_DBG(("ProcessStbAttribute : DL_STB_ATTRIBUTE_TYPE_HYBRID_BOX [0x%x]",attribute_value->ui8_data));
        break;

    case DL_STB_ATTRIBUTE_TYPE_HARD_DISK_SIZE:
        status = DLUTIL_GetDiskSizeInGB(&attribute_value->ui16_data);
        if (status != DL_OK)
        {
            attribute_value->ui16_data = 0;
            status = DL_OK;
        }
        DL_DBG(("ProcessStbAttribute : DL_STB_ATTRIBUTE_TYPE_HARD_DISK_SIZE [0x%x] status = [%d]",
                                            attribute_value->ui16_data,status));
        break;

    case DL_STB_ATTRIBUTE_TYPE_EPG_LANGUAGE:
        epg_language = DL_GetCurrentLanguage();
        attribute_value->byte_array[0] = sizeof(ISO639);
        DLUTIL_MemCpy((void*)&attribute_value->byte_array[1],
            (void *)&epg_language, sizeof(ISO639));
        DL_DBG(("ProcessStbAttribute : DL_STB_ATTRIBUTE_TYPE_EPG_LANGUAGE [%c%c%c]",
                attribute_value->byte_array[1],
                attribute_value->byte_array[2],
                attribute_value->byte_array[3]));
        break;
        
    case DL_STB_ATTRIBUTE_TYPE_UI_LOOK:
        attribute_value->ui8_data = DLUTIL_GetEPGUILook();
        DL_DBG(("ProcessStbAttribute : DL_STB_ATTRIBUTE_TYPE_UI_LOOK [0x%x], Attr ID [%x]",attribute_value->ui8_data, attribute->attribute_id));
        break;

    default:
        if (stb_attribute_locator_size > 1)
        {
            switch(attribute->attribute_data_type)
            {
                case DL_EXPRESSION_8_BIT_UNSIGNED_INT_DATA_TYPE:
                case DL_EXPRESSION_BOOLEAN_DATA_TYPE:
                    attribute_value->ui8_data = stb_attribute_data[offset];
                    break;

            case DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE:
                DLUTIL_GetShortFromByteArray((stb_attribute_data + offset), &attribute_value->ui16_data);
                break;

            case DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE:
                DLUTIL_GetUnsignedIntFromByteArray((stb_attribute_data + offset), &attribute_value->ui32_data);
                break;

            case DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE:
                attribute_value->byte_array[0] = stb_attribute_locator_size - 1;
                DLUTIL_MemCpy((void*)&attribute_value->byte_array[1],
                    (void*)(stb_attribute_data + offset), stb_attribute_locator_size - 1);
                break;

            default:
                status = DL_ERROR;
                DL_DBG(("ProcessStbAttribute : Wrong Data type [%d]",attribute->attribute_data_type));
                break;
            }
        }
        else
        {
            status = DL_ERROR;
            DL_DBG(("ProcessStbAttribute : No default information"));
        }
        DL_DBG(("ProcessStbAttribute : Default Property ID"));
        break;
    }

    return status;
}

static DL_STATUS ProcessTargetProfileData(_in_ UBYTE *target_profile_data,
                                          _in_ USHORT target_profile_length,
                                          _in_ DL_TARGET_PROFILE_DESCRIPTOR *target_profile_descriptor)
{
    DL_STATUS status = DL_ERROR;
    USHORT offset = 0;
    USHORT profile_number_index = 0;

    DL_DBG(("ProcessTargetProfileData : target_profile_length = [0x%x]",target_profile_length));

    if ((target_profile_data == NULL) || (target_profile_descriptor == NULL))
    {
        DL_DBG(("ProcessTargetProfileData : target_profile_data or "
                "target_profile_descriptor is NULL"));
        return DL_ERROR;
    }

    /* Version of Target Profile */
    target_profile_descriptor->version = target_profile_data[offset];
    offset++;

    DLUTIL_GetShortFromByteArray((target_profile_data + offset),&(target_profile_descriptor->num_of_target_profiles));
    offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

    status = DLUTIL_Malloc((target_profile_descriptor->num_of_target_profiles) * sizeof(DL_PROFILE_LIST),
                        (void*)&(target_profile_descriptor->profile_list));

    DL_DBG(("ProcessTargetProfileData : num_of_target_profiles = [0x%x]",target_profile_descriptor->num_of_target_profiles));

    for(profile_number_index = 0;
            (status == DL_OK) &&(profile_number_index < target_profile_descriptor->num_of_target_profiles);
            profile_number_index++)
    {
        /* Target Profile ID */
        DLUTIL_GetShortFromByteArray((target_profile_data + offset),
            &(target_profile_descriptor->profile_list[profile_number_index].target_profile_id));
        offset = offset + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

        DL_DBG(("ProcessTargetProfileData : target_profile_id = [0x%x]",
                    target_profile_descriptor->profile_list[profile_number_index].target_profile_id));

        /*Target Profile Bit Offset*/
        offset = offset + 1;

        /* Profile Expression Length */
        target_profile_descriptor->profile_list[profile_number_index].profile_expression_length =
            target_profile_data[offset];
        offset++;
        DL_DBG(("ProcessTargetProfileData : profile_expression_length = [0x%x]",
                    target_profile_descriptor->profile_list[profile_number_index].profile_expression_length));

        /* Profile Expression */
        target_profile_descriptor->profile_list[profile_number_index].profile_expression = target_profile_data + offset;
        offset = offset + target_profile_descriptor->profile_list[profile_number_index].profile_expression_length;

        if(offset > target_profile_length)
        {
            DL_DBG(("ProcessTargetProfileData : target_profile_length does not "
                    "match with the actual length parsed"));
            DL_DBG(("ProcessTargetProfileData : actual length parsed = [%d]",offset));
            status = DL_ERROR;
        }
    }

    DL_DBG(("ProcessTargetProfileData : status = [%d]",status));
    return status;
}

static DL_STATUS PrepareProfileDatabase(_in_ DL_ADT_DESCRIPTOR *adt_descriptor,
                                        _in_ DL_TARGET_PROFILE_DESCRIPTOR *target_profile_descriptor)
{
    DL_STATUS status = DL_ERROR;
    USHORT profile_index = 0;
    ULONG is_expression_valid = FALSE;

    if ((adt_descriptor == NULL) || (target_profile_descriptor == NULL))
        return DL_ERROR;

    for (profile_index = 0; profile_index < target_profile_descriptor->num_of_target_profiles ;
            profile_index++)
    {
        is_expression_valid = FALSE;
        status = EvaluateProfileExpression(adt_descriptor,
            target_profile_descriptor->profile_list[profile_index], &is_expression_valid);

        DL_DBG(("PrepareProfileDatabase : profileId [0x%x] is_expression_valid [0x%x]",
                   target_profile_descriptor->profile_list[profile_index].target_profile_id,is_expression_valid));
        if (status == DL_OK)
        {
            if (is_expression_valid)
            {
                status = DLDATABASE_AddProfileToDatabase(
                    target_profile_descriptor->profile_list[profile_index].target_profile_id);
            }
        }
        else
        {
            DL_DBG(("PrepareProfileDatabase : EvaluateProfileExpression returned error"));
            status = DL_OK;
        }
    }
    DL_DBG(("PrepareProfileDatabase : status = [%d]",status));
    return status;
}

static DL_STATUS PushExpressionOperand(_in_ DL_EXPRESSION_STACK *expression_stack,
                                               _in_ DL_EXPRESSION_OPERAND* operand)
{
    DL_STATUS status = DL_ERROR;

    if (expression_stack->top == (DL_MAX_EXPRESSION_STACK_SIZE - 1))
    {
        DL_DBG(("PushExpressionOperand : Stack Overflow"));
    }
    else
    {
        expression_stack->top++;
        expression_stack->value[expression_stack->top] = *operand;
        status = DL_OK;
    }
    return status;
}

static DL_STATUS PopExpressionOperand(_in_ DL_EXPRESSION_STACK *expression_stack,
                                            _out_ DL_EXPRESSION_OPERAND* operand)
{
    DL_STATUS status = DL_ERROR;

    if(expression_stack->top < 0)
    {
        DL_ERROR_DBG(("PopExpressionOperand : Stack Underflow"));
    }
    else
    {
        *operand = expression_stack->value[expression_stack->top];
        expression_stack->top--;
        status = DL_OK;
    }
    return status;
}

static DL_STATUS PerformOperation(_in_ DL_EXPRESSION_STACK *expression_stack, _in_ UBYTE operator)
{
    DL_STATUS status = DL_ERROR;
    DL_EXPRESSION_OPERAND operand1,operand2,result;
    UBYTE byte_array_iterator = 0;

    result.data_type = DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE;
    result.data.ulong_value = 0;

    switch (operator)
    {
        case DL_EXPRESSION_EQUAL_OPERATOR:
            status = PopExpressionOperand(expression_stack,&operand1);
             status |= PopExpressionOperand(expression_stack,&operand2);

            if((status == DL_OK) && (operand1.data_type == operand2.data_type))
            {
                if(operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE)
                {
                    if(operand1.data.ulong_value == operand2.data.ulong_value)
                    {
                        result.data.ulong_value = 1;
                    }
                }
                else if((operand1.data_type == DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE) &&
                        (operand1.data.byte_array[0] == operand2.data.byte_array[0]))
                {
                    result.data.ulong_value = 1;

                    /* For operands with wild card support */
                    if(operand1.wild_char_support || operand2.wild_char_support)
                    {
                        for(byte_array_iterator = 1;byte_array_iterator <= operand1.data.byte_array[0];byte_array_iterator++)
                        {
                            DL_DBG(("PerformOperation : [EQ] Operand1 <%d> Operand2 <%d>", 
                               operand1.data.byte_array[byte_array_iterator], operand2.data.byte_array[byte_array_iterator]));
                            if((operand1.data.byte_array[byte_array_iterator] != '*') && 
                                (operand2.data.byte_array[byte_array_iterator] != '*') && 
                                (operand1.data.byte_array[byte_array_iterator] != operand2.data.byte_array[byte_array_iterator]))
                            {
                                result.data.ulong_value = 0;
                                break;
                            }
                        }
                    }
                    else
                    {
                        for(byte_array_iterator = 1;byte_array_iterator <= operand1.data.byte_array[0];byte_array_iterator++)
                        {                       
                            DL_DBG(("PerformOperation : [EQ] Operand1 <%d> Operand2 <%d>", 
                               operand1.data.byte_array[byte_array_iterator], operand2.data.byte_array[byte_array_iterator]));
                            if(operand1.data.byte_array[byte_array_iterator] != operand2.data.byte_array[byte_array_iterator]){
                                result.data.ulong_value = 0;
                                break;
                            }
                        }
                    }
                }
            }
            break;

        case DL_EXPRESSION_LESSAR_THAN_OPERATOR:
             status = PopExpressionOperand(expression_stack,&operand2);
             status |= PopExpressionOperand(expression_stack,&operand1);

            if((status == DL_OK) && (operand1.data_type == operand2.data_type))
            {
                if(operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE)
                {
                    if(operand1.data.ulong_value < operand2.data.ulong_value)
                    {
                        result.data.ulong_value = 1;
                    }
                }
            }
            break;

        case DL_EXPRESSION_GREATER_THAN_OPERATOR:
            status = PopExpressionOperand(expression_stack,&operand2);
            status |= PopExpressionOperand(expression_stack,&operand1);

            if((status == DL_OK) && (operand1.data_type == operand2.data_type))
            {
                if(operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE)
                {
                    if(operand1.data.ulong_value > operand2.data.ulong_value)
                    {
                        result.data.ulong_value = 1;
                    }
                }
            }
            break;

        case DL_EXPRESSION_LESSAR_THAN_EQUAL_OPERATOR:
            status = PopExpressionOperand(expression_stack,&operand2);
            status |= PopExpressionOperand(expression_stack,&operand1);

            if((status == DL_OK) && (operand1.data_type == operand2.data_type))
            {
                if(operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE)
                {
                    if(operand1.data.ulong_value <= operand2.data.ulong_value)
                    {
                        result.data.ulong_value = 1;
                    }
                }
            }
            break;

        case DL_EXPRESSION_GREATER_THAN_EQUAL_OPERATOR:
            status = PopExpressionOperand(expression_stack,&operand2);
            status |= PopExpressionOperand(expression_stack,&operand1);

            if((status == DL_OK) && (operand1.data_type == operand2.data_type))
            {
                if(operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE)
                {
                    if(operand1.data.ulong_value >= operand2.data.ulong_value)
                    {
                        result.data.ulong_value = 1;
                    }
                }
            }
            break;

        case DL_EXPRESSION_NOT_OPERATOR:
            status = PopExpressionOperand(expression_stack,&operand1);

            if((status == DL_OK) && (operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE))
            {
                result.data.ulong_value = !(operand1.data.ulong_value);
            }
            break;

        case DL_EXPRESSION_NOT_EQUAL_OPERATOR:
            status = PopExpressionOperand(expression_stack,&operand2);
            status |= PopExpressionOperand(expression_stack,&operand1);

            if((status == DL_OK) && (operand1.data_type == operand2.data_type))
            {
                if(operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE)
                {
                    if(operand1.data.ulong_value != operand2.data.ulong_value)
                    {
                        result.data.ulong_value = 1;
                    }
                }
                else if(operand1.data_type == DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE)
                {
                    /* For operands with wild card support */
                    if(operand1.wild_char_support || operand2.wild_char_support)
                    {
                        for(byte_array_iterator = 0;byte_array_iterator <= operand1.data.byte_array[0];byte_array_iterator++)
                        {
                            DL_DBG(("PerformOperation : [Not-EQ] Operand1 <%d> Operand2 <%d>", 
                                operand1.data.byte_array[byte_array_iterator], operand2.data.byte_array[byte_array_iterator]));
                            if((operand1.data.byte_array[byte_array_iterator] != '*') && 
                                (operand2.data.byte_array[byte_array_iterator] != '*') && 
                                (operand1.data.byte_array[byte_array_iterator] != operand2.data.byte_array[byte_array_iterator]))
                            {                        
                                result.data.ulong_value = 1;
                                break;
                            }
                        }
                    }
                    else
                    {   
                        for(byte_array_iterator = 0;byte_array_iterator <= operand1.data.byte_array[0];byte_array_iterator++)
                        {                       
                            DL_DBG(("PerformOperation : [Not-EQ] Operand1 <%d> Operand2 <%d>", 
                               operand1.data.byte_array[byte_array_iterator], operand2.data.byte_array[byte_array_iterator]));
                            if(operand1.data.byte_array[byte_array_iterator] != operand2.data.byte_array[byte_array_iterator])
                            {                        
                                result.data.ulong_value = 1;
                                break;
                            }
                        }
                    }
                }
            }
            break;

        case DL_EXPRESSION_AND_OPERATOR:
            status = PopExpressionOperand(expression_stack,&operand2);
            status |= PopExpressionOperand(expression_stack,&operand1);

            if((status == DL_OK) && (operand1.data_type == operand2.data_type))
            {
                if(operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE)
                {
                    if(operand1.data.ulong_value && operand2.data.ulong_value)
                    {
                        result.data.ulong_value = 1;
                    }
                }
            }
            break;

        case DL_EXPRESSION_OR_OPERATOR:
            status = PopExpressionOperand(expression_stack,&operand2);
            status |= PopExpressionOperand(expression_stack,&operand1);

            if((status == DL_OK) && (operand1.data_type == operand2.data_type))
            {
                if(operand1.data_type == DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE)
                {
                    if(operand1.data.ulong_value || operand2.data.ulong_value)
                    {
                        result.data.ulong_value = 1;
                    }
                }
            }
            break;

        default:
            DL_DBG(("PerformOperation : Wrong Operator"));
            break;
    }

    if (status == DL_OK)
    {
        status = PushExpressionOperand( expression_stack, &result);
    }

    DL_DBG(("PerformOperation : result[%d] operator[%d] status[%d]", result.data.ulong_value, operator, status));
    return status;
}

static DL_STATUS EvaluateProfileExpression(_in_ DL_ADT_DESCRIPTOR *adt_descriptor,
                                    _in_ DL_PROFILE_LIST profile_list, _out_ ULONG *is_valid)
{
    DL_STATUS status = DL_OK;
    UBYTE expression_index = 0;
    USHORT attribute_id = 0;
    USHORT short_variable_value = 0;
    DL_EXPRESSION_OPERAND attribute_value;
    DL_EXPRESSION_STACK expression_stack;
    UBYTE expression_data_type = 0;

    expression_stack.top = -1;

    while((expression_index < profile_list.profile_expression_length) && (status == DL_OK))
    {
        expression_data_type = profile_list.profile_expression[expression_index];
        expression_index++;

        attribute_value.data_type = DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE;
        attribute_value.data.ulong_value = 0;
        attribute_value.wild_char_support = FALSE;

        switch(expression_data_type)
        {
            case DL_EXPRESSION_ATTRIBUTE_DATA_TYPE:
                DLUTIL_GetShortFromByteArray( profile_list.profile_expression + expression_index,
                    &attribute_id);
                expression_index = expression_index + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

                status = ReadProfileAttribute(adt_descriptor,attribute_id,&attribute_value);
                if(status == DL_OK)
                {
                    status = PushExpressionOperand(&expression_stack,&attribute_value);
                }
                break;

            case DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE:
                DLUTIL_GetShortFromByteArray( profile_list.profile_expression + expression_index,
                                            &short_variable_value);
                attribute_value.data.ulong_value = short_variable_value;
                expression_index = expression_index + DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                status = PushExpressionOperand( &expression_stack,&attribute_value);
                break;

            case DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE:
                DLUTIL_GetUnsignedIntFromByteArray( profile_list.profile_expression + expression_index,
                                                    &(attribute_value.data.ulong_value));
                expression_index = expression_index + DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                status = PushExpressionOperand( &expression_stack,&attribute_value);
                break;

            case DL_EXPRESSION_8_BIT_UNSIGNED_INT_DATA_TYPE:
                attribute_value.data.ulong_value = profile_list.profile_expression[expression_index];
                expression_index++;
                status = PushExpressionOperand( &expression_stack,&attribute_value);
                break;

            case DL_EXPRESSION_BOOLEAN_DATA_TYPE:
                attribute_value.data.ulong_value = profile_list.profile_expression[expression_index];
                attribute_value.data_type = DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE;
                expression_index++;
                status = PushExpressionOperand(&expression_stack,&attribute_value);
                break;

            case DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE:
               DLUTIL_MemCpy(attribute_value.data.byte_array,&profile_list.profile_expression[expression_index],
                            profile_list.profile_expression[expression_index]+1);
               attribute_value.data_type = DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE;
               expression_index += profile_list.profile_expression[expression_index] + 1;
               status = PushExpressionOperand(&expression_stack,&attribute_value);
               break;

            case DL_EXPRESSION_OPERATOR_DATA_TYPE:
                status = PerformOperation(&expression_stack, profile_list.profile_expression[expression_index]);
                expression_index++;
                break;

            default:
                DL_DBG(("EvaluateProfileExpression : Expression Byte not Handled"));
                break;

        }
    }

    if(status == DL_OK)
    {
        status = PopExpressionOperand(&expression_stack, &attribute_value);
        if(status == DL_OK)
        {
            *is_valid = attribute_value.data.ulong_value;
        }
    }
    return status;
}

static DL_STATUS ReadProfileAttribute(_in_ DL_ADT_DESCRIPTOR *adt_descriptor, _in_ ULONG attribute_id,
                                        _out_ DL_EXPRESSION_OPERAND *operand)
{
    DL_STATUS status = DL_ERROR;
    DL_ATTRIBUTE_LOCATOR *attribute_locator = NULL;
    UBYTE attribute_index = 0;

    while(attribute_index < adt_descriptor->num_of_attributes)
    {
        if(adt_descriptor->attribute_list[attribute_index].attribute_id == attribute_id)
        {
            attribute_locator = &adt_descriptor->attribute_list[attribute_index].attribute_locator;
            status = DL_OK;
            break;
        }
        else
        {
            attribute_index++;
        }
    }

    if(status ==DL_OK)
    {
        operand->data_type = DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE;
        operand->wild_char_support = IsWildCharEvaluationSupported(attribute_locator);
		
        switch(adt_descriptor->attribute_list[attribute_index].attribute_data_type)
        {
        case DL_EXPRESSION_BOOLEAN_DATA_TYPE:
        case DL_EXPRESSION_8_BIT_UNSIGNED_INT_DATA_TYPE:
            operand->data.ulong_value = attribute_locator->attribute_value.ui8_data;
            break;

        case DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE:
            operand->data.ulong_value = attribute_locator->attribute_value.ui16_data;
            break;

        case DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE:
            operand->data.ulong_value = attribute_locator->attribute_value.ui32_data;
            break;

        case DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE:
            operand->data_type = DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE;
            if (attribute_locator->attribute_value.byte_array[0] > 0)
            {
                DLUTIL_MemCpy((void*)&operand->data.byte_array,
                    (void*)&attribute_locator->attribute_value.byte_array,
                    attribute_locator->attribute_value.byte_array[0] + 1);
            }
            break;

        default:
            status = DL_ERROR;
            DL_DBG(("ReadProfileAttribute : Wrong Data type from HE"));
            break;
        }
    }
    else
    {
        DL_ERROR_DBG(("ReadProfileAttribute : Invalid attribute id"));
    }
    return status;
}

static DL_STATUS ReadContextAttribute(_in_ UBYTE *data, _in_ DL_CONTEXT_ATTRIBUTE *context_attribute,
                                        _in_ USHORT attribute_id, _out_ DL_EXPRESSION_OPERAND *operand)
{
    DL_STATUS status = DL_OK;
    UBYTE locator_data[8] = {0};

    switch(attribute_id)
    {
        case DL_CONTEXT_ATTRIBUTE_TYPE_TIME:
                /*seconds to minutes*/
                operand->data_type = DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE;
                operand->data.ulong_value = context_attribute->nds_time.mutc/60;
            break;

        case DL_CONTEXT_ATTRIBUTE_TYPE_SERVICE_LOC:
                /* original_network_id, transport_stream_id & service_id need to be compared in case of service locator */
                operand->data_type = DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE;
                operand->data.byte_array[0] = sizeof(DL_SERVICE_REF);

                DLUTIL_GetShortFromByteArray((UBYTE*)&(context_attribute->srv_loc.loc.srv_ref.original_network_id),
                                            (USHORT*)&locator_data[0]);
                DLUTIL_GetShortFromByteArray((UBYTE*)&(context_attribute->srv_loc.loc.srv_ref.transport_stream_id),
                                            (USHORT*)&locator_data[2]);
                DLUTIL_GetShortFromByteArray((UBYTE*)&(context_attribute->srv_loc.loc.srv_ref.service_id),
                                            (USHORT*)&locator_data[4]);
                DLUTIL_MemCpy(&operand->data.byte_array[1],&locator_data,sizeof(DL_SERVICE_REF));
            break;

        case DL_CONTEXT_ATTRIBUTE_TYPE_EVENT_LOC:
                /* original_network_id, transport_stream_id, service_id & event_id need to be compared in case of event locator */
                operand->data_type = DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE;
                operand->data.byte_array[0] = sizeof(DL_EVENT_REF);

                DLUTIL_GetShortFromByteArray((UBYTE*)&(context_attribute->evt_loc.loc.evt_ref.original_network_id),
                                            (USHORT*)&locator_data[0]);
                DLUTIL_GetShortFromByteArray((UBYTE*)&(context_attribute->evt_loc.loc.evt_ref.transport_stream_id),
                                            (USHORT*)&locator_data[2]);
                DLUTIL_GetShortFromByteArray((UBYTE*)&(context_attribute->evt_loc.loc.evt_ref.service_id),
                                            (USHORT*)&locator_data[4]);
                DLUTIL_GetShortFromByteArray((UBYTE*)&(context_attribute->evt_loc.loc.evt_ref.event_id),
                                            (USHORT*)&locator_data[6]);
                DLUTIL_MemCpy(&operand->data.byte_array[1],&locator_data,sizeof(DL_EVENT_REF));
            break;

        case DL_CONTEXT_ATTRIBUTE_TYPE_ZONE_ID:
            operand->data_type = DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE;
            operand->data.ulong_value = context_attribute->zone_id;
            break;

        case DL_CONTEXT_ATTRIBUTE_TYPE_GENRE:
            operand->data_type = DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE;
            operand->data.ulong_value = GetApplicableGenre(data, context_attribute);
            break;

        default:
            status = DL_ERROR;
            DL_DBG(("PushContextAttribute : Invalid Context attribute"));
            break;
    }
    return status;
}

static BOOLEAN IsCampaignExpired(_in_ NDS_TIME *campaign_end_time)
{
    DL_STATUS status = DL_ERROR;
    BOOLEAN isExpired = FALSE;
    NDS_TIME current_time = {0};

    status = DLUTIL_GetCurrentTime(&current_time);
    DL_DBG(("IsCampaignExpired : current_time MJD[0x%x] MUTC[0x%x]",current_time.mjd,current_time.mutc));

    if(status == DL_OK)
    {
        if(DLUTIL_TimeDiff(&current_time,campaign_end_time) > 0)
        {
            isExpired = TRUE;
        }
    }
    DL_DBG(("IsCampaignExpired : isExpired = %d", isExpired));
    return isExpired;
}

BOOLEAN IsAssetLanguageValid(_in_ ISO639 asset_language)
{
    BOOLEAN is_valid = FALSE;
    ISO639 current_language = DL_GetCurrentLanguage();
    ISO639 common_language = {{'m','u','l'}};

    if(DLUtil_CompareLanguage(current_language,asset_language) ||
        DLUtil_CompareLanguage(common_language,asset_language))
    {
        is_valid = TRUE;
    }
    DL_DBG(("IsAssetLanguageValid : is_valid = %d", is_valid));
    return is_valid;
}

DL_STATUS ReadCARegionBits(void)
{
    STATUS api_status = ERROR;
    DL_STATUS status = ERROR;
    UBYTE region_block_count = 0;
    UBYTE region_block_size;
    UBYTE block_index = 0;

    api_status =  APICaRegionGetProperties(&region_block_count,&region_block_size);

    if(api_status == OK)
    {
        status = DLUTIL_Malloc((region_block_count*region_block_size),(void**)&f_region_data);

        if(status == DL_OK)
        {
            for(block_index = 0; block_index < region_block_count; block_index++)
            {
                api_status |= APICaRegionBlockRead(block_index,(f_region_data + block_index*region_block_size));
            }
        }
    }

    if(api_status == OK)
    {
        status = DL_OK;
    }
    return status;
}

static UBYTE GetApplicableGenre(_in_ UBYTE *data, _in_ DL_CONTEXT_ATTRIBUTE *context_attribute)
{
    USHORT context_desc_genre = 0;
    UBYTE expression_index = 0;
    UBYTE count = 0;
    UBYTE genre = 0;

    if ((data != NULL) && (context_attribute != NULL) && (context_attribute->srv_genre_list != NULL))
    {
        /* default: Event genre is used. event_genre is combination of genre & sub genre */
        genre = GET_NTH_NIBBLE(context_attribute->event_genre,1);

        if(data[expression_index] != DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE)
        {
            DL_DBG(("GetApplicableGenre : STREAM DATA NOT MATCHED"));
        }
        expression_index++;

        DLUTIL_GetShortFromByteArray(data + expression_index, &context_desc_genre);

        /* Check in Service */
        if(genre != context_desc_genre)
        {
            for (count = 0; count < context_attribute->num_of_srv_genre; count++)
            {
                if (context_attribute->srv_genre_list[count] == context_desc_genre)
                {
                    genre = context_attribute->srv_genre_list[count];
                    break;
                }
            }
        }
    }

    return genre;
}

static BOOLEAN IsAssetApplicable(_in_ DL_ASSET* dl_asset)
{
    BOOLEAN is_applicable = FALSE;

    if (dl_asset != NULL)
    {
        switch (dl_asset->asset_type)
        {
            case DL_ASSET_TYPE_TEXT:
                if (IsAssetLanguageValid(dl_asset->lang_code) == TRUE)
                {
                    is_applicable = TRUE;
                }
                break;

            case DL_ASSET_TYPE_IMAGE:
                if ((IsAssetLanguageValid(dl_asset->lang_code) == TRUE) &&
                    (dl_asset->asset.image_asset->is_hd == DL_GetResolutionType()))
                {
                    is_applicable = TRUE;
                }
                DL_DBG(("IsAssetApplicable : is_applicable = %d", is_applicable));
                break;

            case DL_ASSET_TYPE_VIDEO:
                if ((dl_asset->asset.video_asset->encoding_profile != DL_INVAILID_ENCODING_PROFILE) &&
                    (dl_asset->asset.video_asset->is_hd == DL_GetResolutionType()))
                {
                    is_applicable = TRUE;
                }
                break;

            default:
                DL_ERROR_DBG(("IsAssetApplicable : Invalid asset type[%d]",dl_asset->asset_type));
                break;
        }
    }
    return is_applicable;
}

static BOOLEAN IsCampaignModified(_in_ DL_CAMPAIGN *existing_campaign,
    _in_ DL_CAMPAIGN *new_campaign)
{
    BOOLEAN is_campaign_modified = FALSE;

    if((existing_campaign->camp_version != new_campaign->camp_version) ||
        (existing_campaign->num_assets != new_campaign->num_assets) ||
        IsAssetsModified(existing_campaign->asset_list, new_campaign->asset_list,
            existing_campaign->num_assets))
    {
        is_campaign_modified = TRUE;
    }
    DL_DBG(("IsCampaignModified : is_campaign_modified [%d]",is_campaign_modified));

    return is_campaign_modified;
}

static BOOLEAN IsAssetsModified(_in_ DL_CAMPAIGN_ASSET_INFO** existing_asset_list,
    _in_ DL_CAMPAIGN_ASSET_INFO** new_asset_list, _in_ UBYTE num_assets)
{
    UBYTE asset_iterator = 0;
    BOOLEAN is_assets_modified = FALSE;

    for (asset_iterator = 0; asset_iterator < num_assets; asset_iterator++)
    {
        if (existing_asset_list[asset_iterator]->dl_asset->asset_id !=
            new_asset_list[asset_iterator]->dl_asset->asset_id)
        {
            is_assets_modified = TRUE;
            break;
        }
    }

    return is_assets_modified;
}

static BOOLEAN IsWildCharEvaluationSupported(_in_ DL_ATTRIBUTE_LOCATOR* attribute_locator)
{
    
    BOOLEAN wild_char_support = FALSE;
	
	/* Wildchar is supported for Zip code only */
    if (attribute_locator != NULL)
    {
        if(attribute_locator->locator_type == DL_ATTRIBUTE_LOCATOR_TYPE_CA)
        {       
            switch (attribute_locator->locator.verifier_id){
                case DL_CA_ATTRIBUTE_ZIP_CODE:
                    wild_char_support = TRUE;
                    break;
                    
                default:                
                    DL_DBG(("IsWildCharEvaluationSupported : Regular expression not supported "));
                    break;
            }
        }
        
        DL_DBG(("IsWildCharEvaluationSupported : Attr id <%d> Regular expression support <%d> ", 
                    attribute_locator->locator.verifier_id, wild_char_support));
    }

    return wild_char_support;
}

