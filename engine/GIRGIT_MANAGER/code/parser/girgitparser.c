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
*  Task/Module Name     :  girgitparser                                       *
*  File Name            :  girgitparser.c                                     *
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
#include "girgitresource.h"
#include "girgitparser.h"

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_GIRGITPARSER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

/*HNP - Seralization version to be accomidated*/
/*HNP - E_GiM_GIRGIT_RESOURCE_TYPE /& E_GiM_GIRGIT_CONTENT_TYPE has to be in sync with the resource pool schema constants*/

/*GiM parser API section*/
GiM_STATUS GIRGITPARSER_ParseControlContent(_in_ UBYTE *girgit_control_content, _in_ ULONG size, _out_ GIRGIT_CONTROL *girgit_control)
{
     GiM_STATUS     status                  = GiM_ERROR;

     ULONG          size_of_header          = 0;

     GIRGIT_HEADER  girgit_control_header   = {0};

     GiM_ENTRY_DBG(("GIRGITPARSER_ParseControlContent()"));
     GiM_DBG(("GIRGITPARSER_ParseControlContent :: girgit_control_content = 0x%x \t size = %d \t girgit_control = 0x%x",
        girgit_control_content, size, girgit_control));

     if(girgit_control_content != NULL && girgit_control != NULL)
     {
        status = GIRGITPARSER_ParseHeaderContent(girgit_control_content, size, &girgit_control_header, &size_of_header);
        if(status == GiM_OK)
        {
            /* girgit_control_header.type is enum E_GiM_GIRGIT_CONTENT,
             enum size is int, but binary format is UBYTE, hence store as UBYTE */
            GiM_DBG(("GIRGITPARSER_ParseControlContent :: girgit_control_type = %s version =0x%x",
                        GiMLOG_GirgitContent(girgit_control_header.type),girgit_control_header.file_version));
            switch(girgit_control_header.type)
            {
                case GIRGIT_CONTENT_UPDATE_CTRL:
                    girgit_control->type = GIRGIT_CONTROL_SKIN;
                    girgit_control->version = girgit_control_header.file_version;
                    status = GIRGITCONTROL_ParseSkinControlContent(girgit_control_content,
                             size, &girgit_control->control.skin_control);
                    break;

                case GIRGIT_CONTENT_THEME_CATALOG:
                case GIRGIT_CONTENT_LANGUAGEPACK_CATALOG:
                    girgit_control->type = GIRGIT_CONTROL_SKIN_CATALOG;
                    girgit_control->version = girgit_control_header.file_version;
                    status = GIRGITCONTROL_ParseSkinCatalogControlContent(girgit_control_content,
                             size, &girgit_control->control.skin_catalog_control);
                    break;

                default:
                    status = GiM_ERROR;
                    GiM_ERROR_DBG(("GIRGITPARSER_ParseControlContent :: This girgit_control_type is not supported"));
                    break;
            }
         }
         else
         {
            GiM_ERROR_DBG(("GIRGITPARSER_ParseControlContent :: GirgitParser_ParseHeader : return status != OK"));
         }
     }
     else
     {
         status = GiM_ERROR;
         GiM_ERROR_DBG(("GIRGITPARSER_ParseControlContent :: girgit_control_content = NULL or girgit_control = NULL"));
     }

     GiM_DBG(("GIRGITPARSER_ParseControlContent :: return status = %s", GiMLOG_Status(status)));
     GiM_EXIT_DBG(("GIRGITPARSER_ParseControlContent()"));

     return status;
}

GiM_STATUS GIRGITPARSER_ParseConfigContent(_in_ UBYTE *girgit_config_content, _in_ ULONG size, _out_ GIRGIT_CONFIG *girgit_config)
{
     GiM_STATUS     status              = GiM_ERROR;

     ULONG          size_of_header      = 0;

     GIRGIT_HEADER  girgit_config_header = {0};

     GiM_ENTRY_DBG(("GIRGITPARSER_ParseConfigContent()"));
     GiM_DBG(("GIRGITPARSER_ParseConfigContent :: girgit_config_content = 0x%x \t size = %d \t girgit_config = 0x%x",
            girgit_config_content, size, girgit_config));

     if(girgit_config_content != NULL && girgit_config != NULL)
     {
         status = GIRGITPARSER_ParseHeaderContent(girgit_config_content, size, &girgit_config_header, &size_of_header);
         if(status == GiM_OK)
         {
            girgit_config->config.skin_config.config_bin.skin_cfg_binary_data = girgit_config_content;
            girgit_config->config.skin_config.config_bin.skin_cfg_binary_data_len = size;
            GiM_DBG(("GIRGITPARSER_ParseConfigContent :: girgit_config Type = %s", GiMLOG_GirgitContent(girgit_config_header.type)));

            switch(girgit_config_header.type)
            {
                case GIRGIT_CONTENT_DU_CFG:
                case GIRGIT_CONTENT_THEME_CFG:
                    girgit_config->type = GIRGIT_CONFIG_SKIN;
                    status = GIRGITCONFIG_ParseSkinConfigContent(girgit_config_content, size, &(girgit_config->config.skin_config));
                    break;

                default:
                    status = GiM_ERROR;
                    GiM_DBG(("GIRGITPARSER_ParseConfigContent : This girgit config type is not supported"));
                    break;
            }
         }
         else
         {
            GiM_ERROR_DBG(("GIRGITPARSER_ParseConfigContent : GirgitParser_ParseHeader : return status != OK"));
         }
     }
     else
     {
         status = GiM_ERROR;
         GiM_ERROR_DBG(("GIRGITPARSER_ParseConfigContent : girgit_config_content = NULL or girgit_config = NULL"));
     }

     GiM_DBG(("GIRGITPARSER_ParseConfigContent : return status = %s", GiMLOG_Status(status)));
     GiM_EXIT_DBG(("GIRGITPARSER_ParseConfigContent()"));

     return status;
}


/* Method to parse the header information of the girgit content */
GiM_STATUS GIRGITPARSER_ParseHeaderContent(_in_ UBYTE *girgit_header_content, _in_ ULONG size, _out_ GIRGIT_HEADER *girgit_header, _out_ ULONG *header_size)
{
     ULONG      offset = 0;

     GiM_STATUS status = GiM_ERROR;

     GiM_ENTRY_DBG(("GIRGITPARSER_ParseHeaderContent()"));
     GiM_DBG(("GIRGITPARSER_ParseHeaderContent :: girgit_header_content = 0x%x \t offset =%d size = %d \t girgit_header = 0x%x",
            girgit_header_content, offset,size, girgit_header));

     if(girgit_header_content != NULL && girgit_header != NULL)
     {
        girgit_header->type = *(girgit_header_content + offset);
        offset += sizeof(UBYTE);

        girgit_header->syntax_version = *(girgit_header_content + offset);
        offset += sizeof(UBYTE);

        GiMUtil_GetLongFromByteArray((girgit_header_content + offset), (UBYTE*)&(girgit_header->file_version));
        offset += sizeof(uint32_t);
        GiM_DBG(("GIRGITPARSER_ParseHeaderContent : girgit_content_type =0x%x syntax_version = 0x%x file_version = 0x%x offset = 0x%x",
                                        girgit_header->type,girgit_header->syntax_version,girgit_header->file_version,offset));

        if(header_size != NULL && offset <= size)
        {
            *header_size = offset;
             status = GiM_OK;
            GiM_DBG(("GIRGITPARSER_ParseHeaderContent : header_size = %d", *header_size));
        }
        else
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("GIRGITPARSER_ParseHeaderContent : header_size = NULL or offset > size"));
        }
     }
     else
     {
        status = GiM_ERROR;
        GiM_ERROR_DBG(("GIRGITPARSER_ParseHeaderContent : girgit_header_content = NULL or girgit_header = NULL"));
     }

    GiM_DBG(("GIRGITPARSER_ParseHeaderContent : return status = %s, Output : header_size = %d", GiMLOG_Status(status), *header_size));
    GiM_EXIT_DBG(("GIRGITPARSER_ParseHeaderContent()"));

     return status;
}

