/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_helpers.c
 *  \brief Helpers for SDBM Module.
 *
 *  \author Franklin Suvi J
 *  \see sdbm.h
 *
 *  $$Author: Franklin Suvi J $
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "ucos.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "locator.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm_debug.h"
#include "sdbm_util.h"
#include "sdbm.h"
#include "sdbm_common.h"
#include "sdbm_config.h"
#include "sdbm_core.h"
#include "sdbm_helpers.h"

#include "apirtc.h"

#include "memcfg.h"
#include "locator.h"
#include "psclite_nvram.h"
#include "storage_api.h"
/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

#define INVALID_TIMER_ID  (0xFFFFFFFF)
#define MAX_TS_ID_IN_NIT (255)

#ifndef SAFEC_LIB_SUPPORT
#define strncpy_s(dest, dmax, src, n) strncpy(dest, src, n)
#define memcpy_s(dest, dmax, src, n) memcpy(dest, src, n)
#define memset_s(s, smax, c, n) memset(s, c, n)
#define strnlen_s(s, n) strlen(s)
#endif

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/


static STATUS GetPrimaryFrontEndType (ULONG *front_end_type);
static USHORT GetEntryPointTypeFromFrontEndType (ULONG front_end_type);
static ULONG CATypeMaskFromCAType(UBYTE ca_type);
static BOOLEAN IsAllSDTCollected(void);
static void SDTAcquisitionTimedOut(_in_ ULONG timer_id,_in_ TAG user_data);
static void SetSDTAcquisitionTimer(_in_ ULONG delay);
static void AllSDTAcquired(SDT_COLLECTION_STATUS status);
static BOOLEAN IsTSIdPartofNITTSList(USHORT transport_stream_id);
static STATUS GetBroadcasterNetworkId(USHORT *network_id);
static BOOLEAN UpdateTranspoderList(USHORT *new_ts_list, UBYTE num_of_transponder_ids);
static void PostSDTAcquisitionTimedOutEvent(SDT_COLLECTION_STATUS status);


#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
static STATUS GetLinkageDescriptorFromCache(LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info,LINKAGE_DESC_INFO *linkage_desc_info);
static void ResetSkipChannelLinkageListCache(void);
static SKIP_CHANNEL_LINKAGE_LIST_CACHE f_skip_channel_linkage_list_cache = {0};
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
extern SDBM_ServiceCAStatusCLBKFUNC g_sdbm_service_castatus_clbk;
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
static ULONG f_all_sdt_timer_id = INVALID_TIMER_ID;
/* In case SDT is not received within the initial 1-min, then for another one time its started
   with a delay of 4min to send another SDT partial event.*/
static BOOLEAN f_sdt_partial_timer_started = FALSE;

/*Since currently, there is no notification from CORE to signify all SDTs are acquired,
maintaining a list of transponders for which SDTs are aquired and comparing against number
of transponders from NIT*/
static SDT_ACQUISITION_INFO f_sdt_acquisition_info = {0};

static UBYTE f_ts_list[MAX_TS_ID_IN_NIT] = {0};

/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/

BOOLEAN SDBMHELPERS_ProcessEITInfo (UBYTE filter_eit_info, SERV_INFO *serv_info)
{
    BOOLEAN add_to_filtered_list = FALSE;

    if (filter_eit_info == EIT_INFO_SCH)
    {
        if (serv_info->eitsc_flag == TRUE) /* If EIT_SCH flag in SDT is set */
        {
            add_to_filtered_list = TRUE;
        }
    }
    else if (filter_eit_info == EIT_INFO_PF)
    {
        if ( serv_info->eitpf_flag == TRUE) /* If EIT_PF flag in SDT is set */
        {
            add_to_filtered_list = TRUE;
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMHELPERS_ProcessEITInfo: ", "add_to_filtered_list = %d", add_to_filtered_list));

    return add_to_filtered_list;
}

BOOLEAN SDBMHELPERS_ProcessRadioGrouping (SERVICE_TYPE service_type,
        BOOLEAN *is_first_radio_service)
{
    BOOLEAN add_to_ser_list = FALSE;

    if (is_first_radio_service != NULL)
    {
        if (( service_type == SRVC_TYPE_DIGITAL_RADIO) ||
            ( service_type == SRVC_TYPE_FM_RADIO))
        {
            if (*is_first_radio_service)
            {
                  *is_first_radio_service = FALSE;
                  add_to_ser_list = TRUE;
            }
        }
    }
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMHELPERS_ProcessRadioGrouping: ", "add_to_ser_list = %d", add_to_ser_list));
    return add_to_ser_list;
}

/*
 * This function TRUE if the given service index matches the given service genre.
 */
BOOLEAN SDBMHELPERS_ProcessServiceGenre (SERVICE_REF service_ref,
        DVB_SERVICE_GENRE_INFO *service_genre_info)
{
    STATUS status = ERROR;
    EPG_INFO_FROM_SDT genre_epg_info_from_sdt = {0};
    UBYTE genre_cnt = 0;
    UBYTE filter_genre_cnt = 0;
    UBYTE genre_match_cnt = 0;
    BOOLEAN service_found = FALSE;
    ULONG common_genre_value = SERV_GENRE_TYPE_COMMON;

    if (NULL != service_genre_info)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessServiceGenre: ",
            "List size %d", service_genre_info->genre_list_size));

        status = APIGetSDTEpgInformation (service_ref, &genre_epg_info_from_sdt);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessServiceGenre: ",
            "APIGetSDTEpgInformation status[%d]", status));

        /* Gets the Epg info from sdt for the given service */
        if (OK == status)
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessServiceGenre: ",
                "CORE num_of_genres [%d]", genre_epg_info_from_sdt.num_of_genres));

            for (genre_cnt = 0; (genre_cnt < genre_epg_info_from_sdt.num_of_genres)
                && (FALSE == service_found); genre_cnt++)
            {
                for (filter_genre_cnt = 0;
                    (filter_genre_cnt < service_genre_info->genre_list_size) &&
                    (FALSE == service_found); filter_genre_cnt++)
                {
                    if (genre_epg_info_from_sdt.service_genre_bytes[genre_cnt] ==
                        service_genre_info->genre_list[filter_genre_cnt])
                    {
                        if(TRUE == service_genre_info->match_all)
                        {
                            genre_match_cnt++;
                            if(genre_match_cnt == service_genre_info->genre_list_size)
                            {
                                /* Service found with the given genre combination*/
                                service_found = TRUE;
                                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                    "SDBMHELPERS_ProcessServiceGenre: ", "Service Found"));
                            }
                        }
                        else
                        {
                            /* Service found with the given genre */
                            service_found = TRUE;
                            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                "SDBMHELPERS_ProcessServiceGenre: ", "Service Found"));
                        }
                    }
                }
            }

            if (TRUE == service_genre_info->exclude)
            {
                /* Toggle 'service_found', as 'exclude' option is set. */
                service_found = !service_found;

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "SDBMHELPERS_ProcessServiceGenre: ",
                    "Exclude option is set Service Found =[%d]", service_found));
            }
        }
        else
        {
            /* Ignore the return value */
            (void) CLIENT_GetCommonServiceGenreValue(&common_genre_value);

            /*
             * Services which is not found the Genre type in SDT table,
             * by default assume for Common Genre. if EPG pass genre_flag then
             * if Core API fails then add in to the list.
             */
            for (filter_genre_cnt = 0; filter_genre_cnt < service_genre_info->genre_list_size; ++filter_genre_cnt)
            {
                if (service_genre_info->genre_list[filter_genre_cnt] == common_genre_value)
                {
                    /* Service found with the given genre */
                    service_found = TRUE;

                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessServiceGenre: ", "Service Found"));
                    break;
                }
            }
        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMHELPERS_ProcessServiceGenre:", "NULL service_genre_info"));
    }

    return service_found;
}

/*
 * This function TRUE if the given service index matches the given service genre.
 */
BOOLEAN SDBMHELPERS_ProcessServiceGenreOrder (SERVICE_REF service_ref,
        DVB_SERVICE_GENRE_INFO *service_genre_info, USHORT *order)
{
    STATUS status = ERROR;
    DESC_GENRE_INFO genre_epg_info_from_sdt = {0};
    UBYTE genre_cnt = 0;
    BOOLEAN service_found = FALSE;
    UBYTE   genre_desc_tag = 0;

    if ((NULL != service_genre_info) && (NULL != order))
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessServiceGenreOrder: ",
            "List size %d", service_genre_info->genre_list_size));

        genre_desc_tag = CLIENT_GetGenreDescriptorTag();
        if (genre_desc_tag == NDS_GENRE_PRIV_DESC_TAG)
        {
            /*SDBM-Core interface is modified for getting the Genre Info from SDT. The new API APIGetGenreInfo will be used instead
                    of APIGetSDTEpgInformation. The Genre Descriptor Tag value is provided from Engine. This Tag value is client configuration.*/
                status = APIGetGenreInfo (service_ref, &genre_epg_info_from_sdt,genre_desc_tag);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessServiceGenreOrder: ",
                "APIGetSDTEpgInformation status[%d]", status));

            /* Gets the Epg info from sdt for the given service */
            if (OK == status)
            {
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessServiceGenreOrder: ",
                    "CORE num_of_genres [%d]", genre_epg_info_from_sdt.num_of_genres));

                for (genre_cnt = 0; (genre_cnt < genre_epg_info_from_sdt.num_of_genres)
                    && (FALSE == service_found); genre_cnt++)
                {
                    if (genre_epg_info_from_sdt.service_genre_bytes[genre_cnt] == service_genre_info->genre_list[0])
                    {
                        /* Service found with the given genre */
                        service_found = TRUE;
                        *order = genre_epg_info_from_sdt.service_genre_order_bytes[genre_cnt];
                        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "SDBMHELPERS_ProcessServiceGenreOrder: ", "Service Found"));
                    }
                }
             }
         }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMHELPERS_ProcessServiceGenreOrder:", "NULL service_genre_info"));
    }

    return service_found;
}

/*
 * ServTypeMaskFromServType: input service type defined in apisvm.h,
 * and returns service type mask defined in dvbsim.h
 */
ULONG SDBMHELPERS_ServTypeMaskFromServType (SERVICE_TYPE service_type)
{
    ULONG service_type_mask = SERV_TYPE_MASK_UNKNOWN;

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

        case SRVC_TYPE_HEVC_HDR_DIGITAL_TV:
            service_type_mask = SERV_TYPE_MASK_HEVC_HDR_DIGITAL_TV;
            break;

        case SRVC_TYPE_NDS_ALL_TYPES:
             service_type_mask = SERV_TYPE_MASK_ALL;
             break;

        case SRVC_TYPE_MULTIFEED_TYPE_1:
        case SRVC_TYPE_MULTIFEED_TYPE_2:
            service_type_mask = SERV_TYPE_MASK_MULTIFEED;
            break;

        case SRVC_TYPE_PRIVATE_02:
            service_type_mask = SERV_TYPE_MASK_PRIVATE_02;
            break;

        case SRVC_TYPE_BROADCASTER_DOWNLOAD:
            service_type_mask = SRVC_TYPE_MASK_BROADCASTER_DOWNLOAD;
            break;
        /* BEGIN_IRIS_DATA */
        /* PURPOSE: Map user defined service type SCD only when feature enabled to avoid impact
                    on any existing usages of same value for different purpose */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA)
        case SRVC_TYPE_SMART_CONTENT_DELIVERY:
            service_type_mask = SRVC_TYPE_MASK_SMART_CONTENT_DELIVERY;
            break;
#endif  /* FEATURE_DAI_SCD || IRIS_DATA */
        /* END_BEGIN_IRIS_DATA */

        default:
             service_type_mask = SERV_TYPE_MASK_UNKNOWN;
             break;

    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMHELPERS_ServTypeMaskFromServType: ", "service_type_mask = 0x%x ", service_type_mask));

    return service_type_mask;
}

BOOLEAN SDBMHELPERS_ProcessStartChannelNumber (ULONG pseudo_ch, ULONG start_ch_num)
{
   BOOLEAN ch_found = FALSE;

   if (pseudo_ch >= start_ch_num)
   {
       ch_found = TRUE;
   }

   SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMHELPERS_ProcessStartChannelNumber: ", "ch_found = %d ", ch_found));

   return ch_found;
}

BOOLEAN SDBMHELPERS_ProcessEndChannelNumber (ULONG pseudo_ch, ULONG end_ch_num)
{
    BOOLEAN ch_found = FALSE;

    if (pseudo_ch <= end_ch_num)
    {
        ch_found = TRUE;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMHELPERS_ProcessEndChannelNumber: ", "ch_found = %d ", ch_found));

    return ch_found;
}

BOOLEAN SDBMHELPERS_ProcessExclusionCriteria(SERVICE_REF service_ref, ULONG pseudo_ch, SERVICE_EXCLUSION_CRIETERIA *service_exclusion_crieteria)
{
    BOOLEAN add_to_filtered_list = TRUE;
    BOOLEAN ch_found = FALSE;
#ifdef FEATURE_SKIPPED_SERVICE
    USHORT userId = 0;
    USHORT userIDMask = 0;
#endif
#if (defined FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS && defined FEATURE_CHANNEL_SUBSCRIPTION)
    LOCATOR srv_loc = {0};
    LOCATOR simulcast_srv_loc = {0};
    LINKAGE_DESC_REQUEST_INFO request_info;
    LINKAGE_DESC_INFO linkage_service;
#endif

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMHELPERS_ProcessExclusionCriteria: ", "pseudo_ch = %d ", pseudo_ch));
    if((service_exclusion_crieteria->exclusionCriteriMask & EXCLUSION_FILTER_MASK_TRANSPORTSTREAM) == EXCLUSION_FILTER_MASK_TRANSPORTSTREAM)
    {
        ch_found = IsTSIdPartofNITTSList(service_ref.transport_stream_id);
        if(FALSE == ch_found)
        {
            add_to_filtered_list = FALSE;
        }
    }

#if (defined FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS && defined FEATURE_CHANNEL_SUBSCRIPTION)
     if ((add_to_filtered_list == TRUE) &&
        ((service_exclusion_crieteria->exclusionCriteriMask & EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE) ==
        EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE))
    {
        request_info.table_type = SDT;
        request_info.linkage_type = service_exclusion_crieteria->simulcastServiceLinkageId;
        request_info.si_request_info.service = service_ref;

        if(GetLinkageDescriptorFromCache(&request_info,&linkage_service) == OK)
        {
            if (g_sdbm_service_castatus_clbk != NULL)
            {
                srv_loc.loc.srv_ref = service_ref;
                /* Get the subscription status */
                if (g_sdbm_service_castatus_clbk(&srv_loc) == SDBM_SERVICE_SUBSCRIPTION_FLAG_UNAUTHORIZED)
                {
                    simulcast_srv_loc.loc.srv_ref = linkage_service.linkage_service;
                    if (g_sdbm_service_castatus_clbk(&simulcast_srv_loc) == SDBM_SERVICE_SUBSCRIPTION_FLAG_AUTHORIZED)
                    {
                        add_to_filtered_list = FALSE;
                    }
                }
            }
        }
    }
    if((add_to_filtered_list == TRUE) &&
        ((service_exclusion_crieteria->exclusionCriteriMask & EXCLUSION_FILTER_MASK_USER_LIST_SOURCE) ==
            EXCLUSION_FILTER_MASK_USER_LIST_SOURCE))
#endif
    {
        switch(service_exclusion_crieteria->sourceMask)
        {
#ifdef FEATURE_SKIPPED_SERVICE
            case USER_ID_SOURCE_SKIPPED_SERVICE_MASK:
                userIDMask = service_exclusion_crieteria->userIDMask;
                if (0 == userIDMask)
                {
                    ch_found = SDBMSKCHDB_IsSkippedChannel (SDBMAdapter_GetHandle(), pseudo_ch,ALL_USER_ID);
                    if(TRUE == ch_found)
                    {
                        add_to_filtered_list = FALSE;
                        break;
                    }
                }
                while(0 != userIDMask && userId < (EPGE_NV_MAX_NUM_USERS + 1))
                {
                    if(userIDMask & 0x01)
                    {
                        ch_found = SDBMSKCHDB_IsSkippedChannel (SDBMAdapter_GetHandle(), pseudo_ch,userId); // 0 to user id
                        if(TRUE == ch_found)
                        {
                            add_to_filtered_list = FALSE;
                            break;
                        }
                    }
                    userId++;
                    userIDMask >>= 1;
                }
                break;
#endif /* FEATURE_SKIPPED_SERVICE */
            default:
                add_to_filtered_list = FALSE;
                break;
        }
    }

    return add_to_filtered_list;
}

SERVICE_DELIVERY_TYPE SDBMHELPERS_GetServiceDeliveryType (UBYTE delivery_tag)
{
    SERVICE_DELIVERY_TYPE srv_delivery_type = SERVICE_DELIVERY_TYPE_NONE;

    switch (delivery_tag)
    {
        case SATELLITE_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_SAT;
            break;

        case CABLE_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_CABLE;
            break;

        case TERRESTRIAL_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_TERRESTRIAL;
            break;

        case T2_TERRESTRIAL_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_TERRESTRIAL2;
            break;

        case ISDBTb_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL;
            break;

        case IP_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_IP;
            break;

        default:
            break;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetServiceDeliveryType: ", "returned : srv_delivery_type=%d", srv_delivery_type));

    return srv_delivery_type;
}

/*Method gets the primary front end type from GetPrimaryFrontEndType
and returns the corresponding entry point type.*/
USHORT SDBMHELPERS_GetEntryPointType(void)
{
    STATUS status = ERROR;
    ULONG front_end_type = INVALID_FRONTEND;
    USHORT entry_point_type = SATELLITE_DELIVERY_TAG;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_GetEntryPointType", "Entry"));

    status = GetPrimaryFrontEndType(&front_end_type);

    if (status == OK)
    {
        entry_point_type = GetEntryPointTypeFromFrontEndType (front_end_type);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "SDBM_GetEntryPointType", "Exit"));

    return entry_point_type;
}

BOOLEAN SDBMHELPERS_ProcessServiceCAType (ULONG ca_type_mask, UBYTE free_ca_mode)
{
    BOOLEAN is_added = FALSE;
    ULONG ca_mask = CA_TYPE_MASK_UNKNOWN;

    ca_mask = CATypeMaskFromCAType(free_ca_mode);
    if ((ca_type_mask & ca_mask) == ca_mask)
    {
        is_added = TRUE;
    }

    return is_added;
}

BOOLEAN SDBMHELPERS_ProcessSearchString (UBYTE* srv_title, USHORT srv_length,
        UBYTE (*string)[MAX_STRING_NAME_LEN], USHORT string_search_criteria)
{
    BOOLEAN ret                                 = FALSE;
    STATUS  status                              = ERROR;
    UBYTE   list_index                          = 0;
    USHORT  search_string_len                   = 0;

    switch(string_search_criteria)
    {
        case START_WITH :
            while(list_index < MAX_STRING_SEARCH)
            {
                status = APIStrLen((void*)string[list_index], &search_string_len);
                /* Exclude the NULL termination Char in the length*/
                search_string_len--;

                if (search_string_len > srv_length)
                {
                    break;
                }

                if (0 == memcmp((void*)srv_title, (void*)string[list_index],
                    search_string_len))
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "SDBMHELPERS_ProcessSearchString: ",
"\n processServiceName strings are identical.\n"));
                        ret = TRUE;
                        break;
                }

                list_index++;
            }
            break;

        case END_WITH:
        case CONTAINS:
        default:
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessSearchString: ", "search criteria not supported "));
            break;
    }

    return ret;
}

BOOLEAN SDBMHELPERS_IsHiddenChannel(_in_ SERVICE_CHANNEL_NUM pseudo_ch_number)
{
    BOOLEAN is_hidden = FALSE;
    USHORT  hidden_lcn = 0;

    CLIENT_GetBroadcasterHiddenLCN(&hidden_lcn);
    if (hidden_lcn != 0)
    {
        if ((pseudo_ch_number != INVALID_ONS_PSUEDO_CHANNEL_NUMBER) &&
         (pseudo_ch_number > hidden_lcn))
        {
            is_hidden = TRUE;
        }
    }

    return is_hidden;
}

BOOLEAN SDBMHELPERS_IsValidServiceRef(_in_ SERVICE_REF* serv_ref)
{
    BOOLEAN is_valid = TRUE;

    if (((serv_ref->service_id == 0) &&
         (serv_ref->transport_stream_id == 0)&&
         (serv_ref->original_network_id == 0) ) ||
        ((serv_ref->service_id == 0xffff) &&
         (serv_ref->transport_stream_id == 0xffff)&&
         (serv_ref->original_network_id == 0xffff)))
    {
        is_valid = FALSE;
    }

    return is_valid;
}

STATUS SDBMHELPERS_GetCurrentTableVersion(_in_ TABLE_TYPE tbl_type,
    _out_ UBYTE *version_number)
{
    STATUS status = ERROR;
    TABLE_PARAMS table_params = {0};
    XCONNECTION xconn = XCONNECTION_INVALID;

    status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetCurrentTableVersion: ",
        "XCONNTYPE_NULL_CONSUMER[status=%d]", status));
    if (status != OK)
    {
        status = APIGetXConnectionByType(&xconn, XCONNTYPE_LIVE_VIEWING);
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetCurrentTableVersion: ",
            "XCONNTYPE_LIVE_VIEWING[status=%d]", status));
        if (status != OK)
        {
            status = APIGetXConnectionByType(&xconn, XCONNTYPE_SCHEDULED_RECORD);
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetCurrentTableVersion: ",
                "XCONNTYPE_SCHEDULED_RECORD[status=%d]", status));
        }
    }

    if (status == OK)
    {
        switch (tbl_type)
        {
            case NIT:

                table_params.network_id = SDBMCONFIG_GetNetworkId();
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetCurrentTableVersion: "
                    " Status[%d] Persisted Network Id[%d]", status,
                    table_params.network_id));
                break;

            case BAT:
                table_params.bouquet_id = SDBMCONFIG_GetBouquetId();
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetCurrentTableVersion:",
                    " Card Bouqet Id[%d]", table_params.bouquet_id));
                break;

            default:
                status = ERROR;
                break;
        }
    }

    if (status == OK)
    {
        status = APIGetTableVersion(tbl_type, &table_params, version_number, xconn);
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetCurrentTableVersion: ",
            "Table [%d] Vesrion is [%d]", tbl_type, *version_number));
        if (status != OK)
        {
            *version_number = 0;
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetCurrentTableVersion: ",
                "APIGetTableVersion: ERROR:status = [%d]", status));
        }
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_GetCurrentTableVersion: ",
            "Unable to get Xconn - status [%d]", status));
    }
    return status;
}

STATUS SDBMHELPERS_CompareDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true)
{
    STATUS status = ERROR;
    SATELLITE_DELIVERY *sat_1, *sat_2;
    TERRESTRIAL_DELIVERY *ter_1, *ter_2;
    CABLE_DELIVERY *cab_1, *cab_2;

    if (desc_1->tag == desc_2->tag)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMHELPERS_CompareDeliveryDescriptor:", " Tag not Same"));

        status = OK;

        switch (desc_1->tag)
        {
        case SAT_DELIVERY_SYSTEM:
        case SATELLITE_DELIVERY_TAG:
            sat_1 = &(desc_1->network.satellite);
            sat_2 = &(desc_2->network.satellite);
            *is_true = ((sat_1->FEC_inner == sat_2->FEC_inner) &&
                (sat_1->frequency == sat_2->frequency) &&
                (sat_1->modulation == sat_2->modulation) &&
                (sat_1->orbital_position == sat_2->orbital_position) &&
                (sat_1->polarisation == sat_2->polarisation) &&
                (sat_1->symbol_rate == sat_2->symbol_rate) &&
                (sat_1->west_east_flag == sat_2->west_east_flag));
            break;

        case CABLE_DELIVERY_TAG:
        case SC_CABLE_DELIVERY_TAG:
            cab_1 = &(desc_1->network.cable);
            cab_2 = &(desc_2->network.cable);
            *is_true = ((cab_1->frequency == cab_2->frequency) &&
                (cab_1->symbol_rate == cab_2->symbol_rate) &&
                (cab_1->modulation == cab_2->modulation) &&
                (cab_1->FEC_inner == cab_2->FEC_inner) &&
                (cab_1->FEC_outer == cab_2->FEC_outer));
            break;

        case TERRESTRIAL_DELIVERY_TAG:
        case TERRESTRIAL_DELIVERY_SYSTEM:
            ter_1 = &(desc_1->network.terrestrial);
            ter_2 = &(desc_2->network.terrestrial);
            *is_true = ((ter_1->frequency == ter_2->frequency) &&
                (ter_1->bandwidth == ter_2->bandwidth) &&
                (ter_1->code_rate_hi == ter_2->code_rate_hi) &&
                (ter_1->code_rate_lo == ter_2->code_rate_lo) &&
                (ter_1->constellation == ter_2->constellation) &&
                (ter_1->guard_interval == ter_2->guard_interval) &&
                (ter_1->hierarchy_info == ter_2->hierarchy_info) &&
                (ter_1->other_frequency_flag == ter_2->other_frequency_flag) &&
                (ter_1->transmission_mode == ter_2->transmission_mode));
            break;

        default:
            status = ERROR;
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                " TRANSPORTSTREAM_CompareDeliveryDescriptor:", " Invalid Delivery Desc Tag"));
            break;
        }
    }
    return status;
}

STATUS SDBMHELPERS_CompareSATDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true)
{
    STATUS status = ERROR;
    SATELLITE_DELIVERY *sat_1 = NULL;
    SATELLITE_DELIVERY *sat_2 = NULL;

    *is_true = FALSE;

    if((desc_1->tag == desc_2->tag) &&
        ((desc_1->tag == SAT_DELIVERY_SYSTEM) ||
            (desc_1->tag == SATELLITE_DELIVERY_TAG)))
    {
        sat_1 = &(desc_1->network.satellite);
        sat_2 = &(desc_2->network.satellite);
        *is_true = ((sat_1->polarisation == sat_2->polarisation) &&
        (sat_1->frequency == sat_2->frequency) &&
        (sat_1->orbital_position == sat_2->orbital_position) &&
        (sat_1->symbol_rate == sat_2->symbol_rate) &&
        (sat_1->west_east_flag == sat_2->west_east_flag));
        status = OK;
    }

    return status;
}

void SDBMHELPERS_PrepareForSDTAcquisitionUpdates(void)
{
    USHORT network_id = 0;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_PrepareForSDTAcquisitionUpdates:",
                        " f_sdt_acquisition_info.sdt_acq_status[%d]", f_sdt_acquisition_info.sdt_acq_status));

    /*First ensure that SDT collection is not in progress Or complete*/
    if (f_sdt_acquisition_info.sdt_acq_status == SDT_ACQ_UNKNOWN)
    {
        network_id = SDBMCONFIG_GetNetworkId();
        memset(f_sdt_acquisition_info.sdt_collection_list, 0, (sizeof(USHORT) * (MAX_TRANSPONDERS+1)));
        /*Store network ID at 0th index*/
        f_sdt_acquisition_info.sdt_collection_list[0] = network_id;

        f_sdt_acquisition_info.sdt_collected_count = 0;
        SetSDTAcquisitionTimer(CLIENT_GetAllSDTAcquisitionTimeout()*1000);
        f_sdt_acquisition_info.sdt_acq_status = SDT_ACQ_IN_PROGRESS;
        f_sdt_acquisition_info.total_ts_count = 0;
    }
}

void SDBMHELPERS_ProcessSDTCollectionStatus(_in_ void *payload)
{
    PL_NEW_SDT_SUB_TABLE *pl = (PL_NEW_SDT_SUB_TABLE *)payload;
    ULONG index =0;
    BOOLEAN ts_id_part_of_nit = FALSE;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessSDTCollectionStatus:",
                        " pl->tsid = %d , pl->onid = %d sdt_acq_status = %d", pl->transport_stream_id, pl->original_network_id, f_sdt_acquisition_info.sdt_acq_status));

    /*If SDT notification arrives before NIT, do the groundwork*/
    if(f_sdt_acquisition_info.sdt_acq_status == SDT_ACQ_UNKNOWN)
        SDBMHELPERS_PrepareForSDTAcquisitionUpdates();

    ts_id_part_of_nit = IsTSIdPartofNITTSList(pl->transport_stream_id);

    if ( (ts_id_part_of_nit == TRUE) &&
        ((f_sdt_acquisition_info.sdt_acq_status == SDT_ACQ_IN_PROGRESS) ||
        (f_sdt_acquisition_info.sdt_acq_status == SDT_ACQ_PARTIAL)))
    {
        /*First check if it is a matching network */
        if ((pl->original_network_id == f_sdt_acquisition_info.sdt_collection_list[0]))
        {
            for (index =1; (index <= MAX_TRANSPONDERS); index++)
            {
                //if found empty slot, its a unique SDT notification,update it
                if(f_sdt_acquisition_info.sdt_collection_list[index] == 0)
                {
                    f_sdt_acquisition_info.sdt_collection_list[index] = pl->transport_stream_id;
                    f_sdt_acquisition_info.sdt_collected_count ++;
                    break;
                }
                //if found matching entry, break
                if(f_sdt_acquisition_info.sdt_collection_list[index] == pl->transport_stream_id)
                    break;
            }
            if(TRUE == IsAllSDTCollected())
            {
                if (f_all_sdt_timer_id != INVALID_TIMER_ID)
                {
                    APIClearTimerCallback(f_all_sdt_timer_id);
                    /* Assigning timer id to invalid as timer cleared */
                    f_all_sdt_timer_id = INVALID_TIMER_ID;
                }
                f_sdt_acquisition_info.sdt_acq_status = SDT_ACQ_COMPLETE;
                //if all SDTs collected, notify Stat Engine feeder, cancel timer
                AllSDTAcquired(SDT_COLLECTION_STATUS_FULL);
            }

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_ProcessSDTCollectionStatus:",
                                " all_SDT_collected[%s]", (f_sdt_acquisition_info.sdt_acq_status == SDT_ACQ_COMPLETE)?"TRUE":"FALSE"));
        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMHELPERS_ProcessSDTCollectionStatus:",
            "Skip sdt count update as either SDT part of current NIT is: %s or sdt_acq_status is: %d ",
            (ts_id_part_of_nit ? "TRUE" : "FALSE"), f_sdt_acquisition_info.sdt_acq_status));
    }

}

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
void SDBMHELPERS_ResetSkipChannelLinkageListCache(void)
{
	ResetSkipChannelLinkageListCache();
}
#endif

/*Function to Populate transponders list from NIT */
BOOLEAN SDBMHELPERS_PopulateTransponderList(void)
{
    STATUS status = ERROR;
    USHORT network_id = 0;
    USHORT ts_list[MAX_TS_ID_IN_NIT] = {0};
    BOOLEAN is_list_updated = FALSE;
    UBYTE num_of_transponder_ids = MAX_TS_ID_IN_NIT;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMHELPERS_PopulateTransponderList", "Entry"));
    /* Read transport stream list from NIT linkage descriptor into ts_list */
    status = GetBroadcasterNetworkId(&network_id);
    if (OK == status)
    {
        if (OK == APIGetTranspondersList(network_id, &num_of_transponder_ids, ts_list))
        { /* if  any change in TP IDs update f_ts_list */
            is_list_updated = UpdateTranspoderList(ts_list, num_of_transponder_ids);
        }
    }

    return is_list_updated;
}

/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/

/** Method gets the primary front end type. It gets the available front end
 *  types from the core and then checks the current front end type and if the
 *  current front end type is not IP_FRONTEND then it returns the same, in case
 *  the front end type is IP_FRONTEND then it checks for the next front end type
 *  if there is any and returns the same. If there is only one front end type
 *  and that is IP_FRONTEND then it returns the same.
*/
static STATUS GetPrimaryFrontEndType (ULONG *front_end_type)
{
    STATUS status = ERROR;
    UBYTE count =0;
    UBYTE num_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "GetPrimaryFrontEndType", "Entry"));

    status = APIGetFrontEndTypes ((FRONTEND_TYPE *)front_end_types, &num_front_end);

    if (status == OK)
    {
        for (count = 0; count < num_front_end; count++)
        {
            *front_end_type = front_end_types[count];

            if (front_end_types[count] != IP_FRONTEND)
            {
                break;
            }
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "GetPrimaryFrontEndType:", "returned: front_end_type[%d] status[%d]",
        *front_end_type, status));
    SDBM_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "GetPrimaryFrontEndType", "Exit"));

    return status;
}

/*Method returns the entry_point_type based on imput param front_end_type.*/
static USHORT GetEntryPointTypeFromFrontEndType (ULONG front_end_type)
{
    USHORT entry_point_type = SATELLITE_DELIVERY_TAG;

    switch (front_end_type)
    {
        case SATELLITE_FRONTEND:
            entry_point_type = SATELLITE_DELIVERY_TAG;
            break;

        case CABLE_FRONTEND:
            entry_point_type = CABLE_DELIVERY_TAG;
            break;

        case TERRESTRIAL_FRONTEND:
            entry_point_type = CLIENT_EntryPointType();
            break;

        case IP_FRONTEND:
            entry_point_type = IP_DELIVERY_TAG;
            break;

        default:
            break;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "GetEntryPointTypeFromFrontEndType:", "entry_point_type[%d]",
        entry_point_type));

    return entry_point_type;
}

static ULONG CATypeMaskFromCAType(_in_ UBYTE ca_type)
{
    ULONG ca_type_mask = CA_TYPE_MASK_UNKNOWN;

    switch(ca_type)
    {
    case CA_TYPE_FTA:
        ca_type_mask = CA_TYPE_MASK_FTA;
        break;

    case CA_TYPE_SCRAMBLED:
        ca_type_mask = CA_TYPE_MASK_SCRAMBLED;
        break;

    default:
        ca_type_mask = CA_TYPE_MASK_ALL;
        break;
    }
    return ca_type_mask;
}

static BOOLEAN IsAllSDTCollected(void)
{
    STATUS status = ERROR;
    USHORT network_id = 0;
    ULONG num_of_del_in_long = 0;
    BOOLEAN is_all_sdt_collected = FALSE;

    if(f_sdt_acquisition_info.total_ts_count == 0)
    {
        network_id = SDBMCONFIG_GetNetworkId();
        status = APIGetNumberOfDeliveryDescriptors(network_id, SATELLITE_DELIVERY_TAG,
            &num_of_del_in_long);
        if(status == OK)
        {
             f_sdt_acquisition_info.total_ts_count = num_of_del_in_long -  CLIENT_GetNumInvalidTranspondersInNIT();
        }
    }

    if ((f_sdt_acquisition_info.sdt_collected_count == f_sdt_acquisition_info.total_ts_count)
        || (f_sdt_acquisition_info.sdt_collected_count == MAX_TRANSPONDERS))
        is_all_sdt_collected = TRUE;
    else
        is_all_sdt_collected = FALSE;
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "IsAllSDTCollected:", "returns[%s]", (is_all_sdt_collected == TRUE)?"TRUE":"FALSE"));

    return is_all_sdt_collected;
}

static void SetSDTAcquisitionTimer(_in_ ULONG delay)
{
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SetSDTAcquisitionTimer:", "TIMEUTIL_SetTimer with delay %lu", delay));
    APISetTimerCallback(delay,NULL,SDTAcquisitionTimedOut,&f_all_sdt_timer_id);
}

/* Processing the Event - EVENT_SDBM_SDT_TIMEOUT */
void SDBMHELPERS_ProcessSDTAcquisitionTimedOutEvent(ULONG event, void *payload)
{
    if (f_sdt_acquisition_info.sdt_acq_status == SDT_ACQ_PARTIAL)
    {
        /* Restart timer for another time */
        if (f_sdt_partial_timer_started == FALSE)
        {
            f_sdt_partial_timer_started = TRUE;
            SetSDTAcquisitionTimer(CLIENT_GetAllSDTAcquisitionTimeout()*4000);
        }
    }
}

/* Processing the SDT Timeout event to SDBM Event Queue */
static void PostSDTAcquisitionTimedOutEvent(SDT_COLLECTION_STATUS status)
{
    PL_ALL_SDT_COLLECTION_STATUS sdt_all_table;

    sdt_all_table.status = status;

    SDBMCORE_SendSelfEvent(EVENT_SDBM_SDT_TIMEOUT, &sdt_all_table, sizeof(PL_ALL_SDT_COLLECTION_STATUS));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"PostSDTAcquisitionTimedOutEvent", "status[%d]",status));

}

static void SDTAcquisitionTimedOut(_in_ ULONG timer_id,_in_ TAG user_data)
{
    if((f_all_sdt_timer_id != INVALID_TIMER_ID) && (f_all_sdt_timer_id == timer_id))
    {
        APIClearTimerCallback(f_all_sdt_timer_id);
        f_all_sdt_timer_id = INVALID_TIMER_ID;

        if (f_sdt_acquisition_info.sdt_acq_status != SDT_ACQ_COMPLETE)
        {
            f_sdt_acquisition_info.sdt_acq_status = SDT_ACQ_PARTIAL;
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
            PostSDTAcquisitionTimedOutEvent(f_sdt_acquisition_info.sdt_acq_status);
#endif
            AllSDTAcquired(SDT_COLLECTION_STATUS_PARTIAL);
        }
    }
}

static void AllSDTAcquired(SDT_COLLECTION_STATUS status)
{
    PL_ALL_SDT_COLLECTION_STATUS sdt_all_table;

    sdt_all_table.status = status;

    SDBMCORE_SendSelfEvent(EV_ALL_SDT_COLLECTION_STATUS, &sdt_all_table, sizeof(PL_ALL_SDT_COLLECTION_STATUS));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"AllSDTAcquired", "status[%d]",status));

}

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
static void ResetSkipChannelLinkageListCache(void)
{
    memset(&f_skip_channel_linkage_list_cache.linkage_info, 0, sizeof(SKIP_CHANNEL_LINKAGE_INFO)* EPGE_DVBSIM_MAX_NUM_SERVICES);
    f_skip_channel_linkage_list_cache.num_linkages = 0;
}

static STATUS GetLinkageDescriptorFromCache(LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info,LINKAGE_DESC_INFO *linkage_desc_info)
{
    STATUS status = ERROR;
    static USHORT linkage_index = 0; /* start the search from the previous index... loop till end and reset to ZERO */
    USHORT num_linkage_desc_info = 1;
    USHORT linkage_loop_count = 0;
    BOOLEAN is_serv_found = FALSE;

    if((f_sdt_acquisition_info.sdt_acq_status == SDT_ACQ_PARTIAL) ||
        (f_sdt_acquisition_info.sdt_acq_status == SDT_ACQ_COMPLETE))
    {
        for (linkage_loop_count = 0; linkage_loop_count < f_skip_channel_linkage_list_cache.num_linkages; linkage_loop_count++)
        {
            if (SDBMUTIL_CompareDVBServiceRef(&(f_skip_channel_linkage_list_cache.linkage_info[linkage_index].request_info.si_request_info.service),
                &(linkage_desc_req_info->si_request_info.service)))
            {
                    is_serv_found = TRUE;
                    if(f_skip_channel_linkage_list_cache.linkage_info[linkage_index].is_linkage_available == TRUE)
                    {
                        *linkage_desc_info = f_skip_channel_linkage_list_cache.linkage_info[linkage_index].linkage_service;
                        status = OK;
                    }
            }
            linkage_index++;
            if(linkage_index >= f_skip_channel_linkage_list_cache.num_linkages)
            {
                linkage_index = 0;
            }
            if(is_serv_found == TRUE)
            {
                break;
            }
        }
        if((is_serv_found == FALSE) && (f_skip_channel_linkage_list_cache.num_linkages < EPGE_DVBSIM_MAX_NUM_SERVICES))
        {
            linkage_index = f_skip_channel_linkage_list_cache.num_linkages;
            f_skip_channel_linkage_list_cache.linkage_info[linkage_index].request_info = *linkage_desc_req_info;
            status = APIGetLinkageDescriptorEx(linkage_desc_req_info,0,&num_linkage_desc_info,
                                &f_skip_channel_linkage_list_cache.linkage_info[linkage_index].linkage_service);
            if(status == OK)
            {
                f_skip_channel_linkage_list_cache.linkage_info[linkage_index].is_linkage_available = TRUE;
               *linkage_desc_info = f_skip_channel_linkage_list_cache.linkage_info[linkage_index].linkage_service;
            }
            else
            {
                f_skip_channel_linkage_list_cache.linkage_info[linkage_index].is_linkage_available = FALSE;
            }
            f_skip_channel_linkage_list_cache.num_linkages++;
        }
    }

    return status;
}
#endif

static BOOLEAN IsTSIdPartofNITTSList(USHORT transport_stream_id)
{
    BOOLEAN available = FALSE;

    if (transport_stream_id < MAX_TS_ID_IN_NIT)
    {
        if (f_ts_list[transport_stream_id] > 0)
        {
            available = TRUE;
        }
    }

    return available;
}

static STATUS GetBroadcasterNetworkId(USHORT *network_id)
{
    STATUS status = NOT_OK;
    NVRAM_GENERAL_SETTINGS  nvram_data = {0};

    status =  STORAGE_API_GetGeneralSettings(&nvram_data);
    if (status == OK)
    {
        *network_id = nvram_data.broadcaster_network_id;
    }
    else
    {
        *network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
        status = OK;
    }

    return status;
}

static BOOLEAN UpdateTranspoderList(USHORT *new_ts_list, UBYTE num_of_transponder_ids)
{
    USHORT max_list_len = MAX_TS_ID_IN_NIT;
    int32_t memdiff = 0;
    BOOLEAN is_list_updated = FALSE;
    UBYTE temp_ts_list[MAX_TS_ID_IN_NIT] = {0};
    USHORT tp_cnt = 0;

    for (tp_cnt = 0; tp_cnt < num_of_transponder_ids; tp_cnt++)
    {
        if (new_ts_list[tp_cnt] < MAX_TS_ID_IN_NIT)
        {
            temp_ts_list[new_ts_list[tp_cnt]] = 1;
        }
    }

#ifdef SAFEC_LIB_SUPPORT
    memcmp_s((const void *) f_ts_list, (rsize_t) sizeof(f_ts_list),
     (const void *) temp_ts_list, (rsize_t) sizeof(temp_ts_list), &memdiff);
#else
    memdiff = memcmp((const void *) f_ts_list, (const void *) temp_ts_list, sizeof(temp_ts_list));
#endif /* SAFEC_LIB_SUPPORT */

    if (memdiff != 0) /* different number of TP ID's OR different TP ID's*/
    {
        memcpy_s((void *)f_ts_list, sizeof(f_ts_list), (void *)temp_ts_list, sizeof(temp_ts_list));
        is_list_updated = TRUE;
    }
    return is_list_updated;
}

