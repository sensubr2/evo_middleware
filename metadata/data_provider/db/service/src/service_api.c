/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service
*  File Name            : service_api.c
*  Author               : Pravallika Choudhary T & D.G.Patel
*  Originated           : 22-Aug-2013
*
*  Description          : Interfaces to the EMD Module
*                         to cater companion device as well as Epg's requests.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

#include "type.h"

#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"

/* CMCF Includes */
#include "system_common.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "service_db_cfg.h"
#include "service_db.h"

#include "blocked.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "onsim.h"
#include "favourites.h"
#include "dvbsim.h"
#include "locator.h"
#include "storage.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "service_query.h"
#include "dbutil.h"

typedef enum _DBS_TABLE_
{
    DBS_TABLE_BAT   = 0,
    DBS_TABLE_NIT   = 1,

    DBS_TABLE_LAST  = 2
} DBS_TABLE;

static bool si_table_load_status[DBS_TABLE_LAST] = {FALSE, FALSE};

/* Favorite and blocked interfaces */
SYSTEM_STATUS DBS_API_UpdateList(
                    DBC_CLIENT_HANDLE   client_handle,
                    DBS_DB_TYPE         db_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    uint32_t        event_to_notify = 0;

    DBS_DECLARE_FUNCTION("DBS_API_UpdateList");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_PARAMS(("client_handle: 0x%08X db_type: %d",
        client_handle, db_type));

    if ((DBC_CLIENT_HANDLE)NULL == client_handle)
    {
        DBS_LOG_ERROR(("client_handle is NULL"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        switch(db_type)
        {
            case DBS_DB_FAVDB:
                    return_status = DBS_FAV_UpdateDB();
                    event_to_notify = EVENT_DBS_FAV_UPDATED;
                break;

            case DBS_DB_BLKDB:
                    return_status = DBS_BLK_UpdateDB();
                    event_to_notify = EVENT_DBS_BLK_UPDATED;
                break;

            default:
                return_status = DP_API_STATUS_NOT_OK;
                break;
        }

        if (!SYSTEM_STATUS_IS_OK(return_status))
        {
            return_status = DBC_NotifyClient(
                                client_handle, event_to_notify, NULL);
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_API_CommitList(
                    DBC_CLIENT_HANDLE   client_handle,
                    void *              service_list,
                    DBS_DB_TYPE         db_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    uint32_t        event_to_notify = 0;

    DBS_DECLARE_FUNCTION("DBS_API_CommitList");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_PARAMS(("client_handle: 0x%08X db_type: %d",
        client_handle, db_type));

    if (((DBC_CLIENT_HANDLE)NULL == client_handle) || (NULL == service_list))
    {
        DBS_LOG_ERROR(("client_handle [0x%08X] or service_list [0x%08X] is NULL",
            client_handle, service_list));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        switch(db_type)
        {
            case DBS_DB_FAVDB:
                return_status = DBS_FAV_CommitList(
                                    client_handle,
                                    (NVRAM_FAVORITE_CHANNEL *)service_list);
                event_to_notify = EVENT_DBS_FAV_UPDATED;
                break;

            case DBS_DB_BLKDB:
                return_status = DBS_BLK_CommitList(
                                    client_handle,
                                    (NVRAM_BLOCKED_CHANNEL *)service_list);
                event_to_notify = EVENT_DBS_BLK_UPDATED;
                break;

            case DBS_DB_SERDB:
                    return_status = DBS_DB_UpdateDB((char *)service_list);
                    event_to_notify = EVENT_DBS_SERVICE_DB_UPDATED;
                break;

            default:
                return_status = DP_API_STATUS_NOT_OK;
                break;
        }
        /* Notify the client about the FAV/Blocked updated status */
        if (SYSTEM_STATUS_IS_OK(return_status))
        {
            (void)DBC_NotifyClient(client_handle, event_to_notify, NULL);
        }
    }
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_API_GetNITAuthorizationStatus(
                        DBS_UNAUTHORIZE_NIT_TABLE_STATUS* nit_status)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_API_GetNITAuthorizationStatus");
    DBS_LOG_FN_ENTRY();

    return_status = DBS_GetNITAuthorizationStatus(nit_status);

    return_status = DP_API_STATUS_OK;
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_API_SetSITableLoadStatus(
                    uint32_t    table_id,
                    bool        load_status)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_API_SetSITableLoadStatus");
    DBS_LOG_FN_ENTRY();

    if (BAT == table_id)
    {
        si_table_load_status[DBS_TABLE_BAT] = load_status;
        return_status = DP_API_STATUS_OK;
    }
    else if (NIT == table_id)
    {
        si_table_load_status[DBS_TABLE_NIT] = load_status;
        return_status = DP_API_STATUS_OK;
    }
    else
    {
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

void DBS_API_GetSITableLoadStatus(
                    uint32_t    table_id,
                    bool *      load_status)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_API_GetSITableLoadStatus");
    DBS_LOG_FN_ENTRY();

    if (BAT == table_id)
    {
        *load_status = si_table_load_status[DBS_TABLE_BAT];
        return_status = DP_API_STATUS_OK;
    }
    else if (NIT == table_id)
    {
        *load_status = si_table_load_status[DBS_TABLE_NIT];
        return_status = DP_API_STATUS_OK;
    }
    else
    {
        *load_status = FALSE;
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_LOG_FN_EXIT(return_status);
}

uint32_t DBS_API_GetServTypeMaskFromServType(uint32_t service_type)
{
    uint32_t service_type_mask = SERV_TYPE_MASK_UNKNOWN;

    switch (service_type)
    {
        case SRVC_TYPE_DIGITAL_TV:
             service_type_mask = SERV_TYPE_MASK_DIGITAL_TV;
             break;

        case SRVC_TYPE_DIGITAL_RADIO:
             service_type_mask = SERV_TYPE_MASK_DIGITAL_RADIO;
             break;

        case SRVC_TYPE_TELETEXT:
             service_type_mask = SERV_TYPE_MASK_TELETEXT;
             break;

        case SRVC_TYPE_NVOD_REFERENCE:
             service_type_mask = SERV_TYPE_MASK_NVOD_REF;
             break;

        case SRVC_TYPE_NVOD_TIME_SHIFT:
             service_type_mask = SERV_TYPE_MASK_NVOD_SHIFTED;
             break;

        case SRVC_TYPE_MOSAIC:
             service_type_mask = SERV_TYPE_MASK_MOSAIC;
             break;

        case SRVC_TYPE_PAL_CODED:
             service_type_mask = SERV_TYPE_MASK_PAL_CODED;
             break;

        case SRVC_TYPE_SECAM_CODED:
             service_type_mask = SERV_TYPE_MASK_SECAM_CODED;
             break;

        case SRVC_TYPE_D_D2_MAC_CODED:
             service_type_mask = SERV_TYPE_MASK_DD2_MAC;
             break;

        case SRVC_TYPE_FM_RADIO:
             service_type_mask = SERV_TYPE_MASK_FM_RADIO;
             break;

        case SRVC_TYPE_NTSC_CODED:
             service_type_mask = SERV_TYPE_MASK_NTSC_CODED;
             break;

        case SRVC_TYPE_DATA_BROADCAST:
             service_type_mask = SERV_TYPE_MASK_DATA_BROADCAST;
             break;

        case SRVC_TYPE_PURE_INTERACTIVE:
             service_type_mask = SERV_TYPE_MASK_PURE_INTERACTIVE;
             break;

        case SRVC_TYPE_RECORDABLE_INTERACTIVE:
             service_type_mask = SERV_TYPE_MASK_RECORD_INTERACTIVE;
             break;

        case SRVC_TYPE_AVC_SD_DIGITAL_TV:
             service_type_mask = SERV_TYPE_MASK_AVC_SD_DIGITAL_TV;
             break;

        case SRVC_TYPE_AVC_SD_NVOD_REFERENCE:
             service_type_mask = SERV_TYPE_MASK_AVC_SD_NVOD_REF;
             break;

        case SRVC_TYPE_AVC_SD_NVOD_TIME_SHIFT:
             service_type_mask = SERV_TYPE_MASK_AVC_SD_NVOD_SHIFT;
             break;

        case SRVC_TYPE_AVC_HD_DIGITAL_TV:
             service_type_mask = SERV_TYPE_MASK_AVC_HD_DIGITAL_TV;
             break;

        case SRVC_TYPE_AVC_HD_NVOD_REFERENCE:
             service_type_mask = SERV_TYPE_MASK_AVC_HD_NVOD_REF;
             break;

        case SRVC_TYPE_AVC_HD_NVOD_TIME_SHIFT:
             service_type_mask = SERV_TYPE_MASK_AVC_HD_NVOD_SHIFT;
             break;
        /*currently not supported*/
       /* case SRVC_TYPE_RCS_MAP:
             service_type_mask = SERV_TYPE_MASK_RCS_MAP;
             break;

        case SRVC_TYPE_RCS_FLS:
             service_type_mask = SERV_TYPE_MASK_RCS_FLS;
             break;

        case SRVC_TYPE_DVB_MHP:
             service_type_mask = SERV_TYPE_MASK_DVB_MHP;
             break;*/
        case SRVC_TYPE_MPEG2_HD_DIGITAL_TV:
             service_type_mask = SERV_TYPE_MASK_MPEG2_HD_DIGITAL_TV;
             break;

        case SRVC_TYPE_3D_HD_DIGITAL_TV:
            service_type_mask = SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_DIGITAL_TV;
            break;

        case SRVC_TYPE_3D_HD_NVOD_TIME_SHIFT:
            service_type_mask = SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_TIME_SHIFT;
            break;

        case SRVC_TYPE_3D_HD_NVOD_REFERENCE:
            service_type_mask = SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_REFERENCE;
            break;

        case SRVC_TYPE_HEVC_DIGITAL_TV:
            service_type_mask = SERV_TYPE_MASK_HEVC_DIGITAL_TV;
            break;

        case SRVC_TYPE_NDS_ALL_TYPES:
             service_type_mask = SERV_TYPE_MASK_ALL;
             break;

        case SRVC_TYPE_MULTIFEED_TYPE_1:
        case SRVC_TYPE_MULTIFEED_TYPE_2:
            service_type_mask = SERV_TYPE_MASK_MULTIFEED;
            break;
        case SRVC_TYPE_HEVC_HDR_DIGITAL_TV:
            service_type_mask = SERV_TYPE_MASK_HEVC_HDR_DIGITAL_TV;
            break;

        default:
             service_type_mask = SERV_TYPE_MASK_UNKNOWN;
             break;

    }
    return service_type_mask;
}

uint32_t DBS_API_GetServiceTypeFromMask(_in_ uint32_t service_type_mask)
{
    SERVICE_TYPE service_type = SRVC_TYPE_NDS_ALL_TYPES;

    switch (service_type_mask)
    {
    case SERV_TYPE_MASK_DIGITAL_TV:
        service_type = SRVC_TYPE_DIGITAL_TV;
        break;

    case SERV_TYPE_MASK_DIGITAL_RADIO:
        service_type =  SRVC_TYPE_DIGITAL_RADIO;
        break;

    case SERV_TYPE_MASK_TELETEXT:
        service_type = SRVC_TYPE_TELETEXT ;
        break;

    case SERV_TYPE_MASK_NVOD_REF:
        service_type =  SRVC_TYPE_NVOD_REFERENCE;
        break;

    case SERV_TYPE_MASK_NVOD_SHIFTED:
        service_type =  SRVC_TYPE_NVOD_TIME_SHIFT;
        break;

    case SERV_TYPE_MASK_MOSAIC:
        service_type =  SRVC_TYPE_MOSAIC;
        break;

    case SERV_TYPE_MASK_PAL_CODED :
        service_type = SRVC_TYPE_PAL_CODED;
        break;

    case SERV_TYPE_MASK_SECAM_CODED:
        service_type = SRVC_TYPE_SECAM_CODED;
        break;

    case SERV_TYPE_MASK_DD2_MAC:
        service_type =  SRVC_TYPE_D_D2_MAC_CODED;
        break;

    case SERV_TYPE_MASK_FM_RADIO:
        service_type =  SRVC_TYPE_FM_RADIO;
        break;

    case SERV_TYPE_MASK_NTSC_CODED:
        service_type =  SRVC_TYPE_NTSC_CODED;
        break;

    case SERV_TYPE_MASK_DATA_BROADCAST:
        service_type =  SRVC_TYPE_DATA_BROADCAST;
        break;

    case SERV_TYPE_MASK_PURE_INTERACTIVE:
        service_type =  SRVC_TYPE_PURE_INTERACTIVE;
        break;

    case SERV_TYPE_MASK_RECORD_INTERACTIVE:
        service_type =  SRVC_TYPE_RECORDABLE_INTERACTIVE;
        break;

    case SERV_TYPE_MASK_AVC_SD_DIGITAL_TV:
        service_type =  SRVC_TYPE_AVC_SD_DIGITAL_TV;
        break;

    case SERV_TYPE_MASK_AVC_SD_NVOD_REF:
        service_type =  SRVC_TYPE_AVC_SD_NVOD_REFERENCE;
        break;

    case SERV_TYPE_MASK_AVC_SD_NVOD_SHIFT:
        service_type =  SRVC_TYPE_AVC_SD_NVOD_TIME_SHIFT;
        break;

    case SERV_TYPE_MASK_AVC_HD_DIGITAL_TV:
        service_type =  SRVC_TYPE_AVC_HD_DIGITAL_TV;
        break;

    case SERV_TYPE_MASK_AVC_HD_NVOD_REF:
        service_type =  SRVC_TYPE_AVC_HD_NVOD_REFERENCE;
        break;

    case SERV_TYPE_MASK_AVC_HD_NVOD_SHIFT:
        service_type =  SRVC_TYPE_AVC_HD_NVOD_TIME_SHIFT;
        break;
    /*currently not supported*/
    /* case SERV_TYPE_MASK_RCS_MAP:
         service_type =  SRVC_TYPE_RCS_MAP;
         break;

    case SERV_TYPE_MASK_RCS_FLS:
         service_type =  SRVC_TYPE_RCS_FLS;
         break;

    case SERV_TYPE_MASK_DVB_MHP:
         service_type =  SRVC_TYPE_DVB_MHP;
         break;*/
    case SERV_TYPE_MASK_MPEG2_HD_DIGITAL_TV:
        service_type =  SRVC_TYPE_MPEG2_HD_DIGITAL_TV;
        break;

    case SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_DIGITAL_TV:
        service_type =  SRVC_TYPE_3D_HD_DIGITAL_TV;
        break;

    case SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_TIME_SHIFT:
        service_type =  SRVC_TYPE_3D_HD_NVOD_TIME_SHIFT;
        break;

    case SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_REFERENCE:
        service_type =  SRVC_TYPE_3D_HD_NVOD_REFERENCE;
        break;

    case SERV_TYPE_MASK_HEVC_DIGITAL_TV:
        service_type = SRVC_TYPE_HEVC_DIGITAL_TV;
        break;

    case SRVC_TYPE_MASK_BROADCASTER_DOWNLOAD:
        service_type = SRVC_TYPE_BROADCASTER_DOWNLOAD;
        break;

    case SRVC_TYPE_MASK_SMART_CONTENT_DELIVERY:
        service_type_mask = SRVC_TYPE_SMART_CONTENT_DELIVERY;
        break;

    case SERV_TYPE_MASK_ALL:
        service_type =  SRVC_TYPE_NDS_ALL_TYPES;
        break;

    /*case SRVC_TYPE_MULTIFEED_TYPE_1:
    case SRVC_TYPE_MULTIFEED_TYPE_2:
        service_type = SERV_TYPE_MASK_MULTIFEED;
        break;*/

    default:
        service_type = SRVC_TYPE_NDS_ALL_TYPES;
        break;
    }
    return service_type;
}

SYSTEM_STATUS DBS_API_EnableAllEITScheduleInfo(void)
{
    return DBS_BAT_EnableAllEITScheduleInfo();
}

SYSTEM_STATUS DBS_API_DisableAllEITScheduleInfo(void)
{
    return DBS_BAT_DisableAllEITScheduleInfo();
}

SYSTEM_STATUS DBS_API_DisableEITScheduleInfo(uint8_t delivery_tag)
{
    return DBS_BAT_DisableEITScheduleInfo(delivery_tag);
}

SYSTEM_STATUS DBS_API_GetEPGServiceInfoByLocator(LOCATOR *service_locator,
                    EPG_SERVICE_INFO *serv_info,
                    EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info,
                    USHORT *serv_index)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("DBS_API_GetEPGServiceInfoByLocator");
    DBS_LOG_FN_ENTRY();

    if ((NULL == service_locator) || (NULL == serv_info))
    {
        DBS_LOG_ERROR(("service_locator[0x%08X] or serv_info[0x%08X] is NULL",
            service_locator, serv_info));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = DBUTIL_GetServiceInfoByLocator(service_locator,
                        serv_info, ex_dvb_serv_info, serv_index);
        return_status = (OK == status) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK;
    }
    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_API_GetEPGServiceInfoByLCN(USHORT pseudo_ch,
                    EPG_SERVICE_INFO *serv_info,
                    EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info,
                    USHORT *serv_index)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("DBS_API_GetEPGServiceInfoByLCN");
    DBS_LOG_FN_ENTRY();

    if (NULL == serv_info)
    {
        DBS_LOG_ERROR(("serv_info is NULL"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = DBUTIL_GetServiceInfoByLCN(pseudo_ch,
                    serv_info, ex_dvb_serv_info, serv_index);
        return_status = (OK == status) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK;
    }
    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_API_GetEPGServiceInfoForAlternateService(
                    LOCATOR *service_locator, EPG_SERVICE_INFO *serv_info)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    STATUS status = ERROR;
    LOCATOR serv_locator = {0};

    DBS_DECLARE_FUNCTION("DBS_API_GetEPGServiceInfoForAlternateService");
    DBS_LOG_FN_ENTRY();

    if ((NULL == service_locator) || (NULL == serv_info))
    {
        DBS_LOG_ERROR(("service_locator[0x%08X] or serv_info[0x%08X] is NULL",
            service_locator, serv_info));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        serv_locator = *service_locator;
        status = DBUTIL_GetAlternateServiceLocator(
                    DP_ALTERNATE_SERVICE_FILTER_TYPE_LCN, &serv_locator);
        if (OK == status)
        {
            status = DBUTIL_GetServiceInfoByLocator(&serv_locator,
                            serv_info, NULL, NULL);
            return_status = (OK == status) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK;
        }
    }
    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_API_CreateFilteredList(DBS_DB_SERVICE_TYPE db_service_type,
                    EPG_SERVICE_LIST_FILTER *filter,
                    LIST_SORT_CRITERIA *sort_criteria,
                    DBS_FILTERED_LIST *filtered_list)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("DBS_API_CreateFilteredList");
    DBS_LOG_FN_ENTRY();

    if ((NULL == filter) || (NULL == sort_criteria) || (NULL == filtered_list))
    {
        DBS_LOG_ERROR(("filter[0x%08X] or sort_criteria[0x%08X] or "
            "filtered_list[0x%08X] is NULL", filter, sort_criteria, filtered_list));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = SERVICEQUERY_GetServiceIndexList(db_service_type,
                    filter, sort_criteria, filtered_list);
        return_status = (OK == status) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK;
    }
    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_API_ResetDb(DBS_DB_SERVICE_TYPE db_service_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_API_ResetDb");
    DBS_LOG_FN_ENTRY();

    if (DBS_DB_SERVICE_TYPE_INVALID == db_service_type)
    {
        DBS_LOG_ERROR(("db_service_type is INVALID"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DBS_DB_ResetDb(db_service_type);
    }
    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

void DBS_API_NotifyLangUpdateToClient(void)
{
    DBC_NotifyClient(DBSAdapter_GetClientHandle(), EVENT_DBS_EPG_LANG_UPDATED, NULL);
}

SYSTEM_STATUS DBS_API_UpdateServiceInActiveProfile(BOOLEAN is_set_service_in_active_profile_bit)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    DBS_DECLARE_FUNCTION("DBS_API_UpdateServiceInActiveProfile");
    DBS_LOG_FN_ENTRY();

    return_status = DBS_DB_UpdateServiceInActiveProfile(is_set_service_in_active_profile_bit);
    if (!SYSTEM_STATUS_IS_OK(return_status))
    {
        DBS_LOG_ERROR(("Failed in DBS_DB_UpdateServiceInActiveProfile with return_status 0x%08X",return_status));
    }

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_API_GetLogoFilePathUsingServiceRef(DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_API_GetLogoFileNameUsingServiceRef");
    DBS_LOG_FN_ENTRY();

    if (NULL == logo_file)
    {
        DBS_LOG_ERROR(("logo_file as NULL param "));
    }
    else
    {
        return_status = DBS_DB_GetServiceLogoFilePath(logo_file);
    }
    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}


#ifdef __cplusplus

}

#endif

