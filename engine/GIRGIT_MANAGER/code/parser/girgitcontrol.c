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
*  Task/Module Name     :  girgitcontrol                                      *
*  File Name            :  girgitcontrol.c                                    *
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
#include "girgitmanager.h"
#include "girgitconfig.h"
#include "girgitparser.h"



#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_GIRGITCONTROL_DBG(params)
#else
    #define GiM_DBG(params)
#endif


/* *********************************************************** *
 *                                        STATIC FUNCTIONS                                     *
 * ***********************************************************  */
static GiM_STATUS parseThemeInfo(_in_ UBYTE *girgit_control_content, _in_ ULONG size, _out_ ULONG *file_offset, _out_ THEME_INFO *theme_info);

static BOOLEAN isSkinValid(SKIN_CONTROL* skin_control);

GiM_STATUS ProcessTargettingDescriptors(_in_ UBYTE* data,_in_ ULONG data_length,_out_ BOOLEAN *is_applicable);
/* *********************************************************** *
 *                                   FUNCTIONS DEFINITION                                    *
 * ***********************************************************  */
GiM_STATUS GIRGITCONTROL_ParseProjectInfo(_in_ UBYTE *girgit_control_content, _in_ ULONG size, _out_ ULONG *file_offset, _out_ PROJECT_INFO *project_info)
{
     GiM_STATUS     status  = GiM_ERROR;

     ULONG      offset  = 0;

    GiM_ENTRY_DBG(("GIRGITCONTROL_ParseProjectInfo()"));
    GiM_DBG(("GIRGITCONTROL_ParseProjectInfo :: girgit_control_content = 0x%x \t size = %d \t file_offset = %d \t project_info = 0x%x",
        girgit_control_content, size, *file_offset, project_info));

    if((NULL == project_info) || (NULL == girgit_control_content) || (NULL == file_offset))
     {
        GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : project_info / control_content / file_offset = NULL"));
    }
    else
    {
        /* syntax version */
        offset += sizeof(UBYTE);

        project_info->project_type = *(girgit_control_content + offset);
         offset += sizeof(UBYTE);
        GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : project_type = %s", GiMLOG_ProjectType(project_info->project_type)));

        GiMUtil_GetLongFromByteArray((girgit_control_content + offset), (UBYTE*)&(project_info->project_id));
        offset += sizeof(uint32_t);
        GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : project_id = 0x%x", project_info->project_id));

        GiMUtil_GetLongFromByteArray((girgit_control_content + offset), (UBYTE*)&(project_info->project_version));
        offset += sizeof(uint32_t);
        GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : project_version = 0x%x", project_info->project_version));

        GiMUtil_GetLongFromByteArray((girgit_control_content + offset), (UBYTE*)&(project_info->skin_id));
        offset += sizeof(uint32_t);
        GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : skin_id = 0x%x", project_info->skin_id));

        GiMUtil_GetShortFromByteArray((girgit_control_content + offset), (UBYTE*)&(project_info->resolution_modified));
        offset += sizeof(USHORT);
        GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : resolution_modified = 0x%x", project_info->resolution_modified));

        GiMUtil_GetLongFromByteArray((girgit_control_content + offset), (UBYTE*)&(project_info->start_time));
        offset += sizeof(uint32_t);
        GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : start_date = 0x%x", project_info->start_time));

        GiMUtil_GetLongFromByteArray((girgit_control_content + offset), (UBYTE*)&(project_info->end_time));
        offset += sizeof(uint32_t);
        GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : end_date = 0x%x", project_info->end_time));

        *file_offset += offset;

        if (offset > size)
        {
            GiM_DBG(("GIRGITCONTROL_ParseProjectInfo : offset > size of data"));
            status = GiM_ERROR;
        }
        else
        {
            status = GiM_OK;
        }
    }

    GiM_DBG(("GIRGITCONTROL_ParseProjectInfo :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("GIRGITCONTROL_ParseProjectInfo()"));

    return status;
}

GiM_STATUS GIRGITCONTROL_ParseGirgitLocator(_in_ UBYTE *girgit_control_content, _in_ ULONG size, _out_ ULONG *file_offset, _out_ GIRGIT_LOCATOR *girgit_locator)
{
    GiM_STATUS  status  = GiM_ERROR;

    ULONG       offset  = 0;

    GiM_ENTRY_DBG(("GIRGITCONTROL_ParseGirgitLocator()"));
    GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator :: girgit_control_content = 0x%x \t size = %d \t file_offset = %d \t girgit_locator = 0x%x",
        girgit_control_content, size, *file_offset, girgit_locator));

    if ((NULL == girgit_locator) || (NULL == girgit_control_content) || (NULL == file_offset))
    {
        GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : girgit_locator / control_content / file_offset = NULL"));
    }
    else
    {
        /* syntax version */
        offset += sizeof(UBYTE);

        girgit_locator->mode = *(girgit_control_content + offset);
         offset += sizeof(UBYTE);
        GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : girgit_locator.mode = %s", GiMLOG_LocateMode(girgit_locator->mode)));

        switch(girgit_locator->mode)
         {
            case GIRGIT_LOCATE_MODE_BAT:
            case GIRGIT_LOCATE_MODE_NIT:
                GiMUtil_GetLongFromByteArray((girgit_control_content + offset), (UBYTE*)&(girgit_locator->loc.linkage_id));
                offset += sizeof(uint32_t);
                GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : linkage_id = %d", girgit_locator->loc.linkage_id));
                break;

            case GIRGIT_LOCATE_MODE_SERVICE_REF:
                GiMUtil_GetShortFromByteArray((girgit_control_content + offset), (UBYTE*)&(girgit_locator->loc.serv_ref.original_network_id));
                offset += sizeof(USHORT);
                GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : original_network_id = %d", girgit_locator->loc.serv_ref.original_network_id));

                GiMUtil_GetShortFromByteArray((girgit_control_content + offset), (UBYTE*)&(girgit_locator->loc.serv_ref.transport_stream_id));
                offset += sizeof(USHORT);
                GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : transport_stream_id = %d", girgit_locator->loc.serv_ref.transport_stream_id));

                GiMUtil_GetShortFromByteArray((girgit_control_content + offset), (UBYTE*)&(girgit_locator->loc.serv_ref.service_id));
                offset += sizeof(USHORT);
                GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : service_id = %d", girgit_locator->loc.serv_ref.service_id));
                break;

            case GIRGIT_LOCATE_MODE_URI_REF:
                girgit_locator->loc.uri.uriLen = *(girgit_control_content + offset);
                offset += sizeof(UBYTE);
                GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : uriLen = %d", girgit_locator->loc.uri.uriLen));

                GiM_MemCpy(girgit_locator->loc.uri.URI, (girgit_control_content + offset), girgit_locator->loc.uri.uriLen);
                girgit_locator->loc.uri.URI[girgit_locator->loc.uri.uriLen] = '\0';
                offset += (girgit_locator->loc.uri.uriLen * sizeof(UBYTE));
                GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : URI = %s", girgit_locator->loc.uri.URI));
                break;

            default:
                 status = GiM_ERROR;
                 GiM_ERROR_DBG(("GIRGITCONTROL_ParseGirgitLocator : This loactor mode is not supported"));
                break;
        }

        *file_offset += offset;

        if (offset > size)
        {
            GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator : offset > size of data"));
            status = GiM_ERROR;
        }
        else
        {
            status = GiM_OK;
        }
    }

    GiM_DBG(("GIRGITCONTROL_ParseGirgitLocator :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("GIRGITCONTROL_ParseGirgitLocator()"));

    return status;
}


/* Method to parse the skin control information of the girgit content */
GiM_STATUS GIRGITCONTROL_ParseSkinControlContent(_in_ UBYTE *girgit_control_content, _in_ ULONG size, _out_ SKIN_CONTROL *skin_control)
{
    GiM_STATUS  status  = GiM_ERROR;

    GIRGIT_HEADER   girgit_control_header   = {0};

    ULONG       offset  = 0;

    GiM_ISO639 lang_code = {{'e','n','g'}};

    GiM_ENTRY_DBG(("GIRGITCONTROL_ParseSkinControlContent()"));
    GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent :: girgit_control_content = 0x%x \t size = %d \t skin_control = 0x%x",
        girgit_control_content, size, skin_control));

    if((skin_control == NULL) || (NULL == girgit_control_content))
    {
         GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent : skin_control / control_content = NULL"));
    }
    else
    {
        status = GiM_OK;
        /* Get header size */
        GIRGITPARSER_ParseHeaderContent(girgit_control_content, size, &girgit_control_header, &offset);
        GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent : girgit_control_content_size = %d", size));

        skin_control->girgit_action = *(girgit_control_content + offset);
        offset += sizeof(UBYTE);
        GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent : girgit_action = %d", skin_control->girgit_action));

        skin_control->update_mode = *(girgit_control_content + offset);
        offset += sizeof(UBYTE);
        GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent : update_mode = %d", skin_control->update_mode));

        GiMUtil_GetLongFromByteArray((girgit_control_content + offset), (UBYTE*)&(skin_control->cfg_version));
        offset += sizeof(uint32_t);
        GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent : cfg_version = 0x%x", skin_control->cfg_version));

        if(skin_control->girgit_action == GIRGIT_ACTION_LOAD_LANGUAGE_PACK)
        {
            GiM_MemCpy(skin_control->lang_code.lang,(girgit_control_content + offset),sizeof(GiM_ISO639));
            offset +=sizeof(GiM_ISO639);
            GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent : lang_code[%c%c%c]", skin_control->lang_code.lang[0],skin_control->lang_code.lang[1],skin_control->lang_code.lang[2]));

            skin_control->image_mirror_type = *(girgit_control_content + offset);
            offset += sizeof(UBYTE);
            GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent : image_mirror_type = 0x%x", skin_control->image_mirror_type));
        }
        else
        {
            GiM_MemCpy(skin_control->lang_code.lang,lang_code.lang,sizeof(GiM_ISO639));
            skin_control->image_mirror_type = 0;
        }

        GIRGITCONTROL_ParseProjectInfo((girgit_control_content + offset), (size - offset), &offset, &(skin_control->project_info));

        GIRGITCONTROL_ParseGirgitLocator((girgit_control_content + offset), (size - offset), &offset, &(skin_control->girgit_locator));

        if(offset > size)
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("GIRGITCONTROL_ParseSkinControlContent : Contrl content size is less than required. offset[%d] size[%d]",offset,size));
        }
     }

     GiM_DBG(("GIRGITCONTROL_ParseSkinControlContent : return status = %u : size  = %d : offset = %d", GiMLOG_Status(status), size, offset));
     GiM_EXIT_DBG(("GIRGITCONTROL_ParseSkinControlContent()"));

    return status;
}

static GiM_STATUS
    parseThemeInfo(_in_ UBYTE *girgit_control_content, _in_ ULONG size, _out_ ULONG *file_offset, _out_ THEME_INFO *theme_info)
{
    GiM_STATUS status                  = GiM_ERROR;
    ULONG      offset                  = 0;
    USHORT     theme_descriptor_length = 0;
    UBYTE      theme_name_length        = 0;
    UBYTE      preview_file_name_length  = 0;
    GiM_ISO639 lang_code = {{'e','n','g'}};

    GiM_DBG(("parseThemeInfo : girgit_control_content = 0x%x \t size = %d \t file_offset = %d \t theme_info = 0x%x",
        girgit_control_content, size, *file_offset, theme_info));

    if((NULL == girgit_control_content) || (NULL == theme_info))
    {
        GiM_DBG(("parseThemeInfo : theme_info / control_content = NULL"));
    }
    else
    {
        status = GIRGITCONTROL_ParseProjectInfo((girgit_control_content+offset), (size - offset), &offset,
                                                       &(theme_info->skin_control.project_info));

        /* extract Theme descriptor length from raw Theme port folio control Data */
        GiMUtil_GetShortFromByteArray((girgit_control_content + offset), (UBYTE*)&theme_descriptor_length);
        offset += sizeof(USHORT);
        GiM_DBG(("GIRGITCONTROL_GetThemeDescriptor : theme_descriptor_length = %d", theme_descriptor_length));

        if(GiM_OK == status)
        {
            if(isSkinValid(&theme_info->skin_control))
            {
                theme_info->skin_control.cfg_version   = 0x00000000;
                theme_info->skin_control.girgit_action = GIRGIT_ACTION_LOAD_THEME;
                theme_info->skin_control.update_mode   = GIRGIT_UPDATE_MODE_FORCE;
                GiM_MemCpy(theme_info->skin_control.lang_code.lang,lang_code.lang,sizeof(GiM_ISO639));
                theme_info->skin_control.image_mirror_type = 0;

                /* extract theme name length from the raw theme Info data                 */
                theme_name_length = *(girgit_control_content + offset);
                offset += sizeof(UBYTE);
                GiM_DBG(("GIRGITCONTROL_GetThemeDescriptor : theme_name_length = %d", theme_name_length));

                /* extract theme_name from the raw theme Info data                        */
                GiM_MemCpy(theme_info->theme_name, (girgit_control_content + offset), theme_name_length);
                theme_info->theme_name[theme_name_length] = '\0';
                offset += (theme_name_length * sizeof(UBYTE));
                GiM_DBG(("GIRGITCONTROL_GetThemeDescriptor : theme_name = %s", theme_info->theme_name));

                /* extract preview file name length from the raw theme Info data          */
                preview_file_name_length = *(girgit_control_content + offset);
                offset += sizeof(UBYTE);
                GiM_DBG(("GIRGITCONTROL_GetThemeDescriptor : preview_file_name_length = %d", preview_file_name_length));

                /* extract  preview_filename from the raw theme Info data                 */
                GiM_MemCpy(theme_info->preview_filename, (girgit_control_content + offset), preview_file_name_length);
                theme_info->preview_filename[preview_file_name_length] = '\0';
                offset += (preview_file_name_length * sizeof(UBYTE));
                GiM_DBG(("GIRGITCONTROL_ParseThemeDescriptor : preview_filename = %s", theme_info->preview_filename));

                /* Extract Girgit_locator from ThemeInfo data                             */
                status = GIRGITCONTROL_ParseGirgitLocator((girgit_control_content + offset), (size - offset), &offset,
                                &(theme_info->skin_control.girgit_locator));
            }
            else
            {
                status = GiM_ERROR;
                offset += theme_descriptor_length;
                GiM_ERROR_DBG(("GIRGITCONTROL_ParseThemeDescriptor : Not a valid theme for this Project ID or Version"));
            }
        }
    }
    *file_offset += offset;
    if(offset > size)
    {
        status = GiM_ERROR;
        GiM_DBG(("parseThemeInfo : offset > size of data"));
    }

    GiM_DBG(("parseThemeInfo :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS
    parseLanguagePackInfo(_in_ UBYTE *girgit_control_content, _in_ ULONG size, _out_ ULONG *file_offset, _out_ LANGUAGEPACK_INFO *languagepack_info)
{
    GiM_STATUS status                  = GiM_ERROR;
    ULONG      offset                  = 0;
    USHORT     languagepack_descriptor_length = 0;
    UBYTE      languagepack_name_length        = 0;
    UBYTE num_locators = 0;
    GIRGIT_LOCATOR  girgit_locator;
    USHORT main_desc_length = 0;
    BOOLEAN is_applicable = FALSE;

    GiM_DBG(("parseLanguagePackInfo : girgit_control_content = 0x%x \t size = %d \t file_offset = %d \t languagepack_info = 0x%x",
        girgit_control_content, size, *file_offset, languagepack_info));

    if((NULL == girgit_control_content) || (NULL == languagepack_info))
    {
        GiM_DBG(("parseLanguagePackInfo : languagepack_info / control_content = NULL"));
    }
    else
    {
        GiMUtil_GetLongFromByteArray((girgit_control_content + offset), (UBYTE*)&(languagepack_info->languagepack_id));
        offset += sizeof(uint32_t);
        GiM_DBG(("parseLanguagePackInfo : languagepack_id = 0x%x", languagepack_info->languagepack_id));

        languagepack_info->langaugepack_version = *(girgit_control_content + offset);
        offset += sizeof(UBYTE);
        GiM_DBG(("parseLanguagePackInfo : langaugepack_version = 0x%x", languagepack_info->langaugepack_version));

        status = GIRGITCONTROL_ParseProjectInfo((girgit_control_content+offset), (size - offset), &offset,
                                                       &(languagepack_info->skin_control.project_info));

        /* extract Theme descriptor length from raw Theme port folio control Data */
        GiMUtil_GetShortFromByteArray((girgit_control_content + offset), (UBYTE*)&languagepack_descriptor_length);
        offset += sizeof(USHORT);
        GiM_DBG(("parseLanguagePackInfo : languagepack_descriptor_length = %d", languagepack_descriptor_length));

        if(GiM_OK == status)
        {
            if(isSkinValid(&languagepack_info->skin_control))
            {
                languagepack_info->skin_control.cfg_version   = languagepack_info->langaugepack_version;
                languagepack_info->skin_control.girgit_action = GIRGIT_ACTION_LOAD_LANGUAGE_PACK;
                languagepack_info->skin_control.update_mode   = GIRGIT_UPDATE_MODE_FORCE;

                /* extract theme name length from the raw theme Info data                 */
                languagepack_name_length = *(girgit_control_content + offset);
                offset += sizeof(UBYTE);
                GiM_DBG(("parseLanguagePackInfo : languagepack_name_length = %d", languagepack_name_length));

                /* extract theme_name from the raw theme Info data                        */
                GiM_MemCpy(languagepack_info->languagepack_name, (girgit_control_content + offset), languagepack_name_length);
                languagepack_info->languagepack_name[languagepack_name_length] = '\0';
                offset += (languagepack_name_length * sizeof(UBYTE));
                GiM_DBG(("parseLanguagePackInfo : languagepack_name = %s", languagepack_info->languagepack_name));

                /* Lang code*/
                GiM_MemCpy(languagepack_info->skin_control.lang_code.lang, (girgit_control_content + offset), sizeof(GiM_ISO639));
                offset += sizeof(GiM_ISO639);
                GiM_DBG(("parseLanguagePackInfo : lang_code[%c%c%c]", languagepack_info->skin_control.lang_code.lang[0],languagepack_info->skin_control.lang_code.lang[1],languagepack_info->skin_control.lang_code.lang[2]));

                /* Image Mirror type */
                languagepack_info->skin_control.image_mirror_type =  *(girgit_control_content + offset);
                offset += sizeof(UBYTE);
                GiM_DBG(("parseLanguagePackInfo : image_mirror_type = 0x%x", languagepack_info->skin_control.image_mirror_type));

                /***********************************************************
                TBD :: Currently only first locator is used to fetch language pack, other locators are ignored.

                ************************************************************/
                num_locators = *(girgit_control_content + offset);
                offset += sizeof(UBYTE);
                /* Extract Girgit_locator from ThemeInfo data                             */
                status = GIRGITCONTROL_ParseGirgitLocator((girgit_control_content + offset), (size - offset), &offset,
                                &(languagepack_info->skin_control.girgit_locator));

                num_locators--;

                while(num_locators > 0)
                {
                    GIRGITCONTROL_ParseGirgitLocator((girgit_control_content + offset), (size - offset), &offset,&girgit_locator);
                    num_locators--;
                }

                /* extract main descriptor length */
                GiMUtil_GetShortFromByteArray((girgit_control_content + offset), (UBYTE*)&main_desc_length);
                offset += sizeof(USHORT);

                status |= ProcessTargettingDescriptors((girgit_control_content + offset),main_desc_length,&is_applicable);
                offset += main_desc_length;
                if(is_applicable == FALSE)
                {
                    status = GiM_ERROR;
                    GiM_ERROR_DBG(("parseLanguagePackInfo : Not targetted for this Box"));
                }
            }
            else
            {
                status = GiM_ERROR;
                offset += languagepack_descriptor_length;
                GiM_ERROR_DBG(("parseLanguagePackInfo : Not a valid LP for this Project ID or Version"));
            }
        }
    }
    *file_offset += offset;
    if(offset > size)
    {
        status = GiM_ERROR;
        GiM_DBG(("parseLanguagePackInfo : offset > size of data"));
    }

    GiM_DBG(("parseLanguagePackInfo :: status = %s", GiMLOG_Status(status)));
    return status;
}

/* Method to parse the theme catalog control information of the girgit content */
GiM_STATUS GIRGITCONTROL_ParseSkinCatalogControlContent(_in_ UBYTE *girgit_control_content, _in_ ULONG size, _out_ SKIN_CATALOG_CONTROL *skin_catalog_control)
{
    GiM_STATUS     status                  = GiM_ERROR;
    ULONG          offset                  = 0;
    UBYTE          skin_count              = 0;
    UBYTE           skin_iterator              = 0;
    GIRGIT_HEADER   girgit_control_header   = {0};


    GiM_ENTRY_DBG(("GIRGITCONTROL_ParseSkinCatalogControlContent()"));
    GiM_DBG(("GIRGITCONTROL_ParseSkinCatalogControlContent :: girgit_control_content = 0x%x \t size = %d \t skin_catalog_control = 0x%x",
        girgit_control_content, size, skin_catalog_control));

    if((NULL == girgit_control_content) || (NULL == skin_catalog_control))
    {
        GiM_DBG(("GIRGITCONTROL_ParseSkinCatalogControlContent : skin_catalog_control / control_content = NULL"));
    }
    else
    {

         status = GiM_OK;
         /* Get header size */
        if(GiM_OK == GIRGITPARSER_ParseHeaderContent(girgit_control_content, size, &girgit_control_header, &offset))
        {
            skin_catalog_control->num_skins = 0;
            skin_count = *(girgit_control_content + offset);
            offset += sizeof(UBYTE);
            GiM_DBG(("GIRGITCONTROL_ParseSkinCatalogControlContent : num_skins = %d", skin_count));

            /* Allocate memory for [num_themes] number of themes */
            if(girgit_control_header.type == GIRGIT_CONTENT_THEME_CATALOG)
            {
                skin_catalog_control->skin_type = SKIN_DERIVED_THEME;
                status = GiM_Malloc((skin_count * sizeof(THEME_INFO)),(void**)(&skin_catalog_control->skin_info));
            }
            else if(girgit_control_header.type == GIRGIT_CONTENT_LANGUAGEPACK_CATALOG)
            {
                skin_catalog_control->skin_type = SKIN_LANGUAGE_PACK;
                status = GiM_Malloc((skin_count * sizeof(LANGUAGEPACK_INFO)),(void**)(&skin_catalog_control->skin_info));
            }

            if(GiM_OK == status)
            {
                for(skin_iterator = 0; skin_iterator < skin_count; skin_iterator++)
                {
                    if(girgit_control_header.type == GIRGIT_CONTENT_THEME_CATALOG)
                    {
                        status = parseThemeInfo((girgit_control_content + offset), (size - offset), &offset,&((THEME_INFO*)skin_catalog_control->skin_info)[skin_catalog_control->num_skins]);
                    }
                    else if(girgit_control_header.type == GIRGIT_CONTENT_LANGUAGEPACK_CATALOG)
                    {
                        status = parseLanguagePackInfo((girgit_control_content + offset), (size - offset), &offset,&((LANGUAGEPACK_INFO*)skin_catalog_control->skin_info)[skin_catalog_control->num_skins]);
                    }

                    if(status == GiM_OK)
                    {
                        skin_catalog_control->num_skins++;
                    }
                    else
                    {
                        status = GiM_OK;
                    }
                }
            }
            else
            {
                GiM_FATAL_DBG(("GIRGITCONTROL_ParseSkinCatalogControlContent :: GiM_Malloc failed"));
            }
        }

    }

    if(offset > size)
    {
        status = GiM_ERROR;
        GiM_DBG(("GIRGITCONTROL_ParseSkinCatalogControlContent : Skin Catalog Contrl content size is less than required. offset[%d] size[%d]",offset,size));
    }

    GiM_DBG(("GIRGITCONTROL_ParseSkinCatalogControlContent :: status = %s", GiMLOG_GiMStatus(status)));
    GiM_EXIT_DBG(("GIRGITCONTROL_ParseSkinCatalogControlContent()"));
    return status;
}

static BOOLEAN isSkinValid(SKIN_CONTROL* skin_control)
{
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN is_valid = FALSE;
    ULONG project_id = 0;
    ULONG project_ver = 0;
    ULONG ansi_time = 0;

    status = GIRGITMANAGER_GetGID(&project_id,&project_ver);
    status |= GiM_GetCurrentUTCTimeAsLong(&ansi_time);

    if(status == GiM_OK)
    {
        if((project_id != 0) && (project_ver != 0))
        {
            if((project_id == skin_control->project_info.project_id) && (project_ver == skin_control->project_info.project_version))
            {
                if(GIRGITMANAGER_GetCurrentResolution() & skin_control->project_info.resolution_modified)
                {
                    if((ansi_time >=  skin_control->project_info.start_time) && (ansi_time <  skin_control->project_info.end_time))
                    {
                        is_valid = TRUE;
                    }
                }
            }
        }
        else
        {
            is_valid = TRUE;
        }
    }
    return is_valid;
}

GiM_STATUS ProcessTargettingDescriptors(_in_ UBYTE* data,_in_ ULONG data_length,_out_ BOOLEAN *is_applicable)
{
    GiM_STATUS status = GiM_ERROR;
    USHORT offset = 0;
    UBYTE descriptor_type = 0;
    UBYTE descriptor_length = 0;
    BOOLEAN is_subscriber_desc_found = FALSE;
    UBYTE num_of_subscribers = 0;
    ULONG campaign_subscriber_id = 0;
    ULONG subscriber_id = 0;
    USHORT subscriber_id_offset = 0;
    UBYTE count = 0;

    if((data != NULL) && (is_applicable != NULL))
    {
        status = GiM_OK;
        *is_applicable = FALSE;

        while((status == GiM_OK) && (offset < data_length))
        {
            descriptor_type = data[offset];
            offset++;
            descriptor_length = data[offset];
            offset++;

            switch(descriptor_type)
            {
                case 0x10:
                    is_subscriber_desc_found = TRUE;

                    num_of_subscribers = data[offset] & 0x3F;
                    subscriber_id_offset = offset + 1;
                    subscriber_id = GiM_GetSubscriberId();

                    GiM_DBG(("ProcessTargettingDescriptors : Subscriber id[%d] Num Of Subscribers[%d]",
                        subscriber_id, num_of_subscribers));

                    if ((1 + (num_of_subscribers * sizeof(subscriber_id))) == descriptor_length)
                    {
                        for (count = 0; ((count <= num_of_subscribers) && (*is_applicable == FALSE)) ;
                            count++)
                        {
                            GiMUtil_GetLongFromByteArray(data + subscriber_id_offset, (UBYTE*)&campaign_subscriber_id);
                            subscriber_id_offset += sizeof(subscriber_id);
                            *is_applicable = (campaign_subscriber_id == subscriber_id);
                            GiM_DBG(("ProcessTargettingDescriptors : Targeted Subscriber id[%d] is_campaign_applicable[%d]",
                                campaign_subscriber_id, *is_applicable));
                        }
                    }
                    else
                    {
                        status = GiM_ERROR;
                        *is_applicable = FALSE;
                        GiM_ERROR_DBG(("ProcessTargettingDescriptors : Invalid SUBSCRIBER descriptor payload"));
                    }
                    offset += descriptor_length;
                    break;
            }
        }

        if(is_subscriber_desc_found == FALSE)
        {
            /*  No Subscriber desc in campaign --> then LP is applicable for all */
            *is_applicable = TRUE;
        }
    }

    GiM_DBG(("ProcessTargettingDescriptors : is_applicable id[%d] status[%d]",
                        *is_applicable, status));

    return status;
}

