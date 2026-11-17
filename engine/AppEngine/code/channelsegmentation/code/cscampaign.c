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
#include "mhcclient.h"
#include "csutil.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CHANNELSEGMENTATION_DBG(params)
#else
    #define EPGE_DBG(params) //printf params; printf("\n")
#endif

/********************** defines ***************************/
#define MAX_NUM_SEGMENTED_SERVICES     (64)
#define APPLICABLE_CAMPAIGN(header_data) \
    ((CAMPAIGN_RECORD_TYPE == (header_data).record_type) && \
     ((CAMPAIGN_SCHEMA_VERSION_1 == (header_data).schema) || (CAMPAIGN_SCHEMA_VERSION_2 == (header_data).schema)))
#define PROMO_TXT_MAX_BLOCK_SUPPORTED (10)
#define PTEXT_PYLD_HEADER_SIZE (ONE_BYTE + FOUR_BYTES)
#define LANG_CODE_BYTES (3)
#define STRING_LENGTH_BYTES (2)

/* Private guards: snapshot byte bounds once, without offset + length overflow.
 * BREAK deliberately has no loop wrapper: it exits the nearest caller loop or
 * switch, not an enclosing if. Keep that destination in mind at each call site.
 */
#define CSCAMPAIGN_EOF_BREAK(data_size, offset, bytes_needed, status, failure_reason) \
    if (1) { \
        const ULONG cscampaign_guard_size_ = (data_size); \
        const ULONG cscampaign_guard_offset_ = (offset); \
        const ULONG cscampaign_guard_need_ = (bytes_needed); \
        if (FALSE == HasRequiredCampaignBytes(cscampaign_guard_size_, cscampaign_guard_offset_, \
            cscampaign_guard_need_, (failure_reason))) { \
            (status) = NOT_OK; \
            break; \
        } \
    } else (void)0

#define CSCAMPAIGN_EOF_RETURN(data_size, offset, bytes_needed, failure_value, failure_reason) \
    do { \
        const ULONG cscampaign_guard_size_ = (data_size); \
        const ULONG cscampaign_guard_offset_ = (offset); \
        const ULONG cscampaign_guard_need_ = (bytes_needed); \
        if (FALSE == HasRequiredCampaignBytes(cscampaign_guard_size_, cscampaign_guard_offset_, \
            cscampaign_guard_need_, (failure_reason))) { \
            return (failure_value); \
        } \
    } while (0)
/********************* structures *****************************/

typedef enum _CS_CAMPAIGN_PARSE_FAILURE
{
    CS_CAMPAIGN_PARSE_FAILURE_NONE,
    CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA,
    CS_CAMPAIGN_PARSE_FAILURE_RESOURCE,
    CS_CAMPAIGN_PARSE_FAILURE_INTERNAL
}CS_CAMPAIGN_PARSE_FAILURE;

typedef struct _SEGMENTED_SERVICES
{
    USHORT num_seg_srvs;
    USHORT service_ids[MAX_NUM_SEGMENTED_SERVICES];
}SEGMENTED_SERVICES;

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

typedef struct _CAMPAIGN_USER_DATA
{
    ULONG binary_data_size;
    BOOLEAN loaded_from_ram;
    BOOLEAN persistence_pending;
}CAMPAIGN_USER_DATA;

typedef struct _CAMPAIGN
{
    CAMPAIGN_USER_DATA user_data;
    USHORT num_campaign_script;
    CAMPAIGN_SCRIPTS *cpgns_scripts;
}CAMPAIGN;

typedef struct _CAMPAIGN_CONTEXT
{
    CAMPAIGN_HEADER header;
    CAMPAIGN campaign;
    PROMOTEXT promotext;
    SEGMENTED_SERVICES seg_srvs_list; /* Aggregated substitution services for quick lookup. */
}CAMPAIGN_CONTEXT;

/****************Global variables *****************************************/
static CAMPAIGN_CONTEXT f_campaign_context;
#define CSCAMPAIGN_GET_CONTEXT() (&f_campaign_context)

/********************* static function prototyes *****************************/
static STATUS ProcessCampaignBinaryData(_in_ const UBYTE *campaign_binary_data,
    _in_ ULONG campaign_binary_data_size, _out_ CS_CAMPAIGN_UPDATE_RESULT *result,
    _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason);
static STATUS CopyCampaignFileToFFS(_in_ const UBYTE *campaign_binary_data,
    _in_ ULONG campaign_binary_data_size);
static BOOLEAN IsCampaignFileHeaderValid(_in_ const UBYTE *data, _in_ ULONG size);
static BOOLEAN HasRequiredCampaignBytes(ULONG size, ULONG offset, ULONG needed,
    CS_CAMPAIGN_PARSE_FAILURE *failure_reason);
static void ParseCampaignBinaryHeader(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset, _out_ CAMPAIGN_HEADER *header);
static STATUS ParseCampaignScript(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
                _out_ CAMPAIGN_SCRIPTS *service_campaign_data,
                _in_out_ SEGMENTED_SERVICES *seg_srvs_list,
                _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason);
static STATUS ParseSubstitutionIndexList(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ CAMPAIGN_SCRIPTS *service_campaign_data,
            _in_out_ SEGMENTED_SERVICES *seg_srvs_list,
            _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason);
static STATUS ParseServiceCampaignList(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ CAMPAIGN_SCRIPTS *service_campaign_data,
            _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason);
static STATUS ParseServiceCampaignEntry(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
                _out_ SERVICE_CAMPAIGNS *serv_campaigns,
                _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason);
static void ReleaseCampaignData(_in_out_ CAMPAIGN *data);
static void CommitCampaignData(_in_out_ CAMPAIGN *candidate,
    _in_ const CAMPAIGN_HEADER *header,
    _in_ const SEGMENTED_SERVICES *seg_srvs_list);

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
STATUS CSCAMPAIGN_ProcessStoredCampaignFile(_out_ CS_CAMPAIGN_UPDATE_RESULT *result)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    STATUS status = NOT_OK;
    UBYTE *campaign_binary_data = NULL;
    ULONG campaign_binary_data_size = 0;
    CS_CAMPAIGN_PARSE_FAILURE failure_reason = CS_CAMPAIGN_PARSE_FAILURE_NONE;
    STATUS delete_status = OK;

    if (NULL == result)
    {
        EPGE_ERROR_DBG(("CSCAMPAIGN_ProcessStoredCampaignFile: result is NULL"));
        return NOT_OK;
    }
    *result = CS_CAMPAIGN_REJECTED;
    if (pcam_ctx->campaign.user_data.loaded_from_ram)
    {
        EPGE_DBG(("CSCAMPAIGN_ProcessStoredCampaignFile: retaining live RAM campaign"));
        *result = CS_CAMPAIGN_UNCHANGED;
        return OK;
    }

    status = LOAD_CAMPAIGN_DATA_FROM_FFS(&campaign_binary_data, &campaign_binary_data_size);
    if (OK == status)
    {
        status = ProcessCampaignBinaryData(campaign_binary_data, campaign_binary_data_size,
            result, &failure_reason);
    }
    if (NULL != campaign_binary_data)
    {
        APPBASE_Free((void **)&campaign_binary_data);
    }
    if ((OK != status) && (CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA == failure_reason))
    {
        delete_status = APPBASE_OFSDelete((const UBYTE *)CS_CAMPAIGN_FFS_PATH);
        if ((OK == delete_status) || (ERR_OFS_OBJECT_NOT_FOUND == delete_status))
        {
            EPGE_DBG(("CSCAMPAIGN_ProcessStoredCampaignFile: invalid stored Campaign removed"));
        }
        else
        {
            EPGE_ERROR_DBG(("CSCAMPAIGN_ProcessStoredCampaignFile: invalid Campaign delete failed, status=%d",
                delete_status));
        }
    }
    return status;
}

STATUS CSCAMPAIGN_ProcessAcquiredCampaignData(_out_ CS_CAMPAIGN_UPDATE_RESULT *result)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    STATUS status = NOT_OK;
    UBYTE *campaign_binary_data = NULL;
    ULONG campaign_binary_data_size = 0;
    CS_CAMPAIGN_PARSE_FAILURE failure_reason = CS_CAMPAIGN_PARSE_FAILURE_NONE;

    if (NULL == result)
    {
        EPGE_ERROR_DBG(("CSCAMPAIGN_ProcessAcquiredCampaignData: result is NULL"));
        return NOT_OK;
    }
    *result = CS_CAMPAIGN_REJECTED;
    status = LOAD_CAMPAIGN_DATA_FROM_RAM(&campaign_binary_data, &campaign_binary_data_size);
    if (OK == status)
    {
        status = ProcessCampaignBinaryData(campaign_binary_data, campaign_binary_data_size,
            result, &failure_reason);
        if (OK == status)
        {
            pcam_ctx->campaign.user_data.loaded_from_ram = TRUE;
            if (CS_CAMPAIGN_UPDATED == *result)
            {
                pcam_ctx->campaign.user_data.persistence_pending = TRUE;
            }
        }
    }
    if ((OK == status) && (CS_CAMPAIGN_UPDATED == *result))
    {
        status = CopyCampaignFileToFFS(campaign_binary_data, campaign_binary_data_size);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("CSCAMPAIGN_ProcessAcquiredCampaignData: CopyCampaignFileToFFS failed, status=%d",
                status));
        }
        else
        {
            CSCAMPAIGN_ConfirmCampaignPersisted();
        }
    }
    else if (OK != status)
    {
        EPGE_ERROR_DBG(("CSCAMPAIGN_ProcessAcquiredCampaignData: campaign rejected, status=%d", status));
    }
    else
    {
        EPGE_DBG(("CSCAMPAIGN_ProcessAcquiredCampaignData: campaign unchanged; skipping FFS copy"));
    }
    if (NULL != campaign_binary_data)
    {
        APPBASE_Free((void **)&campaign_binary_data);
    }
    return status;
}

void CSCAMPAIGN_ConfirmCampaignPersisted(void)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();

    pcam_ctx->campaign.user_data.persistence_pending = FALSE;
}

BOOLEAN CSCAMPAIGN_IsEnhancedSegmentedservice(_in_ USHORT service_id)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    BOOLEAN segmented_service = FALSE;
    USHORT index = 0;
    const USHORT *list = pcam_ctx->seg_srvs_list.service_ids;

    EPGE_ENTRY_DBG(("CSCAMPAIGN_IsEnhancedSegmentedservice"));

    PRINT_START_TIMESTAMP(__func__);

    for (index = 0; index < pcam_ctx->seg_srvs_list.num_seg_srvs; index++)
    {
        if (list[index] == service_id)
        {
            segmented_service = TRUE;
            break;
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
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    UBYTE seg_srvs_cnt = 0;
    UBYTE num_seg_srvs = 0;
    USHORT *seg_srvs = NULL;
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
        (NULL != pcam_ctx->campaign.cpgns_scripts) &&
        (TRUE == IsCampaignActive()))
    {
        PRINT_START_TIMESTAMP(__func__);

        EPGE_DBG(("CSCAMPAIGN_GetSwitchedServiceCampaign: original_service_id = %d",original_service_id));
        /*Loop through all campaigns, find matching substitutionIndex(Enhanced segmented service ID)*/
        for (campaign_cnt = 0; (campaign_cnt < pcam_ctx->campaign.num_campaign_script); campaign_cnt++)
        {
            num_seg_srvs = pcam_ctx->campaign.cpgns_scripts[campaign_cnt].num_subs_indexs;
            seg_srvs = pcam_ctx->campaign.cpgns_scripts[campaign_cnt].subs_index_srvs;
            if ((num_seg_srvs > 0) && (NULL == seg_srvs))
            {
                continue;
            }
            for (seg_srvs_cnt = 0; seg_srvs_cnt < num_seg_srvs; seg_srvs_cnt++)
            {
                if (original_service_id == seg_srvs[seg_srvs_cnt])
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
            num_serv_campaigns = pcam_ctx->campaign.cpgns_scripts[campaign_cnt].num_serv_campaigns;
            serv_campaigns = pcam_ctx->campaign.cpgns_scripts[campaign_cnt].serv_cpgns;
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
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    STATUS status = OK;
    UBYTE campaign_file[] = CAMPAIGN_BINARY_FILE;
    UBYTE header[CAMPAIGN_BINARY_HEADER_SIZE] = {0};
    ULONG ffs_data_size = 0;

    EPGE_ENTRY_DBG(("CSCAMPAIGN_GetCampaignFileInfo"));
    if ((NULL != version) && (NULL != file_name))
    {
        *version = 0xFFFF;
        if (pcam_ctx->campaign.num_campaign_script > 0) // parsed data available
        {
            *version = pcam_ctx->header.version;
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, campaign_file);
            EPGE_DBG(("CSCAMPAIGN_GetCampaignFileInfo: version = %d",status,*version));
        }
        else if (OK == CSUTIL_GetCampaignFileHeader(header, sizeof(header), &ffs_data_size))
        {
            // parsed data not available. If campaign available in FFS return file name. No version data 
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, campaign_file);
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
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();

    if (NULL == schema_version)
    {
        EPGE_ERROR_DBG(("CSCAMPAIGN_GetSchemaVersion: output pointer is NULL"));
        return NOT_OK;
    }

    *schema_version = pcam_ctx->header.schema;
    return OK;
}


STATUS CSCAMPAIGN_GetPromoTextInfo(_in_ const ISO639 *box_language,
    _out_ CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    STATUS status = NOT_OK;
    ULONG current_utc_time = 0;
    UBYTE promo_block_index = 0;
    LOCALIZED_TEXTS matched_text;
    PROMOTEXT *ptxt = &pcam_ctx->promotext;

    EPGE_DBG(("CSCAMPAIGN_GetPromoTextInfo: entry, cached payload_size = %lu, blocks = %u, promo_data_present = %u",
        ptxt->user_data.promo_blob_cache_size,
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
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();

    if (pcam_ctx->promotext.user_data.promo_blob_cache_ptr != NULL)
    {
        ParseAndPopulateMatchingPromoBlockData();
    }
    else
    {
        EPGE_DBG(("CSCAMPAIGN_ParsePromoBlockAndPopulateData:Promotext block not present in campaign binary data"));
    }
}

/************************ static functions **********************************/

static BOOLEAN IsCampaignFileHeaderValid(_in_ const UBYTE *data, _in_ ULONG size)
{
    return ((NULL != data) && (size >= CAMPAIGN_BINARY_HEADER_SIZE) &&
        (CAMPAIGN_RECORD_TYPE == data[0]) &&
        ((CAMPAIGN_SCHEMA_VERSION_1 == data[CAMPAIGN_BINARY_HEADER_SIZE - ONE_BYTE]) ||
         (CAMPAIGN_SCHEMA_VERSION_2 == data[CAMPAIGN_BINARY_HEADER_SIZE - ONE_BYTE])));
}

/* Borrows the accepted input; the acquired-file wrapper releases it after persistence. */
static STATUS CopyCampaignFileToFFS(_in_ const UBYTE *campaign_binary_data,
    _in_ ULONG campaign_binary_data_size)
{
    STATUS            status = OK;
    UBYTE             ffs_header[CAMPAIGN_BINARY_HEADER_SIZE] = {0};
    ULONG             objtag = 0;
    USHORT            new_version = 0, old_version = 0;
    BOOLEAN           new_data = FALSE;
    ULONG             ffs_open_size = campaign_binary_data_size;
    ULONG             ffs_data_size = 0;
    STATUS close_status = ERROR;
    STATUS delete_status = ERROR;

    if (FALSE == IsCampaignFileHeaderValid(campaign_binary_data, campaign_binary_data_size))
    {
        EPGE_ERROR_DBG(("CopyCampaignFileToFFS: invalid RAM campaign header"));
        status = NOT_OK;
    }
    if (OK == status)
    {
        APPBASE_GetShortFromByteArray((UBYTE *)&campaign_binary_data[ONE_BYTE], &new_version);
        /* Only the stored header and total file size are needed for comparison. */
        status = CSUTIL_ReadFileHeader((const UBYTE *)CS_CAMPAIGN_FFS_PATH,
            ffs_header, sizeof(ffs_header), &ffs_data_size);

        if(OK == status)
        {
            if (FALSE == IsCampaignFileHeaderValid(ffs_header, ffs_data_size))
            {
                EPGE_ERROR_DBG(("CopyCampaignFileToFFS: replacing invalid FFS campaign header"));
                new_data = TRUE;
            }
            else
            {
                APPBASE_GetShortFromByteArray(&ffs_header[ONE_BYTE], &old_version);
                /* HE changes the version when content changes; no body comparison is needed. */
                new_data = ((new_version != old_version) || (ffs_data_size != campaign_binary_data_size) ||
                    (campaign_binary_data[CAMPAIGN_BINARY_HEADER_SIZE - ONE_BYTE] !=
                     ffs_header[CAMPAIGN_BINARY_HEADER_SIZE - ONE_BYTE]));
            }
        }
        else if (ERR_OFS_OBJECT_NOT_FOUND == status) /*No previous version of file in FFS*/
        {
            EPGE_DBG(("CopyCampaignFileToFFS: file not present in FFS, first time"));
            new_data = TRUE;
        }
        else
        {
            EPGE_ERROR_DBG(("CopyCampaignFileToFFS: FFS header read failed, status=%d; attempting replacement",
                status));
            new_data = TRUE;
        }
        if (TRUE == new_data)
        {
            /* A missing header read needs file creation, not removal. */
            if (ERR_OFS_OBJECT_NOT_FOUND == status)
            {
                status = OK;
            }
            else
            {
                status = APPBASE_OFSDelete((const UBYTE *)CS_CAMPAIGN_FFS_PATH);
                if (ERR_OFS_OBJECT_NOT_FOUND == status)
                {
                    status = OK;
                }
                else if (OK != status)
                {
                    EPGE_ERROR_DBG(("CopyCampaignFileToFFS: FFS delete failed, status=%d", status));
                }
            }
        }
        /* Copy data from ram to ffs */
        if ((OK == status) && (TRUE == new_data))
        {
            status = APPBASE_OFSOpen((const UBYTE *)CS_CAMPAIGN_FFS_PATH,
                &objtag, &ffs_open_size, (UBYTE*)"w");
            if (OK == status)
            {
                status = APPBASE_OFSWrite(objtag, campaign_binary_data, campaign_binary_data_size);
                close_status = APPBASE_OFSClose(objtag);
                if (OK == status)
                {
                    status = close_status;
                }
                else
                {
                    EPGE_ERROR_DBG(("CopyCampaignFileToFFS: FFS write failed, status=%d; deleting partial file",
                        status));
                    delete_status = APPBASE_OFSDelete((const UBYTE *)CS_CAMPAIGN_FFS_PATH);
                    if ((OK != delete_status) && (ERR_OFS_OBJECT_NOT_FOUND != delete_status))
                    {
                        EPGE_ERROR_DBG(("CopyCampaignFileToFFS: partial FFS file delete failed, status=%d",
                            delete_status));
                    }
                }
            }
            EPGE_DBG(("CopyCampaignFileToFFS: filename %s Copied to FFS, status = %d",
                CS_CAMPAIGN_FFS_PATH, status));
        }
        else
        {
            EPGE_DBG(("CopyCampaignFileToFFS: copy not needed or failed before write, status[%d]", status));
        }
    }

    EPGE_DBG(("CopyCampaignFileToFFS: status = %d",status));
    return status;
}

static BOOLEAN HasRequiredCampaignBytes(ULONG size, ULONG offset, ULONG needed,
    CS_CAMPAIGN_PARSE_FAILURE *failure_reason)
{
    if (FALSE == CSUTIL_HAS_BYTES(size, offset, needed))
    {
        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA;
        EPGE_ERROR_DBG(("HasRequiredCampaignBytes: insufficient bytes offset=%lu size=%lu need=%lu",
            (unsigned long)offset, (unsigned long)size, (unsigned long)needed));
        return FALSE;
    }
    return TRUE;
}

static STATUS ProcessCampaignBinaryData(_in_ const UBYTE *campaign_binary_data,
    _in_ ULONG campaign_binary_data_size, _out_ CS_CAMPAIGN_UPDATE_RESULT *result,
    _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    USHORT campaigns_cnt = 0;
    STATUS status = NOT_OK;
    ULONG offset = 0;
    CAMPAIGN_HEADER header_data = {0};
    CAMPAIGN campaign_data = {0};
    SEGMENTED_SERVICES seg_srvs_list = {0};
    PROMOTEXT *ptext = &pcam_ctx->promotext;

    if (NULL == failure_reason)
    {
        EPGE_ERROR_DBG(("ProcessCampaignBinaryData: failure_reason is NULL"));
        return NOT_OK;
    }
    *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_NONE;
    if (NULL == result)
    {
        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INTERNAL;
        EPGE_ERROR_DBG(("ProcessCampaignBinaryData: result is NULL"));
        return NOT_OK;
    }
    *result = CS_CAMPAIGN_REJECTED;
    if (NULL == campaign_binary_data)
    {
        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INTERNAL;
        EPGE_ERROR_DBG(("ProcessCampaignBinaryData: input buffer is NULL or empty"));
        return NOT_OK;
    }

    EPGE_ENTRY_DBG(("ProcessCampaignBinaryData"));
    
    do
    {
        PRINT_START_TIMESTAMP(__func__);
        pcam_ctx->campaign.user_data.binary_data_size = campaign_binary_data_size;

        CSCAMPAIGN_EOF_BREAK(campaign_binary_data_size, offset,
            (ONE_BYTE + TWO_BYTES + FOUR_BYTES + FOUR_BYTES + ONE_BYTE), status, failure_reason);

        ParseCampaignBinaryHeader(campaign_binary_data, &offset, &header_data);
        EPGE_DBG(("ProcessCampaignBinaryData: record_type = 0x%x, schema = %d, version = %d, expiration_date = 0x%x offset = %d",
            header_data.record_type, header_data.schema, header_data.version, header_data.expiration_date, offset));
        if (!APPLICABLE_CAMPAIGN(header_data))
        {
            *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA;
            status = NOT_OK;
            EPGE_DBG(("ProcessCampaignBinaryData: invalid campaign"));
            break;
        }

        /*If already parsed data is available then compare version field*/
        if ((pcam_ctx->campaign.num_campaign_script > 0) &&
            (NULL != pcam_ctx->campaign.cpgns_scripts) &&
            (pcam_ctx->header.version == header_data.version) &&
            (pcam_ctx->header.schema == header_data.schema) &&
            (FALSE == pcam_ctx->campaign.user_data.persistence_pending))
        {
            status = OK;
            *result = CS_CAMPAIGN_UNCHANGED;
            EPGE_DBG(("ProcessCampaignBinaryData: Same version, not parsing "));
            break;
        }

        CSCAMPAIGN_EOF_BREAK(campaign_binary_data_size, offset, TWO_BYTES, status, failure_reason);
        APPBASE_GetShortFromByteArray((UBYTE *)&campaign_binary_data[offset], &campaign_data.num_campaign_script);
        offset+=TWO_BYTES;
        EPGE_DBG(("ProcessCampaignBinaryData: num_campaigns = %d",campaign_data.num_campaign_script));
        if (campaign_data.num_campaign_script == 0)
        {
            *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA;
            EPGE_DBG(("ProcessCampaignBinaryData: empty campaign list; validate EOF before commit"));
            status = NOT_OK;
            break;
        }

        if (campaign_data.num_campaign_script > 0)
        {
            status = APPBASE_Malloc((campaign_data.num_campaign_script * sizeof(CAMPAIGN_SCRIPTS)),
                            ((void **) &campaign_data.cpgns_scripts));
            if (OK != status)
            {
                *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_RESOURCE;
                EPGE_ERROR_DBG(("ProcessCampaignBinaryData APPBASE_Malloc failed"));
            }
            else
            {
                for (campaigns_cnt = 0; campaigns_cnt < campaign_data.num_campaign_script && (OK == status); campaigns_cnt++)
                {
                    status = ParseCampaignScript(campaign_binary_data, &offset,
                        &campaign_data.cpgns_scripts[campaigns_cnt], &seg_srvs_list, failure_reason);
                }
                if (OK != status)
                {
                    campaign_data.num_campaign_script = campaigns_cnt;
                }
            }
        }

        if ((OK == status) && (header_data.schema == CAMPAIGN_SCHEMA_VERSION_1) &&
            (offset == pcam_ctx->campaign.user_data.binary_data_size))
        {
             if (NULL != ptext->user_data.promo_blob_cache_ptr)
             {
                 APPBASE_Free((void **)&ptext->user_data.promo_blob_cache_ptr);
             }
             memset_s(ptext, sizeof(*ptext), 0, sizeof(*ptext));
        }
        else if ((OK == status) && (header_data.schema == CAMPAIGN_SCHEMA_VERSION_2))
        {
            status = CheckForPromoTextBlockAndCache(campaign_binary_data, &offset);
            if (OK == status)
            {
                if (NULL != ptext->user_data.promo_blob_cache_ptr)
                {
                    status = ParseAndPopulateMatchingPromoBlockData();
                    if (OK != status)
                    {
                        EPGE_DBG(("ProcessCampaignBinaryData: optional promotext parsing failed"));
                        status = OK;
                    }
                }
            }
            else
            {
                EPGE_DBG(("ProcessCampaignBinaryData: invalid optional promotext block; retaining campaign data"));
                if (NULL != ptext->user_data.promo_blob_cache_ptr)
                {
                    APPBASE_Free((void **)&ptext->user_data.promo_blob_cache_ptr);
                }
                memset_s(ptext, sizeof(*ptext), 0, sizeof(*ptext));
                offset = pcam_ctx->campaign.user_data.binary_data_size;
                status = OK;
            }
        }

        if (OK == status)
        {
            if (offset != pcam_ctx->campaign.user_data.binary_data_size)
            {
                *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA;
                EPGE_DBG(("ProcessCampaignBinaryData: unexpected trailing campaign data: offset = %lu, file_size = %lu, campaign_count = %u",
                    offset, pcam_ctx->campaign.user_data.binary_data_size, campaign_data.num_campaign_script));
                status = NOT_OK;
            }
            else
            {
                EPGE_DBG(("ProcessCampaignBinaryData: campaign file parsed successfully: offset = %lu, file_size = %lu, campaign_count = %u",
                    offset, pcam_ctx->campaign.user_data.binary_data_size, campaign_data.num_campaign_script));
            }
        }

        if (OK == status)
        {
            /* update the newly parsed campaign to global/master copy */
            CommitCampaignData(&campaign_data, &header_data, &seg_srvs_list);
            *result = CS_CAMPAIGN_UPDATED;
        }
    }while (FALSE);

    /* Free up the memory allocated for the in-complete new campaign */
    ReleaseCampaignData(&campaign_data);
    PRINT_END_TIMESTAMP(__func__);

    EPGE_DBG(("ProcessCampaignBinaryData status = %d",status));
    EPGE_EXIT_DBG(("ProcessCampaignBinaryData"));
    return status;
}

static void ParseCampaignBinaryHeader(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
                _out_ CAMPAIGN_HEADER *header)
{
    CAMPAIGN_HEADER_FIELD field = CAMPAIGN_HEADER_FIELD_RECORD_TYPE;

    if ((NULL == campaign_binary_data) || (NULL == offset) || (NULL == header))
    {
        EPGE_ERROR_DBG(("ParseCampaignBinaryHeader: invalid input"));
        return;
    }

    EPGE_DBG(("ParseCampaignBinaryHeader *offset = %d",*offset));
    for (; field <= CAMPAIGN_HEADER_FIELD_SCHEMA; field++)
    {
        switch(field)
        {
            case CAMPAIGN_HEADER_FIELD_RECORD_TYPE:
                {
                    header->record_type = campaign_binary_data[*offset];
                    (*offset)++;
                    EPGE_DBG(("ParseCampaignBinaryHeader CAMPAIGN_HEADER_FIELD_RECORD_TYPE *offset = %d",*offset));
                }
                break;

            case CAMPAIGN_HEADER_FIELD_VERSION:
                {
                    APPBASE_GetShortFromByteArray((UBYTE *)&campaign_binary_data[*offset], &header->version);
                    *offset += TWO_BYTES;
                    EPGE_DBG(("ParseCampaignBinaryHeader CAMPAIGN_HEADER_FIELD_VERSION *offset = %d",*offset));
                }
                break;

            case CAMPAIGN_HEADER_FIELD_CREATION_DATE:
                /*Skip this field */
                *offset += FOUR_BYTES;
                EPGE_DBG(("ParseCampaignBinaryHeader CAMPAIGN_HEADER_FIELD_CREATION_DATE *offset = %d",*offset));
                break;

            case CAMPAIGN_HEADER_FIELD_EXPIRATION_DATE:
                {
                    APPBASE_GetLongFromByteArray((UBYTE *)&campaign_binary_data[*offset], &header->expiration_date);
                    *offset += FOUR_BYTES;
                    EPGE_DBG(("ParseCampaignBinaryHeader CAMPAIGN_HEADER_FIELD_EXPIRATION_DATE *offset = %d",*offset));
                }
                break;

            case CAMPAIGN_HEADER_FIELD_SCHEMA:
                {
                    header->schema = campaign_binary_data[*offset];
                    (*offset)++;
                    EPGE_DBG(("ParseCampaignBinaryHeader CAMPAIGN_HEADER_FIELD_SCHEMA *offset = %d",*offset));
                }
                break;
        }
    }
    EPGE_DBG(("ParseCampaignBinaryHeader exit *offset = %d",*offset));
}

static STATUS ParseCampaignScript(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ CAMPAIGN_SCRIPTS *service_campaign_data,
            _in_out_ SEGMENTED_SERVICES *seg_srvs_list,
            _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason)
{
    STATUS status = NOT_OK;

    if ((NULL == campaign_binary_data) || (NULL == offset) ||
        (NULL == service_campaign_data) || (NULL == seg_srvs_list))
    {
        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INTERNAL;
        EPGE_ERROR_DBG(("ParseCampaignScript: invalid input"));
        return NOT_OK;
    }
    EPGE_DBG(("\nParseCampaignData: *offset = %d",*offset));
    status  = ParseSubstitutionIndexList(campaign_binary_data, offset,
        service_campaign_data, seg_srvs_list, failure_reason);
    if (OK == status)
    {
        status = ParseServiceCampaignList(campaign_binary_data, offset, service_campaign_data, failure_reason);
    }

    EPGE_DBG(("ParseCampaignScript: *offset = %d, status = %d",*offset, status));
    return status;
}

static STATUS ParseSubstitutionIndexList(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ CAMPAIGN_SCRIPTS *service_campaign_data,
            _in_out_ SEGMENTED_SERVICES *seg_srvs_list,
            _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    UBYTE seg_srvs_cnt = 0;
    STATUS status = NOT_OK;
    ULONG local_offset = 0;

    if ((NULL == campaign_binary_data) || (NULL == offset) ||
        (NULL == service_campaign_data) || (NULL == seg_srvs_list))
    {
        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INTERNAL;
        EPGE_ERROR_DBG(("ParseSubstitutionIndexList: invalid input"));
        return NOT_OK;
    }
    local_offset = *offset;
    CSCAMPAIGN_EOF_RETURN(pcam_ctx->campaign.user_data.binary_data_size,
        local_offset, ONE_BYTE, NOT_OK, failure_reason);

    EPGE_DBG(("ParseSubstitutionIndexList: *offset = %d",*offset));
    service_campaign_data->num_subs_indexs = campaign_binary_data[local_offset];
    local_offset += ONE_BYTE;
    EPGE_DBG(("ParseSubstitutionIndexList: num_seg_srvs = %d",service_campaign_data->num_subs_indexs));

    if (service_campaign_data->num_subs_indexs > 0)
    {
        status = APPBASE_Malloc((service_campaign_data->num_subs_indexs * sizeof(USHORT)),
                                    ((void **) &service_campaign_data->subs_index_srvs));
        if (OK == status)
        {
            for (seg_srvs_cnt = 0; seg_srvs_cnt < service_campaign_data->num_subs_indexs; seg_srvs_cnt++)
            {
                CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                    local_offset, TWO_BYTES, status, failure_reason);
                APPBASE_GetShortFromByteArray((UBYTE *)(campaign_binary_data + local_offset), 
                    &service_campaign_data->subs_index_srvs[seg_srvs_cnt]);
                EPGE_DBG(("ParseSubstitutionIndexList: seg_srvs = 0x%x",service_campaign_data->subs_index_srvs[seg_srvs_cnt]));
                local_offset += TWO_BYTES;

                /*copy segment service id into global list, 
                 use num_seg_srvs as index to copy service number*/
                 if (seg_srvs_list->num_seg_srvs >= MAX_NUM_SEGMENTED_SERVICES)
                {
                    EPGE_ERROR_DBG(("ParseSubstitutionIndexList: MAX_NUM_SEGMENTED_SERVICES limit reached"));
                    *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA;
                    status = NOT_OK;
                    break;
                }
                seg_srvs_list->service_ids[seg_srvs_list->num_seg_srvs] =
                    service_campaign_data->subs_index_srvs[seg_srvs_cnt];
                EPGE_DBG(("ParseSubstitutionIndexList: global seg_srvs = 0x%x",seg_srvs_list->service_ids[seg_srvs_list->num_seg_srvs]));
                seg_srvs_list->num_seg_srvs += 1;
            }
        }
        else
        {
            *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_RESOURCE;
        }
    }
    else
    {
        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA;
    }

    *offset = local_offset; /*return back the offset to caller*/
    EPGE_DBG(("ParseSubstitutionIndexList *offset = %d, status = %d",*offset,status));
    return status;
}

static STATUS ParseServiceCampaignList(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ CAMPAIGN_SCRIPTS *service_campaign_data,
            _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    USHORT serv_campaigns_cnt = 0;
    STATUS status = OK;
    ULONG local_offset = 0;
    if ((NULL == campaign_binary_data) || (NULL == offset) || (NULL == service_campaign_data))
    {
        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INTERNAL;
        EPGE_ERROR_DBG(("ParseServiceCampaignList: invalid input"));
        return NOT_OK;
    }
    local_offset = *offset;
    CSCAMPAIGN_EOF_RETURN(pcam_ctx->campaign.user_data.binary_data_size,
        local_offset, TWO_BYTES, NOT_OK, failure_reason);

    EPGE_DBG(("ParseServiceCampaignList *offset = %d",*offset));
    APPBASE_GetShortFromByteArray((UBYTE *)&campaign_binary_data[local_offset], &service_campaign_data->num_serv_campaigns);
    local_offset += TWO_BYTES;
    EPGE_DBG(("ParseServiceCampaignList: num_serv_campaigns = %d",service_campaign_data->num_serv_campaigns));

    if (service_campaign_data->num_serv_campaigns > 0)
    {
        status = APPBASE_Malloc((service_campaign_data->num_serv_campaigns * sizeof(SERVICE_CAMPAIGNS)),
                                ((void **) &service_campaign_data->serv_cpgns));
        if (OK == status)
        {
            for (serv_campaigns_cnt = 0; (serv_campaigns_cnt < service_campaign_data->num_serv_campaigns) && (OK == status); 
                    serv_campaigns_cnt++)
            {
                status = ParseServiceCampaignEntry(campaign_binary_data, &local_offset,
                    &service_campaign_data->serv_cpgns[serv_campaigns_cnt], failure_reason);
            }
            if (OK != status)
            {
                service_campaign_data->num_serv_campaigns = serv_campaigns_cnt;
            }
        }
        else
        {
            *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_RESOURCE;
        }
    }

    *offset = local_offset; /*return back the offset to caller*/
    EPGE_DBG(("ParseServiceCampaignList *offset = %d, status = %d",*offset,status));
    return status;
}

static STATUS ParseServiceCampaignEntry(_in_ const UBYTE *campaign_binary_data, _in_out_ ULONG *offset,
            _out_ SERVICE_CAMPAIGNS *serv_campaigns,
            _out_ CS_CAMPAIGN_PARSE_FAILURE *failure_reason)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    UBYTE field_cnt = 0;
    UBYTE num_profiles = 0;
    UBYTE profiles_cnt = 0;
    STATUS status = OK;
    ULONG local_offset = 0;
    UBYTE num_fields = 0; /* Number of fields in service campaign */
    UBYTE seen_fields = 0;
    UBYTE field_bit = 0;
    ULONG duplicate_size = 0;
    CAMPAIGN_DATA_FIELDS field_type = CAMPAIGN_DATA_FIELDS_SERVICE_ID;
    if ((NULL == campaign_binary_data) || (NULL == offset) || (NULL == serv_campaigns))
    {
        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INTERNAL;
        EPGE_ERROR_DBG(("ParseServiceCampaignEntry: Invalid input params"));
        return NOT_OK;
    }

    local_offset = *offset;
    CSCAMPAIGN_EOF_RETURN(pcam_ctx->campaign.user_data.binary_data_size,
        local_offset, ONE_BYTE, NOT_OK, failure_reason);

    EPGE_DBG(("ParseServiceCampaignEntry *offset = %d",*offset));
    num_fields=  campaign_binary_data[local_offset++];
    EPGE_DBG(("ParseServiceCampaignEntry num_fields = %d",num_fields));
    for (;(field_cnt < num_fields) && (OK == status); field_cnt++)
    {
        CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
            local_offset, ONE_BYTE, status, failure_reason);
        field_type = (CAMPAIGN_DATA_FIELDS)campaign_binary_data[local_offset];
        if (field_type > CAMPAIGN_DATA_FIELDS_AUDIO)
        {
            EPGE_DBG(("ParseServiceCampaignEntry: invalid field_type [%d] received at [%lu]", (int)field_type, local_offset));
        }
        local_offset++;

        if ((field_type >= CAMPAIGN_DATA_FIELDS_SERVICE_ID) && (field_type <= CAMPAIGN_DATA_FIELDS_AUDIO))
        {
            field_bit = (UBYTE)(1U << field_type);
            if (0 != (seen_fields & field_bit))
            {
                EPGE_DBG(("ParseServiceCampaignEntry: ignoring duplicate field[%d]", (int)field_type));
                switch (field_type)
                {
                    case CAMPAIGN_DATA_FIELDS_SERVICE_ID:
                        duplicate_size = TWO_BYTES;
                        break;
                    case CAMPAIGN_DATA_FIELDS_START_TIME:
                    case CAMPAIGN_DATA_FIELDS_END_TIME:
                        duplicate_size = FOUR_BYTES;
                        break;
                    case CAMPAIGN_DATA_FIELDS_PROFILE_ID:
                        CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                            local_offset, ONE_BYTE, status, failure_reason);
                        duplicate_size = ONE_BYTE + (ULONG)campaign_binary_data[local_offset];
                        break;
                    case CAMPAIGN_DATA_FIELDS_AUDIO:
                        duplicate_size = sizeof(ISO639);
                        break;
                    default:
                        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INTERNAL;
                        status = NOT_OK;
                        break;
                }
                if (OK != status)
                {
                    break;
                }
                CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                    local_offset, duplicate_size, status, failure_reason);
                local_offset += duplicate_size;
                continue;
            }
            seen_fields |= field_bit;
        }

        switch (field_type)
        {
            case CAMPAIGN_DATA_FIELDS_SERVICE_ID:
            {
                CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                    local_offset, TWO_BYTES, status, failure_reason);
                APPBASE_GetShortFromByteArray((UBYTE *)(campaign_binary_data + local_offset), &serv_campaigns->service_id);
                EPGE_DBG(("ParseServiceCampaignEntry service_id = 0x%x",serv_campaigns->service_id));
                local_offset += TWO_BYTES;
            }
            break;

            case CAMPAIGN_DATA_FIELDS_START_TIME:
            {
                CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                    local_offset, FOUR_BYTES, status, failure_reason);
                APPBASE_GetLongFromByteArray((UBYTE *)(campaign_binary_data + local_offset), &serv_campaigns->start_time);
                EPGE_DBG(("ParseServiceCampaignEntry start_time = 0x%x",serv_campaigns->start_time));
                local_offset += FOUR_BYTES;
            }
            break;

            case CAMPAIGN_DATA_FIELDS_END_TIME:
            {
                CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                    local_offset, FOUR_BYTES, status, failure_reason);
                APPBASE_GetLongFromByteArray((UBYTE *)(campaign_binary_data + local_offset), & serv_campaigns->end_time);
                EPGE_DBG(("ParseServiceCampaignEntry end_time = 0x%x",serv_campaigns->end_time));
                local_offset += FOUR_BYTES;
            }
            break;

            case CAMPAIGN_DATA_FIELDS_PROFILE_ID:
            {
                CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                    local_offset, ONE_BYTE, status, failure_reason);
                num_profiles = campaign_binary_data[local_offset];
                EPGE_DBG(("ParseServiceCampaignEntry num_profiles = %d",num_profiles));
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
                            CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                                local_offset, ONE_BYTE, status, failure_reason);
                            serv_campaigns->applicable_profile_id.profile_ids[profiles_cnt] =
                                campaign_binary_data[local_offset];
                            EPGE_DBG(("ParseServiceCampaignEntry profile_ids = 0x%x",
                                serv_campaigns->applicable_profile_id.profile_ids[profiles_cnt]));
                            local_offset += ONE_BYTE;
                        }
                    }
                    else
                    {
                        *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_RESOURCE;
                        EPGE_ERROR_DBG(("ParseServiceCampaignEntry ****APPBASE_Malloc**** Failed"));
                    }
                }
            }
            break;

            case CAMPAIGN_DATA_FIELDS_AUDIO:
            {
                CSCAMPAIGN_EOF_BREAK(pcam_ctx->campaign.user_data.binary_data_size,
                    local_offset, sizeof(ISO639), status, failure_reason);
                status = APPBASE_MemCpy(&serv_campaigns->audio_lang, campaign_binary_data + local_offset, sizeof(ISO639));
                if (OK != status)
                {
                    *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INTERNAL;
                }
                EPGE_DBG(("ParseServiceCampaignEntry audio_lang = %c%c%c",serv_campaigns->audio_lang.lang[0],
                    serv_campaigns->audio_lang.lang[1],serv_campaigns->audio_lang.lang[2]));
                local_offset += sizeof(ISO639);
            }
            break;

            default:
            {
                EPGE_DBG(("ParseServiceCampaignEntry: unsupported field"));
                *failure_reason = CS_CAMPAIGN_PARSE_FAILURE_INVALID_DATA;
                status = NOT_OK;
            }
            break;
        }
    }

    *offset = local_offset;
    EPGE_DBG(("ParseServiceCampaignEntry *offset = %d, status = %d",*offset,status));
    return status;
}

/* Common cleanup for the local candidate: parsing failure releases its partial
 * tree; successful commit has detached its tree into the global cache; an
 * unchanged version allocated nothing. The last two cases free no memory.
 * The same helper releases the old committed tree before replacement. */
static void ReleaseCampaignData(_in_out_ CAMPAIGN *data)
{
    USHORT campaign_cnt = 0;
    USHORT serv_campaigns_cnt = 0;
    CAMPAIGN_SCRIPTS *campaign = NULL;

    if (NULL == data)
    {
        return;
    }
    /* APPBASE_Malloc zero-initializes tree arrays, including partial entries. */
    if (NULL != data->cpgns_scripts)
    {
        for (campaign_cnt = 0; campaign_cnt < data->num_campaign_script; campaign_cnt++)
        {
            campaign = &data->cpgns_scripts[campaign_cnt];
            if (NULL != campaign->subs_index_srvs)
            {
                APPBASE_Free((void **)&campaign->subs_index_srvs);
            }
            if (NULL != campaign->serv_cpgns)
            {
                for (serv_campaigns_cnt = 0; serv_campaigns_cnt < campaign->num_serv_campaigns; serv_campaigns_cnt++)
                {
                    if (NULL != campaign->serv_cpgns[serv_campaigns_cnt].applicable_profile_id.profile_ids)
                    {
                        APPBASE_Free((void **)&campaign->serv_cpgns[serv_campaigns_cnt].applicable_profile_id.profile_ids);
                    }
                }
                APPBASE_Free((void **)&campaign->serv_cpgns);
            }
        }
        APPBASE_Free((void **)&data->cpgns_scripts);
    }
    data->num_campaign_script = 0;
}

static void CommitCampaignData(_in_out_ CAMPAIGN *candidate,
    _in_ const CAMPAIGN_HEADER *header,
    _in_ const SEGMENTED_SERVICES *seg_srvs_list)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    CAMPAIGN_USER_DATA user_data = pcam_ctx->campaign.user_data;

    /* Free up the memory allocated for the older campaign */
    ReleaseCampaignData(&pcam_ctx->campaign);

    pcam_ctx->campaign = *candidate;
    /* Tree replacement must retain parsing bounds and acquisition/persistence state. */
    pcam_ctx->campaign.user_data = user_data;
    pcam_ctx->header = *header;
    pcam_ctx->seg_srvs_list = *seg_srvs_list;
    /* Clear only the local candidate's reference, not the allocated memory.
     * The global cache now owns the tree, so final candidate cleanup must not
     * free it. */
    candidate->cpgns_scripts = NULL;
    candidate->num_campaign_script = 0;
}

static BOOLEAN IsCampaignActive(void)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    BOOLEAN active = FALSE;
    STATUS status = NOT_OK;
    ULONG current_utc_time = 0;

    status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_utc_time);

    if ((OK == status) && (current_utc_time < pcam_ctx->header.expiration_date))
    {
        active = TRUE;
    }

    return active;
}

static STATUS CheckForPromoTextBlockAndCache(_in_ const UBYTE *binary_data_ptr, _in_out_ ULONG *current_offset)
{
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    STATUS status = NOT_OK;
    ULONG ptext_pyld_size = 0;
    ULONG payload_offset = 0;
    UBYTE *new_cache_ptr = NULL;
    PROMOTEXT *ptext = &pcam_ctx->promotext;
    PROMOTEXT_USER_DATA *user_data = &ptext->user_data;
    do{
        if ((NULL == binary_data_ptr) || (NULL == current_offset))
        {
            EPGE_ERROR_DBG(("CheckForPromoTextBlockAndCache: Invalid Input"));
            break;
        }
        user_data->promo_block_is_ready = FALSE;
        user_data->num_matched_promo_blocks = 0;
        if (*current_offset == pcam_ctx->campaign.user_data.binary_data_size)
        {
            if (NULL != user_data->promo_blob_cache_ptr)
            {
                APPBASE_Free((void **)&user_data->promo_blob_cache_ptr);
            }
            user_data->promo_blob_cache_size = 0;
            status = OK;
            break;
        }
        if ((*current_offset > pcam_ctx->campaign.user_data.binary_data_size) ||
            (PTEXT_PYLD_HEADER_SIZE > pcam_ctx->campaign.user_data.binary_data_size - *current_offset) ||
            (CAMPAIGN_DATA_FIELDS_PROMOTEXT != binary_data_ptr[*current_offset]))
        {
            EPGE_ERROR_DBG(("CheckForPromoTextBlockAndCache: insufficient header or invalid promo tag"));
            break;
        }
        APPBASE_GetLongFromByteArray((UBYTE *)&binary_data_ptr[*current_offset + ONE_BYTE], &ptext_pyld_size);
        payload_offset = *current_offset + PTEXT_PYLD_HEADER_SIZE;
        if ((0 == ptext_pyld_size) ||
            (ptext_pyld_size != pcam_ctx->campaign.user_data.binary_data_size - payload_offset))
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
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    ULONG offset = 0;
    ULONG payload_end = 0;
    USHORT promo_block_index = 0;
    UBYTE num_promo_blocks = 0;
    STATUS status = NOT_OK;
    CAMPAIGN_PROMO_BLOCK promo_block = {0};
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};
    PROMOTEXT *ptext = &pcam_ctx->promotext;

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
    CAMPAIGN_CONTEXT *pcam_ctx = CSCAMPAIGN_GET_CONTEXT();
    STATUS status = NOT_OK;
    USHORT text_index = 0;
    USHORT ltext_len = 0;
    UBYTE *localized_start_ptr = NULL;
    ULONG offset = 0;
    ISO639 lang_code = {0};

    PROMOTEXT *ptxt = &pcam_ctx->promotext;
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

