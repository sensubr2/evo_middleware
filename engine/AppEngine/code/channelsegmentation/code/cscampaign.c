/*********************************************************************************
*           Copyright (c) 2024       : NDS - News Digital Systems                *
*                                                                                *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                 *
**********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.          *
* without whose prior written permission its contents must not be published,     *
* adapted or reproduced in any form or disclosed or issued to any third party.   *
******************************************************************************   *
*                                                                                *
*  Project Name             :  AppEngine                                         *
*  Task/Module Name         :  Campaign Parser for channel segmentation          *
*  File Name                :  cscampaign.c                                      *
*  Author                   :  Basavantakumar                                    *
*  Originated               :                                                    *
*                                                                                *
*  Description              : Campaign interface for channel segmentation module *
*                                                                                *
**********************************************************************************
*                                                                                *
*  Last Modification  (Ref. PVCS for Modification History)                       *
*  -------------------------------------------------------                       * 
*                                                                                *
**********************************************************************************/
/* General Includes */

#include <time.h>
#include "type.h"
#include "device.h"

#include<stdio.h> 
#include <string.h> 

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "apisvm.h"
#include "appevent.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apigui.h"
#include "locator.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_eve.h"
#include "api_ffs.h"
#include "appevent.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
#include "locator.h"
#include "service_common.h"


/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#include "client_cfg.h"

/* Appengine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "system.h"
#include "cablescan.h"
#include "stream.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "cscampaign.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "caservicemapping.h"
#include "csutil.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CHANNELSEGMENTATION_DBG(params)
#else
    #define EPGE_DBG(params) //printf params; printf("\n")
#endif

/********************** defines ***************************/
#define CAMPAIGN_SCHEMA_VERSION_1           (0x01)
#define CAMPAIGN_SCHEMA_VERSION_2           (0x02)
#define CAMPAIGN_RECORD_TYPE                (0xFB)
#define MAX_ENHANCED_SEGMENTED_SERVICES     (64)
#define APPLICABLE_CAMPAIGN(header_data) \
    ((CAMPAIGN_RECORD_TYPE == (header_data).record_type) && \
     ((CAMPAIGN_SCHEMA_VERSION_1 == (header_data).schema) || (CAMPAIGN_SCHEMA_VERSION_2 == (header_data).schema)))
#define PROMO_TXT_MAX_BLOCK_SUPPORTED (10)
#define PTEXT_PYLD_HEADER_SIZE (ONE_BYTE + FOUR_BYTES)
#define LANG_CODE_BYTES (3)
#define STRING_LENGTH_BYTES (2)
/********************* structures *****************************/

typedef struct _SEGMENTATION_CAMPAIGN_DATA
{
    CAMPAIGN_HEADER header;
    USHORT num_campaigns;
    SERVICE_CAMPAIGN_SCRIPTS *service_campaign_data;
}SEGMENTATION_CAMPAIGN_DATA;

typedef struct _SEGMENTED_SERVICE_NODE {
    USHORT enhanced_seg_srv;
    struct SEGMENTED_SERVICE_NODE *left;
    struct SEGMENTED_SERVICE_NODE *right;
} SEGMENTED_SERVICE_NODE;

/*structure to hold consolidated enhanced segmeneted services from SERVICE_CAMPAIGN_SCRIPTS*/
typedef struct _ENHANCED_SEGMENTED_SERVICES
{
    USHORT num_enhanced_seg_srvs;
    USHORT enhanced_seg_srvs[MAX_ENHANCED_SEGMENTED_SERVICES];
}ENHANCED_SEGMENTED_SERVICES;

typedef struct _PROMOTEXT_USER_DATA
{
    UBYTE *promo_blob_cache_ptr;
    ULONG promo_blob_cache_size;
    UBYTE num_matched_promo_blocks; /* Includes promo block with wilcard or global scope profile_ids*/
    UBYTE promo_block_is_ready;
}PROMOTEXT_USER_DATA;

typedef struct _PROMOTEXT
{
    PROMOTEXT_USER_DATA user_data;
    CAMPAIGN_PROMO_BLOCK promo_block[PROMO_TXT_MAX_BLOCK_SUPPORTED];
}PROMOTEXT;

/****************Global variables *****************************************/
/* Global Cache of parsed campaign data */
SEGMENTATION_CAMPAIGN_DATA f_campaign_data;

/* Cache of Enhanced segemented services (total services, Service ID array) */
ENHANCED_SEGMENTED_SERVICES f_enhanced_seg_srvs_list;
static PROMOTEXT f_promotext;
static ULONG f_campaign_binary_data_size = 0;

/********************* static function prototyes *****************************/
static void ParseCampaignHeader(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset, _out_ CAMPAIGN_HEADER *header);
static STATUS ParseCampaignData(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
                _out_ SERVICE_CAMPAIGN_SCRIPTS *service_campaign_data,
                _in_out_ ENHANCED_SEGMENTED_SERVICES *enhanced_seg_srvs_list);
static STATUS DeserializeEnhancedSegSrvs(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ SERVICE_CAMPAIGN_SCRIPTS *service_campaign_data,
            _in_out_ ENHANCED_SEGMENTED_SERVICES *enhanced_seg_srvs_list);
static STATUS DeserializeServiceCampaigns(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ SERVICE_CAMPAIGN_SCRIPTS *service_campaign_data);
static STATUS DeserializeServiceCampaignData(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
                _out_ SERVICE_CAMPAIGNS *serv_campaigns);
static void FreeServiceCampaignData(_in_ SERVICE_CAMPAIGN_SCRIPTS *data, _in_ USHORT num_campaigns);
#if 0
static SEGMENTED_SERVICE_NODE* InsertSegmenteServicedNode(_in_ SEGMENTED_SERVICE_NODE* node, _in_ USHORT value);
static void InorderTraversal(_in_ SEGMENTED_SERVICE_NODE* node, _out_ USHORT* array, _in_ USHORT* index);
static void FreeSegmenteServiceNodeTree(_in_ SEGMENTED_SERVICE_NODE *node);
#endif
static void Swap(USHORT* a, USHORT* b);
static SHORT Partition(USHORT arr[], SHORT low, SHORT high);
static void QuickSort(USHORT arr[], SHORT low, SHORT high);
static BOOLEAN IsCampaignActive(void);
static STATUS ParseAndPopulateMatchingPromoBlockData(void);
static STATUS DeserialisePromoTextData(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ CAMPAIGN_PROMO_BLOCK *promo_block);
static STATUS CheckForPromoTextBlockAndCache(_in_ const UBYTE *binary_data_ptr, _in_out_ ULONG *current_offset);
static STATUS CompareLanguageCodeAndFindMatchingPromoText(_in_ UBYTE promo_block_index,
    _in_ const ISO639 *box_language, _out_ LOCALIZED_TEXTS *matched_text);
static BOOLEAN IsMatchingProfile(_in_ const STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info,
    _in_ const CAMPAIGN_PROMO_BLOCK *promo_block);

/********************************** Interfaces ******************************************/
STATUS CSCAMPAIGN_GenerateSegmentedServiceList(_in_ STORAGE_TYPE storage_type)
{
    UBYTE *campaign_binary_data = NULL;
    USHORT campaigns_cnt = 0;
    STATUS status = NOT_OK;
    ULONG offset = 0;
    ULONG current_utc_time = 0;
    CAMPAIGN_HEADER header_data = {0};
    SERVICE_CAMPAIGN_SCRIPTS *service_campaign_data  = NULL;
    SEGMENTATION_CAMPAIGN_DATA campaign_data = {0};
    ENHANCED_SEGMENTED_SERVICES enhanced_seg_srvs_list = {0};
    ULONG  ffs_data_size = 0;
    PROMOTEXT *ptext =&f_promotext;

    memset_s(&campaign_data, sizeof(campaign_data), 0x00, sizeof(campaign_data));
    memset_s(&enhanced_seg_srvs_list, sizeof(enhanced_seg_srvs_list), 0x00, sizeof(enhanced_seg_srvs_list));

    EPGE_ENTRY_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList"));
    
    /*TODO?? To avoid overflow crash, 
        ULONG binary_data_size = sizeof(campaign_binary_data), pass this size to all functions
        and check offset < ffs_data_size */
    do
    {
        PRINT_START_TIMESTAMP(__func__);
        if (STORAGE_TYPE_RAM == storage_type)
        {
            status = CSUTIL_GetCampaignFileDataFromRAM(&campaign_binary_data, &ffs_data_size);
        }
        else
        {
            status = CSUTIL_GetCampaignFileData(&campaign_binary_data, &ffs_data_size);
        }
        EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: storage_type = %d, ffs_data_size = %d", storage_type, ffs_data_size));
        if ((OK != status) || (campaign_binary_data == NULL) || (ffs_data_size == 0))
        {
            break;
        }
        f_campaign_binary_data_size = ffs_data_size;

        if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, offset, (ONE_BYTE + TWO_BYTES + FOUR_BYTES + FOUR_BYTES + ONE_BYTE)))
        {
            EPGE_ERROR_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: insufficient bytes for campaign header at offset=%lu, size=%lu, required=%u",
                offset, f_campaign_binary_data_size, (ONE_BYTE + TWO_BYTES + FOUR_BYTES + FOUR_BYTES + ONE_BYTE)));
            status = NOT_OK;
            EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: invalid header size"));
            break;
        }

        ParseCampaignHeader(campaign_binary_data, &offset, &header_data);
        EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: record_type = 0x%x, schema = %d, version = %d, expiration_date = 0x%x offset = %d",
            header_data.record_type, header_data.schema, header_data.version, header_data.expiration_date, offset));
        if (!APPLICABLE_CAMPAIGN(header_data))
        {
            status = NOT_OK;
            EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: invalid campaign"));
            break;
        }

        /*If already parsed data is available then compare version field*/
        if(campaign_data.num_campaigns && (campaign_data.header.version == header_data.version))
        {
            status = NOT_OK;
            EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: Same version, not parsing "));
            break;
        }

        campaign_data.header.record_type = header_data.record_type;
        campaign_data.header.version = header_data.version;
        campaign_data.header.expiration_date = header_data.expiration_date;
        campaign_data.header.schema = header_data.schema;
        if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, offset, TWO_BYTES))
        {
            EPGE_ERROR_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: insufficient bytes for campaign count at offset=%lu, size=%lu, required=%u",
                offset, f_campaign_binary_data_size, TWO_BYTES));
            status = NOT_OK;
            EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: insufficient data for campaign count"));
            break;
        }
        APPBASE_GetShortFromByteArray((UBYTE *)&campaign_binary_data[offset], &campaign_data.num_campaigns);
        offset+=TWO_BYTES;
        EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: num_campaigns = %d",campaign_data.num_campaigns));
        campaign_data.service_campaign_data = NULL;
        if (campaign_data.num_campaigns == 0)
        {
            EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: empty campaign list; validate EOF before commit"));
            status = NOT_OK;
            break;
        }

        if (campaign_data.num_campaigns > 0)
        {
            status = APPBASE_Malloc((campaign_data.num_campaigns * sizeof(SERVICE_CAMPAIGN_SCRIPTS)),
                            ((void **) &campaign_data.service_campaign_data));
            if (OK != status)
            {
                EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList APPBASE_Malloc failed"));
                campaign_data.num_campaigns = 0; /*reset to zero*/
            }
            else
            {
                service_campaign_data = campaign_data.service_campaign_data; // for easy access
                for (campaigns_cnt = 0; campaigns_cnt < campaign_data.num_campaigns && (OK == status); campaigns_cnt++)
                {
                    status = ParseCampaignData(campaign_binary_data, &offset, &service_campaign_data[campaigns_cnt], &enhanced_seg_srvs_list);
                    if (OK != status)
                    {
                        /* Free completed campaigns and partial allocations in the failing entry. */
                        FreeServiceCampaignData(service_campaign_data, campaigns_cnt + 1);
                        campaign_data.service_campaign_data = NULL; /*reset pointer after free*/
                        campaign_data.num_campaigns = 0; /*reset to zero*/
                        break;
                    }
                }
            }
        }
        /*As part of ParseCampaignData f_enhanced_seg_srvs_list is generated,
        Now sort the enhanced_seg_srvs. Binary search work with sorted data only 
        ignore sorting when 0 or 1 item present */
        if ((OK == status) && (enhanced_seg_srvs_list.num_enhanced_seg_srvs > 1))
        {
            QuickSort(enhanced_seg_srvs_list.enhanced_seg_srvs, 0, enhanced_seg_srvs_list.num_enhanced_seg_srvs - 1);
        }

        if ((OK == status) && (campaign_data.header.schema == CAMPAIGN_SCHEMA_VERSION_1) &&
            (offset == f_campaign_binary_data_size))
        {
             if (NULL != ptext->user_data.promo_blob_cache_ptr)
             {
                 APPBASE_Free((void **)&ptext->user_data.promo_blob_cache_ptr);
             }
             memset_s(ptext, sizeof(*ptext), 0, sizeof(*ptext));
        }
        else if ((OK == status) && (campaign_data.header.schema == CAMPAIGN_SCHEMA_VERSION_2))
        {
            status = CheckForPromoTextBlockAndCache(campaign_binary_data, &offset);
            if (OK == status)
            {
                if (NULL != ptext->user_data.promo_blob_cache_ptr)
                {
                    status = ParseAndPopulateMatchingPromoBlockData();
                    if (OK != status)
                    {
                        EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: optional promotext parsing failed"));
                        status = OK;
                    }
                }
            }
            else
            {
                EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: invalid optional promotext block; retaining campaign data"));
                if (NULL != ptext->user_data.promo_blob_cache_ptr)
                {
                    APPBASE_Free((void **)&ptext->user_data.promo_blob_cache_ptr);
                }
                memset_s(ptext, sizeof(*ptext), 0, sizeof(*ptext));
                offset = f_campaign_binary_data_size;
                status = OK;
            }
        }

        if (OK == status)
        {
            if (offset != f_campaign_binary_data_size)
            {
                EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: unexpected trailing campaign data: offset = %lu, file_size = %lu, campaign_count = %u",
                    offset, f_campaign_binary_data_size, campaign_data.num_campaigns));
                status = NOT_OK;
                if (NULL != campaign_data.service_campaign_data)
                {
                    FreeServiceCampaignData(campaign_data.service_campaign_data, campaign_data.num_campaigns);
                    campaign_data.service_campaign_data = NULL;
                }
                campaign_data.num_campaigns = 0;
            }
            else
            {
                EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList: campaign file parsed successfully: offset = %lu, file_size = %lu, campaign_count = %u",
                    offset, f_campaign_binary_data_size, campaign_data.num_campaigns));
            }
        }

        if (OK == status)
        {
            if (NULL != f_campaign_data.service_campaign_data)
            {
                FreeServiceCampaignData(f_campaign_data.service_campaign_data, f_campaign_data.num_campaigns);
            }
            memcpy_s(&f_campaign_data, sizeof(f_campaign_data), &campaign_data, sizeof(campaign_data));
            memcpy_s(&f_enhanced_seg_srvs_list, sizeof(f_enhanced_seg_srvs_list), &enhanced_seg_srvs_list,
                sizeof(enhanced_seg_srvs_list));
        }
    }while (FALSE);

    if (NULL != campaign_binary_data)
    {
        /* Free the campaign binary data loaded to RAM */
        APPBASE_Free((void**)&campaign_binary_data);
    }
    PRINT_END_TIMESTAMP(__func__);

    EPGE_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList status = %d",status));
    EPGE_EXIT_DBG(("CSCAMPAIGN_GenerateSegmentedServiceList"));
    return status;
}

BOOLEAN CSCAMPAIGN_IsEnhancedSegmentedservice(_in_ USHORT service_id)
{
    BOOLEAN segmented_service = FALSE;
    SHORT mid = 0;
    SHORT left = 0;
    SHORT right = 0;
    USHORT *list = f_enhanced_seg_srvs_list.enhanced_seg_srvs;

    EPGE_ENTRY_DBG(("CSCAMPAIGN_IsEnhancedSegmentedservice"));

    PRINT_START_TIMESTAMP(__func__);

    if (f_enhanced_seg_srvs_list.num_enhanced_seg_srvs > 0)
    {
        right = f_enhanced_seg_srvs_list.num_enhanced_seg_srvs - 1;
        /* binary search used */
        while (left <= right) {
            mid = left + (right - left) / 2;
            if (list[mid] == service_id) {
                segmented_service = TRUE;
                break;
            } else if (list[mid] < service_id) {
                left = mid + 1;
            } else {
                right = mid - 1;
            }
        }
    }
    PRINT_END_TIMESTAMP(__func__);

    EPGE_DBG(("CSCAMPAIGN_IsEnhancedSegmentedservice segmented_service = %d",segmented_service));
    EPGE_EXIT_DBG(("CSCAMPAIGN_IsEnhancedSegmentedservice"));
    return segmented_service;
}

BOOLEAN CSCAMPAIGN_GetSwitchedServiceCampaign(_in_ USHORT original_service_id,
    _in_ CS_PROFILE_ID_LIST *profile_id_list, _out_ SERVICE_CAMPAIGNS *switched_campaign)
{
    UBYTE seg_srvs_cnt = 0;
    UBYTE num_enhanced_seg_srvs = 0;
    USHORT *enhanced_seg_srvs = NULL;
    UBYTE profiles_cnt = 0;
    UBYTE user_profiles_cnt = 0;
    UBYTE num_profiles = 0;
    UBYTE *profile_ids = NULL;
    STATUS status = OK;
    USHORT campaign_cnt = 0;
    USHORT serv_campaigns_cnt = 0;
    USHORT num_serv_campaigns = 0;
    BOOLEAN segmented_srv_found = FALSE;
    BOOLEAN switched_srv_found = FALSE;
    ULONG current_utc_time = 0;
    SERVICE_CAMPAIGNS *serv_campaigns = NULL;

    EPGE_ENTRY_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign"));
    
    if ((NULL != profile_id_list) &&  (NULL != switched_campaign) &&
        (NULL != f_campaign_data.service_campaign_data) &&
        (TRUE == IsCampaignActive()))
    {
        PRINT_START_TIMESTAMP(__func__);

        EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: original_service_id = %d",original_service_id));
        /*Loop through all campaigns, find matching substitutionIndex(Enhanced segmented service ID)*/
        for (campaign_cnt = 0; (campaign_cnt < f_campaign_data.num_campaigns); campaign_cnt++)
        {
            num_enhanced_seg_srvs = f_campaign_data.service_campaign_data[campaign_cnt].num_enhanced_seg_srvs;
            enhanced_seg_srvs = f_campaign_data.service_campaign_data[campaign_cnt].enhanced_seg_srvs;
            if ((num_enhanced_seg_srvs > 0) && (NULL == enhanced_seg_srvs))
            {
                continue;
            }
            for (seg_srvs_cnt = 0; seg_srvs_cnt < num_enhanced_seg_srvs; seg_srvs_cnt++)
            {
                if (original_service_id == enhanced_seg_srvs[seg_srvs_cnt])
                {
                    segmented_srv_found = TRUE;
                    break;
                }
            }
            if (segmented_srv_found == TRUE)
            {
                break;
            }
        }
        EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: segmented_srv_found = %d, at campaign index = %d",
            segmented_srv_found, campaign_cnt));
        /*On finding enhanced segmented service, Loop through all serv_campaigns of that campaign 
         and find switched service ID*/
        if (TRUE == segmented_srv_found)
        {
            num_serv_campaigns = f_campaign_data.service_campaign_data[campaign_cnt].num_serv_campaigns;
            serv_campaigns = f_campaign_data.service_campaign_data[campaign_cnt].serv_campaigns;
            if ((num_serv_campaigns > 0) && (NULL == serv_campaigns))
            {
                EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: invalid serv_campaigns data"));
                PRINT_END_TIMESTAMP(__func__);
                EPGE_EXIT_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign"));
                return FALSE;
            }
            EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: num_serv_campaigns = %d",num_serv_campaigns));
            status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_utc_time);
            EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: current_utc_time = %d",current_utc_time));
            if (OK == status)
            {
                for (serv_campaigns_cnt = 0; (serv_campaigns_cnt < num_serv_campaigns) && (FALSE == switched_srv_found); serv_campaigns_cnt++)
                {
                    EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: finding matching profile in service campaign %d",
                        serv_campaigns_cnt));
                    /*Validate start time and end time of the service campaign */
                    if (current_utc_time >= serv_campaigns[serv_campaigns_cnt].start_time &&
                        current_utc_time < serv_campaigns[serv_campaigns_cnt].end_time)
                    {
                        profile_ids = serv_campaigns[serv_campaigns_cnt].applicable_profile_id.profile_ids;
                        num_profiles = serv_campaigns[serv_campaigns_cnt].applicable_profile_id.num_profiles; 
                        if ((num_profiles > 0) && (NULL == profile_ids))
                        {
                            EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: profile list is NULL"));
                            continue;
                        }
                        EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign:this campaign have %d profile[s]",num_profiles));
                        /* Check user profile id matches with that of service campaign profile id */
                        for (user_profiles_cnt = 0; (user_profiles_cnt < profile_id_list->num_profiles) && (FALSE == switched_srv_found);
                                user_profiles_cnt++)
                        {
                            EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: user profile_id = %d at user_profiles_cnt = %d",
                                profile_id_list->profile_ids[user_profiles_cnt], user_profiles_cnt));
                            /*profile_ids is list of Id's. loop through them*/
                            for (profiles_cnt = 0; profiles_cnt < num_profiles; profiles_cnt++)
                            {
                                if (profile_ids[profiles_cnt] == profile_id_list->profile_ids[user_profiles_cnt])
                                {
                                    EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: matched profile_id = %d",profile_ids[profiles_cnt]));
                                    switched_campaign->service_id = serv_campaigns[serv_campaigns_cnt].service_id;
                                    switched_campaign->start_time = serv_campaigns[serv_campaigns_cnt].start_time;
                                    switched_campaign->end_time = serv_campaigns[serv_campaigns_cnt].end_time;
                                    memcpy_s(&switched_campaign->audio_lang, sizeof(ISO639),
                                        &serv_campaigns[serv_campaigns_cnt].audio_lang, sizeof(ISO639));
                                    switched_srv_found = TRUE;
                                    break;
                                }
                            }
                            if (FALSE == switched_srv_found)
                            {
                                EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: this user profile id not found, check next "));
                            }
                        }
                        if (FALSE == switched_srv_found)
                        {
                            EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: not found, go to next service campaign"));
                        }
                    }
                    else
                    {
                        EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: current " 
                            "time is doesn't falls within  slot time for serv_campaigns_cnt = %d "
                            "service campaign start time = %d, end time = %d. Go to next service campaign",serv_campaigns_cnt,
                            serv_campaigns[serv_campaigns_cnt].start_time, serv_campaigns[serv_campaigns_cnt].end_time));
                    }
                }
            }
        }
    }
    PRINT_END_TIMESTAMP(__func__);

    EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: switched_srv_found = %s",switched_srv_found == TRUE ? "TRUE":"FALSE"));
    EPGE_EXIT_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign"));
    return switched_srv_found;
}

STATUS CSCAMPAIGN_GetCampaignFileInfo(_out_ USHORT *version,
    _out_ UBYTE *file_name)
{
    STATUS status = OK;
    UBYTE campaign_file[] = CAMPAIGN_BINARY_FILE;
    UBYTE *binary_data = NULL;
    ULONG ffs_data_size = 0;

    EPGE_ENTRY_DBG(("CSCAMPAIGN_GetCampaignFileInfo"));
    if ((NULL != version) && (NULL != file_name))
    {
        *version = 0xFFFF;
        if (f_campaign_data.num_campaigns > 0) // parsed data available
        {
            *version = f_campaign_data.header.version;
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, campaign_file);
            EPGE_DBG(("CSCAMPAIGN_GetCampaignFileInfo: version = %d",status,*version));
        }
        else if (OK == CSUTIL_GetCampaignFileData(&binary_data, &ffs_data_size))
        {
            // parsed data not available. If campaign available in FFS return file name. No version data 
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, campaign_file);
            APPBASE_Free((void**)&binary_data);
        }
        else
        {
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, "NA");
        }
    }
    else
    {
        status = NOT_OK;
    }
    EPGE_DBG(("CSCAMPAIGN_GetCampaignFileInfo: status = %d",status));
    EPGE_EXIT_DBG(("CSCAMPAIGN_GetCampaignFileInfo"));
    return status;
}

STATUS CSCAMPAIGN_GetSchemaVersion(_out_ UBYTE *schema_version)
{
    if (NULL == schema_version)
    {
        EPGE_ERROR_DBG(("CSCAMPAIGN_GetSchemaVersion: output pointer is NULL"));
        return NOT_OK;
    }

    *schema_version = f_campaign_data.header.schema;
    return OK;
}


STATUS CSCAMPAIGN_GetPromoTextInfo(_in_ const ISO639 *box_language,
    _out_ CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info)
{
    STATUS status = NOT_OK;
    ULONG current_utc_time = 0;
    UBYTE promo_block_index = 0;
    LOCALIZED_TEXTS matched_text;
    PROMOTEXT *ptxt = &f_promotext;

    EPGE_DBG(("CSCAMPAIGN_GetPromoTextInfo: entry, cached payload_size = %lu, blocks = %u, promo_data_present = %u",
        f_promotext.user_data.promo_blob_cache_size,
        (unsigned int)ptxt->user_data.num_matched_promo_blocks,
        (unsigned int)(0 != ptxt->user_data.num_matched_promo_blocks)));

    do{

        if ((NULL == campaign_promotext_info) || (NULL == box_language))
        {
            EPGE_ERROR_DBG(("CSCAMPAIGN_GetPromoTextInfo: output argument is NULL"));
            break;
        }
        memset_s(&matched_text, sizeof(matched_text), 0, sizeof(matched_text));
        campaign_promotext_info->text = NULL;
        campaign_promotext_info->length = 0;

        if ((ptxt->user_data.promo_block_is_ready == FALSE) || (0 == ptxt->user_data.num_matched_promo_blocks))
        {
            EPGE_DBG(("CSCAMPAIGN_GetPromoTextInfo: promo_block_is_ready = FALSE/num_matched_promo_blocks is zero"));
            break;
        }

        status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_utc_time);
        if (OK != status)
        {
            EPGE_DBG(("CSCAMPAIGN_GetPromoTextInfo: ENGAPIAppBaseGetCurrentUTCTimeAsLong failed"));
            break;
        }
        EPGE_DBG(("CSCAMPAIGN_GetPromoTextInfo: current_utc_time = %lu, box language = %c%c%c",
            current_utc_time, box_language->lang[0], box_language->lang[1], box_language->lang[2]));

        for (promo_block_index = 0; promo_block_index < ptxt->user_data.num_matched_promo_blocks; promo_block_index++)
        {
            if ((current_utc_time >= ptxt->promo_block[promo_block_index].start_time) &&
                (current_utc_time < ptxt->promo_block[promo_block_index].end_time))
            {
                status = CompareLanguageCodeAndFindMatchingPromoText(promo_block_index,
                                box_language, &matched_text);
                if (OK == status)
                {
                    campaign_promotext_info->text = matched_text.ltext_str;
                    campaign_promotext_info->lang_code = matched_text.lang_code;
                    campaign_promotext_info->length = matched_text.ltext_len;
                    campaign_promotext_info->showDueDate = ptxt->promo_block[promo_block_index].show_due_date;
                    campaign_promotext_info->showBalance = ptxt->promo_block[promo_block_index].show_balance;
                    break;
                }
            }
        }
    }while(FALSE);

    if ((NULL != campaign_promotext_info) &&
        (NULL == campaign_promotext_info->text) && (0 == campaign_promotext_info->length))
    {
        status = NOT_OK;
        EPGE_DBG(("CSCAMPAIGN_GetPromoTextInfo: no matching promo text found"));
    }

    return status;
}

void CSCAMPAIGN_ParsePromoBlockAndPopulateData(void)
{
    if (f_promotext.user_data.promo_blob_cache_ptr != NULL)
    {
        ParseAndPopulateMatchingPromoBlockData();
    }
    else
    {
        EPGE_DBG(("CSCAMPAIGN_ParsePromoBlockAndPopulateData:Promotext block not present in campaign binary data"));
    }
}

/************************ static functions **********************************/

static void ParseCampaignHeader(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
                _out_ CAMPAIGN_HEADER *header)
{
    CAMPAIGN_HEADER_FIELD field = CAMPAIGN_HEADER_FIELD_RECORD_TYPE;

    if ((NULL == campaign_binary_data) || (NULL == offset) || (NULL == header))
    {
        EPGE_ERROR_DBG(("ParseCampaignHeader: invalid input"));
        return;
    }

    EPGE_DBG(("ParseCampaignHeader *offset = %d",*offset));
    for (; field <= CAMPAIGN_HEADER_FIELD_SCHEMA; field++)
    {
        switch(field)
        {
            case CAMPAIGN_HEADER_FIELD_RECORD_TYPE:
                {
                    header->record_type = campaign_binary_data[*offset];
                    (*offset)++;
                    EPGE_DBG(("ParseCampaignHeader CAMPAIGN_HEADER_FIELD_RECORD_TYPE *offset = %d",*offset));
                }
                break;

            case CAMPAIGN_HEADER_FIELD_VERSION:
                {
                    APPBASE_GetShortFromByteArray((UBYTE *)&campaign_binary_data[*offset], &header->version);
                    *offset += TWO_BYTES;
                    EPGE_DBG(("ParseCampaignHeader CAMPAIGN_HEADER_FIELD_VERSION *offset = %d",*offset));
                }
                break;

            case CAMPAIGN_HEADER_FIELD_CREATION_DATE:
                /*Skip this field */
                *offset += FOUR_BYTES;
                EPGE_DBG(("ParseCampaignHeader CAMPAIGN_HEADER_FIELD_CREATION_DATE *offset = %d",*offset));
                break;

            case CAMPAIGN_HEADER_FIELD_EXPIRATION_DATE:
                {
                    APPBASE_GetLongFromByteArray((UBYTE *)&campaign_binary_data[*offset], &header->expiration_date);
                    *offset += FOUR_BYTES;
                    EPGE_DBG(("ParseCampaignHeader CAMPAIGN_HEADER_FIELD_EXPIRATION_DATE *offset = %d",*offset));
                }
                break;

            case CAMPAIGN_HEADER_FIELD_SCHEMA:
                {
                    header->schema = campaign_binary_data[*offset];
                    (*offset)++;
                    EPGE_DBG(("ParseCampaignHeader CAMPAIGN_HEADER_FIELD_SCHEMA *offset = %d",*offset));
                }
                break;
        }
    }
    EPGE_DBG(("ParseCampaignHeader exit *offset = %d",*offset));
}

static STATUS ParseCampaignData(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ SERVICE_CAMPAIGN_SCRIPTS *service_campaign_data,
            _in_out_ ENHANCED_SEGMENTED_SERVICES *enhanced_seg_srvs_list)
{
    STATUS status = NOT_OK;

    EPGE_DBG(("\nParseCampaignData: *offset = %d",*offset));
    status  = DeserializeEnhancedSegSrvs(campaign_binary_data, offset, service_campaign_data, enhanced_seg_srvs_list);
    if (OK == status)
    {
        status = DeserializeServiceCampaigns(campaign_binary_data, offset, service_campaign_data);
        if (OK != status)
        {
            APPBASE_Free((void **) &service_campaign_data->enhanced_seg_srvs);
        }
    }

    EPGE_DBG(("ParseCampaignData: *offset = %d, status = %d",*offset, status));
    return status;
}

static STATUS DeserializeEnhancedSegSrvs(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ SERVICE_CAMPAIGN_SCRIPTS *service_campaign_data,
            _in_out_ ENHANCED_SEGMENTED_SERVICES *enhanced_seg_srvs_list)
{
    UBYTE seg_srvs_cnt = 0;
    STATUS status = NOT_OK;
    ULONG local_offset = *offset;

    if ((NULL == campaign_binary_data) || (NULL == offset) || (NULL == service_campaign_data))
    {
		EPGE_ERROR_DBG(("DeserializeEnhancedSegSrvs: invalid input"));
        return NOT_OK;
    }
    if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, ONE_BYTE))
    {
        EPGE_ERROR_DBG(("DeserializeEnhancedSegSrvs: insufficient bytes for enhanced service count at offset=%lu, size=%lu, required=%u",
            local_offset, f_campaign_binary_data_size, ONE_BYTE));
        return NOT_OK;
    }

    EPGE_DBG(("DeserializeEnhancedSegSrvs: *offset = %d",*offset));
    service_campaign_data->num_enhanced_seg_srvs = campaign_binary_data[local_offset];
    local_offset += ONE_BYTE;
    EPGE_DBG(("DeserializeEnhancedSegSrvs: num_enhanced_seg_srvs = %d",service_campaign_data->num_enhanced_seg_srvs));

    if (service_campaign_data->num_enhanced_seg_srvs > 0)
    {
        status = APPBASE_Malloc((service_campaign_data->num_enhanced_seg_srvs * sizeof(USHORT)),
                                    ((void **) &service_campaign_data->enhanced_seg_srvs));
        if (OK == status)
        {
            for (seg_srvs_cnt = 0; seg_srvs_cnt < service_campaign_data->num_enhanced_seg_srvs; seg_srvs_cnt++)
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, TWO_BYTES))
                {
                    EPGE_ERROR_DBG(("DeserializeEnhancedSegSrvs: insufficient bytes for enhanced segment service id at offset=%lu, size=%lu, required=%u",
                        local_offset, f_campaign_binary_data_size, TWO_BYTES));
                    APPBASE_Free((void **) &service_campaign_data->enhanced_seg_srvs);
                    status = NOT_OK;
                    break;
                }
                APPBASE_GetShortFromByteArray((UBYTE *)(campaign_binary_data + local_offset), 
                    &service_campaign_data->enhanced_seg_srvs[seg_srvs_cnt]);
                EPGE_DBG(("DeserializeEnhancedSegSrvs: enhanced_seg_srvs = 0x%x",service_campaign_data->enhanced_seg_srvs[seg_srvs_cnt]));
                local_offset += TWO_BYTES;

                /*copy enahanced segment service id into global list, 
                 use num_enhanced_seg_srvs as index to copy service number*/
                 if (enhanced_seg_srvs_list->num_enhanced_seg_srvs >= MAX_ENHANCED_SEGMENTED_SERVICES)
                {
                    EPGE_ERROR_DBG(("DeserializeEnhancedSegSrvs: MAX_ENHANCED_SEGMENTED_SERVICES limit reached"));
                    APPBASE_Free((void **) &service_campaign_data->enhanced_seg_srvs);
                    status = NOT_OK;
                    break;
                }
                enhanced_seg_srvs_list->enhanced_seg_srvs[enhanced_seg_srvs_list->num_enhanced_seg_srvs] = 
                    service_campaign_data->enhanced_seg_srvs[seg_srvs_cnt];
                EPGE_DBG(("DeserializeEnhancedSegSrvs: global enhanced_seg_srvs = 0x%x",enhanced_seg_srvs_list->enhanced_seg_srvs[enhanced_seg_srvs_list->num_enhanced_seg_srvs]));
                enhanced_seg_srvs_list->num_enhanced_seg_srvs += 1;
            }
            if (OK != status)
            {
                APPBASE_Free((void **)&service_campaign_data->enhanced_seg_srvs);
            }
        }
    }

    *offset = local_offset; /*return back the offset to caller*/
    EPGE_DBG(("DeserializeEnhancedSegSrvs *offset = %d, status = %d",*offset,status));
    return status;
}

static STATUS DeserializeServiceCampaigns(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ SERVICE_CAMPAIGN_SCRIPTS *service_campaign_data)
{
    USHORT serv_campaigns_cnt = 0;
    USHORT cnt = 0;
    STATUS status = OK;
    ULONG local_offset = *offset;
    if ((NULL == campaign_binary_data) || (NULL == offset) || (NULL == service_campaign_data))
    {
		EPGE_ERROR_DBG(("DeserializeServiceCampaigns: invalid input"));
        return NOT_OK;
    }
    if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, TWO_BYTES))
    {
        EPGE_ERROR_DBG(("DeserializeServiceCampaigns: insufficient bytes for service campaign count at offset=%lu, size=%lu, required=%u",
            local_offset, f_campaign_binary_data_size, TWO_BYTES));
        return NOT_OK;
    }

    EPGE_DBG(("DeserializeServiceCampaigns *offset = %d",*offset));
    APPBASE_GetShortFromByteArray((UBYTE *)&campaign_binary_data[local_offset], &service_campaign_data->num_serv_campaigns);
    local_offset += TWO_BYTES;
    EPGE_DBG(("DeserializeServiceCampaigns: num_serv_campaigns = %d",service_campaign_data->num_serv_campaigns));

    if (service_campaign_data->num_serv_campaigns > 0)
    {
        status = APPBASE_Malloc((service_campaign_data->num_serv_campaigns * sizeof(SERVICE_CAMPAIGNS)),
                                ((void **) &service_campaign_data->serv_campaigns));
        if (OK == status)
        {
            for (serv_campaigns_cnt = 0; (serv_campaigns_cnt < service_campaign_data->num_serv_campaigns) && (OK == status); 
                    serv_campaigns_cnt++)
            {
                status = DeserializeServiceCampaignData(campaign_binary_data, &local_offset, &service_campaign_data->serv_campaigns[serv_campaigns_cnt]);
                if (OK != status)
                {
                    /*Free memeory allocated for profile_ids in previous loops*/
                    for (cnt = 0; cnt <= serv_campaigns_cnt; cnt++)
                    {
                        APPBASE_Free((void **)&service_campaign_data->serv_campaigns[cnt].applicable_profile_id.profile_ids);
                    }
                    APPBASE_Free((void **)&service_campaign_data->serv_campaigns);
                    break;
                }
            }
        }
    }

    *offset = local_offset; /*return back the offset to caller*/
    EPGE_DBG(("DeserializeServiceCampaigns *offset = %d, status = %d",*offset,status));
    return status;
}

static STATUS DeserializeServiceCampaignData(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ SERVICE_CAMPAIGNS *serv_campaigns)
{
    UBYTE field_cnt = 0;
    UBYTE num_profiles = 0;
    UBYTE profiles_cnt = 0;
    STATUS status = OK;
    ULONG local_offset = *offset;
    UBYTE num_fields = 0; /* Number of fields in service campaign */
    CAMPAIGN_DATA_FIELDS field_type = CAMPAIGN_DATA_FIELDS_SERVICE_ID;
    if ((NULL == campaign_binary_data) || (NULL == offset) || (NULL == serv_campaigns))
    {
	    EPGE_ERROR_DBG(("DeserializeServiceCampaignData: Invalid input params"));
        return NOT_OK;
    }

    if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, ONE_BYTE))
    {
        EPGE_ERROR_DBG(("DeserializeServiceCampaignData: insufficient bytes for field count at offset=%lu, size=%lu, required=%u",
            local_offset, f_campaign_binary_data_size, ONE_BYTE));
        return NOT_OK;
    }

    EPGE_DBG(("DeserializeServiceCampaignData *offset = %d",*offset));
    num_fields=  campaign_binary_data[local_offset++];
    EPGE_DBG(("DeserializeServiceCampaignData num_fields = %d",num_fields));
    for (;(field_cnt < num_fields) && (OK == status); field_cnt++)
    {
        if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, ONE_BYTE))
        {
            EPGE_ERROR_DBG(("DeserializeServiceCampaignData: insufficient bytes for field tag at offset=%lu, size=%lu, required=%u",
                local_offset, f_campaign_binary_data_size, ONE_BYTE));
            status = NOT_OK;
            break;
        }
        field_type = (CAMPAIGN_DATA_FIELDS)campaign_binary_data[local_offset];
        if (field_type > CAMPAIGN_DATA_FIELDS_AUDIO)
        {
            EPGE_DBG(("DeserializeServiceCampaignData: invalid field_type [%d] received at [%lu]", (int)field_type, local_offset));
        }
        local_offset++;

        switch (field_type)
        {
            case CAMPAIGN_DATA_FIELDS_SERVICE_ID:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, TWO_BYTES))
                {
                    EPGE_ERROR_DBG(("DeserializeServiceCampaignData: insufficient bytes for service id at offset=%lu, size=%lu, required=%u",
                        local_offset, f_campaign_binary_data_size, TWO_BYTES));
                    status = NOT_OK;
                    break;
                }
                APPBASE_GetShortFromByteArray((UBYTE *)(campaign_binary_data + local_offset), &serv_campaigns->service_id);
                EPGE_DBG(("DeserializeServiceCampaignData service_id = 0x%x",serv_campaigns->service_id));
                local_offset += TWO_BYTES;
            }
            break;

            case CAMPAIGN_DATA_FIELDS_START_TIME:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, FOUR_BYTES))
                {
                    EPGE_ERROR_DBG(("DeserializeServiceCampaignData: insufficient bytes for start time at offset=%lu, size=%lu, required=%u",
                        local_offset, f_campaign_binary_data_size, FOUR_BYTES));
                    status = NOT_OK;
                    break;
                }
                APPBASE_GetLongFromByteArray((UBYTE *)(campaign_binary_data + local_offset), &serv_campaigns->start_time);
                EPGE_DBG(("DeserializeServiceCampaignData start_time = 0x%x",serv_campaigns->start_time));
                local_offset += FOUR_BYTES;
            }
            break;

            case CAMPAIGN_DATA_FIELDS_END_TIME:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, FOUR_BYTES))
                {
                    EPGE_ERROR_DBG(("DeserializeServiceCampaignData: insufficient bytes for end time at offset=%lu, size=%lu, required=%u",
                        local_offset, f_campaign_binary_data_size, FOUR_BYTES));
                    status = NOT_OK;
                    break;
                }
                APPBASE_GetLongFromByteArray((UBYTE *)(campaign_binary_data + local_offset), & serv_campaigns->end_time);
                EPGE_DBG(("DeserializeServiceCampaignData end_time = 0x%x",serv_campaigns->end_time));
                local_offset += FOUR_BYTES;
            }
            break;

            case CAMPAIGN_DATA_FIELDS_PROFILE_ID:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("DeserializeServiceCampaignData: insufficient bytes for profile count at offset=%lu, size=%lu, required=%u",
                        local_offset, f_campaign_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                num_profiles = campaign_binary_data[local_offset];
                EPGE_DBG(("DeserializeServiceCampaignData num_profiles = %d",num_profiles));
                local_offset += ONE_BYTE;
                serv_campaigns->applicable_profile_id.num_profiles = num_profiles;
                
                if (num_profiles > 0)
                {
                    status = APPBASE_Malloc(num_profiles * sizeof(UBYTE), 
                        (void **)&serv_campaigns->applicable_profile_id.profile_ids);
                    if (OK == status)
                    {
                        for (profiles_cnt = 0; profiles_cnt < num_profiles; profiles_cnt++)
                        {
                            if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, ONE_BYTE))
                            {
                                EPGE_ERROR_DBG(("DeserializeServiceCampaignData: insufficient bytes for profile id at offset=%lu, size=%lu, required=%u",
                                    local_offset, f_campaign_binary_data_size, ONE_BYTE));
                                status = NOT_OK;
                                break;
                            }
                            APPBASE_MemCpy((void *)&serv_campaigns->applicable_profile_id.profile_ids[profiles_cnt], 
                                campaign_binary_data + local_offset, sizeof(UBYTE));
                            EPGE_DBG(("DeserializeServiceCampaignData profile_ids = 0x%x",
                                serv_campaigns->applicable_profile_id.profile_ids[profiles_cnt]));
                            local_offset += ONE_BYTE;
                        }
                        if (OK != status)
                        {
                            APPBASE_Free((void **)&serv_campaigns->applicable_profile_id.profile_ids);
                        }
                    }
                    else
                    {
                        EPGE_DBG(("DeserializeServiceCampaignData ****APPBASE_Malloc**** Failed"));
                    }
                }
            }
            break;

            case CAMPAIGN_DATA_FIELDS_AUDIO:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_campaign_binary_data_size, local_offset, sizeof(ISO639)))
                {
                    EPGE_ERROR_DBG(("DeserializeServiceCampaignData: insufficient bytes for audio language at offset=%lu, size=%lu, required=%u",
                        local_offset, f_campaign_binary_data_size, (unsigned int)sizeof(ISO639)));
                    status = NOT_OK;
                    break;
                }
                status = APPBASE_MemCpy(&serv_campaigns->audio_lang, campaign_binary_data + local_offset, sizeof(ISO639));
                EPGE_DBG(("DeserializeServiceCampaignData audio_lang = %c%c%c",serv_campaigns->audio_lang.lang[0],
                    serv_campaigns->audio_lang.lang[1],serv_campaigns->audio_lang.lang[2]));
                local_offset += sizeof(ISO639);
            }
            break;

            default:
            {
                EPGE_DBG(("DeserializeServiceCampaignData: unsupported field"));
                status = NOT_OK;
            }
            break;
        }
    }

    *offset = local_offset;
    EPGE_DBG(("DeserializeServiceCampaignData *offset = %d, status = %d",*offset,status));
    return status;
}

void FreeServiceCampaignData(_in_ SERVICE_CAMPAIGN_SCRIPTS *data, _in_ USHORT num_campaigns)
{
    USHORT campaign_cnt = 0;
    USHORT serv_campaigns_cnt = 0;

    for (campaign_cnt = 0; campaign_cnt < num_campaigns; campaign_cnt++)
    {
        APPBASE_Free((void **)&data[campaign_cnt].enhanced_seg_srvs);
        if (data[campaign_cnt].serv_campaigns != NULL)
        {
            for (serv_campaigns_cnt = 0; serv_campaigns_cnt < data[campaign_cnt].num_serv_campaigns; serv_campaigns_cnt++)
            {
                APPBASE_Free((void **)&data[campaign_cnt].serv_campaigns[serv_campaigns_cnt].applicable_profile_id.profile_ids);
            }
            APPBASE_Free((void **)&data[campaign_cnt].serv_campaigns);
        }
    }
    APPBASE_Free((void **)&data);
}

static BOOLEAN IsCampaignActive(void)
{
    BOOLEAN active = FALSE;
    STATUS status = NOT_OK;
    ULONG current_utc_time = 0;

    status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_utc_time);

    if ((OK == status) && (current_utc_time < f_campaign_data.header.expiration_date))
    {
        active = TRUE;
    }

    return active;
}

static STATUS CheckForPromoTextBlockAndCache(_in_ const UBYTE *binary_data_ptr, _in_out_ ULONG *current_offset)
{
    STATUS status = NOT_OK;
    ULONG ptext_pyld_size = 0;
    ULONG payload_offset = 0;
    UBYTE *new_cache_ptr = NULL;
    PROMOTEXT *ptext = &f_promotext;
    PROMOTEXT_USER_DATA *user_data = &ptext->user_data;
    do{
        if ((NULL == binary_data_ptr) || (NULL == current_offset))
        {
            EPGE_ERROR_DBG(("CheckForPromoTextBlockAndCache: Invalid Input"));
            break;
        }
        user_data->promo_block_is_ready = FALSE;
        user_data->num_matched_promo_blocks = 0;
        if (*current_offset == f_campaign_binary_data_size)
        {
            if (NULL != user_data->promo_blob_cache_ptr)
            {
                APPBASE_Free((void **)&user_data->promo_blob_cache_ptr);
            }
            user_data->promo_blob_cache_size = 0;
            status = OK;
            break;
        }
        if ((*current_offset > f_campaign_binary_data_size) ||
            (PTEXT_PYLD_HEADER_SIZE > f_campaign_binary_data_size - *current_offset) ||
            (CAMPAIGN_DATA_FIELDS_PROMOTEXT != binary_data_ptr[*current_offset]))
        {
            EPGE_ERROR_DBG(("CheckForPromoTextBlockAndCache: insufficient header or invalid promo tag"));
            break;
        }
        APPBASE_GetLongFromByteArray((UBYTE *)&binary_data_ptr[*current_offset + ONE_BYTE], &ptext_pyld_size);
        payload_offset = *current_offset + PTEXT_PYLD_HEADER_SIZE;
        if ((0 == ptext_pyld_size) ||
            (ptext_pyld_size != f_campaign_binary_data_size - payload_offset))
        {
            EPGE_ERROR_DBG(("CheckForPromoTextBlockAndCache: invalid promo payload size"));
            break;
        }
        if (NULL != user_data->promo_blob_cache_ptr)
        {
            APPBASE_Free((void **)&user_data->promo_blob_cache_ptr);
        }
        user_data->promo_blob_cache_size = 0;
        status = APPBASE_Malloc(ptext_pyld_size, (void **)&new_cache_ptr);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("CheckForPromoTextBlockAndCache: APPBASE_Malloc failed"));
            break;
        }
        memcpy_s(new_cache_ptr, ptext_pyld_size, &binary_data_ptr[payload_offset], ptext_pyld_size);
        user_data->promo_blob_cache_ptr = new_cache_ptr;
        user_data->promo_blob_cache_size = ptext_pyld_size;
        *current_offset = payload_offset + ptext_pyld_size;
    }while(FALSE);

    return status;
}

static STATUS ParseAndPopulateMatchingPromoBlockData(void)
{
    ULONG offset = 0;
    ULONG payload_end = 0;
    USHORT promo_block_index = 0;
    UBYTE num_promo_blocks = 0;
    STATUS status = NOT_OK;
    CAMPAIGN_PROMO_BLOCK promo_block = {0};
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};
    PROMOTEXT *ptext = &f_promotext;

    ptext->user_data.promo_block_is_ready = FALSE;
    ptext->user_data.num_matched_promo_blocks = 0;
    if (NULL == ptext->user_data.promo_blob_cache_ptr)
    {
        return NOT_OK;
    }
    do{
        status = STORAGE_API_GetChannelSegmentationInfo(&channel_seg_info);
        if (OK != status)
        {
            EPGE_DBG(("ParseAndPopulateMatchingPromoBlockData: applicable profiles unavailable or invalid, status = %d", (int)status));
            break;
        }
        payload_end = ptext->user_data.promo_blob_cache_size;

        num_promo_blocks = ptext->user_data.promo_blob_cache_ptr[offset++];
        if (num_promo_blocks > PROMO_TXT_MAX_BLOCK_SUPPORTED)
        {
            EPGE_ERROR_DBG(("ParseAndPopulateMatchingPromoBlockData: promo block count=%u exceeds maximum=%u",
            (unsigned int)num_promo_blocks, (unsigned int)PROMO_TXT_MAX_BLOCK_SUPPORTED));
            status = NOT_OK;
            break;
        }

        for (promo_block_index = 0; promo_block_index < num_promo_blocks; promo_block_index++)
        {
            if ((offset > payload_end) || (payload_end - offset < TWO_BYTES))
            {
                status = NOT_OK;
                break;
            }
            APPBASE_GetShortFromByteArray(&ptext->user_data.promo_blob_cache_ptr[offset],
                &promo_block.promo_text_block_size);
            offset += TWO_BYTES;
            if ((promo_block.promo_text_block_size < ONE_BYTE) ||
                (offset > payload_end) ||
                (promo_block.promo_text_block_size > payload_end - offset))
            {
                status = NOT_OK;
                break;
            }
            status = DeserialisePromoTextData(ptext->user_data.promo_blob_cache_ptr,
                &offset, &promo_block);
            if (OK != status)
            {
                break;
            }
            if ((0 == promo_block.num_profile_ids) ||
                (TRUE == IsMatchingProfile(&channel_seg_info, &promo_block)))
            {
                ptext->promo_block[ptext->user_data.num_matched_promo_blocks] = promo_block;
                ptext->user_data.num_matched_promo_blocks++;
            }
        }
        if (offset != payload_end)
        {
            status = NOT_OK;
        }
        if (OK == status)
        {
            ptext->user_data.promo_block_is_ready = TRUE;
        }
    }while(FALSE);

    return status;
}

static STATUS DeserialisePromoTextData(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ CAMPAIGN_PROMO_BLOCK *promo_block)
{
    STATUS status = OK;
    ULONG local_offset = 0;
    ULONG block_end = 0;
    USHORT promo_text_block_size = 0;
    USHORT field_index = 0;
    USHORT text_index = 0;
    USHORT ltext_len = 0;
    UBYTE field_count = 0;
    BOOLEAN start_time_present = FALSE;
    BOOLEAN end_time_present = FALSE;
    BOOLEAN show_balance_present = FALSE;
    BOOLEAN show_due_date_present = FALSE;
    CAMPAIGN_DATA_FIELDS field_type = CAMPAIGN_DATA_FIELDS_PROMOTEXT;

    do{
        if ((NULL == campaign_binary_data) || (NULL == offset) || (NULL == promo_block))
        {
            EPGE_ERROR_DBG(("DeserialisePromoTextData: invalid input"));
            status = NOT_OK;
            break;
        }

        local_offset = *offset;
        promo_text_block_size = promo_block->promo_text_block_size;
        block_end = local_offset + promo_text_block_size;
        memset_s(promo_block, sizeof(CAMPAIGN_PROMO_BLOCK), 0, sizeof(CAMPAIGN_PROMO_BLOCK));

        promo_block->promo_text_block_size = promo_text_block_size;

        if ((local_offset > block_end) || (block_end - local_offset < ONE_BYTE))
        {
            status = NOT_OK;
            break;
        }
        field_count = campaign_binary_data[local_offset++];

        for (field_index = 0; field_index < field_count && OK == status; field_index++)
        {
            if ((local_offset > block_end) || (block_end - local_offset < ONE_BYTE))
            {
                status = NOT_OK;
                break;
            }
            field_type = (CAMPAIGN_DATA_FIELDS)campaign_binary_data[local_offset++];

            switch (field_type)
            {
                case CAMPAIGN_DATA_FIELDS_START_TIME:
                    if (TRUE == start_time_present)
                    {
                        status = NOT_OK;
                        break;
                    }
                    if ((local_offset > block_end) || (block_end - local_offset < FOUR_BYTES))
                    {
                        status = NOT_OK;
                        break;
                    }
                    APPBASE_GetLongFromByteArray((UBYTE *)&campaign_binary_data[local_offset], &promo_block->start_time);
                    local_offset += FOUR_BYTES;
                    start_time_present = TRUE;
                    break;

                case CAMPAIGN_DATA_FIELDS_END_TIME:
                    if (TRUE == end_time_present)
                    {
                        status = NOT_OK;
                        break;
                    }
                    if ((local_offset > block_end) || (block_end - local_offset < FOUR_BYTES))
                    {
                        status = NOT_OK;
                        break;
                    }
                    APPBASE_GetLongFromByteArray((UBYTE *)&campaign_binary_data[local_offset], &promo_block->end_time);
                    local_offset += FOUR_BYTES;
                    end_time_present = TRUE;
                    break;

                case CAMPAIGN_DATA_FIELDS_PROFILE_ID:
                    if (NULL != promo_block->profile_ids_start_ptr)
                    {
                        status = NOT_OK;
                        break;
                    }
                    if ((local_offset > block_end) || (block_end - local_offset < ONE_BYTE))
                    {
                        status = NOT_OK;
                        break;
                    }
                    promo_block->num_profile_ids = campaign_binary_data[local_offset++];
                    if (promo_block->num_profile_ids > PROMO_TXT_MAX_PROFILE_ID_SUPPORTED)
                    {
                        status = NOT_OK;
                        break;
                    }
                    if ((local_offset > block_end) ||
                        (promo_block->num_profile_ids > block_end - local_offset))
                    {
                        status = NOT_OK;
                        break;
                    }

                    promo_block->profile_ids_start_ptr = (UBYTE *)&campaign_binary_data[local_offset];
                    local_offset += promo_block->num_profile_ids;
                    break;

                case CAMPAIGN_DATA_FIELDS_LOCALIZED_TEXTS:
                    if (NULL != promo_block->localized_texts_start_ptr)
                    {
                        status = NOT_OK;
                        break;
                    }

                    if ((local_offset > block_end) || (block_end - local_offset < ONE_BYTE))
                    {
                        status = NOT_OK;
                        break;
                    }
                    promo_block->num_localized_texts = campaign_binary_data[local_offset++];
                    if (promo_block->num_localized_texts > PROMO_TXT_MAX_LANGUAGE_SUPPORTED)
                    {
                        status = NOT_OK;
                        break;
                    }
                    promo_block->localized_texts_start_ptr = (UBYTE *)&campaign_binary_data[local_offset];
                    for (text_index = 0; (text_index < promo_block->num_localized_texts) && OK == status; text_index++)
                    {
                        if ((local_offset > block_end) ||
                            (block_end - local_offset < LANG_CODE_BYTES + STRING_LENGTH_BYTES))
                        {
                            status = NOT_OK;
                            break;
                        }
                        local_offset += LANG_CODE_BYTES;
                        APPBASE_GetShortFromByteArray((UBYTE *)&campaign_binary_data[local_offset],
                            &ltext_len);
                        local_offset += STRING_LENGTH_BYTES;
                        if (ltext_len > block_end - local_offset)
                        {
                            status = NOT_OK;
                            break;
                        }
                        local_offset += ltext_len;
                    }
                    break;

                case CAMPAIGN_DATA_FIELDS_SHOW_BALANCE:
                case CAMPAIGN_DATA_FIELDS_SHOW_DUE_DATE:
                    if (((CAMPAIGN_DATA_FIELDS_SHOW_BALANCE == field_type) &&
                            (TRUE == show_balance_present)) ||
                        ((CAMPAIGN_DATA_FIELDS_SHOW_DUE_DATE == field_type) &&
                            (TRUE == show_due_date_present)))
                    {
                        status = NOT_OK;
                        break;
                    }
                    if ((local_offset > block_end) || (block_end - local_offset < ONE_BYTE))
                    {
                        status = NOT_OK;
                        break;
                    }
                    if (CAMPAIGN_DATA_FIELDS_SHOW_BALANCE == field_type)
                    {
                        promo_block->show_balance = (campaign_binary_data[local_offset] != 0);
                        show_balance_present = TRUE;
                    }
                    else
                    {
                        promo_block->show_due_date = (campaign_binary_data[local_offset] != 0);
                        show_due_date_present = TRUE;
                    }
                    local_offset++;
                    break;

                default:
                    EPGE_ERROR_DBG(("DeserialisePromoTextData: unsupported field [%u]", (unsigned int)field_type));
                    status = NOT_OK;
                    break;
            }
        }

        if (OK == status)
        {
            if ((FALSE == start_time_present) || (FALSE == end_time_present))
            {
                EPGE_ERROR_DBG(("DeserialisePromoTextData: promo block missing required time field: start_present=%u end_present=%u",
                    (unsigned int)start_time_present, (unsigned int)end_time_present));
                status = NOT_OK;
            }
            else if (local_offset != block_end)
            {
                status = NOT_OK;
            }
            else
            {
                *offset = block_end;
            }
        }
    }while(FALSE);

    if (OK != status)
    {
        EPGE_ERROR_DBG(("DeserialisePromoTextData: parsing failed at offset=%lu block_end=%lu",
            local_offset, block_end));
    }
    return status;
}

static STATUS CompareLanguageCodeAndFindMatchingPromoText(_in_ UBYTE promo_block_index,
    _in_ const ISO639 *box_language, _out_ LOCALIZED_TEXTS *matched_text)
{
    STATUS status = NOT_OK;
    USHORT text_index = 0;
    USHORT ltext_len = 0;
    UBYTE *localized_start_ptr = NULL;
    ULONG offset = 0;
    ISO639 lang_code = {0};

    PROMOTEXT *ptxt = &f_promotext;
    CAMPAIGN_PROMO_BLOCK *ptxt_block = &ptxt->promo_block[promo_block_index];

    if ((NULL == box_language) || (NULL == matched_text) ||
        (NULL == ptxt_block->localized_texts_start_ptr))
    {
        return NOT_OK;
    }
    localized_start_ptr = ptxt_block->localized_texts_start_ptr;

    for (text_index = 0; text_index < ptxt_block->num_localized_texts; text_index++)
    {
        lang_code.lang[0] = localized_start_ptr[offset];
        lang_code.lang[1] = localized_start_ptr[offset + 1];
        lang_code.lang[2] = localized_start_ptr[offset + 2];
        offset += LANG_CODE_BYTES;

        APPBASE_GetShortFromByteArray(localized_start_ptr + offset, &ltext_len);
        offset += STRING_LENGTH_BYTES;

        if((lang_code.lang[0] == box_language->lang[0])
          && (lang_code.lang[1] == box_language->lang[1])
          && (lang_code.lang[2] == box_language->lang[2])
          )
        {
            matched_text->lang_code = lang_code;
            matched_text->ltext_len = ltext_len;
            matched_text->ltext_str = localized_start_ptr + offset;
            status = OK;
            break;
        }
        else if((lang_code.lang[0] == 'e')
          && (lang_code.lang[1] == 'n')
          && (lang_code.lang[2] == 'g')
          )
        {
            matched_text->lang_code = lang_code;
            matched_text->ltext_len = ltext_len;
            matched_text->ltext_str = localized_start_ptr + offset;
            status = OK;
        }
        else
        {
            /* do nothing */
        }

        offset += ltext_len;
    }

    return status;
}

static BOOLEAN IsMatchingProfile(_in_ const STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info,
    _in_ const CAMPAIGN_PROMO_BLOCK *promo_block)
{
    USHORT user_idx = 0;
    USHORT promo_block_idx = 0;
    UBYTE count = 0;

    if (NULL == promo_block)
    {
        return FALSE;
    }

    if ((NULL == channel_seg_info) || (NULL == promo_block->profile_ids_start_ptr) ||
        (promo_block->num_profile_ids > PROMO_TXT_MAX_PROFILE_ID_SUPPORTED))
    {
        return FALSE;
    }
    count = (channel_seg_info->profiles_count > EPGE_NV_MAX_CS_APPLICABLE_PROFILES) ?
              EPGE_NV_MAX_CS_APPLICABLE_PROFILES : channel_seg_info->profiles_count;

    for (user_idx = 0; user_idx < count; user_idx++)
    {
        for (promo_block_idx = 0; promo_block_idx < promo_block->num_profile_ids; promo_block_idx++)
        {
            if (channel_seg_info->profile_ids_list[user_idx] == promo_block->profile_ids_start_ptr[promo_block_idx])
            {
                return TRUE;
            }
        }
    }
    return FALSE;
}


/*
static SEGMENTED_SERVICE_NODE* InsertSegmenteServicedNode(_in_ SEGMENTED_SERVICE_NODE* node, _in_ USHORT value)
{
    if (node == NULL) {
        SEGMENTED_SERVICE_NODE* temp = (SEGMENTED_SERVICE_NODE*)malloc(sizeof(SEGMENTED_SERVICE_NODE));
        temp->enhanced_seg_srv = value;
        temp->left = temp->right = NULL;
        return temp;
    }
    if (value < node->enhanced_seg_srv) {
        node->left = InsertSegmenteServicedNode(node->left, value);
    } else if (value > node->enhanced_seg_srv) {
        node->right = InsertSegmenteServicedNode(node->right, value);
    }
    return node;
}

static void InorderTraversal(_in_ SEGMENTED_SERVICE_NODE* node, _out_ USHORT* array, _in_ USHORT* index)
{
    if (node == NULL) return;
    InorderTraversal(node->left, array, index);
    array[*index] = node->enhanced_seg_srv;
    (*index)++;
    InorderTraversal(node->right, array, index);
}

static void FreeSegmenteServiceNodeTree(_in_ SEGMENTED_SERVICE_NODE *node)
{
    if (node == NULL) return;
    FreeSegmenteServiceNodeTree(node->left);
    FreeSegmenteServiceNodeTree(node->right);
    free(node);
}
*/
// Function to swap two elements
void Swap(USHORT* a, USHORT* b)
{
    USHORT t = *a;
    *a = *b;
    *b = t;
}

// Partition function for QuickSort
SHORT Partition(USHORT arr[], SHORT low, SHORT high)
{
    USHORT pivot = arr[high];
    SHORT index1 = (low - 1);
    SHORT index2 = 0;

    for (index2 = low; index2 <= high - 1; index2++)
    {
        if (arr[index2] < pivot)
        {
            index1++;
            Swap(&arr[index1], &arr[index2]);
        }
    }
    Swap(&arr[index1 + 1], &arr[high]);
    return (index1 + 1);
}

// QuickSort function
void QuickSort(USHORT arr[], SHORT low, SHORT high)
{
    SHORT pi = 0;
    if (low < high)
    {
        pi = Partition(arr, low, high);

        QuickSort(arr, low, pi - 1);
        QuickSort(arr, pi + 1, high);
    }
}
