/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/

/*! \file ons_util.c
 *  \brief Utility functions of Other network service module defined here
 *
 *  \author
 *  \see
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "locator.h"
#include "service_common.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "xtv1_037.h"

    /* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apigui.h"
#include "apigfx.h"
#include "apisvm.h"
#include "apidld.h"
#include "apisienq.h"
#include "apidlddg.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apimodem.h"
#include "api_cmm.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

    /* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

    /* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

    /* Girgit */
#include "gimtypes.h"


    /* Application includes */
#include "appbase.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "blocked.h"
#include "appevent.h"
#include "stream.h"
#include "parental.h"
#include "videoguard.h"
#include "onsim.h"
#include "autofav.h"
#include "profile.h"

#include "system_common.h"
/* Service includes */
#include "dp_api.h"
#include "dp_common.h"
#include "dp_internal.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_log.h"
#include "service_db.h"
#include "servicequery.h"
#include "dbutil.h"
#include "service_onsdb.h"
#include "service_onsmapper.h"
#include "service_onsutil.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
#define PROFILE_ONS_MSG(x) ONS_MSG(x))
#else
#define PROFILE_ONS_MSG(x)
#endif

/* Starting Offset of the value '00' in the file name string 'FTA_3_SAT_00.bin'.
   Used to increment the file numbers to FTA_3_SAT_01.bin for multiple file
   mechanism.
   NOTE: This index has to be changed if the ffs file name is modified*/
#define ONS_FFS_FILE_NUMBER_START_OFFSET (10)

#define DECIMAL_BASE (10)
#define ONS_MODIFIED_SLOT_COUNT_MAX                 (0xffff)

#define ONS_FFS_MAX_FILE_SEQUENCE_NUMBER            (99)
#define ONS_MAX_TERRESTRIAL_MFN_DELIVERIES_DEFAULT  (1)
#define ONS_DELIVERY_THRESHOLD_TO_WRITE             (10)
#define ONS_CHECKSUM_MASK                           (0x7f)

#ifdef EPGE_MAX_NUM_OF_DELIVERY_PER_FILE
#define ONS_MAX_DELIVERY_BUCKET_SIZE        (EPGE_MAX_NUM_OF_DELIVERY_PER_FILE)
#else
#define ONS_MAX_DELIVERY_BUCKET_SIZE        (500)
#endif /* EPGE_MAX_NUM_OF_DELIVERY_PER_FILE */

/*Mask & shift values to determine the 'guard_trans_mode'
   present in the ONS_ISDBT_DELIVERY*/
#define DELIVERY_ISDBT_GUARD_INTERVAL_MASK  (0x03)
#define DELIVERY_ISDBT_GUARD_INTERVAL_SHIFT (0x02)
#define DELIVERY_ISDBT_TRANS_MODE_MASK      (0x03)

/*Converting ISTBT Frequency to Application Frequency*/
#define APP_FREQ(isdbt_freq) ((isdbt_freq/ONS_ISDBT_CONVERSION_FACTOR_DIV)* ONS_ISDBT_CONVERSION_FACTOR_MUL)

/*For Modulation Type QPSK or BPSK*/
#define MODULATION_TYPE(modulation)         (modulation & 0x03)

/* In EMD OFF image, the psuedo channnel number of 'FTA STORED' services are
added with BASE_ONS_OFFSET which is not in case of EMD ON. So resetting the
pseudo channel number as per EMD ON logic in both Service.db and NVRAM */
/* The below case should be executed only for EMD OFF to ON migration */
#define IS_ONS_PSEUDO_CHAN_NUM(BASE_ONS_OFFSET, CHANNEL_NUM) \
            ((((BASE_ONS_OFFSET + EPGE_MAX_OTHER_NETWORK_SERVICES_STORED) > CHANNEL_NUM)\
            && (BASE_ONS_OFFSET <= CHANNEL_NUM)) ? (CHANNEL_NUM - BASE_ONS_OFFSET) : -1)

/*******************************************************************************
 *                            Typedef enumerations                            *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/
typedef struct _GS_INFO_TAG_1_
{
    STORED_SERVICE              *ons;
    STORED_SERVICE_INFO_TAG_1   *ons_data_tag_1;
} GS_INFO_TAG_1;

typedef struct _GS_INFO_TAG_2_
{
    STORED_SERVICE              *ons;
    STORED_SERVICE_INFO_TAG_2   *ons_data_tag_2;
} GS_INFO_TAG_2;

typedef struct _GS_INFO_NVRAM_
{
    STORED_SERVICE              *ons;
    NVRAM_OTHER_NETWORK_SERVICE_INFO   *ons_service_info;
} GS_INFO_NVRAM;

#ifdef FEATURE_FFS
    /* Function pointer declarations for cache to tag and vice versa conversions */
    typedef STATUS (*FPTRConvertServiceTagToServiceCache)(STORED_SERVICE* ons,
                        UBYTE* service_data, USHORT start, USHORT count);
    typedef void   (*FPTRConvertServiceCacheToServiceTag)(STORED_SERVICE* ons,
                        USHORT start, USHORT count, UBYTE* service_data);
#endif /* FEATURE_FFS */

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
#ifdef FEATURE_FFS
static FPTRConvertServiceTagToServiceCache ConvertServiceTagToServiceCache = NULL;
static FPTRConvertServiceCacheToServiceTag ConvertServiceCacheToServiceTag = NULL;
#endif /* FEATURE_FFS */

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/
#if 0
static BOOLEAN IsValidServiceSlot(STORED_SERVICE* ons, USHORT slot);
#endif

#ifdef FEATURE_SATELLITE_SUPPORT
static DELIVERY_MATCH SatCompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static void SatConvertToStoredDelivery( DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info);

static void getOribitalPosAndDisecqMode(UBYTE satellite_id,
    USHORT* orbital_pos, DISEQC_MODE* disec_mode);

static void SatConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc, DISEQC_MODE* disec_mode, UBYTE* nw_info);

static void SatCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static STATUS  SatGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info);

static USHORT SatIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static USHORT SatDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static STATUS GetNvramIndexFromSatelliteId(UBYTE satellite_id,
    UBYTE* nw_info_index);

static UBYTE GetFECInnerFromDeliveryDesc(UBYTE FEC_inner);
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
static DELIVERY_MATCH CabCompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static void CabConvertToStoredDelivery( DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info);

static void CabConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc);

static void CabCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static STATUS CabGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info);

static USHORT CabIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static USHORT CabDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static void CabUpdateDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index,  DELIVERY_DESC *desc);
#endif /* FEATURE_CABLE_SUPPORT */

static void SatelliteUpdateDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, DELIVERY_DESC *desc);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static DELIVERY_MATCH TerCompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static DELIVERY_MATCH Ter2CompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static DELIVERY_MATCH IsdbtCompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static void TerConvertToStoredDelivery( DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info);

static void Ter2ConvertToStoredDelivery( DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info);

static void    IsdbtConvertToStoredDelivery( DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info);

static void TerConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc);

static void Ter2ConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc);

static void IsdbtConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc);

static void TerCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static void Ter2CopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static void IsdbtCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static STATUS TerGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info);

static STATUS Ter2GetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info);

static STATUS  IsdbtGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info);

static USHORT TerIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static USHORT Ter2IncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static USHORT  IsdbtIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static USHORT TerDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static USHORT Ter2DecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static USHORT  IsdbtDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static void TerRemoveEntry(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index);

static BOOLEAN IsTerrestrial(DELIVERY_TYPE delivery_type);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
#if 0 /* commented to disable warning as below function not used */
static void ConvertStoredFormatToNVRAMFormat(STORED_SERVICE_COMPONENTS* svc_comp,
    NVRAM_OTHER_NETWORK_SERVICE_INFO* nv_svc_info);
#endif /* commented to disable warning as below function not used */

static void ConvertStoredDeliveryToNVRAMDelivery(ONS_DELIVERY* delivery_info,
    EPG_DELIVERY_DESC* epg_desc, UBYTE* nw_info);

static UBYTE GetEPGDeliveryType(ONS_DELIVERY* delivery_info);

static UBYTE GetFECInnerFromEPGDeliveryDesc(ULONG desc_flags);

static void GetDeliveryCount(STORED_SERVICE* ons, DELIVERY_TYPE type,
    ULONG count_mask, USHORT* delivery_count, USHORT* delivery_size);

static USHORT GetMaxDeliveryBucketSize(DELIVERY_TYPE type,
        USHORT current_delivery_size, USHORT total_delivery_count);

static STATUS DeliveryIteratorGetDelivery(STORED_SERVICE *ons,
    DELIVERY_TYPE *iterator_delivery_type, DELIVERY_TYPE *cur_delivery_type,
    SHORT *delivery_index, ONS_DELIVERY *delivery_info);

//#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static USHORT SetDeliveryInfoAtFirstFreeSlot(STORED_SERVICE *ons,
    ONS_DELIVERY *desc, UBYTE flag);

static STATUS RemoveAndReplaceAdditionalDelivery(STORED_SERVICE *ons,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static void UpdateFirstDelivery(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index, ONS_DELIVERY* desc);

static void GetFreqMfnNextIndexFromBucket(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index, USHORT* next_index, ULONG* frequency);

static STATUS TerRemoveMfnDelivery(STORED_SERVICE *ons,
    ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index);

static void CopyNewDeliveryToFoundIndex(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index, ONS_DELIVERY delivery_info,
    USHORT mfn_count);

static void SetNextIndexInBucketIndex(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, USHORT next_index);

static void ProcessRemoveMfnDelivery(STORED_SERVICE* ons,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    DELIVERY_TYPE delivery_type);

static void SetUsageCountCheckSum(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static void SetFrequency(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index, ULONG frequency);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

static BOOLEAN IsSignalStronger(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index, ONS_DELIVERY delivery_info);

static BOOLEAN FindAndRemoveDelivery(STORED_SERVICE* ons,
    USHORT desc_index, ONS_DELIVERY* desc);
//#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

#ifdef FEATURE_FFS
static BOOLEAN GetAndResetModifiedInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static STATUS OpenDeliveryFile(ONS_DELIVERY_BUCKET* bucket, UBYTE* file_name,
        ULONG* file_id, BOOLEAN* is_new_file_created);

static STATUS ValidateBucketData(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET* bucket);

#ifdef FEATURE_SATELLITE_SUPPORT
static STATUS SatValidateBucketData(ONS_DELIVERY_BUCKET* bucket);
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
static STATUS CabValidateBucketData(ONS_DELIVERY_BUCKET* bucket);
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static STATUS TerValidateBucketData(ONS_DELIVERY_BUCKET* bucket);

static STATUS Ter2ValidateBucketData(ONS_DELIVERY_BUCKET* bucket);

static STATUS  IsdbtValidateBucketData(ONS_DELIVERY_BUCKET* bucket);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

static ULONG GetTagServiceSize(ONS_CONTENT_TAG content_tag);

static STATUS  FFSWriteDeliveryBucketHeader(STORED_SERVICE* ons,
    ONS_DELIVERY_BUCKET* bucket, ULONG file_id);

static void ResetAllModifiedInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

static void GetNextDeliveryFileName(DELIVERY_TYPE delivery_type,
    UBYTE* file_name);

static STATUS  FFSReadDeliveryCache(STORED_SERVICE* ons,
    DELIVERY_TYPE delivery_type);

static STATUS  FFSWriteServiceCacheSlots(STORED_SERVICE* ons, ULONG file_id,
    ULONG modified_slot_count, USHORT* modified_slots);

static STATUS  FFSWriteServiceCache(STORED_SERVICE* ons, ULONG file_id);

static STATUS FFSReadServiceCache(STORED_SERVICE* ons, ULONG file_id);

#if 0
static void EstablishPreviousLinks(STORED_SERVICE* ons);
#endif

static USHORT  GetModifiedListThreshold(void);

static STATUS  FFSWriteDeliveryCache(STORED_SERVICE* ons);

static STATUS  FFSWriteDeliverySlot(ONS_DELIVERY_BUCKET* bucket,
        USHORT delivery_index, ULONG file_id);

static STATUS  FFSWriteDeliveryBucket(STORED_SERVICE* ons,
    ONS_DELIVERY_BUCKET* bucket, ULONG file_id);

static void ConvertServiceCacheToServiceTag1(STORED_SERVICE* ons,
    USHORT start, USHORT count, UBYTE* service_data);

static void    ConvertServiceCacheToServiceTag2(STORED_SERVICE* ons,
    USHORT start, USHORT count, UBYTE* service_data);

static STATUS  ConvertServiceTag1ToServiceCache(STORED_SERVICE* ons,
    UBYTE* service_data, USHORT start, USHORT count);

static STATUS  ConvertServiceTag2ToServiceCache(STORED_SERVICE* ons,
    UBYTE* service_data, USHORT start, USHORT count);

#endif /* FEATURE_FFS */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
static DELIVERY_MATCH
    AtsctCompareDelivery(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index, ONS_DELIVERY* desc);
static void
    AtsctConvertToEPGDelivery(ONS_DELIVERY* delivery_info, DELIVERY_DESC* desc);
static void
    AtsctConvertToStoredDelivery(DELIVERY_DESC_INFO* desc_info, ONS_DELIVERY* delivery_info);
static void
    AtsctCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
                    ONS_DELIVERY* desc);
static USHORT
    AtsctDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index);
static STATUS
    AtsctGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
                ONS_DELIVERY* delivery_info);
static USHORT
    AtsctIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index);
static STATUS
    AtsctValidateBucketData(ONS_DELIVERY_BUCKET* bucket);
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

static STATUS UpdateFavServiceRecord (SERVICE_CHANNEL_NUM pseudo_ch,
        USHORT buffer_index,  NVRAM_FAVORITE_CHANNEL  *favourite_service_list, BOOLEAN *is_fav_list_acquired);

static STATUS UpdateBlkServiceRecord (SERVICE_CHANNEL_NUM pseudo_ch,
        USHORT buffer_index,  NVRAM_BLOCKED_CHANNEL  *blocked_service_list, BOOLEAN *is_blk_list_acquired);

static int32_t DbServiceInfoNvram(DBS_SERVICE_INFO  *service_info, void *user_info);
static STATUS FillNvramStorageData(STORED_SERVICE* ons, NVRAM_OTHER_NETWORK_SERVICE_INFO* nv_buffer);

/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/

STATUS ONSUTIL_GetEPGServiceInfoFromONSInfo(ONS_SERVICE_INFO *ons_info,
    EPG_SERVICE_INFO *serv_info, USHORT slot)
{
    *serv_info = ons_info->epg_svc_info;
    serv_info->serv_locator.loc_type    = LOCATOR_TYPE_DVB_SERVICE;
    serv_info->serv_locator.extra_info.cache_info.cache_type =
        LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
    serv_info->serv_locator.extra_info.cache_info.cache_index = slot;

    return OK;
}

STATUS ONSUTIL_InitializeStorage(STORED_SERVICE *ons)
{
    STATUS      status      = ERROR;
#ifdef FEATURE_FFS
    FFS_ERROR   ffs_status  = FFS_ERR_OK;
    ULONG       file_id     = 0;
#endif /* FEATURE_FFS */
    OTHER_NETWORK_SERVICES_STORAGE_TYPE storage_type =
        CLIENT_GetOtherNetworkServicesStorage();

    DBS_DECLARE_FUNCTION("ONSUTIL_InitializeStorage");
    DBS_LOG_FN_ENTRY();

    /* Initialize Other Network Storage Resources */
    if (storage_type == OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH)
    {
        /* Mapper already completed */
#ifdef FEATURE_FFS
        /* Storage is flash - Check if need to run mapper for flash or NVRAM old data */
        DBS_LOG_INFO3(("ONSUTIL_InitializeStorage: "
            "Storage is Flash - Num of Service to persist[%d]",
            EPGE_MAX_OTHER_NETWORK_SERVICES_STORED));

        ffs_status = STORAGE_API_GetFile((UBYTE*)ONS_FFS_SERVICE_INFO_FILE_NAME,
            O_RDONLY, 0, FALSE, &file_id);

        if (ffs_status == FFS_ERR_OK)
        {
            /* File Already Present */
            DBS_LOG_INFO3(("ONSUTIL_InitializeStorage: File [%s] Alread present",
                ONS_FFS_SERVICE_INFO_FILE_NAME));

            STORAGE_API_CloseFile(file_id);
            status = OK;
        }
        else
        {
            /* File was not created - It should have been created while
               mapper check have been performed */
            status = ERROR;
        }
#else
        DBS_LOG_ERROR(("ONSUTIL_InitializeStorage: FEATURE_FFS not enabled"));
#endif /* FEATURE_FFS */
    }
    else if (storage_type == OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM)
    {
        status = OK;
        DBS_LOG_INFO3(("ONSUTIL_InitializeStorage: "
            "Storage is NVRAM - Num of Service to persist[%d]",
            EPGE_NV_MAX_OTHER_NETWORK_SERVICES));

        if (EPGE_NV_MAX_OTHER_NETWORK_SERVICES != EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
        {
            DBS_LOG_INFO3(("ONSUTIL_InitializeStorage: EPGE_NV_MAX..[%d]"
                "EPGE_MAX..[%d] - Both values should match",
                EPGE_NV_MAX_OTHER_NETWORK_SERVICES,
                EPGE_MAX_OTHER_NETWORK_SERVICES_STORED));
        }
    }
    else
    {
        status = ERROR;
        DBS_LOG_ERROR(("ONSUTIL_InitializeStorage: "
            "Other Netwok Storage Not Initialised"));
        ONSDB_ASSERT;
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static int32_t DbServiceInfoNvram(DBS_SERVICE_INFO  *service_info, void *user_info)
{
    int32_t status = SQLITE_OK;
    GS_INFO_NVRAM *gs_info = NULL;
    ONS_DELIVERY ons_delivery = {0};
    USHORT buffer_index = 0;

    DBS_DECLARE_FUNCTION("DbServiceInfoNvram");

    gs_info = (GS_INFO_NVRAM*)user_info;
    buffer_index = gs_info->ons->header->num_services_stored;

     gs_info->ons_service_info[buffer_index].serv_ref = service_info->serv_ref;
     gs_info->ons_service_info[buffer_index].serv_type = service_info->serv_type;

    ons_delivery.type = DELIVERY_TYPE_SATELLITE;
    ons_delivery.ts_id = gs_info->ons->delivery_bucket_list[DELIVERY_TYPE_SATELLITE]->list.sat[service_info->descriptor_index].ts_id;
    ons_delivery.network_id = gs_info->ons->delivery_bucket_list[DELIVERY_TYPE_SATELLITE]->list.sat[service_info->descriptor_index].network_id;
    ons_delivery.delivery.sat = gs_info->ons->delivery_bucket_list[DELIVERY_TYPE_SATELLITE]->list.sat[service_info->descriptor_index];

    ConvertStoredDeliveryToNVRAMDelivery(&ons_delivery, &gs_info->ons_service_info[buffer_index].desc, &gs_info->ons_service_info[buffer_index].network_info_index);

    /* Fill in the Service Name in Stored Service*/
    APIStrnCpy((UBYTE *)(gs_info->ons_service_info[buffer_index].serv_name),
        (const UBYTE *)(service_info->service_name),
        EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);

    if ((service_info->system_flags & BIT_FREE_CA_MODE) > 0)
    {
        gs_info->ons_service_info[buffer_index].free_ca_mode = STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK;
    }
    gs_info->ons_service_info[buffer_index].free_ca_mode |= ((gs_info->ons->delivery_bucket_list[DELIVERY_TYPE_SATELLITE]->list.sat[service_info->descriptor_index].flag &
                                    DELIVERY_SAT_ROLL_OFF_FACTOR_MASK) >> 2);

    /* Calculate Checksum for NVRAM services Separately */
    gs_info->ons_service_info[buffer_index]._inuse_and_checksum = 0x80;
    gs_info->ons_service_info[buffer_index]._inuse_and_checksum |= STORAGE_API_CheckSum(&gs_info->ons_service_info[buffer_index], sizeof(NVRAM_OTHER_NETWORK_SERVICE_INFO));

    ++ gs_info->ons->header->num_services_stored;

    return status;
}

static STATUS FillNvramStorageData(STORED_SERVICE* ons, NVRAM_OTHER_NETWORK_SERVICE_INFO* nv_buffer)
{
    STATUS status = OK;
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};
    GS_INFO_NVRAM gs_info = {0};

    DBS_DECLARE_FUNCTION("FillNvramStorageData");

    ons->header->num_services_stored = 0;
    gs_info.ons = ons;
    gs_info.ons_service_info = nv_buffer;

    filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
    filter.flags_which_set = BIT_IN_3RD_PARTY_PERSIST_SERVICE;

    DBS_DB_GetServiceInfoCb(&filter, DbServiceInfoNvram, (void *)&gs_info);

    return status;
}

STATUS ONSUTIL_NVRAMWriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
    USHORT* modified_slots)
{
    STATUS                              status          = ERROR;
    ULONG                               nv_buffer_size  = 0;
    NVRAM_OTHER_NETWORK_SERVICE_INFO    *nv_buffer      = NULL;
    ULONG                               svc_index       = 0;
    USHORT                              slot            = 0;
    STORED_SERVICE_COMPONENTS           svc_comp        = {{0}};
    ULONG   max_other_network_service = EPGE_NV_MAX_OTHER_NETWORK_SERVICES;

    DBS_DECLARE_FUNCTION("ONSUTIL_NVRAMWriteCache");

    nv_buffer_size = (sizeof(NVRAM_OTHER_NETWORK_SERVICE_INFO) *
        EPGE_NV_MAX_OTHER_NETWORK_SERVICES);

    nv_buffer = (NVRAM_OTHER_NETWORK_SERVICE_INFO*)DP_Malloc(nv_buffer_size);

    if (nv_buffer != NULL)
    {
        memset(nv_buffer, 0, nv_buffer_size);

        status = FillNvramStorageData(ons, nv_buffer);

        if ((status == OK) || (ons->header->num_services_stored == 0))
        {
            status = STORAGE_API_PutOtherNetworkServiceInfo(nv_buffer);

            if (status != OK)
            {
                DBS_LOG_ERROR(("ONSUTIL_NVRAMWriteCache: Failed to write other "
                    "network service info - status[%d]", status));
            }
        }

        DP_Free(nv_buffer);
    }
    else
    {
        DBS_LOG_ERROR(("ONSUTIL_NVRAMWriteCache: Unable to allocate memory - "
            "nv_buffer_size[%d]", nv_buffer_size));
    }

    return status;
}

STATUS ONSUTIL_ConvertEPGFormatToStoredFormat(ONS_SERVICE_INFO* ons_info,
    STORED_SERVICE_COMPONENTS* svc_comp)
{
    EPG_SERVICE_INFO *epg_info = NULL;
    DVB_SERVICE_GENRE_INFO *svc_genre_info = {0};
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_MAX;
    STATUS status = ERROR;
    USHORT genre_index = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_ConvertEPGFormatToStoredFormat");
    DBS_LOG_FN_ENTRY();

    svc_comp->svc_info.genre_type = 0;
    epg_info = &ons_info->epg_svc_info;
    svc_genre_info = &ons_info->epg_svc_info.service_genre;

    delivery_type = ONSUTIL_GetStoredDeliveryType(ons_info->desc_info.desc.tag);
    if (delivery_type < DELIVERY_TYPE_MAX)
    {
        status = OK;

        /* Convert the Delivery Descriptor first */
        ONSUTIL_ConvertToStoredDelivery(delivery_type, &ons_info->desc_info,
            &svc_comp->delivery_info);

        /* Convert the service information after delivery descriptor */
        svc_comp->svc_info.serv_type = epg_info->serv_type;
        svc_comp->svc_info.flag_delivery_type = 0;

        if (0 != epg_info->serv_info.free_ca_mode)
        {
            svc_comp->svc_info.flag_delivery_type |=
                STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK;
        }

        if (0 != epg_info->serv_info.eitpf_flag)
        {
            svc_comp->svc_info.flag_delivery_type |=
                STORED_SERVICE_INFO_FLAG_EIT_PF_MASK;
        }

        if (epg_info->serv_info.eitsc_flag != 0)
        {
            svc_comp->svc_info.flag_delivery_type |=
                STORED_SERVICE_INFO_FLAG_EIT_SC_MASK;
        }

        svc_comp->svc_info.flag_delivery_type |=
            svc_comp->delivery_info.type & STORED_SERVICE_INFO_FLAG_DELIVERY_MASK;

        svc_comp->svc_info.service_id = epg_info->serv_locator.loc.srv_ref.service_id;
        /* delivery index will not be added here -
           Has to be added after the service is added in the stored list */

        /* Fill in the Service Name in Stored Service*/
        APIStrnCpy((UBYTE *)(svc_comp->svc_info.serv_name),
                   (const UBYTE *)(ons_info->short_name),
                   EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);


        svc_comp->svc_info.pseudo_ch_number = epg_info->pseudo_ch;

        for (genre_index = 0; genre_index < svc_genre_info->genre_list_size;
            genre_index++)
        {
            if (((svc_genre_info->genre_list[genre_index] > 0)&&
                (svc_genre_info->genre_list[genre_index] <= SERV_GENRE_TYPE_FIFTEEN))||
                (svc_genre_info->genre_list[genre_index] == SERV_GENRE_TYPE_SIXTEEN))
            {
                if (svc_genre_info->genre_list[genre_index] != SERV_GENRE_TYPE_SIXTEEN)
                {
                    svc_comp->svc_info.genre_type |=
                        ((UBYTE)ONS_GENRE_MASK<<(svc_genre_info->genre_list[genre_index]-1));
                }
                else
                {
                    svc_comp->svc_info.genre_type |=
                        ((UBYTE)ONS_GENRE_MASK<<BYTES_SERVICE_GENRE_LEN);
                }
            }
            else
            {
                DBS_LOG_ERROR(("ONSUTIL_ConvertEPGFormatToStoredFormat:: "
                    "invalid type[%d]",svc_genre_info->genre_list[genre_index]));
            }
        }
        svc_comp->svc_info.record_replay_info = ons_info->xtv_record_replay_info;
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSUTIL_ConvertStoredFormatToEPGFormat(STORED_SERVICE_COMPONENTS* svc_comp,
    ONS_SERVICE_INFO* epg_svc_info)
{
    STATUS status = OK;
    USHORT len_index = 0;
    USHORT genre_index = 0;
    USHORT max_genre_len = BYTES_SERVICE_GENRE_LEN;
    USHORT genre_type = 0;
    EPG_SERVICE_INFO *epg_info = NULL;

    genre_type = svc_comp->svc_info.genre_type;

    /* Fill in the Service Reference and other service information in Stored Service*/
    epg_info = &epg_svc_info->epg_svc_info;
    epg_info->serv_type = svc_comp->svc_info.serv_type;

    if ((svc_comp->svc_info.flag_delivery_type & STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK)
        == STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK)
         epg_info->serv_info.free_ca_mode = 0x1;

    if ((svc_comp->svc_info.flag_delivery_type & STORED_SERVICE_INFO_FLAG_EIT_PF_MASK)
        == STORED_SERVICE_INFO_FLAG_EIT_PF_MASK)
        epg_info->serv_info.eitpf_flag = 0x1;

    if ((svc_comp->svc_info.flag_delivery_type & STORED_SERVICE_INFO_FLAG_EIT_SC_MASK)
        == STORED_SERVICE_INFO_FLAG_EIT_SC_MASK)
        epg_info->serv_info.eitsc_flag = 0x1;

    epg_info->serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    epg_info->serv_locator.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
    epg_info->serv_locator.loc.srv_ref.service_id = svc_comp->svc_info.service_id;
    epg_info->serv_locator.loc.srv_ref.transport_stream_id =
                                                    svc_comp->delivery_info.ts_id;
    epg_info->serv_locator.loc.srv_ref.original_network_id =
                                                svc_comp->delivery_info.network_id;

    ONSUTIL_ConvertToEPGDelivery(&svc_comp->delivery_info,
        &epg_svc_info->desc_info.desc, &epg_svc_info->desc_info.disec_mode,
        &epg_svc_info->desc_info.satellite_id);

    /* Fill in the Service Name in Stored Service*/
    APIStrnCpy((UBYTE *)(epg_svc_info->short_name),
        (const UBYTE *)(svc_comp->svc_info.serv_name),
        EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);

    for (len_index = 0, genre_index = 0; len_index <= max_genre_len; len_index++)
    {
        if ((genre_type>>len_index) & ONS_GENRE_MASK)
        {
            if (len_index != BYTES_SERVICE_GENRE_LEN)
            {
                epg_info->service_genre.genre_list[genre_index++] =
                    (ULONG)len_index+1;
            }
            else
            {
                epg_info->service_genre.genre_list[genre_index++] =
                    SERV_GENRE_TYPE_SIXTEEN;
            }
        }
    }
    epg_info->service_genre.genre_list_size = genre_index;
    epg_svc_info->xtv_record_replay_info = svc_comp->svc_info.record_replay_info;

    return status;
}

STATUS ONSUTIL_ValidateServiceCacheWithDeliveryCache(STORED_SERVICE* ons)
{
    STATUS                  status          =   OK;
#if 0
    USHORT                  slot            =   0;
    USHORT                  count           =   0;
    USHORT                  bucket_index    =   0;
    USHORT                  usage_cout      =   0;
    DELIVERY_TYPE           delivery_type   =   DELIVERY_TYPE_MAX;
    ONS_DELIVERY_BUCKET    *bucket         =   NULL;

    DBS_DECLARE_FUNCTION("ONSUTIL_ValidateServiceCacheWithDeliveryCache");

    slot = ons->header->first_service_slot;

    while (count < ons->header->num_services_stored)
    {
        delivery_type =
            ONS_DELIVERY_TYPE(ons->service_info[slot].flag_delivery_type);
        if (delivery_type < DELIVERY_TYPE_MAX)
        {
            bucket = ONSUTIL_FindDeliveryBucketForSlot(ons,
                ons->service_info[slot].delivery_list_index,
                delivery_type, &bucket_index);

            if (bucket != NULL)
            {
                usage_cout = ONSUTIL_GetUsageCount(bucket, bucket_index);
            }
        }
        if ((delivery_type >= DELIVERY_TYPE_MAX) || (bucket == NULL) ||
            (usage_cout == 0))
        {
            /* Failing any of the above condition results in the mismatch
               as we are checking only for the valid service slots */
            status = ONS_ERROR_CACHE_MISMATCH;
            break;
        }

        slot = ons->service_info[slot].next_service;
        if (slot == ONS_INVALID_SLOT_ID)
        {
            break;
        }
        count++;
    }

    DBS_LOG_INFO3(("ONSUTIL_ValidateServiceCacheWithDeliveryCache: status[%d]",
        status));
#endif
    return status;
}

STATUS ONSUTIL_ValidateServiceHeaderCacheWithServiceCache(STORED_SERVICE* ons)
{
    STATUS status = OK;
#if 0
    USHORT last_used_next;

    DBS_DECLARE_FUNCTION("ONSUTIL_ValidateServiceHeaderCacheWithServiceCache");
    if (TRUE == IsValidServiceSlot(ons, ons->header->last_used_slot))
    {
        last_used_next = ons->service_info[ons->header->last_used_slot].next_service;

        DBS_LOG_INFO3(("ONSUTIL_ValidateServiceHeaderCacheWithServiceCache: "
            "Last_used_next[%d] DeliveryTypeFlag[%d]", last_used_next,
            ons->service_info[last_used_next].flag_delivery_type));

        if (ons->service_info[last_used_next].flag_delivery_type !=
                                                        DELIVERY_TYPE_INVALID)
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    DBS_LOG_INFO3(("ONSUTIL_ValidateServiceHeaderCacheWithServiceCache: "
        "status[%d]", status));
#endif
    return status;
}

STATUS ONSUTIL_RunDisasterRecovery(STORED_SERVICE* ons)
{
    STATUS status = OK;
#if 0
    USHORT count = 0;
    USHORT  prev_slot = ONS_INVALID_SLOT_ID;
    USHORT  next_slot = 0;
    STORED_SERVICE_HEADER *new_header = NULL;
    STORED_SERVICE_HEADER *stored_header = NULL;
    STORED_SERVICE_INFO *new_service_info = NULL;
    STORED_SERVICE_INFO *stored_service_info = NULL;

    DBS_DECLARE_FUNCTION("ONSUTIL_RunDisasterRecovery");
    DBS_LOG_FN_ENTRY();

    new_header = (STORED_SERVICE_HEADER *)DP_Malloc(sizeof(STORED_SERVICE_HEADER));
    new_service_info = (STORED_SERVICE_INFO *)DP_Malloc(
        sizeof(STORED_SERVICE_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED);

    if (NULL != new_header && NULL != new_service_info)
    {
        memset(new_header, 0, sizeof(STORED_SERVICE_HEADER));
        memset(new_service_info, 0,
            sizeof(STORED_SERVICE_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED);

        stored_header = ons->header;
        stored_service_info = ons->service_info;

        /* Copy header info and reset required field */
        memcpy(new_header, stored_header, sizeof(STORED_SERVICE_HEADER));

        new_header->num_services_stored = 0;
        new_header->first_service_slot = ONS_INVALID_SLOT_ID;

        DBS_LOG_INFO3(("<Stored header Info> LastUsedSlot[%d] LastFreeSlot[%d] "
            "NumSer[%d]", stored_header->last_used_slot,
            stored_header->last_free_slot, stored_header->num_services_stored));

        for (count = 0; count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED; ++count)
        {
            if (TRUE == IsValidServiceSlot(ons, count))
            {
                /*copy the data from stored list into new buffer */
                memcpy(&new_service_info[next_slot], &stored_service_info[count],
                        sizeof(STORED_SERVICE_INFO));

                /*
                 * Need to reset the channel number with default values. Otherwise
                 * reorder will not happend at BAT updates.
                 */
                new_service_info[next_slot].pseudo_ch_number =
                                            INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
                if (new_header->first_service_slot == ONS_INVALID_SLOT_ID)
                {
                    new_header->first_service_slot = next_slot;
                }
                /* linked list */
                new_service_info[next_slot].prev_service = prev_slot;
                new_service_info[next_slot].next_service = next_slot + 1;
                prev_slot = next_slot;
                next_slot += 1;
                new_header->num_services_stored += 1;
            }
        }

        next_slot = new_header->num_services_stored;
        prev_slot = next_slot - 1;
        new_header->last_used_slot = prev_slot;

        while (next_slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
        {
            new_service_info[next_slot].pseudo_ch_number =
                INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
            new_service_info[next_slot].flag_delivery_type = DELIVERY_TYPE_INVALID;

            new_service_info[next_slot].prev_service = prev_slot;
            new_service_info[next_slot].next_service = next_slot + 1;
            prev_slot = next_slot;
            next_slot += 1;
        }

        new_header->last_free_slot = (EPGE_MAX_OTHER_NETWORK_SERVICES_STORED - 1);
        new_service_info[new_header->last_free_slot].next_service =
                                                            ONS_INVALID_SLOT_ID;

        DBS_LOG_INFO3(("<Stored header Info> LastUsedSlot[%d] LastFreeSlot[%d] "
            "NumSer[%d]", new_header->last_used_slot, new_header->last_free_slot,
            new_header->num_services_stored));

        /* copy update header info */
        memcpy(stored_header, new_header, sizeof(STORED_SERVICE_HEADER));

        /* copy update service info */
        memcpy(stored_service_info, new_service_info,
            (sizeof(STORED_SERVICE_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED));

        /* update into flash memory */
        status = ONSDB_WriteCache(ons, EPGE_MAX_OTHER_NETWORK_SERVICES_STORED,
                    NULL);

        DP_Free(new_header);
        DP_Free(new_service_info);
    }
    else
    {
        status = ERROR;
        DBS_LOG_WARN(("<MEM_ALLOC_FAILED>"));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
#endif
    return status;
}

STATUS ONSUTIL_ValidateModifiedTime(STORED_SERVICE* ons)
{
    STATUS          status                      =   OK;
    ULONG           max_delivery_modified_time  =   0;
    DELIVERY_TYPE   delivery_type               =   DELIVERY_TYPE_SATELLITE;
    ONS_DELIVERY_BUCKET* bucket    =   NULL;

    DBS_DECLARE_FUNCTION("ONSUTIL_ValidateModifiedTime");
    DBS_LOG_FN_ENTRY();

    /* Get the recently modified bucket time */
    while (delivery_type < DELIVERY_TYPE_MAX)
    {
        bucket = ons->delivery_bucket_list[delivery_type];
        while (bucket != NULL)
        {
            if (bucket->modified_time > max_delivery_modified_time)
            {
                max_delivery_modified_time = bucket->modified_time;
            }
            bucket = bucket->next_bucket;
        }

        delivery_type++;
    }

    /* As the service info header will be written at the end of all data, the
       modified time of the service info header should be greater than or
       equal to recenlty modified bucket time - else it is considered as
       data corruption and the cache will be reset */
    if (max_delivery_modified_time > ons->header->modified_time)
    {
        DBS_LOG_WARN(("ONSUTIL_ValidateModifiedTime: Modified Time did not "
            "match - Error in writing"));
        status = ONS_ERROR_DATA_CORRUPTED;
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

void ONSUTIL_GetModifiedTime(STORED_SERVICE *ons, ULONG *modified_time)
{
    STATUS status = ERROR;
    NDS_TIME nds_time = {0};
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_SATELLITE;
    ONS_DELIVERY_BUCKET *bucket = NULL;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetModifiedTime");
    DBS_LOG_FN_ENTRY();

    status = APIGetUtcNdsCurrentTime(&nds_time);
    if (status == OK)
    {
        /* RTC is initialised succesfully */
        APINdsTimeToAnsiTimeType(&nds_time, modified_time);
        DBS_LOG_INFO3(("ONSUTIL_GetModifiedTime: RTC Initialized "
            "Successfully[Ox%x]", *modified_time));

        while (delivery_type < DELIVERY_TYPE_MAX)
        {
            bucket = ons->delivery_bucket_list[delivery_type];
            while (bucket != NULL)
            {
                if (bucket->modified_time > *modified_time)
                {
                    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
                    DBS_LOG_INFO3(("ONSUTIL_GetModifiedTime: "
                        "Delivery time stamp is more than current time."));
                }
                bucket = bucket->next_bucket;
            }
            delivery_type++;
        }
    }
    else
    {
        /* TDT is not acquired, CORE RTC is initialized
           Get the current service cache time (ideally it can be 0 or it
           will be max time in the cache (both in service and delivery)
           So increment the service cache time by 1 and use it as new
           modified time */
        *modified_time = ons->header->modified_time;
        *modified_time = *modified_time + 1;
        DBS_LOG_INFO3(("ONSUTIL_GetModifiedTime: TDT Not Acquired[Ox%x]",
            *modified_time));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

DELIVERY_MATCH ONSUTIL_CompareDelivery(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,ONS_DELIVERY* desc)
{
    DELIVERY_MATCH compare_result = DELIVERY_MATCH_NONE;

    DBS_DECLARE_FUNCTION("ONSUTIL_CompareDelivery");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSUTIL_CompareDelivery: Delivery type[%d]", delivery_type));

    switch (delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            compare_result = SatCompareDelivery(bucket, bucket_index, desc);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            compare_result = CabCompareDelivery(bucket, bucket_index, desc);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            compare_result = TerCompareDelivery(bucket, bucket_index, desc);
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            compare_result = Ter2CompareDelivery(bucket, bucket_index, desc);
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            compare_result = IsdbtCompareDelivery(bucket, bucket_index, desc);
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            compare_result = AtsctCompareDelivery(bucket, bucket_index, desc);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_CompareDelivery: Delivery Type[%d] is not "
                "supported", delivery_type));

            break;
    }
    DBS_LOG_INFO3(("ONSUTIL_CompareDelivery: returns[%d]", compare_result));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return compare_result;
}

#if 0
STATUS ONSUTIL_GetStoredServiceAtSlot(STORED_SERVICE* ons, USHORT slot,
        STORED_SERVICE_COMPONENTS* svc_comp)
{
    STATUS          status          = ERROR;
    DELIVERY_TYPE   delivery_type   = DELIVERY_TYPE_MAX;

    if ((ons != NULL) && (svc_comp != NULL))
    {
        delivery_type = ONS_DELIVERY_TYPE(ons->service_info[slot].flag_delivery_type);
        if (delivery_type < DELIVERY_TYPE_MAX)
        {
            svc_comp->svc_info = ons->service_info[slot];
            status = ONSUTIL_GetStoredDeliveryAtSlot(ons,
                svc_comp->svc_info.delivery_list_index, delivery_type,
                &svc_comp->delivery_info);

            if (status == OK)
            {
                /* Service reference is most commonly used
                   Since it is spread accross two structures, duplicating it will
                   reduce code complexity */
                svc_comp->srv_ref.service_id = svc_comp->svc_info.service_id;
                svc_comp->srv_ref.transport_stream_id = svc_comp->delivery_info.ts_id;
                svc_comp->srv_ref.original_network_id =
                    svc_comp->delivery_info.network_id;
            }
        }
    }

    return status;
}
#endif

void ONSUTIL_ConvertToStoredDelivery(DELIVERY_TYPE delivery_type,
    DELIVERY_DESC_INFO* desc_info, ONS_DELIVERY* delivery_info)
{
    DBS_DECLARE_FUNCTION("ONSUTIL_ConvertToStoredDelivery");
    DBS_LOG_FN_ENTRY();

    switch (delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            SatConvertToStoredDelivery(desc_info, delivery_info);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            CabConvertToStoredDelivery(desc_info, delivery_info);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            TerConvertToStoredDelivery(desc_info, delivery_info);
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            Ter2ConvertToStoredDelivery(desc_info, delivery_info);
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            IsdbtConvertToStoredDelivery(desc_info, delivery_info);
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            AtsctConvertToStoredDelivery(desc_info, delivery_info);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_CompareDelivery: "
                "Delivery Type[%d] is not supported", delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

void ONSUTIL_CopyDeliveryToBucket(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    ONS_DELIVERY* desc)
{
    DBS_DECLARE_FUNCTION("ONSUTIL_CopyDeliveryToBucket");
    DBS_LOG_FN_ENTRY();

    switch (delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            SatCopyDeliveryToBucket(bucket, bucket_index, desc);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            CabCopyDeliveryToBucket(bucket, bucket_index, desc);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            TerCopyDeliveryToBucket(bucket, bucket_index, desc);
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            Ter2CopyDeliveryToBucket(bucket, bucket_index, desc);
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            IsdbtCopyDeliveryToBucket(bucket, bucket_index, desc);
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            AtsctCopyDeliveryToBucket(bucket, bucket_index, desc);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_CopyDeliveryToBucket: Delivery Type[%d] "
                "is not supported", delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

USHORT ONSUTIL_GetTotalDeliveryCount(STORED_SERVICE* ons, ULONG count_mask)
{
    USHORT                  delivery_count          =   0;
    USHORT                  delivery_size           =   0;
    DELIVERY_TYPE           delivery_type           =   DELIVERY_TYPE_SATELLITE;
    USHORT                  total_delivery_count    =   0;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetTotalDeliveryCount");
    DBS_LOG_FN_ENTRY();

    for (delivery_type = DELIVERY_TYPE_SATELLITE; delivery_type < DELIVERY_TYPE_MAX;
        delivery_type++)
    {
        GetDeliveryCount(ons, delivery_type, count_mask, &delivery_count,
            &delivery_size);
        total_delivery_count += delivery_count;
    }
    DBS_LOG_INFO3(("ONSUTIL_GetTotalDeliveryCount: "
        "Total Delivery Descriptors present is [%d]", total_delivery_count));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return total_delivery_count;
}

ONS_DELIVERY_BUCKET* ONSUTIL_AllocateDeliveryBucket(STORED_SERVICE* ons,
    DELIVERY_TYPE type)
{
    ONS_DELIVERY_BUCKET*   bucket_mem              =   NULL;
    ULONG                   size                    =   0;
    USHORT                  delivery_count          =   0;
    USHORT                  delivery_size           =   0;
    USHORT                  max_bucket_count        =   0;
    USHORT                  total_delivery          =   0;

    DBS_DECLARE_FUNCTION("ONSUTIL_AllocateDeliveryBucket");
    DBS_LOG_FN_ENTRY();

    /* Use this API for all bucket mallocs - useful in tracking */
    GetDeliveryCount(ons, type, MASK_DELIVERY_COUNT_ALL, &delivery_count,
        &delivery_size);
    DBS_LOG_INFO3(("ONSUTIL_AllocateDeliveryBucket: Delivery Type[%d] "
        "Delivery Count[%d] Delivery Size[%d]", type,
        delivery_count, delivery_size));

    if (delivery_count != delivery_size)
    {
        DBS_LOG_ERROR(("ONSUTIL_AllocateDeliveryBucket: Holes present in the "
            "delivery list which are not filled !!!!!!!!! total delivery count[%d]"
            " total deliery bucket size[%d]", delivery_count, delivery_size));
    }
    else
    {
        total_delivery = ONSUTIL_GetTotalDeliveryCount(ons,
                            MASK_DELIVERY_COUNT_ALL);
        max_bucket_count = GetMaxDeliveryBucketSize(type, delivery_size,
                                total_delivery);
        DBS_LOG_INFO3(("ONSUTIL_AllocateDeliveryBucket: Max Bucket Size for "
            "delivery type[%d] is [%d]", type, max_bucket_count));

        if (max_bucket_count > 0)
        {
            switch (type)
            {
                case DELIVERY_TYPE_SATELLITE:
                {
                    size = sizeof(ONS_DELIVERY_BUCKET) +
                        max_bucket_count * sizeof(ONS_SATELLITE_DELIVERY);
                    break;
                }

                case DELIVERY_TYPE_CABLE:
                {
                    size = sizeof(ONS_DELIVERY_BUCKET) +
                        max_bucket_count * sizeof(ONS_CABLE_DELIVERY);
                    break;
                }

#ifdef FEATURE_TERRESTRIAL_SUPPORT
                case DELIVERY_TYPE_TERRESTRIAL:
                {
                    size = sizeof(ONS_DELIVERY_BUCKET) +
                        max_bucket_count * sizeof(ONS_TERRESTRIAL_DELIVERY);
                    break;
                }

                case DELIVERY_TYPE_TERRESTRIAL2:
                {
                    size = sizeof(ONS_DELIVERY_BUCKET) +
                        max_bucket_count * sizeof(ONS_TERRESTRIAL2_DELIVERY);
                    break;
                }

                case DELIVERY_TYPE_ISDB_TERRESTRIAL:
                {
                    size = sizeof(ONS_DELIVERY_BUCKET) +
                        max_bucket_count * sizeof(ONS_ISDBT_DELIVERY);
                    break;
                }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
                case DELIVERY_TYPE_ATSC_TERRESTRIAL:
                {
                    size = sizeof(ONS_DELIVERY_BUCKET) +
                        max_bucket_count * sizeof(ONS_ATSCT_DELIVERY);
                    break;
                }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

                default:
                    DBS_LOG_ERROR(("ONSUTIL_AllocateDeliveryBucket: "
                        "Delivery Type[%d] Not supported", type));

                    ONSDB_ASSERT;
                    break;
            }

            if (size != 0)
            {
                bucket_mem = (ONS_DELIVERY_BUCKET *)DP_Malloc(size);
                if (bucket_mem != NULL)
                {
                    memset(bucket_mem, 0, size);
                    bucket_mem->list.common = bucket_mem + 1;
                    bucket_mem->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
                    bucket_mem->next_bucket = NULL;
                    bucket_mem->delivery_type = type;
                    bucket_mem->delivery_count = 0;
                    bucket_mem->delivery_bucket_size = max_bucket_count;
                    bucket_mem->checksum = STORAGE_API_CheckSum(bucket_mem,
                                            ONS_DELIVERY_BUCKET_SIZE_IN_FILE);

                    DBS_LOG_INFO3(("ONSUTIL_AllocateDeliveryBucket: "
                        "Bucket Allocated for count[%d] type[%d]",
                        max_bucket_count, type));
                }
                else
                {
                    DBS_LOG_ERROR(("ONSUTIL_AllocateDeliveryBucket: "
                        "Delivery Bucket Malloc failed for size[%d] type[%d]",
                        size, type));
                }
            }
        }
        else
        {
            DBS_LOG_ERROR(("ONSUTIL_AllocateDeliveryBucket: Size of the "
                "Delivery Type[%d] is at the maximum level[%d]",
                type, delivery_size));
        }
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return bucket_mem;
}

STATUS ONSUTIL_DeliveryIterator(STORED_SERVICE* ons, ITERATOR_OPERATION op,
    ONS_DELIVERY* delivery_info)
{
    static  DELIVERY_TYPE   iterator_delivery_type      = DELIVERY_TYPE_MAX;
    static  DELIVERY_TYPE   iterator_cur_delivery_type  = DELIVERY_TYPE_MAX;
    static  SHORT           iterator_delivery_index     = -1;

    STATUS                  status                  = ERROR;

    switch (op)
    {
        case ITERATOR_OPERATION_INIT:
        {
            iterator_cur_delivery_type = delivery_info->type;
            iterator_delivery_type = delivery_info->type;
            if (iterator_delivery_type == DELIVERY_TYPE_ALL)
            {
                iterator_cur_delivery_type = DELIVERY_TYPE_SATELLITE;
            }
            iterator_delivery_index = -1;
            status = OK;
            break;
        }

        /* There may be holes present in the list - this iterator will
           ignore the holes and move on to the next slot */
        case ITERATOR_OPERATION_FIRST:
            iterator_delivery_index = -1;
            if (iterator_delivery_type == DELIVERY_TYPE_ALL)
            {
                iterator_cur_delivery_type = DELIVERY_TYPE_SATELLITE;
            }
        /* No break needed - Fall through is an intentional */
        case ITERATOR_OPERATION_NEXT:
        {
            iterator_delivery_index++;
            status = DeliveryIteratorGetDelivery(ons, &iterator_delivery_type,
                &iterator_cur_delivery_type, &iterator_delivery_index, delivery_info);
            break;
        }

        case ITERATOR_OPERATION_CURRENT:
        {
            if (iterator_delivery_index >= 0)
            {
                ONSUTIL_GetStoredDeliveryAtSlot(ons, iterator_delivery_index,
                    iterator_cur_delivery_type, delivery_info);
                status = OK;
            }
            break;
        }

        default:
            break;
    }

    return status;
}

STATUS ONSUTIL_GetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info)
{
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetDeliveryInfo");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            status = SatGetDeliveryInfo(bucket, bucket_index, delivery_info);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            status = CabGetDeliveryInfo(bucket, bucket_index, delivery_info);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            status = TerGetDeliveryInfo(bucket, bucket_index, delivery_info);
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            status = Ter2GetDeliveryInfo(bucket, bucket_index, delivery_info);
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            status = IsdbtGetDeliveryInfo(bucket, bucket_index, delivery_info);
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            status = AtsctGetDeliveryInfo(bucket, bucket_index, delivery_info);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_GetDeliveryInfo: Delivery Type [%d] "
                "is not supported ", bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

void ONSUTIL_ConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc, DISEQC_MODE* disec_mode, UBYTE* satellite_id)
{
    desc->tag = GetEPGDeliveryType(delivery_info);

    DBS_DECLARE_FUNCTION("ONSUTIL_ConvertToEPGDelivery");
    DBS_LOG_FN_ENTRY();

    switch (delivery_info->type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            SatConvertToEPGDelivery(delivery_info, desc, disec_mode, satellite_id);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            CabConvertToEPGDelivery(delivery_info, desc);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            TerConvertToEPGDelivery(delivery_info, desc);
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            Ter2ConvertToEPGDelivery(delivery_info, desc);
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            IsdbtConvertToEPGDelivery(delivery_info, desc);
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            AtsctConvertToEPGDelivery(delivery_info, desc);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_ConvertToEPGDelivery: "
                "Delivery Type[%d] is not supported", delivery_info->type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

USHORT ONSUTIL_DecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    USHORT usage_count = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_DecrementUsageCount");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            usage_count = SatDecrementUsageCount(bucket, bucket_index);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            usage_count = CabDecrementUsageCount(bucket, bucket_index);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            usage_count = TerDecrementUsageCount(bucket, bucket_index);
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            usage_count = Ter2DecrementUsageCount(bucket, bucket_index);
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            usage_count = IsdbtDecrementUsageCount(bucket, bucket_index);
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            usage_count = AtsctDecrementUsageCount(bucket, bucket_index);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_DecrementUsageCount: "
                "Delivery Type[%d] is not supported", bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return usage_count;
}

USHORT ONSUTIL_IncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    USHORT usage_count = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_IncrementUsageCount");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            usage_count = SatIncrementUsageCount(bucket, bucket_index);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            usage_count = CabIncrementUsageCount(bucket, bucket_index);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            usage_count = TerIncrementUsageCount(bucket, bucket_index);
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            usage_count = Ter2IncrementUsageCount(bucket, bucket_index);
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            usage_count = IsdbtIncrementUsageCount(bucket, bucket_index);
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            usage_count = AtsctIncrementUsageCount(bucket, bucket_index);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_IncrementUsageCount: "
                "Delivery Type[%d] is not supported", bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return usage_count;
}

void  ONSUTIL_UpdateDeliveryDescriptor(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index,
    DELIVERY_DESC *desc)
{
    DBS_DECLARE_FUNCTION("ONSUTIL_UpdateDeliveryDescriptor");
    DBS_LOG_FN_ENTRY();

    switch (delivery_type)
    {
#ifdef FEATURE_CABLE_SUPPORT
    case DELIVERY_TYPE_CABLE:
        CabUpdateDelivery(bucket, bucket_index, desc);
        break;
#endif /* FEATURE_CABLE_SUPPORT */

    case DELIVERY_TYPE_SATELLITE:
        SatelliteUpdateDelivery(bucket, bucket_index, desc);
        break;

    default:
        DBS_LOG_ERROR(("ONSUTIL_UpdateDeliveryDescriptor: "
            "Delivery Type[%d] is not supported", delivery_type));
        break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

void ONSUTIL_GetSatelliteDeliveryParams(EPG_DELIVERY_DESC* epg_desc,
    DELIVERY_DESC* desc)
{
    /*
     * Actual Content is in the below format
     *
     * -------------------------------------------------------------------------------------------------
     * | Bit-7 | Bit-6 | Bit-5          | Bit-4    | Bit-3    | Bit-2    | Bit-1       | Bit-0         |
     * -------------------------------------------------------------------------------------------------
     * | FEC   | DVBS2 | west_east_flag | FEC      | FEC      | FEC      | modulation  | polarisation  |
     * -------------------------------------------------------------------------------------------------
     *
     */

    /*
     * The 2nd bit is used for modulation
     * |0|0|0|0|0|0|1|0|
     */
    if((epg_desc->desc_flags & 0x02) != 0)
    {
        desc->network.satellite.modulation = DVB_MODULATION_QPSK;
    }
    else
    {
        desc->network.satellite.modulation = DVB_MODULATION_BPSK;
    }

    /*For supporting the DVBS2 */

    /*
     * The 7th bit is used for DVBS2
     * |0|1|0|0|0|0|0|0|
     */

    if((epg_desc->desc_flags & 0x40) != DVB_SYSTEM_DVB_S)
    {
        desc->network.satellite.modulation |= 0x04;
    }
    else
    {
        desc->network.satellite.modulation |= 0x00;
    }

    /*
     * The 1st bit(lsb - least significant bit) is used for polarisation
     * |0|0|0|0|0|0|0|1|
     */
    desc->network.satellite.polarisation = ((epg_desc->desc_flags) & 0x01);

    /*
     * The 6th bit is used for west_east_flag
     * |0|0|1|0|0|0|0|0|
     */

    if((epg_desc->desc_flags & 0x20) != 0)
    {
        desc->network.satellite.west_east_flag = 0x1;
    }
    else
    {
        desc->network.satellite.west_east_flag = 0;
    }

    desc->network.satellite.FEC_inner = GetFECInnerFromEPGDeliveryDesc(
        epg_desc->desc_flags);

    desc->network.satellite.frequency = epg_desc->desc_frequency;
    desc->network.satellite.symbol_rate = epg_desc->desc_symbol_rate;
}

#ifdef FEATURE_CABLE_SUPPORT
void ONSUTIL_GetCableDeliveryParams(EPG_DELIVERY_DESC_EX* epg_desc,
    DELIVERY_DESC* desc)
{
    /*
     * Actual Content is in the below format
     *
     * ----------------------------------------------------------------------------------------------
     * | Bit-7   | Bit-6    | Bit-5    | Bit-4    | Bit-3    | Bit-2    | Bit-1       | Bit-0       |
     * ----------------------------------------------------------------------------------------------
     * | FEC(in) | FEC (out)| FEC (out)| FEC(in)  | FEC(in)  | FEC (in) |       modulation          |
     * ----------------------------------------------------------------------------------------------
     *
     */

    /*
     * The 1st and 2nd bit is used for modulation
     * |0|0|0|0|0|0|1|1|
     */
    if ((epg_desc->desc_flags & 0x03) == 0x03)
    {
        desc->network.cable.modulation = DVB_QAM256;
    }
    else
    {
        switch (epg_desc->desc_flags & 0x03)
        {
            case 1 :
                desc->network.cable.modulation = DVB_QAM64;
                break;
            case 2 :
                desc->network.cable.modulation = DVB_QAM128;
                break;
            default:
                break;
         }
    }

    /*
     * The 3rd, 4th, 5th and 8th bits are used for FEC_inner
     * |1|0|0|1|1|1|0|0|
     */
    desc->network.cable.FEC_inner =
        GetFECInnerFromEPGDeliveryDesc(epg_desc->desc_flags);

    /*
     * The 3rd, 4th, 5th and 8th bits are used for FEC_outer
     * |0|1|1|0|0|0|0|0|
     */
    if ((epg_desc->desc_flags & 0x60) == 0x60)
    {
        desc->network.cable.FEC_outer = DVB_FEC_OUTER_RS;
    }
    else
    {
        switch (epg_desc->desc_flags & 0x60)
        {
            case 0x20:
                desc->network.cable.FEC_outer = DVB_FEC_OUTER_UNDEFINED;
                break;
            case 0x40:
                desc->network.cable.FEC_outer = DVB_FEC_OUTER_NONE;
                break;
            default:
                break;
        }
    }
}
#endif /* FEATURE_CABLE_SUPPORT */

DELIVERY_TYPE ONSUTIL_GetStoredDeliveryType(UBYTE delivery_tag)
{
    DELIVERY_TYPE type = DELIVERY_TYPE_MAX;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetStoredDeliveryType");
    DBS_LOG_FN_ENTRY();

    switch (delivery_tag)
    {
        case SATELLITE_DELIVERY_TAG:
            type = DELIVERY_TYPE_SATELLITE;
            break;

        case CABLE_DELIVERY_TAG:
            type = DELIVERY_TYPE_CABLE;
            break;

        case TERRESTRIAL_DELIVERY_TAG:
            type = DELIVERY_TYPE_TERRESTRIAL;
            break;

        case T2_TERRESTRIAL_DELIVERY_TAG:
            type = DELIVERY_TYPE_TERRESTRIAL2;
            break;

         case ISDBTb_DELIVERY_TAG:
             type = DELIVERY_TYPE_ISDB_TERRESTRIAL;
             break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
         case ATSC_TERRESTRIAL_DELIVERY_TAG:
             type = DELIVERY_TYPE_ATSC_TERRESTRIAL;
             break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

         default:
            DBS_LOG_ERROR(("ONSUTIL_GetStoredDeliveryType: "
                "Invalid Delivery tag[%d]", delivery_tag));
            ONSDB_ASSERT;
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return type;
}

STATUS ONSUTIL_GetStoredDeliveryAtSlot(STORED_SERVICE* ons,
        USHORT delivery_list_index, DELIVERY_TYPE delivery_type,
        ONS_DELIVERY* delivery_info)
{
    USHORT                  bucket_index    = 0;
    STATUS                  status          = ERROR;
    ONS_DELIVERY_BUCKET*   bucket          = NULL;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetStoredDeliveryAtSlot");
    DBS_LOG_FN_ENTRY();

    bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, delivery_list_index,
        delivery_type, &bucket_index);

    if (bucket != NULL)
    {
        status = ONSUTIL_GetDeliveryInfo(bucket, bucket_index, delivery_info);
    }
    else
    {
        DBS_LOG_ERROR(("ONSUTIL_GetStoredDeliveryAtSlot: "
            "Unable to find the bucket for the slot[%d] delivery type[%d]",
            delivery_list_index, delivery_type));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

ONS_DELIVERY_BUCKET* ONSUTIL_FindDeliveryBucketForSlot(STORED_SERVICE* ons,
        USHORT slot, DELIVERY_TYPE type, USHORT* slot_in_bucket_ptr)
{
    ONS_DELIVERY_BUCKET*   bucket   = NULL;

    if ((type < DELIVERY_TYPE_MAX) && (slot != ONS_INVALID_SLOT_ID))
    {
        bucket = ons->delivery_bucket_list[type];

        while (bucket != NULL)
        {
            if (slot < bucket->delivery_bucket_size)
            {
                *slot_in_bucket_ptr = slot;
                break; /* while loop */
            }
            else
            {
                slot -= bucket->delivery_bucket_size;
                bucket = (ONS_DELIVERY_BUCKET*)bucket->next_bucket;
            }
        }
    }
    return bucket;
}

USHORT ONSUTIL_GetUsageCount(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index)
{
#ifdef FEATURE_SATELLITE_SUPPORT
    ONS_SATELLITE_DELIVERY*    sat             =   NULL;
#endif /* FEATURE_SATELLITE_SUPPORT */
#ifdef FEATURE_CABLE_SUPPORT
    ONS_CABLE_DELIVERY*        cab             =   NULL;
#endif /* FEATURE_CABLE_SUPPORT */
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ONS_TERRESTRIAL_DELIVERY*  ter             =   NULL;
    ONS_TERRESTRIAL2_DELIVERY* ter2            =   NULL;
    ONS_ISDBT_DELIVERY*        isdbt           =   NULL;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    ONS_ATSCT_DELIVERY*        atsct           =   NULL;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

    USHORT                      usage_count     =   0;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetUsageCount");
    DBS_LOG_FN_ENTRY();

    if ((bucket != NULL) && (bucket->list.common != NULL) &&
        (bucket_index < bucket->delivery_bucket_size))
    {
        switch (bucket->delivery_type)
        {
#ifdef FEATURE_SATELLITE_SUPPORT
            case DELIVERY_TYPE_SATELLITE:
            {
                sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
                usage_count = sat[bucket_index].usage_count;
                break;
            }
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
            case DELIVERY_TYPE_CABLE:
            {
                cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
                usage_count = cab[bucket_index].usage_count;
                break;
            }
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
            case DELIVERY_TYPE_TERRESTRIAL:
            {
                ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
                usage_count = ter[bucket_index].usage_count;
                break;
            }

            case DELIVERY_TYPE_TERRESTRIAL2:
            {
                ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
                usage_count = ter2[bucket_index].usage_count;
                break;
            }

            case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            {
                isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
                usage_count = isdbt[bucket_index].usage_count;
                break;
            }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
            case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            {
                atsct = (ONS_ATSCT_DELIVERY*)bucket->list.atsct;
                usage_count = atsct[bucket_index].usage_count;
                break;
            }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

            default:
                DBS_LOG_ERROR(("ONSUTIL_GetUsageCount: "
                    "Delivery Type [%d] Not supported", bucket->delivery_type));
                ONSDB_ASSERT;
                break;
        }
    }
    else
    {
        DBS_LOG_ERROR(("ONSUTIL_GetUsageCount: Pointer is NULL bucket[%p]"
            "bucket index[%d]", bucket, bucket_index));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return usage_count;
}

void ONSUTIL_MarkUpdatedSlotsInPCNMapTable(STORED_SERVICE* ons,
    USHORT* updated_slots, USHORT n_services)
{
    USHORT count    = 0;
    USHORT slot         = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_MarkUpdatedSlotsInPCNMapTable");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSUTIL_MarkUpdatedSlotsInPCNMapTable: num of services[%d]",
        n_services));

    for(count = 0; count < n_services; count++)
    {
        slot = updated_slots[count];

        /* Set the Update bit in PCN Map table for the service at the given index.*/
        ons->service_info_map_table[slot].pseudo_ch |= SET_OTHER_NETWORK_SERVICE_BIT;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

void ONSUTIL_MarkAllSlotsInPCNMapTable(STORED_SERVICE* ons)
{
   USHORT count = 0;

   for(count = 0; count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED; count++)
   {
       /* Set the Update bit in PCN Map table for the service at the given index.*/
       ons->service_info_map_table[count].pseudo_ch |= SET_OTHER_NETWORK_SERVICE_BIT;
   }
}

USHORT ONSUTIL_SetDeliveryInfo(STORED_SERVICE *ons, ONS_DELIVERY* desc,
        ONS_DELIVERY_BUCKET *bucket, USHORT desc_index,
        USHORT first_free_slot, ULONG mask)
{
    USHORT bucket_index = ONS_INVALID_SLOT_ID;

    DBS_DECLARE_FUNCTION("ONSUTIL_SetDeliveryInfo");
    DBS_LOG_FN_ENTRY();

    if (first_free_slot != ONS_INVALID_SLOT_ID)
    {
        /* Free Slot is available in the list - Add it to the corresponding slot */
        DBS_LOG_INFO3(("ONSUTIL_SetDeliveryInfo: Free Slot is available in "
            "the list at index[%d]", first_free_slot));

        desc_index = first_free_slot;

        bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, desc_index, desc->type,
                    &bucket_index);

        if (bucket != NULL)
        {
            ONSUTIL_CopyDeliveryToBucket(desc->type, bucket, bucket_index, desc);
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            ONSUTIL_MarkDeliveryFlag(bucket, bucket_index,
                DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST);
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            DBS_LOG_INFO3(("ONSUTIL_SetDeliveryInfo: "
                "Delivery added to the list at the index[%d]", desc_index));
        }
        else
        {
            DBS_LOG_ERROR(("ONSUTIL_SetDeliveryInfo: Unable to locate bucket "
                "for list index[%d]", desc_index));

            desc_index = ONS_INVALID_SLOT_ID;
        }
    }
    else
    {
        /* Allocate a new bucket of delivery descriptors */
        DBS_LOG_INFO3(("ONSUTIL_SetDeliveryInfo: New Bucket has to be allocated"));

        bucket->next_bucket = ONSUTIL_AllocateDeliveryBucket(ons, desc->type);
        bucket_index = 0;

        if (bucket->next_bucket != NULL)
        {
            bucket = (ONS_DELIVERY_BUCKET*)bucket->next_bucket;
            ONSUTIL_CopyDeliveryToBucket(desc->type, bucket, bucket_index,
                desc);

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            ONSUTIL_MarkDeliveryFlag(bucket, bucket_index,
                DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST);
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            DBS_LOG_INFO3(("ONSUTIL_SetDeliveryInfo: Satellite Delivery added "
                "to the list at the index[%d]", desc_index));
        }
        else
        {
            DBS_LOG_ERROR(("ONSUTIL_SetDeliveryInfo: Failed to allocate bucket"));
            desc_index = ONS_INVALID_SLOT_ID;
        }
    }

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    if ((desc_index != ONS_INVALID_SLOT_ID) &&
        ((mask & MASK_DELIVERY_ADDED_BY_MFN_TS_SCAN) != 0))
    {
        ONSUTIL_MarkDeliveryFlag(bucket, bucket_index,
            DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN);
    }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return desc_index;
}

ULONG ONSUTIL_GetDeliverySize(ONS_DELIVERY_BUCKET* bucket,
        DELIVERY_COMPONENT delivery_comp)
{
    ULONG bucket_size = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetDeliverySize");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
        case DELIVERY_TYPE_SATELLITE:
        {
            bucket_size = (sizeof(ONS_DELIVERY_BUCKET)) +
              (bucket->delivery_bucket_size * sizeof(ONS_SATELLITE_DELIVERY));
            break;
        }

        case DELIVERY_TYPE_CABLE:
        {
            bucket_size = (sizeof(ONS_DELIVERY_BUCKET)) +
                (bucket->delivery_bucket_size * sizeof(ONS_CABLE_DELIVERY));
            break;
        }

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            bucket_size = (sizeof(ONS_DELIVERY_BUCKET)) +
                (bucket->delivery_bucket_size * sizeof(ONS_TERRESTRIAL_DELIVERY));
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            bucket_size = (sizeof(ONS_DELIVERY_BUCKET)) +
                (bucket->delivery_bucket_size * sizeof(ONS_TERRESTRIAL2_DELIVERY));
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            bucket_size = (sizeof(ONS_DELIVERY_BUCKET)) +
                (bucket->delivery_bucket_size * sizeof(ONS_ISDBT_DELIVERY));
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
        {
            bucket_size = (sizeof(ONS_DELIVERY_BUCKET)) +
                          (bucket->delivery_bucket_size * sizeof(ONS_ATSCT_DELIVERY));
            break;
        }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_GetDeliverySize: "
                "Delivery Type[%d] Not supported ", bucket->delivery_type));
            ONSDB_ASSERT;
            break;
    }

    if ((bucket_size != 0) && (delivery_comp == DELIVERY_COMPONENT_FILE))
    {
        /* reduce the unnecessary components size int he bukcet header */
        bucket_size -= (sizeof(ULONG) * 3);
    }

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return bucket_size;
}

void ONSUTIL_RemoveDeliveryList(STORED_SERVICE *ons,
    DELIVERY_TYPE delivery_type)
{
    ONS_DELIVERY_BUCKET *bucket = NULL;
    USHORT bucket_size = 0;

    bucket =  ons->delivery_bucket_list[delivery_type];
    while (bucket != NULL)
    {
        bucket_size  = ONSUTIL_GetDeliverySize(bucket, DELIVERY_COMPONENT_BUCKET);
        bucket_size -= sizeof(ONS_DELIVERY_BUCKET);
        memset(bucket->list.common, 0, bucket_size);
        bucket->delivery_count = 0;
        bucket->checksum = 0;
        bucket->modified_flag = ONS_DELIVERY_BUCKET_RESET_FLAG;
        bucket->modified_time = 0;

        /* Reset the reserved header info */
        bucket->reserved_1 = 0;
        bucket->reserved_2 = 0;
        bucket->reserved_3 = 0;
        bucket->reserved_4 = 0;
        bucket->reserved_5 = 0;

        bucket = bucket->next_bucket;
    }
}

//#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
void ONSUTIL_AddMfnDeliveryInfo(STORED_SERVICE* ons, USHORT desc_index,
    ONS_DELIVERY* desc)
{
    ONS_DELIVERY_BUCKET *bucket                  = NULL;
    USHORT                           bucket_index        = ONS_INVALID_SLOT_ID;
    USHORT                           mfn_count             = 0;
    USHORT                           next_index            = ONS_INVALID_SLOT_ID;
    BOOLEAN                         can_continue_add = TRUE;
    ONS_DELIVERY               to_add;
    ONS_DELIVERY               backup;

    DBS_DECLARE_FUNCTION("ONSUTIL_AddMfnDeliveryInfo");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSUTIL_AddMfnDeliveryInfo: desc_index[%d]", desc_index));

    to_add = *desc;
    backup = *desc;
    next_index = desc_index;
    /*
        1) Check if the frequency is already present, if present, remove the
           delivery, so that we can add it freshly
        2) Add the new delivery to the list at the appropriate location
           a) Consider Signal Strength & Quality
           b) Consider Max number of mfn additional delivery counts
     */

    can_continue_add = FindAndRemoveDelivery(ons, desc_index, desc);

    if (can_continue_add == TRUE)
    {
        DBS_LOG_INFO3(("ONSUTIL_AddMfnDeliveryInfo: Mfn Count[%d] next index[%d]",
            mfn_count, next_index));

        while ((next_index != ONS_INVALID_SLOT_ID) &&
                (mfn_count < EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES))
        {
            bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, next_index,
                        desc->type, &bucket_index);
            if (bucket == NULL)
                break;

            to_add = backup;
#ifdef FEATURE_TERRESTRIAL_SUPPORT
            GetFreqMfnNextIndexFromBucket(bucket, bucket_index, &next_index, NULL);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

            mfn_count++;

            /* Check Signal strength - If we have the same signal strength and
               quality, keep the latest found entry as the first entry - so
               signal strength & quality will be checked with greater than &
               equals to */
            if (IsSignalStronger(bucket, bucket_index, to_add) == TRUE)
            {
                ONSUTIL_GetDeliveryInfo(bucket, bucket_index, &backup);
#ifdef FEATURE_TERRESTRIAL_SUPPORT
                /*Copy the delivery into the bucket*/
                CopyNewDeliveryToFoundIndex(bucket, bucket_index, to_add, mfn_count);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
            }
        }

        /* Copy the cached info to the to list to add */
        to_add = backup;

        /* Compared all the deliveries for the give TS, and delivery is not
           found, so add it to the list, if the mfn_count is lesser than the
           max value EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES */
        if (mfn_count < EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES)
        {
            next_index = SetDeliveryInfoAtFirstFreeSlot(ons, &to_add, 0x0);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
            /*set mfn_next_index and checksum for next index*/
            SetNextIndexInBucketIndex(bucket, bucket_index, next_index);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

            DBS_LOG_INFO3(("ONSUTIL_AddMfnDeliveryInfo: "
                "Delivery added to list at index [%d]", next_index));
        }
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

BOOLEAN ONSUTIL_MarkDeliveryFlag(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index, UBYTE mask)
{
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ONS_TERRESTRIAL_DELIVERY  *ter  = NULL;
    ONS_TERRESTRIAL2_DELIVERY *ter2 = NULL;
    ONS_ISDBT_DELIVERY       *isdbt = NULL;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    BOOLEAN is_already_marked = FALSE;

    DBS_DECLARE_FUNCTION("ONSUTIL_MarkDeliveryFlag");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
            if ((ter[bucket_index].flag & mask) == mask)
            {
                is_already_marked = TRUE;
            }
            else
            {
                ter[bucket_index].flag |= mask;
                ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                                    STORAGE_API_CheckSum((void*)&ter[bucket_index],
                                        sizeof(ONS_TERRESTRIAL_DELIVERY));
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
            if ((ter2[bucket_index].flag & mask) == mask)
            {
                is_already_marked = TRUE;
            }
            else
            {
                ter2[bucket_index].flag |= mask;
                ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                                    STORAGE_API_CheckSum((void*)&ter2[bucket_index],
                                        sizeof(ONS_TERRESTRIAL2_DELIVERY));
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
            if ((isdbt[bucket_index].flag & mask) == mask)
            {
                is_already_marked = TRUE;
            }
            else
            {
                isdbt[bucket_index].flag |= mask;
                isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                                STORAGE_API_CheckSum((void*)&isdbt[bucket_index],
                                        sizeof(ONS_ISDBT_DELIVERY));
            }
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_MarkDeliveryFlag: Invalid delivery type[%d]",
                bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_already_marked;
}

#ifdef FEATURE_TERRESTRIAL_SUPPORT
STATUS ONSUTIL_TerRemoveDeliveryList(STORED_SERVICE *ons, ULONG mask,
    DELIVERY_TYPE delivery_type)
{
    STATUS status = OK;
    USHORT bucket_index = 0;
    ONS_DELIVERY_BUCKET *bucket = NULL;

    DBS_DECLARE_FUNCTION("ONSUTIL_TerRemoveDeliveryList");
    DBS_LOG_FN_ENTRY();

    /* Remove all delivery based on the provided mask, either MFN only delivery
       or only service scan found delivery */
    bucket = ons->delivery_bucket_list[delivery_type];

    while (bucket != NULL)
    {
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
            bucket_index++)
        {
            if ((ONSUTIL_GetUsageCount(bucket, bucket_index) > 0) &&
                (ONSUTIL_IsAdditionalDelivery(bucket, bucket_index) == FALSE))
            {
                /*Check the flag of the delivery stored in the bucket at
                 *bucket_index is MFN or not*/
                if(ONSUTIL_IsFoundInMFNScan(bucket, bucket_index) == TRUE)
                {
                    /* Found in MFN Scan */
                    if ((mask & MASK_REMOVE_DELIVERY_FOUND_IN_MFN_TS_SCAN) != 0)
                    {
                        /* if the input mask is to delete only MFN deliveries */
                        /* MFN Delivery - Reset the flag and reduce the usage count */
                        ProcessRemoveMfnDelivery(ons, bucket, bucket_index,
                            delivery_type);
                    }
                    else if ((mask & MASK_REMOVE_DELIVERY_FOUND_IN_SERVICE_SCAN) != 0)
                    {
                        /* If the input mask to delete only service scan deliveries */
                        ONSUTIL_TerRemoveMfnDeliverySignalValue(ons, bucket,
                            bucket_index);
                        /*Set the usage count and checksum*/
                        SetUsageCountCheckSum(bucket, bucket_index);
                    }
                }
                else
                {
                    /* Not found in MFN scan */
                    if ((mask & MASK_REMOVE_DELIVERY_FOUND_IN_SERVICE_SCAN) != 0)
                    {
                        TerRemoveMfnDelivery(ons, bucket, bucket_index);
                    }
                    else
                    {
                        ONSUTIL_TerRemoveMfnDeliverySignalValue(ons, bucket,
                            bucket_index);
                    }
                }
            }
        }
        bucket = bucket->next_bucket;
    }
    DBS_LOG_INFO3(("ONSUTIL_TerRemoveDeliveryList: returns[%d]", status));
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

void ONSUTIL_SwapBestMFNFreq(STORED_SERVICE* ons, ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ULONG frequency)
{
    USHORT next_index = ONS_INVALID_SLOT_ID;
    ULONG prev_best_freq = 0;
    ULONG temp_freq = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_SwapBestMFNFreq");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSUTIL_SwapBestMFNFreq: freq[%d]", frequency));
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    /*Get the mfn next index and previous best frequency*/
    GetFreqMfnNextIndexFromBucket(bucket, bucket_index, &next_index, &prev_best_freq);

    /*Set the new best frequency received from the CORE to the bucket*/
    SetFrequency(bucket, bucket_index, frequency);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

    while (next_index != ONS_INVALID_SLOT_ID)
    {
        bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, next_index,
            bucket->delivery_type, &bucket_index);

        if (bucket == NULL)
        {
            break;
        }
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        GetFreqMfnNextIndexFromBucket(bucket, bucket_index, &next_index, &temp_freq);

        SetFrequency(bucket, bucket_index, prev_best_freq);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        if (temp_freq == frequency)
        {
            /* Shifted Down */
            break;
        }
        prev_best_freq = temp_freq;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

ULONG ONSUTIL_GetDeliveryFrequency(ONS_DELIVERY delivery_info)
{
    ULONG frequency = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetDeliveryFrequency");
    DBS_LOG_FN_ENTRY();

    switch(delivery_info.type)
    {
        case DELIVERY_TYPE_SATELLITE:
            frequency = delivery_info.delivery.sat.frequency;
            break;

        case DELIVERY_TYPE_CABLE:
            frequency = delivery_info.delivery.cab.frequency;
            break;

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            frequency = delivery_info.delivery.ter.frequency;
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            frequency = delivery_info.delivery.ter2.frequency;
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            frequency = delivery_info.delivery.isdbt.frequency;
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            frequency = delivery_info.delivery.atsct.frequency;
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_GetDeliveryFrequency: Invalid "
                "Delivery type[%d]", delivery_info.type));
            break;
    }
    DBS_LOG_INFO3(("ONSUTIL_GetDeliveryFrequency: returns freq[%d]", frequency));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return frequency;
}

BOOLEAN ONSUTIL_IsTsNwIdMatching(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, USHORT ts_id, USHORT network_id)
{
    BOOLEAN is_ts_matching = FALSE;

    DBS_DECLARE_FUNCTION("ONSUTIL_IsTsNwIdMatching");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSUTIL_IsTsNwIdMatching: delivery type[%d] ts_id[%d] "
        "nw_id[%d]", bucket->delivery_type, ts_id, network_id));
    switch (bucket->delivery_type)
    {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            if( (bucket->list.ter[bucket_index].ts_id == ts_id) &&
                (bucket->list.ter[bucket_index].network_id == network_id) )
            {
                is_ts_matching = TRUE;
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            if( (bucket->list.ter2[bucket_index].ts_id == ts_id) &&
                (bucket->list.ter2[bucket_index].network_id == network_id) )
            {
                is_ts_matching = TRUE;
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            if( (bucket->list.isdbt[bucket_index].ts_id == ts_id) &&
                (bucket->list.isdbt[bucket_index].network_id == network_id) )
            {
                is_ts_matching = TRUE;
            }
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
        {
            if( (bucket->list.atsct[bucket_index].ts_id == ts_id) &&
                (bucket->list.atsct[bucket_index].network_id == network_id) )
            {
                is_ts_matching = TRUE;
            }
            break;
        }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_IsTsNwIdMatching: Invalid bucket "
                "delivery type[%d]", bucket->delivery_type));
            break;
    }
    DBS_LOG_INFO3(("ONSUTIL_IsTsNwIdMatching: returns[%d]", is_ts_matching));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_ts_matching;
}


BOOLEAN ONSUTIL_IsFreqMatchOrLastInMFN(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ULONG frequency)
{
    BOOLEAN is_last_freq_matching = FALSE;

    DBS_DECLARE_FUNCTION("ONSUTIL_IsFreqMatchOrLastInMFN");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSUTIL_IsFreqMatchOrLastInMFN: bucket delivery type[%d] "
        "freq[%d]", bucket->delivery_type, frequency));

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            if ((bucket->list.ter[bucket_index].frequency== frequency) ||
                (bucket->list.ter[bucket_index].mfn_next_index == ONS_INVALID_SLOT_ID))
            {
                is_last_freq_matching = TRUE;
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            if ((bucket->list.ter2[bucket_index].frequency== frequency) ||
                (bucket->list.ter2[bucket_index].mfn_next_index == ONS_INVALID_SLOT_ID))
            {
                is_last_freq_matching = TRUE;
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            if ((APP_FREQ(bucket->list.isdbt[bucket_index].frequency) == APP_FREQ(frequency) )||
                (bucket->list.isdbt[bucket_index].mfn_next_index == ONS_INVALID_SLOT_ID) )
            {
                is_last_freq_matching = TRUE;
            }
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_IsFreqMatchOrLastInMFN: Invalid bucket "
                "delivery type[%d]", bucket->delivery_type));
            break;
    }
    DBS_LOG_INFO3(("ONSUTIL_IsFreqMatchOrLastInMFN: returns[%d]",
        is_last_freq_matching));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_last_freq_matching;
}


BOOLEAN ONSUTIL_IsFoundInMFNScan(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    BOOLEAN is_mfn_flag = FALSE;

    DBS_DECLARE_FUNCTION("ONSUTIL_IsFoundInMFNScan");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            if( (bucket->list.ter[bucket_index].flag & DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN) != 0)
            {
                is_mfn_flag = TRUE;
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            if( (bucket->list.ter2[bucket_index].flag & DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN) != 0)
            {
                is_mfn_flag = TRUE;
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            if( (bucket->list.isdbt[bucket_index].flag & DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN) != 0)
            {
                is_mfn_flag = TRUE;
            }
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        default:
            DBS_LOG_ERROR(("ONSUTIL_IsFoundInMFNScan: Invalid delivery type[%d]",
                bucket->delivery_type));
            break;
    }
    DBS_LOG_INFO3(("ONSUTIL_IsFoundInMFNScan: returns[%d]", is_mfn_flag));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_mfn_flag;
}

BOOLEAN ONSUTIL_IsAdditionalDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ONS_TERRESTRIAL_DELIVERY  *ter  = NULL;
    ONS_TERRESTRIAL2_DELIVERY *ter2 = NULL;
    ONS_ISDBT_DELIVERY        *isdbt = NULL;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    BOOLEAN is_additional_delivery = FALSE;

    DBS_DECLARE_FUNCTION("ONSUTIL_IsAdditionalDelivery");
    DBS_LOG_FN_ENTRY();

    if ((bucket != NULL) && (bucket->list.common != NULL) &&
        (bucket_index < bucket->delivery_bucket_size))
    {
        switch (bucket->delivery_type)
        {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
            case DELIVERY_TYPE_TERRESTRIAL:
            {
                ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;

                if ((ter[bucket_index].usage_count > 0) &&
                    ((ter[bucket_index].flag &
                        DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST) == 0))
                {
                    is_additional_delivery =  TRUE;
                }
                break;
            }

            case DELIVERY_TYPE_TERRESTRIAL2:
            {
                ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
                if ((ter2[bucket_index].usage_count > 0) &&
                    ((ter2[bucket_index].flag &
                        DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST) == 0))
                {
                    is_additional_delivery =  TRUE;
                }
                break;
            }

            case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            {
                isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
                if ((isdbt[bucket_index].usage_count > 0) &&
                    ((isdbt[bucket_index].flag &
                        DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST) == 0))
                {
                    is_additional_delivery =  TRUE;
                }
                break;
            }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

            default:
                DBS_LOG_ERROR(("ONSUTIL_IsAdditionalDelivery: Invalid "
                    "delivery type[%d]", bucket->delivery_type));
                break;
        }
    }
    DBS_LOG_INFO3(("ONSUTIL_IsAdditionalDelivery: returns[%d]",
        is_additional_delivery));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_additional_delivery;
}

USHORT ONSUTIL_GetMfnNextIndexFromDelivery(ONS_DELIVERY* delivery_info)
{
    USHORT next_index = ONS_INVALID_SLOT_ID;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetMfnNextIndexFromDelivery");
    DBS_LOG_FN_ENTRY();

    switch (delivery_info->type)
    {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            next_index = delivery_info->delivery.ter.mfn_next_index;
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            next_index = delivery_info->delivery.ter2.mfn_next_index;
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            next_index = delivery_info->delivery.isdbt.mfn_next_index;
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        default:
            DBS_LOG_ERROR(("GetMfnNextIndexFromDelivery: Invalid "
                "delivery type[%d]", delivery_info->type));

            break;
    }
    DBS_LOG_INFO3(("GetMfnNextIndexFromDelivery: returns next_index[%d]",
        next_index));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return next_index;
}


#ifdef FEATURE_TERRESTRIAL_SUPPORT
/* Invalidate the signal quality and strength for all the MFN deliveries */
void ONSUTIL_TerRemoveMfnDeliverySignalValue(STORED_SERVICE *ons,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index)
{
    ONS_TERRESTRIAL_DELIVERY  *ter  = NULL;
    ONS_TERRESTRIAL2_DELIVERY *ter2 = NULL;
    ONS_ISDBT_DELIVERY        *isdbt = NULL;
    USHORT next_index = ONS_INVALID_SLOT_ID;

    DBS_DECLARE_FUNCTION("ONSUTIL_TerRemoveMfnDeliverySignalValue");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            while ((bucket != NULL) && (bucket_index < bucket->delivery_bucket_size))
            {
                ter = bucket->list.ter;
                ter[bucket_index].signal_quality = 0;
                ter[bucket_index].signal_strength = 0;
                ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&ter[bucket_index],
                        sizeof(ONS_TERRESTRIAL_DELIVERY));
                bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

                next_index = ter[bucket_index].mfn_next_index;

                bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, next_index,
                    DELIVERY_TYPE_TERRESTRIAL, &bucket_index);
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            while ((bucket != NULL) && (bucket_index < bucket->delivery_bucket_size))
            {
                ter2 = bucket->list.ter2;
                ter2[bucket_index].signal_quality = 0;
                ter2[bucket_index].signal_strength = 0;
                ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&ter2[bucket_index],
                        sizeof(ONS_TERRESTRIAL2_DELIVERY));
                bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

                next_index = ter2[bucket_index].mfn_next_index;

                bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, next_index,
                    DELIVERY_TYPE_TERRESTRIAL2, &bucket_index);
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            while ((bucket != NULL) && (bucket_index < bucket->delivery_bucket_size))
            {
                isdbt = bucket->list.isdbt;
                isdbt[bucket_index].signal_quality = 0;
                isdbt[bucket_index].signal_strength = 0;
                isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&isdbt[bucket_index],
                        sizeof(ONS_ISDBT_DELIVERY));
                bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

                next_index = isdbt[bucket_index].mfn_next_index;

                bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, next_index,
                    DELIVERY_TYPE_ISDB_TERRESTRIAL, &bucket_index);
            }
            break;
        }

        default:
            DBS_LOG_ERROR(("ONSUTIL_TerRemoveMfnDeliverySignalValue: "
                "Invalid delivery type[%d]", bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

//#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

void ONSUTIL_ConvertDeliveryTypeToServiceDeliveryType(DELIVERY_TYPE del_type,
        ULONG *srv_del_type)
{
    switch(del_type)
    {
        case DELIVERY_TYPE_SATELLITE:
            *srv_del_type = SERVICE_DELIVERY_TYPE_SAT;
            break;

        case DELIVERY_TYPE_CABLE:
            *srv_del_type = SERVICE_DELIVERY_TYPE_CABLE;
            break;

        /* As DELIVERY_TYPE_TERRESTRIAL2 is not exposed to EPG so in this case
         * also srv_del_type is changed to SERVICE_DELIVERY_TYPE_TERRESTRIAL*/
        case DELIVERY_TYPE_TERRESTRIAL:
            *srv_del_type = SERVICE_DELIVERY_TYPE_TERRESTRIAL;
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            *srv_del_type = SERVICE_DELIVERY_TYPE_TERRESTRIAL2;
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            *srv_del_type = SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL;
            break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            *srv_del_type = SERVICE_DELIVERY_TYPE_ATSC_TERRESTRIAL;
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default :
            *srv_del_type = SERVICE_DELIVERY_TYPE_NONE;
            break;
    }
}

#ifdef FEATURE_FFS
STATUS ONSUTIL_GetDeliveryFileName(DELIVERY_TYPE delivery_type,
        UBYTE* file_name)
{
    STATUS status = OK;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetDeliveryFileName");
    DBS_LOG_FN_ENTRY();

    switch (delivery_type)
    {
        case DELIVERY_TYPE_SATELLITE:
        {
            APIStrCpy(file_name, (const UBYTE*)ONS_FFS_SAT_INITIAL_FILE_NAME);
            break;
        }

        case DELIVERY_TYPE_CABLE:
        {
            APIStrCpy(file_name, (const UBYTE*)ONS_FFS_CAB_INITIAL_FILE_NAME);
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL:
        {
            APIStrCpy(file_name, (const UBYTE*)ONS_FFS_TER_INITIAL_FILE_NAME);
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            APIStrCpy(file_name, (const UBYTE*)ONS_FFS_TER2_INITIAL_FILE_NAME);
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            APIStrCpy(file_name, (const UBYTE*)ONS_FFS_ISDBT_INITIAL_FILE_NAME);
            break;
        }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
        {
            APIStrCpy(file_name, (const UBYTE*)ONS_FFS_ATSCT_INITIAL_FILE_NAME);
            break;
        }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            status = ERROR;
            DBS_LOG_ERROR(("GetDeliveryFileName: "
                "Not Suppported Delivery Type[%d]", delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return status;
}


STATUS ONSUTIL_FFSReadCache(STORED_SERVICE* ons)
{
    STATUS      status              = ERROR;
    FFS_ERROR   ffs_status          = FFS_ERR_NOT_SUPPORTED;
    ULONG       file_id             = 0;
    ULONG       delivery_type       = 0;
    ULONG       cache_size          = 0;
    UBYTE       header_checksum     = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_FFSReadCache");
    DBS_LOG_FN_ENTRY();

    ffs_status = STORAGE_API_GetFile((UBYTE*)ONS_FFS_SERVICE_INFO_FILE_NAME,
                    O_RDONLY, 0, FALSE, &file_id);
    DBS_LOG_INFO1(("ONSUTIL_FFSReadCache: ffs_status[%d] file_id[%d]",
                ffs_status, file_id));

    if (ffs_status == FFS_ERR_OK)
    {
        cache_size = sizeof(STORED_SERVICE_HEADER);
        ffs_status = STORAGE_API_ReadFile(file_id, 0, (UBYTE*)ons->header, &cache_size);

        if (ffs_status == FFS_ERR_OK)
        {
            header_checksum = STORAGE_API_CheckSum(ons->header, sizeof(STORED_SERVICE_HEADER));
            if (header_checksum == (ons->header->checksum & ONS_CHECKSUM_MASK))
            {
                /* After reading the header initialise the content tag */
                ONSUTIL_InitialiseContentTag(ons);

                for (delivery_type = 0; delivery_type < DELIVERY_TYPE_MAX;
                    delivery_type++)
                {
                    status = FFSReadDeliveryCache(ons, delivery_type);
                    if (status != OK)
                    {
                         DBS_LOG_ERROR(("ONSUTIL_FFSReadCache: "
                            "Error in reading delivery cache for type[%d]"
                            "- status[%d]", delivery_type, status));
                         break;
                    }
                }

                status = FFSReadServiceCache(ons, file_id);
                if (status == OK)
                {
                    DBS_LOG_INFO3(("ONSUTIL_FFSReadCache: Service Cache is updated"));
                }
                else
                {
                    DBS_LOG_ERROR(("ONSUTIL_FFSReadCache: "
                        "Unable to read ffs service data - status[0x%x]", status));
                }
            }
            else
            {
                status = ONS_ERROR_DATA_CORRUPTED;
                DBS_LOG_ERROR(("ONSUTIL_FFSReadCache: "
                    "Service Info Header Checksum matching failed"));
            }
        }
        else
        {
            DBS_LOG_ERROR(("ONSUTIL_FFSReadCache: Unable to read ffs header data"));
        }
        STORAGE_API_CloseFile(file_id);
    }
    else
    {
        DBS_LOG_ERROR(("ONSUTIL_FFSReadCache: "
            "ONS File Not Present - ffs_status[%d]", ffs_status));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSUTIL_FFSWriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
        USHORT* modified_slots)
{
    STATUS      status              = ERROR;
    FFS_ERROR   ffs_status          = FFS_ERR_NOT_SUPPORTED;
    ULONG       file_id             = 0;
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    ULONG       start_time          = 0;
    ULONG       end_time            = 0;
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    DBS_DECLARE_FUNCTION("ONSUTIL_FFSWriteCache");
    DBS_LOG_FN_ENTRY();

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    APIGetOSTime(&start_time);
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    ffs_status = STORAGE_API_GetFile((UBYTE*)ONS_FFS_SERVICE_INFO_FILE_NAME,
        O_WRONLY, 0, FALSE, &file_id);
    DBS_LOG_INFO3(("ONSUTIL_FFSWriteCache: STORAGE_API_GetFile: ffs_status[%d]",
            ffs_status));

    if (ffs_status == FFS_ERR_OK)
    {
        status = FFSWriteDeliveryCache(ons);
        if (status == OK)
        {
            /* Open the service cache file and then write the service cache first
               And write the delivery cache and then write service cache header */
            if (modified_slot_count == EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
            {
                status = FFSWriteServiceCache(ons, file_id);
            }
            else
            {
                if ((modified_slots != NULL) && (modified_slot_count != 0))
                {
                    status = FFSWriteServiceCacheSlots(ons, file_id,
                                modified_slot_count, modified_slots);
                }
                else
                {
                    DBS_LOG_ERROR(("ONSUTIL_FFSWriteCache: "
                        "Modified Slots list is NULL"));
                    /* Do not change the status as ERROR as we can commit
                       only delivery with out modifying the service info
                       in which case the service header has to be written
                       again for power failure (modfied time)*/
                }
            }
        }
        if (status == OK)
        {
            /* Update Check Sum before writing the header */
            ons->header->checksum = STORAGE_API_CheckSum(ons->header,
                                        sizeof(STORED_SERVICE_HEADER));

            /* Write the header which has to be written at the last after
               writing all other data */
            ffs_status = STORAGE_API_WriteFile(file_id, 0, (UBYTE*)ons->header,
                            sizeof(STORED_SERVICE_HEADER));
            if (ffs_status == FFS_ERR_OK)
            {
                DBS_LOG_INFO3(("ONSUTIL_FFSWriteCache: "
                    "Service Cache is updated"));

            }
            else
            {
                DBS_LOG_ERROR(("ONSUTIL_FFSWriteCache: "
                    "Unable to write ffs service header data status[%d]"
                    "ffs_status[%d]", ffs_status, status));
            }
        }
        else
        {
            DBS_LOG_ERROR(("ONSUTIL_FFSWriteCache: "
                "Unable to write ffs header data"));
        }
        STORAGE_API_CloseFile(file_id);
    }
    else
    {
        DBS_LOG_ERROR(("ONSUTIL_FFSWriteCache: "
            "ONS File Not Present - ffs_status[%d]", ffs_status));
    }

    /* Used only for debuging */
    if (status != OK)
    {
        DBS_LOG_ERROR(("ONSUTIL_FFSWriteCache: "
            "Failed to write - Forcibly Craching Here"));
        ONSDB_ASSERT;
    }
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    APIGetOSTime(&end_time);
    PROFILE_ONS_MSG(("PROFILE: ONSUTIL_FFSWriteCache: "
        "Total Time Take to write Complete ONS Cache[%d] Ticks",
        end_time - start_time));
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

void ONSUTIL_InitialiseContentTag(STORED_SERVICE* ons)
{
    DBS_DECLARE_FUNCTION("ONSUTIL_InitialiseContentTag");
    DBS_LOG_FN_ENTRY();

    switch (ons->header->content_tag)
    {
        case ONS_CONTENT_TAG_2:
            ConvertServiceTagToServiceCache = ConvertServiceTag2ToServiceCache;
            ConvertServiceCacheToServiceTag = ConvertServiceCacheToServiceTag2;
            break;

        default:
            DBS_LOG_ERROR(("ONSUTIL_InitialiseContentTag: Content Tag [%d] is "
                "not supported - Considering default", ons->header->content_tag));

        case ONS_CONTENT_TAG_1:
            ConvertServiceTagToServiceCache = ConvertServiceTag1ToServiceCache;
            ConvertServiceCacheToServiceTag = ConvertServiceCacheToServiceTag1;
            break;
    }
    DBS_LOG_INFO3(("ONSUTIL_InitialiseContentTag: tag[%d]",
        ons->header->content_tag));
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

ULONG ONSUTIL_GetServiceListFileSize(STORED_SERVICE *ons)
{
    ULONG file_size = 0;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetServiceListFileSize");
    DBS_LOG_FN_ENTRY();

    switch (ons->header->content_tag)
    {
        case ONS_CONTENT_TAG_1:
        {
            file_size = sizeof(STORED_SERVICE_HEADER) +
                        sizeof(STORED_SERVICE_INFO_TAG_1) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
            if ((EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME % 4) != 3)
            {
                DBS_LOG_ERROR(("ONSUTIL_GetServiceListFileSize: "
                    "\n-----------------------------------------------------------------------------------------------------"));
                DBS_LOG_ERROR(("ONSUTIL_GetServiceListFileSize: "
                    "ERROR !!! Major error in memcfg declartion for EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME  = %d !!! ERROR",
                    EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME));
                DBS_LOG_ERROR(("ONSUTIL_GetServiceListFileSize: "
                    "ERROR !!! Forcibily crashing as structure padding might go wrong with this memcfg configurtion    !!!"));
                ONSDB_ASSERT;
                file_size = 0;
            }
            break;
        }

        case ONS_CONTENT_TAG_2:
        {
            file_size = sizeof(STORED_SERVICE_HEADER) +
                        sizeof(STORED_SERVICE_INFO_TAG_2) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
            if ((EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME % 4) != 0)
            {
                DBS_LOG_ERROR(("ONSUTIL_GetServiceListFileSize: "
                    "\n-----------------------------------------------------------------------------------------------------"));
                DBS_LOG_ERROR(("ONSUTIL_GetServiceListFileSize: "
                    "ERROR !!! Major error in memcfg declartion for EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME  = %d !!! ERROR",
                    EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME));
                DBS_LOG_ERROR(("ONSUTIL_GetServiceListFileSize: "
                    "ERROR !!! Forcibily crashing as structure padding might go wrong with this memcfg configurtion    !!!"));
                ONSDB_ASSERT;
                file_size = 0;
            }
            break;
        }

        default:
            DBS_LOG_ERROR(("ONSUTIL_GetServiceListFileSize: "
                "\n-----------------------------------------------------------------------------------------------------"));
            DBS_LOG_ERROR(("ONSUTIL_GetServiceListFileSize: "
                "ERROR !!! Client Configuration CLIENT_ONS_FLASH_STORAGE_CONTENT_TAG is not supported !!! ERROR"));
            ONSDB_ASSERT;
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return file_size;
}

void ONSUTIL_GetNextDeliveryFileName(DELIVERY_TYPE delivery_type,
    UBYTE* file_name)
{
    GetNextDeliveryFileName(delivery_type, file_name);
}

#endif /* FEATURE_FFS */

/*******************************************************************************
 *                          Local Function Definitions                        *
 ******************************************************************************/
#if 0
static BOOLEAN IsValidServiceSlot(STORED_SERVICE* ons, USHORT slot)
{
    BOOLEAN is_valid = TRUE;
    UBYTE delivery_type = DELIVERY_TYPE_MAX;
    USHORT slot_in_bucket = 0;
    ONS_DELIVERY_BUCKET *bucket = NULL;

    delivery_type = ONS_DELIVERY_TYPE(ons->service_info[slot].flag_delivery_type);

    if (delivery_type >= DELIVERY_TYPE_MAX ||
        (ons->service_info[slot].service_id == 0x0000 ||
         ons->service_info[slot].service_id == 0xffff))
    {
        is_valid = FALSE;
    }

    if (TRUE == is_valid)
    {
        bucket = ONSUTIL_FindDeliveryBucketForSlot(ons,
            ons->service_info[slot].delivery_list_index, delivery_type,
            &slot_in_bucket);

        if (NULL == bucket || ONSUTIL_GetUsageCount(bucket, slot_in_bucket) == 0)
        {
            is_valid = FALSE;
            DBS_LOG_INFO3(("IsValidServiceSlot: <Corrupted Service Info> "
                "service_id[%d] DeliveryType[%d] Name[%s]",
                ons->service_info[slot].service_id, delivery_type,
                ons->service_info[slot].serv_name));
        }
    }

    return is_valid;
}
#endif

#ifdef FEATURE_SATELLITE_SUPPORT
static DELIVERY_MATCH SatCompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_SATELLITE_DELIVERY*    sat             =   NULL;
    DELIVERY_MATCH              compare_result  =   DELIVERY_MATCH_NONE;

    sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
    if ((sat[bucket_index].usage_count > 0) &&
        (sat[bucket_index].usage_count < 255) &&
        (sat[bucket_index].ts_id       == desc->delivery.sat.ts_id) &&
        (sat[bucket_index].network_id  == desc->delivery.sat.network_id) &&
        (sat[bucket_index].flag        == desc->delivery.sat.flag) &&
        (sat[bucket_index].frequency   == desc->delivery.sat.frequency) &&
        (sat[bucket_index].satellite_id == desc->delivery.sat.satellite_id) &&
        (sat[bucket_index].symbol_rate_fec_inner ==
                                    desc->delivery.sat.symbol_rate_fec_inner))
    {
        compare_result = DELIVERY_MATCH_ALL;
    }
    return compare_result;
}
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
static DELIVERY_MATCH
    AtsctCompareDelivery(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
                        ONS_DELIVERY* desc)
    {
        ONS_ATSCT_DELIVERY*  atsct          = NULL;
        DELIVERY_MATCH        compare_result = DELIVERY_MATCH_NONE;

        atsct = (ONS_ATSCT_DELIVERY*)bucket->list.atsct;
        /* Terrestrial comparison has to be done based on the ts and nw id
           as MFN is supported */
        if ((atsct[bucket_index].usage_count      > 0) &&
            (atsct[bucket_index].usage_count      < 255) &&
            (atsct[bucket_index].ts_id            == desc->delivery.atsct.ts_id) &&
            (atsct[bucket_index].network_id       == desc->delivery.atsct.network_id))
        {
            compare_result = DELIVERY_MATCH_ONLY_TS_NW_ID;
            if (atsct[bucket_index].frequency == desc->delivery.atsct.frequency)
            {
                compare_result = DELIVERY_MATCH_TS_NW_ID_FREQ;
                if (atsct[bucket_index].modulation == desc->delivery.atsct.modulation)
                {
                    compare_result = DELIVERY_MATCH_ALL;
                }
            }
        }
        return compare_result;
    }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

#if 0
static void ConvertStoredFormatToNVRAMFormat(STORED_SERVICE_COMPONENTS* svc_comp,
    NVRAM_OTHER_NETWORK_SERVICE_INFO* nv_svc_info)
{
    nv_svc_info->serv_type = svc_comp->svc_info.serv_type;

    if ((svc_comp->svc_info.flag_delivery_type &
            STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK) != 0)
    {
        nv_svc_info->free_ca_mode = STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK;
    }

    nv_svc_info->free_ca_mode |= ((svc_comp->delivery_info.delivery.sat.flag &
                                    DELIVERY_SAT_ROLL_OFF_FACTOR_MASK) >> 2);

    nv_svc_info->serv_ref.service_id = svc_comp->svc_info.service_id;
    nv_svc_info->serv_ref.transport_stream_id = svc_comp->delivery_info.ts_id;
    nv_svc_info->serv_ref.original_network_id = svc_comp->delivery_info.network_id;

    /* delivery index will not be added here -
       Has to be added after the service is added in the stored list */

    /* Fill in the Service Name in Stored Service*/
    APIStrnCpy((UBYTE *)(nv_svc_info->serv_name),
        (const UBYTE *)(svc_comp->svc_info.serv_name),
        EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);

    ConvertStoredDeliveryToNVRAMDelivery(&svc_comp->delivery_info,
        &nv_svc_info->desc, &nv_svc_info->network_info_index);
}
#endif

static void ConvertStoredDeliveryToNVRAMDelivery(ONS_DELIVERY* delivery_info,
    EPG_DELIVERY_DESC* epg_desc, UBYTE* nw_info)
{
    DELIVERY_DESC   desc          = {0};
    DISEQC_MODE     disec_mode    =  0;
    UBYTE           satellite_id  =  0;

    DBS_DECLARE_FUNCTION("ConvertStoredDeliveryToNVRAMDelivery");
    DBS_LOG_FN_ENTRY();

    ONSUTIL_ConvertToEPGDelivery(delivery_info, &desc, &disec_mode, &satellite_id);

    switch (delivery_info->type)
    {
        /*
         * Actual Content is in the below format
         *
         * --------------------------------------------------------------------------------------------------
         * | Bit-7   | Bit-6             | Bit-5         | Bit-4 | Bit-3 | Bit-2 | Bit-1      | Bit-0       |
         * --------------------------------------------------------------------------------------------------
         * | FEC(in) | modulation_system |west_eash_flag |        FEC(in)        | modulation |polarisation |
         * --------------------------------------------------------------------------------------------------
         *
         */
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
        {
            epg_desc->desc_frequency = delivery_info->delivery.sat.frequency;
            epg_desc->desc_symbol_rate =
                (delivery_info->delivery.sat.symbol_rate_fec_inner >> DELIVERY_SAT_SYMBOL_RATE_SHIFT)
                     & DELIVERY_SAT_SYMBOL_RATE_MASK;
            epg_desc->desc_flags  = 0;
            epg_desc->desc_flags |= GetFECInnerFromDeliveryDesc(
                desc.network.satellite.FEC_inner & DELIVERY_SAT_FEC_INNER_MASK);

            epg_desc->desc_flags |= ((desc.network.satellite.polarisation) & 0x01);
            switch (MODULATION_TYPE(desc.network.satellite.modulation))
            {
                case DVB_MODULATION_QPSK:
                    epg_desc->desc_flags |= 0x02;
                    break;
                case DVB_MODULATION_BPSK:
                    epg_desc->desc_flags |= 0x00;
                    break;
            }
            if (MODULATION_SYSTEM(desc.network.satellite.modulation) == DVB_SYSTEM_DVB_S2)
            {
                epg_desc->desc_flags |= 0x40;
            }
            else
            {
                epg_desc->desc_flags |= 0x00;
            }
            if (desc.network.satellite.west_east_flag != 0)
            {
                epg_desc->desc_flags |= 0x20;
            }
            /* Convert the satellite id to nvramindex.This conversion has to be
            removed if the nvram mapper for converting nvram index to satellite id
            has been completed */
            GetNvramIndexFromSatelliteId(satellite_id,nw_info);

            break;
        }
#endif /* FEATURE_SATELLITE_SUPPORT */

        default:
            DBS_LOG_ERROR(("ConvertStoredDeliveryToNVRAMDelivery: Delivery "
                "Type[%d] is not supported", delivery_info->type));
            ONSDB_ASSERT;
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

#ifdef FEATURE_SATELLITE_SUPPORT
static STATUS GetNvramIndexFromSatelliteId(UBYTE satellite_id,
    UBYTE* nw_info_index)
{
    STATUS                  status                = ERROR;
    UBYTE                   nvram_index           = 0;
    USHORT                  max_network_info      = EPGE_NV_MAX_NETWORK_INFO;
    NVRAM_NETWORK_INFO      nv_network_info       = {0};

    for(nvram_index = 0; nvram_index < max_network_info; nvram_index++)
    {
        if (OK == STORAGE_API_GetNetworkInfo(&nv_network_info, nvram_index))
        {
            if (satellite_id == nv_network_info.network_id)
            {
                *nw_info_index = nvram_index ;
                status = OK;
                break;
            }
        }
    }
    return status;
}

static void SatConvertToStoredDelivery( DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info)
{
    delivery_info->type = DELIVERY_TYPE_SATELLITE;
    delivery_info->delivery.sat.ts_id = delivery_info->ts_id =
                                desc_info->srv_ref.transport_stream_id;
    delivery_info->delivery.sat.network_id = delivery_info->network_id =
                                desc_info->srv_ref.original_network_id;
    delivery_info->delivery.sat.frequency = desc_info->desc.network.satellite.frequency;
    delivery_info->delivery.sat.symbol_rate_fec_inner  =
                                (desc_info->desc.network.satellite.symbol_rate &
                                    DELIVERY_SAT_SYMBOL_RATE_MASK) <<
                                        DELIVERY_SAT_SYMBOL_RATE_SHIFT;
    delivery_info->delivery.sat.symbol_rate_fec_inner |=
                                desc_info->desc.network.satellite.FEC_inner &
                                    DELIVERY_SAT_FEC_INNER_MASK;
    delivery_info->delivery.sat.satellite_id = desc_info->satellite_id;

    /* Flag Variable format for Satellite
     * -------------------------------------------------------------------------------------------------
     * | Bit-7          | Bit-6 | Bit-5 | Bit-4    | Bit-3    | Bit-2    | Bit-1       | Bit-0         |
     * -------------------------------------------------------------------------------------------------
     * | west_east_flag | NA    | NA    | NA       |  DVBS2  &  modulation  (3 bits)   | polarisation  |
     * -------------------------------------------------------------------------------------------------
     */
    delivery_info->delivery.sat.flag =
                                (desc_info->desc.network.satellite.polarisation) &
                                    DELIVERY_SAT_POLARISATION_MASK;
    delivery_info->delivery.sat.flag |=
                                (desc_info->desc.network.satellite.modulation &
                                    DELIVERY_SAT_MODULATION_MASK) <<
                                        DELIVERY_SAT_MODULATION_SHIFT;
    delivery_info->delivery.sat.flag |=
                                (desc_info->desc.network.satellite.west_east_flag &
                                    DELIVERY_SAT_WEST_EAST_MASK) <<
                                        DELIVERY_SAT_WEST_EAST_SHIFT;
}

static void SatCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_SATELLITE_DELIVERY* sat = NULL;

    DBS_DECLARE_FUNCTION("SatCopyDeliveryToBucket");
    DBS_LOG_FN_ENTRY();

    sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
    sat[bucket_index].ts_id = desc->ts_id;
    sat[bucket_index].network_id = desc->network_id;
    sat[bucket_index].satellite_id = desc->delivery.sat.satellite_id;
    sat[bucket_index].flag = desc->delivery.sat.flag;
    sat[bucket_index].frequency = desc->delivery.sat.frequency;
    sat[bucket_index].symbol_rate_fec_inner = desc->delivery.sat.symbol_rate_fec_inner;
    sat[bucket_index].usage_count = 1;
    sat[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                        STORAGE_API_CheckSum((void*)&sat[bucket_index],
                                sizeof(ONS_SATELLITE_DELIVERY));

    CONTENT_DBG(("ts = %d network = %d freq = [0x%x] CheckSum = [0x%x]\n",
        sat[bucket_index].ts_id, sat[bucket_index].network_id,
        sat[bucket_index].frequency, sat[bucket_index].checksum));
    bucket->delivery_count++;
    bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
            ONS_DELIVERY_BUCKET_SIZE_IN_FILE);

    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
    if (bucket->delivery_count > bucket->delivery_bucket_size)
    {
        DBS_LOG_ERROR(("SatCopyDeliveryToBucket: Invalid delivery count[%d] "
            "bucket size[%d]", bucket->delivery_count,
            bucket->delivery_bucket_size));
        ONSDB_ASSERT;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static STATUS SatGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info)
{
    ONS_SATELLITE_DELIVERY* sat     = NULL;
    STATUS                  status  = ERROR;

    DBS_DECLARE_FUNCTION("SatGetDeliveryInfo");
    DBS_LOG_FN_ENTRY();

    sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
    if (sat[bucket_index].usage_count > 0)
    {
        delivery_info->type = DELIVERY_TYPE_SATELLITE;
        delivery_info->delivery.sat = sat[bucket_index];
        delivery_info->ts_id = sat[bucket_index].ts_id;
        delivery_info->network_id = sat[bucket_index].network_id;
        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("SatGetDeliveryInfo: Usage count is 0 for bucket "
            "index[%d]", bucket_index));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
static void AtsctCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index, ONS_DELIVERY* desc)
    {
        ONS_ATSCT_DELIVERY* atsct = NULL;

        DBS_DECLARE_FUNCTION("AtsctCopyDeliveryToBucket");
        DBS_LOG_FN_ENTRY();

        atsct = (ONS_ATSCT_DELIVERY*)bucket->list.atsct;

        atsct[bucket_index].ts_id = desc->ts_id;
        atsct[bucket_index].network_id = desc->network_id;
        atsct[bucket_index].frequency = desc->delivery.atsct.frequency;
        atsct[bucket_index].modulation = desc->delivery.atsct.modulation;
        atsct[bucket_index].usage_count = 1;
        atsct[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                            STORAGE_API_CheckSum((void*)&atsct[bucket_index],
                                sizeof(ONS_ATSCT_DELIVERY));
        bucket->delivery_count++;
        bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
                ONS_DELIVERY_BUCKET_SIZE_IN_FILE);

        bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
        if (bucket->delivery_count > bucket->delivery_bucket_size)
        {
            DBS_LOG_ERROR(("AtsctCopyDeliveryToBucket: "
                "Invalid delivery count[%d] bucket size[%d]",
                bucket->delivery_count, bucket->delivery_bucket_size));
            ONSDB_ASSERT;
        }
        DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    }

static void AtsctConvertToStoredDelivery(DELIVERY_DESC_INFO* desc_info,
        ONS_DELIVERY* delivery_info)
{
    delivery_info->type = DELIVERY_TYPE_ATSC_TERRESTRIAL;
    delivery_info->delivery.atsct.ts_id =
            delivery_info->ts_id = desc_info->srv_ref.transport_stream_id;
    delivery_info->delivery.atsct.network_id =
            delivery_info->network_id = desc_info->srv_ref.original_network_id;

    delivery_info->delivery.atsct.frequency =
            desc_info->desc.network.atsc_terrestrial_delivery.frequency;
    delivery_info->delivery.atsct.modulation =
            desc_info->desc.network.atsc_terrestrial_delivery.modulation;
}

static STATUS AtsctGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index, ONS_DELIVERY* delivery_info)
{
    ONS_ATSCT_DELIVERY* atsct   = NULL;
    STATUS              status  = ERROR;

    DBS_DECLARE_FUNCTION("AtsctGetDeliveryInfo");
    DBS_LOG_FN_ENTRY();

    atsct = (ONS_ATSCT_DELIVERY*)bucket->list.atsct;
    if (atsct[bucket_index].usage_count > 0)
    {
        delivery_info->type = DELIVERY_TYPE_ATSC_TERRESTRIAL;
        delivery_info->delivery.atsct = atsct[bucket_index];
        delivery_info->ts_id = atsct[bucket_index].ts_id;
        delivery_info->network_id = atsct[bucket_index].network_id;
        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("AtsctGetDeliveryInfo: Usage count is 0 for bucket "
            "index[%d]", bucket_index));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static void AtsctConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
        DELIVERY_DESC* desc)
{
    desc->network.atsc_terrestrial_delivery.frequency =
        delivery_info->delivery.atsct.frequency;

    desc->network.atsc_terrestrial_delivery.modulation =
        delivery_info->delivery.atsct.modulation;
}

static USHORT AtsctIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index)
{
    ONS_ATSCT_DELIVERY   *atsct         = NULL;
    USHORT                 usage_count   = ONS_INVALID_SLOT_ID;

    atsct = bucket->list.atsct;
    atsct[bucket_index].usage_count++;
    atsct[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&atsct[bucket_index],
                            sizeof(ONS_ATSCT_DELIVERY));
    usage_count = atsct[bucket_index].usage_count;
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    return usage_count;
}

static USHORT AtsctDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index)
{
    ONS_ATSCT_DELIVERY* atsct       = NULL;
    USHORT              usage_count = ONS_INVALID_SLOT_ID;

    DBS_DECLARE_FUNCTION("AtsctDecrementUsageCount");
    DBS_LOG_FN_ENTRY();

    atsct = (ONS_ATSCT_DELIVERY*)bucket->list.atsct;
    if (atsct[bucket_index].usage_count > 0)
    {
        atsct[bucket_index].usage_count--;
        usage_count = atsct[bucket_index].usage_count;
        if (atsct[bucket_index].usage_count == 0)
        {
            TerRemoveEntry(bucket, bucket_index);
        }
        else
        {
            atsct[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&atsct[bucket_index],
                                        sizeof(ONS_ATSCT_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
        }

    }
    else
    {
        DBS_LOG_ERROR(("AtsctDecrementUsageCount: Invalid Usage Count[%d] "
            "bucket index[%d]", atsct[bucket_index].usage_count,
            bucket_index));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return usage_count;
}
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

static UBYTE GetEPGDeliveryType(ONS_DELIVERY* delivery_info)
{
    UBYTE tag = SATELLITE_DELIVERY_TAG;

    DBS_DECLARE_FUNCTION("GetEPGDeliveryType");
    DBS_LOG_FN_ENTRY();

    switch (delivery_info->type)
    {
        case DELIVERY_TYPE_SATELLITE:
            tag = SATELLITE_DELIVERY_TAG;
            break;

        case DELIVERY_TYPE_CABLE:
            tag = CABLE_DELIVERY_TAG;
            break;

        case DELIVERY_TYPE_TERRESTRIAL:
            tag = TERRESTRIAL_DELIVERY_TAG;
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            tag = T2_TERRESTRIAL_DELIVERY_TAG;
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            tag = ISDBTb_DELIVERY_TAG;
            break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            tag = ATSC_TERRESTRIAL_DELIVERY_TAG;
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("GetEPGDeliveryType: Invalid Delivery type[%d]",
                delivery_info->type));
            ONSDB_ASSERT;
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return tag;
}

#ifdef FEATURE_SATELLITE_SUPPORT
static void getOribitalPosAndDisecqMode(UBYTE satellite_id, USHORT* orbital_pos,
    DISEQC_MODE* disec_mode)
{
    STATUS                  status          =   ERROR;
    BOOLEAN                 is_found        =   FALSE;
    USHORT                  nv_index        =   0;
    NVRAM_NETWORK_INFO      nv_nw_info      =   {0};
    CLIENT_NETWORK_INFO     client_nw_info  =   {{0}};
    USHORT                  max_network_info      = EPGE_NV_MAX_NETWORK_INFO;

    for (nv_index = 0; nv_index < max_network_info; nv_index++)
    {
        status = STORAGE_API_GetNetworkInfo(&nv_nw_info, nv_index);
        if (satellite_id == nv_nw_info.network_id)
        {
            *disec_mode = nv_nw_info.diseqc_mode;
            is_found = TRUE;
            break;
        }
    }

    if (is_found == FALSE)
    {
        /* If satellite id is not mapped, disecmode shall be made none */
        *disec_mode = DISEQC_MODE_NONE;
    }

    if (CLIENT_EntryPointType() != IP_DELIVERY_TAG)
    {
        status = CLIENT_GetClientNetworkInfo(satellite_id, &client_nw_info);
        if (status == OK)
        {
            *orbital_pos = client_nw_info.tuning_data.network.satellite.orbital_position;
        }
    }
}

static void SatConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc, DISEQC_MODE* disec_mode, UBYTE* satellite_id)
{
    desc->network.satellite.frequency = delivery_info->delivery.sat.frequency;
    desc->network.satellite.symbol_rate =
                    (delivery_info->delivery.sat.symbol_rate_fec_inner >>
                        DELIVERY_SAT_SYMBOL_RATE_SHIFT) &
                            DELIVERY_SAT_SYMBOL_RATE_MASK;
    desc->network.satellite.FEC_inner =
                    delivery_info->delivery.sat.symbol_rate_fec_inner &
                        DELIVERY_SAT_FEC_INNER_MASK;
    desc->network.satellite.polarisation =
                    delivery_info->delivery.sat.flag &
                        DELIVERY_SAT_POLARISATION_MASK;
    desc->network.satellite.modulation =
                    (delivery_info->delivery.sat.flag >>
                        DELIVERY_SAT_MODULATION_SHIFT) &
                            DELIVERY_SAT_MODULATION_MASK;
    desc->network.satellite.west_east_flag =
                    (delivery_info->delivery.sat.flag >>
                        DELIVERY_SAT_WEST_EAST_SHIFT) &
                            DELIVERY_SAT_WEST_EAST_MASK;
    getOribitalPosAndDisecqMode(delivery_info->delivery.sat.satellite_id,
                                &desc->network.satellite.orbital_position,
                                disec_mode);
    *satellite_id  = delivery_info->delivery.sat.satellite_id;

}

static USHORT SatIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_SATELLITE_DELIVERY*    sat             =   NULL;
    USHORT                      usage_count     =   ONS_INVALID_SLOT_ID;

    sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
    sat[bucket_index].usage_count++;
    sat[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&sat[bucket_index],
                            sizeof(ONS_SATELLITE_DELIVERY));
    usage_count = sat[bucket_index].usage_count;
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    return usage_count;
}

static USHORT SatDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_SATELLITE_DELIVERY* sat         = NULL;
    USHORT                  usage_count = ONS_INVALID_SLOT_ID;

    DBS_DECLARE_FUNCTION("SatDecrementUsageCount");
    DBS_LOG_FN_ENTRY();

    sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
    if (sat[bucket_index].usage_count > 0)
    {
        sat[bucket_index].usage_count--;
        if (sat[bucket_index].usage_count == 0)
        {
            /* None of the services is using this delivery slot so reset it */
            memset(&sat[bucket_index], 0, sizeof(ONS_SATELLITE_DELIVERY));
            bucket->delivery_count--;
            bucket->checksum = STORAGE_API_CheckSum(
                            (void*)bucket, ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
        }
        sat[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&sat[bucket_index],
                            sizeof(ONS_SATELLITE_DELIVERY));
        usage_count = sat[bucket_index].usage_count;
        bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
    }
    else
    {
        DBS_LOG_ERROR(("SatDecrementUsageCount: Invalid Usage Count[%d] "
            "bucket index[%d]", sat[bucket_index].usage_count, bucket_index));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return usage_count;
}

static UBYTE GetFECInnerFromDeliveryDesc(UBYTE FEC_inner)
{
    UBYTE desc_flags = 0;

    DBS_DECLARE_FUNCTION("GetFECInnerFromDeliveryDesc");
    DBS_LOG_FN_ENTRY();

    switch(FEC_inner)
    {
        case DVB_FEC_INNER_UNDEFINED:   desc_flags |= 0x00;     break;
        case DVB_FEC_INNER_1_2:         desc_flags |= 0x04;     break;
        case DVB_FEC_INNER_2_3:         desc_flags |= 0x08;     break;
        case DVB_FEC_INNER_3_4:         desc_flags |= 0x0C;     break;
        case DVB_FEC_INNER_5_6:         desc_flags |= 0x10;     break;
        case DVB_FEC_INNER_7_8:         desc_flags |= 0x14;     break;
        case DVB_FEC_INNER_NONE:        desc_flags |= 0x18;     break;
        case DVB_FEC_INNER_1_3:         desc_flags |= 0x1C;     break;
        case DVB_FEC_INNER_1_4:         desc_flags |= 0x80;     break;
        case DVB_FEC_INNER_2_4:         desc_flags |= 0x84;     break;
        case DVB_FEC_INNER_2_5:         desc_flags |= 0x88;     break;
        case DVB_FEC_INNER_3_5:         desc_flags |= 0x8C;     break;
        case DVB_FEC_INNER_4_5:         desc_flags |= 0x90;     break;
        case DVB_FEC_INNER_8_9:         desc_flags |= 0x94;     break;
        case DVB_FEC_INNER_9_10:        desc_flags |= 0x98;     break;
        default:
            DBS_LOG_ERROR(("GetFECInnerFromDeliveryDesc: Invalid FEC Inner "
                "value[0x%x]", FEC_inner));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return desc_flags;
}
#endif /* FEATURE_SATELLITE_SUPPORT */

UBYTE GetFECInnerFromEPGDeliveryDesc(ULONG desc_flags)
{
    UBYTE FEC_inner = 0;

    DBS_DECLARE_FUNCTION("GetFECInnerFromEPGDeliveryDesc");
    DBS_LOG_FN_ENTRY();

    /*
     * The 3rd, 4th, 5th and 8th bits are used for FEC_inner
     * |1|0|0|1|1|1|0|0|
     */
    switch(desc_flags & 0x9C)
    {
        case 0x00:  FEC_inner = DVB_FEC_INNER_UNDEFINED;    break;
        case 0x04:  FEC_inner = DVB_FEC_INNER_1_2;          break;
        case 0x08:  FEC_inner = DVB_FEC_INNER_2_3;          break;
        case 0x0C:  FEC_inner = DVB_FEC_INNER_3_4;          break;
        case 0x10:  FEC_inner = DVB_FEC_INNER_5_6;          break;
        case 0x14:  FEC_inner = DVB_FEC_INNER_7_8;          break;
        case 0x18:  FEC_inner = DVB_FEC_INNER_NONE;         break;
        case 0x1C:  FEC_inner = DVB_FEC_INNER_1_3;          break;
        case 0x80:  FEC_inner = DVB_FEC_INNER_1_4;          break;
        case 0x84:  FEC_inner = DVB_FEC_INNER_2_4;          break;
        case 0x88:  FEC_inner = DVB_FEC_INNER_2_5;          break;
        case 0x8C:  FEC_inner = DVB_FEC_INNER_3_5;          break;
        case 0x90:  FEC_inner = DVB_FEC_INNER_4_5;          break;
        case 0x94:  FEC_inner = DVB_FEC_INNER_8_9;          break;
        case 0x98:  FEC_inner = DVB_FEC_INNER_9_10;         break;
        default:
            DBS_LOG_ERROR(("GetFECInnerFromEPGDeliveryDesc: Invalid FEC Inner "
                "value for the flag - desc_flags[0x%x]", desc_flags));

            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return FEC_inner;
}

static void GetDeliveryCount(STORED_SERVICE* ons, DELIVERY_TYPE type,
    ULONG count_mask, USHORT* delivery_count, USHORT* delivery_size)
{
    ONS_DELIVERY_BUCKET*   bucket          =   NULL;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    USHORT                  bucket_index    =   0;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

    DBS_DECLARE_FUNCTION("GetDeliveryCount");
    DBS_LOG_FN_ENTRY();

    *delivery_count = 0;
    *delivery_size = 0;

    if (type < DELIVERY_TYPE_MAX)
    {
        bucket = ons->delivery_bucket_list[type];
    }

    while (bucket != NULL)
    {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
        if ((count_mask & MASK_DELIVERY_COUNT_UNIQUE) &&
            (IsTerrestrial(type) == TRUE) )
        {
            /* UNIQUE - Do not count additional delivery only for terrestrial */
            *delivery_size  += bucket->delivery_bucket_size;
            for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
                bucket_index++)
            {
                if ((ONSUTIL_GetUsageCount(bucket, bucket_index) > 0) &&
                    (ONSUTIL_IsAdditionalDelivery(bucket, bucket_index) == FALSE))
                {
                    (*delivery_count)++;
                }
            }
        }
        else
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
        {
            /* Count all delivery - same as bucket header */
            *delivery_count += bucket->delivery_count;
            *delivery_size  += bucket->delivery_bucket_size;
        }
        DBS_LOG_INFO3(("GetDeliveryCount: count[%d] size[%d] next[%p]",
            bucket->delivery_count, bucket->delivery_bucket_size,
            bucket->next_bucket ? bucket->next_bucket : 0));

        bucket = (ONS_DELIVERY_BUCKET*)bucket->next_bucket;
    }
    DBS_LOG_INFO3(("GetDeliveryCount: Total: Delivery Type[%d] Number of "
        "Delivery present[%d] Max Delivery Slots allocated[%d]", type,
        *delivery_count, *delivery_size));
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static USHORT GetMaxDeliveryBucketSize(DELIVERY_TYPE type,
        USHORT current_delivery_size, USHORT total_delivery_count)
    {
        USHORT bucket_size = 0;
        USHORT max_delivery_size = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;

        DBS_DECLARE_FUNCTION("GetMaxDeliveryBucketSize");
        DBS_LOG_FN_ENTRY();

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
        if(IsTerrestrial(type) == TRUE)
        {
            /* Add BAT sevices */
            max_delivery_size += EPGE_DVBSIM_MAX_NUM_SERVICES;

            /* Multiply by the number of delvieries per TS (additional) */
            max_delivery_size *= EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES;
        }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

        /* First - Check the size allocated to current delivery */
        if (current_delivery_size < max_delivery_size)
        {
            /* Second -  Check the total delivery counts present in all
               delivery types */
            if (total_delivery_count < max_delivery_size)
            {
                bucket_size = max_delivery_size - current_delivery_size;
                if (bucket_size > ONS_MAX_DELIVERY_BUCKET_SIZE)
                {
                    bucket_size = ONS_MAX_DELIVERY_BUCKET_SIZE;
                }
            }
            else
            {
                DBS_LOG_ERROR(("GetMaxDeliveryBucketSize: Total Delivery Counts"
                    " (all delivery types) is greater than number of services"));
            }
        }
        else
        {
            DBS_LOG_ERROR(("GetMaxDeliveryBucketSize: Current Delivery list Size"
                "is greater than number of services"));
        }

        DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
        return bucket_size;
    }

static STATUS DeliveryIteratorGetDelivery(STORED_SERVICE *ons,
    DELIVERY_TYPE *iterator_delivery_type, DELIVERY_TYPE *cur_delivery_type,
    SHORT *delivery_index, ONS_DELIVERY *delivery_info)
{
    STATUS                  status                  = ERROR;
    ONS_DELIVERY_BUCKET*   bucket                  = NULL;
    USHORT                  bucket_index            = 0;
    USHORT                  valid_del_index         = ONS_INVALID_SLOT_ID;

    if (*delivery_index >= 0)
    {
        valid_del_index = (USHORT)*delivery_index;
    }

    /* Loop to traverse all available delivery descriptor types */
    while ((valid_del_index != ONS_INVALID_SLOT_ID) &&
            (*cur_delivery_type < DELIVERY_TYPE_MAX))
    {
        bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, *delivery_index,
            *cur_delivery_type, &bucket_index);

        /* Loop for traversing in all the buckets which belong to a single delivery
         * descriptor type */
        while (bucket != NULL)
        {
            /* Loop for traversing inside the bucket */
            while (bucket_index < bucket->delivery_bucket_size)
            {
                if (ONSUTIL_GetUsageCount(bucket, bucket_index) > 0)
                {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
                    if (ONSUTIL_IsAdditionalDelivery(bucket, bucket_index) ==
                            FALSE)
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
                    {
                        ONSUTIL_GetDeliveryInfo(bucket, bucket_index,
                            delivery_info);
                        status = OK;
                        break;
                    }
                }

                (*delivery_index)++;
                bucket_index++;
            }

            if (status == OK)
            {
                break;
            }
            bucket = (ONS_DELIVERY_BUCKET*)bucket->next_bucket;
        }

        if (status == OK)
        {
            break;
        }

        if (*iterator_delivery_type != DELIVERY_TYPE_ALL)
        {
            break;
        }
        (*cur_delivery_type)++;
        *delivery_index = 0;
    }

    return status;
}

//#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static USHORT SetDeliveryInfoAtFirstFreeSlot(STORED_SERVICE *ons,
ONS_DELIVERY *desc, UBYTE flag)
{
    USHORT desc_index = 0;
    USHORT bucket_index = 0;
    BOOLEAN is_added = FALSE;
    ONS_DELIVERY_BUCKET *bucket = NULL;
    ONS_DELIVERY_BUCKET *prev_bucket = NULL;

    bucket = ons->delivery_bucket_list[desc->type];

    while (bucket != NULL)
    {
        /* Complete bucket is full, there are no free slots, so navigate to the
           next bucket and coninue */
        if (bucket->delivery_count == bucket->delivery_bucket_size)
        {
            prev_bucket = bucket;
            bucket = bucket->next_bucket;
        }
        else
        {
            /* Free slots present in this bucket - so break here */
            break;
        }
    }

    if (bucket != NULL)
    {
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
            bucket_index++, desc_index++)
        {
            if (ONSUTIL_GetUsageCount(bucket, bucket_index) == 0)
            {
                /* Free slot found - add the delivery here */
                ONSUTIL_CopyDeliveryToBucket(desc->type, bucket, bucket_index,
                    desc);
                ONSUTIL_MarkDeliveryFlag(bucket, bucket_index, flag);
                is_added = TRUE;
                break;
            }
        }
    }

    if ((is_added == FALSE) && (prev_bucket != NULL))
    {
        /* Add a new bucket */
        prev_bucket->next_bucket = ONSUTIL_AllocateDeliveryBucket(ons,
            desc->type);
        if (prev_bucket->next_bucket != NULL)
        {
            bucket = prev_bucket->next_bucket;
            bucket_index = 0;
            ONSUTIL_CopyDeliveryToBucket(desc->type, bucket, bucket_index,
                desc);
            ONSUTIL_MarkDeliveryFlag(bucket, bucket_index, flag);
            /* desc_index  will be incremented already so no need to increment */
        }
        else
        {
            desc_index = ONS_INVALID_SLOT_ID;
        }
    }

    return desc_index;
}

/* This function removes the currently pointer delivery in list 'ter' and
   replaces it with next MFN TS index of the removed delivery. This will be
   done only if there is a valid next delivery for the give 'ter' pointer.
   'ter' pointer is used as input and the same is modified */
static STATUS RemoveAndReplaceAdditionalDelivery(STORED_SERVICE *ons,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index)
{
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ONS_TERRESTRIAL_DELIVERY     *next_ter_entry       = NULL;
    ONS_TERRESTRIAL2_DELIVERY    *next_ter2_entry    = NULL;
    ONS_ISDBT_DELIVERY           *next_isdbt_entry   = NULL;
    ONS_DELIVERY_BUCKET          *next_index_bucket  = NULL;
    USHORT next_bucket_index    =   ONS_INVALID_SLOT_ID;
    USHORT next_index = 0;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("RemoveAndReplaceAdditionalDelivery");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("RemoveAndReplaceAdditionalDelivery : delivery_type[%d]",
        bucket->delivery_type));

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            next_index = bucket->list.ter[bucket_index].mfn_next_index;
            next_index_bucket = ONSUTIL_FindDeliveryBucketForSlot(ons,
                next_index, DELIVERY_TYPE_TERRESTRIAL, &next_bucket_index);
            if ((next_index_bucket != NULL) &&
                (next_bucket_index != ONS_INVALID_SLOT_ID))
            {
                /* Copy the Next Entry */
                next_ter_entry = &next_index_bucket->list.ter[next_bucket_index];
                bucket->list.ter[bucket_index].frequency = next_ter_entry->frequency;
                bucket->list.ter[bucket_index].bandwidth = next_ter_entry->bandwidth;
                bucket->list.ter[bucket_index].code_rate_guard =
                                                next_ter_entry->code_rate_guard;
                bucket->list.ter[bucket_index].hie_cons_trans =
                                                next_ter_entry->hie_cons_trans;
                bucket->list.ter[bucket_index].signal_quality =
                                                next_ter_entry->signal_quality;
                bucket->list.ter[bucket_index].signal_strength=
                                                next_ter_entry->signal_strength;

                /* Copy the mfn_next_index also as we are removing the entry and still
                the MFN TS list has to be maintained as it is */
                bucket->list.ter[bucket_index].mfn_next_index=
                                                next_ter_entry->mfn_next_index;

                /* Do not copy flag and usage_count values here - as additional delivery
                will not have proper information and only main delivery has correct
                information */

                /* Delete the next entry */
                TerRemoveEntry(next_index_bucket, next_bucket_index);

                /* Update the checksum for the copied entry */
                bucket->list.ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&bucket->list.ter[bucket_index],
                            sizeof(ONS_TERRESTRIAL_DELIVERY));
                bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
                status = OK;
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            next_index = bucket->list.ter2[bucket_index].mfn_next_index;
            next_index_bucket = ONSUTIL_FindDeliveryBucketForSlot(ons,
                next_index, DELIVERY_TYPE_TERRESTRIAL2, &next_bucket_index);
            if ((next_index_bucket != NULL) &&
                (next_bucket_index != ONS_INVALID_SLOT_ID))
            {
                /* Copy the Next Entry */
                next_ter2_entry = &next_index_bucket->list.ter2[next_bucket_index];
                bucket->list.ter2[bucket_index].frequency = next_ter2_entry->frequency;
                bucket->list.ter2[bucket_index].bandwidth_other_freq_flag =
                    next_ter2_entry->bandwidth_other_freq_flag;
                bucket->list.ter2[bucket_index].guard_trans_iomode =
                    next_ter2_entry->guard_trans_iomode;
                bucket->list.ter2[bucket_index].plp_id= next_ter2_entry->plp_id;
                bucket->list.ter2[bucket_index].signal_quality =
                    next_ter2_entry->signal_quality;
                bucket->list.ter2[bucket_index].signal_strength=
                    next_ter2_entry->signal_strength;

                /* Copy the mfn_next_index also as we are removing the entry and still
                the MFN TS list has to be maintained as it is */
                bucket->list.ter2[bucket_index].mfn_next_index=
                    next_ter2_entry->mfn_next_index;

                /* Do not copy flag and usage_count values here - as additional delivery
                will not have proper information and only main delivery has correct
                information */

                /* Delete the next entry */
                TerRemoveEntry(next_index_bucket, next_bucket_index);

                /* Update the checksum for the copied entry */
                bucket->list.ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&bucket->list.ter2[bucket_index],
                                    sizeof(ONS_TERRESTRIAL2_DELIVERY));
                bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
                status = OK;
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            next_index = bucket->list.isdbt[bucket_index].mfn_next_index;
            next_index_bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, next_index,
                DELIVERY_TYPE_ISDB_TERRESTRIAL, &next_bucket_index);
            if ((next_index_bucket != NULL) &&
                (next_bucket_index != ONS_INVALID_SLOT_ID))
            {
                /* Copy the Next Entry */
                next_isdbt_entry = &next_index_bucket->list.isdbt[next_bucket_index];
                bucket->list.isdbt[bucket_index].frequency = next_isdbt_entry->frequency;
                bucket->list.isdbt[bucket_index].guard_trans_mode =
                                        next_isdbt_entry->guard_trans_mode;
                bucket->list.isdbt[bucket_index].signal_quality =
                                        next_isdbt_entry->signal_quality;
                bucket->list.isdbt[bucket_index].signal_strength =
                                        next_isdbt_entry->signal_strength;

                /* Copy the mfn_next_index also as we are removing the entry and
                still the MFN TS list has to be maintained as it is */
                bucket->list.isdbt[bucket_index].mfn_next_index =
                                        next_isdbt_entry->mfn_next_index;

                /* Do not copy flag and usage_count values here - as additional
                delivery will not have proper information and only main delivery
                has correct information */

                /* Delete the next entry */
                TerRemoveEntry(next_index_bucket, next_bucket_index);

                /* Update the checksum for the copied entry */
                bucket->list.isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&bucket->list.isdbt[bucket_index],
                                        sizeof(ONS_ISDBT_DELIVERY));
                bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
                status = OK;
            }
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        default:
            DBS_LOG_ERROR(("RemoveAndReplaceAdditionalDelivery: "
                "Invalid delivery type[%d]", bucket->delivery_type));
            break;
    }
    DBS_LOG_INFO3(("RemoveAndReplaceAdditionalDelivery: returns[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static void UpdateFirstDelivery(ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index,
    ONS_DELIVERY* desc)
{
    DBS_DECLARE_FUNCTION("UpdateFirstDelivery");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            bucket->list.ter[bucket_index].signal_strength =
                                            desc->delivery.ter.signal_strength;
            bucket->list.ter[bucket_index].signal_quality  =
                                            desc->delivery.ter.signal_quality;
            bucket->list.ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&bucket->list.ter[bucket_index],
                                            sizeof(ONS_TERRESTRIAL_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            bucket->list.ter2[bucket_index].signal_strength =
                                            desc->delivery.ter2.signal_strength;
            bucket->list.ter2[bucket_index].signal_quality  =
                                            desc->delivery.ter2.signal_quality;
            bucket->list.ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&bucket->list.ter2[bucket_index],
                                            sizeof(ONS_TERRESTRIAL2_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            bucket->list.isdbt[bucket_index].signal_strength =
                                        desc->delivery.isdbt.signal_strength;
            bucket->list.isdbt[bucket_index].signal_quality  =
                                        desc->delivery.isdbt.signal_quality;
            bucket->list.isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&bucket->list.isdbt[bucket_index],
                                                sizeof(ONS_ISDBT_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        default:
            DBS_LOG_ERROR(("UpdateFirstDelivery: Invalid delivery type[%d]",
                bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static void GetFreqMfnNextIndexFromBucket(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index, USHORT* next_index, ULONG* frequency)
{
    DBS_DECLARE_FUNCTION("GetFreqMfnNextIndexFromBucket");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            if(next_index != NULL)
            {
                *next_index = bucket->list.ter[bucket_index].mfn_next_index;
                DBS_LOG_INFO3(("GetFreqMfnNextIndexFromBucket: next_index[%d]",
                    *next_index));
            }
            if(frequency != NULL)
            {
                *frequency = bucket->list.ter[bucket_index].frequency;
                DBS_LOG_INFO3(("GetFreqMfnNextIndexFromBucket: frequency[%d]",
                    *frequency));
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            if(next_index != NULL)
            {
                *next_index = bucket->list.ter2[bucket_index].mfn_next_index;
                DBS_LOG_INFO3(("GetFreqMfnNextIndexFromBucket: next_index[%d]",
                    *next_index));
            }
            if(frequency != NULL)
            {
                *frequency = bucket->list.ter2[bucket_index].frequency;
                DBS_LOG_INFO3(("GetFreqMfnNextIndexFromBucket: frequency[%d]",
                    *frequency));
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            if(next_index != NULL)
            {
                *next_index = bucket->list.isdbt[bucket_index].mfn_next_index;
                DBS_LOG_INFO3(("GetFreqMfnNextIndexFromBucket: next_index[%d]",
                    *next_index));
            }
            if(frequency != NULL)
            {
                *frequency = bucket->list.isdbt[bucket_index].frequency;
                DBS_LOG_INFO3(("GetFreqMfnNextIndexFromBucket: frequency[%d]",
                    *frequency));
            }
            break;
        }

        default:
            DBS_LOG_ERROR(("GetFreqMfnNextIndexFromBucket: Invalid bucket "
                "delivery type[%d]", bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

static BOOLEAN FindAndRemoveDelivery(STORED_SERVICE* ons,
    USHORT desc_index, ONS_DELIVERY* desc)
{
    ONS_DELIVERY_BUCKET *bucket = NULL;
    USHORT bucket_index = ONS_INVALID_SLOT_ID;
    USHORT previous_bucket_index = ONS_INVALID_SLOT_ID;
    USHORT previous_index = ONS_INVALID_SLOT_ID;
    USHORT next_index = ONS_INVALID_SLOT_ID;
    DELIVERY_MATCH match = DELIVERY_MATCH_NONE;
    USHORT mfn_count = 0;
    BOOLEAN can_continue_add = TRUE;

    DBS_DECLARE_FUNCTION("FindAndRemoveDelivery");
    DBS_LOG_FN_ENTRY();

    next_index = desc_index;
    while (next_index != ONS_INVALID_SLOT_ID)
    {
        DBS_LOG_INFO3(("FindAndRemoveDelivery: next_index[%d]", next_index));
        desc_index = next_index;
        bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, next_index, desc->type,
            &bucket_index);

        if (bucket != NULL)
        {
            mfn_count++;
#ifdef FEATURE_TERRESTRIAL_SUPPORT
            GetFreqMfnNextIndexFromBucket(bucket, bucket_index, &next_index, NULL);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

            match = ONSUTIL_CompareDelivery(desc->type, bucket, bucket_index,
                        desc);
            if ((match == DELIVERY_MATCH_ALL) ||
                (match == DELIVERY_MATCH_TS_NW_ID_FREQ))
            {
                if (mfn_count == 1)
                {
                    /* First Delivery is matching */
                    if (next_index == ONS_INVALID_SLOT_ID)
                    {
                        DBS_LOG_INFO3(("FindAndRemoveDelivery : "
                            "First delivery is matching and no next delivery present"));

#ifdef FEATURE_TERRESTRIAL_SUPPORT
                        /*No Next delilvery present - copy the new signal strength */
                        UpdateFirstDelivery(bucket, bucket_index, desc);
                        can_continue_add = FALSE;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
                    }
                    else
                    {
                        DBS_LOG_INFO3(("FindAndRemoveDelivery : "
                            "First delivery is matching and next delivery present"));

                        /* Replace the first Delivery with the next delivery */
                        RemoveAndReplaceAdditionalDelivery(ons, bucket, bucket_index);
                    }
                }
                else
                {
                    if (next_index == ONS_INVALID_SLOT_ID)
                    {
                        DBS_LOG_INFO3(("FindAndRemoveDelivery : Last delivery "
                            "in the mfn list remove and assign the previous "
                            "index to invalid"));

                        /* Last Delivery in the mfn list */
                         /* Remove the last entry and assign the previous to the
                            invalid index */
#ifdef FEATURE_TERRESTRIAL_SUPPORT
                        TerRemoveEntry(bucket, bucket_index);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
                        /*Get the previous bucket*/
                        bucket = ONSUTIL_FindDeliveryBucketForSlot(ons,
                            previous_index, desc->type, &previous_bucket_index);
                        if (bucket != NULL)
                        {
                            switch (bucket->delivery_type)
                            {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
                                case DELIVERY_TYPE_TERRESTRIAL:
                                    bucket->list.ter[previous_bucket_index].mfn_next_index =
                                        ONS_INVALID_SLOT_ID;
                                    bucket->list.ter[bucket_index].checksum =
                                        (ONS_DELIVERY_MODIFIED_MASK | STORAGE_API_CheckSum(
                                            (void*)&bucket->list.ter[bucket_index],
                                            sizeof(ONS_TERRESTRIAL_DELIVERY)));
                                    break;

                                case DELIVERY_TYPE_TERRESTRIAL2:
                                    bucket->list.ter2[previous_bucket_index].mfn_next_index =
                                        ONS_INVALID_SLOT_ID;
                                    bucket->list.ter2[bucket_index].checksum =
                                        ONS_DELIVERY_MODIFIED_MASK | STORAGE_API_CheckSum(
                                            (void*)&bucket->list.ter2[bucket_index],
                                            sizeof(ONS_TERRESTRIAL2_DELIVERY));
                                    break;

                                case DELIVERY_TYPE_ISDB_TERRESTRIAL:
                                    bucket->list.isdbt[previous_bucket_index].mfn_next_index =
                                        ONS_INVALID_SLOT_ID;
                                    bucket->list.isdbt[bucket_index].checksum =
                                        ONS_DELIVERY_MODIFIED_MASK | STORAGE_API_CheckSum(
                                            (void*)&bucket->list.isdbt[bucket_index],
                                            sizeof(ONS_ISDBT_DELIVERY));
                                    break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
                            }
                        }
                    }
                    else
                    {
                        DBS_LOG_INFO3(("FindAndRemoveDelivery : Not the first "
                            "and not the last delivery in the mfn list"));

                        /* Not the first and not the last delivery in mfn list */
                        RemoveAndReplaceAdditionalDelivery(ons, bucket, bucket_index);
                    }
                }
                break;
            }
            previous_index = desc_index;
        }
        else
        {
            DBS_LOG_INFO3(("FindAndRemoveDelivery: Unable to locate bucket "
                "for index[%d]", next_index));
            break;
        }
    }
    DBS_LOG_INFO3(("FindAndRemoveDelivery: returns[%d]", can_continue_add));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return can_continue_add;
}

static BOOLEAN IsSignalStronger(ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index,
    ONS_DELIVERY delivery_info)
{
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ONS_TERRESTRIAL_DELIVERY  *ter   = NULL;
    ONS_TERRESTRIAL2_DELIVERY *ter2  = NULL;
    ONS_ISDBT_DELIVERY        *isdbt = NULL;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    BOOLEAN is_signal_stronger = FALSE;

    DBS_DECLARE_FUNCTION("IsSignalStronger");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("IsSignalStronger: delivery_info type[%d]", delivery_info.type));
    switch (delivery_info.type)
    {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
            if ((delivery_info.delivery.ter.signal_strength >=
                    ter[bucket_index].signal_strength) ||
                ((delivery_info.delivery.ter.signal_strength ==
                    ter[bucket_index].signal_strength) &&
                (delivery_info.delivery.ter.signal_quality >=
                    ter[bucket_index].signal_quality)))
            {
                is_signal_stronger = TRUE;
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
            if ((delivery_info.delivery.ter2.signal_strength >=
                    ter2[bucket_index].signal_strength) ||
               ((delivery_info.delivery.ter2.signal_strength ==
                    ter2[bucket_index].signal_strength) &&
                (delivery_info.delivery.ter2.signal_quality >=
                    ter2[bucket_index].signal_quality)))
            {
                is_signal_stronger = TRUE;
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
            if ((delivery_info.delivery.isdbt.signal_strength >=
                    isdbt[bucket_index].signal_strength) ||
                ((delivery_info.delivery.isdbt.signal_strength ==
                    isdbt[bucket_index].signal_strength) &&
                (delivery_info.delivery.isdbt.signal_quality >=
                    isdbt[bucket_index].signal_quality)))
            {
                is_signal_stronger = TRUE;
            }
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        default:
            DBS_LOG_ERROR(("IsSignalStronger: Invalid delivery type[%d]",
                delivery_info.type));
            break;
    }
    DBS_LOG_INFO3(("IsSignalStronger: returns[%d]", is_signal_stronger));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_signal_stronger;
}

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static void CopyNewDeliveryToFoundIndex(ONS_DELIVERY_BUCKET *bucket,
    USHORT bucket_index, ONS_DELIVERY delivery_info, USHORT mfn_count)
{
    ONS_TERRESTRIAL_DELIVERY  *ter  = NULL;
    ONS_TERRESTRIAL2_DELIVERY *ter2 = NULL;
    ONS_ISDBT_DELIVERY        *isdbt = NULL;

    DBS_DECLARE_FUNCTION("CopyNewDeliveryToFoundIndex");

    /* Copy only required parameters, do not change usage count, flag*/
    switch (delivery_info.type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;

            ter[bucket_index].frequency = delivery_info.delivery.ter.frequency;
            ter[bucket_index].bandwidth = delivery_info.delivery.ter.bandwidth;
            ter[bucket_index].code_rate_guard =
                delivery_info.delivery.ter.code_rate_guard;
            ter[bucket_index].hie_cons_trans =
                delivery_info.delivery.ter.hie_cons_trans;
            ter[bucket_index].signal_strength =
                delivery_info.delivery.ter.signal_strength;
            ter[bucket_index].signal_quality =
                delivery_info.delivery.ter.signal_quality;

            /* Do not modify the mfn_next_index here as we are not chaning
               existing MFN TS list, we are only replacing the current one
               with the newly found */
            if (mfn_count == ONS_MAX_TERRESTRIAL_MFN_DELIVERIES_DEFAULT)
            {
                /* First Delivery of the list */
                ter[bucket_index].flag |=
                    (DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST); /* SET */
            }
            else
            {
                /* Additional Deliveries */
                ter[bucket_index].flag &=
                    (~DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST); /* RESET */
            }

            ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&ter[bucket_index],
                    sizeof(ONS_TERRESTRIAL_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;

            ter2[bucket_index].frequency = delivery_info.delivery.ter2.frequency;
            ter2[bucket_index].bandwidth_other_freq_flag =
                        delivery_info.delivery.ter2.bandwidth_other_freq_flag;
            ter2[bucket_index].guard_trans_iomode =
                        delivery_info.delivery.ter2.guard_trans_iomode;
            ter2[bucket_index].plp_id = delivery_info.delivery.ter2.plp_id;
            ter2[bucket_index].signal_strength =
                        delivery_info.delivery.ter2.signal_strength;
            ter2[bucket_index].signal_quality =
                        delivery_info.delivery.ter2.signal_quality;

            /* Do not modify the mfn_next_index here as we are not chaning
               existing MFN TS list, we are only replacing the current one
               with the newly found */
            if (mfn_count == ONS_MAX_TERRESTRIAL_MFN_DELIVERIES_DEFAULT)
            {
                /* First Delivery of the list */
                ter2[bucket_index].flag |=
                    (DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST); /* SET */
            }
            else
            {
                /* Additional Deliveries */
                ter2[bucket_index].flag &=
                    (~DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST); /* RESET */
            }

            ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&ter2[bucket_index],
                    sizeof(ONS_TERRESTRIAL2_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;

            isdbt[bucket_index].frequency = delivery_info.delivery.isdbt.frequency;
            isdbt[bucket_index].guard_trans_mode =
                                delivery_info.delivery.isdbt.guard_trans_mode;
            isdbt[bucket_index].signal_strength  =
                                delivery_info.delivery.isdbt.signal_strength;
            isdbt[bucket_index].signal_quality   =
                                delivery_info.delivery.isdbt.signal_quality;

            /* Do not modify the mfn_next_index here as we are not chaning
               existing MFN TS list, we are only replacing the current one
               with the newly found */
            if (mfn_count == ONS_MAX_TERRESTRIAL_MFN_DELIVERIES_DEFAULT)
            {
                /* First Delivery of the list */
                isdbt[bucket_index].flag |=
                    (DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST); /* SET */
            }
            else
            {
                /* Additional Deliveries */
                isdbt[bucket_index].flag &=
                    (~DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST); /* RESET */
            }

            isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&isdbt[bucket_index],
                    sizeof(ONS_ISDBT_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        default:
            DBS_LOG_ERROR(("CopyNewDeliveryToFoundIndex: Invalid "
                "delivery type[%d]", delivery_info.type));
            break;
    }
}

static void SetNextIndexInBucketIndex(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, USHORT next_index)
{
    ONS_TERRESTRIAL_DELIVERY  *ter  = NULL;
    ONS_TERRESTRIAL2_DELIVERY *ter2 = NULL;
    ONS_ISDBT_DELIVERY       *isdbt = NULL;

    DBS_DECLARE_FUNCTION("SetNextIndexInBucketIndex");

    switch (bucket->delivery_type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
            ter[bucket_index].mfn_next_index = next_index;
            ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&ter[bucket_index],
                    sizeof(ONS_TERRESTRIAL_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
            ter2[bucket_index].mfn_next_index = next_index;
            ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&ter2[bucket_index],
                                            sizeof(ONS_TERRESTRIAL2_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
            isdbt[bucket_index].mfn_next_index = next_index;
            isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&isdbt[bucket_index],
                    sizeof(ONS_ISDBT_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        default:
            DBS_LOG_ERROR(("SetNextIndexInBucketIndex: Invalid delivery type[%d]",
                bucket->delivery_type));
            break;
    }
}

static void ProcessRemoveMfnDelivery(STORED_SERVICE* ons,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index, DELIVERY_TYPE delivery_type)
{
    USHORT usage_count  = 0;

    DBS_DECLARE_FUNCTION("ProcessRemoveMfnDelivery");

    switch (delivery_type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            bucket->list.ter[bucket_index].flag &=
                (~DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN);
            usage_count = --bucket->list.ter[bucket_index].usage_count;
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            bucket->list.ter2[bucket_index].flag &=
                (~DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN);
            usage_count = --bucket->list.ter2[bucket_index].usage_count;
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            bucket->list.isdbt[bucket_index].flag &=
                (~DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN);
            usage_count = --bucket->list.isdbt[bucket_index].usage_count;
            break;
        }

        default:
            DBS_LOG_ERROR(("ProcessRemoveMfnDelivery: Invalid delivery type[%d]",
                delivery_type));
            break;
    }
    /* Head node in MFN delivery list has usage count 0, so
       delete all linked nodes also */
    if (usage_count == 0)
    {
        DBS_LOG_INFO3(("ProcessRemoveMfnDelivery: Usage count is zero"));
        TerRemoveMfnDelivery(ons, bucket, bucket_index);
    }
    else
    {
        ONSUTIL_TerRemoveMfnDeliverySignalValue(ons, bucket, bucket_index);
        bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
    }

    /* Remove the header info releated to terrestrial MFN
       scanning as the mask provided to remove delivery
       list is MFN mask */
    ons->header->nit_actual_version = 0;
    ons->header->checksum = STORAGE_API_CheckSum(ons->header,
        sizeof(STORED_SERVICE_HEADER));
}

static void SetUsageCountCheckSum(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index)
{
    DBS_DECLARE_FUNCTION("SetUsageCountCheckSum");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            if(bucket->list.ter[bucket_index].usage_count > 1)
            {
                bucket->list.ter[bucket_index].usage_count = 1;
                bucket->list.ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&bucket->list.ter[bucket_index],
                                            sizeof(ONS_TERRESTRIAL_DELIVERY));
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            if(bucket->list.ter2[bucket_index].usage_count > 1)
            {
                bucket->list.ter2[bucket_index].usage_count = 1;
                bucket->list.ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&bucket->list.ter2[bucket_index],
                                            sizeof(ONS_TERRESTRIAL2_DELIVERY));
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            if(bucket->list.isdbt[bucket_index].usage_count > 1)
            {
                bucket->list.isdbt[bucket_index].usage_count = 1;
                bucket->list.isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&bucket->list.isdbt[bucket_index],
                                                    sizeof(ONS_ISDBT_DELIVERY));
            }
            break;
        }

        default:
            DBS_LOG_ERROR(("SetUsageCountCheckSum: Invalid delivery type[%d]",
                bucket->delivery_type));
            break;
    }
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static void SetFrequency(ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index,
    ULONG frequency)
{
    DBS_DECLARE_FUNCTION("SetFrequency");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("SetFrequency: freq[%d]", frequency));

    switch (bucket->delivery_type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
            bucket->list.ter[bucket_index].frequency = frequency;
            bucket->list.ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&bucket->list.ter[bucket_index],
                                        sizeof(ONS_TERRESTRIAL_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            bucket->list.ter2[bucket_index].frequency = frequency;
            bucket->list.ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&bucket->list.ter2[bucket_index],
                                        sizeof(ONS_TERRESTRIAL2_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            bucket->list.isdbt[bucket_index].frequency = frequency;
            bucket->list.isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&bucket->list.isdbt[bucket_index],
                                        sizeof(ONS_ISDBT_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;

        default:
            DBS_LOG_ERROR(("SetFrequency: Invalid bucket delivery type[%d]",
                bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
//#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

#ifdef FEATURE_FFS
static STATUS ValidateBucketData(DELIVERY_TYPE delivery_type,
        ONS_DELIVERY_BUCKET* bucket)
{
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ValidateBucketData");
    DBS_LOG_FN_ENTRY();

    switch (delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            status = SatValidateBucketData(bucket);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            status = CabValidateBucketData(bucket);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
            status = TerValidateBucketData(bucket);
            break;

        case DELIVERY_TYPE_TERRESTRIAL2:
            status = Ter2ValidateBucketData(bucket);
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            status = IsdbtValidateBucketData(bucket);
            break;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            status = AtsctValidateBucketData(bucket);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_WARN(("ValidateBucketData: Delivery Type[%d] is not "
                "supported", delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

#ifdef FEATURE_SATELLITE_SUPPORT
static STATUS SatValidateBucketData(ONS_DELIVERY_BUCKET* bucket)
{
    UBYTE       calc_checksum   =   0;
    STATUS      status          =   OK;
    USHORT      bucket_index    =   0;
    ONS_SATELLITE_DELIVERY*    sat             =   NULL;

    DBS_DECLARE_FUNCTION("SatValidateBucketData");
    DBS_LOG_FN_ENTRY();

    calc_checksum = STORAGE_API_CheckSum(bucket, ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    if (calc_checksum == (bucket->checksum & ONS_CHECKSUM_MASK))
    {
        sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
            bucket_index++)
        {
            if (sat[bucket_index].usage_count != 0)
            {
                calc_checksum = STORAGE_API_CheckSum(&sat[bucket_index],
                                    sizeof(ONS_SATELLITE_DELIVERY));
                if (calc_checksum != (sat[bucket_index].checksum & ONS_CHECKSUM_MASK))
                {
                    status = ONS_ERROR_DATA_CORRUPTED;
                    DBS_LOG_ERROR(("SatValidateBucketData: Bucket data checksum "
                        "did not match for index[%d]", bucket_index));
                    break;
                }
            }
        }
    }
    else
    {
        status = ONS_ERROR_DATA_CORRUPTED;
        DBS_LOG_ERROR(("SatValidateBucketData: Bucket header checksum "
            "did not match"));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static STATUS TerValidateBucketData(ONS_DELIVERY_BUCKET* bucket)
{
    UBYTE       calc_checksum   =   0;
    STATUS      status          =   OK;
    USHORT      bucket_index    =   0;
    ONS_TERRESTRIAL_DELIVERY*  ter             =   NULL;

    DBS_DECLARE_FUNCTION("TerValidateBucketData");
    DBS_LOG_FN_ENTRY();

    calc_checksum = STORAGE_API_CheckSum(bucket, ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    if (calc_checksum == (bucket->checksum & ONS_CHECKSUM_MASK))
    {
        ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
            bucket_index++)
        {
            if (ter[bucket_index].usage_count != 0)
            {
                calc_checksum = STORAGE_API_CheckSum(&ter[bucket_index],
                    sizeof(ONS_TERRESTRIAL_DELIVERY));
                if (calc_checksum !=
                        (ter[bucket_index].checksum & ONS_CHECKSUM_MASK))
                {
                    status = ONS_ERROR_DATA_CORRUPTED;
                    DBS_LOG_ERROR(("TerValidateBucketData: Bucket data "
                        "checksum did not match for index[%d]", bucket_index));
                    break;
                }
            }
        }
    }
    else
    {
        status = ONS_ERROR_DATA_CORRUPTED;
        DBS_LOG_ERROR(("TerValidateBucketData: Bucket header checksum "
            "did not match"));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static STATUS Ter2ValidateBucketData(ONS_DELIVERY_BUCKET* bucket)
{
    UBYTE       calc_checksum                 = 0;
    STATUS      status                               = OK;
    USHORT      bucket_index                  = 0;
    ONS_TERRESTRIAL2_DELIVERY*  ter2 = NULL;

    DBS_DECLARE_FUNCTION("Ter2ValidateBucketData");
    DBS_LOG_FN_ENTRY();

    calc_checksum = STORAGE_API_CheckSum(bucket, ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    if (calc_checksum == (bucket->checksum & ONS_CHECKSUM_MASK))
    {
        ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
            bucket_index++)
        {
            if (ter2[bucket_index].usage_count != 0)
            {
                calc_checksum = STORAGE_API_CheckSum(&ter2[bucket_index],
                    sizeof(ONS_TERRESTRIAL2_DELIVERY));
                if (calc_checksum !=
                    (ter2[bucket_index].checksum & ONS_CHECKSUM_MASK))
                {
                    status = ONS_ERROR_DATA_CORRUPTED;
                    DBS_LOG_ERROR(("Ter2ValidateBucketData: Bucket data checksum "
                        "did not match for index[%d]", bucket_index));

                    break;
                }
            }
        }
    }
    else
    {
        status = ONS_ERROR_DATA_CORRUPTED;
        DBS_LOG_ERROR(("TerValidateBucketData: Bucket header checksum "
            "did not match"));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static STATUS IsdbtValidateBucketData(ONS_DELIVERY_BUCKET* bucket)
{
    UBYTE       calc_checksum  = 0;
    STATUS      status         = OK;
    USHORT      bucket_index   = 0;
    ONS_ISDBT_DELIVERY* isdbt = NULL;

    DBS_DECLARE_FUNCTION("IsdbtValidateBucketData");
    DBS_LOG_FN_ENTRY();

    calc_checksum = STORAGE_API_CheckSum(bucket, ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    if (calc_checksum == (bucket->checksum & ONS_CHECKSUM_MASK))
    {
        isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
            bucket_index++)
        {
            if (isdbt[bucket_index].usage_count != 0)
            {
                calc_checksum = STORAGE_API_CheckSum(&isdbt[bucket_index],
                                    sizeof(ONS_ISDBT_DELIVERY));
                if (calc_checksum !=
                    (isdbt[bucket_index].checksum & ONS_CHECKSUM_MASK))
                {
                    status = ONS_ERROR_DATA_CORRUPTED;
                    DBS_LOG_ERROR(("IsdbtValidateBucketData: Bucket data "
                        "checksum did not match for index[%d]", bucket_index));
                    break;
                }
            }
        }
    }
    else
    {
        status = ONS_ERROR_DATA_CORRUPTED;
        DBS_LOG_ERROR(("IsdbtValidateBucketData: Bucket header checksum "
            "did not match"));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
static STATUS AtsctValidateBucketData(ONS_DELIVERY_BUCKET* bucket)
{
    UBYTE                   calc_checksum   = 0;
    STATUS                  status          = OK;
    USHORT                  bucket_index    = 0;
    ONS_ATSCT_DELIVERY*    atsct            = NULL;

    DBS_DECLARE_FUNCTION("AtsctValidateBucketData");
    DBS_LOG_FN_ENTRY();

    calc_checksum = STORAGE_API_CheckSum(bucket, ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    if (calc_checksum == (bucket->checksum & ONS_CHECKSUM_MASK))
    {
        atsct = (ONS_ATSCT_DELIVERY*)bucket->list.atsct;
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size; bucket_index++)
        {
            if (atsct[bucket_index].usage_count != 0)
            {
                calc_checksum = STORAGE_API_CheckSum(&atsct[bucket_index], sizeof(ONS_ATSCT_DELIVERY));
                if (calc_checksum != (atsct[bucket_index].checksum & ONS_CHECKSUM_MASK))
                {
                    status = ONS_ERROR_DATA_CORRUPTED;
                    DBS_LOG_ERROR(("AtsctValidateBucketData: Bucket data "
                        "checksum did not match for index[%d]", bucket_index));
                    break;
                }
            }
        }
    }
    else
    {
        status = ONS_ERROR_DATA_CORRUPTED;
        DBS_LOG_ERROR(("AtsctValidateBucketData: Bucket header checksum "
            "did not match"));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

#if 0
/* Previous links will not be stored in the flash as it is not required.
   Once service info is read from the file, the cache will be reorded
   to establish previous links */
static void EstablishPreviousLinks(STORED_SERVICE* ons)
{
    USHORT  count       =   0;
    USHORT  slot        =   ONS_INVALID_SLOT_ID;
    USHORT  prev_slot   =   ONS_INVALID_SLOT_ID;

    slot = ons->header->first_service_slot;

    for (count = 0; count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED; count++)
    {
        ons->service_info[slot].prev_service = prev_slot;

        prev_slot = slot;
        slot = ons->service_info[slot].next_service;
        if (slot == ONS_INVALID_SLOT_ID)
        {
            break;
        }
    }
}
#endif

static STATUS ConvertServiceTag1ToServiceCache(STORED_SERVICE* ons,
        UBYTE* service_data, USHORT start, USHORT count)
{
    STATUS                      status              = OK;
    BOOLEAN                     is_fav_nv_update_required = FALSE;
    BOOLEAN                     is_blk_nv_update_required = FALSE;
    STORED_SERVICE_INFO_TAG_1*  ons_data_tag_1      = NULL;
    STORED_SERVICE_COMPONENTS   svc_comp            = {{0}};
    STORED_SERVICE_INFO         stored_serv_info    = {0};
    ONS_SERVICE_INFO            epg_svc_info        = {{{0}}};
    DBS_SERVICE_INFO            dbs_service_info        = {{0}, 0};
    NVRAM_FAVORITE_CHANNEL      favourite_service_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    NVRAM_BLOCKED_CHANNEL       blocked_service_list[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT                      buffer_index        = 0;
    UBYTE                       calc_checksum       = 0;
    USHORT                      added_services_count= 0;
    USHORT *pcn_offsets = NULL;

    DBS_DECLARE_FUNCTION("ConvertServiceTag1ToServiceCache");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("start[%d] count[%d] num_services_stored[%d]", start, count,
        ons->header->num_services_stored));

    ons_data_tag_1 = (STORED_SERVICE_INFO_TAG_1 *)service_data;

    /* If memory allocation fails, all PCN for all services will be set with '0', NULL checking not handled here */
    pcn_offsets = AllocPCNOffsetArray();

    if (OK != (status = STORAGE_API_GetFavoriteList(favourite_service_list)))
    {
        is_fav_nv_update_required = FALSE;
        /* added to avoid warning */
        DBS_LOG_ERROR(("STORAGE_API_GetFavoriteList() failed with 0x%08X", status));
    }
    else if (OK != (status = STORAGE_API_GetBlockedChannelList(blocked_service_list)))
    {
        is_blk_nv_update_required = FALSE;
        /* added to avoid warning */
        DBS_LOG_ERROR(("STORAGE_API_GetBlockedChannelList() failed with 0x%08X", status));
    }
    else
    {
        for (buffer_index = 0;
            (buffer_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED &&
                added_services_count < count); buffer_index++)
        {
            calc_checksum = STORAGE_API_CheckSum(&ons_data_tag_1[buffer_index],
                                sizeof(STORED_SERVICE_INFO_TAG_1));
            if (calc_checksum !=
                    (ons_data_tag_1[buffer_index].checksum & ONS_CHECKSUM_MASK))
            {
                DBS_LOG_ERROR(("ConvertServiceTag1ToServiceCache: "
                    "Checksum not matching for slot[%d]", buffer_index));
                status = ONS_ERROR_DATA_CORRUPTED;
                break;
            }

            /* Checking for valid service */
            if (ons_data_tag_1[buffer_index].serv_type != 0)
            {
                stored_serv_info.serv_type = ons_data_tag_1[buffer_index].serv_type;
                stored_serv_info.next_service = ons_data_tag_1[buffer_index].next_service;
                stored_serv_info.service_id = ons_data_tag_1[buffer_index].service_id;
                stored_serv_info.delivery_list_index =
                        ons_data_tag_1[buffer_index].delivery_list_index;
                stored_serv_info.flag_delivery_type =
                        ons_data_tag_1[buffer_index].flag_delivery_type;
                stored_serv_info.pseudo_ch_number = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
                APIStrnCpy(stored_serv_info.serv_name,
                    ons_data_tag_1[buffer_index].serv_name,
                    EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);

                svc_comp.svc_info = stored_serv_info;

                status = ONSUTIL_GetStoredDeliveryAtSlot(ons,
                    stored_serv_info.delivery_list_index,
                    ONS_DELIVERY_TYPE(stored_serv_info.flag_delivery_type),
                    &(svc_comp.delivery_info));
                if (OK == status)
                {
                    svc_comp.srv_ref.service_id = stored_serv_info.service_id;
                    svc_comp.srv_ref.transport_stream_id = svc_comp.delivery_info.ts_id;
                    svc_comp.srv_ref.original_network_id = svc_comp.delivery_info.network_id;

                    ONSUTIL_ConvertStoredFormatToEPGFormat(&svc_comp, &epg_svc_info);

                    status = FillDbsServiceInfoParams(&epg_svc_info,  &dbs_service_info,
                            pcn_offsets, stored_serv_info.delivery_list_index,
                            ONS_DELIVERY_TYPE(stored_serv_info.flag_delivery_type));

                    status = InsertRecord(&epg_svc_info, &dbs_service_info);
                    DBS_LOG_INFO3(("InsertRecord: status[%d] <idx-%d> <%d %d %d>",
                            status, added_services_count, svc_comp.srv_ref.service_id,
                            svc_comp.srv_ref.transport_stream_id,
                            svc_comp.srv_ref.original_network_id));

                    status = UpdateFavServiceRecord (dbs_service_info.pseudo_ch,
                                        buffer_index, favourite_service_list,
                                        &is_fav_nv_update_required);

                    status = UpdateBlkServiceRecord(dbs_service_info.pseudo_ch,
                                        buffer_index, blocked_service_list,
                                        &is_blk_nv_update_required);

                }
            }
            added_services_count++;
        }
    }
    FreePCNOffsetArray(pcn_offsets);
    DBS_DB_CommitTransaction(TRUE);

    if (is_fav_nv_update_required)
    {
        DBS_FAV_CommitList(DP_API_INVALID_HANDLE, favourite_service_list);
    }
    if (is_blk_nv_update_required)
    {
        DBS_BLK_CommitList(DP_API_INVALID_HANDLE, blocked_service_list);
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static STATUS ConvertServiceTag2ToServiceCache(STORED_SERVICE* ons,
    UBYTE* service_data, USHORT start, USHORT count)
{
    STATUS                      status = OK;
    BOOLEAN                     is_fav_nv_update_required = FALSE;
    BOOLEAN                     is_blk_nv_update_required = FALSE;
    UBYTE                       calc_checksum = 0;
    USHORT                      buffer_index = 0;
    USHORT                      service_index = 0;
    USHORT                      added_services_count = 0;
    STORED_SERVICE_INFO_TAG_2*  ons_data_tag_2 = NULL;
    STORED_SERVICE_COMPONENTS   svc_comp = {{0}};
    STORED_SERVICE_INFO         stored_serv_info = {0};
    ONS_SERVICE_INFO            epg_svc_info = {{{0}}};
    DBS_SERVICE_INFO            dbs_service_info        = {{0}, 0};
    NVRAM_FAVORITE_CHANNEL      favourite_service_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    NVRAM_BLOCKED_CHANNEL       blocked_service_list[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT                      *pcn_offsets = NULL;

    DBS_DECLARE_FUNCTION("ConvertServiceTag2ToServiceCache");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("start[%d] count[%d] num_services_stored[%d]", start, count,
        ons->header->num_services_stored));

    /* For maintaining PCN offsets locally */
    /* If memory allocation fails, all PCN for all services will be set with '0', NULL checking not handled here */
    pcn_offsets = AllocPCNOffsetArray();

    ons_data_tag_2 = (STORED_SERVICE_INFO_TAG_2*)service_data;

    if (OK != (status = STORAGE_API_GetFavoriteList(favourite_service_list)))
    {
        is_fav_nv_update_required = FALSE;
        /* added to avoid warning */
        DBS_LOG_ERROR(("STORAGE_API_GetFavoriteList() failed with 0x%08X", status));
    }
    else if (OK != (status = STORAGE_API_GetBlockedChannelList(blocked_service_list)))
    {
        is_blk_nv_update_required = FALSE;
        /* added to avoid warning */
        DBS_LOG_ERROR(("STORAGE_API_GetBlockedChannelList() failed with 0x%08X", status));
    }
    else
    {
        for (buffer_index = 0, service_index = start;
            (buffer_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED && added_services_count < count);
            buffer_index++, service_index++)
        {
            calc_checksum = STORAGE_API_CheckSum(&ons_data_tag_2[buffer_index],
                                sizeof(STORED_SERVICE_INFO_TAG_2));
            if (calc_checksum !=
                (ons_data_tag_2[buffer_index].checksum & ONS_CHECKSUM_MASK))
            {
                DBS_LOG_INFO3(("ConvertServiceTag2ToServiceCache: "
                    "Checksum not matching for slot[%d]", buffer_index));
                status = ONS_ERROR_DATA_CORRUPTED;
                break;
            }

            /* Checking for valid service */
            if (ons_data_tag_2[buffer_index].serv_type != 0)
            {
                stored_serv_info.serv_type = ons_data_tag_2[buffer_index].serv_type;
                stored_serv_info.next_service = ons_data_tag_2[buffer_index].next_service;
                stored_serv_info.service_id = ons_data_tag_2[buffer_index].service_id;
                stored_serv_info.delivery_list_index =
                        ons_data_tag_2[buffer_index].delivery_list_index;
                stored_serv_info.flag_delivery_type =
                        ons_data_tag_2[buffer_index].flag_delivery_type;
                stored_serv_info.pseudo_ch_number = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
                APIStrnCpy(stored_serv_info.serv_name,
                    ons_data_tag_2[buffer_index].serv_name,
                    EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);

                svc_comp.svc_info = stored_serv_info;

                status = ONSUTIL_GetStoredDeliveryAtSlot(ons,
                    stored_serv_info.delivery_list_index,
                    ONS_DELIVERY_TYPE(stored_serv_info.flag_delivery_type),
                    &(svc_comp.delivery_info));

                if (OK == status)
                {
                    svc_comp.srv_ref.service_id = stored_serv_info.service_id;
                    svc_comp.srv_ref.transport_stream_id = svc_comp.delivery_info.ts_id;
                    svc_comp.srv_ref.original_network_id = svc_comp.delivery_info.network_id;

                    ONSUTIL_ConvertStoredFormatToEPGFormat(&svc_comp, &epg_svc_info);

                    status = FillDbsServiceInfoParams(&epg_svc_info,  &dbs_service_info,
                            pcn_offsets, stored_serv_info.delivery_list_index,
                            ONS_DELIVERY_TYPE(stored_serv_info.flag_delivery_type));

                    status = InsertRecord(&epg_svc_info, &dbs_service_info);
                    DBS_LOG_INFO3(("InsertRecord: status[%d] <idx-%d> <%d %d %d>",
                            status, added_services_count, svc_comp.srv_ref.service_id,
                            svc_comp.srv_ref.transport_stream_id,
                            svc_comp.srv_ref.original_network_id));

                    status = UpdateFavServiceRecord (dbs_service_info.pseudo_ch,
                                        buffer_index, favourite_service_list,
                                        &is_fav_nv_update_required);

                    status = UpdateBlkServiceRecord(dbs_service_info.pseudo_ch,
                                        buffer_index, blocked_service_list,
                                        &is_blk_nv_update_required);

                }
            }
            added_services_count++;
        }
    }/* end else */
    FreePCNOffsetArray(pcn_offsets);
    DBS_DB_CommitTransaction(TRUE);

    if (is_fav_nv_update_required)
    {
        DBS_FAV_CommitList(DP_API_INVALID_HANDLE, favourite_service_list);
    }
    if (is_blk_nv_update_required)
    {
        DBS_BLK_CommitList(DP_API_INVALID_HANDLE, blocked_service_list);
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

/* Read the content from Flash and update the cache */
static STATUS FFSReadServiceCache(STORED_SERVICE* ons, ULONG file_id)
{
    STATUS      status              = ERROR;
    FFS_ERROR   ffs_status          = FFS_ERR_NOT_SUPPORTED;
    ULONG       service_cache_size  = 0;
    UBYTE*      ons_data            = NULL;

    DBS_DECLARE_FUNCTION("FFSReadServiceCache");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("num_services_stored[%d]", ons->header->num_services_stored));

    /*
     * Reading the max ONS services for EMD_OFF to EMD_ON migration, since it is not
     * compact in legacy.
     */

    service_cache_size = GetTagServiceSize(ons->header->content_tag) *
                             EPGE_MAX_OTHER_NETWORK_SERVICES_STORED ;

    if (service_cache_size != 0)
    {
        ons_data = (UBYTE *)DP_Malloc(service_cache_size);
        if (ons_data != NULL)
        {
            memset(ons_data, 0, service_cache_size);
            ffs_status = STORAGE_API_ReadFile(file_id, sizeof(STORED_SERVICE_HEADER),
                (UBYTE*)ons_data, &service_cache_size);
            DBS_LOG_INFO3(("STORAGE_API_ReadFile: ffs_status[%d] size[%d]",
                ffs_status, service_cache_size));
            if ((ffs_status == FFS_ERR_OK) && (ConvertServiceTagToServiceCache != NULL))
            {
                status = ConvertServiceTagToServiceCache(ons, ons_data, 0,
                    ons->header->num_services_stored /* EPGE_MAX_OTHER_NETWORK_SERVICES_STORED */);
#if 0
                if (status == OK)
                {
                    EstablishPreviousLinks(ons);
                }
#endif
            }
            else
            {
                DBS_LOG_ERROR(("FFSReadServiceCache: "
                    "Unable to read service info for tag[%d] ffs status[%d]",
                    ons->header->content_tag, ffs_status));
            }
            DP_Free(ons_data);
        }
        else
        {
            DBS_LOG_ERROR(("FFSReadServiceCache: "
                "Memory allocation failed for size[%d]", service_cache_size));
        }
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static void GetNextDeliveryFileName(DELIVERY_TYPE delivery_type, UBYTE* file_name)
{
    UBYTE   suffix_string[4]    =   {0};
    ULONG   suffix_number       =   0;

    DBS_DECLARE_FUNCTION("GetNextDeliveryFileName");
    DBS_LOG_FN_ENTRY();

    suffix_string[0] = file_name[ONS_FFS_FILE_NUMBER_START_OFFSET];
    suffix_string[1] = file_name[ONS_FFS_FILE_NUMBER_START_OFFSET + 1];

    APPBASE_Atoi(suffix_string, &suffix_number);

    suffix_number++;

    APPBASE_Itoa(suffix_number, suffix_string, DECIMAL_BASE);

    if (suffix_number > ONS_FFS_MAX_FILE_SEQUENCE_NUMBER)
    {
        DBS_LOG_ERROR(("GetNextDeliveryFileName: "
            "suffix_number[%d] is outof range which is impossible to happen ",
            suffix_number));
        ONSDB_ASSERT;
    }

    if (suffix_number < 10)
    {
        file_name[ONS_FFS_FILE_NUMBER_START_OFFSET] = '0';
        file_name[ONS_FFS_FILE_NUMBER_START_OFFSET + 1] = suffix_string[0];
    }
    else
    {
        file_name[ONS_FFS_FILE_NUMBER_START_OFFSET] = suffix_string[0];
        file_name[ONS_FFS_FILE_NUMBER_START_OFFSET + 1] = suffix_string[1];
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

/* Read the content from Flash or NVRAM and update the cache */
static STATUS FFSReadDeliveryCache(STORED_SERVICE* ons,
    DELIVERY_TYPE delivery_type)
{
    STATUS      status                  = OK;
    FFS_ERROR   ffs_status              = FFS_ERR_NOT_SUPPORTED;
    ULONG       file_id                 = 0;
    ULONG       file_size               = 0;
    ULONG       size                    = 0;
    ULONG       offset                  = 0;
    ONS_DELIVERY_BUCKET*   bucket      = NULL;
    ONS_DELIVERY_BUCKET*   prev_bucket = NULL;
    UBYTE       file_name[ONS_FFS_MAX_FILE_NAME_LEN] = {0};
    BOOLEAN     is_close_file           = FALSE;

    DBS_DECLARE_FUNCTION("FFSReadDeliveryCache");
    DBS_LOG_FN_ENTRY();

    if (ONSUTIL_GetDeliveryFileName(delivery_type, file_name) == OK)
    {
        bucket = ons->delivery_bucket_list[delivery_type];

        while ((ffs_status = STORAGE_API_GetFile(file_name, O_RDONLY, 0, FALSE,
                &file_id)) == FFS_ERR_OK)
        {
            ffs_status = STORAGE_API_GetFileSize(file_id, &file_size);
            if (ffs_status == FFS_ERR_OK)
            {
                DBS_LOG_INFO3(("FFSReadDeliveryCache: File[%s] Present - "
                    "Size[%d]", file_name, file_size));
                /* Bucket already present - check bucket size and file size */
                if (bucket != NULL)
                {
                    /* Check the bucket size and file size */
                    size = ONSUTIL_GetDeliverySize(bucket,
                            DELIVERY_COMPONENT_FILE);
                    if (size == file_size)
                    {
                        /* Bucket size and the file size matches
                           No need to allocate - just read the content */
                        DBS_LOG_INFO3(("FFSReadDeliveryCache: "
                            "Bucket already allocated - "
                            "bucket size and file size matches"));
                    }
                    else
                    {
                        DBS_LOG_INFO3(("FFSReadDeliveryCache: "
                            "Bucket Already Present - "
                            "bucket size[%d] - Reallocation Bucket", size));

                        /* Free the existing bucket */
                        DP_Free(bucket);
                        bucket = NULL;
                    }
                }

                /* If bucket size is not present, allocate a new bucket */
                if (bucket == NULL)
                {
                    /* Allocate new bucket */
                    size = file_size - ONS_DELIVERY_BUCKET_SIZE_IN_FILE +
                                                    sizeof(ONS_DELIVERY_BUCKET);

                    bucket = (ONS_DELIVERY_BUCKET *)DP_Malloc(size);
                    if (bucket != NULL)
                    {
                        /* Initialize the bucket pointers - needs to be done since new bucket */
                        DBS_LOG_INFO3(("FFSReadDeliveryCache: New bucket "
                            "Allocated for size[%d]", size));

                        bucket->next_bucket = NULL;
                        bucket->list.common = bucket + 1;
                        bucket->modified_flag = 0;
                    }
                    else
                    {
                        DBS_LOG_ERROR(("FFSReadDeliveryCache: "
                            "Malloc of size[%d] failed ", size));

                        status = ERROR;
                        is_close_file = TRUE;
                        break;
                    }
                }

                /* Create the linked list for the buckets */
                if (prev_bucket == NULL)
                {
                    /* Valid if the there are no bucket allocated - first time reading */
                    ons->delivery_bucket_list[delivery_type] = bucket;
                }
                else
                {
                    /* Assign the new bucket to the previous bucket
                       Valid incase of 2nd bucket onwards */
                    prev_bucket->next_bucket = bucket;
                }

                /* Read the content of bucket */
                if (bucket != NULL)
                {
                    /* Read the bucket header */
                    size = ONS_DELIVERY_BUCKET_SIZE_IN_FILE;
                    offset = 0;
                    ffs_status = STORAGE_API_ReadFile(file_id, offset,
                                    (UBYTE*)bucket, &size);
                    if (ffs_status == FFS_ERR_OK)
                    {
                        bucket->list.common = bucket + 1; /* Re-assign pointer for safer side */

                        /* Read the bucket data */
                        offset = size;
                        size = file_size - size;
                        ffs_status = STORAGE_API_ReadFile(file_id, offset,
                            (UBYTE*)bucket->list.common, &size);

                        if (ffs_status == FFS_ERR_OK)
                        {
                            DBS_LOG_INFO3(("FFSReadDeliveryCache: "
                                "Bucket Read Succesful - Delivery Type[%d] "
                                "Delivery Count[%d] Bucket Size[%d]",
                                bucket->delivery_type, bucket->delivery_count,
                                bucket->delivery_bucket_size));

                            /* Validate the bucket data using chek sum */
                            status = ValidateBucketData(bucket->delivery_type, bucket);
                            if (status != OK)
                            {
                                DBS_LOG_ERROR(("FFSReadDeliveryCache: "
                                    "CheckSum error - status[0x%x]", status));
                                is_close_file = TRUE;
                                break;
                            }
                        }
                        else
                        {
                            DBS_LOG_ERROR(("FFSReadDeliveryCache: "
                                "Failed to read bucket data - ffs status[%d] "
                                "size[%d] offset[%d]", ffs_status, size, offset));

                            status = ERROR;
                            is_close_file = TRUE;
                            break;
                        }
                    }
                    else
                    {
                        DBS_LOG_ERROR(("FFSReadDeliveryCache: "
                            "Failed to read bucket header - ffs status[%d] "
                            "size[%d] offset[%d]", ffs_status, size, offset));

                        status = ERROR;
                        is_close_file = TRUE;
                        break;
                    }

                    bucket->modified_flag = 0; /* Reset modifed flag */
                    prev_bucket = bucket;
                    bucket = bucket->next_bucket;
                }
                else
                {
                    DBS_LOG_ERROR(("FFSReadDeliveryCache: "
                        "Bucket Memory not Allocated - Fatal error"));
                    status = ERROR;
                    is_close_file = TRUE;
                    break;
                }
            }
            else
            {
                DBS_LOG_ERROR(("FFSReadDeliveryCache: Unable to get file size -"
                    " ffs status[%d]", ffs_status));
            }
            STORAGE_API_CloseFile(file_id);
            GetNextDeliveryFileName(delivery_type, file_name);
        }
        if(is_close_file == TRUE)
        {
            STORAGE_API_CloseFile(file_id);
        }
        if ((ffs_status != FFS_ERR_OK) && (ffs_status != FFS_ERR_FILE_NOT_FOUND))
        {
            DBS_LOG_ERROR(("FFSReadDeliveryCache: Error in opening file[%s] - "
                "ffs status[0x%x]", file_name, ffs_status));
            status = ERROR;
        }
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static int32_t DbServiceInfoTag1(DBS_SERVICE_INFO  *service_info,
                                 void              *user_info)
{
    GS_INFO_TAG_1   *gs_info = NULL;
    UBYTE           flag_delivery_type = 0;
    DELIVERY_TYPE   delivery_type = 0;
    USHORT          buffer_index = 0;
    USHORT          name_length = (MAX_SERVICE_NAME - 1);

    DBS_DECLARE_FUNCTION("DbServiceInfoTag1");

    gs_info = (GS_INFO_TAG_1 *)user_info;
    buffer_index = gs_info->ons->header->num_services_stored;
    
    if(EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME != 0)
    {
	    if(name_length >= EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME)
	    {
		    name_length = EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME - 1;
	    }
	    memcpy(gs_info->ons_data_tag_1[buffer_index].serv_name,
			    service_info->service_name,
			    name_length);
	    gs_info->ons_data_tag_1[buffer_index].serv_name[name_length] = '\0';
    }
    delivery_type = ONSUTIL_GetStoredDeliveryTypeFromServiceDeliveryType(
                        (SERVICE_DELIVERY_TYPE)service_info->delivery_type);

    if ((service_info->system_flags & BIT_FREE_CA_MODE) > 0)
    {
        flag_delivery_type |= STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK;
    }
    if ((service_info->system_flags & BIT_EIT_PF_AVAIL) > 0)
    {
        flag_delivery_type |= STORED_SERVICE_INFO_FLAG_EIT_PF_MASK;
    }
    if ((service_info->system_flags & BIT_EIT_SCH_AVAIL) > 0)
    {
        flag_delivery_type |= STORED_SERVICE_INFO_FLAG_EIT_SC_MASK;
    }

    flag_delivery_type |= (delivery_type & STORED_SERVICE_INFO_FLAG_DELIVERY_MASK);

    gs_info->ons_data_tag_1[buffer_index].delivery_list_index = service_info->descriptor_index;
    gs_info->ons_data_tag_1[buffer_index].flag_delivery_type = flag_delivery_type;
    gs_info->ons_data_tag_1[buffer_index].next_service = 0;
    gs_info->ons_data_tag_1[buffer_index].service_id = service_info->serv_ref.service_id;
    gs_info->ons_data_tag_1[buffer_index].serv_type = service_info->serv_type;
    gs_info->ons_data_tag_1[buffer_index].reserved = 0;

    gs_info->ons_data_tag_1[buffer_index].checksum = STORAGE_API_CheckSum(
        &gs_info->ons_data_tag_1[buffer_index], sizeof(STORED_SERVICE_INFO_TAG_1));

    ++ gs_info->ons->header->num_services_stored;

    DBS_LOG_INFO3(("buffer_index[%d] name[%s] del_type[%d] del_index[%d] "
        "service_id[%d] serv_type[%d] check_sum[%d]", buffer_index,
        gs_info->ons_data_tag_1[buffer_index].serv_name,
        gs_info->ons_data_tag_1[buffer_index].flag_delivery_type,
        gs_info->ons_data_tag_1[buffer_index].delivery_list_index,
        gs_info->ons_data_tag_1[buffer_index].service_id,
        gs_info->ons_data_tag_1[buffer_index].serv_type,
        gs_info->ons_data_tag_1[buffer_index].checksum));

    return SQLITE_OK;
}

static void ConvertServiceCacheToServiceTag1(STORED_SERVICE* ons, USHORT start,
    USHORT count, UBYTE* service_data)
{
    GS_INFO_TAG_1 gs_info = {0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    DBS_DECLARE_FUNCTION("ConvertServiceCacheToServiceTag1");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("start[%d] count[%d]", start, count));

    ons->header->num_services_stored = 0;
    gs_info.ons = ons;
    gs_info.ons_data_tag_1 = (STORED_SERVICE_INFO_TAG_1*)service_data;

    filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
    filter.flags_which_set = BIT_IN_3RD_PARTY_PERSIST_SERVICE;
    DBS_DB_GetServiceInfoCb(&filter, DbServiceInfoTag1, (void *)&gs_info);

    DBS_LOG_INFO3(("num_services_stored[%d]", ons->header->num_services_stored));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static int32_t DbServiceInfoTag2(DBS_SERVICE_INFO  *service_info,
                                 void              *user_info)
{
    GS_INFO_TAG_2   *gs_info = NULL;
    UBYTE           flag_delivery_type = 0;
    DELIVERY_TYPE   delivery_type = 0;
    USHORT          buffer_index = 0;
    USHORT          name_length = (MAX_SERVICE_NAME - 1);

    DBS_DECLARE_FUNCTION("DbServiceInfoTag2");

    gs_info = (GS_INFO_TAG_2 *)user_info;
    buffer_index = gs_info->ons->header->num_services_stored;

    if(EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME != 0)
    {
	    if(name_length >= EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME)
	    {
		    name_length = EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME - 1;
	    }
	    memcpy(gs_info->ons_data_tag_2[buffer_index].serv_name,
			    service_info->service_name,
			    name_length);
	    gs_info->ons_data_tag_2[buffer_index].serv_name[name_length] = '\0';
    }

    delivery_type = ONSUTIL_GetStoredDeliveryTypeFromServiceDeliveryType(
                        (SERVICE_DELIVERY_TYPE)service_info->delivery_type);

    if ((service_info->system_flags & BIT_FREE_CA_MODE) > 0)
    {
        flag_delivery_type |= STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK;
    }
    if ((service_info->system_flags & BIT_EIT_PF_AVAIL) > 0)
    {
        flag_delivery_type |= STORED_SERVICE_INFO_FLAG_EIT_PF_MASK;
    }
    if ((service_info->system_flags & BIT_EIT_SCH_AVAIL) > 0)
    {
        flag_delivery_type |= STORED_SERVICE_INFO_FLAG_EIT_SC_MASK;
    }

    flag_delivery_type |= (delivery_type & STORED_SERVICE_INFO_FLAG_DELIVERY_MASK);

    gs_info->ons_data_tag_2[buffer_index].delivery_list_index = service_info->descriptor_index;
    gs_info->ons_data_tag_2[buffer_index].flag_delivery_type = flag_delivery_type;
    gs_info->ons_data_tag_2[buffer_index].next_service = 0;
    gs_info->ons_data_tag_2[buffer_index].service_id = service_info->serv_ref.service_id;
    gs_info->ons_data_tag_2[buffer_index].serv_type = service_info->serv_type;
    gs_info->ons_data_tag_2[buffer_index].pseudo_ch_number = service_info->pseudo_ch;
    gs_info->ons_data_tag_2[buffer_index].reserved_2 = 0;
    gs_info->ons_data_tag_2[buffer_index].not_found_counter = 0;

    /* Need to update Genre and record replay info */
    gs_info->ons_data_tag_2[buffer_index].genre_type = 0;
    gs_info->ons_data_tag_2[buffer_index].record_replay_info = 0;

    gs_info->ons_data_tag_2[buffer_index].checksum = STORAGE_API_CheckSum(
        &gs_info->ons_data_tag_2[buffer_index], sizeof(STORED_SERVICE_INFO_TAG_2));

    ++ gs_info->ons->header->num_services_stored;

    DBS_LOG_INFO3(("buffer_index[%d] name[%s] lcn[%d] del_type[%d] del_index[%d]"
        " service_id[%d] serv_type[%d] check_sum[%d]", buffer_index,
        gs_info->ons_data_tag_2[buffer_index].serv_name,
        gs_info->ons_data_tag_2[buffer_index].pseudo_ch_number,
        gs_info->ons_data_tag_2[buffer_index].flag_delivery_type,
        gs_info->ons_data_tag_2[buffer_index].delivery_list_index,
        gs_info->ons_data_tag_2[buffer_index].service_id,
        gs_info->ons_data_tag_2[buffer_index].serv_type,
        gs_info->ons_data_tag_2[buffer_index].checksum));
    return SQLITE_OK;
}

static void ConvertServiceCacheToServiceTag2(STORED_SERVICE* ons, USHORT start,
    USHORT count, UBYTE* service_data)
{
    GS_INFO_TAG_2 gs_info = {0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    DBS_DECLARE_FUNCTION("ConvertServiceCacheToServiceTag2");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("start[%d] count[%d]", start, count));

    ons->header->num_services_stored = 0;
    gs_info.ons = ons;
    gs_info.ons_data_tag_2 = (STORED_SERVICE_INFO_TAG_2*)service_data;

    filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
    filter.flags_which_set = BIT_IN_3RD_PARTY_PERSIST_SERVICE;
    DBS_DB_GetServiceInfoCb(&filter, DbServiceInfoTag2, (void *)&gs_info);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static STATUS FFSWriteServiceCache(STORED_SERVICE* ons, ULONG file_id)
{
    FFS_ERROR   ffs_status          =   FFS_ERR_NOT_SUPPORTED;
    ULONG       service_cache_size  =   0;
    UBYTE*      service_data        =   NULL;
    USHORT      service_offset      =   0;
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    ULONG       start_time          =   0;
    ULONG       end_time            =   0;
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    DBS_DECLARE_FUNCTION("FFSWriteServiceCache");
    DBS_LOG_FN_ENTRY();

    service_cache_size = GetTagServiceSize(ons->header->content_tag) *
                            EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
    if (service_cache_size != 0)
    {
        service_data = (UBYTE *)DP_Malloc(service_cache_size);
        if (service_data != NULL)
        {
            memset(service_data, 0, service_cache_size);
            service_offset = sizeof(STORED_SERVICE_HEADER);
            if (ConvertServiceCacheToServiceTag != NULL)
            {
                ConvertServiceCacheToServiceTag(ons, 0,
                    EPGE_MAX_OTHER_NETWORK_SERVICES_STORED, service_data);

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
            APIGetOSTime(&start_time);
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

                ffs_status = STORAGE_API_WriteFile(file_id, service_offset,
                        service_data, service_cache_size);
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
            APIGetOSTime(&end_time);
            PROFILE_ONS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "PROFILE: FFSWriteServiceCache: ", "Time take to write Service "
                "Cache of size [%d] bytes is [%d] ", service_cache_size,
                end_time - start_time));
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */
            }

            DP_Free(service_data);
        }
        else
        {
            DBS_LOG_ERROR(("FFSWriteServiceCache: Unable to allocate memory[%d]",
                service_cache_size));
        }
    }

    DBS_LOG_INFO3(("FFSWriteServiceCache: Cache written to ffs - ffs status[%d]",
        ffs_status));

    DBS_LOG_FN_EXIT((ffs_status == FFS_ERR_OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return ((ffs_status == FFS_ERR_OK)?(OK):(ERROR));
}

static STATUS FFSWriteServiceCacheSlots(STORED_SERVICE* ons, ULONG file_id,
    ULONG modified_slot_count, USHORT* modified_slots)
{
    FFS_ERROR           ffs_status          =   FFS_ERR_NOT_SUPPORTED;
    ULONG               service_cache_size  =   0;
    ULONG               service_offset      =   0;
    USHORT              count               =   0;
    USHORT              slot_num            =   0;
    UBYTE*              ons_data            =   NULL;
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    ULONG               start_time          =   0;
    ULONG               end_time            =   0;
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    DBS_DECLARE_FUNCTION("FFSWriteServiceCacheSlots");
    DBS_LOG_FN_ENTRY();

    service_cache_size = GetTagServiceSize(ons->header->content_tag);
    if (service_cache_size != 0)
    {
        ons_data = (UBYTE *)DP_Malloc(service_cache_size);
        if (ons_data != NULL)
        {
            for (count = 0; count < modified_slot_count; count++)
            {
                memset(ons_data, 0, service_cache_size);
                slot_num = modified_slots[count];
                service_offset =
                    sizeof(STORED_SERVICE_HEADER) + slot_num * service_cache_size;

                if (ConvertServiceCacheToServiceTag != NULL)
                {
                    ConvertServiceCacheToServiceTag(ons, slot_num, 1, ons_data);

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
                APIGetOSTime(&start_time);
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

                ffs_status = STORAGE_API_WriteFile(file_id, service_offset,
                                    (UBYTE*)ons_data, service_cache_size);

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
                APIGetOSTime(&end_time);
                PROFILE_ONS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "PROFILE: FFSWriteServiceCacheSlots: ",
                    "Time take to write Service Cache of size [%d] bytes is [%d] ",
                    service_cache_size, end_time - start_time));
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */
                }

                if (ffs_status != FFS_ERR_OK)
                {
                    DBS_LOG_ERROR(("FFSWriteServiceCacheSlots: "
                        "STORAGE_API_WriteFile: Content Tag[%d] ffs status[%d]",
                        ons->header->content_tag, ffs_status));
                    break;
                }
            }
            DP_Free(ons_data);
        }
        else
        {
            DBS_LOG_ERROR(("FFSWriteServiceCacheSlots: Unable to allocate "
                "memory[%d]", service_cache_size));
        }
    }

    DBS_LOG_INFO3(("FFSWriteServiceCacheSlots: Cache written to ffs - "
        "ffs status[%d]", ffs_status));

    DBS_LOG_FN_EXIT((ffs_status == FFS_ERR_OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return ((ffs_status == FFS_ERR_OK)?(OK):(ERROR));
}

static STATUS OpenDeliveryFile(ONS_DELIVERY_BUCKET* bucket, UBYTE* file_name,
        ULONG* file_id, BOOLEAN* is_new_file_created)
{
    FFS_ERROR   ffs_status  =   FFS_ERR_OK;
    ULONG       file_size   =   0;

    DBS_DECLARE_FUNCTION("OpenDeliveryFile");
    DBS_LOG_FN_ENTRY();

    *is_new_file_created = FALSE;
    *file_id = 0;

    ffs_status = STORAGE_API_GetFile(file_name, O_WRONLY, 0, FALSE, file_id);

    if (ffs_status == FFS_ERR_OK)
    {
        DBS_LOG_INFO3(("OpenDeliveryFile: File[%s] aready present - File opened",
            file_name));
    }
    else if (ffs_status == FFS_ERR_FILE_NOT_FOUND)
    {
        file_size = ONSUTIL_GetDeliverySize(bucket, DELIVERY_COMPONENT_FILE);
        ffs_status = STORAGE_API_GetFile(file_name, O_WRONLY, file_size, TRUE,
                            file_id);

        DBS_LOG_INFO3(("OpenDeliveryFile: New file[%s] of size[%d] Created: "
            "ffs_status[%d]", file_name, file_size, ffs_status));

        *is_new_file_created = TRUE;
    }
    else
    {
        DBS_LOG_ERROR(("OpenDeliveryFile: STORAGE_API_GetFile: ffs status[%d]",
            ffs_status));
    }
    DBS_LOG_FN_EXIT((ffs_status == FFS_ERR_OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return ((ffs_status == FFS_ERR_OK)?(OK):(ERROR));
}

static STATUS FFSWriteDeliveryBucket(STORED_SERVICE* ons,
    ONS_DELIVERY_BUCKET* bucket,
    ULONG file_id)
{
    FFS_ERROR                   ffs_status  =   FFS_ERR_OK;
    STATUS                      status      =   ERROR;
    ULONG                       size        =   0;
    ULONG                       offset      =   0;
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    ULONG                       start       =   0;
    ULONG                       end         =   0;
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    DBS_DECLARE_FUNCTION("FFSWriteDeliveryBucket");
    DBS_LOG_FN_ENTRY();

    offset = ONS_DELIVERY_BUCKET_SIZE_IN_FILE;

    /* Writing only the delivery content with out header */
    size = ONSUTIL_GetDeliverySize(bucket, DELIVERY_COMPONENT_FILE) - offset;

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    APIGetOSTime(&start);
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    ffs_status = STORAGE_API_WriteFile(file_id, offset,
        (UBYTE*)(bucket->list.common), size);

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    APIGetOSTime(&end);
    PROFILE_ONS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "PROFILE: FFSWriteDeliveryBucket: ", "FFS Write Time for delivery "
        "bicket of size [%d] (offset = [%d]) is [%d]", size, offset,
        (end - start)));
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */
    DBS_LOG_INFO3(("FFSWriteDeliveryBucket: Comple Bucket has been written of "
        "size[%d] - ffs status [%d]", size, ffs_status));

    if (ffs_status == FFS_ERR_OK)
    {
        status = FFSWriteDeliveryBucketHeader(ons, bucket, file_id);
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static STATUS FFSWriteDeliverySlot(ONS_DELIVERY_BUCKET* bucket,
        USHORT delivery_index, ULONG file_id)
{
    FFS_ERROR                   ffs_status  =   FFS_ERR_OK;
    ULONG                       file_offset =   0;
    ULONG                       size        =   0;
#ifdef FEATURE_SATELLITE_SUPPORT
    ONS_SATELLITE_DELIVERY*    sat         =   NULL;
#endif /* FEATURE_SATELLITE_SUPPORT */
#ifdef FEATURE_CABLE_SUPPORT
    ONS_CABLE_DELIVERY*        cab         =   NULL;
#endif /* FEATURE_CABLE_SUPPORT */
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ONS_TERRESTRIAL_DELIVERY*  ter         =   NULL;
    ONS_TERRESTRIAL2_DELIVERY* ter2        =   NULL;
    ONS_ISDBT_DELIVERY*        isdbt       =   NULL;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    ONS_ATSCT_DELIVERY*        atsct       =   NULL;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    ULONG                       start       =   0;
    ULONG                       end         =   0;
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    DBS_DECLARE_FUNCTION("FFSWriteDeliverySlot");
    DBS_LOG_FN_ENTRY();

    file_offset  = ONS_DELIVERY_BUCKET_SIZE_IN_FILE;

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    APIGetOSTime(&start);
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
        {
            file_offset += delivery_index * sizeof(ONS_SATELLITE_DELIVERY);
            size = sizeof(ONS_SATELLITE_DELIVERY);
            sat = bucket->list.sat;
            ffs_status = STORAGE_API_WriteFile(file_id, file_offset,
                            (UBYTE*)&sat[delivery_index], size);

            DBS_LOG_INFO3(("FFSWriteDeliverySlotAt: Satellite: index[%d] "
                "offset[%d] size[%d] ffs_status[%d]", delivery_index,
                file_offset, size, ffs_status));
            break;
        }
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
        {
            file_offset += delivery_index * sizeof(ONS_CABLE_DELIVERY);
            size = sizeof(ONS_CABLE_DELIVERY);
            cab = bucket->list.cab;
            ffs_status = STORAGE_API_WriteFile(file_id, file_offset,
                            (UBYTE*)&cab[delivery_index], size);
            DBS_LOG_INFO3(("FFSWriteDeliverySlotAt: Cable: index[%d] offset[%d]"
                " size[%d] ffs_status[%d]", delivery_index, file_offset, size,
                ffs_status));
            break;
        }
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            file_offset += delivery_index * sizeof(ONS_TERRESTRIAL_DELIVERY);
            size = sizeof(ONS_TERRESTRIAL_DELIVERY);
            ter = bucket->list.ter;
            ffs_status = STORAGE_API_WriteFile(file_id, file_offset,
                            (UBYTE*)&ter[delivery_index], size);
            DBS_LOG_INFO3(("FFSWriteDeliverySlotAt: Terrestrial: index[%d] "
                "offset[%d] size[%d] ffs_status[%d]", delivery_index,
                file_offset, size, ffs_status));
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            file_offset += delivery_index * sizeof(ONS_TERRESTRIAL2_DELIVERY);
            size = sizeof(ONS_TERRESTRIAL2_DELIVERY);
            ter2 = bucket->list.ter2;
            ffs_status = STORAGE_API_WriteFile(file_id, file_offset,
                            (UBYTE*)&ter2[delivery_index], size);
            DBS_LOG_INFO3(("FFSWriteDeliverySlotAt: Terrestrial 2: index[%d] "
                "offset[%d] size[%d] ffs_status[%d]", delivery_index,
                file_offset, size, ffs_status));
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            file_offset += delivery_index * sizeof(ONS_ISDBT_DELIVERY);
            size = sizeof(ONS_ISDBT_DELIVERY);
            isdbt = bucket->list.isdbt;
            ffs_status = STORAGE_API_WriteFile(file_id, file_offset,
                            (UBYTE*)&isdbt[delivery_index], size);
            DBS_LOG_INFO3(("FFSWriteDeliverySlotAt: ISDBT: index[%d] offset[%d] "
                "size[%d] ffs_status[%d] ", delivery_index, file_offset,
                size, ffs_status));
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
        {
            file_offset += delivery_index * sizeof(ONS_ATSCT_DELIVERY);
            size = sizeof(ONS_ATSCT_DELIVERY);
            atsct = bucket->list.atsct;
            ffs_status = STORAGE_API_WriteFile(file_id, file_offset,
                            (UBYTE*)&atsct[delivery_index], size);
            DBS_LOG_INFO3(("FFSWriteDeliverySlotAt: ATSC: index[%d] offset[%d] "
                "size[%d] ffs_status[%d] ", delivery_index, file_offset,
                size, ffs_status));
            break;
        }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("FFSWriteDeliverySlotAt: Delivery Type[%d] is not "
                "supported", bucket->delivery_type));
            ONSDB_ASSERT;
            ffs_status = FFS_ERR_FILE_NOT_FOUND;
            break;
    }
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    APIGetOSTime(&end);
    PROFILE_ONS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "PROFILE: FFSWriteDeliverySlot: ", "FFS Write Time for delivery [%d] "
        "slot of size [%d] is [%d]", bucket->delivery_type, size, (end - start)));
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    DBS_LOG_FN_EXIT((ffs_status == FFS_ERR_OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return ((ffs_status == FFS_ERR_OK)?(OK):(ERROR));
}

static USHORT GetModifiedListThreshold(void)
{
    return ONS_DELIVERY_THRESHOLD_TO_WRITE;
}

static STATUS FFSWriteDeliveryBucketHeader(STORED_SERVICE* ons,
    ONS_DELIVERY_BUCKET* bucket, ULONG file_id)
{
    FFS_ERROR   ffs_status  =   FFS_ERR_OK;
    ULONG       size        =   0;
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    ULONG       start       =   0;
    ULONG       end         =   0;
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    DBS_DECLARE_FUNCTION("FFSWriteDeliveryBucketHeader");
    DBS_LOG_FN_ENTRY();

    size = ONS_DELIVERY_BUCKET_SIZE_IN_FILE;

    /* Write the modified time of the bucket same as service header
       Time will be written only to the modified files, not to all
       the delivery files. All the delivery files time should be
       lesser than the service header time */
    bucket->modified_time = ons->header->modified_time;
    bucket->checksum = STORAGE_API_CheckSum(bucket, size);

    DBS_LOG_INFO3(("FFSWriteDeliverySlots: writing header Modified Time[0x%x]",
        bucket->modified_time));
    /* Write the header of the bucket afte updating the slots */
#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    APIGetOSTime(&start);
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */

    ffs_status = STORAGE_API_WriteFile(file_id, 0, (UBYTE*)bucket, size);

#ifdef ONS_ENABLE_WRITE_TIME_PROFILE
    APIGetOSTime(&end);
    PROFILE_ONS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "PROFILE: FFSWriteDeliveryBucketHeader: ",
        "FFS Write Time for delivery header of size [%d] is [%d]",
                        size, (end - start)));
#endif /* ONS_ENABLE_WRITE_TIME_PROFILE */
    if (ffs_status != FFS_ERR_OK)
    {
        DBS_LOG_ERROR(("FFSWriteHeader: Error in writing header - ffs status[%d]",
            ffs_status));
    }

    DBS_LOG_FN_EXIT((ffs_status == FFS_ERR_OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return ((ffs_status == FFS_ERR_OK)?(OK):(ERROR));
}

static STATUS FFSWriteDeliveryCache(STORED_SERVICE* ons)
{
    STATUS                  status                  = OK;
    ULONG                   delivery_type           = 0;
    USHORT                  slot_num                = 0;
    USHORT                  modified_slot_count     = 0;
    USHORT                  modified_slot_threshold = 0;
    USHORT                  modified_index          = 0;
    ULONG                   file_id                 = 0;
    USHORT                  bucket_index            = 0;
    BOOLEAN                 is_modified             = 0;
    BOOLEAN                 is_new_file_created     = FALSE;
    USHORT*                 modified_delivery_list  = NULL;
    ONS_DELIVERY_BUCKET*   bucket                  = NULL;
    UBYTE                   file_name[ONS_FFS_MAX_FILE_NAME_LEN] = {0};

    DBS_DECLARE_FUNCTION("FFSWriteDeliveryCache");
    DBS_LOG_FN_ENTRY();

    /* While loop for delivery looping */
    delivery_type = DELIVERY_TYPE_SATELLITE;
    modified_slot_threshold = GetModifiedListThreshold();
    modified_delivery_list = (USHORT *)DP_Malloc(modified_slot_threshold *
                                                                sizeof(USHORT));
    if (modified_delivery_list != NULL)
    {
        while (delivery_type < DELIVERY_TYPE_MAX)
        {
            DBS_LOG_INFO3(("FFSWriteDeliveryCache: "
                "Delviery Loop: delivery_type[%d]", delivery_type));

            /* While loop for number of buckets looping */
            bucket = ons->delivery_bucket_list[delivery_type];
            ONSUTIL_GetDeliveryFileName(delivery_type, file_name);
            while (bucket != NULL)
            {
                DBS_LOG_INFO3(("FFSWriteDeliveryCache: "
                    "Bucket Loop: DelType[%d] File[%s] Size[%d] Count[%d]",
                    bucket->delivery_type, file_name, bucket->delivery_bucket_size,
                    bucket->delivery_count));

                /* While loop to count the number of slots modified and make a list */
                modified_slot_count = 0; /* Always start the count with 0 */
                bucket_index = 0;

                if ((bucket->modified_flag == ONS_DELIVERY_BUCKET_MODIFIED_FLAG) ||
                    (bucket->modified_flag == ONS_DELIVERY_BUCKET_RESET_FLAG))
                {
                    status = OpenDeliveryFile(bucket, file_name, &file_id,
                                &is_new_file_created);
                    if (status == OK)
                    {
                        if ((is_new_file_created    == FALSE) &&
                            (bucket->modified_flag  != ONS_DELIVERY_BUCKET_RESET_FLAG))
                        {
                            while (bucket_index < bucket->delivery_bucket_size)
                            {
                                is_modified = GetAndResetModifiedInfo(bucket,
                                                        bucket_index);
                                if (is_modified == TRUE)
                                {
                                    modified_delivery_list[modified_slot_count] =
                                                                bucket_index;

                                    modified_slot_count++;
                                    DBS_LOG_INFO3(("FFSWriteDeliveryCache: "
                                        "New Index[%d] added to modified list -"
                                        " list count[%d]", bucket_index,
                                        modified_slot_count));

                                    if (modified_slot_count == modified_slot_threshold)
                                    {
                                        DBS_LOG_INFO3(("FFSWriteDeliveryCache: "
                                            "Modified List Reached Threashold - "
                                            "Mark the whole file to be written"));

                                        modified_slot_count = ONS_MODIFIED_SLOT_COUNT_MAX;
                                        /* Number of slots modified exceeds the thredhold -
                                           Stop traverse and write the complete file */
                                        ResetAllModifiedInfo(bucket, bucket_index);
                                        break;
                                    }
                                }
                                bucket_index++;
                            }
                        }

                        if ((is_new_file_created    == TRUE) ||
                            (modified_slot_count    == ONS_MODIFIED_SLOT_COUNT_MAX) ||
                            (bucket->modified_flag  == ONS_DELIVERY_BUCKET_RESET_FLAG))
                        {
                            if (is_new_file_created == TRUE)
                            {
                                /* Reset all the modified info since complete
                                   bucket has to be wirtten to file */
                                ResetAllModifiedInfo(bucket, bucket_index);
                            }

                            /* Write the complete file */
                            status = FFSWriteDeliveryBucket(ons, bucket, file_id);
                            if (status != OK)
                            {
                                DBS_LOG_ERROR(("FFSWriteDeliveryCache: "
                                    "Failed to write delivery Bucket"));
                            }
                        }
                        else if (modified_slot_count > 0)
                        {
                            /* Number of modified slots is lesser than the thresold
                               Write only the slots from the modified list */
                            for (modified_index = 0;
                                modified_index < modified_slot_count;
                                modified_index++)
                            {
                                slot_num = modified_delivery_list[modified_index];
                                status = FFSWriteDeliverySlot(bucket, slot_num,
                                            file_id);
                                if (status != OK)
                                {
                                    DBS_LOG_ERROR(("FFSWriteDeliveryCache: "
                                        "Failed to write delivery slot[%d]",
                                        slot_num));
                                    break;
                                }
                            }
                            if (status == OK)
                            {
                                status = FFSWriteDeliveryBucketHeader(ons, bucket,
                                            file_id);
                            }
                        }
                        else
                        {
                            DBS_LOG_INFO3(("FFSWriteDeliveryCache: "
                                "Nothing to write - writing only header "));
                            /* Write only the header as there is no delivery
                               slot change */
                            status = FFSWriteDeliveryBucketHeader(ons, bucket,
                                            file_id);
                        }
                        STORAGE_API_CloseFile(file_id);
                    }
                    else
                    {
                        DBS_LOG_ERROR(("FFSWriteDeliveryCache: "
                            "Error in opening file[%s]", file_name));
                    }
                    /* Reset bucket Modified flag */
                    bucket->modified_flag = 0;
                }
                else
                {
                    DBS_LOG_INFO3(("FFSWriteDeliveryCache: Bucket Not Modified"));
                }

                if (status != OK)
                {
                    DBS_LOG_ERROR(("FFSWriteDeliveryCache: Failed to write "
                        "delivery slot while traversing bucket[%d]", slot_num));

                    break;
                }

                bucket = bucket->next_bucket;
                GetNextDeliveryFileName( delivery_type, file_name);
            }
            if (status != OK)
            {
                DBS_LOG_ERROR(("FFSWriteDeliveryCache: "
                    "Failed to write delivery slot[%d]", slot_num));
                break;
            }

            delivery_type++;
        }
        DP_Free(modified_delivery_list);
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static ULONG GetTagServiceSize(ONS_CONTENT_TAG content_tag)
{
    ULONG size = 0;

    DBS_DECLARE_FUNCTION("GetTagServiceSize");
    DBS_LOG_FN_ENTRY();

    switch (content_tag)
    {
        case ONS_CONTENT_TAG_1:
        {
            size = sizeof(STORED_SERVICE_INFO_TAG_1);
            break;
        }

        case ONS_CONTENT_TAG_2:
        {
            size = sizeof(STORED_SERVICE_INFO_TAG_2);
            break;
        }
        default:
            DBS_LOG_ERROR(("GetTagServiceSize: Invalid Content Type[%d]",
                content_tag));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return size;
}

/* Delivery Entries are marked in the first bit of the checksum if the entry
   has been modified, the write process includes the resetting of these marked
   bit also beacause, it will also be considered in the next write operation.
   This function will reset all the modifed (marked) bits of checksum in all the
   delievry entries of the given bucket starting from the given index. This
   function has to be called if the complete bucket has to be written or the
   modified threshold value has been reached for the bucket */
static void ResetAllModifiedInfo(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index)
{
#ifdef FEATURE_SATELLITE_SUPPORT
    ONS_SATELLITE_DELIVERY*    sat             = NULL;
#endif /* FEATURE_SATELLITE_SUPPORT */
#ifdef FEATURE_CABLE_SUPPORT
    ONS_CABLE_DELIVERY*        cab             = NULL;
#endif /* FEATURE_CABLE_SUPPORT */
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ONS_TERRESTRIAL_DELIVERY*  ter             = NULL;
    ONS_TERRESTRIAL2_DELIVERY* ter2            = NULL;
    ONS_ISDBT_DELIVERY*        isdbt           = NULL;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    ONS_ATSCT_DELIVERY*        atsct           = NULL;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

    DBS_DECLARE_FUNCTION("ResetAllModifiedInfo");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
        {
            sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
            for ( ; bucket_index < bucket->delivery_bucket_size; bucket_index++)
            {
                sat[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
        {
            cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
            for ( ; bucket_index < bucket->delivery_bucket_size; bucket_index++)
            {
                cab[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
            for ( ; bucket_index < bucket->delivery_bucket_size; bucket_index++)
            {
                ter[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
            for ( ; bucket_index < bucket->delivery_bucket_size; bucket_index++)
            {
                ter2[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
            for ( ; bucket_index < bucket->delivery_bucket_size; bucket_index++)
            {
                isdbt[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
        {
            atsct = (ONS_ATSCT_DELIVERY*)bucket->list.atsct;
            for ( ; bucket_index < bucket->delivery_bucket_size; bucket_index++)
            {
                atsct[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("ResetAllModifiedInfo: Unsupported delivery type[%d]",
                bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

/* Delivery Entries are marked in the first bit of the checksum if the entry
   has been modified, the write process includes the resetting of these marked
   bit also because, it will also be considered in the next write operation.
   This funtion will get return whether the give index in the bucket is modifed
   and resets the modified (marked) bit in the check sum */
static BOOLEAN GetAndResetModifiedInfo(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index)
{
    BOOLEAN                     is_modified     = FALSE;
#ifdef FEATURE_SATELLITE_SUPPORT
    ONS_SATELLITE_DELIVERY*    sat             = NULL;
#endif /* FEATURE_SATELLITE_SUPPORT */
#ifdef FEATURE_CABLE_SUPPORT
    ONS_CABLE_DELIVERY*        cab             = NULL;
#endif /* FEATURE_CABLE_SUPPORT */
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ONS_TERRESTRIAL_DELIVERY*  ter             = NULL;
    ONS_TERRESTRIAL2_DELIVERY* ter2            = NULL;
    ONS_ISDBT_DELIVERY*        isdbt           = NULL;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    ONS_ATSCT_DELIVERY*        atsct           = NULL;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

    DBS_DECLARE_FUNCTION("GetAndResetModifiedInfo");
    DBS_LOG_FN_ENTRY();

    switch (bucket->delivery_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
        {
            sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;
            if ((sat[bucket_index].checksum & ONS_DELIVERY_MODIFIED_MASK)
                == ONS_DELIVERY_MODIFIED_MASK)
            {
                is_modified = TRUE;
                sat[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
        {
            cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
            if ((cab[bucket_index].checksum & ONS_DELIVERY_MODIFIED_MASK)
                == ONS_DELIVERY_MODIFIED_MASK)
            {
                is_modified = TRUE;
                cab[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
            if ((ter[bucket_index].checksum & ONS_DELIVERY_MODIFIED_MASK) ==
                ONS_DELIVERY_MODIFIED_MASK)
            {
                is_modified = TRUE;
                ter[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }

        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
            if ((ter2[bucket_index].checksum & ONS_DELIVERY_MODIFIED_MASK)
                == ONS_DELIVERY_MODIFIED_MASK)
            {
                is_modified = TRUE;
                ter2[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
            if ((isdbt[bucket_index].checksum & ONS_DELIVERY_MODIFIED_MASK)
                == ONS_DELIVERY_MODIFIED_MASK)
            {
                is_modified = TRUE;
                isdbt[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
        {
            atsct = (ONS_ATSCT_DELIVERY*)bucket->list.atsct;
            if ((atsct[bucket_index].checksum & ONS_DELIVERY_MODIFIED_MASK) == ONS_DELIVERY_MODIFIED_MASK)
            {
                is_modified = TRUE;
                atsct[bucket_index].checksum &= (~ONS_DELIVERY_MODIFIED_MASK);
            }
            break;
        }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("GetAndResetModifiedInfo: "
                "Unsupported delivery type[%d]", bucket->delivery_type));
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_modified;
}

#endif /* FEATURE_FFS */

#ifdef FEATURE_CABLE_SUPPORT
static DELIVERY_MATCH CabCompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_CABLE_DELIVERY*        cab             =   NULL;
    DELIVERY_MATCH              compare_result  =   DELIVERY_MATCH_NONE;

    cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
    if ((cab[bucket_index].usage_count      > 0) &&
        (cab[bucket_index].usage_count      < 255) &&
        (cab[bucket_index].ts_id            == desc->delivery.cab.ts_id) &&
        (cab[bucket_index].network_id       == desc->delivery.cab.network_id) &&
        (cab[bucket_index].modulation       == desc->delivery.cab.modulation) &&
        (cab[bucket_index].fec_inner_outer  ==
                                        desc->delivery.cab.fec_inner_outer) &&
        (cab[bucket_index].frequency        == desc->delivery.cab.frequency) &&
        (cab[bucket_index].symbol_rate      == desc->delivery.cab.symbol_rate))
    {
        compare_result = DELIVERY_MATCH_ALL;
    }
    return compare_result;
}

static void CabConvertToStoredDelivery( DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info)
{
    delivery_info->type = DELIVERY_TYPE_CABLE;
    delivery_info->delivery.cab.ts_id = delivery_info->ts_id =
                            desc_info->srv_ref.transport_stream_id;
    delivery_info->delivery.cab.network_id = delivery_info->network_id =
                            desc_info->srv_ref.original_network_id;
    delivery_info->delivery.cab.modulation = desc_info->desc.network.cable.modulation;
    /* fec_inner_outer Variable format for Cable
     * -----------------------------------------------------------------------------------------
     * | Bit-7  | Bit-6 | Bit-5 | Bit-4    | Bit-3    | Bit-2    | Bit-1       | Bit-0         |
     * -----------------------------------------------------------------------------------------
     * |          FEC Inner (4 bits)       |              FEC Outter (4 bits)                  |
     * -----------------------------------------------------------------------------------------
     */
    delivery_info->delivery.cab.fec_inner_outer =
                            ((desc_info->desc.network.cable.FEC_inner &
                                DELIVERY_CAB_FEC_MASK) <<
                                    DELIVERY_CAB_FEC_INNER_SHIFT) |
                            (desc_info->desc.network.cable.FEC_outer &
                                DELIVERY_CAB_FEC_MASK);
    delivery_info->delivery.cab.frequency = desc_info->desc.network.cable.frequency;
    delivery_info->delivery.cab.symbol_rate = desc_info->desc.network.cable.symbol_rate;
}

static void CabCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_CABLE_DELIVERY*        cab             =   NULL;

    DBS_DECLARE_FUNCTION("CabValidateBucketData");

    cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
    cab[bucket_index].ts_id = desc->ts_id;
    cab[bucket_index].network_id = desc->network_id;
    cab[bucket_index].modulation = desc->delivery.cab.modulation;
    cab[bucket_index].fec_inner_outer = desc->delivery.cab.fec_inner_outer;
    cab[bucket_index].frequency = desc->delivery.cab.frequency;
    cab[bucket_index].symbol_rate = desc->delivery.cab.symbol_rate;
    cab[bucket_index].usage_count = 1;
    cab[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                        STORAGE_API_CheckSum((void*)&cab[bucket_index],
                                sizeof(ONS_CABLE_DELIVERY));

    bucket->delivery_count++;
    bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
            ONS_DELIVERY_BUCKET_SIZE_IN_FILE);

    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
    if (bucket->delivery_count > bucket->delivery_bucket_size)
    {
        DBS_LOG_ERROR(("CabCopyDeliveryToBucket: Invalid delivery count[%d] "
            "bucket size[%d]", bucket->delivery_count,
            bucket->delivery_bucket_size));
        ONSDB_ASSERT;
    }
}

static STATUS CabGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info)
{
    ONS_CABLE_DELIVERY*        cab             =   NULL;
    STATUS                      status          =   ERROR;

    DBS_DECLARE_FUNCTION("CabValidateBucketData");

    cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
    if (cab[bucket_index].usage_count > 0)
    {
        delivery_info->type = DELIVERY_TYPE_CABLE;
        delivery_info->delivery.cab = cab[bucket_index];
        delivery_info->ts_id = cab[bucket_index].ts_id;
        delivery_info->network_id = cab[bucket_index].network_id;
        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("CabGetDeliveryInfo: Usage count is 0 for bucket index[%d]",
            bucket_index));
    }
    return status;
}

static void CabConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc)
{
    desc->network.cable.modulation = delivery_info->delivery.cab.modulation;
    desc->network.cable.FEC_inner =
                    ((delivery_info->delivery.cab.fec_inner_outer >>
                        DELIVERY_CAB_FEC_INNER_SHIFT) &
                            DELIVERY_CAB_FEC_MASK);
    desc->network.cable.FEC_outer =
                    (delivery_info->delivery.cab.fec_inner_outer &
                        DELIVERY_CAB_FEC_MASK);
    desc->network.cable.frequency = delivery_info->delivery.cab.frequency;
    desc->network.cable.symbol_rate = delivery_info->delivery.cab.symbol_rate;
}

static USHORT CabIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_CABLE_DELIVERY*        cab             =   NULL;
    USHORT                      usage_count     =   ONS_INVALID_SLOT_ID;

    cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
    cab[bucket_index].usage_count++;
    cab[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&cab[bucket_index],
                            sizeof(ONS_CABLE_DELIVERY));
    usage_count = cab[bucket_index].usage_count;
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    return usage_count;
}

static USHORT CabDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_CABLE_DELIVERY*        cab             =   NULL;
    USHORT                      usage_count     =   ONS_INVALID_SLOT_ID;

    DBS_DECLARE_FUNCTION("CabValidateBucketData");

    cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
    if (cab[bucket_index].usage_count > 0)
    {
        cab[bucket_index].usage_count--;
        if (cab[bucket_index].usage_count == 0)
        {
            /* None of the services is using this delivery slot so reset it */
            memset(&cab[bucket_index], 0, sizeof(ONS_CABLE_DELIVERY));
            bucket->delivery_count--;
            bucket->checksum = STORAGE_API_CheckSum((void*)bucket, ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
        }
        cab[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&cab[bucket_index],
                            sizeof(ONS_CABLE_DELIVERY));
        usage_count = cab[bucket_index].usage_count;
        bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
    }
    else
    {
        DBS_LOG_ERROR(("CabDecrementUsageCount: Invalid Usage Count[%d] "
            "bucket index[%d]", cab[bucket_index].usage_count, bucket_index));
    }
    return usage_count;
}

static STATUS CabValidateBucketData(ONS_DELIVERY_BUCKET* bucket)
{
    UBYTE       calc_checksum   =   0;
    STATUS      status          =   OK;
    USHORT      bucket_index    =   0;
    ONS_CABLE_DELIVERY*        cab             =   NULL;

    DBS_DECLARE_FUNCTION("CabValidateBucketData");

    calc_checksum = STORAGE_API_CheckSum(bucket, ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    if (calc_checksum == (bucket->checksum & ONS_CHECKSUM_MASK))
    {
        cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
            bucket_index++)
        {
            if (cab[bucket_index].usage_count != 0)
            {
                calc_checksum = STORAGE_API_CheckSum(&cab[bucket_index],
                    sizeof(ONS_CABLE_DELIVERY));
                if (calc_checksum != (cab[bucket_index].checksum & ONS_CHECKSUM_MASK))
                {
                    status = ONS_ERROR_DATA_CORRUPTED;
                    DBS_LOG_ERROR(("CabValidateBucketData: Bucket data checksum"
                        " did not match for index[%d]", bucket_index));
                    break;
                }
            }
        }
    }
    else
    {
        status = ONS_ERROR_DATA_CORRUPTED;
        DBS_LOG_ERROR(("CabValidateBucketData: Bucket header checksum "
            "did not match"));
    }
    return status;
}

static void CabUpdateDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index,  DELIVERY_DESC *desc)
{
    ONS_CABLE_DELIVERY *cab = NULL;

    DBS_DECLARE_FUNCTION("CabUpdateDelivery");

    cab = (ONS_CABLE_DELIVERY*)bucket->list.cab;
    cab[bucket_index].frequency = desc->network.cable.frequency;
    cab[bucket_index].symbol_rate = desc->network.cable.symbol_rate;
    cab[bucket_index].modulation = desc->network.cable.modulation;
    cab[bucket_index].fec_inner_outer = ((desc->network.cable.FEC_inner &
        DELIVERY_CAB_FEC_MASK) << DELIVERY_CAB_FEC_INNER_SHIFT) |
        (desc->network.cable.FEC_outer & DELIVERY_CAB_FEC_MASK);

    DBS_LOG_INFO3(("CabUpdateDelivery : Freq[0x%x] Sym[0x%x]",
        cab[bucket_index].frequency, cab[bucket_index].symbol_rate));
    cab[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
        STORAGE_API_CheckSum((void*)&cab[bucket_index], sizeof(ONS_CABLE_DELIVERY));
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
}
#endif /* FEATURE_CABLE_SUPPORT */

static void SatelliteUpdateDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index,  DELIVERY_DESC *desc)
{
    ONS_SATELLITE_DELIVERY *sat = NULL;

    sat = (ONS_SATELLITE_DELIVERY*)bucket->list.sat;

    sat[bucket_index].frequency = desc->network.satellite.frequency;
    sat[bucket_index].symbol_rate_fec_inner = (desc->network.satellite.symbol_rate &
                                    DELIVERY_SAT_SYMBOL_RATE_MASK) << DELIVERY_SAT_SYMBOL_RATE_SHIFT;
    sat[bucket_index].symbol_rate_fec_inner |= desc->network.satellite.FEC_inner &
                                    DELIVERY_SAT_FEC_INNER_MASK;

    sat[bucket_index].flag = desc->network.satellite.polarisation & DELIVERY_SAT_POLARISATION_MASK;
    sat[bucket_index].flag |= (desc->network.satellite.modulation & DELIVERY_SAT_MODULATION_MASK) <<
                                        DELIVERY_SAT_MODULATION_SHIFT;
    sat[bucket_index].flag |= (desc->network.satellite.west_east_flag & DELIVERY_SAT_WEST_EAST_MASK) <<
                                        DELIVERY_SAT_WEST_EAST_SHIFT;

    sat[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
        STORAGE_API_CheckSum((void*)&sat[bucket_index], sizeof(ONS_SATELLITE_DELIVERY));

    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
}

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static DELIVERY_MATCH TerCompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_TERRESTRIAL_DELIVERY*  ter             =   NULL;
    DELIVERY_MATCH              compare_result  =   DELIVERY_MATCH_NONE;

    ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
    /* Terrestrial comparison has to be done based on the ts and nw id
       as MFN is supported */
    if ((ter[bucket_index].usage_count      > 0) &&
        (ter[bucket_index].usage_count      < 255) &&
        (ter[bucket_index].ts_id            == desc->delivery.ter.ts_id) &&
        (ter[bucket_index].network_id       == desc->delivery.ter.network_id))
    {
        compare_result = DELIVERY_MATCH_ONLY_TS_NW_ID;
        if (ter[bucket_index].frequency == desc->delivery.ter.frequency)
        {
            compare_result = DELIVERY_MATCH_TS_NW_ID_FREQ;
            if ((ter[bucket_index].bandwidth    ==
                    desc->delivery.ter.bandwidth) &&
                (ter[bucket_index].hie_cons_trans ==
                    desc->delivery.ter.hie_cons_trans) &&
                (ter[bucket_index].code_rate_guard ==
                    desc->delivery.ter.code_rate_guard))
            {
                compare_result = DELIVERY_MATCH_ALL;
            }
        }
    }
    return compare_result;
}

static DELIVERY_MATCH Ter2CompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_TERRESTRIAL2_DELIVERY*  ter2          = NULL;
    DELIVERY_MATCH              compare_result = DELIVERY_MATCH_NONE;

    ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
    /* Terrestrial comparison has to be done based on the ts and nw id
       as MFN is supported */
    if ((ter2[bucket_index].usage_count      > 0) &&
        (ter2[bucket_index].usage_count      < 255) &&
        (ter2[bucket_index].ts_id            == desc->delivery.ter2.ts_id) &&
        (ter2[bucket_index].network_id       == desc->delivery.ter2.network_id))
    {
        compare_result = DELIVERY_MATCH_ONLY_TS_NW_ID;
        if (ter2[bucket_index].frequency == desc->delivery.ter2.frequency)
        {
            compare_result = DELIVERY_MATCH_TS_NW_ID_FREQ;
            if ((ter2[bucket_index].bandwidth_other_freq_flag ==
                    desc->delivery.ter2.bandwidth_other_freq_flag) &&
                (ter2[bucket_index].guard_trans_iomode ==
                    desc->delivery.ter2.guard_trans_iomode) &&
                (ter2[bucket_index].plp_id == desc->delivery.ter2.plp_id))
            {
                compare_result = DELIVERY_MATCH_ALL;
            }
        }
    }
    return compare_result;
}

static DELIVERY_MATCH IsdbtCompareDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_ISDBT_DELIVERY*  isdbt          = NULL;
    DELIVERY_MATCH        compare_result = DELIVERY_MATCH_NONE;

    isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
    /* Terrestrial comparison has to be done based on the ts and nw id
       as MFN is supported */
    if ((isdbt[bucket_index].usage_count      > 0) &&
        (isdbt[bucket_index].usage_count      < 255) &&
        (isdbt[bucket_index].ts_id == desc->delivery.isdbt.ts_id) &&
        (isdbt[bucket_index].network_id == desc->delivery.isdbt.network_id))
    {
        compare_result = DELIVERY_MATCH_ONLY_TS_NW_ID;
        if (isdbt[bucket_index].frequency == desc->delivery.isdbt.frequency)
        {
            compare_result = DELIVERY_MATCH_TS_NW_ID_FREQ;
            if (isdbt[bucket_index].guard_trans_mode ==
                    desc->delivery.isdbt.guard_trans_mode)
            {
                compare_result = DELIVERY_MATCH_ALL;
            }
        }
    }
    return compare_result;
}

static void TerConvertToStoredDelivery(DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info)
{
    delivery_info->type = DELIVERY_TYPE_TERRESTRIAL;
    delivery_info->delivery.ter.ts_id =
                        delivery_info->ts_id =
                            desc_info->srv_ref.transport_stream_id;
    delivery_info->delivery.ter.network_id =
                        delivery_info->network_id =
                            desc_info->srv_ref.original_network_id;

    delivery_info->delivery.ter.bandwidth =
                        desc_info->desc.network.terrestrial.bandwidth;

    delivery_info->delivery.ter.hie_cons_trans =
                        (desc_info->desc.network.terrestrial.hierarchy_info &
                                DELIVERY_TER_HEIRARCHY_MASK) <<
                                DELIVERY_TER_HEIRARCHY_SHIFT;
    delivery_info->delivery.ter.hie_cons_trans |=
                        (desc_info->desc.network.terrestrial.constellation &
                                DELIVERY_TER_CONSTEL_MASK) <<
                                DELIVERY_TER_CONSTEL_SHIFT;
    delivery_info->delivery.ter.hie_cons_trans |=
                        (desc_info->desc.network.terrestrial.transmission_mode &
                                DELIVERY_TER_TRANS_MODE_MASK) <<
                                DELIVERY_TER_TRANS_MODE_SHIFT;
    delivery_info->delivery.ter.hie_cons_trans |=
                        (desc_info->desc.network.terrestrial.other_frequency_flag &
                                DELIVERY_TER_OTHER_FREQ_FLAG_MASK);

    delivery_info->delivery.ter.code_rate_guard =
                        (desc_info->desc.network.terrestrial.code_rate_lo &
                                DELIVERY_TER_CODE_RATE_LOW_MASK) <<
                                DELIVERY_TER_CODE_RATE_LOW_SHIFT;
    delivery_info->delivery.ter.code_rate_guard |=
                        (desc_info->desc.network.terrestrial.code_rate_hi &
                                DELIVERY_TER_CODE_RATE_HIGH_MASK) <<
                                DELIVERY_TER_CODE_RATE_HIGH_SHIFT;
    delivery_info->delivery.ter.code_rate_guard |=
                        (desc_info->desc.network.terrestrial.guard_interval &
                                DELIVERY_TER_GUARD_INTERVAL_MASK) <<
                                DELIVERY_TER_GUARD_INTERVAL_SHIFT;

    delivery_info->delivery.ter.frequency =
                        desc_info->desc.network.terrestrial.frequency;

    delivery_info->delivery.ter.flag = 0;
    delivery_info->delivery.ter.mfn_next_index = ONS_INVALID_SLOT_ID;
    delivery_info->delivery.ter.signal_quality = desc_info->signal_quality;
    delivery_info->delivery.ter.signal_strength = desc_info->signal_strength;
}

static void Ter2ConvertToStoredDelivery(DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info)
{
    delivery_info->type = DELIVERY_TYPE_TERRESTRIAL2;
    delivery_info->delivery.ter2.ts_id =
                        delivery_info->ts_id =
                            desc_info->srv_ref.transport_stream_id;
    delivery_info->delivery.ter2.network_id =
                        delivery_info->network_id =
                            desc_info->srv_ref.original_network_id;

    delivery_info->delivery.ter2.bandwidth_other_freq_flag =
        (desc_info->desc.network.t2_terrestrial.bandwidth &
        DELIVERY_TER2_BANDWIDTH_MASK) <<
        DELIVERY_TER2_BANDWIDTH_SHIFT;

    delivery_info->delivery.ter2.bandwidth_other_freq_flag |=
        (desc_info->desc.network.t2_terrestrial.other_frequency_flag &
        DELIVERY_TER2_OTHER_FREQ_FLAG_MASK);

    delivery_info->delivery.ter2.guard_trans_iomode =
        (desc_info->desc.network.t2_terrestrial.guard_interval &
        DELIVERY_TER2_GUARD_INTERVAL_MASK) <<
        DELIVERY_TER2_GUARD_INTERVAL_SHIFT;

    delivery_info->delivery.ter2.guard_trans_iomode |=
        (desc_info->desc.network.t2_terrestrial.transmission_mode &
        DELIVERY_TER2_TRANS_MODE_MASK) <<
        DELIVERY_TER2_TRANS_MODE_SHIFT;

    delivery_info->delivery.ter2.guard_trans_iomode |=
        (desc_info->desc.network.t2_terrestrial.siso_miso &
        DELIVERY_TER2_IO_MODE_MASK);

    delivery_info->delivery.ter2.frequency =
                        desc_info->desc.network.t2_terrestrial.frequency;

    delivery_info->delivery.ter2.plp_id =
                desc_info->desc.network.t2_terrestrial.plp_id;

    delivery_info->delivery.ter2.flag = 0;
    delivery_info->delivery.ter2.mfn_next_index = ONS_INVALID_SLOT_ID;
    delivery_info->delivery.ter2.signal_quality = desc_info->signal_quality;
    delivery_info->delivery.ter2.signal_strength = desc_info->signal_strength;
}

static void IsdbtConvertToStoredDelivery( DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info)
{
    delivery_info->type = DELIVERY_TYPE_ISDB_TERRESTRIAL;
    delivery_info->delivery.isdbt.ts_id =
                        delivery_info->ts_id =
                            desc_info->srv_ref.transport_stream_id;
    delivery_info->delivery.isdbt.network_id =
                        delivery_info->network_id =
                            desc_info->srv_ref.original_network_id;

    delivery_info->delivery.isdbt.guard_trans_mode =
        (desc_info->desc.network.isdb_tb_delivery.guard_interval &
        DELIVERY_ISDBT_GUARD_INTERVAL_MASK) <<
        DELIVERY_ISDBT_GUARD_INTERVAL_SHIFT;

    delivery_info->delivery.isdbt.guard_trans_mode |=
        (desc_info->desc.network.isdb_tb_delivery.transmission_mode &
        DELIVERY_ISDBT_TRANS_MODE_MASK);

    delivery_info->delivery.isdbt.frequency =
                        desc_info->desc.network.isdb_tb_delivery.frequency;

    delivery_info->delivery.isdbt.flag = 0;
    delivery_info->delivery.isdbt.reserved = 0;
    delivery_info->delivery.isdbt.mfn_next_index = ONS_INVALID_SLOT_ID;
    delivery_info->delivery.isdbt.signal_quality = desc_info->signal_quality;
    delivery_info->delivery.isdbt.signal_strength = desc_info->signal_strength;
}

static void TerCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_TERRESTRIAL_DELIVERY*  ter             =   NULL;
    DBS_DECLARE_FUNCTION("TerCopyDeliveryToBucket");

    ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
    ter[bucket_index].ts_id = desc->ts_id;
    ter[bucket_index].network_id = desc->network_id;
    ter[bucket_index].bandwidth = desc->delivery.ter.bandwidth;
    ter[bucket_index].hie_cons_trans = desc->delivery.ter.hie_cons_trans;
    ter[bucket_index].code_rate_guard = desc->delivery.ter.code_rate_guard;
    ter[bucket_index].signal_quality = desc->delivery.ter.signal_quality;
    ter[bucket_index].signal_strength = desc->delivery.ter.signal_strength;
    ter[bucket_index].frequency = desc->delivery.ter.frequency;
    ter[bucket_index].reserved = 0;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    ter[bucket_index].flag = 0;
#else /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
    /* Hardcode this as first entry as MFN is not supported - Needed if
       deployed without MFN and later MFN support is enabled */
    ter[bucket_index].flag = DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
    ter[bucket_index].mfn_next_index = ONS_INVALID_SLOT_ID;
    ter[bucket_index].usage_count = 1;
    ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                        STORAGE_API_CheckSum((void*)&ter[bucket_index],
                            sizeof(ONS_TERRESTRIAL_DELIVERY));

    bucket->delivery_count++;
    bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
        ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    if (bucket->delivery_count > bucket->delivery_bucket_size)
    {
        DBS_LOG_ERROR(("TerCopyDeliveryToBucket: Invalid delivery count[%d] "
            "bucket size[%d]", bucket->delivery_count,
            bucket->delivery_bucket_size));
        ONSDB_ASSERT;
    }
}

static void Ter2CopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_TERRESTRIAL2_DELIVERY*  ter2 = NULL;

    DBS_DECLARE_FUNCTION("Ter2CopyDeliveryToBucket");

    ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
    ter2[bucket_index].ts_id = desc->ts_id;
    ter2[bucket_index].network_id = desc->network_id;
    ter2[bucket_index].bandwidth_other_freq_flag =
            desc->delivery.ter2.bandwidth_other_freq_flag;
    ter2[bucket_index].guard_trans_iomode = desc->delivery.ter2.guard_trans_iomode;
    ter2[bucket_index].plp_id = desc->delivery.ter2.plp_id;
    ter2[bucket_index].signal_quality = desc->delivery.ter2.signal_quality;
    ter2[bucket_index].signal_strength = desc->delivery.ter2.signal_strength;
    ter2[bucket_index].frequency = desc->delivery.ter2.frequency;
    ter2[bucket_index].reserved = 0;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    ter2[bucket_index].flag = 0;
#else /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
    /* Hardcode this as first entry as MFN is not supported - Needed if
       deployed without MFN and later MFN support is enabled */
    ter2[bucket_index].flag = DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
    ter2[bucket_index].mfn_next_index = ONS_INVALID_SLOT_ID;
    ter2[bucket_index].usage_count = 1;
    ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                        STORAGE_API_CheckSum((void*)&ter2[bucket_index],
                            sizeof(ONS_TERRESTRIAL2_DELIVERY));

    bucket->delivery_count++;
    bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
        ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    if (bucket->delivery_count > bucket->delivery_bucket_size)
    {
        DBS_LOG_ERROR(("Ter2CopyDeliveryToBucket: Invalid delivery count[%d] "
            "bucket size[%d]", bucket->delivery_count,
            bucket->delivery_bucket_size));
        ONSDB_ASSERT;
    }
}

static void IsdbtCopyDeliveryToBucket(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* desc)
{
    ONS_ISDBT_DELIVERY* isdbt = NULL;

    DBS_DECLARE_FUNCTION("IsdbtCopyDeliveryToBucket");

    isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
    isdbt[bucket_index].ts_id            = desc->ts_id;
    isdbt[bucket_index].network_id       = desc->network_id;
    isdbt[bucket_index].guard_trans_mode = desc->delivery.isdbt.guard_trans_mode;
    isdbt[bucket_index].signal_quality   = desc->delivery.isdbt.signal_quality;
    isdbt[bucket_index].signal_strength  = desc->delivery.isdbt.signal_strength;
    isdbt[bucket_index].frequency        = desc->delivery.isdbt.frequency;
    isdbt[bucket_index].reserved         = 0;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    isdbt[bucket_index].flag = 0;
#else /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
    /* Hardcode this as first entry as MFN is not supported - Needed if
       deployed without MFN and later MFN support is enabled */
    isdbt[bucket_index].flag = DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
    isdbt[bucket_index].mfn_next_index = ONS_INVALID_SLOT_ID;
    isdbt[bucket_index].usage_count = 1;
    isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                        STORAGE_API_CheckSum((void*)&isdbt[bucket_index],
                            sizeof(ONS_TERRESTRIAL2_DELIVERY));

    bucket->delivery_count++;
    bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
            ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    if (bucket->delivery_count > bucket->delivery_bucket_size)
    {
        DBS_LOG_ERROR(("IsdbtCopyDeliveryToBucket: Invalid delivery count[%d] "
            "bucket size[%d]", bucket->delivery_count,
            bucket->delivery_bucket_size));
        ONSDB_ASSERT;
    }
}

static STATUS TerGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info)
{
    ONS_TERRESTRIAL_DELIVERY*  ter             =   NULL;
    STATUS                      status          =   ERROR;

    DBS_DECLARE_FUNCTION("TerGetDeliveryInfo");

    ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;
    if (ter[bucket_index].usage_count > 0)
    {
        delivery_info->type = DELIVERY_TYPE_TERRESTRIAL;
        delivery_info->delivery.ter = ter[bucket_index];
        delivery_info->ts_id = ter[bucket_index].ts_id;
        delivery_info->network_id = ter[bucket_index].network_id;
        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("TerGetDeliveryInfo: Usage count is 0 for bucket index[%d]",
            bucket_index));
    }
    return status;
}

static STATUS Ter2GetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info)
{
    ONS_TERRESTRIAL2_DELIVERY* ter2    = NULL;
    STATUS                                      status = ERROR;

    DBS_DECLARE_FUNCTION("Ter2GetDeliveryInfo");

    ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
    if (ter2[bucket_index].usage_count > 0)
    {
        delivery_info->type = DELIVERY_TYPE_TERRESTRIAL2;
        delivery_info->delivery.ter2 = ter2[bucket_index];
        delivery_info->ts_id = ter2[bucket_index].ts_id;
        delivery_info->network_id = ter2[bucket_index].network_id;
        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("Ter2GetDeliveryInfo: Usage count is 0 for bucket "
            "index[%d]", bucket_index));
    }
    return status;
}

static STATUS IsdbtGetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info)
{
    ONS_ISDBT_DELIVERY* isdbt   = NULL;
    STATUS               status  = ERROR;

    DBS_DECLARE_FUNCTION("IsdbtGetDeliveryInfo");

    isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
    if (isdbt[bucket_index].usage_count > 0)
    {
        delivery_info->type = DELIVERY_TYPE_ISDB_TERRESTRIAL;
        delivery_info->delivery.isdbt = isdbt[bucket_index];
        delivery_info->ts_id = isdbt[bucket_index].ts_id;
        delivery_info->network_id = isdbt[bucket_index].network_id;
        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("IsdbtGetDeliveryInfo: Usage count is 0 for bucket "
            "index[%d]", bucket_index));
    }
    return status;
}

static void TerConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc)
{
    desc->network.terrestrial.bandwidth =
                delivery_info->delivery.ter.bandwidth;
    desc->network.terrestrial.hierarchy_info =
                (delivery_info->delivery.ter.hie_cons_trans >>
                                DELIVERY_TER_HEIRARCHY_SHIFT) &
                                DELIVERY_TER_HEIRARCHY_MASK;
    desc->network.terrestrial.constellation =
                (delivery_info->delivery.ter.hie_cons_trans >>
                                DELIVERY_TER_CONSTEL_SHIFT) &
                                DELIVERY_TER_CONSTEL_MASK;
    desc->network.terrestrial.transmission_mode =
                (delivery_info->delivery.ter.hie_cons_trans >>
                                DELIVERY_TER_TRANS_MODE_SHIFT) &
                                DELIVERY_TER_TRANS_MODE_MASK;
    desc->network.terrestrial.other_frequency_flag =
                (delivery_info->delivery.ter.hie_cons_trans &
                                DELIVERY_TER_OTHER_FREQ_FLAG_MASK);

    desc->network.terrestrial.code_rate_lo =
                (delivery_info->delivery.ter.code_rate_guard >>
                                DELIVERY_TER_CODE_RATE_LOW_SHIFT) &
                                DELIVERY_TER_CODE_RATE_LOW_MASK;
    desc->network.terrestrial.code_rate_hi =
                (delivery_info->delivery.ter.code_rate_guard >>
                                DELIVERY_TER_CODE_RATE_HIGH_SHIFT) &
                                DELIVERY_TER_CODE_RATE_HIGH_MASK;
    desc->network.terrestrial.guard_interval =
                (delivery_info->delivery.ter.code_rate_guard >>
                                DELIVERY_TER_GUARD_INTERVAL_SHIFT) &
                                DELIVERY_TER_GUARD_INTERVAL_MASK;

    desc->network.terrestrial.frequency =
                delivery_info->delivery.ter.frequency;
}

static void Ter2ConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc)
{
    desc->network.t2_terrestrial.frequency =
        delivery_info->delivery.ter2.frequency;

    desc->network.t2_terrestrial.bandwidth =
        (delivery_info->delivery.ter2.bandwidth_other_freq_flag >>
        DELIVERY_TER2_BANDWIDTH_SHIFT) &
        DELIVERY_TER2_BANDWIDTH_MASK;

    desc->network.t2_terrestrial.plp_id =
        delivery_info->delivery.ter2.plp_id;

    desc->network.t2_terrestrial.siso_miso =
        (delivery_info->delivery.ter2.guard_trans_iomode &
        DELIVERY_TER2_IO_MODE_MASK);

    desc->network.t2_terrestrial.guard_interval =
        (delivery_info->delivery.ter2.guard_trans_iomode >>
        DELIVERY_TER2_GUARD_INTERVAL_SHIFT) &
        DELIVERY_TER2_GUARD_INTERVAL_MASK;

    desc->network.t2_terrestrial.transmission_mode =
        (delivery_info->delivery.ter2.guard_trans_iomode >>
        DELIVERY_TER2_TRANS_MODE_SHIFT) &
        DELIVERY_TER2_TRANS_MODE_MASK;

    desc->network.t2_terrestrial.other_frequency_flag =
        (delivery_info->delivery.ter2.bandwidth_other_freq_flag &
        DELIVERY_TER2_OTHER_FREQ_FLAG_MASK);
}

static void IsdbtConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc)
{
    desc->network.isdb_tb_delivery.frequency =
        delivery_info->delivery.isdbt.frequency;

    desc->network.isdb_tb_delivery.guard_interval =
        (delivery_info->delivery.isdbt.guard_trans_mode >>
        DELIVERY_ISDBT_GUARD_INTERVAL_SHIFT) &&
        DELIVERY_ISDBT_TRANS_MODE_MASK;

    desc->network.isdb_tb_delivery.transmission_mode =
        (delivery_info->delivery.isdbt.guard_trans_mode &
        DELIVERY_ISDBT_TRANS_MODE_MASK);
}

static USHORT TerIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_TERRESTRIAL_DELIVERY   *ter            =   NULL;
    USHORT                      usage_count     =   ONS_INVALID_SLOT_ID;

    ter = bucket->list.ter;
    ter[bucket_index].usage_count++;
    ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&ter[bucket_index],
                            sizeof(ONS_TERRESTRIAL_DELIVERY));
    usage_count = ter[bucket_index].usage_count;
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    return usage_count;
}

static USHORT Ter2IncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_TERRESTRIAL2_DELIVERY *ter2 = NULL;
    USHORT usage_count = ONS_INVALID_SLOT_ID;

    ter2 = bucket->list.ter2;
    ter2[bucket_index].usage_count++;
    ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
        STORAGE_API_CheckSum((void*)&ter2[bucket_index],
            sizeof(ONS_TERRESTRIAL2_DELIVERY));
    usage_count = ter2[bucket_index].usage_count;
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    return usage_count;
}

static USHORT IsdbtIncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_ISDBT_DELIVERY   *isdbt         = NULL;
    USHORT                 usage_count   = ONS_INVALID_SLOT_ID;

    isdbt = bucket->list.isdbt;
    isdbt[bucket_index].usage_count++;
    isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
        STORAGE_API_CheckSum((void*)&isdbt[bucket_index], sizeof(ONS_ISDBT_DELIVERY));
    usage_count = isdbt[bucket_index].usage_count;
    bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;

    return usage_count;
}

static USHORT TerDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_TERRESTRIAL_DELIVERY*  ter             =   NULL;
    USHORT                      usage_count     =   ONS_INVALID_SLOT_ID;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    STORED_SERVICE *ons = ONSDB_GetStoredServiceContainer();
#endif

    DBS_DECLARE_FUNCTION("TerDecrementUsageCount");

    ter = (ONS_TERRESTRIAL_DELIVERY*)bucket->list.ter;

    if (ter[bucket_index].usage_count > 0)
    {
        ter[bucket_index].usage_count--;
        usage_count = ter[bucket_index].usage_count;
        if (ter[bucket_index].usage_count == 0)
        {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            if ((ter[bucket_index].flag &
                    DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST) != 0)
            {
                /* Remove Addition delivery also if it is first entry */
                TerRemoveMfnDelivery(ons, bucket, bucket_index);
            }
            else
#endif
            {
                TerRemoveEntry(bucket, bucket_index);
            }
        }
        else
        {
            ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&ter[bucket_index],
                    sizeof(ONS_TERRESTRIAL_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
        }
    }
    else
    {
        DBS_LOG_ERROR(("TerDecrementUsageCount: Invalid Usage Count[%d] "
            "bucket index[%d]", ter[bucket_index].usage_count, bucket_index));
    }
    return usage_count;
}

static USHORT Ter2DecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_TERRESTRIAL2_DELIVERY* ter2 = NULL;
    USHORT usage_count = ONS_INVALID_SLOT_ID;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    STORED_SERVICE *ons = ONSDB_GetStoredServiceContainer();
#endif

    DBS_DECLARE_FUNCTION("Ter2DecrementUsageCount");

    ter2 = (ONS_TERRESTRIAL2_DELIVERY*)bucket->list.ter2;
    if (ter2[bucket_index].usage_count > 0)
    {
        ter2[bucket_index].usage_count--;
        usage_count = ter2[bucket_index].usage_count;
        if (ter2[bucket_index].usage_count == 0)
        {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            if ((ter2[bucket_index].flag &
                    DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST) != 0)
            {
                /* Remove Addition delivery also if it is first entry */
                TerRemoveMfnDelivery(ons, bucket, bucket_index);
            }
            else
#endif
            {
                TerRemoveEntry(bucket, bucket_index);
            }
        }
        else
        {
            ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&ter2[bucket_index],
                    sizeof(ONS_TERRESTRIAL2_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
        }
    }
    else
    {
        DBS_LOG_ERROR(("Ter2DecrementUsageCount: Invalid Usage Count[%d] "
            "bucket index[%d]", ter2[bucket_index].usage_count, bucket_index));
    }
    return usage_count;
}

static USHORT IsdbtDecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index)
{
    ONS_ISDBT_DELIVERY*  isdbt        = NULL;
    USHORT                usage_count  = ONS_INVALID_SLOT_ID;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    STORED_SERVICE *ons = ONSDB_GetStoredServiceContainer();
#endif

    DBS_DECLARE_FUNCTION("IsdbtDecrementUsageCount");

    isdbt = (ONS_ISDBT_DELIVERY*)bucket->list.isdbt;
    if (isdbt[bucket_index].usage_count > 0)
    {
        isdbt[bucket_index].usage_count--;
        usage_count = isdbt[bucket_index].usage_count;
        if (isdbt[bucket_index].usage_count == 0)
        {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            if ((isdbt[bucket_index].flag &
                DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST) != 0)
            {
                /* Remove Addition delivery also if it is first entry */
                TerRemoveMfnDelivery(ons, bucket, bucket_index);
            }
            else
#endif
            {
                TerRemoveEntry(bucket, bucket_index);
            }
        }
        else
        {
            isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&isdbt[bucket_index],
                    sizeof(ONS_ISDBT_DELIVERY));
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
        }

    }
    else
    {
        DBS_LOG_ERROR(("IsdbtDecrementUsageCount: Invalid Usage Count[%d] "
            "bucket index[%d]", isdbt[bucket_index].usage_count, bucket_index));
    }
    return usage_count;
}

static void TerRemoveEntry(ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index)
{
    ONS_TERRESTRIAL_DELIVERY *ter = bucket->list.ter;
    ONS_TERRESTRIAL2_DELIVERY *ter2 = bucket->list.ter2;
    ONS_ISDBT_DELIVERY        *isdbt = bucket->list.isdbt;
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    ONS_ATSCT_DELIVERY        *atsct = bucket->list.atsct;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

    DBS_DECLARE_FUNCTION("TerRemoveEntry");

    DBS_LOG_INFO3(("TerRemoveEntry : delivery type[%d]", bucket->delivery_type));
    switch(bucket->delivery_type)
    {
        case DELIVERY_TYPE_TERRESTRIAL:
        {
            memset(&ter[bucket_index], 0, sizeof(ONS_TERRESTRIAL_DELIVERY));
            ter[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&ter[bucket_index],
                    sizeof(ONS_TERRESTRIAL_DELIVERY));
            bucket->delivery_count--;
            bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
                ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }
        case DELIVERY_TYPE_TERRESTRIAL2:
        {
            memset(&ter2[bucket_index], 0, sizeof(ONS_TERRESTRIAL2_DELIVERY));
            ter2[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&ter2[bucket_index],
                    sizeof(ONS_TERRESTRIAL2_DELIVERY));
            bucket->delivery_count--;
            bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
                ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
            memset(&isdbt[bucket_index], 0, sizeof(ONS_ISDBT_DELIVERY));
            isdbt[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&isdbt[bucket_index],
                    sizeof(ONS_ISDBT_DELIVERY));
            bucket->delivery_count--;
            bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
                ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
        {
            memset(&atsct[bucket_index], 0, sizeof(ONS_ATSCT_DELIVERY));
            atsct[bucket_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                STORAGE_API_CheckSum((void*)&atsct[bucket_index],
                    sizeof(ONS_ATSCT_DELIVERY));
            bucket->delivery_count--;
            bucket->checksum = STORAGE_API_CheckSum((void*)bucket,
                ONS_DELIVERY_BUCKET_SIZE_IN_FILE);
            bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
            break;
        }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("TerRemoveEntry: Invalid delivery type[%d]",
                bucket->delivery_type));
            break;
    }
}

static STATUS TerRemoveMfnDelivery(STORED_SERVICE *ons,
    ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index)
{
    STATUS status = OK;
    USHORT next_index = ONS_INVALID_SLOT_ID;
    USHORT delete_index = ONS_INVALID_SLOT_ID;

    DBS_DECLARE_FUNCTION("TerRemoveMfnDelivery");
    DBS_LOG_FN_ENTRY();

    GetFreqMfnNextIndexFromBucket(bucket, bucket_index, &next_index, NULL);
    TerRemoveEntry(bucket, bucket_index);

    /* Remove Additional deliveires if the head delivery
       node is removed */
    while (next_index != ONS_INVALID_SLOT_ID)
    {
        delete_index = next_index;
        /* Get the bucket corresponds to next_index*/
        bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, delete_index,
            bucket->delivery_type, &bucket_index);

        /* Remove the delivery info */
        if (bucket != NULL)
        {
            /*Get the next_index from the bucket*/
            GetFreqMfnNextIndexFromBucket(bucket, bucket_index, &next_index, NULL);
            TerRemoveEntry(bucket, bucket_index);
        }
    }
    DBS_LOG_INFO3(("TerRemoveMfnDelivery: returns[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static BOOLEAN IsTerrestrial(DELIVERY_TYPE delivery_type)
{
    BOOLEAN is_terrestrial = FALSE;

    if( (delivery_type == DELIVERY_TYPE_TERRESTRIAL) ||
        (delivery_type == DELIVERY_TYPE_TERRESTRIAL2) ||
        (delivery_type == DELIVERY_TYPE_ISDB_TERRESTRIAL) )
    {
        is_terrestrial = TRUE;
    }
    return is_terrestrial;
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

SYSTEM_STATUS FillDbsServiceInfoParams(ONS_SERVICE_INFO  *ons_serv_info,
                                              DBS_SERVICE_INFO  *dbs_service_info,
                                              USHORT            *pcn_offsets,
                                              UBYTE             descriptor_index,
                                              DELIVERY_TYPE     delivery_type)
{
    SYSTEM_STATUS   return_status       = DP_API_STATUS_OK;
    ULONG           serv_delivery_type  = 0;

    DBS_DECLARE_FUNCTION("FillDbsServiceInfoParams");

    memset(dbs_service_info, 0, sizeof(DBS_SERVICE_INFO));

    dbs_service_info->serv_type = ons_serv_info->epg_svc_info.serv_type;
    dbs_service_info->serv_ref =ons_serv_info->epg_svc_info.serv_locator.loc.srv_ref;
    dbs_service_info->descriptor_index = descriptor_index;

    /* Get service delivery type from delivery type */
    ONSUTIL_ConvertDeliveryTypeToServiceDeliveryType(
                                            delivery_type,
                                            &serv_delivery_type);
    dbs_service_info->delivery_type = (UBYTE)serv_delivery_type;

    dbs_service_info->system_flags = BIT_SERVICE_PRIMARY | BIT_SERVICE_NEW |
            BIT_IN_3RD_PARTY_SERVICE | BIT_IN_3RD_PARTY_PERSIST_SERVICE;

    DBS_LOG_INFO3(("FillDbsServiceInfoParams : dbs_service_info->system_flags [0x%X] dbs_service_info->delivery_type[%u] ",
        dbs_service_info->system_flags, dbs_service_info->delivery_type));

    UpdatePCN(dbs_service_info, pcn_offsets, &dbs_service_info->pseudo_ch);

    /* Update the display order based on LCN */
    dbs_service_info->display_order = dbs_service_info->pseudo_ch +
                                                ONS_DISPLAY_ORDER_START;

    if (ons_serv_info->epg_svc_info.serv_info.eitsc_flag)
    {
        dbs_service_info->system_flags |= BIT_EIT_SCH_AVAIL;
    }
    if (ons_serv_info->epg_svc_info.serv_info.eitpf_flag)
    {
        dbs_service_info->system_flags |= BIT_EIT_PF_AVAIL;
    }
    if (ons_serv_info->epg_svc_info.serv_info.free_ca_mode)
    {
        dbs_service_info->system_flags |= BIT_FREE_CA_MODE;
    }
    if (ons_serv_info->epg_svc_info.serv_info.running_status)
    {
        dbs_service_info->system_flags |=
            (ons_serv_info->epg_svc_info.serv_info.running_status << 3);
    }

    dbs_service_info->system_flags |=
        ((ons_serv_info->xtv_record_replay_info & DP_BIT_MASK_RECORDABLE) << RECORD_REPLAY_INFO_VALUE_SHIFT);

    if (ons_serv_info->xtv_record_replay_info & DP_BIT_MASK_CATCHUP)
    {
        dbs_service_info->system_flags |= BIT_IS_CATCHUP;
    }

    if (ons_serv_info->xtv_record_replay_info & DP_BIT_MASK_RESTARTABLE)
    {
        dbs_service_info->system_flags |= BIT_IS_RESTART;
    }

    APIStrnCpy(dbs_service_info->service_name, ons_serv_info->short_name,
        MAX_SERVICE_NAME);

    dbs_service_info->delivery_id = ons_serv_info->desc_info.satellite_id;

    return (return_status);
}

SYSTEM_STATUS InsertRecord(ONS_SERVICE_INFO *ons_serv_info,
        DBS_SERVICE_INFO    *dbs_service_info)
{
    SYSTEM_STATUS       return_status       = DP_API_STATUS_NOT_OK;
    USHORT              genre_index         = 0;

    DBS_DECLARE_FUNCTION("InsertRecord");
    DBS_LOG_FN_ENTRY();

    return_status = DBS_DB_BATInsert(dbs_service_info);
    DBS_LOG_INFO3(("InsertRecord: DBS_DB_BATInsert: status[0x%8X]", return_status));

    if (DP_API_STATUS_OK == return_status)
    {
        DBS_LOG_INFO3(("InsertRecord: num_genre[%d]",
            ons_serv_info->epg_svc_info.service_genre.genre_list_size));
        for (genre_index = 0;
             genre_index < ons_serv_info->epg_svc_info.service_genre.genre_list_size;
             genre_index ++)
        {
            return_status = DBS_DB_Insert_Genre(dbs_service_info->pseudo_ch,
                ons_serv_info->epg_svc_info.service_genre.genre_list[genre_index]);
            DBS_LOG_INFO3(("InsertRecord: DBS_DB_Insert_Genre: status[%d] byte[%d] "
                "value[%d]", return_status, genre_index,
                ons_serv_info->epg_svc_info.service_genre.genre_list[genre_index]));
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status == DP_API_STATUS_OK) ? OK : ERROR;
}

static STATUS UpdateFavServiceRecord (SERVICE_CHANNEL_NUM pseudo_ch,
        USHORT buffer_index,  NVRAM_FAVORITE_CHANNEL  *favourite_service_list, BOOLEAN *is_fav_list_acquired)
{
    USHORT       fav_index = 0;

    for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
    {
        if (IS_ONS_PSEUDO_CHAN_NUM(
                        BASE_ONS_FAV_INDEX,
                        favourite_service_list[fav_index].pseudo_ch) == buffer_index)
        {
            favourite_service_list[fav_index].pseudo_ch = pseudo_ch;
            *is_fav_list_acquired = TRUE;
            /* dont 'break' the loop. required for multiuser fav selection*/
        }
    }
    return (OK);
}

static STATUS UpdateBlkServiceRecord (SERVICE_CHANNEL_NUM pseudo_ch,
        USHORT buffer_index,  NVRAM_BLOCKED_CHANNEL  *blocked_service_list, BOOLEAN *is_blk_list_acquired)
{
    UBYTE       blk_index = 0;

    for (blk_index = 0; blk_index < EPGE_NV_MAX_BLOCKED_SERVICES; blk_index++)
    {
        if (IS_ONS_PSEUDO_CHAN_NUM(
                        ONS_BLOCKED_BASE_OFFSET,
                        blocked_service_list[blk_index].pseudo_channel) == buffer_index)
        {
            blocked_service_list[blk_index].pseudo_channel= pseudo_ch;
            *is_blk_list_acquired = TRUE;
            break;
        }
    } /* end for*/
    return (OK);
}

BOOLEAN ONSUTIL_IsValidServiceRef(SERVICE_REF* serv_ref)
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

STATUS ONSUTIL_CompareSATDeliveryDescriptor(DELIVERY_DESC *desc_1,
        DELIVERY_DESC *desc_2, BOOLEAN *is_true)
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

DELIVERY_TYPE ONSUTIL_GetStoredDeliveryTypeFromServiceDeliveryType(
                                            SERVICE_DELIVERY_TYPE delivery_type)
{
    DELIVERY_TYPE type = DELIVERY_TYPE_MAX;

    DBS_DECLARE_FUNCTION("ONSUTIL_GetStoredDeliveryTypeFromServiceDeliveryType");
    DBS_LOG_FN_ENTRY();

    switch (delivery_type)
    {
        case SERVICE_DELIVERY_TYPE_SAT:
            type = DELIVERY_TYPE_SATELLITE;
            break;

        case SERVICE_DELIVERY_TYPE_CABLE:
            type = DELIVERY_TYPE_CABLE;
            break;

        case SERVICE_DELIVERY_TYPE_TERRESTRIAL:
            type = DELIVERY_TYPE_TERRESTRIAL;
            break;

        case SERVICE_DELIVERY_TYPE_TERRESTRIAL2:
            type = DELIVERY_TYPE_TERRESTRIAL2;
            break;

         case SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL:
             type = DELIVERY_TYPE_ISDB_TERRESTRIAL;
             break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
         case SERVICE_DELIVERY_TYPE_ATSC_TERRESTRIAL:
             type = DELIVERY_TYPE_ATSC_TERRESTRIAL;
             break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

         default:
            DBS_LOG_ERROR(("ONSUTIL_GetStoredDeliveryTypeFromServiceDeliveryType: "
                "Invalid Delivery tag[%d]", delivery_type));
            ONSDB_ASSERT;
            break;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return type;
}

