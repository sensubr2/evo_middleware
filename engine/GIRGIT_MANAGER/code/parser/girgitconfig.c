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
*  Project Name         :  GirgitManager                                      *
*  Task/Module Name     :  girgitconfig                                       *
*  File Name            :  girgitconfig.c                                     *
*  Author               :  Tushar P                                           *
*  Originated           :                                                     *
*                                                                             *
*  Description          :                                                     *
*                                                                             *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#include "resourcepool.h"

#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "girgitparser.h"


#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_GIRGITCONFIG_DBG(params)
#else
    #define GiM_DBG(params)
#endif

/* Method to parse the resolution descriptor resource information of the girgit content */
static GiM_STATUS ParseConfigResolutionDescriptorContent(_in_ GIRGIT_HEADER *girgit_control_header,_in_ UBYTE *girgit_config_content, _in_ ULONG size, _out_ ULONG *file_offset, _out_ RESOLUTION_DESCRIPTOR *res_desc);

/* Method to parse the skin config information of the girgit content */
GiM_STATUS GIRGITCONFIG_ParseSkinConfigContent(_in_ UBYTE *girgit_config_content, _in_ ULONG size, _out_ SKIN_CONFIG *skin_config)
{
    GiM_STATUS status = GiM_ERROR;

    ULONG offset = 0;

    USHORT platform_loop = 0;

    UBYTE name_length = 0;

    USHORT resolution_loop = 0;

    USHORT resolution = 0;

    GIRGIT_HEADER  girgit_control_header   = {0};

    GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: girgit_config_content = 0x%x \t size = %d \t skin_config = 0x%x",
            girgit_config_content, size, skin_config));

    if((skin_config != NULL) && (girgit_config_content != NULL))
    {
        status = GiM_OK;

        GIRGITPARSER_ParseHeaderContent(girgit_config_content, size, &girgit_control_header, &offset);

        GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: girgit_config_content_size[%d]",size));

        GiMUtil_GetLongFromByteArray((girgit_config_content + offset), (UBYTE*)&(skin_config->project_id));
        offset += sizeof(uint32_t);

        GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: project_id[0x%x]",skin_config->project_id));

        GiMUtil_GetLongFromByteArray((girgit_config_content + offset), (UBYTE*)&(skin_config->project_version));
        offset += sizeof(uint32_t);

        GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: project_version[0x%x]",skin_config->project_version));

         GiMUtil_GetLongFromByteArray((girgit_config_content + offset), (UBYTE*)&(skin_config->skin_id));
        offset += sizeof(uint32_t);

         GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: skin_id[0x%x]",skin_config->skin_id));

        name_length = *(girgit_config_content + offset);
        offset += sizeof(UBYTE);
        GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: name_length[%d]",name_length));

         GiM_MemCpy(skin_config->skin_name, (girgit_config_content + offset), name_length);
         skin_config->skin_name[name_length] = '\0';
        offset += (name_length * sizeof(UBYTE));
         GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: skin_name[%s]",skin_config->skin_name));

        if(girgit_control_header.syntax_version >= GIRGIT_CONFIG_SKIN_VERSION_PLATFORM)
        {
            skin_config->num_of_platforms = *(girgit_config_content + offset);
            offset += sizeof(UBYTE);
        }
        else
        {
            skin_config->num_of_platforms = 1;
        }
        GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: num_of_platforms[%d]",skin_config->num_of_platforms));

        if(skin_config->num_of_platforms > 0)
        {
            if (GiM_OK == (status = GiM_Malloc((sizeof(GIRGIT_PLATFORM_INFO) * (skin_config->num_of_platforms)),
                                    (void**)&(skin_config->girgit_platform_info))))
            {
                for(platform_loop = 0; platform_loop < skin_config->num_of_platforms; platform_loop++)
                {
                    if(girgit_control_header.syntax_version == 1)
                    {
                        skin_config->girgit_platform_info[platform_loop].platform_id = 1;
                        skin_config->girgit_platform_info[platform_loop].platform_desc_len = 0;
                    }
                    else
                    {
                        skin_config->girgit_platform_info[platform_loop].platform_id = *(girgit_config_content + offset);
                        offset += sizeof(UBYTE);

                        GiMUtil_GetShortFromByteArray((girgit_config_content + offset), (UBYTE*)&(skin_config->girgit_platform_info[platform_loop].platform_desc_len));
                        offset += sizeof(USHORT);
                    }
                    GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: platform_index[%d] platform[%d] platform_desc_len[%d]",
                                        platform_loop,skin_config->girgit_platform_info[platform_loop].platform_id,skin_config->girgit_platform_info[platform_loop].platform_desc_len));

                    skin_config->girgit_platform_info[platform_loop].num_of_resolutions = *(girgit_config_content + offset);
                    offset += sizeof(UBYTE);
                    GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: num_of_resolutions[%d]",skin_config->girgit_platform_info[platform_loop].num_of_resolutions));

                    if(skin_config->girgit_platform_info[platform_loop].num_of_resolutions > 0)
                    {
                        if (GiM_OK == (status = GiM_Malloc((sizeof(GIRGIT_FILE_LIST_INFO) * (skin_config->girgit_platform_info[platform_loop].num_of_resolutions)),
                                                                (void**)&(skin_config->girgit_platform_info[platform_loop].girgit_file_list_info))))
                        {
                            for(resolution_loop = 0; resolution_loop < skin_config->girgit_platform_info[platform_loop].num_of_resolutions; resolution_loop++)
                            {
                                GiMUtil_GetShortFromByteArray((girgit_config_content + offset), (UBYTE*)&resolution);
                                skin_config->girgit_platform_info[platform_loop].girgit_file_list_info[resolution_loop].resolution = resolution;
                                offset += sizeof(USHORT);
                                GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: resolution_index[%d] resolution[0x%x]",resolution_loop,skin_config->girgit_platform_info[platform_loop].girgit_file_list_info[resolution_loop].resolution));

                                GiMUtil_GetShortFromByteArray((girgit_config_content + offset), (UBYTE*)&(skin_config->girgit_platform_info[platform_loop].girgit_file_list_info[resolution_loop].resolution_desc_len));
                                offset += sizeof(USHORT);
                                GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: resolution_index[%d] resolution_desc_len[%d]",resolution_loop,skin_config->girgit_platform_info[platform_loop].girgit_file_list_info[resolution_loop].resolution_desc_len));

                                status = ParseConfigResolutionDescriptorContent(&girgit_control_header,(girgit_config_content + offset), (size - offset), &offset, &skin_config->girgit_platform_info[platform_loop].girgit_file_list_info[resolution_loop].resolution_desc);

                                GiM_DBG(("ParseConfigResolutionDescriptorContent :: resolution_index[%d] num_of_files[%d]",resolution_loop,skin_config->girgit_platform_info[platform_loop].girgit_file_list_info[resolution_loop].resolution_desc.num_of_files));
                            }
                    }
                    else
                    {
                            GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: Failed memory allocation for girgit_file_list_info"));
                    }
                    }
                    else
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: number of resolutions is 0"));
                    }
                }
            }
            else
            {
                GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: Failed memory allocation for girgit_platform_info"));
            }
        }
        else
        {
            status = GiM_ERROR;
            GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: number of platforms is 0"));
        }

        if(offset > size)
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: config content size is less than required. offset[%d] size[%d]",offset,size));
        }
    }
    else
    {
        status = GiM_ERROR;
        GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: skin_config = NULL"));
    }

    GiM_DBG(("GIRGITCONFIG_ParseSkinConfigContent :: return status = %s : size = %d : offset = %d", GiMLOG_Status(status), size, offset));

    return status;
}

/* Method to parse the resolution descriptor resource information of the girgit content */
static GiM_STATUS ParseConfigResolutionDescriptorContent(_in_ GIRGIT_HEADER *girgit_control_header,_in_ UBYTE *girgit_config_content, _in_ ULONG size, _out_ ULONG *file_offset, _out_ RESOLUTION_DESCRIPTOR *res_desc)

{
    ULONG       offset           = 0;
    ULONG       file_loop        = 0;
    UBYTE       file_name_length = 0;
    GiM_STATUS  status           = GiM_ERROR;

    GiM_ENTRY_DBG(("ParseConfigResolutionDescriptorContent"));

    if ((NULL == girgit_config_content) || (NULL == res_desc))
    {
        GiM_DBG(("ParseConfigResolutionDescriptorContent :: girgit_config_content / res_desc = NULL"));
    }
    else
    {
        GiMUtil_GetShortFromByteArray((girgit_config_content + offset), (UBYTE*)&res_desc->num_of_files);
        offset += sizeof(USHORT);

        /* Parse only if files exist for the resolution */
        if (res_desc->num_of_files > 0)
        {
            if (GiM_OK == (status = GiM_Malloc((sizeof(GIRGIT_FILE_LIST) * (res_desc->num_of_files)),
                                                     (void**)&res_desc->girgit_file_list)))
            {
                for(file_loop = 0; file_loop < res_desc->num_of_files; file_loop++)
                {
                    file_name_length = *(girgit_config_content + offset);
                    offset += sizeof(UBYTE);

                    GiM_MemCpy(res_desc->girgit_file_list[file_loop].file_name, (girgit_config_content + offset), file_name_length);
                    res_desc->girgit_file_list[file_loop].file_name[file_name_length] = '\0';
                    offset += (file_name_length * sizeof(UBYTE));
                    GiM_DBG(("ParseConfigResolutionDescriptorContent :: file_index[%d] file_name_length[%d] file_name[%s]",file_loop,file_name_length,res_desc->girgit_file_list[file_loop].file_name));

                    res_desc->girgit_file_list[file_loop].resource_pack_handle = INVALID_RESOURCE_PACK_HANDLE;
					res_desc->girgit_file_list[file_loop].compressed_data = NULL;
					res_desc->girgit_file_list[file_loop].compressed_size = 0;
					if(girgit_control_header->syntax_version >= GIRGIT_CONFIG_SKIN_VERSION_COMPRESSION)
					{					
						GiMUtil_GetLongFromByteArray((girgit_config_content + offset), (UBYTE*)&(res_desc->girgit_file_list[file_loop].uncompressed_size));
                                       offset += sizeof(uint32_t);

	                    GiM_DBG(("ParseConfigResolutionDescriptorContent :: file_index[%d] file_name_length[%d] file_name[%s] uncompressed_size[0x%x]",
							file_loop,file_name_length,res_desc->girgit_file_list[file_loop].file_name,res_desc->girgit_file_list[file_loop].uncompressed_size));						
					}
					else
					{
						res_desc->girgit_file_list[file_loop].uncompressed_size = 0;
	                    GiM_DBG(("ParseConfigResolutionDescriptorContent :: file_index[%d] file_name_length[%d] file_name[%s]",file_loop,file_name_length,res_desc->girgit_file_list[file_loop].file_name));						
					}
                }
                status = GiM_OK;
            }
            else
            {
                GiM_FATAL_DBG(("ParseConfigResolutionDescriptorContent :: Failed memory allocation for girgit_file_list"));
            }
        }
        else
        {
            GiM_DBG(("ParseConfigResolutionDescriptorContent :: number of files is 0"));
            status = GiM_OK;
        }

        if (offset > size)
        {
            GiM_DBG(("ParseConfigResolutionDescriptorContent :: offset > size"));
            status = GiM_ERROR;
        }
        else
        {
            *file_offset += offset;
        }
    }
    GiM_DBG(("ParseConfigResolutionDescriptorContent :: status = %s", GiMLOG_Status(status)));
    return status;
}
