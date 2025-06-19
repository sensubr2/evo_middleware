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
*  Task/Module Name    :  Appengine                                           *
*  File Name           :  gimadapter.c                                        *
*  Author              :  Venkata  G                                          *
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

#include <string.h>
#ifdef FEATURE_GIRGIT_MANAGER
#include "gimtypes.h"
#include "gimutil.h"
#include "apitype.h"
#include "apirtc.h"
#include "xtv1_037.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apievent.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apixdbg.h"
#include "apicagen.h"
#include "device.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicaprv.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "apicontext.h"

/* AppEngine includes */
#include "appmgr.h"
#include "appbase.h"
#include "data2ird.h"
#include "transportstream.h"
#include "istorage.h"
#include "parental.h"
#include "videoguard.h"
#include "dvbsim.h"
#include "stream.h"
#include "favourites.h"
#include "networksearch.h"
#include "onsim.h"
#include "appevent.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "girgitmanageradapter.h"
#include "gimadapter.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "clientdef.h"

#ifdef FEATURE_GiM_COMPRESSSION_SUPPORT	
#include "zlib.h"
#endif
extern XSTATUS ENGAPIXtvEimIsTunerAvailable(_in_ LONG seconds, _in_ GUARD_TIME_MASK guard_time_mask, _out_ BOOLEAN *is_tuner_available);

static void DeleteOldGirgitFFSData(void);

GiMEventHandlerCbk fpGiMEventCbk = NULL;

GiM_STATUS GiM_Malloc(ULONG size, void **ptr)
{
    GiM_STATUS status = GiM_ERROR;

    if((size > 0) && (ptr != NULL))
    {
        *ptr = APIMalloc(size);

        if(*ptr != NULL)
        {
            GiM_MemSet(*ptr,0x0,size);
            status = GiM_OK;
        }
        else
        {
            status = GiM_NO_MEMORY;
        }
    }

    return status;
}

GiM_STATUS GiM_Realloc(void *src, ULONG size, void **dest)
{
    GiM_STATUS status = GiM_ERROR;

    if((size > 0) && (dest != NULL))
    {
       *dest = APIRealloc(src,size);

        if(*dest != NULL)
        {
            status = GiM_OK;
        }
        else
        {
            status = GiM_NO_MEMORY;
        }
    }

    return status;
}

GiM_STATUS GiM_Free(void **ptr)
{
    if((ptr != NULL) && (*ptr != NULL))
    {
        APIFree(*ptr);
        *ptr = NULL;
    }

    return GiM_OK;
}

GiM_STATUS GiM_MemSize(void *ptr, ULONG *size)
{
    GiM_STATUS  status  = GiM_ERROR;

    if((ptr != NULL) && (size != NULL))
    {
        *size  = APIMemsize(ptr);
        status = GiM_OK;
    }

    return status;
}

GiM_STATUS GiM_MemSet(void *ptr, ULONG value, ULONG size)
{
    GiM_STATUS  status  = GiM_ERROR;

    if(ptr != NULL)
    {
        memset(ptr,value,size);
        status = GiM_OK;
    }

    return status;
}

GiM_STATUS GiM_MemCpy(void *dest, const void *src, ULONG length)
{
    GiM_STATUS  status  = GiM_ERROR;

    if((dest != NULL) && (src != NULL))
    {
        memcpy(dest,src,length);
        status = GiM_OK;
    }

    return status;
}

GiM_STATUS GiM_StrLen(const UBYTE *string, USHORT *length)
{
    GiM_STATUS  status  = GiM_ERROR;

    if ((string != NULL) && (length != NULL))
    {
        if(APIStrLen(string,length) == OK)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_StrCpy(UBYTE *dest, const UBYTE *src)
{
    GiM_STATUS  status  = GiM_ERROR;

    if ((dest != NULL) && (src != NULL))
    {
        if(APIStrCpy(dest,src) == OK)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_StrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    GiM_STATUS  status  = GiM_ERROR;

    if ((dest != NULL) && (src != NULL))
    {
        if(APIStrnCpy(dest,src,count) != ERROR)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_StrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
   GiM_STATUS  status  = GiM_ERROR;

    if ((string1 != NULL) && (string2 != NULL) && (same != NULL))
    {
        if(APIStrCmp(string1,string2,same) == OK)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_StrCat(UBYTE *dest, const UBYTE *src)
{
    GiM_STATUS  status  = GiM_ERROR;

    if ((dest != NULL) && (src != NULL))
    {
        if(APIStrCat(dest,src) == OK)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_StrChr(const UBYTE *src,UBYTE chr, UBYTE **dest)
{
    GiM_STATUS  status  = GiM_ERROR;

    if ((src != NULL) && (dest != NULL))
    {
        *dest = (UBYTE*)strchr((char*)src,chr);
        if(*dest != NULL)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_StrrChr(const UBYTE *src,UBYTE chr, UBYTE **dest)
{
    GiM_STATUS  status  = GiM_ERROR;

    if ((src != NULL) && (dest != NULL))
    {
        *dest = (UBYTE*)strrchr((char*)src,chr);
        if(*dest != NULL)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_StrStr(const UBYTE *src_str, UBYTE *search_str, UBYTE **dest_str)
{
    GiM_STATUS status = GiM_ERROR;

    if((src_str != NULL) && (search_str != NULL) && (dest_str != NULL))
    {
        *dest_str = (UBYTE*)strstr((char*)src_str,(const char *)search_str);
        if(*dest_str != NULL)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_GetLinkageService(UBYTE table_type, ULONG linkage_id, GIRGIT_SERVICE_REF *serv_ref)
{
    GiM_STATUS  status      = GiM_ERROR;
    LOCATOR     serv_locator= {0};

    if(serv_ref != NULL)
    {
        serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        if(ENGAPIDvbSimGetLinkageService(table_type,(UBYTE)linkage_id,NULL,0,&serv_locator) == OK)
        {
            serv_ref->service_id            = serv_locator.loc.srv_ref.service_id;
            serv_ref->transport_stream_id   = serv_locator.loc.srv_ref.transport_stream_id;
            serv_ref->original_network_id   = serv_locator.loc.srv_ref.original_network_id;
            status = GiM_OK;
        }
    }

    return status;
}

GiM_STATUS GiM_Tune(GIRGIT_SERVICE_REF *serv_ref)
{
    GiM_STATUS  status      = GiM_ERROR;
    TUNE_STATE  tune_state  = TUNE_STATE_NONE;
    XULONG      conflict_handle = 0;
    LOCATOR     locator = {0};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    if(serv_ref != NULL)
    {
        locator.loc_type                        = LOCATOR_TYPE_DVB_SERVICE;
        locator.loc.srv_ref.service_id          = serv_ref->service_id;
        locator.loc.srv_ref.transport_stream_id = serv_ref->transport_stream_id;
        locator.loc.srv_ref.original_network_id = serv_ref->original_network_id;

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            if(ENGAPIStreamStateLiveTune(&locator,&conflict_handle,TRUE,&tune_state,TRUE, context_id) == OK)
            {
                status = GiM_OK;
            }
        }
    }

    return status;
}

GiM_STATUS GiM_GetCurrentUTCTimeAsLong(ULONG *ansi_time)
{
    GiM_STATUS  status  = GiM_ERROR;

    if(ansi_time != NULL)
    {
        if(ENGAPIAppBaseGetCurrentUTCTimeAsLong(ansi_time) == OK)
        {
            status = GiM_OK;
        }
    }

    return status;
}

GiM_STATUS GiM_StartTimer(ULONG delay, GiM_TIMER_CALLBACK timer_callback, ULONG *timer_id,TAG user_data )
{
    GiM_STATUS  status  = GiM_ERROR;

    if((timer_id != NULL) && (timer_callback != NULL))
    {
        if(TIMERUTIL_StartTimer(timer_id,delay,(TIMER_CALLBACK)timer_callback,user_data) == OK)
        {
            status = GiM_OK;
        }
    }
    return status;
}

GiM_STATUS GiM_StopTimer(ULONG timer_id)
{
    GiM_STATUS  status  = GiM_ERROR;

    if(timer_id != GiM_INVALID_TIMER_ID)
    {
        if(TIMERUTIL_StopTimer(timer_id) == OK)
        {
            status = GiM_OK;
        }
    }

    return status;
}

GiM_STATUS GiM_SendSelfEvent(ULONG event, void *payload, ULONG payload_length)
{
    GiM_STATUS  status  = GiM_ERROR;

    if(payload != NULL)
    {
        status = GiM_OK;
        switch(event)
        {
            case GiM_EV_GIRGIT_EMM:
                event   = EV_CA_RAW_DATA_TO_IRD;
                break;

            case GiM_EV_GIRGIT_URL:
                event   = EV_OFS_START_URL_TRIGGER;
                break;

            case GiM_EV_FILE_ACQUIRED:
                event   = EV_OFS_OBJECT_ACQUIRED;
                break;

            case GiM_EV_FILE_NOT_ACQUIRED:
                event   = EV_OFS_OBJECT_NOT_ACQUIRED;
                break;

            case GiM_EV_DROID_TEST_RESULT:
                event   = EV_DROID_TEST_RESULT;
                break;

            case GiM_EV_EXECUTE_UPDATE:
                event   = AP_EV_MISC_GiM_EXECUTE_UPDATE;
                break;

            default:
                status  = GiM_ERROR;
                break;
        }
        if(status == GiM_OK)
        {
            if(APISendSelfEvent(event,payload,payload_length) != OK)
            {
                status  = GiM_ERROR;
            }
        }
    }

    return status;
}

GiM_STATUS GiM_RegisterEventHandlerCallback(GiMEventHandlerCbk cbk)
{
    GiM_STATUS  status  = GiM_ERROR;

    if(cbk != NULL)
    {
        fpGiMEventCbk =  cbk;
        DeleteOldGirgitFFSData();
        status = GiM_OK;
    }
    return status;
}

GiM_STATUS GiM_GetSystemResolution(E_GiM_RESOLUTION* gim_resolution)
{
    GiM_STATUS  status = GiM_ERROR;
    ULONG resolution = DR_PASS_THROUGH;
#ifdef FEATURE_HDSUPPORT
    NVRAM_HD_SETTINGS nvram_hd_settings = {0};
#endif

    if(gim_resolution != NULL)
    {
#ifdef FEATURE_HDSUPPORT
        status = STORAGE_GetHDSettings(&nvram_hd_settings);
        if(status == GiM_OK)
        {
            resolution = (nvram_hd_settings.active_video_mode)>>BIT_TO_SHIFT;
        }
#endif
        status = GiMUtil_GetCompatiableGiMResolution(resolution,gim_resolution);
    }
    return status;
}

GiM_STATUS GiM_ConvertToGiMResolution(ULONG resolution,E_GiM_RESOLUTION* gim_resolution)
{
    GiM_STATUS status = GiM_ERROR;

    if(gim_resolution != NULL)
    {
        status = GiM_OK;

        switch(resolution)
        {
            case DR_640X480P:
                *gim_resolution = RESOLUTION_SD_640X480;
                break;

            case DR_720X576I:
            case DR_720X576P:
                *gim_resolution = RESOLUTION_SD_720X576;
                break;

            case DR_1280X720P:
                *gim_resolution = RESOLUTION_HD_1280X720;
                break;

            case DR_1920X1080I:
            case DR_1920X1080P:
                *gim_resolution = RESOLUTION_HD_1920X1080;
                break;

            case DR_720X480I:
            case DR_720X480P:
                *gim_resolution = RESOLUTION_SD_720X480;
                break;

            default:
                *gim_resolution = RESOLUTION_NONE;
                break;
        }
    }

    return status;

}

GiM_STATUS GiM_GetSystemLanguage(GiM_ISO639* language)
{
    GiM_STATUS  status = GiM_ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};
    NVRAM_CUSTOM_OSD_SETTINGS   osd_settings        = {0};

    if ( CLIENT_IsClientCustomOSDLanguageSupport() )
    {
        status = STORAGE_GetCustomOSDSettings(&osd_settings);
        if(status == GiM_OK)
        {
            memcpy(language->lang, osd_settings.lang.lang, sizeof(ISO639));
        }
    }

    if (status != GiM_OK)
    {
        status = STORAGE_GetGeneralSettings(&general_settings);
        if(status == GiM_OK)
        {
          memcpy(language->lang, general_settings.box_language.lang, sizeof(ISO639));
        }
    }
    return status;
}

STATUS HandleGirgitEvent(ULONG event, void *payload)
{
    STATUS     status = ERROR;
    UBYTE      *action_type = payload;
    GIRGIT_URI uri = {0};
    USHORT uri_length = 0;

    if(payload != NULL)
    {
        switch (event)
        {
            case EV_CA_RAW_DATA_TO_IRD:
                if((*action_type == GiM_DU_ACTION_TYPE) ||(*action_type == DU_ACTION_TYPE))
                {
                    event   = GiM_EV_GIRGIT_EMM;
                }
                else
                {
                    status = STATUS_CONTINUE;
                }
                break;

            case EV_OFS_START_URL_TRIGGER:
                event = GiM_EV_GIRGIT_URL;
                APIStrLen(payload, &uri_length);
                if(uri_length > (GiM_MAX_URI_SIZE-1))
                {
                    uri.uriLen = (UBYTE)GiM_MAX_URI_SIZE-1;
                }
                else
                {
                    uri.uriLen = (UBYTE)uri_length;
                }
                memcpy(uri.URI, payload, uri.uriLen);
                payload = &uri;
                break;

            case EV_OFS_OBJECT_ACQUIRED:
            case EV_OFS_OBJECT_NOT_ACQUIRED:
                status = FILESYSTEM_Handler(event, payload);
                break;

            case EV_NEW_TDT_SUB_TABLE:
                event = GiM_EV_NEW_TDT_SUB_TABLE;
                break;

            case AP_EV_MISC_GiM_EXECUTE_UPDATE:
                event = GiM_EV_EXECUTE_UPDATE;
                break;

            default:
                status = STATUS_CONTINUE;
                break;
        }

        if((status == ERROR) &&(fpGiMEventCbk != NULL))
        {
           if((status = fpGiMEventCbk(event,payload)) != GiM_OK)
           {
                status = STATUS_CONTINUE;
           }
        }
    }
    return status;
}

GiM_STATUS GiM_GetFlashFileSystem(GiM_FAT** file_system)
{
#if defined(WIN32)
        extern FAT winfilesys[];
        *file_system = (GiM_FAT*)winfilesys;
#else
        extern const FAT filesys[];
        *file_system = (GiM_FAT*)filesys;
#endif
        return GiM_OK;
}



GiM_STATUS  GiM_NvramGetThemeInfo(_out_ void *theme_info)
{
    GiM_STATUS status = GiM_ERROR;

    if (OK == ENGAPIStorageGetThemeInfo(theme_info))
    {
        status = GiM_OK;
    }
    else
    {
        status = GiM_ERROR;
    }

    return status;
}

GiM_STATUS GiM_NvramPutThemeInfo(_in_ void *theme_info)
{
    GiM_STATUS       status           = GiM_ERROR;

    if(OK == ENGAPIStorageSetThemeInfo((NVRAM_THEME_INFO *)theme_info))
    {
        status = GiM_OK;
    }

    return status;
}

GiM_STATUS  GiM_NvramPutGirgitEMMInfo(_in_ NVRAM_GIRGIT_INFO *girgit_info, _in_ E_GiM_EMM_CATEGORY emm_category)
{
    STATUS status = ERROR;
    GiM_STATUS gim_status = GiM_ERROR;
    NVRAM_GIRGIT_EMM girgit_emm = {0};
    USHORT loop_index = 0;
    USHORT slot_index = EPGE_NV_NUM_GIRGIT_EMM_CFG;
    USHORT max_girgit_emm = EPGE_NV_NUM_GIRGIT_EMM_CFG;

    /* Find the index on which maching category if not then pick the free slot */
    for (loop_index = 0; loop_index < max_girgit_emm; loop_index ++)
    {
        status = STORAGE_GetGirgitEMM(&girgit_emm, loop_index);
        if (OK == status)
        {
            if (girgit_emm.category == emm_category)
            {
                /* Match found */
                slot_index = loop_index;
                break;
            }
            else if (girgit_emm.category == (UBYTE)GiM_EMM_INVALID)
            {
                /* If not able to find the slot then update in the free slot
                 * and return GiM_NV_ITEM_NOT_AVAILABLE error. It is a SUCCESS
                 * case with different ERROR */
                gim_status = GiM_NV_ITEM_NOT_AVAILABLE;

                slot_index = loop_index;
            }
        }
        else
        {
            gim_status = GiM_ERROR;
            break;
        }
    }

    /* If the slot_index is valid then only put the EMM into NVRAM */
    if (slot_index != max_girgit_emm)
    {
        girgit_emm.applied_update_version = girgit_info->applied_update_version;
        girgit_emm.pending_update_version = girgit_info->pending_update_version;
        girgit_emm.emm_version = girgit_info->emm_version;
        girgit_emm.fail_count = girgit_info->fail_count;
        girgit_emm.category = girgit_info->emm_category;
        girgit_emm.emm.girgit_action = girgit_info->update_control.girgit_action;
        girgit_emm.emm.update_mode = girgit_info->update_control.update_mode;
        girgit_emm.emm.cfg_version = girgit_info->update_control.cfg_version;
        GiM_MemCpy(&girgit_emm.emm.project_info,&girgit_info->update_control.project_info,sizeof(NVRAM_PROJECT_INFO));
        GiM_MemCpy(&girgit_emm.emm.girgit_locator,&girgit_info->update_control.girgit_locator,sizeof(NVRAM_GIRGIT_LOCATOR));

        status = STORAGE_PutGirgitEMM(&girgit_emm, slot_index);
        if (OK == status)
        {
            gim_status = GiM_OK;
        }
    }

    return gim_status;
}

GiM_STATUS  GiM_NvramGetGirgitEMMInfo(_out_ NVRAM_GIRGIT_INFO *girgit_info, _in_ E_GiM_EMM_CATEGORY emm_category)
{
    STATUS status = ERROR;
    GiM_STATUS gim_status = GiM_ERROR;
    NVRAM_GIRGIT_EMM girgit_emm = {0};
    USHORT loop_index = 0;
    USHORT max_girgit_emm = EPGE_NV_NUM_GIRGIT_EMM_CFG;

    for (loop_index = 0; loop_index < max_girgit_emm; loop_index ++)
    {
        status = STORAGE_GetGirgitEMM(&girgit_emm, loop_index);
        if (OK == status)
        {
            if (girgit_emm.category == (UBYTE)GiM_EMM_INVALID)
            {
                /* Empty slot found. So, reserve the slot and update the
                 * error status as GiM_NV_ITEM_NOT_AVAILABLE */
                girgit_info->applied_update_version = girgit_emm.applied_update_version;
                girgit_info->pending_update_version = girgit_emm.pending_update_version;
                girgit_info->emm_version = girgit_emm.emm_version;
                girgit_info->fail_count = girgit_emm.fail_count;
                girgit_info->emm_category = girgit_emm.category;
                girgit_info->update_control.girgit_action = girgit_emm.emm.girgit_action;
                girgit_info->update_control.update_mode = girgit_emm.emm.update_mode;
                girgit_info->update_control.cfg_version = girgit_emm.emm.cfg_version;
                GiM_MemCpy(&girgit_info->update_control.project_info,&girgit_emm.emm.project_info,sizeof(PROJECT_INFO));
                GiM_MemCpy(&girgit_info->update_control.girgit_locator,&girgit_emm.emm.girgit_locator,sizeof(GIRGIT_LOCATOR));
                gim_status = GiM_NV_ITEM_NOT_AVAILABLE;
            }
            else if (girgit_emm.category == emm_category)
            {
                /* Match found */
                girgit_info->applied_update_version = girgit_emm.applied_update_version;
                girgit_info->pending_update_version = girgit_emm.pending_update_version;
                girgit_info->emm_version = girgit_emm.emm_version;
                girgit_info->fail_count = girgit_emm.fail_count;
                girgit_info->emm_category = girgit_emm.category;
                girgit_info->update_control.girgit_action = girgit_emm.emm.girgit_action;
                girgit_info->update_control.update_mode = girgit_emm.emm.update_mode;
                girgit_info->update_control.cfg_version = girgit_emm.emm.cfg_version;
                GiM_MemCpy(&girgit_info->update_control.project_info,&girgit_emm.emm.project_info,sizeof(PROJECT_INFO));
                GiM_MemCpy(&girgit_info->update_control.girgit_locator,&girgit_emm.emm.girgit_locator,sizeof(GIRGIT_LOCATOR));
                gim_status = GiM_OK;
                break;
            }
        }
        else
        {
            gim_status = GiM_ERROR;
            break;
        }
    }

    return gim_status;
}

GiM_STATUS GiM_ResetEMMData(_in_ E_GiM_EMM_CATEGORY emm_category)
{
    GiM_STATUS gim_status = GiM_ERROR;
    STATUS status = ERROR;
    NVRAM_GIRGIT_EMM nvram_girgit_emm = {0};
    USHORT loop_index = 0;
    USHORT max_girgit_emm = EPGE_NV_NUM_GIRGIT_EMM_CFG;

    for (loop_index = 0; loop_index < max_girgit_emm; loop_index++)
    {
        status = STORAGE_GetGirgitEMM(&nvram_girgit_emm, loop_index);
        if ((OK == status) && (nvram_girgit_emm.category == emm_category))
        {
            /* Reset to the default value */
            memset(&nvram_girgit_emm, 0, sizeof(NVRAM_GIRGIT_EMM));
            nvram_girgit_emm.category = GiM_EMM_INVALID;

            STORAGE_PutGirgitEMM(&nvram_girgit_emm, loop_index);
            gim_status = GiM_OK;
            break;
        }
    }

    return gim_status;
}

GiM_STATUS GiM_GetSTBOperatingMode(_out_ E_GiM_STB_MODE *stb_mode)
{
    GiM_STATUS         status        = GiM_ERROR;

    if(APIGetSTBOperatingMode((OPERATING_MODES*)stb_mode) == OK)
    {
        status = GiM_OK;
    }
    return status;
}

GiM_STATUS GiM_GetOSTime(_out_ ULONG *ticks)
{
    GiM_STATUS status = GiM_OK;
    if(OK != APIGetOSTime(ticks))
    {
        *ticks = 0;
        status = GiM_ERROR;
    }
    return status;
}

void GiM_ResetSTB(void)
{
    APIResetSTB();
}

BOOLEAN  GiM_IsDUSavable(void)
{
    return CLIENT_IsDUSavable();
}

USHORT GiM_GetDUIPDownloadDelayRandamisationWindow(void)
{
    return CLIENT_GetDUIPDownloadDelayRandamisationWindow();
}

GiM_STATUS GiM_GetSkinSequence(_out_ UBYTE* skin_sequence, _out_ UBYTE* number_of_skins)
{
    GiM_STATUS status = GiM_ERROR;

    if(CLIENT_GetSkinSequence(skin_sequence,number_of_skins) == OK)
    {
        status = GiM_OK;
    }
    return status;
}

ULONG GiM_GetResolutionsToAcquire(void)
{
    return CLIENT_GetResolutionsToAcquire();
}

GiM_STATUS GiM_GetThemeCatalogGirgitLocators(_out_ GIRGIT_LOCATOR *girgit_locator, _out_ UBYTE *num_locators)
{
    STATUS status = ERROR;
    GiM_STATUS gim_status = GiM_ERROR;
    NVRAM_GIRGIT_EMM girgit_emm = {0};
    USHORT loop_index = 0;
    USHORT loc_index = 0;
    USHORT max_girgit_emm = EPGE_NV_NUM_GIRGIT_EMM_CFG;

    if(CLIENT_GetThemeCatalogGirgitLocators(girgit_locator,num_locators) == OK)
    {
       gim_status = GiM_OK;
    }

    /* Query and update the Theme locator from EMM also */
    for (loop_index = 0; loop_index < max_girgit_emm; loop_index ++)
    {
        status = STORAGE_GetGirgitEMM(&girgit_emm, loop_index);
        if ((OK == status) && (girgit_emm.category == GiM_EMM_THEME_CATALOG_SERVICE))
        {
            for (loc_index = 0; loc_index < *num_locators; loc_index ++)
            {
                if (girgit_locator[loc_index].mode == girgit_emm.emm.girgit_locator.locate_mode)
                {
                    GiM_MemCpy(&girgit_locator[loc_index],
                        &girgit_emm.emm.girgit_locator, sizeof(NVRAM_GIRGIT_LOCATOR));
                    gim_status = GiM_OK;
                    break;
                }
            }

            /* Copy the locator at end */
            if (loc_index == *num_locators)
            {
                GiM_MemCpy(&girgit_locator[*num_locators],
                    &girgit_emm.emm.girgit_locator, sizeof(NVRAM_GIRGIT_LOCATOR));
                (*num_locators)++;
                gim_status = GiM_OK;
            }
            break;
        }
    }

    return gim_status;
}

GiM_STATUS GiM_GetLanguagePackCatalogGirgitLocators(_out_ GIRGIT_LOCATOR *girgit_locator, _out_ UBYTE *num_locators)
{
    GiM_STATUS gim_status = GiM_ERROR;

    if(CLIENT_GetLanguagePackCatalogGirgitLocators(girgit_locator,num_locators) == OK)
    {
       gim_status = GiM_OK;
    }

    return gim_status;
}

static void DeleteOldGirgitFFSData(void)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE ffs_config_file[2][255] = {{"duResInfo.bin"},{"themeResInfo.bin"}};
    UBYTE file_name[255] = {0};
    UBYTE ffs_cfg_file_index = 0;
    UBYTE file_index = 0;
    ULONG offset = 0;
    ULONG file_id = 0;
    ULONG file_size = 0;
    UBYTE* file_data = NULL;
    FFS_ERROR ffs_status = FFS_ERR_FILE;

    for(ffs_cfg_file_index = 0; ffs_cfg_file_index < 2; ffs_cfg_file_index++)
    {
        if (FFS_ERR_OK == (ffs_status = APIFFS_Open(ffs_config_file[ffs_cfg_file_index],O_RDONLY,0,FALSE,&file_id,0)))
        {
            if (FFS_ERR_OK == (ffs_status = APIFFS_GetFileSize(file_id, &file_size)))
            {
                if (GiM_OK == (status = GiM_Malloc(file_size, (void**)&file_data)))
                {
                    if (FFS_ERR_OK == (ffs_status = APIFFS_Read(file_id, 0,file_data, &file_size)))
                    {
                        offset = 1;
                        for(file_index = 0; (file_index < file_data[0]) && (offset < file_size); file_index++)
                        {
                            GiM_MemCpy(file_name,&file_data[offset+1],file_data[offset]);
                            file_name[file_data[offset]]= '\0';
                            offset += file_data[offset] + 1;
                            APIFFS_Delete(file_name);
                        }
                        APIFFS_Close(file_id);
                        APIFFS_Delete(ffs_config_file[ffs_cfg_file_index]);
                    }
                    GiM_Free((void**)&file_data);
                }
            }
        }
    }
}

UBYTE *GiM_GetResidentThemeCatalogURL(void)
{
    return CLIENT_GetResidentThemeCatalogURL();
}

void GiM_HandleBaseThemeLoadFailure(void)
{
    #ifdef ENABLE_EPG_RELOAD
    UBYTE osd_message[100];
    APIStrCpy(osd_message,(const UBYTE *)"Binaries are missing!!!!");
    ENGAPIAppStateDisplayOSD(osd_message);
    #endif
}

UBYTE GiM_GetEPGAssetPlatformId(void)
{
    return CLIENT_GetEPGAssetPlatformId();
}

ULONG GiM_GetSubscriberId(void)
{
    return ENGAPIVideoguardGetSubscriberId();
}

BOOLEAN GiM_IsSITableLoaded(ULONG table_id)
{
    BOOLEAN is_loaded = FALSE;

    ENGAPIDvbSimGetSITableLoadStatus(table_id,&is_loaded);

    return is_loaded;
}

BOOLEAN GiM_GetLanguagePackUpdateFlag(void)
{
    GiM_STATUS status = GiM_ERROR;
    STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG dfd_config = {0};
    BOOLEAN flag = FALSE;

    status = STORAGE_API_GetDynamicFontDownlaodCfg(&dfd_config);
    if (status == OK)
    {
       flag = dfd_config.to_downalod;
    }

    return flag;
}

void GiM_SetLanguagePackUpdateFlag(_in_ BOOLEAN flag)
{
    GiM_STATUS status = GiM_ERROR;
    STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG  dfd_config = {0};

    status = STORAGE_API_GetDynamicFontDownlaodCfg(&dfd_config);
    if ((status == OK) && (flag != dfd_config.to_downalod))
    {
       dfd_config.to_downalod= flag;
       status = STORAGE_API_PutDynamicFontDownlaodCfg(&dfd_config);
    }
}

BOOLEAN GiM_IsTunerAvailable(ULONG duration)
{
    BOOLEAN is_tuner_available = FALSE;

    ENGAPIXtvEimIsTunerAvailable((LONG)duration,(START_GUARD_TIME_MASK |END_GUARD_TIME_MASK),&is_tuner_available);

    return is_tuner_available;
}

void GiM_EnablePVR(BOOLEAN flag)
{
#ifdef STB_PVR
		ENGAPIStreamEnableStreams(flag,E_XREC_WARN_REASON_UNKNOWN,XPVR_ENABLED_TYPE_RECORD_PLAY);
	#endif
    
}

GiM_STATUS GiM_UnCompressData(UBYTE* dest, ULONG* destLen,UBYTE* source, ULONG sourceLen) 
{
    GiM_STATUS status = GiM_ERROR;
#ifdef FEATURE_GiM_COMPRESSSION_SUPPORT	
	if(NATIVE_uncompress(dest, destLen, source, sourceLen) == Z_OK){
		status = GiM_OK;
	}
#endif	
	return status;
}
#endif

/* Gets the list of files in FFS (/mnt/flash).
 * It gets the complete list of files, including those
 * present in sub-directories.
 */
GiM_STATUS GiM_GetFFSFileList(GiM_FFS_FILES_INFO *files_info)
{
   /* "/" indicates the root FFS directory - /mnt/flash */
   UBYTE *dir_name = (UBYTE *)"/";
   GiM_STATUS status = GiM_ERROR;
   
   FFS_ACTIVE_FILES_INFO active_files_info = {0};

   if(files_info != NULL)
   {
       active_files_info.no_of_active_files = ENGAPIStorageGetNumOfFiles(dir_name);

       if(active_files_info.no_of_active_files > 0)
       {
            status = GiM_Malloc(sizeof(FFS_ACTIVE_FILE_NAMES) *active_files_info.no_of_active_files, (void**)&active_files_info.p_active_file_names);

            if(status == GiM_OK)
            {
                if(ENGAPIStorageGetFileNames(dir_name, &active_files_info) != FFS_ERR_OK)
                {
                    status = GiM_ERROR;
                }
                else
                {
                    files_info->no_of_files = active_files_info.no_of_active_files;
                    status = GiM_Malloc(sizeof(GiM_FFS_FILE_NAMES) *files_info->no_of_files, (void**)&files_info->p_file_names);
                    status |= GiM_MemCpy(files_info->p_file_names, active_files_info.p_active_file_names, sizeof(GiM_FFS_FILE_NAMES) *files_info->no_of_files);
                    GiM_Free((void **)&active_files_info.p_active_file_names);
                }               
            }
        }
    }      
    return status;
}

GiM_STATUS GiM_GetNumberOfDURetryCount(_out_ UBYTE *retrycount)
{
    GiM_STATUS gim_status = GiM_ERROR;

    if(CLIENT_GetNumberOfDURetryCount(retrycount) == OK)
    {
       gim_status = GiM_OK;
    }

    return gim_status;
}


