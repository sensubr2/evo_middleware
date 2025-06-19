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
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  util                                                *
*  File Name           :  gimutil.c                                           *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/
#include<stdio.h>
#include <stdlib.h>
#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"
#include "girgitconfig.h"
#include "girgitcontrol.h"
#include "loaderfactory.h"
#include "skinloader.h"
#include "girgitmanager.h"


#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_UTIL_DBG(params)
#else
    #define GiM_DBG(params)
#endif

static UBYTE tagCount = 0;

void GiMUtil_GetLongFromByteArray(_in_ UBYTE *src, _out_ UBYTE *dest)
{
#ifndef CPU_BIG_ENDIAN
        ((UBYTE *)dest)[3] = ((UBYTE *)src)[0];
        ((UBYTE *)dest)[2] = ((UBYTE *)src)[1];
        ((UBYTE *)dest)[1] = ((UBYTE *)src)[2];
        ((UBYTE *)dest)[0] = ((UBYTE *)src)[3];
#else
        ((UBYTE *)dest)[0] = ((UBYTE *)src)[0];
        ((UBYTE *)dest)[1] = ((UBYTE *)src)[1];
        ((UBYTE *)dest)[2] = ((UBYTE *)src)[2];
        ((UBYTE *)dest)[3] = ((UBYTE *)src)[3];
#endif

}

void GiMUtil_GetShortFromByteArray(_in_ UBYTE *src, _out_ UBYTE *dest)
{
#ifndef CPU_BIG_ENDIAN
        ((UBYTE *)dest)[1] = ((UBYTE *)src)[0];
        ((UBYTE *)dest)[0] = ((UBYTE *)src)[1];
#else
        ((UBYTE *)dest)[0] = ((UBYTE *)src)[0];
        ((UBYTE *)dest)[1] = ((UBYTE *)src)[1];
#endif

}

GiM_TAG GiMUtil_GenerateHandle()
{
    ULONG    timeStamp  = 0;

    GiM_ENTRY_DBG(("GiMUtil_GenerateHandle()"));

    GiM_GetCurrentUTCTimeAsLong(&timeStamp);
    tagCount++;

    GiM_DBG(("GiMUtil_GenerateHandle :: timeStamp = 0x%x", timeStamp+tagCount));
    GiM_EXIT_DBG(("GiMUtil_GenerateHandle()"));
    return (timeStamp+tagCount);
}

GiM_STATUS GiMUtil_GetFilePath(_in_ UBYTE* file_url, _out_ UBYTE* file_path)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE length = 0;
    UBYTE *temp_file_url = NULL;

    GiM_ENTRY_DBG(("GiMUtil_GetFilePath()"));
    GiM_DBG(("GiMUtil_GetFilePath :: file_url = %s", file_url));

    if((file_url != NULL) && (file_path != NULL))
    {
        status = GiM_StrrChr((const UBYTE*)file_url, '/',&temp_file_url);
        if(status == GiM_OK)
        {
            length = temp_file_url - file_url + 2;
            status = GiM_StrnCpy((UBYTE*)file_path, (const UBYTE*)file_url, length);
            file_path[length] = '\0';
        }
        else
        {
            /* In case of FFS no '/' is available */
            status = GiM_StrCpy((UBYTE*)file_path,(const UBYTE*)"");
            status = GiM_OK;
        }
    }

    GiM_DBG(("GiMUtil_GetFilePath :: file_path = %s \t status = %s", file_path, GiMLOG_Status(status)));
    GiM_EXIT_DBG(("GiMUtil_GetFilePath()"));
    return status;
}

GiM_STATUS GiMUtil_GetFileNameFromUrl(_in_ UBYTE* file_url, _out_ UBYTE* file_name)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE *temp_file_url = NULL;

    GiM_ENTRY_DBG(("GiMUtil_GetFileNameFromUrl()"));

    if((file_url != NULL) && (file_name != NULL))
    {
        status = GiM_StrrChr((const UBYTE*)file_url, '/',&temp_file_url);
        if(status == GiM_OK)
        {
            status = GiM_StrCpy((UBYTE*)file_name, (const UBYTE*)(temp_file_url+1));
        }
        else
        {
            status = GiM_StrCpy((UBYTE*)file_name, (const UBYTE*)file_url);
        }
    }

    GiM_DBG(("GiMUtil_GetFileNameFromUrl :: file_url = %s \t file_name = %s \t status = %s", file_url, file_name, GiMLOG_Status(status)));
    GiM_EXIT_DBG(("GiMUtil_GetFileNameFromUrl()"));

    return status;
}

GiM_STATUS GiMUtil_CompareLanguage(_in_ GiM_ISO639 language1, _in_ GiM_ISO639 language2, _out_ BOOLEAN *same)
{
    STATUS status = GiM_OK;
    ULONG  counter = 0;

    GiM_ENTRY_DBG(("GiMUtil_CompareLanguage()"));
    GiM_DBG(("GiMUtil_CompareLanguage :: "));

    if (NULL != same)
    {
        *same = TRUE;
        for (counter = 0; counter < ISO639_LANG_LEN; counter++)
        {
            if (language1.lang[counter] != language2.lang[counter])
            {
                *same = FALSE;
                break;
            }
        }
    }

    GiM_DBG(("GiMUtil_CompareLanguage :: status = %s \t comparison result = %s", GiMLOG_Status(status), GiMLOG_BooleanStatus(*same)));
    GiM_EXIT_DBG(("GiMUtil_CompareLanguage()"));
    return status;
}

/******************************************************************************
* Function: GiM_IsResolutionSupported                                                *
*                                                                             *
* Description: Check if the Given Resolution is supported                   *
*                                                                             *
* Returns:  TRUE -- Supported                       *
*           FALSE -- Not Supported                   *
*                                                                             *
* Parameters: _in_ ULONG new_resolution_mask                                   *
*                                                                             *
*******************************************************************************/
BOOLEAN GiMUtil_IsResolutionSupported(_in_ ULONG new_resolution)
{
    ULONG supported_resolutions = 0;
    BOOLEAN is_supported = FALSE;

    GiM_ENTRY_DBG(("GiMUtil_IsResolutionSupported()"));
    GiM_DBG(("GiMUtil_IsResolutionSupported :: new_resolution = 0x%x", new_resolution));

    supported_resolutions = GIRGITMANAGER_GetSupportedResolutions();
    if((supported_resolutions & new_resolution) == new_resolution)
    {
        is_supported = TRUE;
    }

    GiM_DBG(("GiMUtil_IsResolutionSupported :: is_supported = %s", GiMLOG_BooleanStatus(is_supported)));
    GiM_EXIT_DBG(("GiMUtil_IsResolutionSupported()"));
    return is_supported;
}

GiM_STATUS GiMUtil_GetCompatiableGiMResolution(_in_ ULONG new_resolution,E_GiM_RESOLUTION* new_gim_resolution)
{
    GiM_STATUS status = GiM_ERROR;
    ULONG resolution[5] = {RESOLUTION_SD_640X480,RESOLUTION_SD_720X480,RESOLUTION_SD_720X576,RESOLUTION_HD_1280X720,RESOLUTION_HD_1920X1080};
    ULONG res_index = 0;

    if (new_gim_resolution != NULL)
    {
        status = GiM_ConvertToGiMResolution(new_resolution,new_gim_resolution);
        if(status == GiM_OK)
        {
            if((*new_gim_resolution != RESOLUTION_NONE) && (GiMUtil_IsResolutionSupported(*new_gim_resolution) == TRUE))
            {
                status = GiM_OK;
            }
            else
            {
                if(*new_gim_resolution == RESOLUTION_SD_640X480)
                {
                    resolution[0] = RESOLUTION_SD_720X480;
                    resolution[1] = RESOLUTION_SD_720X576;
                    resolution[2] = RESOLUTION_HD_1280X720;
                    resolution[3] = RESOLUTION_HD_1920X1080;
                }
                else if(*new_gim_resolution == RESOLUTION_SD_720X576)
                {
                    resolution[0] = RESOLUTION_SD_640X480;
                    resolution[1] = RESOLUTION_SD_720X480;
                    resolution[2] = RESOLUTION_HD_1280X720;
                    resolution[3] = RESOLUTION_HD_1920X1080;
                }
                else if(*new_gim_resolution == RESOLUTION_HD_1280X720)
                {
                    resolution[0] = RESOLUTION_HD_1920X1080;
                    resolution[1] = RESOLUTION_SD_640X480;
                    resolution[2] = RESOLUTION_SD_720X480;
                    resolution[3] = RESOLUTION_SD_720X576;
                }
                else if(*new_gim_resolution == RESOLUTION_HD_1920X1080)
                {
                    resolution[0] = RESOLUTION_HD_1280X720;
                    resolution[1] = RESOLUTION_SD_640X480;
                    resolution[2] = RESOLUTION_SD_720X480;
                    resolution[3] = RESOLUTION_SD_720X576;
                }
                else if(*new_gim_resolution == RESOLUTION_SD_720X480)
                {
                    resolution[0] = RESOLUTION_SD_640X480;
                    resolution[1] = RESOLUTION_SD_720X576;
                    resolution[2] = RESOLUTION_HD_1280X720;
                    resolution[3] = RESOLUTION_HD_1920X1080;
                }

                *new_gim_resolution = RESOLUTION_NONE;

                for(res_index =0; res_index < 5; res_index++)
                {
                    if(GiMUtil_IsResolutionSupported(resolution[res_index]) == TRUE)
                    {
                        *new_gim_resolution = resolution[res_index];
                        status = GiM_OK;
                        break;
                    }
                }

                if(*new_gim_resolution == RESOLUTION_NONE)
                {
                    status = GiM_ERROR;
                }
            }
        }
    }
    return status;
}

/******************************************************************************
* Function: GiM_GetSkinID                                                *
*                                                                             *
* Description: Get Skin ID for the given Skin Category                  *
*                                                                             *
* Returns:  GiM_OK -- Successfull                       *
*           GiM_ERROR -- Failure                   *
*                                                                             *
* Parameters: _in_ E_GiM_SKIN_CATEGORY skin_category                                    *
*           _out_ ULONG* skin_id                       *
*                                                       *
*******************************************************************************/
GiM_STATUS GiMUtil_GetSkinIDForSkinCategory(_in_ ULONG skin_category, _out_ ULONG* skin_id)
{
    GiM_STATUS status = GiM_ERROR;
    ULONG applied_updates_list[SKIN_MAX_CATEGORIES] = {GiM_INVALID_HANDLE};
    UBYTE index = 0;

    GiM_ENTRY_DBG(("GiMUtil_GetSkinIDForSkinCategory()"));
    GiM_DBG(("GiMUtil_GetSkinIDForSkinCategory :: "));

    if(skin_id != NULL)
    {
        status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN,LOADER_STATE_SUCCESS,applied_updates_list);
        if(status == GiM_OK)
        {
            index = LOADERFACTORY_GetIndexInSkinSequence(skin_category);
            if(index < LOADERFACTORY_GetMaxNumberOfSkins())
            {
                if(applied_updates_list[index] != GiM_INVALID_HANDLE)
                {
                    status = LOADERFACTORY_GetLoaderProperty(applied_updates_list[index], LOADER_PROPERTY_SKIN_ID, skin_id);
                }
                else
                {
                    status = GiM_ERROR;
                }
            }
            else
            {
                status = GiM_ERROR;
                GiM_ERROR_DBG(("GiM_GetSkinID : Invalid Skin Category [%d]", skin_category));
            }
        }
        else
        {
            GiM_ERROR_DBG(("Unable to get Applied Loaders"));
        }
    }

    GiM_DBG(("GiMUtil_GetSkinIDForSkinCategory :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("GiMUtil_GetSkinIDForSkinCategory()"));
    return status;
}

/******************************************************************************
* Function: GiMUtil_GetLoaderForSkinCategory                                                *
*                                                                             *
* Description: Get Applied Loader  for the given Skin Category                  *
*                                                                             *
* Returns:  GiM_OK -- Successfull                       *
*           GiM_ERROR -- Failure                   *
*                                                                             *
* Parameters: _in_ E_GiM_SKIN_CATEGORY skin_category                                    *
*           _out_ void** loader                       *
*                                                       *
*******************************************************************************/
GiM_STATUS GiMUtil_GetLoaderForSkinCategory(_in_ ULONG skin_category, _out_ void** loader)
{
    GiM_STATUS status = GiM_ERROR;
    ULONG applied_updates_list[SKIN_MAX_CATEGORIES] = {GiM_INVALID_HANDLE};
    UBYTE index = 0;

    GiM_ENTRY_DBG(("GiMUtil_GetLoaderForSkinCategory()"));
    GiM_DBG(("GiMUtil_GetLoaderForSkinCategory :: "));

    if(loader != NULL)
    {
        status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN,LOADER_STATE_SUCCESS,applied_updates_list);
        if(status == GiM_OK)
        {
            index = LOADERFACTORY_GetIndexInSkinSequence(skin_category);
            if(index < LOADERFACTORY_GetMaxNumberOfSkins())
            {
                if(applied_updates_list[index] != GiM_INVALID_HANDLE)
                {
                    status = LOADERFACTORY_GetLoader(applied_updates_list[index],(GiM_LOADER**)loader);
                }
                else
                {
                    status = GiM_ERROR;
                }
            }
            else
            {
                status = GiM_ERROR;
                GiM_ERROR_DBG(("GiMUtil_GetLoaderForSkinCategory : Invalid Skin Category [%d]", skin_category));
            }
        }
        else
        {
            GiM_ERROR_DBG(("Unable to get Applied Loaders"));
        }
    }

    GiM_DBG(("GiMUtil_GetLoaderForSkinCategory :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("GiMUtil_GetLoaderForSkinCategory()"));
    return status;
}

BOOLEAN GiMUtil_isSkinLoaded(ULONG cfg_version, E_GiM_SKIN_CATEGORY skin_category)
{
    BOOLEAN isLoaded = FALSE;
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER *loader = NULL;
    ULONG applied_updates_list[SKIN_MAX_CATEGORIES] = {GiM_INVALID_HANDLE};
    UBYTE index = 0;

    GiM_ENTRY_DBG(("GiMUtil_isDULoaded()"));
    GiM_DBG(("GiMUtil_isDULoaded :: fileversion = 0x%x", cfg_version));

    status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN,LOADER_STATE_SUCCESS,applied_updates_list);
    if(status == GiM_OK)
    {
        index = LOADERFACTORY_GetIndexInSkinSequence(skin_category);
        if(index < LOADERFACTORY_GetMaxNumberOfSkins())
        {
            if(applied_updates_list[index] != GiM_INVALID_HANDLE)
            {
                status = LOADERFACTORY_GetLoader(applied_updates_list[index], &loader);
                if((status == GiM_OK)
                &&(cfg_version == (((SKIN_LOADER*)(loader->loader))->skin_control.cfg_version)))
                {
                    isLoaded = TRUE;
                }
            }
        }
    }

    GiM_DBG(("GiMUtil_isDULoaded :: isLoaded = %s", GiMLOG_BooleanStatus(isLoaded)));
    GiM_EXIT_DBG(("GiMUtil_isDULoaded()"));

    return isLoaded;
}

ULONG GiMUtil_GetRandomNumber(void)
{
  
    ULONG random_number = 0;
   
    ULONG randomNumber = 0;

  
    randomNumber = rand();
    random_number = (randomNumber % GiM_GetDUIPDownloadDelayRandamisationWindow()) * 1000;
    
    GiM_DBG(("GiMUtil_GetRandomNumber :: GiMUtil_GetRandomNumber = [%d]", random_number));

    return random_number;
}


BOOLEAN GiMUtil_isTunerRequiredForLocator(GIRGIT_LOCATOR *girgit_locator)
{
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN is_tuner_required = FALSE;
    UBYTE *dest_str = NULL;

    if(girgit_locator != NULL)
    {
        switch(girgit_locator->mode)
        {
            case GIRGIT_LOCATE_MODE_BAT:
            case GIRGIT_LOCATE_MODE_NIT:
            case GIRGIT_LOCATE_MODE_SERVICE_REF:
                is_tuner_required = TRUE;
                break;

            case GIRGIT_LOCATE_MODE_URI_REF:
                GiM_DBG(("GiMUtil_isTunerRequiredForLocator :: URI =%s",girgit_locator->loc.uri.URI));
                status = GiM_StrStr(girgit_locator->loc.uri.URI, (UBYTE*)"dvb://", &dest_str);
                if(status == GiM_OK)
                {
                    is_tuner_required = TRUE;
                }
                break;
        }
    }
    GiM_DBG(("GiMUtil_isTunerRequiredForLocator :: is_tuner_required = %s",GiMLOG_BooleanStatus(is_tuner_required)));
    return is_tuner_required;
}

BOOLEAN GiMUtil_isSkinPersisted(GIRGIT_LOCATOR *girgit_locator)
{
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN is_skin_persisted = FALSE;
	E_DATA_SOURCE file_source = DATA_SOURCE_LAST;

    if(girgit_locator != NULL)
    {
       if(GiMUtil_isTunerRequiredForLocator(girgit_locator) == FALSE)
       {
       	   if(girgit_locator->mode == GIRGIT_LOCATE_MODE_URI_REF)
       	   {
			   status = GIM_FILESYSTEM_GetDataSource(girgit_locator->loc.uri.URI,&file_source);
			   if((status == GiM_OK) && ((file_source == DATA_SOURCE_FFS) || (file_source == DATA_SOURCE_FLASH) || (file_source == DATA_SOURCE_HDD)))
			   {
				   is_skin_persisted = TRUE;
			   }
		   }
		   else
		   {
		   	is_skin_persisted = TRUE;
		   }
	   }
    }
    GiM_DBG(("GiMUtil_isSkinPersisted :: is_skin_persisted = %s",GiMLOG_BooleanStatus(is_skin_persisted)));
    return is_skin_persisted;
}

GiM_STATUS GiMUtil_GetServiceLocatorFormURI(UBYTE* uri,GIRGIT_SERVICE_REF *serv_ref)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE *service_uri = NULL;
    ULONG onid = 0;
    ULONG tsid = 0;
    ULONG svcid = 0;

    if((uri != NULL) &&(serv_ref != NULL))
    {
        status = GiM_StrStr(uri, (UBYTE*)"dvb://", &service_uri);

        if(status == GiM_OK)
        {
             /* Extract service ref from the dvb triplet */
            /* Service ref format is "dvb://onid.tsid.sid." */
            sscanf((const char *)service_uri, "dvb://%x.%x.%x",
                            (unsigned int *)&onid, (unsigned int *)&tsid,
                            (unsigned int *)&svcid);
            GiM_DBG(("GiMUtil_GetServiceLocatorFormURI :: network_id[0x%x], tsid[0x%x],service_id[0x%x]", onid,tsid,svcid));

            serv_ref->original_network_id = (USHORT)onid;
            serv_ref->transport_stream_id = (USHORT)tsid;
            serv_ref->service_id = (USHORT)svcid;
            status = GiM_OK;
       }
    }

    return status;
}

BOOLEAN GiMUtil_IsFdrFile(UBYTE* file_name){

	BOOLEAN is_fdr = FALSE;
	UBYTE* dest_str;
	//As of now only TestApp.fdr is considered as a Custom resource. If required, other new files can be added as Custom in future.
	if((GiM_StrStr((const UBYTE*)file_name,(UBYTE*)".fdr", &dest_str) == GiM_OK)){
		is_fdr = TRUE;
	}

	return is_fdr;
}

E_GiM_EMM_CATEGORY GiMUtil_GetEmmCategory(UBYTE girgit_action,UBYTE project_type)
{
    E_GiM_EMM_CATEGORY emm_category = GiM_EMM_INVALID;

    switch(girgit_action)
    {
        case GIRGIT_ACTION_LOAD_DU:
        case GIRGIT_ACTION_REMOVE_DU:
            if(project_type == SKIN_BASE_DU)
            {
                emm_category = GiM_EMM_BASE_DU;
            }
            else if(project_type == SKIN_THEME_DU)
            {
                emm_category = GiM_EMM_THEME_DU;
            }
			else if(project_type == SKIN_EPG_UPDATE_DU)
            {
                emm_category = GiM_EMM_EPG_UPDATE_DU;
            }
            break;

            case GIRGIT_ACTION_LOAD_EPG_UPDATE: 
            case GIRGIT_ACTION_REMOVE_EPG_UPDATE:
                if(project_type == SKIN_BASE_EPG_UPDATE)
                {
                    emm_category = GiM_EMM_BASE_EPG_UPDATE;
                }
            break;
        
        case GIRGIT_ACTION_CHANGE_THEME_CATALOG_SERVICE:
            emm_category = GiM_EMM_THEME_CATALOG_SERVICE;
            break;

        case GIRGIT_ACTION_CLEAR_NVRAM:
        case GIRGIT_ACTION_CLEAR_FLASH:
            emm_category = GiM_EMM_GIRGIT_FAILURE_RECOVERY;
            break;

        default:
            break;
    }
    return emm_category;
}

E_GiM_SKIN_CATEGORY GiMUtil_GetSkinCategory(E_GiM_EMM_CATEGORY emm_category)
{
    E_GiM_SKIN_CATEGORY skin_category = SKIN_MAX_CATEGORIES;

    switch(emm_category)
    {
        case GiM_EMM_BASE_DU:
			skin_category = SKIN_BASE_DU;
			break;	
			
        case GiM_EMM_THEME_DU:			
			skin_category = SKIN_THEME_DU;
			break;	
			
		case GiM_EMM_BASE_EPG_UPDATE:		
			skin_category = SKIN_BASE_EPG_UPDATE;
			break;	
			
		case GiM_EMM_EPG_UPDATE_DU:				
			skin_category = SKIN_EPG_UPDATE_DU;
			break;
			
        default:
            break;
    }
    return skin_category;
}

