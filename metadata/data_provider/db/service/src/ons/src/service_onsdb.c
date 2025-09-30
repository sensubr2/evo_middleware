/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/

/*! \file onsdb.c
 *  \brief
 *  Interface to deal with Other Network Service Service cache maintanence
 *  and persistent storage
 *
 *  \author
 *  \see
 */

/* IMPORTANT NOTE:
   --------------
    While running this software for firs time there is a potential data loss
    scenario, which is
    (1) we are reading all the old conents
    (2) mapped in to cache
    (3) delete the old files
    (4) create the new file
    (5) write the cache data
    After (3)and before (4), if the power goes off, the old data cannot be
    retrived as the files will be deleted.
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
#include "apiinit.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apigui.h"
#include "api_cmm.h"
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

#include "system_common.h"
#include "dp_api.h"
#include "dp_common.h"

#include "service_log.h"
#include "service_internal.h"
#include "service_db.h"

#include "service_onsdb.h"
#include "service_onsutil.h"
#include "service_onsmapper.h"

#include "blocked.h"
#include "appbase.h"
#include "transportstream.h"
#include "onsim.h"
#include "favourites.h"
#include "dvbsim.h"
#include "storage.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "blocked_query.h"
#include "favorite_query.h"
#include "dbutil.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/* NIT O Registration related */
#define EMPTY_NIT_O_LEN                 (16)
#define MAX_NIT_O_LEN                   (4096)
#define MAX_TS_PER_NIT_SECTION          (80)
#define NIT_O_SECTION_HEADER_SIZE       (0x09)
#define NIT_O_SECTION_CRC_SIZE          (0x04)
#define NIT_O_SECTION_LEN_BYTE_INDEX    (1)
#define NIT_O_SECTION_LEN_BIT_INDEX     (3)
#define NIT_O_TS_LOOP_LEN_BYTE_INDEX    (10)
#define NIT_O_TS_LOOP_LEN_BIT_INDEX     (3)
#define TRANSPORT_STREM_HEADER_SIZE     (0x06)
#define DELIVERY_DESCRIPTOR_SIZE        (0x0B)
#define DESCRIPTOR_HEADER_SIZE          (0x02)
#define DMV_SAT_DELIVERY_SYSTEM         (0xE3)
#define DMV_S2_SAT_DELIVERY_SYSTEM      (0xED)
#define DMV_DELIVERY_DESCRIPTOR_SIZE    (0x0D)
#define FREQUENCY_LIST_DESCRIPTOR_TAG   (0x62)
#define CODING_TYPE_TERRESTRIAL         (0x03)
#define NDS_SYSTEM_PRIVATE_DESRIPTOR            (0x5F)
#define NDS_SYSTEM_PRIVATE_DESRIPTOR_LENGTH     (0x04)
#define T2_DELIVERY_DESCRIPTOR_SIZE  (0x06)
#define FREQ_SIZE_IN_BYTES           (4)
#define ISDB_FREQ_SIZE_IN_BYTES      (2)
#define T2_FREQ_LOOP_LENGTH_IN_BYTES    (7)
#define ISDBT_DELIVERY_DESCRIPTOR_SIZE  (2)

#define RESET_OTHER_NETWORK_SERVICE_BIT     (0x7FFF)

#define ONS_PSEUDO_CHANNEL(slot) (ons->service_info_map_table[slot].pseudo_ch & RESET_OTHER_NETWORK_SERVICE_BIT)

/*Converting Applification Frequency to ISTBT Frequency*/
#define ISDBT_FREQ(app_freq) (USHORT)( (app_freq * ONS_ISDBT_CONVERSION_FACTOR_MUL)/ONS_ISDBT_CONVERSION_FACTOR_DIV)

#define ONS_STATUS_ADDITIONAL_FREQ_PRESENT          (1001)
#define ONS_SERV_EIT_ENABLED                    (0x01)
#define ONS_SERV_NEW_ENTRY                      (0x02)
#define ONS_SERV_OLD_ENTRY                      (0x04)

#ifndef BITS_PER_BYTE
#define BITS_PER_BYTE (8)
#endif
#define SIZEOF_COL (sizeof(ULONG)*BITS_PER_BYTE)

/*******************************************************************************
 *                            Typedef enumerations                            *
 ******************************************************************************/

typedef struct _PCN_BIT_MAP
{
    ULONG  *p_bit_map;
    USHORT bit_map_size;
} PCN_BIT_MAP;

typedef struct _PCN_BIT_MAP_LIST
{
    USHORT   listsize;
    PCN_BIT_MAP *list;
} PCN_BIT_MAP_LIST;


/*****************************************************************************
 *                      Global & Static Variables                            *
 *****************************************************************************/

static BOOLEAN f_is_ONS_PCN_ordering_required;

static USHORT f_num_of_bat_svc_stored;

static PCN_BIT_MAP_LIST f_pcn_bit_map = {0, NULL};

static STORED_SERVICE* f_stored_service_container = NULL;
/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/
static STATUS ReadCache(STORED_SERVICE* ons);

static STATUS NVRAMReadServiceData(STORED_SERVICE* ons,
    NVRAM_OTHER_NETWORK_SERVICE_INFO *nv_buffer);

static STATUS NVRAMReadCache(STORED_SERVICE* ons);

static STATUS WriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
    USHORT* modified_slots);

static void InitialiseHeaderInfo(STORED_SERVICE* ons);

static STATUS ResetCacheInfo(STORED_SERVICE* ons, ONS_ERROR reset_reason_code);

static void FreeDeliveryCache(STORED_SERVICE* ons);
#if 0
static STATUS AddOtherNetworkService(STORED_SERVICE* ons,
    STORED_SERVICE_COMPONENTS *svc_comp, USHORT *new_svc_index);
#ifdef FEATURE_SATELLITE_SUPPORT
static BOOLEAN ProcessSateliteId(STORED_SERVICE *ons, USHORT slot,
    EPG_SERVICE_LIST_FILTER *srv_filter);
#endif /* FEATURE_SATELLITE_SUPPORT */
/* Process the delivery type based on the delivery_type_mask filter */
static BOOLEAN ProcessDeliveryType(STORED_SERVICE *ons, USHORT slot_num,
    ULONG svc_filter_mask);
static BOOLEAN ProcessServiceGenre(STORED_SERVICE *ons, USHORT slot,
    DVB_SERVICE_GENRE_INFO *service_genre_info);



#endif

static STATUS ConvertNVRAMFormatToStoredFormat(STORED_SERVICE* ons,
    NVRAM_OTHER_NETWORK_SERVICE_INFO* nv_svc_info, UBYTE delivery_tag,
    STORED_SERVICE_COMPONENTS* svc_comp);

static STATUS SetStoredServiceAtSlot(STORED_SERVICE* ons,
    STORED_SERVICE_COMPONENTS *svc_comp, USHORT slot, USHORT *pcn_offset_array);

static STATUS CopyStoredOtherNetworkService(STORED_SERVICE* ons,
    STORED_SERVICE_COMPONENTS *svc_comp, USHORT slot, USHORT *pcn_offset_array);

static STATUS RemoveServiceList(STORED_SERVICE* ons, ULONG mask);

static STATUS RemoveMarkedServices(STORED_SERVICE* ons);

static STATUS RemoveAllServices(STORED_SERVICE* ons);

#if 0
static void CreateFilteredList(STORED_SERVICE *ons, SDBM_FILTERED_LIST *filtered_list,
    EPG_SERVICE_LIST_FILTER *srv_filter);


static BOOLEAN ProcessServiceType(ULONG filter_serv_type_mask,
    STORED_SERVICE_INFO* stored_service);
#endif

static STATUS RegisterOtherNetworkNITInfo(STORED_SERVICE* ons,
    DELIVERY_INFO_PARAM *del_info_param);

static void InitEmptyNitBuffer(UBYTE* nit_data);

static STATUS AddNitHeaderToBuffer(UBYTE *buffer, USHORT *byte_index,
    UBYTE *bit_index);

static void AddBitsToBuffer (UBYTE *buffer, USHORT *byte_index, UBYTE *bit_index,
    UBYTE no_bits, ULONG value);

static void AddAdditionalDescriptor(STORED_SERVICE *ons, UBYTE *nit_data,
    USHORT *byte_index, UBYTE *bit_index,
    DELIVERY_DESC* delivery_desc, USHORT card_region_id,
    ULONG *ts_desc_len);

static void CreateNITOtherBuffer(STORED_SERVICE* ons, DELIVERY_INFO *delivery_info,
    UBYTE* nit_data, USHORT num_of_ts, UBYTE nit_o_version, UBYTE nit_o_cur_section,
    UBYTE max_section_index);

static void AddPrivateSpecifierDescriptor(UBYTE *nit_data,
    USHORT *byte_index, UBYTE *bit_index,
    DELIVERY_DESC* delivery_desc, ULONG *ts_desc_len);

static BOOLEAN IsAdditionalDescriptorNeeded(STORED_SERVICE *ons,
    DELIVERY_DESC* delivery_desc, USHORT *card_region_id,
    BOOLEAN *is_pri_specifier);

static void AddDeliveryDescriptor(STORED_SERVICE *ons, UBYTE *nit_data,
    USHORT *byte_index, UBYTE *bit_index, DELIVERY_DESC* delivery_desc,
    ULONG *ts_desc_len);

#if 0
static STATUS EnableAllEITSchedule(STORED_SERVICE *ons);

static STATUS DisableAllEITSchedule(STORED_SERVICE *ons);
static STATUS ScheduleInfoEnable(SERVICE_REF *service, BOOLEAN enable);
static BOOLEAN IsReOrdingRequiredWithoutConsideringBATOrder(STORED_SERVICE* ons);
static BOOLEAN IsReOrdingRequiredConsideringBATOrder(STORED_SERVICE* ons);
static BOOLEAN IsReOrdingRequired(STORED_SERVICE* ons);
#endif
static void CalculateNumberOfBATServicesStored(STORED_SERVICE* ons);
/* ----------------------------------PCN related static APIs-------------------*/
static void CheckNecessityOfONSPCNOrdering(void);

static void CreateONSPCNBitMapTable(STORED_SERVICE* ons);

static USHORT GetRowCountOfPCNOrderingTable(void);

static void AllocateONSPCNBitMapTable(STORED_SERVICE* ons);

static void ResetONSPCNBitMap(STORED_SERVICE *ons, USHORT range_idx);

static void UpdatePCNMapTable(STORED_SERVICE* ons);
#if 0

static BOOLEAN IsPCNInClientOrderingRange(SERVICE_CHANNEL_NUM pcn,
    USHORT *map_index);

static BOOLEAN CheckInPCNBitMapTable(STORED_SERVICE* ons,
    SERVICE_CHANNEL_NUM pcn, USHORT range_idx);

static void AddToPCNBitMapTable(STORED_SERVICE* ons,
    SERVICE_CHANNEL_NUM pcn, USHORT range_idx);
static void UpdatePCNMapTableBasedOnOrderingType(STORED_SERVICE* ons);
static void SortONSBasedOnPCN(STORED_SERVICE* ons);
static void MarkAllBouquetPCNToInvalid(STORED_SERVICE* ons);
static BOOLEAN IsPCNBelongsToOtherNetworkServices(SERVICE_CHANNEL_NUM pcn);
static STATUS NewBatReceived(STORED_SERVICE *ons, UBYTE version_number);
static USHORT GetNearestSlotIndexFromChannelNumber(STORED_SERVICE *ons,
    USHORT pseudo_channel_num);

#endif


void SwapWithNextElement(STORED_SERVICE* ons, USHORT slot1, USHORT slot2);

static void ResetPCNMapTable(STORED_SERVICE* ons);

/* -----------PCN related APIs End------------------------------------------*/

static STATUS CommitDB(STORED_SERVICE *ons);
static OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE GetOnsWriteMode(
    STORED_SERVICE *ons);

static USHORT GetUpdatedSlotsCount(STORED_SERVICE *ons);

static void GetUpdatedSlots(STORED_SERVICE *ons, USHORT* updated_slots);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
#if 0
static STATUS CopyHideNotFoundServicesHandlings(STORED_SERVICE *ons);
static STATUS UpdateExistingServices(STORED_SERVICE* ons,
    USHORT  slot, ONS_SERVICE_INFO *ons_info);
#endif
#endif
#if 0
static STATUS GetFirstBroadcasterNetworkService(STORED_SERVICE* ons,
    LOCATOR * serv_loc, SERVICE_TYPE svc_type);


static void PopulateHomeTSRef(NVRAM_HOME_TS_REF *home_ts_ref,
    USHORT *max_size);

static BOOLEAN CheckServiceRefMatchingWithHomeTSRef(
    NVRAM_HOME_TS_REF *home_ts_ref, USHORT max_size,
    SERVICE_REF *svc_ref);

static void MoveServiceToTop(STORED_SERVICE* ons, USHORT slot,
    USHORT *last_bat_service_index);
static STATUS DeLinkServiceFromList(STORED_SERVICE* ons,
    USHORT delink_slot);

static STATUS LinkSeviceAtBeginning(STORED_SERVICE* ons, USHORT slot,
    USHORT *last_bat_service_index);

static STATUS FindNearestChannelNumber (STORED_SERVICE* ons,
    SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *ons_chan_num,
    BOOLEAN *ch_found);

static  USHORT GetSlotIndexFromChannelNumber( STORED_SERVICE* ons,
    USHORT pseudo_channel_num, BOOLEAN find_nearest_serv);

static BOOLEAN IsServiceAvailable(STORED_SERVICE* ons, USHORT slot);

static USHORT GetPseudoChannelNumberAtSlotIndex(STORED_SERVICE* ons,
    USHORT slot);

static STATUS GetEPGServiceAtSlot(STORED_SERVICE* ons, USHORT slot,
    ONS_SERVICE_INFO* ons_svc_info);

static STATUS GetONSInfoFromLocator(STORED_SERVICE* ons, LOCATOR *loc,
    ONS_SERVICE_INFO *service_info);

static STATUS GetStoredServiceComponentFromLocator(STORED_SERVICE* ons,
    LOCATOR *loc, STORED_SERVICE_COMPONENTS *svc_comp);

static STATUS GetEPGServiceInfoByIndex(STORED_SERVICE* ons,
    EPG_SERVICE_INFO *serv_info, USHORT serv_index);


static STATUS MoveService(STORED_SERVICE *ons, USHORT cur_index, USHORT to_index,
    SDBM_CLIENT_HANDLE client_handle, BOOLEAN is_moving_to_last_index);


static BOOLEAN IsOtherNetworkServiceStored(STORED_SERVICE *ons,
    LOCATOR* locator, USHORT max_services, USHORT *slot);


static STATUS SwapServicesAt(STORED_SERVICE *ons,
    USHORT svc1_slot, USHORT svc2_slot);
static STATUS UpdateServiceUserInfo(STORED_SERVICE *ons, USHORT user_mask,
    USHORT ons_slot_index);
static BOOLEAN CheckIfServiceLocatorIsInTable(STORED_SERVICE *ons,
    LOCATOR *locator, USHORT *serv_index);

#endif
static void InitialiseBlockedInfoInOnsChannelInfo(STORED_SERVICE *ons,
    BOOLEAN flush);

static void InitialiseFavouriteInfoInOnsChannelInfo(STORED_SERVICE *ons,
    BOOLEAN flush);

static void ResetUserInfo(STORED_SERVICE *ons, ULONG reset_bit_mask);

static STATUS GetDeliveryList(STORED_SERVICE *ons, USHORT *max_num_ts,
    DELIVERY_DESC *delivery_desc, UBYTE delivery_tag);

static STATUS RemoveDeliveryList(STORED_SERVICE *ons,
    DELIVERY_TYPE delivery_type, ULONG mask);

static STATUS UpdateONSChannelNumberWithBouquetChannel(STORED_SERVICE *ons,
    LOCATOR *loc, SERVICE_CHANNEL_NUM pseudo_channel_number);
#if 0
static STATUS ReOrderONServicesAccordingToBAT(SDBM_CLIENT_HANDLE handle,
    STORED_SERVICE *ons);
static UBYTE GetNITActualVersionFromDB(STORED_SERVICE *ons);
static STATUS UpdateDelivery(STORED_SERVICE *ons, USHORT slot,
    DELIVERY_DESC *desc);
static STATUS RemoveServiceAtSlot(STORED_SERVICE* ons, USHORT slot);
static USHORT GetONSListIndexOfSlot(STORED_SERVICE *ons,
    USHORT slot_num);
static STATUS AppendNewServiceInDb(STORED_SERVICE *ons,
    ONS_SERVICE_INFO *epg_svc_info, USHORT *new_svc_index);
static STATUS UpdateServiceInDb(STORED_SERVICE *ons,
    ONS_SERVICE_INFO *epg_svc_info, USHORT slot);
static STATUS UpdateServicePropertiesAtSlot(STORED_SERVICE *ons,
    ONS_SERVICE_INFO *epg_svc_info, USHORT slot);
static STATUS Rollback(STORED_SERVICE *ons);
static STATUS GetServiceNameBySlot(STORED_SERVICE *ons, USHORT slot,
    UBYTE *serv_name, USHORT *size);
static STATUS GetDVBServiceExtendedInfoByLocator (STORED_SERVICE *ons,
    EXTENDED_DVB_SERVICE_INFO *ext_service_info, LOCATOR *serv_loc);
#endif
static BOOLEAN IsTransportStreamStored(STORED_SERVICE *ons,
    DELIVERY_DESC *tuning_data, USHORT *found_ts_id);

static STATUS DeliveryIteratorNext(STORED_SERVICE* ons,
    USHORT* ts_id, USHORT* network_id, DELIVERY_DESC* desc);

static STATUS DeliveryIteratorInit(STORED_SERVICE* ons,
    DELIVERY_TYPE delivery_type);
static STATUS RemoveDelivery(STORED_SERVICE* ons, USHORT slot,
    DELIVERY_TYPE type);
static void InitialiseCache(STORED_SERVICE* ons);

static USHORT GetOnStoredTotalDeliveryCount(STORED_SERVICE* ons);

static STATUS GetNextDeliveryInformation(STORED_SERVICE* ons,
    DELIVERY_INFO *delivery_info, USHORT ts_index, USHORT* ts_id,
    USHORT* network_id, DELIVERY_DESC* desc);

static STATUS FlushOtherNwNITSections(void);

static USHORT GetMaxStoredONSByDeliveryType(ULONG del_type);

static void ValidateMaxONSStoredCount(void);

static void SetNumStoredServiceCounter(STORED_SERVICE* ons);

static void ResetNumStoredServiceCounter(STORED_SERVICE* ons,
    DELIVERY_TYPE del_type);

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static BOOLEAN DeliveryIteratorIsAlternateFreqPresent(STORED_SERVICE *ons);

static void DeliveryIteratorGetAlternateFreqList(STORED_SERVICE *ons,
    ULONG *freq, USHORT *freq_count);
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

#ifdef FEATURE_BISS
static void RefreshBISSListOnFTAUpdate(_out_ NVRAM_BISS_CONFIG *biss_list,
        _out_ BOOLEAN *is_bisslist_refreshed);
#endif

#ifdef FEATURE_SKIPPED_SERVICE
static void InitialiseSkippedInfoInOnsChannelInfo(STORED_SERVICE *ons,
    BOOLEAN flush);
#endif /* FEATURE_SKIPPED_SERVICE */


/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/

void ONSDB_InitGlobals(void)
{
    /* Static Variables - Declared inside a function for easy maintanence */
    static STORED_SERVICE stored_service;
    static STORED_SERVICE_HEADER stored_service_header;
#if 0
    static STORED_SERVICE_INFO
        service_info[EPGE_MAX_OTHER_NETWORK_SERVICES_STORED];
#endif
    static ONS_CHANNEL_INFO
        service_info_info_table[EPGE_MAX_OTHER_NETWORK_SERVICES_STORED];

    /* Local Variables */
    USHORT list_index = 0;

#ifdef _DEBUG
    ULONG static_variable_size = 0;
#endif /* _DEBUG */

    DBS_DECLARE_FUNCTION("ONSDB_InitGlobals");
    DBS_LOG_FN_ENTRY();

    /* Reset All the structures */
    memset(&stored_service, 0, sizeof(STORED_SERVICE));
    memset(&stored_service_header, 0, sizeof(STORED_SERVICE_HEADER));
#if 0
    memset(&service_info, 0,
        sizeof(STORED_SERVICE_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED);
#endif
    memset(&service_info_info_table, 0,
        sizeof(ONS_CHANNEL_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED);

#ifdef _DEBUG
    /* Piece of Debug which gives the static memory size used for stored service
     * list management */
    {
        static_variable_size += sizeof(STORED_SERVICE);
        static_variable_size += sizeof(STORED_SERVICE_HEADER);
        static_variable_size +=
            sizeof(STORED_SERVICE_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
        static_variable_size +=
            sizeof(ONS_CHANNEL_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
        DBS_LOG_INFO3(("Total Static Variable Size Used for "
            "Stored Service List Management = [%ld] bytes [%ld] KB",
            static_variable_size, static_variable_size/1024));
    }
#endif /* _DEBUG */

    /* Initialize the structures with proper address */
    stored_service.header = &stored_service_header;
#if 0
    stored_service.service_info = service_info;
#endif
    for (list_index = 0; list_index < DELIVERY_TYPE_MAX; list_index++)
    {
        stored_service.delivery_bucket_list[list_index] = NULL;
    }

    stored_service.service_info_map_table = service_info_info_table;

#if 0
    /* Initializing the ONS DB state info */
    stored_service.info.state = SDBM_DB_STATE_NONE;
    stored_service.info.handle = NULL;
#endif
    f_stored_service_container = &stored_service;

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

void ONSDB_RunFlashMapper(void)
{
#ifdef FEATURE_FFS
    STORED_SERVICE *ons = NULL;
    STATUS status = OK;
    FFS_ERROR   ffs_status  =   FFS_ERR_OK;
    ULONG       file_id     =   0;
    ULONG       file_size   =   0;
#endif /* FEATURE_FFS */
    OTHER_NETWORK_SERVICES_STORAGE_TYPE storage_type =
        CLIENT_GetOtherNetworkServicesStorage();

    DBS_DECLARE_FUNCTION("ONSDB_RunFlashMapper");
    DBS_LOG_FN_ENTRY();

    /* Initialize Other Network Storage Resources */
    if (storage_type == OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH)
    {
#ifdef FEATURE_FFS
        ons = ONSDB_GetStoredServiceContainer();

        /* Storage is flash - Check if need to run mapper for flash or NVRAM old
         * data */
        DBS_LOG_INFO3(("Storage is Flash - Num of Service to persist[%d]",
            EPGE_MAX_OTHER_NETWORK_SERVICES_STORED));

        ffs_status = STORAGE_API_GetFile((UBYTE*)ONS_FFS_SERVICE_INFO_FILE_NAME,
            O_RDONLY, 0, FALSE, &file_id);

        if (ffs_status == FFS_ERR_OK)
        {
            /* File Already Present
               TODO: Make sure that there are no old files which are not deleted */
            DBS_LOG_INFO3(("File [%s] Alread present",
                ONS_FFS_SERVICE_INFO_FILE_NAME));

            STORAGE_API_CloseFile(file_id);

            /* If the File is present, read the services only from Flash, do not
               read for NVRAM services. This is required if the project has
               configured for reset services (flash read has to be performed
               before reset as multiple file concept is present). */
            ONSUTIL_FFSReadCache(ons);
            status = OK;
        }
        else if (ffs_status == FFS_ERR_FILE_NOT_FOUND)
        {
            /* File Not Present - New file has to be created */
            InitialiseHeaderInfo(ons);

            DBS_LOG_INFO3(("Client Content Tag[%d] Client FFS File Version[%d]",
                CLIENT_GetONSFlashStorageContentTag(),
                ONS_FFS_SERVICE_FILE_VERSION_INITIAL));

            file_size = ONSUTIL_GetServiceListFileSize(ons);

            /* Run the Mapper and remove file which are old */
            InitialiseCache(ons);
            status = ONSMAPPER_RunMapper(ons);
            if (status == OK)
            {
                DBS_LOG_INFO3(("Mapper Succssful"));
            }
            else
            {
                DBS_LOG_INFO3(("Mapper Failed - Initialize the Cache"));
                InitialiseCache(ons);
                ons->is_cache_reset = TRUE;
                ons->reset_reason = ONS_ERROR_MAPPER_FAILURE;
                status = OK;
            }

            /* Create the new file - Once the mapper is completed */
            ffs_status = STORAGE_API_GetFile((UBYTE*)ONS_FFS_SERVICE_INFO_FILE_NAME,
                O_WRONLY, file_size, TRUE, &file_id);

            if (ffs_status == FFS_ERR_OK)
            {
                /* Close the file here - the file will be opened as a part of write
                 * cache procedure */
                STORAGE_API_CloseFile(file_id);

                if (ons->header->modified_time == 0)
                {
                    /* While running mapper, cable scanned time will be
                       updated, for other projects update the time */
                    ONSUTIL_GetModifiedTime(ons, &ons->header->modified_time);
                }

                ONSUTIL_InitialiseContentTag(ons);

                /* Write the cache atleast once after immediately after creation */
                status = WriteCache(ons, EPGE_MAX_OTHER_NETWORK_SERVICES_STORED,
                            NULL);

                if (status != OK)
                {
                    DBS_LOG_ERROR(("Writing after mapper has failed - status[%d]",
                        status));
                    ONSDB_ASSERT;
                }
            }
            else
            {
                status = ERROR;
                DBS_LOG_ERROR(("File creation failed"));
                ONSDB_ASSERT;
            }
        }
        else
        {
            status = ERROR;
            DBS_LOG_ERROR(("Error in opening file for initialization - "
                "ffs status[%d]", ffs_status));
            ONSDB_ASSERT;
        }
#endif /* FEATURE_FFS */
    }

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

STATUS ONSDB_Init(void)
{
    STATUS status = OK;

    DBS_DECLARE_FUNCTION("ONSDB_Init");
    DBS_LOG_FN_ENTRY();

    if (f_stored_service_container != NULL)
    {
        status = ONSUTIL_InitializeStorage(f_stored_service_container);

        if ((f_stored_service_container != NULL) && (status == OK))
        {
            /* Initialise the cache, read the file and update the cache */
            InitialiseCache(f_stored_service_container);
            status = ReadCache(f_stored_service_container);

            if (status == OK)
            {
                if (CLIENT_GetOtherNetworkServicesStorage() ==
                    OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH)
                {
                    /* Modified time validation is required for only flash storage */
                    status = ONSUTIL_ValidateModifiedTime(
                        f_stored_service_container);
                }
                if (status == OK)
                {
                    /* TODO: Mapper for storage size increased */
                    /* TODO: Mapper for service name length changed */
                    /* TODO: Mapper for changing content tag */
                    /* TODO: Compaction of delivery list & files with service list */
#ifdef FEATURE_FFS
                    ONSMAPPER_RunVersionChangeMapper(f_stored_service_container);
#endif /* FEATURE_FFS */
                    ValidateMaxONSStoredCount();
                    SetNumStoredServiceCounter(f_stored_service_container);
                }
                else
                {
                    /* The modified time present in the service list file
                       and delivery list file didn't match, which represents
                       that the power failuer occured while writing the
                       multiple files - Reset cache info as it is
                       unrecoverable error */
                    DBS_LOG_WARN(("Modified time didn't match - resetting the cache"));
                    status = ResetCacheInfo(f_stored_service_container,
                        ONS_ERROR_POWER_FAILURE);
                }
            }
            else if (status == ONS_ERROR_DATA_CORRUPTED)
            {
                /* Checksum didn't match while reading the file info
                   Reset the cache info as it is corrupted */
                DBS_LOG_ERROR(("Data corrupted - Resetting the cache"));
                status = ResetCacheInfo(f_stored_service_container,
                    ONS_ERROR_DATA_CORRUPTED);
            }
            else
            {
                DBS_LOG_ERROR(("Failure - Reason Unknown - status[%d]", status));
            /*f_stored_service_container = NULL;*/ /* Commented - Globals
              should always be available */
                ONSDB_ASSERT;
            }
        }
        else
        {
            DBS_LOG_WARN(("Failed to initialize - status[%d]", status));
            /*f_stored_service_container = NULL;*/ /* Commented - Globals
            should always be available */
            ONSDB_ASSERT;
        }

#if 1
        /*PCN ordering */
        {
            CheckNecessityOfONSPCNOrdering();
            DBS_LOG_INFO3(("CheckNecessityOfONSPCNOrdering: [%d]",
                f_is_ONS_PCN_ordering_required));

            // Temporarily making it to FALSE;
            f_is_ONS_PCN_ordering_required = FALSE;

            if (TRUE == f_is_ONS_PCN_ordering_required)
            {
                AllocateONSPCNBitMapTable(f_stored_service_container);
                CreateONSPCNBitMapTable(f_stored_service_container);

                if (TRUE == CLIENT_IsBATServicesSubsetOfOtherNetwork())
                {
                    CalculateNumberOfBATServicesStored(f_stored_service_container);
                }
            }

            /* Reset and Update the Pseudo Channel Number Map Table */
            ResetPCNMapTable(f_stored_service_container);
            UpdatePCNMapTable(f_stored_service_container);
        }
#endif
        FAVORITEQUERY_RefreshFavouriteOnFTAUpdate();
        BLOCKEDQUERY_RefreshBlockedOnFtaUpdate();
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

#if 0
STATUS ONSDB_GetONSServiceAtSlot(USHORT slot, ONS_SERVICE_INFO* ons_svc_info)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    ons = ONSDB_GetStoredServiceContainer();

    status = GetEPGServiceAtSlot(ons, slot, ons_svc_info);

    return status;
}

STATUS ONSDB_GetONSInfoFromLocator(SDBM_CLIENT_HANDLE handle, LOCATOR *loc,
    ONS_SERVICE_INFO *ons_svc_info)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetONSInfoFromLocator ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = GetONSInfoFromLocator(ons, loc, ons_svc_info);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetONSInfoFromLocator", "Exit"));

    return status;
}

STATUS ONSDB_GetServiceAvailablityBySlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot, BOOLEAN *is_available)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetServiceAvailablityBySlot ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *is_available = IsServiceAvailable( ons, slot);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetServiceAvailablityBySlot", "Exit"));

    return status;
}

STATUS ONSDB_GetEPGServiceInfoByIndex(SDBM_CLIENT_HANDLE handle,
    EPG_SERVICE_INFO *serv_info, USHORT slot)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetEPGServiceInfoByIndex ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = GetEPGServiceInfoByIndex(ons, serv_info, slot);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetEPGServiceInfoByIndex", "Exit"));

    return status;
}

STATUS ONSDB_GetServiceLocatorByIndex(SDBM_CLIENT_HANDLE handle,
    LOCATOR *service_locator, USHORT slot)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO service_info = {{0}};
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_GetServiceLocatorByIndex ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = GetEPGServiceInfoByIndex(ons, &service_info,slot);
        if(status == OK)
        {
            *service_locator = service_info.serv_locator;
        }
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetServiceLocatorByIndex", "Exit"));

    return status;
}

STATUS ONSDB_MoveService(SDBM_CLIENT_HANDLE client_handle,
    USHORT cur_index, USHORT to_index,BOOLEAN is_moving_to_last_index)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_MoveService ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(TRUE == IsONSDBAccessible(ons, client_handle))
    {
        ChangeONSDBState(ons, client_handle, SDBM_DB_STATE_NOT_ACCESSIBLE);
        status = MoveService(ons, cur_index, to_index, client_handle,is_moving_to_last_index);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ONSDB_MoveService",
        "Exit"));

    return status;
}

STATUS ONSDB_SwapServicesAt(SDBM_CLIENT_HANDLE client_handle,
    USHORT svc1_slot, USHORT svc2_slot)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_SwapServicesAt ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(TRUE == IsONSDBAccessible(ons, client_handle))
    {
        ChangeONSDBState(ons, client_handle, SDBM_DB_STATE_NOT_ACCESSIBLE);
        status = SwapServicesAt(ons, svc1_slot, svc2_slot);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ONSDB_SwapServicesAt",
        "Exit"));

    return status;
}

STATUS ONSDB_GetOtherNetworkServiceStoredStatus(
    SDBM_CLIENT_HANDLE client_handle, LOCATOR* locator, USHORT *slot,
    BOOLEAN *is_stored)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_GetOtherNetworkServiceStoredStatus ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(TRUE == IsONSDBAccessible(ons, client_handle))
    {
        *is_stored = IsOtherNetworkServiceStored(ons, locator,
            EPGE_MAX_OTHER_NETWORK_SERVICES_STORED, slot);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetOtherNetworkServiceStoredStatus", "Exit"));

    return status;
}

STATUS ONSDB_FindNearestChannelNumber (SDBM_CLIENT_HANDLE handle,
    SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *ons_chan_num,
    BOOLEAN *ch_found)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_FindNearestChannelNumber ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = FindNearestChannelNumber ( ons, chan_num,
                                ons_chan_num, ch_found);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_FindNearestChannelNumber", "Exit"));

    return status;
}

STATUS ONSDB_GetSlotIndexFromChannelNumber(SDBM_CLIENT_HANDLE handle,
    USHORT pseudo_channel_num, BOOLEAN find_nearest_serv, USHORT *slot)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_GetSlotIndexFromChannelNumber ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *slot = GetSlotIndexFromChannelNumber( ons, pseudo_channel_num,
             find_nearest_serv);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetSlotIndexFromChannelNumber", "Exit"));

    return status;
}

STATUS ONSDB_CheckIfPseudoChIsInDb (SDBM_CLIENT_HANDLE handle,
        USHORT pseudo_ch, BOOLEAN *ch_found, USHORT *slot,
        BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;

    status = ONSDB_GetSlotIndexFromChannelNumber(handle, pseudo_ch,
        find_nearest_serv, slot);

    if ((OK == status) && (INVALID_ONS_SERVICE_INDEX == *slot))
    {
        *ch_found = TRUE;
    }

    return status;
}

STATUS ONSDB_GetPseudoChannelNumberAtSlotIndex(SDBM_CLIENT_HANDLE handle,
    USHORT slot, USHORT *pseudo_chanel_num)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_GetPseudoChannelNumberAtSlotIndex ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *pseudo_chanel_num = GetPseudoChannelNumberAtSlotIndex(ons, slot);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetPseudoChannelNumberAtSlotIndex", "Exit"));

    return status;
}

STATUS ONSDB_InitialiseBlockedInfoInOnsChannelInfo(SDBM_CLIENT_HANDLE handle,
    BOOLEAN flush)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_InitialiseBlockedInfoInOnsChannelInfo ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        InitialiseBlockedInfoInOnsChannelInfo(ons, flush);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_InitialiseBlockedInfoInOnsChannelInfo", "Exit"));

    return status;
}

STATUS ONSDB_InitialiseFavouriteInfoInOnsChannelInfo(SDBM_CLIENT_HANDLE handle,
    BOOLEAN flush)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_InitialiseFavouriteInfoInOnsChannelInfo ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        InitialiseFavouriteInfoInOnsChannelInfo(ons, flush);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_InitialiseFavouriteInfoInOnsChannelInfo", "Exit"));

    return status;
}

#ifdef FEATURE_SKIPPED_SERVICE
STATUS ONSDB_InitialiseSkippedInfoInOnsChannelInfo(SDBM_CLIENT_HANDLE handle,
    BOOLEAN flush)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_InitialiseSkippedInfoInOnsChannelInfo ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        InitialiseSkippedInfoInOnsChannelInfo(ons, flush);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_InitialiseSkippedInfoInOnsChannelInfo", "Exit"));

    return status;
}
#endif /* FEATURE_SKIPPED_SERVICE */

STATUS ONSDB_ProcessServiceGenre(SDBM_CLIENT_HANDLE handle,
    DVB_SERVICE_GENRE_INFO *service_genre_info, USHORT slot, BOOLEAN *is_matches)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_ProcessServiceGenre ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *is_matches = ProcessServiceGenre(ons, slot, service_genre_info);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_ProcessServiceGenre", "Exit"));

    return status;
}

STATUS ONSDB_CheckIfServiceLocatorIsInTable(SDBM_CLIENT_HANDLE handle,
    LOCATOR *locator, USHORT *serv_index, BOOLEAN *service_found)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_CheckIfServiceLocatorIsInTable ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *service_found = CheckIfServiceLocatorIsInTable(ons, locator,
            serv_index);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_CheckIfServiceLocatorIsInTable", "Exit"));

    return status;
}

STATUS ONSDB_GetFirstBroadcasterNetworkService(SDBM_CLIENT_HANDLE handle,
    LOCATOR *serv_loc, SERVICE_TYPE svc_type)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetFirstBroadcasterNetworkService ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = GetFirstBroadcasterNetworkService(ons, serv_loc, svc_type);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetFirstBroadcasterNetworkService", "Exit"));

    return status;
}
#endif

STATUS ONSDB_GetDeliveryList(USHORT *max_num_ts, DELIVERY_DESC *delivery_desc,
        UBYTE delivery_tag)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSDB_GetDeliveryList");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    status = GetDeliveryList(ons, max_num_ts, delivery_desc, delivery_tag);
    DBS_LOG_INFO3(("GetDeliveryList: status[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);

    return status;
}

STATUS ONSDB_RemoveDeliveryList(DELIVERY_TYPE delivery_type, ULONG mask)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSDB_RemoveDeliveryList");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSDB_RemoveDeliveryList: delivery_type[%d] mask[%d]",
        delivery_type, mask));

    ons = ONSDB_GetStoredServiceContainer();
    status = RemoveDeliveryList(ons, delivery_type, mask);
    DBS_LOG_INFO3(("ONSDB_RemoveDeliveryList: returns[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);

    return status;
}

STATUS ONSDB_AddEPGDelivery(DELIVERY_DESC_INFO* desc_info, ULONG mask,
        USHORT *desc_index)
{
    STATUS status = ERROR;
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_MAX;
    ONS_DELIVERY delivery_info;
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_AddEPGDelivery");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSDB_AddEPGDelivery: mask[%d]", mask));

    ons = ONSDB_GetStoredServiceContainer();
    delivery_type = ONSUTIL_GetStoredDeliveryType(desc_info->desc.tag);
    if (delivery_type < DELIVERY_TYPE_MAX)
    {
        ONSUTIL_ConvertToStoredDelivery(delivery_type, desc_info, &delivery_info);
        *desc_index = ONSDB_AddDelivery(ons, &delivery_info, mask);
        status = OK;
    }

    DBS_LOG_INFO3(("ONSDB_AddEPGDelivery: returns desc_index[%d]", *desc_index));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSDB_RemoveDelivery(USHORT desc_index, DELIVERY_TYPE type)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_RemoveDelivery");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();

    status = RemoveDelivery(ons, desc_index, type);

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSDB_WriteCacheInDB(ULONG modified_slot_count, USHORT* modified_slots)
{
    STATUS status = ERROR;
    STORED_SERVICE *ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_WriteCacheInDB");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    status = ONSDB_WriteCache(ons, modified_slot_count, modified_slots);
    DBS_LOG_INFO3(("ONSDB_WriteCache: status[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSDB_GetEPGDeliveryBucket(DELIVERY_TYPE delivery_type,
        ONS_DELIVERY_BUCKET **bucket)
{
    STORED_SERVICE *ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_GetEPGDeliveryBucket");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    *bucket = ons->delivery_bucket_list[delivery_type];

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_GetEPGDeliveryBucketUsageCount(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index, USHORT *count)
{
    DBS_DECLARE_FUNCTION("ONSDB_GetEPGDeliveryBucketUsageCount");
    DBS_LOG_FN_ENTRY();

    *count = ONSUTIL_GetUsageCount(bucket, bucket_index);
    DBS_LOG_INFO3(("ONSDB_GetEPGDeliveryBucketUsageCount: "
        "ONSUTIL_GetUsageCount: count[%d]", *count));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_IsAdditionalDelivery(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index, BOOLEAN *is_add_delvery)
{
    DBS_DECLARE_FUNCTION("ONSDB_IsAdditionalDelivery");
    DBS_LOG_FN_ENTRY();

    *is_add_delvery = ONSUTIL_IsAdditionalDelivery(bucket, bucket_index);
    DBS_LOG_INFO3(("ONSDB_IsAdditionalDelivery: "
        "ONSUTIL_IsAdditionalDelivery: is_add_delvery[%d]", *is_add_delvery));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_IsFoundInMFNScan(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
        BOOLEAN *is_found)
{
    DBS_DECLARE_FUNCTION("ONSDB_IsFoundInMFNScan");
    DBS_LOG_FN_ENTRY();

    *is_found = ONSUTIL_IsFoundInMFNScan(bucket, bucket_index);
    DBS_LOG_INFO3(("ONSDB_IsFoundInMFNScan: "
        "ONSUTIL_IsFoundInMFNScan: is_found[%d]", *is_found));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_GetEPGDeliveryInfo(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
        ONS_DELIVERY* delivery_info)
{
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSDB_GetEPGDeliveryInfo");
    DBS_LOG_FN_ENTRY();

    status = ONSUTIL_GetDeliveryInfo(bucket, bucket_index, delivery_info);
    DBS_LOG_INFO3(("ONSDB_GetEPGDeliveryInfo: "
        "ONSUTIL_GetDeliveryInfo: status[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSDB_GetTsNwIdMatchingStatus(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index, USHORT ts_id, USHORT network_id,
        BOOLEAN *is_matching)
{
    DBS_DECLARE_FUNCTION("ONSDB_GetTsNwIdMatchingStatus");
    DBS_LOG_FN_ENTRY();

    *is_matching = ONSUTIL_IsTsNwIdMatching(bucket, bucket_index, ts_id,
        network_id);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_GetFreqMatchOrLastInMFN(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index,ULONG frequency, BOOLEAN *is_matching)
{
    DBS_DECLARE_FUNCTION("ONSDB_GetFreqMatchOrLastInMFN");
    DBS_LOG_FN_ENTRY();

    *is_matching = ONSUTIL_IsFreqMatchOrLastInMFN(bucket, bucket_index,
        frequency);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_SwapBestMFNFreq(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
        ULONG frequency)
{
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_SwapBestMFNFreq");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    ONSUTIL_SwapBestMFNFreq(ons, bucket, bucket_index, frequency);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

#ifdef FEATURE_TERRESTRIAL_SUPPORT
STATUS ONSDB_TerRemoveMfnDeliverySignalValue(ONS_DELIVERY_BUCKET* bucket,
        USHORT bucket_index)
{
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_TerRemoveMfnDeliverySignalValue");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    ONSUTIL_TerRemoveMfnDeliverySignalValue(ons, bucket, bucket_index);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

STATUS ONSDB_GetMfnNextIndexFromDelivery(ONS_DELIVERY* delivery_info,
        USHORT *next_index)
{
    DBS_DECLARE_FUNCTION("ONSDB_GetMfnNextIndexFromDelivery");
    DBS_LOG_FN_ENTRY();

    *next_index = ONSUTIL_GetMfnNextIndexFromDelivery(delivery_info);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_FindDeliveryBucketForSlot(USHORT slot, DELIVERY_TYPE type,
        ONS_DELIVERY_BUCKET **bucket, USHORT* slot_in_bucket_ptr)
{
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_FindDeliveryBucketForSlot");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    *bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, slot, type,
        slot_in_bucket_ptr);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_RemoveServiceList(ULONG mask)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSDB_RemoveServiceList");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    status = RemoveServiceList(ons, mask);
    DBS_LOG_INFO3(("ONSDB_RemoveServiceList: RemoveServiceList: "
        "status[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSDB_UpdateONSChannelNumberWithBouquetChannel(LOCATOR *loc,
        SERVICE_CHANNEL_NUM pseudo_channel_number)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSDB_UpdateONSChannelNumberWithBouquetChannel");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    status = UpdateONSChannelNumberWithBouquetChannel(ons, loc,
                pseudo_channel_number);

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSDB_UpdatePCNMapTable(void)
{
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_UpdatePCNMapTable");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("ONSDB_UpdatePCNMapTable"));

    ons = ONSDB_GetStoredServiceContainer();
    UpdatePCNMapTable(ons);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_InitialiseCache(void)
{
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_InitialiseCache");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    InitialiseCache(ons);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

#if 0
STATUS ONSDB_ReOrderONServicesAccordingToBAT(SDBM_CLIENT_HANDLE handle)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_ReOrderONServicesAccordingToBAT ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        ChangeONSDBState(ons, handle, SDBM_DB_STATE_NOT_ACCESSIBLE);
        status = ReOrderONServicesAccordingToBAT(handle, ons);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_ReOrderONServicesAccordingToBAT", "Exit"));

    return status;
}

STATUS ONSDB_GetNITActualVersionFromDB(SDBM_CLIENT_HANDLE handle,
    UBYTE *stored_ver)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetNITActualVersionFromDB ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *stored_ver = GetNITActualVersionFromDB(ons);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_GetNITActualVersionFromDB", "Exit"));

    return status;
}

STATUS ONSDB_GetStoredDeliveryType(UBYTE delivery_tag,
    DELIVERY_TYPE *del_type)
{
    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetStoredDeliveryType ", "Entry"));

    *del_type = ONSUTIL_GetStoredDeliveryType(delivery_tag);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_GetStoredDeliveryType", "Exit"));

    return OK;
}

STATUS ONSDB_ResetUserInfo(SDBM_CLIENT_HANDLE handle, USHORT reset_bit_mask)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_ResetUserInfo ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        ResetUserInfo(ons, reset_bit_mask);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ONSDB_ResetUserInfo",
        "Exit"));

    return status;
}

STATUS ONSDB_UpdateUserInfo(SDBM_CLIENT_HANDLE handle, USHORT user_mask,
    USHORT ons_slot_index)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_UpdateUserInfo ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = UpdateServiceUserInfo(ons, user_mask, ons_slot_index);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ONSDB_UpdateUserInfo",
        "Exit"));

    return status;
}

STATUS ONSDB_ResetPCNMapTable(SDBM_CLIENT_HANDLE handle)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_ResetPCNMapTable ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        ResetPCNMapTable(ons);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_ResetPCNMapTable", "Exit"));

    return status;
}

/* Marks All the slots in Pseudo Channel Number Map Table */
STATUS ONSDB_MarkAllSlotsInPCNMapTable(SDBM_CLIENT_HANDLE handle)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_MarkAllSlotsInPCNMapTable ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        ONSUTIL_MarkAllSlotsInPCNMapTable(ons);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_MarkAllSlotsInPCNMapTable", "Exit"));

    return status;
}

STATUS ONSDB_UpdateExistingServices(SDBM_CLIENT_HANDLE handle,
    USHORT slot, ONS_SERVICE_INFO *ons_info)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_UpdateExistingServices ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = UpdateExistingServices(ons, slot, ons_info);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_UpdateExistingServices", "Exit"));

    return status;
}

STATUS ONSDB_CopyHideNotFoundServices(SDBM_CLIENT_HANDLE handle)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_CopyHideNotFoundServices ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = CopyHideNotFoundServicesHandlings(ons);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_CopyHideNotFoundServices", "Exit"));

    return status;
}

STATUS ONSDB_RemoveServiceAtSlot(SDBM_CLIENT_HANDLE handle, USHORT slot)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_RemoveServiceAtSlot ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = RemoveServiceAtSlot(ons, slot);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_RemoveServiceAtSlot", "Exit"));

    return status;
}

STATUS ONSDB_EnableAllEITScheduleInfo(SDBM_CLIENT_HANDLE handle)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_EnableAllEITScheduleInfo ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = EnableAllEITSchedule(ons);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_EnableAllEITScheduleInfo", "Exit"));

    return status;
}

STATUS ONSDB_DisableAllEITScheduleInfo(SDBM_CLIENT_HANDLE handle)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_DisableAllEITScheduleInfo ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = DisableAllEITSchedule(ons);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_DisableAllEITScheduleInfo", "Exit"));
    return status;
}

STATUS ONSDB_GetONSListIndexOfSlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot_num, USHORT *ret_list_index)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetONSListIndexOfSlot ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *ret_list_index = GetONSListIndexOfSlot(ons, slot_num);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_GetONSListIndexOfSlot", "Exit"));
    return status;
}

STATUS ONSDB_GetStatusOfPCNBelongsToONS(SDBM_CLIENT_HANDLE handle,
    SERVICE_CHANNEL_NUM pcn, BOOLEAN *belongs_to_ons)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetStatusOfPCNBelongsToONS ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *belongs_to_ons = IsPCNBelongsToOtherNetworkServices(pcn);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_GetStatusOfPCNBelongsToONS", "Exit"));
    return status;
}

STATUS ONSDB_RefreshOnBatUpdate(SDBM_CLIENT_HANDLE handle,
    UBYTE version_number)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_RefreshOnBatUpdate ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = NewBatReceived(ons, version_number);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_RefreshOnBatUpdate", "Exit"));
    return status;
}

STATUS ONSDB_InitialiseCache(SDBM_CLIENT_HANDLE handle)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_InitialiseCache ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        InitialiseCache(ons);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_InitialiseCache", "Exit"));
    return status;
}

STATUS ONSDB_RollbackDB(SDBM_CLIENT_HANDLE handle)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_RollbackDB ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = Rollback(ons);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    ChangeONSDBState(ons, handle, SDBM_DB_STATE_ACCESSIBLE);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ONSDB_RollbackDB",
        "Exit"));
    return status;
}

STATUS ONSDB_AppendNewServiceInDB(SDBM_CLIENT_HANDLE handle,
    ONS_SERVICE_INFO *epg_svc_info, USHORT *new_svc_index)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_AppendNewServiceInDB ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();

    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        ChangeONSDBState(ons, handle, SDBM_DB_STATE_NOT_ACCESSIBLE);
        status = AppendNewServiceInDb(ons, epg_svc_info, new_svc_index);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_AppendNewServiceInDB", "Exit"));
    return status;
}

STATUS ONSDB_UpdateServiceInDB(SDBM_CLIENT_HANDLE handle,
    ONS_SERVICE_INFO *epg_svc_info, USHORT slot)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_UpdateServiceInDB ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        ChangeONSDBState(ons, handle, SDBM_DB_STATE_NOT_ACCESSIBLE);
        status = UpdateServiceInDb(ons, epg_svc_info, slot);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_UpdateServiceInDB", "Exit"));
    return status;
}

STATUS ONSDB_CreateFilteredList(SDBM_CLIENT_HANDLE handle,
    SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *filter)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_CreateFilteredList ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        CreateFilteredList(ons, filtered_list, filter);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
         "ONSDB_CreateFilteredList", "Exit"));
    return status;
}

STATUS ONSDB_GetNumOfServices(SDBM_CLIENT_HANDLE handle,
    USHORT *num_services_stored)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetNumOfServices ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *num_services_stored = ons->header->num_services_stored;
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ONSDB_GetNumOfServices",
        "Exit"));
    return status;
}

STATUS ONSDB_GetServiceNameBySlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot_index, UBYTE *service_name, USHORT *size)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetServiceNameBySlot ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = GetServiceNameBySlot(ons, slot_index, service_name, size);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetServiceNameBySlot", "Exit"));
    return status;
}

STATUS ONSDB_GetDVBServiceExtendedInfoByLocator (SDBM_CLIENT_HANDLE handle,
    EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " ONSDB_GetDVBServiceExtendedInfoByLocator ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        status = GetDVBServiceExtendedInfoByLocator(ons, serv_info, serv_loc);
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetDVBServiceExtendedInfoByLocator", "Exit"));
    return status;
}
#endif

STATUS ONSDB_CommitDB(void)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSDB_CommitDB");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    status = CommitDB(ons);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return status;
}

STATUS ONSDB_UpdateTableVersion(USHORT table_type, UBYTE version)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_UpdateTableVersion");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    switch(table_type)
    {
        case BAT:
            ons->header->bat_verion = version;
            status = OK;
            break;

        case NIT:
            ons->header->nit_actual_version = version;
            status = OK;
            break;

        default:
            break;
    }
    DBS_LOG_INFO3(("ONSDB_UpdateTableVersion: status[%d] table_type[%d] "
        "version[%d]", status, table_type, version));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return status;
}

STATUS ONSDB_UpdateNITActualID(USHORT table_type, USHORT table_id)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_UpdateNITActualID");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    switch(table_type)
    {
        case NIT:
            ons->header->network_id = table_id;
            status = OK;
            break;

        default:
            break;
    }
    DBS_LOG_INFO3(("ONSDB_UpdateNITActualID: status[%d] table_type[%d] "
        "table_id[%d]", status, table_type, table_id));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return status;
}

STATUS ONSDB_RegisterNITOthersInfo(BOOLEAN flush,
        DELIVERY_INFO_PARAM *del_info_param)
{
    STORED_SERVICE* ons = NULL;
    STATUS status = ERROR;

    ons = ONSDB_GetStoredServiceContainer();
    if (flush)
    {
        status = FlushOtherNwNITSections();
    }
    else
    {
        status = RegisterOtherNetworkNITInfo(ons, del_info_param);
    }
    return status;
}

STORED_SERVICE* ONSDB_GetStoredServiceContainer(void)
{
    return f_stored_service_container;
}

STATUS ONSDB_GetTransportStreamStoredStatus(DELIVERY_DESC *tuning_data,
        BOOLEAN *is_ts_stored, USHORT *found_ts_id)
{
    STORED_SERVICE *ons = NULL;

    ons = ONSDB_GetStoredServiceContainer();
    *is_ts_stored = IsTransportStreamStored(ons, tuning_data, found_ts_id);

    return OK;
}

STATUS ONSDB_GetTotalDeliveryCount(ULONG count_mask, USHORT *tot_delivery_count)
{
    STORED_SERVICE* ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_GetTotalDeliveryCount");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    *tot_delivery_count = ONSUTIL_GetTotalDeliveryCount(ons, count_mask);

    DBS_LOG_INFO3(("ONSDB_GetTotalDeliveryCount: Total Delivery Descriptors "
        "present is[%d]", *tot_delivery_count));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

STATUS ONSDB_DeliveryIteratorNext(USHORT* ts_id, USHORT* network_id,
        DELIVERY_DESC* desc)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSDB_DeliveryIteratorNext");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    status = DeliveryIteratorNext(ons, ts_id, network_id, desc);
    DBS_LOG_INFO3(("ONSDB_DeliveryIteratorNext: DeliveryIteratorNext: "
        "status[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSDB_DeliveryIteratorInit(DELIVERY_TYPE delivery_type)
{
    STORED_SERVICE *ons = NULL;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ONSDB_DeliveryIteratorInit");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    status = DeliveryIteratorInit(ons, delivery_type);
    DBS_LOG_INFO3(("ONSDB_DeliveryIteratorInit: DeliveryIteratorInit: "
        "status[%d]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

STATUS ONSDB_GetONSLastStorageTime(ULONG *time_in_sec)
{
    STORED_SERVICE *ons = NULL;

    DBS_DECLARE_FUNCTION("ONSDB_GetONSLastStorageTime");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    *time_in_sec = ons->header->modified_time;

    DBS_LOG_INFO3(("ONSDB_GetONSLastStorageTime: Last Storage Time:[%u]",
        *time_in_sec));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return OK;
}

/*****************************************************************************/
/*                      INTER MODULE FUNCTIONS                               */
/*****************************************************************************/

BOOLEAN ONSDB_IsServiceStored(STORED_SERVICE *ons, LOCATOR* locator,
    USHORT max_services, USHORT *slot)
{
    BOOLEAN is_stored = FALSE;
#if 0
    is_stored = IsOtherNetworkServiceStored(ons, locator, max_services, slot);
#endif
    return is_stored;
}

STATUS ONSDB_SetNVRAMServiceAtSlot(STORED_SERVICE* ons,
    NVRAM_OTHER_NETWORK_SERVICE_INFO* nv_svc_info, USHORT slot, USHORT *pcn_offset_array)
{
    STATUS                      status              =   ERROR;
    STORED_SERVICE_COMPONENTS   svc_comp            =   {{0}};
    UBYTE entry_point = CLIENT_EntryPointType();

    /* NOTE:
       As of now NVRAM other network service are purely based on entry points
     */
    if (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        status = ConvertNVRAMFormatToStoredFormat(ons, nv_svc_info, entry_point,
            &svc_comp);
        if (status == OK)
        {
            status = SetStoredServiceAtSlot(ons, &svc_comp, slot, pcn_offset_array);
        }
    }
    return status;
}

STATUS ONSDB_SetEPGServiceAtSlot(STORED_SERVICE* ons,
    ONS_SERVICE_INFO* epg_svc_info, USHORT slot)
{
    STATUS                      status          =   ERROR;
    STORED_SERVICE_COMPONENTS   svc_comp        =   {{0}};

    if (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        status = ONSUTIL_ConvertEPGFormatToStoredFormat(epg_svc_info, &svc_comp);
        if (status == OK)
        {
            status = SetStoredServiceAtSlot(ons, &svc_comp, slot, NULL);
        }
    }
    return status;
}

USHORT ONSDB_AddDelivery(STORED_SERVICE* ons, ONS_DELIVERY* desc,
    ULONG mask)
{
    /* index across all the buckets for the delivery type */
    USHORT                      desc_index      =   0;
    /* index within the bucket */
    USHORT                      bucket_index    =   0;
    ONS_DELIVERY_BUCKET*       bucket          =   NULL;
    USHORT                      first_free_slot =   ONS_INVALID_SLOT_ID;
    USHORT                      usage_count     =   0;
    DELIVERY_MATCH              compare_result  =   DELIVERY_MATCH_NONE;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    BOOLEAN                     is_already_marked = FALSE;
#endif

    DBS_DECLARE_FUNCTION("ONSDB_AddDelivery");
    DBS_LOG_FN_ENTRY();

    if (ons->delivery_bucket_list[desc->type] == NULL)
    {
        DBS_LOG_INFO3(("ONSDB_AddDelivery: First Time Bucket is added for "
            "delivery type[%d]", desc->type));
        /* This is the first time the delivery descriptor is added to the list
           Allocate a new bucket and add the descriptor*/
        ons->delivery_bucket_list[desc->type] =
            ONSUTIL_AllocateDeliveryBucket(ons, desc->type);
        if (ons->delivery_bucket_list[desc->type] != NULL)
        {
            bucket = ons->delivery_bucket_list[desc->type];
            desc_index = ONSUTIL_SetDeliveryInfo(ons, desc, bucket,
                desc_index, 0, mask);
            DBS_LOG_INFO3(("ONSDB_AddDelivery: Delivery added to the list "
                    "at the index[%d]", desc_index));
        }
        else
        {
            DBS_LOG_ERROR(("ONSDB_AddDelivery: Failed to allocate bucket"));
            desc_index = ONS_INVALID_SLOT_ID;
        }
    }
    else
    {
        DBS_LOG_INFO3(("ONSDB_AddDelivery: Bucket is already present for "
            "delivery type [%d]", desc->type));
        /* Delivery Descriptor list is already present
           Navigate the bucket list and check if the give delivery descriptor is present */
        bucket = ons->delivery_bucket_list[desc->type];

        while (bucket != NULL)
        {
            DBS_LOG_INFO3(("ONSDB_AddDelivery: Bucket params - Delivery Type[%d]"
                " Count[%d] Size[%d] Next[%p]", bucket->delivery_type,
                bucket->delivery_count, bucket->delivery_bucket_size,
                bucket->next_bucket ? bucket->next_bucket : 0));

            for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
                bucket_index++, desc_index++)
            {
                usage_count = ONSUTIL_GetUsageCount(bucket, bucket_index);
                if (usage_count == 0)
                {
                    if (first_free_slot == ONS_INVALID_SLOT_ID)
                    {
                        /* Keep track of the first free slot */
                        first_free_slot = desc_index ;
                    }
                    /* If the usage count is 0, then ther is no need for any
                       comparision, so continue to the next slot in the bucket */
                    continue;
                }
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
                if (ONSUTIL_IsAdditionalDelivery(bucket, bucket_index) == TRUE)
                {
                    /* Do not compare the additional delivery */
                    continue;
                }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

                compare_result = ONSUTIL_CompareDelivery(desc->type, bucket,
                    bucket_index, desc);
                if (compare_result != DELIVERY_MATCH_NONE)
                {
                    /* As the result of the comparison is MATCH found (either
                       only TS or all), we are breaking here */
                    DBS_LOG_INFO3(("ONSDB_AddDelivery: Found delivery - type[%d]"
                        " bucket index[%d] delivery index[%d] CompareResult[%d]",
                        desc->type, bucket_index, desc_index, compare_result));
                    break; /* for loop */
                }
            }

            if (compare_result == DELIVERY_MATCH_NONE)
            {
                DBS_LOG_INFO3(("ONSDB_AddDelivery: Not found in this bucket -"
                    " Moving to next bucket"));

                if (bucket->next_bucket != NULL)
                {
                    /* Search in the next bucket of delivery descriptors */
                    bucket = (ONS_DELIVERY_BUCKET*)bucket->next_bucket;
                }
                else
                {
                    /* Complete list has been searched (including all the buckets)
                       And given delivery is not found in the list */
                    DBS_LOG_INFO3(("ONSDB_AddDelivery: Last bucket reached"));
                    desc_index = ONSUTIL_SetDeliveryInfo(ons, desc, bucket,
                        desc_index, first_free_slot, mask);
                    break; /* while loop */
                }
            }
            else
            {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
                /* ONSUTIL_AddMfnDeliveryInfo will update the signal strength
                   if it is already present in the list else it will add it
                   to the list based on the signal strength */
                ONSUTIL_AddMfnDeliveryInfo(ons, desc_index, desc);

                if ((mask & MASK_DELIVERY_ADDED_BY_MFN_TS_SCAN) != 0)
                {
                    /* Mark the flag as MFN found as it is found in MFN scan
                       and increment the usage count if this entry has not
                       been marked as MFN found already */
                    is_already_marked = ONSUTIL_MarkDeliveryFlag(bucket,
                        bucket_index, DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN);
                    if (is_already_marked == FALSE)
                    {
                        usage_count = ONSUTIL_IncrementUsageCount(bucket,
                            bucket_index);
                        DBS_LOG_INFO3(("ONSDB_AddDelivery: Delivery Usage Count "
                            "Incremented for MFN - New usage count[%d]",
                            usage_count));
                    }
                }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
                if ((mask & MASK_DELIVERY_ADDED_BY_NEW_SERVICE) != 0)
                {
                    /* Increment the usage count if the delivery is added
                       while adding a service */
                    usage_count = ONSUTIL_IncrementUsageCount(bucket,
                        bucket_index);
                    DBS_LOG_INFO3(("ONSDB_AddDelivery: Delivery Usage Count "
                        "Incremented - New usage count[%d]", usage_count));
                }

                break; /* while loop */
            }
        }
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return desc_index;
}

STATUS ONSDB_DeliveryIteratorFirst(STORED_SERVICE* ons, USHORT* ts_id,
    USHORT* network_id, DELIVERY_DESC* desc)
{
    STATUS          status          =   ERROR;
    ONS_DELIVERY   delivery_info   =   {0};
    DISEQC_MODE     disec_mode      =   0;
    UBYTE           nw_info         =   0;

    status = ONSUTIL_DeliveryIterator(ons, ITERATOR_OPERATION_FIRST,
        &delivery_info);

    if (status == OK)
    {
        if (desc != NULL)
        {
            ONSUTIL_ConvertToEPGDelivery(&delivery_info, desc, &disec_mode,
                &nw_info);
        }

        if ((ts_id != NULL) && (network_id != NULL))
        {
            *ts_id = delivery_info.ts_id;
            *network_id = delivery_info.network_id;
        }
    }
    return status;
}

STATUS ONSDB_WriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
        USHORT* modified_slots)
{
    STATUS status = ERROR;
    ULONG new_modified_time =  0;

    DBS_DECLARE_FUNCTION("ONSDB_WriteCache");
    DBS_LOG_FN_ENTRY();

    /* Update the current time in the header before writing
    This writing will be done by user initiation */
    ONSUTIL_GetModifiedTime(ons, &new_modified_time);

    DBS_LOG_INFO3(("ONSDB_WriteCache: Cache Modified Time[%d] New Modified Time[%d]",
            ons->header->modified_time, new_modified_time));

    ons->header->modified_time = new_modified_time;

    status = WriteCache(ons, modified_slot_count, modified_slots);

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

USHORT ONSDB_GetMaxStoredONSByDeliveryType(ULONG del_type)
{
    USHORT max_stored_ons = 0;

    max_stored_ons = GetMaxStoredONSByDeliveryType(del_type);
    return max_stored_ons;
}

#if 0
STATUS ONSDB_GetDeliveryTypeMatchingStatus(SDBM_CLIENT_HANDLE handle,
    ULONG delivery_type_mask, USHORT slot_num, BOOLEAN *is_match)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_GetDeliveryTypeMatchingStatus ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *is_match = ProcessDeliveryType(ons, slot_num, delivery_type_mask);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }


    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetDeliveryTypeMatchingStatus", "Exit"));
    return status;
}

STATUS ONSDB_GetServiceDeliveryType(SDBM_CLIENT_HANDLE handle,
    USHORT slot_num, DELIVERY_TYPE *delivery_type)
{
    STATUS status = ERROR;
    STORED_SERVICE* ons = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " ONSDB_GetServiceDeliveryType ", "Entry"));

    ons = ONSDB_GetStoredServiceContainer();
    if(IsONSDBAccessible(ons, handle) == TRUE)
    {
        *delivery_type = ONS_DELIVERY_TYPE(
            ons->service_info[slot_num].flag_delivery_type);
        status = OK;
    }
    else
    {
        status = SDBM_STATUS_DB_BUSY;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ONSDB_GetServiceDeliveryType", "Exit"));
    return status;
}
#endif


/*****************************************************************************/
/*                       STATIC FUNCTIONS                                    */
/*****************************************************************************/
#if 0
static STATUS ChangeONSDBState(STORED_SERVICE* ons, SDBM_CLIENT_HANDLE handle,
    SDBM_DB_STATE state)
{
    STATUS status = SDBM_STATUS_DB_BUSY;

    DBS_LOG_INFO3(("ChangeONSDBState: DB state to change[%lu] from state[%lu]",
        state, ons->info.state));

    switch(state)
    {
        case SDBM_DB_STATE_NOT_ACCESSIBLE:
        {
            if (TRUE == IsONSDBAccessible(ons, handle))
            {
                ons->info.state = SDBM_DB_STATE_NOT_ACCESSIBLE;
                ons->info.handle = handle;
                status = OK;
            }
        }
            break;

        case SDBM_DB_STATE_ACCESSIBLE:
        {
            if ((SDBM_DB_STATE_NOT_ACCESSIBLE == ons->info.state) &&
                (handle == ons->info.handle))
            {
                ons->info.state = SDBM_DB_STATE_ACCESSIBLE;
                ons->info.handle = NULL;
                status = OK;
            }
        }
            break;

        default:
            DBS_LOG_ERROR(("ChangeONSDBState: Undefined DB state[%lu]", state));
            /* undefined state */
            break;
    }
    return status;
}

static BOOLEAN IsONSDBAccessible(STORED_SERVICE* ons,SDBM_CLIENT_HANDLE handle)
{
    BOOLEAN accessible_state = TRUE;

    /* The DB can be accessible in two cases
     * >> if the DB state is accessible
     * (Or else)
     * >> the client who has locked the DB, is trying to access the DB
     */
    if ((SDBM_DB_STATE_ACCESSIBLE == ons->info.state) ||
        ((SDBM_DB_STATE_NOT_ACCESSIBLE == ons->info.state) &&
            (handle == ons->info.handle)))
    {
        accessible_state = TRUE;
    }
    else
    {
        DBS_LOG_INFO3(("IsONSDBAccessible: ONS DB is in unaccessible state"));
    }

    return accessible_state;
}
#endif

static STATUS ReadCache(STORED_SERVICE* ons)
{
    STATUS  status = ERROR;
    OTHER_NETWORK_SERVICES_STORAGE_TYPE storage =
        CLIENT_GetOtherNetworkServicesStorage();

    DBS_DECLARE_FUNCTION("ReadCache");
    DBS_LOG_FN_ENTRY();

    if (storage == OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH)
    {
#ifdef FEATURE_FFS
        status = ONSUTIL_FFSReadCache(ons);
#endif /* FEATURE_FFS */
    }
    else if (storage == OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM)
    {
        status = NVRAMReadCache(ons);
    }
    else
    {
        DBS_LOG_INFO3(("ReadCache: Invalid Storage Type[%d]", storage));
    }

    if (status == OK)
    {
        status = ONSUTIL_ValidateServiceHeaderCacheWithServiceCache(ons);

        if (status == OK)
        {
            status = ONSUTIL_ValidateServiceCacheWithDeliveryCache(ons);
        }

        if (status != OK)
        {
            DBS_LOG_ERROR(("ReadCache: Validataion failed - Mismatch in service"
                " with delivery info - resetting all info - status[0x%x]", status));

            status = ONSUTIL_RunDisasterRecovery(ons);

            if (OK != status)
            {
                DBS_LOG_ERROR(("ReadCache: DisasterRecovery Failed"));
                status = ResetCacheInfo(ons, ONS_ERROR_CACHE_MISMATCH);
            }
        }
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static STATUS NVRAMReadServiceData(STORED_SERVICE* ons,
        NVRAM_OTHER_NETWORK_SERVICE_INFO *nv_buffer)
{
    ULONG nv_index = 0;
    STATUS status = OK;
    USHORT service_count = 0;
    UBYTE checksum = 0;
    USHORT max_nv_value = EPGE_NV_MAX_OTHER_NETWORK_SERVICES;
    USHORT *pcn_offset_array = NULL;

    DBS_DECLARE_FUNCTION("NVRAMReadServiceData");
    DBS_LOG_FN_ENTRY();

    pcn_offset_array = AllocPCNOffsetArray();

    for (nv_index = 0; nv_index < max_nv_value; nv_index++)
    {
        if (ONSUTIL_IsValidServiceRef(&nv_buffer[nv_index].serv_ref) == TRUE)
        {
            checksum = STORAGE_API_CheckSum(&nv_buffer[nv_index],
                sizeof(NVRAM_OTHER_NETWORK_SERVICE_INFO));
            if (checksum == (nv_buffer[nv_index]._inuse_and_checksum & 0x7f))
            {
                status = ONSDB_SetNVRAMServiceAtSlot(ons, &nv_buffer[nv_index],
                    service_count, pcn_offset_array);
                if (status != OK)
                {
                    DBS_LOG_ERROR(("NVRAMReadServiceData: Unable to Add service "
                        "to slot[%d]", service_count));
                    break;
                }
                service_count++;
            }
            else
            {
                status = ONS_ERROR_DATA_CORRUPTED;
                DBS_LOG_ERROR(("NVRAMReadServiceData: Checksum error for nvram"
                    " service slot[%d] - Data Corrupted", nv_index));
                break;
            }
        }
        else
        {
            /* NVRAM services are written in the sequential manner, if a
               first invalid service is encountered, the loop can be broken */
            break;
        }
    }
    if(pcn_offset_array != NULL)
    {
        FreePCNOffsetArray(pcn_offset_array);
    }
    DBS_DB_CommitTransaction(TRUE);

    if (status == OK)
    {
        ons->header->num_services_stored = service_count;
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

/* Read the content from NVRAM and update the cache */
static STATUS NVRAMReadCache(STORED_SERVICE* ons)
{
    STATUS                              status          = ERROR;
    ULONG                               nv_buffer_size  = 0;
    NVRAM_OTHER_NETWORK_SERVICE_INFO*   nv_buffer       = NULL;

    DBS_DECLARE_FUNCTION("NVRAMReadCache");
    DBS_LOG_FN_ENTRY();

    nv_buffer_size = (sizeof(NVRAM_OTHER_NETWORK_SERVICE_INFO) *
                        EPGE_NV_MAX_OTHER_NETWORK_SERVICES);
    nv_buffer = (NVRAM_OTHER_NETWORK_SERVICE_INFO*)DP_Malloc(nv_buffer_size);

    if (nv_buffer != NULL)
    {
        memset(nv_buffer, 0, nv_buffer_size);
        status = STORAGE_API_GetOtherNetworkServiceInfo(nv_buffer);
        if (status == OK)
        {
            status = NVRAMReadServiceData(ons, nv_buffer);
        }
        else
        {
            DBS_LOG_ERROR(("NVRAMReadCache: Failed to get other network "
                " service info - status[%d]", status));
        }
        DP_Free(nv_buffer);
    }
    else
    {
        DBS_LOG_ERROR(("NVRAMReadCache: Unable to allocate memory - "
            " nv_buffer_size[%d]", nv_buffer_size));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}


/* Write the content from cache to Flash or NVRAM */
static STATUS WriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
    USHORT* modified_slots)
{
    STATUS  status = ERROR;
    ULONG max_other_network_services = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
    OTHER_NETWORK_SERVICES_STORAGE_TYPE storage =
        CLIENT_GetOtherNetworkServicesStorage();
    DBS_PL_APP_NEW_BAT_SUB_TABLE app_bat_payload = {0};

    DBS_DECLARE_FUNCTION("WriteCache");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("WriteCache: storage_type[%d] modified_slot_count[%d] max[%d]",
        storage, modified_slot_count, max_other_network_services));

    if ((modified_slot_count >= 0) &&
        (modified_slot_count <= max_other_network_services))
    {
        if (storage == OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH)
        {
#ifdef FEATURE_FFS
            DBS_LOG_INFO3(("WriteCache: Flash Write"));
            status = ONSUTIL_FFSWriteCache(ons, modified_slot_count,
                modified_slots);
#endif
        }
        else if (storage == OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM)
        {
            DBS_LOG_INFO3(("WriteCache: NVRAM Write"));
            status = ONSUTIL_NVRAMWriteCache(ons, modified_slot_count,
                modified_slots);
        }
        else
        {
            DBS_LOG_WARN(("WriteCache: Invalid Storage Type[%d]", storage));
        }

        if(status == OK)
        {
            app_bat_payload.is_bat_changed = TRUE;
            app_bat_payload.bouquet_id = g_dp_configurations.bouquet_id;

            if(DP_API_STATUS_OK != DBC_NotifyClient(
                                        DP_API_INVALID_HANDLE,
                                        EVENT_DBS_BAT_UPDATED,
                                        (void*)&app_bat_payload))
            {
                DBS_LOG_ERROR(("DBC_NotifyClient() failed for EVENT_DBS_BAT_UPDATED"));
            }
        }
    }
    else
    {
        DBS_LOG_WARN(("WriteCache: Invalid Slot Count[%d]", modified_slot_count));
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static void InitialiseHeaderInfo(STORED_SERVICE* ons)
{
    /* Initialise all header values as there was a corruption in file */
    ons->header->file_version = ONS_FFS_SERVICE_FILE_VERSION_CURRENT;
    /*ons->header->file_version = CLIENT_GetFFSFTAFileVersion();*/
    ons->header->service_name_len = EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME;
    ons->header->content_tag = CLIENT_GetONSFlashStorageContentTag();
}

static STATUS ResetCacheInfo(STORED_SERVICE* ons, ONS_ERROR reset_reason_code)
{
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ResetCacheInfo");
    DBS_LOG_FN_ENTRY();

    ons->is_cache_reset = TRUE;
    ons->reset_reason = reset_reason_code;

    DBS_LOG_INFO3(("ResetCacheInfo: Cache info has been reset - Reason code[0x%x]",
        reset_reason_code));

    FreeDeliveryCache(ons);

    InitialiseCache(ons);

    /* Initailise the header info as the file is corrupted */
    InitialiseHeaderInfo(ons);

#ifdef FEATURE_FFS
    /* Initialise the content tag pointers */
    ONSUTIL_InitialiseContentTag(ons);
#endif /* FEATURE_FFS */

    status = WriteCache(ons, EPGE_MAX_OTHER_NETWORK_SERVICES_STORED, NULL);

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static void FreeDeliveryCache(STORED_SERVICE* ons)
{
    DELIVERY_TYPE           delivery_type   = DELIVERY_TYPE_SATELLITE;
    ONS_DELIVERY_BUCKET*   bucket          = NULL;
    ONS_DELIVERY_BUCKET*   next_bucket     = NULL;
#ifdef FEATURE_FFS
    FFS_ERROR               ffs_status      = FFS_ERR_NOT_SUPPORTED;
    UBYTE                   file_name[ONS_FFS_MAX_FILE_NAME_LEN] = {0};
#endif /* FEATURE_FFS */

    DBS_DECLARE_FUNCTION("FreeDeliveryCache");
    DBS_LOG_FN_ENTRY();

    while (delivery_type < DELIVERY_TYPE_MAX)
    {
#ifdef FEATURE_FFS
        ONSUTIL_GetDeliveryFileName(delivery_type, file_name);
#endif /* FEATURE_FFS */
        bucket =  ons->delivery_bucket_list[delivery_type];
        while (bucket != NULL)
        {
            next_bucket = bucket->next_bucket;
            DP_Free(bucket);
            bucket = next_bucket;
            next_bucket = NULL;
#ifdef FEATURE_FFS
            DBS_LOG_INFO3(("FreeDeliveryCache: Delivery File Name[%s]", file_name));

            ffs_status = STORAGE_API_DeleteFile(file_name);
            if (ffs_status != FFS_ERR_OK)
            {
                DBS_LOG_ERROR(("FreeDeliveryCache: Failed to delete file[%s] -"
                    " ffs_status[0x%x]", file_name, ffs_status));
            }
            ONSUTIL_GetNextDeliveryFileName(delivery_type, file_name);
#endif /* FEATURE_FFS */
        }
        bucket = NULL;
        ons->delivery_bucket_list[delivery_type] = NULL;
        delivery_type++;
    }

    DBS_LOG_INFO3(("FreeDeliveryCache: All the delivery cache memory are freed"
        " & files are deleted"));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

#if 0
static STATUS AddOtherNetworkService(STORED_SERVICE* ons,
    STORED_SERVICE_COMPONENTS *svc_comp, USHORT *new_svc_index)
{
    STATUS status               = ERROR;
    USHORT first_free_slot      = INVALID_ONS_SERVICE_INDEX;
    USHORT last_used_slot       = ons->header->last_used_slot;
    USHORT first_service_slot   = ONS_INVALID_SLOT_ID;

    /* Check for Error Condition */
    if (svc_comp !=  NULL)
    {
        first_service_slot =
            ((ons->header->first_service_slot == INVALID_ONS_SERVICE_INDEX)?
                0 : ons->header->first_service_slot);

        /* Cache is empty if last_used_slot points to INVALID_ONS_SERVICE_INDEX*/
        first_free_slot = ((last_used_slot == INVALID_ONS_SERVICE_INDEX)?
            first_service_slot : ons->service_info[last_used_slot].next_service);

        /* Add the given service if Cache is not full. */
        if (first_free_slot != INVALID_ONS_SERVICE_INDEX)
        {
            DBS_LOG_INFO3(("AddOtherNetworkService: First Free Slot[%d]",
                first_free_slot));

            status = SetStoredServiceAtSlot(ons, svc_comp, first_free_slot);

            if(status == OK)
            {
                /*Increment count of services in cache*/
                ons->header->num_services_stored++;
                if (svc_comp->delivery_info.type < DELIVERY_TYPE_MAX)
                {
                    /*Increment count of services in cache w.r.t. delivery type*/
                    ons->num_stored_services[svc_comp->delivery_info.type]++;
                }

                DBS_LOG_INFO3(("AddOtherNetworkService: No of service stored "
                    "after adding[%d]", ons->header->num_services_stored));

                if(NULL != new_svc_index)
                {
                    *new_svc_index = first_free_slot;
                }
            }
        }
        else
        {
            /* Cache is FULL*/
            DBS_LOG_ERROR(("AddOtherNetworkService: Other Network Cache is FULL"));
            status = ONS_ERROR_CACHE_FULL;
        }
    }

    return status;
}
#endif

static STATUS ConvertNVRAMFormatToStoredFormat(STORED_SERVICE* ons,
    NVRAM_OTHER_NETWORK_SERVICE_INFO* nv_svc_info, UBYTE delivery_tag,
    STORED_SERVICE_COMPONENTS* svc_comp)
{
    DELIVERY_DESC_INFO  desc_info       =   {0};
    DELIVERY_TYPE       delivery_type   =   DELIVERY_TYPE_MAX;
    STATUS              status          =   ERROR;

    DBS_DECLARE_FUNCTION("ConvertNVRAMFormatToStoredFormat");
    DBS_LOG_FN_ENTRY();

    delivery_type = ONSUTIL_GetStoredDeliveryType(delivery_tag);
    if (delivery_type < DELIVERY_TYPE_MAX)
    {
        status = OK;
        svc_comp->svc_info.serv_type            = nv_svc_info->serv_type;
        svc_comp->svc_info.flag_delivery_type   = 0;

        if (nv_svc_info->free_ca_mode != 0)
            svc_comp->svc_info.flag_delivery_type |=
                STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK;

        if((nv_svc_info->free_ca_mode & 0x06) != 0)
            svc_comp->delivery_info.delivery.sat.flag |=
                DELIVERY_SAT_ROLL_OFF_FACTOR_MASK;

        svc_comp->svc_info.flag_delivery_type |=
            (delivery_type & STORED_SERVICE_INFO_FLAG_DELIVERY_MASK);

        svc_comp->srv_ref.service_id = svc_comp->svc_info.service_id =
            nv_svc_info->serv_ref.service_id;

        /* delivery index will not be added here -
           Has to be added after the service is added in the stored list */

        /* Fill in the Service Name in Stored Service*/
        APIStrnCpy((UBYTE *)(svc_comp->svc_info.serv_name),
                   (const UBYTE *)(nv_svc_info->serv_name),
                   EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);

        svc_comp->svc_info.pseudo_ch_number = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;

        /* prev_service, next_service is not needed for conversion */
        desc_info.desc.tag = delivery_tag;

        switch (delivery_type)
        {
            case DELIVERY_TYPE_SATELLITE:
            {
                ONSUTIL_GetSatelliteDeliveryParams(&nv_svc_info->desc,
                    &desc_info.desc);
                break;
            }

            default:
                DBS_LOG_ERROR(("ConvertNVRAMFormatToStoredFormat: "
                    "Unsupported Delivery Type[%d]", delivery_type));
                ONSDB_ASSERT;
        }

        /* Convert the Delivery Descriptor first */
        desc_info.srv_ref = nv_svc_info->serv_ref;

        /* Convert the nvram index to satellite id.This conversion has to be
        removed if the nvram mapper for converting nvram index to satellite id
        has been completed */
        ONSMAPPER_GetSatelliteIDFromNVRAM(nv_svc_info->network_info_index,
            &desc_info.satellite_id);

        ONSUTIL_ConvertToStoredDelivery(delivery_type, &desc_info,
            &svc_comp->delivery_info);
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

/* Sets the given service at given slot in the OtherNetwrokServiceListCache */
static STATUS SetStoredServiceAtSlot(STORED_SERVICE* ons,
    STORED_SERVICE_COMPONENTS *svc_comp, USHORT slot, USHORT *pcn_offset_array)
{
    STATUS  status              =   ERROR;
    USHORT  updated_slots[1]    =   {0};
    USHORT  updated_slots_count =   0;

    DBS_DECLARE_FUNCTION("SetStoredServiceAtSlot");
    DBS_LOG_FN_ENTRY();

    if ((svc_comp != NULL) && (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        DBS_LOG_INFO3(("SetStoredServiceAtSlot: Service being set into cache "
            "at slot %d: [%d, %d, %d]", slot, svc_comp->svc_info.service_id,
            svc_comp->delivery_info.ts_id, svc_comp->delivery_info.network_id));

        /* Copy other network service info, except next & prev service links */
        status = CopyStoredOtherNetworkService(ons, svc_comp, slot, pcn_offset_array);

        if (status == OK)
        {
            /* Update ONS header*/
            ons->header->last_used_slot = slot;

            if(ons->header->first_service_slot == INVALID_ONS_SERVICE_INDEX)
            {
                ons->header->first_service_slot = slot;
            }

            updated_slots[updated_slots_count++] = slot;
            ONSUTIL_MarkUpdatedSlotsInPCNMapTable(ons, updated_slots,
                updated_slots_count);

            ons->service_info_map_table[slot].serv_status = ONS_SERV_NEW_ENTRY;
        }
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

/* Copy Element by Element */
static STATUS CopyStoredOtherNetworkService(STORED_SERVICE* ons,
    STORED_SERVICE_COMPONENTS *svc_comp, USHORT slot, USHORT *pcn_offset_array)
{
    STATUS                  status          =   ERROR;
    STORED_SERVICE_INFO     *dest_service   =   NULL;
    USHORT                  delivery_index  =   ONS_INVALID_SLOT_ID;
    ONS_SERVICE_INFO            epg_svc_info        = {{{0}}};
    DBS_SERVICE_INFO            dbs_service_info        = {{0}, 0};

    /* First Add the delivery info to the list, if it succeedes then add
       the service info */
    delivery_index = ONSDB_AddDelivery(ons, &svc_comp->delivery_info,
        MASK_DELIVERY_ADDED_BY_NEW_SERVICE);
    if ((delivery_index != ONS_INVALID_SLOT_ID) && (pcn_offset_array != NULL))
    {
        if(OK != ONSUTIL_ConvertStoredFormatToEPGFormat(svc_comp, &epg_svc_info))
        {
            DBS_LOG_ERROR(("CopyStoredOtherNetworkService: ONSUTIL_ConvertStoredFormatToEPGFormat FAILED"));
        }
        else if (DP_API_STATUS_OK != FillDbsServiceInfoParams(&epg_svc_info, &dbs_service_info,
                            pcn_offset_array, delivery_index,
                            ONS_DELIVERY_TYPE(svc_comp->svc_info.flag_delivery_type)))
        {
            DBS_LOG_ERROR(("CopyStoredOtherNetworkService: FillDbsServiceInfoParams FAILED"));
        }
        else if(OK != InsertRecord(&epg_svc_info, &dbs_service_info))
        {
            DBS_LOG_ERROR(("CopyStoredOtherNetworkService: InsertRecord FAILED"));
        }
        else
        {
            status = OK;
            DBS_LOG_INFO1(("Service <%d><%d><%d> inserted",
                dbs_service_info.serv_ref.service_id,
                dbs_service_info.serv_ref.transport_stream_id,
                dbs_service_info.serv_ref.original_network_id));
        }
    }
    return status;
}

static STATUS RemoveServiceList(STORED_SERVICE* ons, ULONG mask)
{
    STATUS status = ERROR;

    if ((mask & COMMIT_OPER_MARK_DELETED) != 0)
    {
        status = RemoveMarkedServices(ons);
    }
    else if ((mask & COMMIT_OPER_DELETE_ALL) != 0)
    {
        status = RemoveAllServices(ons);
    }

    return status;
}

static STATUS RemoveMarkedServices(STORED_SERVICE* ons)
{
#if 0
    USHORT slot, next_slot;
    USHORT scan_idx;
    USHORT max_service;
    UBYTE not_found_counter;
    UBYTE srv_removal_count = CLIENT_GetCountForServiceRemoval();

    max_service = ons->header->num_services_stored;

    for (scan_idx = 0, slot = ons->header->first_service_slot;
        scan_idx < max_service && slot != INVALID_ONS_SERVICE_INDEX; scan_idx++)
    {
        next_slot = ons->service_info[slot].next_service;
        not_found_counter = (ons->service_info[slot].not_found_counter)&
                                SERVICE_NOT_FOUND_MAX_MASK;
        ons->service_info[slot].not_found_counter &= SERVICE_NOT_FOUND_RESET_MASK;

        if (!(ons->service_info_map_table[slot].serv_status &
            (ONS_SERV_NEW_ENTRY | ONS_SERV_OLD_ENTRY)))
        {
            if (not_found_counter < srv_removal_count)
            {
                ons->service_info[slot].not_found_counter |= not_found_counter+1;
                DBS_LOG_INFO3(("RemoveMarkedServices: Service Not Found: "
                    "slot:%d, Count:%d", slot, not_found_counter));
            }
            else
            {
                RemoveServiceAtSlot(ons, slot);
                DBS_LOG_INFO3(("RemoveMarkedServices: Removed Service, "
                    "Not found in %d scan. Slot:%d", slot, srv_removal_count + 1));
            }
        }
        slot = next_slot;
    }
#endif
    return OK;
}

static STATUS RemoveAllServices(STORED_SERVICE* ons)
{
#if 0
    USHORT                  slot_index      =   0;
#endif
    USHORT                  max_services    =   0;
    STATUS                  status          =   OK;
    DELIVERY_TYPE           delivery_type   =   DELIVERY_TYPE_SATELLITE;

    max_services = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;

#if 0
    memset(ons->service_info, 0,
        sizeof(STORED_SERVICE_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED);

    /* Creating the links to slots in the Cache*/
    for(slot_index=0; slot_index < max_services; slot_index++)
    {
        ons->service_info[slot_index].pseudo_ch_number =
                                             INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
        ons->service_info[slot_index].flag_delivery_type = DELIVERY_TYPE_INVALID;
        ons->service_info[slot_index].prev_service = slot_index - 1;
        ons->service_info[slot_index].next_service = slot_index + 1;
    }

    /* Terminating the Cache at Head and Tail of the service list*/
    ons->service_info[0].prev_service = INVALID_ONS_SERVICE_INDEX;
    ons->service_info[max_services - 1].next_service = INVALID_ONS_SERVICE_INDEX;
#endif

    /* Build Header */
    ons->header->first_service_slot = INVALID_ONS_SERVICE_INDEX;
    ons->header->last_used_slot     = INVALID_ONS_SERVICE_INDEX;
    ons->header->last_free_slot     = max_services - 1;
    ons->header->num_services_stored = 0;
    ons->header->bat_verion = 0;
    /* Do not Initialise the content_tag & modifed_time of service info header */

    /* Initialize the Delivery Cache if allocated */
    while (delivery_type < DELIVERY_TYPE_MAX)
    {
        ResetNumStoredServiceCounter(ons, delivery_type);
        RemoveDeliveryList(ons, delivery_type,
            MASK_REMOVE_DELIVERY_FOUND_IN_SERVICE_SCAN);
        delivery_type++;
    }
    return status;
}

#if 0
/* Static functions Moved from Onsim */

static void CreateFilteredList(STORED_SERVICE *ons,
    SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *srv_filter)
{
    STORED_SERVICE_INFO* stored_service = NULL;

    USHORT filtered_svc_count = 0;
    USHORT cache_index = 0;
    USHORT max_services = 0;
    USHORT count = 0;

    UBYTE free_ca_mode = 0;
    BOOLEAN add_to_filtered_list = FALSE;

    cache_index = ons->header->first_service_slot;
    max_services = ons->header->num_services_stored;

    for (count = 0, filtered_svc_count = 0; count < max_services; count++)
    {
        stored_service = &ons->service_info[cache_index];
        add_to_filtered_list = ProcessServiceType(srv_filter->serv_type_mask,
            stored_service);

        if (add_to_filtered_list == TRUE)
        {
            if ((srv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_CA_TYPE) ==
                DVB_SERVICE_FILTER_MASK_CA_TYPE)
            {
                free_ca_mode = (ons->service_info[cache_index].flag_delivery_type
                    & STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK);
                free_ca_mode = (free_ca_mode == 0)? CA_TYPE_FTA : CA_TYPE_SCRAMBLED;

                add_to_filtered_list = SDBMHELPERS_ProcessServiceCAType(
                    srv_filter->ca_type_mask, free_ca_mode);
            }
        }

        if (add_to_filtered_list == TRUE)
        {
#ifdef FEATURE_SATELLITE_SUPPORT
            if ((srv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE)
                == DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE)
            {
                add_to_filtered_list = ProcessSateliteId(ons, cache_index,
                                        srv_filter);
            }
#endif /* FEATURE_SATELLITE_SUPPORT */
        }

        if (add_to_filtered_list == TRUE)
        {
            if ((srv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_STRING_TYPE)
                == DVB_SERVICE_FILTER_MASK_STRING_TYPE)
            {
                add_to_filtered_list = SDBMHELPERS_ProcessSearchString(
                    stored_service->serv_name,
                    EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME,
                    srv_filter->search_string,
                    srv_filter->string_search_criteria);
            }
        }
        if (add_to_filtered_list == TRUE)
        {
            if ((srv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
                == DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY )
            {
                if(0 != srv_filter->service_genre_info.genre_list_size)
                {
                    add_to_filtered_list = ProcessServiceGenre(ons,
                        cache_index, &(srv_filter->service_genre_info));
                    DBS_LOG_INFO3(("CreateFilteredList: ProcessServiceGenre: "
                        "is_add_to_list[%d]", add_to_filtered_list));
                }
            }
        }


        if (add_to_filtered_list == TRUE)
        {
            if ((srv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
                == DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
            {
                add_to_filtered_list = ProcessDeliveryType(ons, cache_index,
                    srv_filter->delivery_type_mask);
            }
        }

        if (add_to_filtered_list == TRUE)
        {

        if (EPG_SERVICE_LIST_SUB_TYPE_NONE == srv_filter->list_sub_type)
        {
            srv_filter->list_sub_type = EPG_SERVICE_LIST_SUB_TYPE_VALID;
        }

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            if (((srv_filter->list_sub_type != EPG_SERVICE_LIST_SUB_TYPE_VALID)||
                (IsServiceAvailable(ons, cache_index) == TRUE)) &&
                (SDBMHELPERS_IsHiddenChannel(stored_service->pseudo_ch_number) == FALSE))
#else
            if (SDBMHELPERS_IsHiddenChannel(stored_service->pseudo_ch_number) == FALSE)
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
            {
                filtered_list->cache_index[filtered_svc_count++] = cache_index;
            }
        }

        /* Traverse to the next service in the Service Cache list. */
        cache_index = stored_service->next_service;
    }

    filtered_list->num_services = filtered_svc_count;
}

static BOOLEAN ProcessServiceType(ULONG filter_serv_type_mask,
    STORED_SERVICE_INFO* stored_service)
{
    BOOLEAN is_match = FALSE;
    ULONG stored_svc_type_mask = SERV_TYPE_MASK_UNKNOWN;

    stored_svc_type_mask = SDBMHELPERS_ServTypeMaskFromServType(
                                stored_service->serv_type);

    /* Add current slot number to filter_array if the service type matches*/
    if ((filter_serv_type_mask & stored_svc_type_mask) == stored_svc_type_mask)
    {
        is_match = TRUE;
    }
    return is_match;
}

#ifdef FEATURE_SATELLITE_SUPPORT
/* Process the SateliteId based on the Service Filter */
static BOOLEAN ProcessSateliteId(STORED_SERVICE *ons, USHORT slot,
    EPG_SERVICE_LIST_FILTER *srv_filter)
{
    BOOLEAN is_match = FALSE;
    STATUS status = ERROR;
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};
    USHORT nw_id_indx = 0;
    BOOLEAN nw_id_match = FALSE;

    status = ONSUTIL_GetStoredServiceAtSlot(ons, slot, &svc_comp);
    if ((svc_comp.delivery_info.type == DELIVERY_TYPE_SATELLITE) && (status == OK))
    {
        for (nw_id_indx = 0;
            nw_id_indx < (USHORT)srv_filter->nw_id_info.nw_id_list_size;
            nw_id_indx++)
        {
            if (svc_comp.delivery_info.delivery.sat.satellite_id ==
                (UBYTE)srv_filter->nw_id_info.nw_id_list[nw_id_indx])
            {
                nw_id_match = TRUE;
                break;
            }
        }
        if (((TRUE == nw_id_match) && (TRUE == srv_filter->nw_id_info.include_flag)) ||
            ((FALSE == nw_id_match) && (FALSE == srv_filter->nw_id_info.include_flag)))
        {
            is_match = TRUE;
        }
    }

    return is_match;
}
#endif /* FEATURE_SATELLITE_SUPPORT */

/* Process the delivery type based on the delivery_type_mask filter */
static BOOLEAN ProcessDeliveryType(STORED_SERVICE *ons, USHORT slot_num,
    ULONG delivery_type_mask)
{
    STATUS status = ERROR;
    BOOLEAN is_match = FALSE;
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    status = GetEPGServiceInfoByIndex(ons, &epg_serv_info, slot_num);

    if (status == OK)
    {
        if (((UBYTE)delivery_type_mask & SERVICE_DELIVERY_TYPE_TERRESTRIAL)
            == (SERVICE_DELIVERY_TYPE_TERRESTRIAL))
        {
            if (((SERVICE_DELIVERY_TYPE_TERRESTRIAL &
                    epg_serv_info.hybrid_serv_info.delivery_type)
                        == epg_serv_info.hybrid_serv_info.delivery_type) ||
                ((SERVICE_DELIVERY_TYPE_TERRESTRIAL2 &
                    epg_serv_info.hybrid_serv_info.delivery_type)
                        == epg_serv_info.hybrid_serv_info.delivery_type))
            {
                is_match = TRUE;
            }
        }
        else if (((UBYTE)delivery_type_mask &
                    epg_serv_info.hybrid_serv_info.delivery_type)
                        == epg_serv_info.hybrid_serv_info.delivery_type)
        {
            is_match = TRUE;
        }
    }

    return is_match;
}

static BOOLEAN ProcessServiceGenre(STORED_SERVICE *ons, USHORT slot,
    DVB_SERVICE_GENRE_INFO *service_genre_info)
{
    STATUS  status              = ERROR;
    UBYTE   genre_cnt           = 0;
    UBYTE   filter_genre_cnt    = 0;
    BOOLEAN is_match            = FALSE;
    ONS_SERVICE_INFO epg_svc_info = {{{0}}};
    DVB_SERVICE_GENRE_INFO *stored_genre_info = NULL;

    if (slot >= EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        return is_match;
    }

    status = GetEPGServiceAtSlot(ons, slot, &epg_svc_info);
    if (status == OK)
    {
        stored_genre_info = &epg_svc_info.epg_svc_info.service_genre;
        if (NULL != service_genre_info)
        {
            for (genre_cnt = 0; (genre_cnt < stored_genre_info->genre_list_size)
                && (FALSE == is_match); genre_cnt++)
            {
                for (filter_genre_cnt = 0;
                    (filter_genre_cnt < service_genre_info->genre_list_size) &&
                        (FALSE == is_match);
                    filter_genre_cnt++)
                {
                    if (stored_genre_info->genre_list[genre_cnt] ==
                        service_genre_info->genre_list[filter_genre_cnt])
                    {
                        is_match = TRUE;
                        DBS_LOG_INFO3(("ProcessServiceGenre() Service Found"));
                    }
                }
            }
            if (TRUE == service_genre_info->exclude)
            {
                is_match = !is_match;
            }
        }
        else
        {
            DBS_LOG_ERROR(("ProcessServiceGenre() <Invalid param> "
                "service_genre_info is NULL"));
        }
    }
    else
    {
        DBS_LOG_ERROR(("ProcessServiceGenre() status[%d]", status));
    }
    return is_match;
}
#endif

/* CR:ULive01289264: Extending support to register given delivery informations
 * along with ON STORED deliveries which are stored in flash during other
 * network scan.
 *
 * Usage Description:
 * del_info_param = NULL -> Considered as ON STORED deliveries registration.Caller
 *                          must pass this param as NULL if ON STORE module is
 *                          to be used.
 *
 * del_info_param != NULL -> Application provided deliveries registration instead
 *                           of ON Stored deliveries. Caller must pass valid
 *                           delivery info.
 */
static STATUS RegisterOtherNetworkNITInfo(STORED_SERVICE* ons,
    DELIVERY_INFO_PARAM *del_info_param)
{
    static UBYTE f_nit_o_version =  0;

    STATUS status = ERROR;
    USHORT cur_ts_index = 0;
    USHORT num_of_ts = 0;
    USHORT num_of_ts_per_section = 0;
    USHORT max_section_index = 0;
    UBYTE *nit_data = NULL;
    UBYTE nit_o_section_num = 0;
    DELIVERY_INFO *delivery_info_base_addr = NULL;

    DBS_DECLARE_FUNCTION("RegisterOtherNetworkNITInfo");
    DBS_LOG_FN_ENTRY();

    /* If del_info_param is NULL, then get total no of delivery count from
       ON Stored deliveries.*/
    if (del_info_param == NULL)
    {
        num_of_ts = GetOnStoredTotalDeliveryCount(ons);
    }
    else
    {
        num_of_ts = del_info_param->delivery_info_count;
    }

    DBS_LOG_INFO3(("RegisterOtherNetworkNITInfo: num_of_ts[%d]", num_of_ts));

    if (num_of_ts > 0)
    {
        /* Update the NIT OTHER network Table verion */
        f_nit_o_version = (f_nit_o_version + 1) & 0x1F;

        /* Reset the count */
        if (f_nit_o_version == 0)
        {
            f_nit_o_version = 1;
        }

        /* Count the number of possible sections for the available TS. Get the count
           and change it to index. This should the highest section number possible.
           In case of 2 sections, this should be 1
           In case of 1 section, this should be 0
        */
        max_section_index = num_of_ts / MAX_TS_PER_NIT_SECTION;
        max_section_index += ((num_of_ts % MAX_TS_PER_NIT_SECTION)? (1) : (0)) - 1;
        DBS_LOG_INFO3(("RegisterOtherNetworkNITInfo: Total number of sections "
            "need to be registerd[%d]", max_section_index + 1));

        /* Current section number */
        nit_o_section_num = 0;

        nit_data = (UBYTE *)DP_Malloc(MAX_NIT_O_LEN);

        if (nit_data != NULL)
        {
            while (cur_ts_index < num_of_ts)
            {
                memset(nit_data, 0, MAX_NIT_O_LEN);
                if (nit_o_section_num == max_section_index)
                {
                    num_of_ts_per_section = num_of_ts - cur_ts_index;
                }
                else
                {
                    num_of_ts_per_section = MAX_TS_PER_NIT_SECTION;
                }

                if (del_info_param != NULL)
                {
                    delivery_info_base_addr =
                        &(del_info_param->delivery_info[cur_ts_index]);
                }
                CreateNITOtherBuffer(ons, delivery_info_base_addr, nit_data,
                    num_of_ts_per_section, f_nit_o_version, nit_o_section_num,
                    max_section_index);

                DBS_LOG_INFO3(("RegisterOtherNetworkNITInfo: NIT section number "
                    "[%d] is registered", nit_o_section_num));

                status = APIRegisterSupplementarySection (nit_data);
                DBS_LOG_INFO3(("RegisterOtherNetworkNITInfo: "
                    "APIRegisterSupplementarySection: Output: status[%d]", status));
                if (status != OK)
                {
                    DBS_LOG_ERROR(("RegisterOtherNetworkNITInfo: "
                        "APIRegisterSupplementarySection FAILED!!"));
                    break;
                }
                cur_ts_index += MAX_TS_PER_NIT_SECTION;

                nit_o_section_num++;
            }
            DP_Free(nit_data);
        }
        else
        {
            DBS_LOG_ERROR(("RegisterOtherNetworkNITInfo: "
                "Unable to alloate memory of size[%d]", MAX_NIT_O_LEN));
        }
    }

    DBS_LOG_INFO3(("RegisterOtherNetworkNITInfo: Return status[%u]", status));

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static void InitEmptyNitBuffer(UBYTE* nit_data)
{
    USHORT  byte_index                  = 0;
    UBYTE   bit_index                   = 7;

    AddNitHeaderToBuffer(nit_data, &byte_index, &bit_index);
    /* Section Length */
    AddBitsToBuffer (nit_data, &byte_index, &bit_index, 12, 0x00000006);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index, 16,
        CLIENT_NIT_OTHER_NETWORK_ID);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index, 32, 0x00000000);
}

static STATUS AddNitHeaderToBuffer(UBYTE *buffer, USHORT *byte_index,
    UBYTE *bit_index)
{
    STATUS  status      = OK;

    *byte_index = 0 ;
    *bit_index  = 7 ;

    AddBitsToBuffer (buffer, byte_index, bit_index,   8, 0x00000041);
    AddBitsToBuffer (buffer, byte_index, bit_index,   1, 0x00000001);
    AddBitsToBuffer (buffer, byte_index, bit_index,   1, 0x00000001);
    AddBitsToBuffer (buffer, byte_index, bit_index,   2, 0x00000003);

    return status;
}

/* Inserts bits extracting from the given value */
static void AddBitsToBuffer (UBYTE *buffer, USHORT *byte_index, UBYTE *bit_index,
    UBYTE no_bits, ULONG value)
{
    uint32_t value_mask = 0U;
    UBYTE onsim_index = 0U;

    /* The given pointers are assumed to be valid */
    value_mask = 1 << (no_bits - 1);

    for (onsim_index = 0; onsim_index < no_bits; onsim_index++)
    {
        if (value & value_mask)
        {
            buffer[(*byte_index)] |= (1 << (*bit_index));
        }

        /* Check next bit */
        value_mask = value_mask >> 1;

        if (*bit_index == 0)
        {
            /* Start from most significant bit in the next bit */
            *bit_index = 7;
            *byte_index = *byte_index + 1;
        }
        else
        {
            /* Position the bit index to point to insert next bit */
            *bit_index = *bit_index - 1;
        }
    }
}

static void AddAdditionalDescriptor(STORED_SERVICE *ons, UBYTE *nit_data,
    USHORT *byte_index, UBYTE *bit_index,
    DELIVERY_DESC* delivery_desc, USHORT card_region_id,
    ULONG *ts_desc_len)
{
#ifdef FEATURE_SATELLITE_SUPPORT
    ULONG  mod = 0;
    BOOLEAN     nds_dvb_s2_modulation = FALSE;
    USHORT delivery_region_id = 0;
    USHORT default_region_id = 0;
#endif /* FEATURE_SATELLITE_SUPPORT */
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    ULONG freq[EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES] = {0};
    USHORT freq_count = EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES;
    USHORT freq_index = 0;
    USHORT descriptor_len = 0;
#endif

    DBS_DECLARE_FUNCTION("AddAdditionalDescriptor");
    DBS_LOG_FN_ENTRY();

    switch (delivery_desc->tag)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        /* Put DMV(NDS) DVB-S or DVB-S2 Secodary descrptor */
        case SATELLITE_DELIVERY_TAG:
        {
            delivery_region_id = CLIENT_MDUDefaultSateliteDeliveryRegionID();
            nds_dvb_s2_modulation = CLIENT_NDSHybridModulaionForDVBS2Enabled();
            default_region_id = CLIENT_DefaultRegionId();
            mod = delivery_desc->network.satellite.modulation;

            if(MODULATION_SYSTEM(mod) == DVB_SYSTEM_DVB_S)
            {
                AddBitsToBuffer (nit_data, byte_index, bit_index,  8,
                    DMV_SAT_DELIVERY_SYSTEM);
            }
            else
            {
                AddBitsToBuffer (nit_data, byte_index, bit_index,  8,
                    DMV_S2_SAT_DELIVERY_SYSTEM);
            }

            AddBitsToBuffer (nit_data, byte_index, bit_index,  8,
                DMV_DELIVERY_DESCRIPTOR_SIZE);
            AddBitsToBuffer (nit_data, byte_index, bit_index, 32,
                delivery_desc->network.satellite.frequency);
            AddBitsToBuffer (nit_data, byte_index, bit_index, 16,
                delivery_desc->network.satellite.orbital_position);
            AddBitsToBuffer (nit_data, byte_index, bit_index,  1,
                delivery_desc->network.satellite.west_east_flag);
            AddBitsToBuffer (nit_data, byte_index, bit_index,  2,
                delivery_desc->network.satellite.polarisation);

            if(nds_dvb_s2_modulation == FALSE)
            {
                AddBitsToBuffer (nit_data, byte_index, bit_index,  5, mod);
            }
            else
            {
                AddBitsToBuffer (nit_data, byte_index, bit_index,  2,
                    ((mod>>3)&0x03));
                AddBitsToBuffer (nit_data, byte_index, bit_index,  1, 0x01);
                AddBitsToBuffer (nit_data, byte_index, bit_index,  2,
                    (mod & 0x03));
            }

            AddBitsToBuffer (nit_data, byte_index, bit_index, 28,
                delivery_desc->network.satellite.symbol_rate);
            AddBitsToBuffer (nit_data, byte_index, bit_index,  4,
                delivery_desc->network.satellite.FEC_inner);

            /* Regional Broadcaser flag informaion */
            if((card_region_id != default_region_id) && (card_region_id > 0))
            {
                /*Need to set with Core (2^card_region_id)*/
                AddBitsToBuffer (nit_data, byte_index, bit_index,  16,
                    (1 << card_region_id));
            }
            else
            {
                AddBitsToBuffer (nit_data, byte_index, bit_index,  16,
                    delivery_region_id);
            }
            *ts_desc_len += DESCRIPTOR_HEADER_SIZE + DMV_DELIVERY_DESCRIPTOR_SIZE;
            break;
        }
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
        case TERRESTRIAL_DELIVERY_TAG:
        {
            DeliveryIteratorGetAlternateFreqList(ons, freq, &freq_count);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 8,
                FREQUENCY_LIST_DESCRIPTOR_TAG);
            descriptor_len = 1 + (freq_count * FREQ_SIZE_IN_BYTES);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 8, descriptor_len);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 6, 0); /* reserved */
            AddBitsToBuffer(nit_data, byte_index, bit_index, 2, CODING_TYPE_TERRESTRIAL);
            CONTENT_DBG((" Frequency List Descriptor"));
            for (freq_index = 0; freq_index < freq_count; freq_index++)
            {
                CONTENT_DBG(("   %d : %d", freq_index + 1, freq[freq_index]));
                AddBitsToBuffer(nit_data, byte_index, bit_index, 32, freq[freq_index]);
            }
            *ts_desc_len += DESCRIPTOR_HEADER_SIZE + descriptor_len;
            break;
        }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

        default:
            DBS_LOG_INFO3(("AddAdditionalDescriptor: Private Descriptor is "
                "not supported for tag[%d]", delivery_desc->tag));
            break;
    }

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static void CreateNITOtherBuffer(STORED_SERVICE* ons, DELIVERY_INFO *delivery_info,
    UBYTE* nit_data, USHORT num_of_ts, UBYTE nit_o_version, UBYTE nit_o_cur_section,
    UBYTE max_section_index)
{
    USHORT          byte_index                  =   0;
    UBYTE           bit_index                   =   7;
    USHORT          ts_desc_len_byte_index      =   0;
    UBYTE           ts_desc_len_bit_index       =   0;
    USHORT          ts_index                    =   0;
    ULONG           transport_descriptor_len    =   0;
    ULONG           transport_stream_loop_len   =   0;
    USHORT          ts_id = 0, network_id       =   0;
    DELIVERY_DESC   delivery_desc               =   {0};
    STATUS          status                      =   ERROR;
    USHORT          card_region_id              =   0;
    BOOLEAN         is_add_desc                 =   FALSE;
    BOOLEAN         is_pri_specifier            =   FALSE;

    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   8, 0x00000041);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   1, 0x00000001);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   1, 0x00000001);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   2, 0x00000003);

    /* Adding zero to advance the byte and bit indices to point to correct location */
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,  12, 0x0000);

    AddBitsToBuffer (nit_data, &byte_index, &bit_index,  16,
        CLIENT_NIT_OTHER_NETWORK_ID);

    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   2, 0x00000003);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   5, nit_o_version);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   1, 0x00000001);

    /* Section Number */
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   8, nit_o_cur_section);

    /* Last Section Number - Section with the highest number */
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   8, max_section_index);

    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   4, 0x0000000F);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,  12, 0x00000000);
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,   4, 0x0000000F);

    /* Adding zero to advance the byte and bit indices to point to correct location */
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,  12, 0x0000);

    status = GetNextDeliveryInformation(ons, delivery_info,ts_index, &ts_id,
                &network_id, &delivery_desc);

    while ((OK == status) && (ts_index < num_of_ts))
    {
        CONTENT_DBG(("CreateNITOtherBuffer: index = %d ts = %d network = %d ",
            ts_index, ts_id, network_id));

        AddBitsToBuffer (nit_data, &byte_index, &bit_index, 16, ts_id);
        AddBitsToBuffer (nit_data, &byte_index, &bit_index, 16, network_id);
        AddBitsToBuffer (nit_data, &byte_index, &bit_index,  4, 0x0000000F);

        /* Calculate transport descriptor length */
        transport_descriptor_len = DESCRIPTOR_HEADER_SIZE;
        /* Store the byte & bit index of the ts descriptor length */
        ts_desc_len_byte_index = byte_index;
        ts_desc_len_bit_index = bit_index;
        /* Add 0's for the ts descriptor length now, and after completion
           of addition descriptors, write the length
           NOTE: It is mandatory that we need to add all 0's to the else
           the parsing might go wrong */
        AddBitsToBuffer (nit_data, &byte_index, &bit_index, 12, 0x0);

        /* Add the deliver descriptor */
        AddDeliveryDescriptor(ons, nit_data, &byte_index, &bit_index, &delivery_desc,
            &transport_descriptor_len);

        is_add_desc = IsAdditionalDescriptorNeeded(ons, &delivery_desc,
            &card_region_id, &is_pri_specifier);

        if ((is_add_desc == TRUE) && (is_pri_specifier == TRUE))
        {
            /* Put Private data specifier Descriptor value 0x5F and data (0x00006001)*/
            AddPrivateSpecifierDescriptor(nit_data, &byte_index, &bit_index,
                &delivery_desc, &transport_descriptor_len);
        }
        if (is_add_desc == TRUE)
        {
            /* Add additional descriptor */
            AddAdditionalDescriptor(ons, nit_data, &byte_index, &bit_index,
                &delivery_desc, card_region_id, &transport_descriptor_len);
        }
        /* If the additional descriptor is added, ts descriptor length
           will be increased, so after adding all the private descriptors
           write the ts descriptor length */
        AddBitsToBuffer (nit_data, &ts_desc_len_byte_index, &ts_desc_len_bit_index,
            12, transport_descriptor_len);

        transport_stream_loop_len +=
            (transport_descriptor_len + TRANSPORT_STREM_HEADER_SIZE);

        ts_index++;
        status = GetNextDeliveryInformation(ons, delivery_info,ts_index, &ts_id,
                    &network_id, &delivery_desc);

        if (ts_index == num_of_ts)
            break;
    }

    /* CRC */
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,  32, 0x00000000);

    /* Update transport stream loop length in appropriate place */
    byte_index = NIT_O_TS_LOOP_LEN_BYTE_INDEX;
    bit_index = NIT_O_TS_LOOP_LEN_BIT_INDEX;
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,  12,
        transport_stream_loop_len);

    /* Update Section size in appropriate place */
    byte_index = NIT_O_SECTION_LEN_BYTE_INDEX;
    bit_index = NIT_O_SECTION_LEN_BIT_INDEX;
    AddBitsToBuffer (nit_data, &byte_index, &bit_index,  12,
        (NIT_O_SECTION_HEADER_SIZE + transport_stream_loop_len + NIT_O_SECTION_CRC_SIZE));
}

static void AddPrivateSpecifierDescriptor(UBYTE *nit_data,
    USHORT *byte_index, UBYTE *bit_index,
    DELIVERY_DESC* delivery_desc, ULONG *ts_desc_len)
{
    AddBitsToBuffer(nit_data, byte_index, bit_index,  8,
        NDS_SYSTEM_PRIVATE_DESRIPTOR);
    AddBitsToBuffer(nit_data, byte_index, bit_index,  8,
        NDS_SYSTEM_PRIVATE_DESRIPTOR_LENGTH);
    AddBitsToBuffer(nit_data, byte_index, bit_index,  32, 0x00006001);
    *ts_desc_len += DESCRIPTOR_HEADER_SIZE + NDS_SYSTEM_PRIVATE_DESRIPTOR_LENGTH;
}

static BOOLEAN IsAdditionalDescriptorNeeded(STORED_SERVICE *ons,
    DELIVERY_DESC* delivery_desc, USHORT *card_region_id,
    BOOLEAN *is_pri_specifier)
{
    BOOLEAN                 is_private_desc_needed          =   FALSE;
#ifdef FEATURE_SATELLITE_SUPPORT
    BOOLEAN                 mdu_supported                   =   FALSE;
    BOOLEAN                 region_id_from_card_supported   =   FALSE;
    USHORT                  default_region_id               =   0;
    NVRAM_GENERAL_SETTINGS  nvram_general_setting_data      =   {0};
#endif /* FEATURE_SATELLITE_SUPPORT */

    switch (delivery_desc->tag)
    {
        case SATELLITE_DELIVERY_TAG:
        {
#ifdef FEATURE_SATELLITE_SUPPORT
            default_region_id = CLIENT_DefaultRegionId();
            region_id_from_card_supported = CLIENT_IsRegionIdFromCardSupported();

            if (region_id_from_card_supported == TRUE)
            {
                STORAGE_API_GetGeneralSettings(&nvram_general_setting_data);
                *card_region_id = nvram_general_setting_data.region_id;
            }
            mdu_supported = CLIENT_MDUSateliteDeliveryForFTAEnabled();
            if ((mdu_supported == TRUE) ||
                ((*card_region_id != default_region_id) && (*card_region_id > 0)))
            {
                is_private_desc_needed = TRUE;
                *is_pri_specifier = TRUE;
            }
#endif /* FEATURE_SATELLITE_SUPPORT */
            break;
        }

        case TERRESTRIAL_DELIVERY_TAG:
        {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            is_private_desc_needed = DeliveryIteratorIsAlternateFreqPresent(ons);
            *is_pri_specifier = FALSE;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            break;
        }

        default:
            break;
    }

    return is_private_desc_needed;
}

static void AddDeliveryDescriptor(STORED_SERVICE *ons, UBYTE *nit_data,
    USHORT *byte_index, UBYTE *bit_index,
    DELIVERY_DESC* delivery_desc, ULONG *ts_desc_len)
{
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    BOOLEAN is_alternate_freq_present = FALSE;
    UBYTE     freq_loop_length = 0;
#endif
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    ULONG    freq[EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES] = {0};
    USHORT  freq_count = EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES;
    USHORT  freq_index = 0;
    UBYTE    t2_del_desc_size = T2_DELIVERY_DESCRIPTOR_SIZE;
    UBYTE    isdbt_del_desc_size = ISDBT_DELIVERY_DESCRIPTOR_SIZE;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

    switch (delivery_desc->tag)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case SATELLITE_DELIVERY_TAG:
        {
            CONTENT_DBG(("              Satellite = [0x%x,0x%x,0x%x,0x%x,%d,%d,%d]",
                delivery_desc->network.satellite.frequency,
                delivery_desc->network.satellite.symbol_rate,
                delivery_desc->network.satellite.orbital_position,
                delivery_desc->network.satellite.modulation,
                delivery_desc->network.satellite.FEC_inner,
                delivery_desc->network.satellite.west_east_flag,
                delivery_desc->network.satellite.polarisation));
            AddBitsToBuffer(nit_data, byte_index, bit_index,  8, SAT_DELIVERY_SYSTEM);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  8,
                DELIVERY_DESCRIPTOR_SIZE);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 32,
                delivery_desc->network.satellite.frequency);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 16,
                delivery_desc->network.satellite.orbital_position);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  1,
                delivery_desc->network.satellite.west_east_flag);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  2,
                delivery_desc->network.satellite.polarisation);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  5,
                delivery_desc->network.satellite.modulation);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 28,
                delivery_desc->network.satellite.symbol_rate);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  4,
                delivery_desc->network.satellite.FEC_inner);

            *ts_desc_len += DELIVERY_DESCRIPTOR_SIZE;
            break;
        }
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case CABLE_DELIVERY_TAG:
        {
            CONTENT_DBG(("              Cable = [0x%x,0x%x,0x%x,0x%x,%d]",
                delivery_desc->network.cable.frequency,
                delivery_desc->network.cable.symbol_rate,
                delivery_desc->network.cable.FEC_inner,
                delivery_desc->network.cable.FEC_outer,
                delivery_desc->network.cable.modulation));
            AddBitsToBuffer(nit_data, byte_index, bit_index,  8,
                CABLE_DELIVERY_SYSTEM);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  8,
                DELIVERY_DESCRIPTOR_SIZE);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 32,
                delivery_desc->network.cable.frequency);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 12, 0x00000FFF);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  4,
                delivery_desc->network.cable.FEC_outer);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  8,
                delivery_desc->network.cable.modulation);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 28,
                delivery_desc->network.cable.symbol_rate);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  4,
                delivery_desc->network.cable.FEC_inner);
            *ts_desc_len += DELIVERY_DESCRIPTOR_SIZE;
            break;
        }
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case TERRESTRIAL_DELIVERY_TAG:
        {
            CONTENT_DBG(("              Terrestrial = [%d,0x%x,0x%x,0x%x,%d,%d,%d,%d,%d]",
                delivery_desc->network.terrestrial.frequency,
                delivery_desc->network.terrestrial.bandwidth,
                delivery_desc->network.terrestrial.hierarchy_info,
                delivery_desc->network.terrestrial.code_rate_lo,
                delivery_desc->network.terrestrial.code_rate_hi,
                delivery_desc->network.terrestrial.constellation,
                delivery_desc->network.terrestrial.guard_interval,
                delivery_desc->network.terrestrial.transmission_mode,
                delivery_desc->network.terrestrial.other_frequency_flag));
            AddBitsToBuffer(nit_data, byte_index, bit_index,  8,
                TERRESTRIAL_DELIVERY_SYSTEM);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  8,
                DELIVERY_DESCRIPTOR_SIZE);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 32,
                delivery_desc->network.terrestrial.frequency);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  3,
                delivery_desc->network.terrestrial.bandwidth);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  1, 0); /* priority */
            AddBitsToBuffer(nit_data, byte_index, bit_index,  1, 0); /* time slicing indicator */
            AddBitsToBuffer(nit_data, byte_index, bit_index,  1, 0); /* MPE FEC Indicator */
            AddBitsToBuffer(nit_data, byte_index, bit_index,  2, 0); /* future use */
            AddBitsToBuffer(nit_data, byte_index, bit_index,  2,
                delivery_desc->network.terrestrial.constellation);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  3,
                delivery_desc->network.terrestrial.hierarchy_info);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  3,
                delivery_desc->network.terrestrial.code_rate_hi);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  3,
                delivery_desc->network.terrestrial.code_rate_lo);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  2,
                delivery_desc->network.terrestrial.guard_interval);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  2,
                delivery_desc->network.terrestrial.transmission_mode);
            AddBitsToBuffer(nit_data, byte_index, bit_index,  1,
                delivery_desc->network.terrestrial.other_frequency_flag);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 32, 0xffffffff);

            *ts_desc_len += DELIVERY_DESCRIPTOR_SIZE;
            break;
        }

        case T2_TERRESTRIAL_DELIVERY_TAG:
        {
            CONTENT_DBG(("              Terrestrial 2 = [%d,0x%x,%d,%d,%d,%d,%d]",
                delivery_desc->network.t2_terrestrial.frequency,
                delivery_desc->network.t2_terrestrial.bandwidth,
                delivery_desc->network.t2_terrestrial.plp_id,
                delivery_desc->network.t2_terrestrial.siso_miso,
                delivery_desc->network.t2_terrestrial.guard_interval,
                delivery_desc->network.t2_terrestrial.transmission_mode,
                delivery_desc->network.t2_terrestrial.other_frequency_flag));

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            is_alternate_freq_present =
                DeliveryIteratorIsAlternateFreqPresent(ons);

            if(is_alternate_freq_present == TRUE)
            {
                DeliveryIteratorGetAlternateFreqList(ons, freq, &freq_count);
                /*freq_loop_length is calculated as below
                no of frequencies * (4 Bytes(frequency) + 2 Bytes(Cell ID) +
                1 Byte(subcell_info_loop_length))*/
                freq_loop_length = (freq_count * T2_FREQ_LOOP_LENGTH_IN_BYTES);
                t2_del_desc_size += freq_loop_length;
            }
            /*Only one center_frequency is present, so add 7 bytes to the del_desc_size
            4 Bytes(frequency) + 2 Bytes(Cell ID) + 1 Byte(subcell_info_loop_length)*/
            else
#endif
            {
                freq_count = 1;
                freq[0] = delivery_desc->network.t2_terrestrial.frequency;
                t2_del_desc_size += T2_FREQ_LOOP_LENGTH_IN_BYTES;
            }

            /*descriptor_tag*/
            AddBitsToBuffer(nit_data, byte_index, bit_index, 8, EXTENSION_DESCRIPTOR_TAG);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 8, t2_del_desc_size);
            /*descriptor_tag_extension*/
            AddBitsToBuffer(nit_data, byte_index, bit_index, 8, T2_DELIVERY_EXTENDED_TAG);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 8,
                delivery_desc->network.t2_terrestrial.plp_id);

            /*T2_system_id*/
            AddBitsToBuffer(nit_data, byte_index, bit_index, 16, DVBT2_SYSTEM_ID_INVALID);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 2,
                delivery_desc->network.t2_terrestrial.siso_miso);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 4,
                delivery_desc->network.t2_terrestrial.bandwidth);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 2, 0); /* future use */
            AddBitsToBuffer(nit_data, byte_index, bit_index, 3,
                delivery_desc->network.t2_terrestrial.guard_interval);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 3,
                delivery_desc->network.t2_terrestrial.transmission_mode);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 1,
                delivery_desc->network.t2_terrestrial.other_frequency_flag);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 1, 0); /*tfs flag*/
            for(freq_index = 0; freq_index < freq_count; freq_index++)
            {
                AddBitsToBuffer(nit_data, byte_index, bit_index, 16, 0); /*cell id*/
                AddBitsToBuffer(nit_data, byte_index, bit_index, 32, freq[freq_index]);
                /*subcell_info_loop_length*/
                AddBitsToBuffer(nit_data, byte_index, bit_index,  8, 0);
            }

            *ts_desc_len += t2_del_desc_size;
            break;
        }

        case ISDBTb_DELIVERY_TAG:
        {
            CONTENT_DBG(("              ISDBT = [%d,%d,%d]",
                delivery_desc->network.isdb_tb_delivery.frequency,
                delivery_desc->network.isdb_tb_delivery.guard_interval,
                delivery_desc->network.isdb_tb_delivery.transmission_mode));

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            is_alternate_freq_present =
                DeliveryIteratorIsAlternateFreqPresent(ons);

            if(is_alternate_freq_present == TRUE)
            {
                DeliveryIteratorGetAlternateFreqList(ons, freq, &freq_count);
                freq_loop_length = (freq_count * ISDB_FREQ_SIZE_IN_BYTES);
                isdbt_del_desc_size += freq_loop_length;
            }
            /*Only one frequency is present, so add 4 bytes*/
            else
#endif
            {
                freq_count = 1;
                freq[0] = delivery_desc->network.isdb_tb_delivery.frequency;
                isdbt_del_desc_size += ISDB_FREQ_SIZE_IN_BYTES;
            }

            /*descriptor_tag*/
            AddBitsToBuffer(nit_data, byte_index, bit_index, 8,
                ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM);
            /*descriptor_length*/
            AddBitsToBuffer(nit_data, byte_index, bit_index, 8, isdbt_del_desc_size);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 12, 0); /*area_code*/
            AddBitsToBuffer(nit_data, byte_index, bit_index, 2,
                delivery_desc->network.isdb_tb_delivery.guard_interval);
            AddBitsToBuffer(nit_data, byte_index, bit_index, 2,
                delivery_desc->network.isdb_tb_delivery.transmission_mode);

            for(freq_index=0; freq_index < freq_count; freq_index++)
            {
                AddBitsToBuffer(nit_data, byte_index, bit_index, 16, (ISDBT_FREQ(freq[freq_index])));
            }
            *ts_desc_len += isdbt_del_desc_size;
            break;
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        default:
            break;
   }
}

#if 0
static STATUS EnableAllEITSchedule(STORED_SERVICE *ons)
{
    STATUS status = ERROR ;
    USHORT svc_index = 0;
    USHORT slot = INVALID_ONS_SERVICE_INDEX;
    STORED_SERVICE_COMPONENTS svc_comp;

    status = APICommenceScheduleOrder();
    if (status == OK)
    {
        slot = ons->header->first_service_slot;
        for (svc_index = 0; svc_index < ons->header->num_services_stored;
            svc_index++)
        {
            if (!(ons->service_info_map_table[slot].serv_status & ONS_SERV_EIT_ENABLED))
            {
                if (IsServiceAvailable(ons, slot) &&
                    !SDBMHELPERS_IsHiddenChannel(ons->service_info_map_table[slot].pseudo_ch))
                {
                    ONSUTIL_GetStoredServiceAtSlot(ons, slot, &svc_comp);
                    status = ScheduleInfoEnable(&svc_comp.srv_ref, TRUE);
                    ons->service_info_map_table[slot].serv_status =
                        ONS_SERV_EIT_ENABLED;
                }
             }
             slot = ons->service_info[slot].next_service;
        }
    }
    APIFinishScheduleOrder();

    return status;
}

static STATUS DisableAllEITSchedule(STORED_SERVICE *ons)
{
    STATUS status = ERROR;
    USHORT svc_index = 0;
    USHORT slot = INVALID_ONS_SERVICE_INDEX;
    STORED_SERVICE_COMPONENTS svc_comp;

    status = APICommenceScheduleOrder();
    if (status == OK)
    {
        slot = ons->header->first_service_slot;
        for (svc_index = 0; svc_index < ons->header->num_services_stored; svc_index++)
        {
            if (ons->service_info_map_table[slot].serv_status & ONS_SERV_EIT_ENABLED)
            {
                ONSUTIL_GetStoredServiceAtSlot(ons, slot, &svc_comp);
                status = ScheduleInfoEnable(&svc_comp.srv_ref, FALSE);
                ons->service_info_map_table[slot].serv_status &=
                    ((UBYTE)~ONS_SERV_EIT_ENABLED);
            }
            slot = ons->service_info[slot].next_service;
        }
    }
    APIFinishScheduleOrder();

    return status;
}

static STATUS ScheduleInfoEnable(SERVICE_REF *service, BOOLEAN enable)
{
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("ScheduleInfoEnable");
    DBS_LOG_FN_ENTRY();

    if (enable == TRUE)
    {
        status = APIEnableEitService(service, EIT_SCHED);
        DBS_LOG_INFO3(("ScheduleInfoEnable: ENABLE EIT[%d:%d:%d], status[%u]",
            service->service_id, service->transport_stream_id,
            service->original_network_id, status));
    }
    else
    {
        status = APIDisableEitService(service, EIT_SCHED);
        DBS_LOG_INFO3(("ScheduleInfoEnable: DISABLE EIT[%d:%d:%d], status[%u]",
            service->service_id, service->transport_stream_id,
            service->original_network_id, status));
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}
#endif

static void CalculateNumberOfBATServicesStored(STORED_SERVICE* ons)
{
#if 0
    USHORT              ons_svc_index = 0;
    USHORT              slot          = 0;

    f_num_of_bat_svc_stored = 0;
    slot = ons->header->first_service_slot;
    for (ons_svc_index = 0; ons_svc_index < ons->header->num_services_stored;
         ons_svc_index++)
    {
        if (ons->service_info[slot].pseudo_ch_number !=
            INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
        {
            f_num_of_bat_svc_stored++;
        }

        slot = ons->service_info[slot].next_service;
    }
#else
#if 0
    UBYTE sql_query[MAX_SERVICE_QUERY_SIZE] = 0;
    UBYTE *err_msg = NULL;

    sqlite3_exec();

    "SELECT COUNT(*) FROM SERVICE WHERE s_SystemFlags&"
        SYS_FLAG_FROM_INT_TO_STR(BIT_IN_3RD_PARTY_PERSIST_SERVICE)">0 AND "
        "s_SystemFlags&"SYS_FLAG_FROM_INT_TO_STR(BIT_SERVICE_IN_BAT)">0"
#endif
    f_num_of_bat_svc_stored = 0;
#endif
}

#if 0
static BOOLEAN IsReOrdingRequiredWithoutConsideringBATOrder(STORED_SERVICE* ons)
{
    BOOLEAN             required = FALSE;
    STATUS              status = ERROR;
    USHORT              bat_svc_index = 0;
    USHORT              ons_svc_index = 0;
    USHORT              slot          = 0;
    DVB_SERVICE_INFO    serv_info = {0};
    STORED_SERVICE_COMPONENTS   svc_comp  = {{0}};

    /* Query First */
    status = SDBMBATDB_GetDvbServiceInfoByIndex(&serv_info, bat_svc_index);
    while ((status == OK) && (required == FALSE))
    {
        slot = ons->header->first_service_slot;
        required = TRUE;

        for (ons_svc_index = 0; ons_svc_index < ons->header->num_services_stored;
            ons_svc_index++)
        {
            ONSUTIL_GetStoredServiceAtSlot(ons, slot, &svc_comp);
            if ((SDBMUTIL_CompareDVBServiceRef(&(serv_info.serv_ref), &svc_comp.srv_ref) == TRUE) &&
                (serv_info.pseudo_ch == ons->service_info[slot].pseudo_ch_number))
            {
                required = FALSE;
                break;
            }
            else
            {
                slot = ons->service_info[slot].next_service;
            }
        }
        bat_svc_index++;
        /* Query Next */
        status = SDBMBATDB_GetDvbServiceInfoByIndex(&serv_info, bat_svc_index);
    }

    /* This check is needed, if the number of BAT service is less than stored
     * and all BAT services matches exactly with stored
     */
    if ((required == FALSE) && (bat_svc_index < f_num_of_bat_svc_stored))
    {
        required = TRUE;
    }

    return required;
}

static BOOLEAN IsReOrdingRequiredConsideringBATOrder(STORED_SERVICE* ons)
{
    BOOLEAN             required = FALSE;
    STATUS              status = ERROR;
    USHORT              bat_svc_index = 0;
    USHORT              ons_svc_index = 0;
    DVB_SERVICE_INFO            serv_info = {0};
    STORED_SERVICE_COMPONENTS   svc_comp  = {{0}};

    /* Query First */
    status = SDBMBATDB_GetDvbServiceInfoByIndex(&serv_info, bat_svc_index);
    ons_svc_index = ons->header->first_service_slot;
    while (status == OK)
    {
        ONSUTIL_GetStoredServiceAtSlot(ons, ons_svc_index, &svc_comp);
        if ((SDBMUTIL_CompareDVBServiceRef(&(serv_info.serv_ref), &svc_comp.srv_ref) == TRUE) &&
            (serv_info.pseudo_ch == ons->service_info[ons_svc_index].pseudo_ch_number))
        {
            /* Query Next */
            ons_svc_index = ons->service_info[ons_svc_index].next_service;
            bat_svc_index++;
            status = SDBMBATDB_GetDvbServiceInfoByIndex(&serv_info, bat_svc_index);
        }
        else
        {
            required = TRUE;
            break;
        }
    }

    /* This check is needed, if the number of BAT service is less than stored
     * and all BAT services matches exactly with stored
     */
    if ((required == FALSE) && (status != OK) &&
        (ons_svc_index != INVALID_ONS_SERVICE_INDEX) &&
        (ons->service_info[ons_svc_index].pseudo_ch_number !=
            INVALID_ONS_PSUEDO_CHANNEL_NUMBER))
    {
        required = TRUE;
    }

    return required;
}

static BOOLEAN IsReOrdingRequired(STORED_SERVICE* ons)
{
    BOOLEAN required = FALSE;

    if (f_is_ONS_PCN_ordering_required == TRUE)
    {
        required = IsReOrdingRequiredWithoutConsideringBATOrder(ons);
    }
    else
    {
        required = IsReOrdingRequiredConsideringBATOrder(ons);
    }

    return required;
}
#endif

/* ----------------------------------PCN related static APIs-------------------*/
static void CheckNecessityOfONSPCNOrdering(void)
{
    STATUS status = ERROR;
    USHORT range_idx = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    DBS_DECLARE_FUNCTION("CheckNecessityOfONSPCNOrdering");
    DBS_LOG_FN_ENTRY();

    f_is_ONS_PCN_ordering_required = FALSE;
    do
    {
        status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
                    &pcn_range, &type);

        if (status == OK && pcn_range->valid_bit == TRUE)
        {
            DBS_LOG_INFO3(("CheckNecessityOfONSPCNOrdering() Start_PCN[%d], "
                "End_PCN[%d]", pcn_range->start_PCN, pcn_range->end_PCN));

            f_is_ONS_PCN_ordering_required = TRUE;
            break;
        }
    }while(status == OK);

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static void CreateONSPCNBitMapTable(STORED_SERVICE* ons)
{
#if 0
    USHORT svc_index  = 0;
    USHORT slot       = 0;
    USHORT max_stored_serv = 0;
    USHORT map_index = 0;

    max_stored_serv = ons->header->num_services_stored;
    slot = ons->header->first_service_slot;

    for (svc_index = 0; (svc_index < max_stored_serv); svc_index++)
    {
        if (ons->service_info[slot].pseudo_ch_number !=
                INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
        {
            if(TRUE == IsPCNInClientOrderingRange(
                        ons->service_info[slot].pseudo_ch_number, &map_index))
            {
                AddToPCNBitMapTable(ons, ons->service_info[slot].pseudo_ch_number,
                    map_index);
            }
        }
        slot = ons->service_info[slot].next_service;
    }
#endif
}

static void AllocateONSPCNBitMapTable(STORED_SERVICE* ons)
{
    STATUS status = ERROR;
    USHORT range_idx = 0;
    USHORT range = 0;
    USHORT bit_map_size = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    DBS_DECLARE_FUNCTION("AllocateONSPCNBitMapTable");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("AllocateONSPCNBitMapTable: Entry"));

    f_pcn_bit_map.listsize = GetRowCountOfPCNOrderingTable();

    if (f_pcn_bit_map.listsize)
    {
        f_pcn_bit_map.list = (PCN_BIT_MAP *)DP_Malloc(sizeof(*f_pcn_bit_map.list)
            * f_pcn_bit_map.listsize);

        if (f_pcn_bit_map.list)
        {
            DBS_LOG_INFO3(("AllocateONSPCNBitMapTable: PCN Ordering "
                "List Size[%d]", f_pcn_bit_map.listsize));

            for (range_idx = 0; range_idx < f_pcn_bit_map.listsize; range_idx++)
            {
                bit_map_size = 0;
                status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
                    &pcn_range, &type);

                if (!pcn_range->valid_bit)
                    continue;

                 /* Check for validity of PCN range */
                range = pcn_range->end_PCN - pcn_range->start_PCN + 1;
                if (pcn_range->end_PCN >= pcn_range->start_PCN)
                {
                    /* Get the number of row needed in PCN bit map */
                    bit_map_size = range/SIZEOF_COL;
                    if (0 != (range%SIZEOF_COL)) /* Get the modulo */
                    {
                        bit_map_size++; /* round off */
                    }
                }

                f_pcn_bit_map.list[range_idx].bit_map_size = bit_map_size;
                DBS_LOG_INFO3(("AllocateONSPCNBitMapTable: PCN Ordering MAP "
                    "Size[%d]:%d", range_idx, bit_map_size));

                if (0 != bit_map_size)
                {
                    f_pcn_bit_map.list[range_idx].p_bit_map = (ULONG *)
                        DP_Malloc(f_pcn_bit_map.list[range_idx].bit_map_size*sizeof(ULONG));
                }

                if (NULL != f_pcn_bit_map.list[range_idx].p_bit_map)
                {
                    ResetONSPCNBitMap(ons, range_idx); /* Reset all the bits */
                }
                else
                {
                    DBS_LOG_ERROR(("AllocateONSPCNBitMapTable: "
                        "Failed to allocate memory for bitmap"));
                }
            }
        }
        else
        {
            DBS_LOG_ERROR(("AllocateONSPCNBitMapTable: Failed to allocate memory"));
        }
    }
    else
    {
        DBS_LOG_INFO3(("AllocateONSPCNBitMapTable: PCN Ordering Range listsize 0"));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static void ResetONSPCNBitMap(STORED_SERVICE *ons, USHORT range_idx)
{
    USHORT row = 0;

    for (row = 0; row < f_pcn_bit_map.list[range_idx].bit_map_size; row++)
    {
        f_pcn_bit_map.list[range_idx].p_bit_map[row] = 0;
    }
}

/* Updates Pseudo Channel Number Map Table, with new pseudo channel numbers */
static void UpdatePCNMapTable(STORED_SERVICE* ons)
{
    if (TRUE == f_is_ONS_PCN_ordering_required)
    {
#if 0
        UpdatePCNMapTableBasedOnOrderingType(ons);
#endif
    }
    else
    {
/* LCN is already overridden  before the commit */
#if 0
        DBS_DB_ONSUpdateChannelNumber();
#endif
    }
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    InitialiseBlockedInfoInOnsChannelInfo(ons, FALSE);
    InitialiseFavouriteInfoInOnsChannelInfo(ons, FALSE);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
}
#if 0
static BOOLEAN IsPCNInClientOrderingRange(SERVICE_CHANNEL_NUM pcn,
    USHORT *map_index)
{
    BOOLEAN belongs             = FALSE;
    STATUS  status              = ERROR;
    USHORT  range_idx = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    for (range_idx = 0; range_idx < f_pcn_bit_map.listsize; range_idx++)
    {
        status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
            &pcn_range, &type);

        if ((pcn_range != NULL) && (pcn_range->valid_bit == TRUE) &&
            (pcn >= pcn_range->start_PCN) && (pcn <= pcn_range->end_PCN) &&
            (type != ONS_CLIENT_PCN_ORDERING_TYPE_NONE))
        {
            belongs = TRUE;
            *map_index = range_idx;
            break;
        }
    }

    return belongs;
}
#endif
#if 0
static BOOLEAN CheckInPCNBitMapTable(STORED_SERVICE* ons, SERVICE_CHANNEL_NUM pcn,
    USHORT range_idx)
{
    BOOLEAN found               = FALSE;
        STATUS  status              = ERROR;
    SHORT   pcn_offset          = -1;
    USHORT  row                 = 0;
    USHORT  col                 = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    if (NULL != f_pcn_bit_map.list[range_idx].p_bit_map)
    {
        status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
                &pcn_range, &type);
        if (status == OK && pcn_range->valid_bit == TRUE)
        {
            pcn_offset = (pcn - pcn_range->start_PCN);
        }

        if (pcn_offset >= 0 &&
            (pcn_offset < (f_pcn_bit_map.list[range_idx].bit_map_size*SIZEOF_COL)))
        {
            row = pcn_offset/SIZEOF_COL;
            col = pcn_offset%SIZEOF_COL;

            if ((f_pcn_bit_map.list[range_idx].p_bit_map[row] & (1<<col)) != 0)
            {
                found = TRUE;
            }
        }
    }

    return found;
}
static void AddToPCNBitMapTable(STORED_SERVICE* ons, SERVICE_CHANNEL_NUM pcn,
    USHORT range_idx)
{
    STATUS  status              = ERROR;
    SHORT   pcn_offset          = -1;
    USHORT  row                 = 0;
    USHORT  col                 = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    if (NULL != f_pcn_bit_map.list[range_idx].p_bit_map)
    {
        status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
            &pcn_range, &type);

        if (status == OK && pcn_range->valid_bit == TRUE)
        {
            pcn_offset = (pcn - pcn_range->start_PCN);
        }

        if ((pcn_offset >= 0) &&
            (pcn_offset < (f_pcn_bit_map.list[range_idx].bit_map_size*SIZEOF_COL)))
        {
            row = pcn_offset/SIZEOF_COL;
            col = pcn_offset%SIZEOF_COL;

            f_pcn_bit_map.list[range_idx].p_bit_map[row] |= (1<<col);
        }
    }
}

#endif

/* Reset the Pseudo Channel Map Table.  */
static void ResetPCNMapTable(STORED_SERVICE* ons)
{
    USHORT ons_index = 0;

    /* Initialise PCN Map Table with invalid Channel Number, 0x7F (32639)
     * Update bit is set to 0 for all the services.
     */
    for (ons_index= 0; ons_index< EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
        ons_index++)
    {
        ons->service_info_map_table[ons_index].pseudo_ch =
            INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
        ons->service_info_map_table[ons_index].serv_status = 0;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        ons->service_info_map_table[ons_index].serv_user_info = 0;
#endif
    }
}

#if 0
static void UpdatePCNMapTableBasedOnOrderingType(STORED_SERVICE* ons)
{
    STATUS status              = ERROR;
    USHORT range_idx           = 0;
    USHORT ons_index           = 0;
    USHORT slot                = INVALID_ONS_SERVICE_INDEX;
    USHORT num_services_stored = 0;
    USHORT fta_offset_ch_num   = 0;
    USHORT map_index;
    USHORT start_PCN;
    ULONG stored_srv_type_mask = SERV_TYPE_MASK_UNKNOWN;
    STORED_SERVICE_INFO *srv_info = NULL;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;
    EPG_SERVICE_INFO epg_serv_info = {{0}};
    USHORT fta_base_ch_num     = CLIENT_GetFTABaseChannelNumber();

    num_services_stored = ons->header->num_services_stored;

    /* Prepare the f_ons_service_list cache for sorting */
    for (range_idx = 0; range_idx < f_pcn_bit_map.listsize; range_idx++)
    {
        slot = ons->header->first_service_slot;

        status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
            &pcn_range, &type);

        if (pcn_range != NULL && status == OK && pcn_range->valid_bit == TRUE)
        {
            start_PCN = pcn_range->start_PCN;
            DBS_LOG_INFO3(("PCN Range: Start[%d], End[%d]",
                pcn_range->start_PCN, pcn_range->end_PCN));

            /* Get the First service in the cache list. */
            srv_info = &ons->service_info[ons->header->first_service_slot];
            for (ons_index = 0; (ons_index < num_services_stored) &&
                (start_PCN <= pcn_range->end_PCN); ons_index++)
            {
                if (type == ONS_CLIENT_PCN_ORDERING_TYPE_SERVICE_TYPE)
                {
                    stored_srv_type_mask = SDBMHELPERS_ServTypeMaskFromServType(
                                            srv_info->serv_type);

                    if ((srv_info->pseudo_ch_number == INVALID_ONS_PSUEDO_CHANNEL_NUMBER) &&
                        ((stored_srv_type_mask & pcn_range->type_mask) ==
                                                            stored_srv_type_mask))
                    {
                        /* Find the next available PCN to use */
                        while (start_PCN <= pcn_range->end_PCN)
                        {
                            if (FALSE == CheckInPCNBitMapTable(ons, start_PCN,
                                                                    range_idx))
                            {
                                break;
                            }
                            start_PCN++;
                        }
                        if (start_PCN <= pcn_range->end_PCN)
                        {
                            srv_info->pseudo_ch_number = start_PCN++;
                        }
                    }
                }
                else if (type == ONS_CLIENT_PCN_ORDERING_TYPE_DELIVERY_TYPE)
                {
                    status = GetEPGServiceInfoByIndex(ons, &epg_serv_info, slot);
                    slot = srv_info->next_service;

                    /*TODO : Need to handle T & T2*/
                    if ((srv_info->pseudo_ch_number == INVALID_ONS_PSUEDO_CHANNEL_NUMBER) &&
                        (((epg_serv_info.hybrid_serv_info.delivery_type_mask) & pcn_range->type_mask) ==
                        (epg_serv_info.hybrid_serv_info.delivery_type_mask)))
                    {
                        /* Find the next available PCN to use */
                        while (start_PCN <= pcn_range->end_PCN)
                        {
                            if (FALSE == CheckInPCNBitMapTable(ons, start_PCN, range_idx))
                            {
                                break;
                            }
                            start_PCN++;
                        }
                        if (start_PCN <= pcn_range->end_PCN)
                        {
                            srv_info->pseudo_ch_number = start_PCN++;
                        }
                    }
                }

                srv_info = &ons->service_info[srv_info->next_service];
            }
        }
    }

    /* Assign the remaining service's channel numbers*/
    srv_info = &ons->service_info[ons->header->first_service_slot];
    for (ons_index = 0; (ons_index < num_services_stored); ons_index++)
    {
        if (srv_info->pseudo_ch_number == INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
        {
            srv_info->pseudo_ch_number = (fta_base_ch_num + fta_offset_ch_num);
            fta_offset_ch_num++;
        }
        srv_info = &ons->service_info[srv_info->next_service];
    }

    /* Finally do the sorting of all the channels based on channel number */
    SortONSBasedOnPCN(ons);

    /* Copy PCN from f_ons_service_list to f_ons_channel_info_table*/
    slot = ons->header->first_service_slot;
    srv_info = &ons->service_info[slot];
    for (ons_index = 0; ons_index < num_services_stored; ons_index++)
    {
        ons->service_info_map_table[slot].pseudo_ch = srv_info->pseudo_ch_number;
        slot = srv_info->next_service;
        srv_info = &ons->service_info[slot];
    }

    /* Clear the non Bouquet channel numbers from f_ons_service_list excepts
     * Hidden channels */
    srv_info = &ons->service_info[ons->header->first_service_slot];
    for (ons_index = 0; ons_index<num_services_stored; ons_index++)
    {
        /* If channel number of f_ons_service_list[slot] is not invalid and
        either PCN is not hidden and greter than fta_base_ch_num or PCN
        is part of client ordering range and not used in BAT */
        if ((srv_info->pseudo_ch_number != INVALID_ONS_PSUEDO_CHANNEL_NUMBER) &&
            (((srv_info->pseudo_ch_number >= fta_base_ch_num) &&
                (FALSE == SDBMHELPERS_IsHiddenChannel(srv_info->pseudo_ch_number))) ||
            ((TRUE == IsPCNInClientOrderingRange(srv_info->pseudo_ch_number, &map_index)) &&
                (FALSE == CheckInPCNBitMapTable(ons, srv_info->pseudo_ch_number, map_index)))))
        {
            srv_info->pseudo_ch_number = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
        }
        srv_info = &ons->service_info[srv_info->next_service];
    }
}

/* This is a simple Bubble Sort Algorithm on double linked list */
static void SortONSBasedOnPCN(STORED_SERVICE* ons)
{
    USHORT          slot                = INVALID_ONS_SERVICE_INDEX;
    USHORT          num_services_stored = 0;
    USHORT          pass                = 0;
    USHORT          sort_index          = 0;
    BOOLEAN         is_sorted           = TRUE;

    num_services_stored = ons->header->num_services_stored;
    slot = ons->header->first_service_slot;
    for (pass = 0; pass < (num_services_stored - 1); pass++)
    {
        slot = ons->header->first_service_slot;
        for (sort_index = 0; sort_index < ((num_services_stored - 1) - pass);
                sort_index++)
        {
            if (ons->service_info[slot].pseudo_ch_number >
                ons->service_info[ons->service_info[slot].next_service].pseudo_ch_number)
            {
                SwapWithNextElement(ons, slot, ons->service_info[slot].next_service);
                is_sorted = FALSE;
            }
            else
            {
                slot = ons->service_info[slot].next_service;
            }
        }
        if (is_sorted)
        {
            break;
        }
    }
}

void SwapWithNextElement(STORED_SERVICE* ons, USHORT slot1, USHORT slot2)
{
    USHORT temp = 0;

    if (ons->header->first_service_slot == slot1)
    {
        temp = ons->service_info[slot1].next_service;

        ons->service_info[ons->service_info[slot1].next_service].prev_service =
            ons->service_info[slot1].prev_service;
        ons->service_info[slot1].prev_service = ons->service_info[slot1].next_service;
        if (ons->service_info[ons->service_info[slot1].next_service].next_service !=
                INVALID_ONS_SERVICE_INDEX)
        {
            ons->service_info[ons->service_info[ons->service_info[slot1].next_service].next_service].prev_service = slot1;
        }
        ons->service_info[slot1].next_service = ons->service_info[ons->service_info[slot1].next_service].next_service;
        ons->service_info[temp].next_service = slot1;

        ons->header->first_service_slot = temp;
    }
    else
    {
        temp = ons->service_info[slot1].prev_service;
        ons->service_info[slot2].prev_service = ons->service_info[slot1].prev_service;
        ons->service_info[slot1].prev_service = slot2;
        if (ons->service_info[slot2].next_service != INVALID_ONS_SERVICE_INDEX)
        {
            ons->service_info[ons->service_info[slot2].next_service].prev_service = slot1;
        }
        ons->service_info[temp].next_service = ons->service_info[slot1].next_service;
        ons->service_info[slot1].next_service =
            ons->service_info[ons->service_info[slot1].next_service].next_service;
        ons->service_info[slot2].next_service = slot1;
    }

    /* Update last used slot of header. */
    if (ons->header->last_used_slot == slot1)
    {
        ons->header->last_used_slot = slot2;
    }
    else if (ons->header->last_used_slot == slot2)
    {
        ons->header->last_used_slot = slot1;
    }
}

static BOOLEAN IsPCNBelongsToOtherNetworkServices(SERVICE_CHANNEL_NUM pcn)
{
    BOOLEAN belongs_to_ons          = FALSE;
    USHORT range_idx = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;
    USHORT  fta_base_channel_number = CLIENT_GetFTABaseChannelNumber();
    UBYTE purchase_mode = 0;

    if (CLIENT_IsBATServicesSubsetOfOtherNetwork() == TRUE)
    {
        belongs_to_ons = TRUE;
    }
    else if (TRUE == f_is_ONS_PCN_ordering_required)
    {
        for (range_idx = 0; range_idx < f_pcn_bit_map.listsize; range_idx++)
        {
            /* No need to check the status, because listsize is based on status
               itself */
            CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
                &pcn_range, &type);

            if (pcn_range != NULL && pcn_range->valid_bit == TRUE &&
                (pcn >= pcn_range->start_PCN) &&
                (pcn <= pcn_range->end_PCN) &&
                (type != ONS_CLIENT_PCN_ORDERING_TYPE_NONE))
            {
                belongs_to_ons = TRUE;
                break;
            }
        }
    }

    /*If Box Purchase mode is defined & if it is ThirdParty, then pcn belongs to ONS else it does not*/
    else if (OK == STORAGE_API_GetBoxPurchaseMode(&purchase_mode))
    {
        if (purchase_mode == THIRD_PARTY_PURCHASE_MODE)
        {
            belongs_to_ons = TRUE;
        }
        else
        {
            belongs_to_ons = FALSE;
        }
    }

    else if ((fta_base_channel_number != 0) && (pcn >= fta_base_channel_number) &&
        (pcn < (fta_base_channel_number + EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)))
    {
        belongs_to_ons = TRUE;
    }

    return belongs_to_ons;
}
#endif

static USHORT GetRowCountOfPCNOrderingTable()
{
    STATUS status = ERROR;
    USHORT range_idx = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
        &pcn_range, &type);

    while (status == OK)
    {
        range_idx++;
        status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
            &pcn_range, &type);
    }

    return range_idx;
}
/* -----------PCN related APIs End------------------------------------------*/

static STATUS CommitDB(STORED_SERVICE *ons)
{
#ifdef FEATURE_BISS
    NVRAM_BISS_CONFIG biss_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BISS_WORDS)] = {0};
    BOOLEAN is_bisslist_refreshed = FALSE;
#endif /*FEATURE_BISS*/

    USHORT *updated_slots = NULL;
    OTHER_NETWORK_SERVICES_STORAGE_TYPE storage_type;

    USHORT updated_slots_count = 0;
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("CommitDB");
    DBS_LOG_FN_ENTRY();

    storage_type = CLIENT_GetOtherNetworkServicesStorage();

    DBS_LOG_INFO3(("CommitDB: storage_type[%d]", storage_type));

    /* Update the Checksum for ONS Header.*/
    ons->header->checksum = STORAGE_API_CheckSum(ons->header, sizeof(STORED_SERVICE_HEADER));

#ifdef FEATURE_BISS
    RefreshBISSListOnFTAUpdate(&biss_list, &is_bisslist_refreshed);
#endif /*FEATURE_BISS*/

#if 0
    if (storage_type == OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM)
    {
        SDBMBLKDB_RebuildONSBlockedListForNVRAM(handle, blocked_list,
            &is_blockedlist_rebuilt);
        SDBMFAVDB_RebuildONSFavListForNVRAM(handle, favourite_list,
            &is_fav_list_rebuilt);
    }
#endif

    if (GetOnsWriteMode(ons) == OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE_BLOCK)
    {
        status = ONSDB_WriteCache(ons, EPGE_MAX_OTHER_NETWORK_SERVICES_STORED,
                    NULL);

        DBS_LOG_INFO3(("CommitDB: Whole ONS info is written at once. status[%d]",
            status));
    }
    else
    {
        updated_slots_count = GetUpdatedSlotsCount(ons);
        if ((updated_slots_count > 0) &&
            (updated_slots_count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
        {
            updated_slots = (USHORT*)DP_Malloc(sizeof(USHORT) *
                    (updated_slots_count + 1));
            if (updated_slots != NULL)
            {
                GetUpdatedSlots(ons, updated_slots);
                status = ONSDB_WriteCache(ons, updated_slots_count, updated_slots);

                DBS_LOG_INFO3(("CommitDB: ONS info is written in record by "
                    "record fashion. status[%d]", status));

                DP_Free(updated_slots);
                updated_slots = NULL;
            }
        }
        else
        {
            DBS_LOG_INFO3(("CommitDB: None of the slots are updated"));
            status = OK;
        }
    }

    if (status == OK)
    {
        /* Reset PCN Map Table to reset updated slot bits. */
        ResetPCNMapTable(ons);

        /* Generate Pseudo Channel Numbers for all the stored services. */
        UpdatePCNMapTable(ons);

#ifdef FEATURE_BISS
        if (is_bisslist_refreshed)
        {
            status = STORAGE_API_PutBissConfigList(&biss_list);
            DBS_LOG_INFO3(("CommitDB: BissConfigList is written to NVRAM. "
                "status[%d]", status));
        }
#endif /*FEATURE_BISS*/
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

#if 0
static STATUS NewBatReceived(STORED_SERVICE *ons, UBYTE version_number)
{
    STATUS status = ERROR;
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    BOOLEAN is_dup_check_req = TRUE;
    USHORT slot = 0;
    USHORT count = 0;
    USHORT next_slot = 0;
    USHORT service_index = 0;
    USHORT num_services_stored = 0;
    BOOLEAN is_service_found = FALSE;
    DELIVERY_TYPE del_type = DELIVERY_TYPE_INVALID;
    LOCATOR loc = {0};
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};

    /* NOTE:
       This duplicate processing will be done only if there are any terrestrial
       ONS channels present - this can be identified by checking whether the
       terrestrial delivery is present */
    if ((ons != NULL) &&
        ((ons->delivery_bucket_list[DELIVERY_TYPE_TERRESTRIAL] != NULL) ||
        (ons->delivery_bucket_list[DELIVERY_TYPE_TERRESTRIAL2] != NULL)))
    {
        DBS_LOG_INFO3(("NewBatReceived: New BAT Version[%d] Stored Version[%d]",
            version_number, ons->header->bat_verion));
        if (version_number == ons->header->bat_verion)
        {
            is_dup_check_req = FALSE;
        }

        if (is_dup_check_req == TRUE)
        {
            /* Remove duplicates services between BAT and ONS */
            slot = ons->header->first_service_slot;
            num_services_stored = ons->header->num_services_stored;
            loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            while (count < num_services_stored)
            {
                next_slot = ons->service_info[slot].next_service;
                del_type = ons->service_info[slot].flag_delivery_type &
                    STORED_SERVICE_INFO_FLAG_DELIVERY_MASK;

                /* IMPORTANT:
                   Checking only for terrestrial services, as cable BAT channels
                   has to be stored in ONS also as per requirement */
                if( (del_type == DELIVERY_TYPE_TERRESTRIAL) ||
                    (del_type == DELIVERY_TYPE_TERRESTRIAL2) )
                {
                    status = ONSUTIL_GetStoredServiceAtSlot(ons, slot, &svc_comp);
                    if (status == OK)
                    {
                        loc.loc.srv_ref = svc_comp.srv_ref;
                        status = SDBMBATDB_IsServiceRefIsInDb(&loc, &is_service_found,
                            &service_index);

                        if ((status == OK) && (is_service_found == TRUE))
                        {
                            DBS_LOG_INFO3(("NewBatReceived: Duplicate Service "
                                "Ref[%d:%d:%d] is removed from slot[%d]",
                                svc_comp.srv_ref.service_id,
                                svc_comp.srv_ref.transport_stream_id,
                                svc_comp.srv_ref.original_network_id, slot));
                            RemoveServiceAtSlot(ons, slot);
                        }
                    }
                }
                slot = next_slot;
                count++;
            }

            /* Update table version and write the cache to persistent storage */
            ons->header->bat_verion = version_number;
        }
    }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    return status;
}

/*-----static functions which are processing only based on ons container -----*/
static USHORT GetNearestSlotIndexFromChannelNumber(STORED_SERVICE *ons,
    USHORT pseudo_channel_num)
{
    USHORT  svc_index               =   INVALID_ONS_SERVICE_INDEX;
    USHORT  slot                    =   INVALID_ONS_SERVICE_INDEX;
    USHORT  num_services_stored     =   0;

    if(ons != NULL)
    {
        num_services_stored = ons->header->num_services_stored;
        slot = ons->header->first_service_slot;
        DBS_LOG_INFO3(("GetNearestSlotIndexFromChannelNumber: "
            "first_service_slot[%u], num_services_stored[%u]", slot,
            num_services_stored));

        if(slot != INVALID_ONS_SERVICE_INDEX)
        {
            for(svc_index=0; svc_index < num_services_stored; svc_index++)
            {
                /*
                    if channel numb from ONS list becomes equal or greater than
                    input pseudo channel numb, break the loop else traverse to next slot
                    in the linked list to find valid index of service_info_map_table array
                    Note: index of service_info_map_table & slot found by traversing through
                    linked list are 1:1 mapped
                */
                if(pseudo_channel_num <= ONS_PSEUDO_CHANNEL(slot))
                {
                    break;
                }
                /* Traverse to the next service in the list */
                slot = ons->service_info[slot].next_service;
            }

            /*
                if input pseudo channel numb does not match with channel numb
                in entire ONS list , return previous service slot as nearest match
                i.e last slot in ONS list
            */
            if((slot != INVALID_ONS_SERVICE_INDEX) &&
                (svc_index >= num_services_stored))
            {
                slot = ons->service_info[slot].prev_service;
            }

            DBS_LOG_INFO3(("GetNearestSlotIndexFromChannelNumber: "
                "service_slot[%u] svc_index[%u]", slot, svc_index));
        }
    }

    return slot ;
}
#endif

static OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE
    GetOnsWriteMode(STORED_SERVICE *ons)
    {
        OTHER_NETWORK_SERVICES_STORAGE_TYPE ons_storage_type;
        OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE ons_write_mode;

        DBS_DECLARE_FUNCTION("GetOnsWriteMode");
        DBS_LOG_FN_ENTRY();

        ons_storage_type = CLIENT_GetOtherNetworkServicesStorage();

        if((ons_storage_type == OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH) &&
            (GetUpdatedSlotsCount(ons) < CLIENT_GetFlashRecordWriteThreshold()))
        {
            /* Write only update services to flash */
            ons_write_mode = OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE_RECORD;
        }
        else
        {
            /* Write full cache list. */
            ons_write_mode = OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE_BLOCK;
        }

        DBS_LOG_INFO3(("GetOnsWriteMode: Current Write mode[%d]", ons_write_mode));
        DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
        return ons_write_mode;
    }

static USHORT GetUpdatedSlotsCount(STORED_SERVICE *ons)
{
#if 0
    USHORT slot_index           = 0;
#endif
    USHORT num_updated_slots    = 0;
// Need to add logic
#if 0
    if (ons != NULL)
    {
        for(slot_index = 0; slot_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
            ++slot_index)
        {
            /*  Update_Slot bit is Set in PCN Map table. */
            if(ons->service_info_map_table[slot_index].pseudo_ch &
                SET_OTHER_NETWORK_SERVICE_BIT)
            {
                num_updated_slots++;
            }
        }
    }
    DBS_LOG_INFO3(("GetUpdatedSlotsCount: No of slots updated[%d]",
        num_updated_slots));
#else
    num_updated_slots = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
#endif
    return num_updated_slots;
}

static void GetUpdatedSlots(STORED_SERVICE *ons, USHORT* updated_slots)
{
    USHORT slot_index           = 0;
    USHORT num_updated_slots    = 0;

    DBS_DECLARE_FUNCTION("GetUpdatedSlots");
    DBS_LOG_FN_ENTRY();

    if (ons != NULL)
    {
        for(slot_index = 0; slot_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
            ++slot_index)
        {
            /*  Update_Slot bit is Set in PCN Map table. */
            if(ons->service_info_map_table[slot_index].pseudo_ch &
                SET_OTHER_NETWORK_SERVICE_BIT)
            {
                updated_slots[num_updated_slots++] = slot_index;
            }
        }
        DBS_LOG_INFO3(("GetUpdatedSlots: num_updated_slots[%d]", num_updated_slots));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

#if 0
static STATUS CopyHideNotFoundServicesHandlings(STORED_SERVICE *ons)
{
    STATUS  status      = ERROR;
    USHORT  max_service = ons->header->num_services_stored;
    USHORT  slot        = ons->header->first_service_slot;
    USHORT  scan_index;
    UBYTE   not_found_counter;
    UBYTE  srv_removal_count = CLIENT_GetCountForServiceRemoval();

    for( scan_index = 0; scan_index < max_service && slot != INVALID_ONS_SERVICE_INDEX;
        scan_index++ )
    {
        not_found_counter =
            (ons->service_info[slot].not_found_counter) & SERVICE_NOT_FOUND_MAX_MASK;

        ons->service_info[slot].not_found_counter &= SERVICE_NOT_FOUND_RESET_MASK;

        if (!(ons->service_info_map_table[slot].serv_status &
                (ONS_SERV_NEW_ENTRY | ONS_SERV_OLD_ENTRY)))
        {
            if (not_found_counter < srv_removal_count)
            {
                ons->service_info[slot].not_found_counter |= not_found_counter+1;

                DBS_LOG_INFO3(("CopyHideNotFoundServicesHandlings: "
                    "Service not found slot[%d] Count[%d]", slot,
                    not_found_counter));
            }
            else
            {
                status = RemoveServiceAtSlot(ons, slot);

                DBS_LOG_INFO3(("CopyHideNotFoundServicesHandlings: "
                    "Not founded service is Removed Status[%d]", status));
            }
        }

        slot = ons->service_info[slot].next_service;
    }

    return status;
}

static STATUS UpdateExistingServices(STORED_SERVICE* ons, USHORT  slot,
    ONS_SERVICE_INFO *ons_info)
{
    STATUS status = ERROR;
    ONS_SERVICE_INFO srv_info = {{{0}}};
    DELIVERY_DESC *scanned_dd   = NULL;
    DELIVERY_DESC *stored_dd    = NULL;
    BOOLEAN is_equal = FALSE;

    if (ons != NULL)
    {
        ons->service_info_map_table[slot].serv_status |= ONS_SERV_OLD_ENTRY;
        ons->service_info[slot].not_found_counter &= SERVICE_NOT_FOUND_RESET_MASK;

        GetEPGServiceAtSlot(ons, slot, &srv_info);

        scanned_dd  = &ons_info->desc_info.desc;
        stored_dd   = &srv_info.desc_info.desc;

        SDBMHELPERS_CompareDeliveryDescriptor(scanned_dd, stored_dd, &is_equal);

        if (!is_equal)
        {
            /* Update the delivery descriptor if service ref is same and DD is
             * different*/
            UpdateDelivery(ons, slot,
                &(ons_info->desc_info.desc));
        }

        DBS_LOG_INFO3(("UpdateExistingServices: Duplicate Service found slot[%d]",
            slot));

        UpdateServicePropertiesAtSlot(ons, ons_info, slot);

        status = OK;
    }

    return status;
}

/* Read the first service from the ONS cache of type == svc_type */
static STATUS GetFirstBroadcasterNetworkService(STORED_SERVICE* ons,
    LOCATOR * serv_loc, SERVICE_TYPE svc_type)
{
    STATUS status = ERROR;
    USHORT svc_index = 0;
    USHORT slot     = 0;
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};

    NVRAM_HOME_TS_REF   home_ts_ref[EPGE_NV_MAX_ENTRY_POINTS] = {{0}};
    USHORT              home_ts_size = 0;
    ULONG               svc_type_mask = SERV_TYPE_MASK_UNKNOWN;

    if (CLIENT_IsDynamicUpdationOfHomeTSRefEnabled() == TRUE)
    {
        home_ts_size = EPGE_NV_MAX_ENTRY_POINTS;
        PopulateHomeTSRef(&(home_ts_ref[0]), &home_ts_size);
    }

    if (home_ts_size > 0)
    {
        slot = ons->header->first_service_slot;
        for(svc_index = 0; svc_index < ons->header->num_services_stored; svc_index++)
        {
            ONSUTIL_GetStoredServiceAtSlot(ons, slot, &svc_comp);
            if (ons->service_info[slot].pseudo_ch_number !=
                INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
            {
                if (CheckServiceRefMatchingWithHomeTSRef(&(home_ts_ref[0]),
                    home_ts_size, &svc_comp.srv_ref) == TRUE)
                {
                    svc_type_mask = SDBMHELPERS_ServTypeMaskFromServType(
                        ons->service_info[slot].serv_type);

                    if((svc_type & svc_type_mask) == svc_type_mask)
                    {
                        serv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                        serv_loc->loc.srv_ref = svc_comp.srv_ref;

                        serv_loc->extra_info.cache_info.cache_type =
                            LOCATOR_CACHE_TYPE_DVB_FTA_STORED;

                        serv_loc->extra_info.cache_info.cache_index = slot;
                        status = OK;

                        break;
                    }
                }
                slot = ons->service_info[slot].next_service;
            }
        }
    }

    return status;
}

static void PopulateHomeTSRef(NVRAM_HOME_TS_REF *home_ts_ref, USHORT *max_size)
{
    USHORT ts_index = 0;
    USHORT valid_ts_ref_count = 0;

    /* Get the Home TS ref data from NVRAM */
    for (ts_index = 0; ts_index<*max_size; ts_index++)
    {
        STORAGE_API_GetHomeTSRef(&(home_ts_ref[ts_index]), ts_index);
    }

    /* Count for the valid entry */
    for (ts_index = 0; ts_index < *max_size; ts_index++)
    {
        if ((home_ts_ref[ts_index].ts_id == INVALID_TS_ID) ||
            (home_ts_ref[ts_index].nw_id == INVALID_NW_ID))
        {
            valid_ts_ref_count++;
        }
    }
    *max_size = valid_ts_ref_count;
}

static BOOLEAN CheckServiceRefMatchingWithHomeTSRef(NVRAM_HOME_TS_REF *home_ts_ref,
    USHORT max_size, SERVICE_REF *svc_ref)
{
    BOOLEAN match = FALSE;
    USHORT ts_index = 0;

    for (ts_index = 0; ts_index<max_size; ts_index++)
    {
        if ((home_ts_ref[ts_index].ts_id == svc_ref->transport_stream_id)
            && (home_ts_ref[ts_index].nw_id == svc_ref->original_network_id))
        {
            match = TRUE;
        }
    }

    return match;
}


static void MoveServiceToTop(STORED_SERVICE* ons, USHORT slot,
    USHORT *last_bat_service_index)
{
    DeLinkServiceFromList(ons, slot);
    LinkSeviceAtBeginning(ons, slot, last_bat_service_index);
}

static STATUS DeLinkServiceFromList(STORED_SERVICE* ons,
    USHORT delink_slot)
{
    STATUS status = ERROR;
    STORED_SERVICE_INFO *service = NULL;

    if (delink_slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        service = &(ons->service_info[delink_slot]);
    }

    if ((NULL != service) && (ons->header->last_used_slot == delink_slot))
    {
        DBS_LOG_INFO3(("DeLinkServiceFromList: Last Used Slot: Old[%d] New[%d]",
            ons->header->last_used_slot, service->prev_service));
        ons->header->last_used_slot = service->prev_service;
    }

    if ((NULL != service) && ((service->next_service != INVALID_ONS_SERVICE_INDEX) ||
        (service->prev_service != INVALID_ONS_SERVICE_INDEX)))
    {
        if (service->prev_service == INVALID_ONS_SERVICE_INDEX) /* De-linking from head */
        {
            ons->service_info[service->next_service].prev_service = service->prev_service;
            ons->header->first_service_slot = service->next_service;
            service->next_service = INVALID_ONS_SERVICE_INDEX;
        }
        else if (service->next_service == INVALID_ONS_SERVICE_INDEX) /* De-linking from end */
        {
            ons->service_info[service->prev_service].next_service = service->next_service;
            service->prev_service = INVALID_ONS_SERVICE_INDEX;
        }
        else /* De-linking intermidiate element */
        {
            ons->service_info[service->prev_service].next_service = service->next_service;
            ons->service_info[service->next_service].prev_service = service->prev_service;
            service->prev_service = service->next_service = INVALID_ONS_SERVICE_INDEX;
        }

        status = OK;

    }

    return status;
}

static STATUS LinkSeviceAtBeginning(STORED_SERVICE* ons, USHORT slot,
    USHORT *last_bat_service_index)
{
    STATUS status = ERROR;
    STORED_SERVICE_INFO *service = NULL;

    if (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        service = &(ons->service_info[slot]);
    }

    if ((NULL != service) && (service->next_service == INVALID_ONS_SERVICE_INDEX) &&
        (service->prev_service == INVALID_ONS_SERVICE_INDEX))
    {
        if (*last_bat_service_index == INVALID_ONS_SERVICE_INDEX)
        {
            service->next_service = ons->header->first_service_slot;
            ons->service_info[service->next_service].prev_service = slot;
            *last_bat_service_index =
                ons->header->first_service_slot = slot;
        }
        else
        {
            service->next_service =
                ons->service_info[*last_bat_service_index].next_service;
            service->prev_service = *last_bat_service_index;
            ons->service_info[service->next_service].prev_service = slot;
            ons->service_info[service->prev_service].next_service = slot;

            if (ons->header->last_used_slot == *last_bat_service_index)
            {
                DBS_LOG_INFO3(("LinkServiceAtBegining: Last Used Slot: Old[%d] "
                    " New[%d]", ons->header->last_used_slot, slot));
                ons->header->last_used_slot = slot;
            }

            *last_bat_service_index = slot;
        }

        status = OK;
    }

    return status;
}

/****************************new static funtion*************************/
static STATUS FindNearestChannelNumber (STORED_SERVICE* ons,
    SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *ons_chan_num,
    BOOLEAN *ch_found)
{
    STATUS status = ERROR;
    USHORT ons_index = INVALID_ONS_SERVICE_INDEX;
    SERVICE_CHANNEL_NUM last_ons_chan = ILLEGAL_CHANNEL_NUMBER;

    if ((ons->header->num_services_stored) > 0)
    {
        last_ons_chan = ONS_PSEUDO_CHANNEL((ons->header->num_services_stored- 1));
        DBS_LOG_INFO3(("FindNearestChannelNumber: last_ons_serv[%u]",
            last_ons_chan));

        if (chan_num < last_ons_chan)
        {
            ons_index = GetSlotIndexFromChannelNumber(ons, chan_num, TRUE);
            if(ons_index != INVALID_ONS_SERVICE_INDEX)
            {
                *ons_chan_num = ONS_PSEUDO_CHANNEL(ons_index) ;
                *ch_found = TRUE ;
            }
        }
        else
        {
            *ons_chan_num = last_ons_chan;
        }
        status = OK ;
    }

    return status;
}

static USHORT GetSlotIndexFromChannelNumber( STORED_SERVICE* ons ,
    USHORT pseudo_channel_num, BOOLEAN find_nearest_serv)
{
    USHORT count = 0;
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;

    if(find_nearest_serv == TRUE)
    {
        DBS_LOG_INFO3(("GetSlotIndexFromChannelNumber : FIND_NEAREST SLOT"));
        slot_num = GetNearestSlotIndexFromChannelNumber(ons, pseudo_channel_num);
    }
    else
    {
        for(count = 0; count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED; count++)
        {
            if (ONS_PSEUDO_CHANNEL(count) == pseudo_channel_num)
            {
                slot_num = count;
                break;
            }
        }
    }
    return slot_num;
}

static BOOLEAN IsServiceAvailable(STORED_SERVICE* ons, USHORT slot)
{
    return ((ons->service_info[slot].not_found_counter &
        SERVICE_NOT_FOUND_MAX_MASK))?FALSE:TRUE;
}

static USHORT GetPseudoChannelNumberAtSlotIndex(STORED_SERVICE* ons, USHORT slot)
{
    USHORT pcn = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;

    if (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        pcn = (ons->service_info_map_table[slot].pseudo_ch &
                        RESET_OTHER_NETWORK_SERVICE_BIT);
    }

    return pcn;
}

static STATUS GetEPGServiceAtSlot(STORED_SERVICE* ons, USHORT slot,
        ONS_SERVICE_INFO* ons_svc_info)
{
    STATUS status = ERROR;
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_MAX;
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};

    if (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        delivery_type = ONS_DELIVERY_TYPE(
            ons->service_info[slot].flag_delivery_type);

        if (delivery_type < DELIVERY_TYPE_MAX)
        {
            svc_comp.svc_info = ons->service_info[slot];
            svc_comp.srv_ref.service_id = ons->service_info[slot].service_id;
            status = ONSUTIL_GetStoredDeliveryAtSlot(ons,
                ons->service_info[slot].delivery_list_index, delivery_type,
                &svc_comp.delivery_info);

            if (status == OK)
            {
                svc_comp.srv_ref.transport_stream_id = svc_comp.delivery_info.ts_id;
                svc_comp.srv_ref.original_network_id =
                    svc_comp.delivery_info.network_id;
                status = ONSUTIL_ConvertStoredFormatToEPGFormat(&svc_comp,
                    ons_svc_info);
            }
        }
    }

    return status;
}

static STATUS GetONSInfoFromLocator(STORED_SERVICE* ons,
    LOCATOR *loc, ONS_SERVICE_INFO *service_info)
{
    STATUS status = ERROR;
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};

    status = GetStoredServiceComponentFromLocator(ons,loc, &svc_comp);

    if (OK == status)
    {
        status = ONSUTIL_ConvertStoredFormatToEPGFormat(&svc_comp, service_info);
    }
    return status;
}

static STATUS GetStoredServiceComponentFromLocator(STORED_SERVICE* ons,
                    LOCATOR *loc, STORED_SERVICE_COMPONENTS *svc_comp)
{
    STATUS status = ERROR;
    USHORT len;
    USHORT cache_index = 0;
    BOOLEAN compare = FALSE;
    UBYTE srv_type = 0;
    UBYTE srv_name[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME] = {0};

    cache_index = (USHORT)(loc->extra_info.cache_info.cache_index);
    DBS_LOG_INFO3(("GetStoredServiceInfoFromLocator: Cache Index in Locator[%d]",
        cache_index));

    if (cache_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        status = ONSUTIL_GetStoredServiceAtSlot(ons, cache_index, svc_comp);
        if (status == OK)
        {
            compare = SDBMUTIL_CompareDVBServiceRef(&(loc->loc.srv_ref),
                &(svc_comp->srv_ref));
        }
    }

    if (compare == FALSE)
    {
        DBS_LOG_INFO3(("GetStoredServiceInfoFromLocator: Could not get service "
            "at the Cache Index specified in svcLocator"));

        for (cache_index = 0;
            (cache_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED &&
                (compare == FALSE));
            cache_index++)
        {
            status = ONSUTIL_GetStoredServiceAtSlot(ons, cache_index, svc_comp);
            if (status == OK)
            {
                compare = SDBMUTIL_CompareDVBServiceRef(&(loc->loc.srv_ref),
                    &(svc_comp->srv_ref));
                if (compare == TRUE)
                {
                    DBS_LOG_INFO3(("GetStoredServiceInfoFromLocator: "
                        "Found the service at the index[%d] on Search with Loc",
                        cache_index));

                    loc->extra_info.cache_info.cache_index = cache_index;
                    break;
                }
            }
        }
    }

    if (compare == TRUE)
    {
        /* Get service name and type from core, if not available, return the values
         * stored in FFS */
        status = APIServiceType(&loc->loc.srv_ref, &srv_type);
        status |= APIServiceName(&loc->loc.srv_ref, srv_name,
            EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);
        status |= APIStrLen(srv_name , &len);
        /* Unfortunately APIStrLen include NULL termination Char in the length */
        len--;
        if (status == OK && len)
        {
            svc_comp->svc_info.serv_type = srv_type;
            APIStrnCpy((UBYTE *)svc_comp->svc_info.serv_name,
                (const UBYTE *)srv_name,
                EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);

            DBS_LOG_INFO3(("GetStoredServiceInfoFromLocator: "
                "Got Service Info from core. serv_name: len[%d] %s type[%x]",
                len, srv_name, srv_type));
        }

        /* status set to OK because of service info already taken from OS container */
        status = OK;
    }
    else
    {   /* Service with the given locator not found */
        status = ONS_ERROR_SERVICE_NOT_FOUND;
        DBS_LOG_ERROR(("GetStoredServiceInfoFromLocator: "
            "Unable to find the service for the given locator"));
    }
    return status;
}

static STATUS GetEPGServiceInfoByIndex(STORED_SERVICE* ons,
    EPG_SERVICE_INFO *serv_info, USHORT serv_index)
{
    STATUS status = ERROR;
    BOOLEAN is_srv_available = FALSE;
    ONS_SERVICE_INFO ons_info = {{{0}}};

    status = GetEPGServiceAtSlot(ons, serv_index, &ons_info);
    if (status == OK)
    {
        ONSUTIL_GetEPGServiceInfoFromONSInfo(&ons_info, serv_info, serv_index);
        is_srv_available = IsServiceAvailable(ons, serv_index);
        serv_info->pseudo_ch = GetPseudoChannelNumberAtSlotIndex(ons, serv_index);
        serv_info->actual_channel_num = GetPseudoChannelNumberAtSlotIndex(ons,
                                            serv_index);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        serv_info->serv_user_info =
            ons->service_info_map_table[serv_index].serv_user_info;
#endif
        serv_info->serv_user_info |= (is_srv_available <<
                                    BIT_USED_FOR_SRV_AVAILABLE_IN_SRV_USER_INFO);

        serv_info->hybrid_serv_info.delivery_type_mask =
            SDBMHELPERS_GetServiceDeliveryType(ons_info.desc_info.desc.tag);

        serv_info->hybrid_serv_info.delivery_type =
            SDBMHELPERS_GetServiceDeliveryType(ons_info.desc_info.desc.tag);
    }

    return status;
}
#endif

#if 0
static STATUS MoveService(STORED_SERVICE *ons, USHORT cur_index, USHORT to_index,
    SDBM_CLIENT_HANDLE client_handle,BOOLEAN is_moving_to_last_index)
{
    STORED_SERVICE_INFO *curr_service = NULL;
    STORED_SERVICE_INFO *dest_service = NULL;
    USHORT updated_slots[5]     = {0};
    USHORT updated_slots_count = 0;
    USHORT curr_svc_slot = INVALID_ONS_SERVICE_INDEX;
    USHORT dest_slot = INVALID_ONS_SERVICE_INDEX;

    STATUS status = ERROR;
    BOOLEAN moving_to_end_of_cache = FALSE;

    if ((cur_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED) &&
        (to_index <= EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        curr_svc_slot = cur_index;
        dest_slot = to_index;

        /* ULive01714353:CLONE of 1504601: [Comp QC_CI 353] MOVE functionality
         *is not working in Add-Delete-Move Channels
         *If is_moving_to_last_index is TRUE and if to_index is the last but one index of the service list,
         *make the next service in the service list as the dest_slot*/
        if(is_moving_to_last_index == TRUE)
        {
            /* Check if the dest_slot is the last node in the cache */
            if (ons->service_info[dest_slot].next_service != INVALID_ONS_SERVICE_INDEX)
            {
                dest_slot = ons->service_info[dest_slot].next_service;
            }
            else
            {
                moving_to_end_of_cache = TRUE;
            }
        }

        /* Perform Move operation by changing the links. */
        curr_service = &ons->service_info[curr_svc_slot];
        dest_service = &ons->service_info[dest_slot];

        /* Update the Header information of the cache list, if needed */

        /* If curr_svc is the first node in the list, make it's next node as
         * the first node*/
        if (curr_svc_slot == ons->header->first_service_slot)
        {
        ons->header->first_service_slot = curr_service->next_service;
        }
        /* Make the current node as Head, if it has to be moved before
         * current Head node*/
        if (dest_slot == ons->header->first_service_slot)
        {
        ons->header->first_service_slot =   curr_svc_slot;
        }
        /* If curr_svc is the last node in the list, make it's previous node as
         * the last node*/
        if (curr_svc_slot == ons->header->last_used_slot)
        {
        ons->header->last_used_slot = curr_service->prev_service;
        }
        /* Make the curr_svc as last_used_slot, if it is moved to last position
         * in the list. */
        if ((dest_service->prev_service == ons->header->last_used_slot) ||
            moving_to_end_of_cache)
        {
        ons->header->last_used_slot = curr_svc_slot;
        }
        /* Moving a last_free_slot occurs only when the Cache is FULL, and the
         * last service is being moved. In this unique case, last_free_slot points
         * to a slot which holds a valid service. */
        if (curr_svc_slot == ons->header->last_free_slot)
        {
            ons->header->last_free_slot = curr_service->prev_service;
        }
        /* Cache is FULL and current service is being moved to the end of the cache,
         * making it the last service.*/
        if (moving_to_end_of_cache)
        {
        ons->header->last_free_slot = curr_svc_slot;
        }

        /* Step1: Make curr_svc as next to dest->prev
             Skip this step, if dest_serv is the Head node*/
        if ((dest_service->prev_service != INVALID_ONS_SERVICE_INDEX) &&
            !moving_to_end_of_cache)
        {
            ons->service_info[dest_service->prev_service].next_service = curr_svc_slot;
            updated_slots[updated_slots_count++] = dest_service->prev_service;
        }

        /* Step 2&3: Link curr->prev and curr->next services to each other. */
        if (curr_service->prev_service!= INVALID_ONS_SERVICE_INDEX)
        {
        /* Step 2: */
        ons->service_info[curr_service->prev_service].next_service    =
            curr_service->next_service;
        updated_slots[updated_slots_count++] = curr_service->prev_service;
        }
        /* Step 3: */
        if (curr_service->next_service != INVALID_ONS_SERVICE_INDEX)
        {
            ons->service_info[curr_service->next_service].prev_service    =
                curr_service->prev_service;
            updated_slots[updated_slots_count++] = curr_service->next_service;
        }
        /* Steps 4-6: Insert Current service before Destination service, and
         * establish link b/w them. */
        if (!moving_to_end_of_cache)
        {
            /* Step 4: */
            curr_service->prev_service  = dest_service->prev_service;

            /* Step 5: */
            curr_service->next_service  = dest_slot;
            updated_slots[updated_slots_count++] = curr_svc_slot;

            /* Step 6: */
            dest_service->prev_service  = curr_svc_slot;
            updated_slots[updated_slots_count++] = dest_slot;

        }
        /* curr_service is moved to end of the cache. Place current service
         * after the dest_srvc */
        else
        {
            curr_service->prev_service = dest_slot;
            curr_service->next_service = dest_service->next_service;
            dest_service->next_service = curr_svc_slot;
            updated_slots[updated_slots_count++] = curr_svc_slot;
            updated_slots[updated_slots_count++] = dest_slot;
        }

        /* Update the Pseudo Channel Numbers */
        UpdatePCNMapTable(ons);

        /* Update Checksum for modified services, and
           Update PCN Map Table with the Updated Sots information */
        ONSUTIL_MarkUpdatedSlotsInPCNMapTable(ons, updated_slots,
            updated_slots_count);
        status = OK;
    }

    return status;
}

/* Finds Service with the given service locator in the Cache*/
static BOOLEAN IsOtherNetworkServiceStored(STORED_SERVICE *ons,
    LOCATOR* locator, USHORT max_services, USHORT *slot)
{
    STATUS status;
    USHORT srv_index;
    BOOLEAN is_stored = FALSE;
    SERVICE_REF *srv_ref;
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};

    *slot = INVALID_ONS_SERVICE_INDEX;
    srv_ref = &locator->loc.srv_ref;

    DBS_LOG_INFO3(("IsOtherNetworkServiceStored: Service Ref[%d:%d:%d]",
        srv_ref->service_id, srv_ref->transport_stream_id,
        srv_ref->original_network_id));

    for (srv_index = 0; srv_index < max_services; srv_index++)
    {
        status = ONSUTIL_GetStoredServiceAtSlot(ons, srv_index, &svc_comp);

        if (status == OK)
        {
            /* Temporary Fix: VijayP. Don't consider Service Type. Search in all services. */
            /* if(ons_info.serv_type == service_type)
            {*/
            is_stored = SDBMUTIL_CompareDVBServiceRef(srv_ref, &svc_comp.srv_ref);
            if (is_stored == TRUE)
            {
                *slot = srv_index;
                DBS_LOG_INFO3(("IsOtherNetworkServiceStored: "
                    "Service found at slot[%d]", srv_index));
                break;
            }
            /*}*/
        }
    }

    return is_stored;
}

static STATUS SwapServicesAt(STORED_SERVICE *ons,
    USHORT svc1_slot, USHORT svc2_slot)
{
    STORED_SERVICE_INFO *service1 = NULL;
    STORED_SERVICE_INFO *service2 = NULL;

    USHORT updated_slots[6] = {0};
    USHORT updated_slots_count = 0;
    USHORT svc1_prev_service;
    USHORT svc1_next_service;
    STATUS status = ERROR;

    if ((svc1_slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
        && (svc2_slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        /* Get the services in cache to be swapped */
        service1    = &ons->service_info[svc1_slot];
        service2    = &ons->service_info[svc2_slot];

        /* Swap the services by changing the links */
        svc1_prev_service = service1->prev_service;
        svc1_next_service = service1->next_service;

        /* Step1: Link previous and next services of service1 to service2 */

        /* Do only when service1 is not the first service in the cache */
        if(service1->prev_service != INVALID_ONS_SERVICE_INDEX)
        {
            ons->service_info[service1->prev_service].next_service = svc2_slot;
            updated_slots[updated_slots_count++] = service1->prev_service;
        }
        else
        {
            ons->header->first_service_slot = svc2_slot;
        }
        /* Do only when service1 is not the last service in the cache */
        if(service1->next_service != INVALID_ONS_SERVICE_INDEX)
        {
            ons->service_info[service1->next_service].prev_service = svc2_slot;
            updated_slots[updated_slots_count++] = service1->next_service;
        }

        /* Step2: Link previous and next services of service2 to service1 */

        /* Do only when service2 is not the first service in the cache */
        if(service2->prev_service != INVALID_ONS_SERVICE_INDEX)
        {
            ons->service_info[service2->prev_service].next_service = svc1_slot;
            updated_slots[updated_slots_count++] = service2->prev_service;
        }
        else
        {
            ons->header->first_service_slot = svc1_slot;
        }
        /* Do only when service2 is not the last service in the cache */
        if(service2->next_service != INVALID_ONS_SERVICE_INDEX)
        {
            ons->service_info[service2->next_service].prev_service = svc1_slot;
            updated_slots[updated_slots_count++] = service2->next_service;
        }

        /* Step3: Link service1 to next and previous services of service2 */
        service1->prev_service = service2->prev_service;
        service1->next_service = service2->next_service;
        updated_slots[updated_slots_count++] = svc1_slot;

        /* Step4: Link service2 to next and previous services of service1 */
        service2->prev_service = svc1_prev_service;
        service2->next_service = svc1_next_service;
        updated_slots[updated_slots_count++] = svc2_slot;

        /* Update the header if needed */
        if(ons->header->last_used_slot == svc1_slot)
        {
            ons->header->last_used_slot = svc2_slot;
        }

        if(ons->header->last_used_slot == svc2_slot)
        {
            ons->header->last_used_slot = svc1_slot;
        }

        /* Update PCN Map Table with the Updated Sots information*/
        ONSUTIL_MarkUpdatedSlotsInPCNMapTable(ons, updated_slots,
            updated_slots_count);

        /* Update the Pseudo Channel Numbers */
        UpdatePCNMapTable(ons);
        status = OK;
        DBS_LOG_INFO3(("SwapServicesAt: Service Swapped"));
    }
    else
    {
        DBS_LOG_ERROR(("SwapServicesAt: Invalid Service Index."));
        status = ONS_ERROR_INVALID_INDEX;
    }

    return status;
}
#endif

static void InitialiseBlockedInfoInOnsChannelInfo(STORED_SERVICE *ons,
    BOOLEAN flush)
{
    STATUS                  status              = ERROR;
    USHORT                  service_count       = 0;
    USHORT                  ons_slot_index      = INVALID_ONS_SERVICE_INDEX;
    SERVICE_CHANNEL_NUM     pseudo_channel      = ILLEGAL_CHANNEL_NUMBER;
    NVRAM_BLOCKED_CHANNEL   blocked_list[EPGE_NV_MAX_BLOCKED_SERVICES] =   {{0}};

    DBS_DECLARE_FUNCTION("InitialiseBlockedInfoInOnsChannelInfo");
    DBS_LOG_FN_ENTRY();

    status = STORAGE_API_GetBlockedChannelList(blocked_list);
    if ((status == OK))
    {
        if(flush == TRUE)
        {
            ResetUserInfo(ons, USER_INFO_BLOCKED_RESET_MASK);
        }

        for(service_count = 0; service_count < EPGE_NV_MAX_BLOCKED_SERVICES;
            service_count++)
        {
            pseudo_channel = blocked_list[service_count].pseudo_channel;
            if((pseudo_channel != ILLEGAL_CHANNEL_NUMBER) &&
                (pseudo_channel >= ONS_BLOCKED_BASE_OFFSET))
            {
                ons_slot_index = pseudo_channel - ONS_BLOCKED_BASE_OFFSET;
                if(ons_slot_index != INVALID_ONS_SERVICE_INDEX)
                {
                    ons->service_info_map_table[ons_slot_index].serv_user_info |=
                        USER_INFO_BLOCKED_MASK;
                }
            }
        }
        DBS_LOG_INFO3(("InitialiseBlockedInfoInOnsChannelInfo: "
            "Blocked channels list is updated in the Other Network channel list"));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static void InitialiseFavouriteInfoInOnsChannelInfo(STORED_SERVICE *ons,
    BOOLEAN flush)
{
    STATUS                  status              = ERROR;
    USHORT                  service_count       = 0;
    UBYTE                   user_id             = ILLEGAL_USER_ID ;
    USHORT                  ons_slot_index      = INVALID_ONS_SERVICE_INDEX;
    SERVICE_CHANNEL_NUM     pseudo_channel      = ILLEGAL_CHANNEL_NUMBER;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};

    DBS_DECLARE_FUNCTION("InitialiseFavouriteInfoInOnsChannelInfo");
    DBS_LOG_FN_ENTRY();

    status = STORAGE_API_GetFavoriteList(favourite_list);
    if (status == OK)
    {
        if(flush == TRUE)
        {
            ResetUserInfo(ons, USER_INFO_FAV_RESET_MASK);
        }

        for (service_count = 0; service_count < EPGE_NV_MAX_FAV_SERVICES;
            service_count++)
        {
            pseudo_channel = favourite_list[service_count].pseudo_ch;
            user_id = favourite_list[service_count].user_id;
            if ((pseudo_channel != ILLEGAL_CHANNEL_NUMBER) &&
                (pseudo_channel >= BASE_ONS_FAV_INDEX))
            {
                ons_slot_index = pseudo_channel - BASE_ONS_FAV_INDEX;
                if (ons_slot_index != INVALID_ONS_SERVICE_INDEX)
                {
                    switch (user_id)
                    {
                    case 0:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_FAV_ID_0_MASK;
                        break;

                    case 1:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_FAV_ID_1_MASK;
                        break;

                    case 2:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_FAV_ID_2_MASK;
                        break;

                    case 3:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_FAV_ID_3_MASK;
                        break;

                    case 4:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_FAV_ID_4_MASK;
                        break;

                    case ALL_USER_ID:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_FAV_ID_ALL_MASK;
                        break;

                    default:
                        DBS_LOG_ERROR(("InitialiseFavouriteInfoInOnsChannelInfo: "
                            "Invalid user id "));
                        break;
                    }
                }
            }
        }
        DBS_LOG_INFO3(("InitialiseFavouriteInfoInOnsChannelInfo: "
            "Favourite Service List is updated in the Other Network Service list"));
    }
    else
    {
        DBS_LOG_ERROR(("InitialiseFavouriteInfoInOnsChannelInfo: "
            "Unable to get NVRAM Favorite list"));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

#ifdef FEATURE_SKIPPED_SERVICE
static void InitialiseSkippedInfoInOnsChannelInfo(STORED_SERVICE *ons,
    BOOLEAN flush)
{
    STATUS                  status              = ERROR;
    USHORT                  service_count       = 0;
    UBYTE                   user_id             = ILLEGAL_USER_ID ;
    USHORT                  ons_slot_index      = INVALID_ONS_SERVICE_INDEX;
    SERVICE_CHANNEL_NUM     pseudo_channel      = ILLEGAL_CHANNEL_NUMBER;
    SKIPPED_CHANNEL skipped_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)]= {{0}};
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;

    status = STORAGE_API_GetSkippedChannelList(skipped_list);
    if (status == OK)
    {
        if(flush == TRUE)
        {
            ResetUserInfo(ons, USER_INFO_SKIPPED_RESET_MASK);
        }

        for (service_count = 0; service_count < max_skipped_services; service_count++)
        {
            pseudo_channel = skipped_list[service_count].pseudo_ch;
            user_id = skipped_list[service_count].user_id;
            if ((pseudo_channel != ILLEGAL_CHANNEL_NUMBER) &&
                (pseudo_channel >= BASE_ONS_SKIPPED_INDEX))
            {
                ons_slot_index = pseudo_channel - BASE_ONS_SKIPPED_INDEX;
                if (ons_slot_index != INVALID_ONS_SERVICE_INDEX)
                {
                    switch (user_id)
                    {
                    case 0:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_SKIP_ID_0_MASK;
                        break;

                    case 1:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_SKIP_ID_1_MASK;
                        break;

                    case 2:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_SKIP_ID_2_MASK;
                        break;

                    case 3:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_SKIP_ID_3_MASK;
                        break;

                    case 4:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_SKIP_ID_4_MASK;
                        break;

                    case ALL_USER_ID:
                        ons->service_info_map_table[ons_slot_index].serv_user_info |=
                            USER_INFO_SKIP_ID_ALL_MASK;
                        break;

                    default:
                        DBS_LOG_ERROR(("InitialiseSkippedInfoInOnsChannelInfo: "
                            "Invalid user id "));
                        break;
                    }
                }
            }
        }
        DBS_LOG_INFO3(("InitialiseSkippedInfoInOnsChannelInfo: "
            "Skipped Service List is updated in the Other Network Service list"));
    }
    else
    {
        DBS_LOG_ERROR(("InitialiseSkippedInfoInOnsChannelInfo: "
            "Unable to get Skipped list"));
    }
}
#endif /* FEATURE_SKIPPED_SERVICE */

static void ResetUserInfo(STORED_SERVICE *ons, ULONG reset_bit_mask)
{
    USHORT service_count = 0;

    for(service_count =0; service_count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
        service_count++)
    {
        ons->service_info_map_table[service_count].serv_user_info &= reset_bit_mask;
    }
}
#if 0

static STATUS UpdateServiceUserInfo(STORED_SERVICE *ons, USHORT user_mask,
    USHORT ons_slot_index)
{
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("UpdateServiceUserInfo");
    DBS_LOG_FN_ENTRY();

    if (ons_slot_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        ons->service_info_map_table[ons_slot_index].serv_user_info |= user_mask;
        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("UpdateUserInfo: Invalid parameters - ons[0x%x] "
            "ons_slot_index[%d] and user_mask[0x%x]", ons,
            ons_slot_index, user_mask));
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}


static BOOLEAN CheckIfServiceLocatorIsInTable(STORED_SERVICE *ons,
    LOCATOR *locator, USHORT *serv_index)
{
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};

    STATUS status = ERROR;
    USHORT count = 0;
    USHORT svc_slot = 0;

    BOOLEAN is_equal= FALSE;
    BOOLEAN serv_found = FALSE;

    *serv_index = ONS_ERROR_INVALID_INDEX;

    /* Use the cache index to match srv ref, if doesn't match
       then loop thro to find it */
    status = ONSUTIL_GetStoredServiceAtSlot(ons, svc_slot, &svc_comp);
    if (status == OK)
    {
        is_equal = SDBMUTIL_CompareDVBServiceRef(&locator->loc.srv_ref,
            &svc_comp.srv_ref);
    }

    if (is_equal == TRUE)
    {
        *serv_index = svc_slot;
        serv_found = TRUE;
        DBS_LOG_INFO3(("CheckIfServiceLocatorIsInTable: "
            "Service found at cache index Index = [%d]", svc_slot));
    }
    else
    {
        svc_slot = ons->header->first_service_slot;
        for(count = 0; (count < ons->header->num_services_stored) &&
            (svc_slot != ONS_INVALID_SLOT_ID); count++)
        {
            status = ONSUTIL_GetStoredServiceAtSlot(ons, svc_slot, &svc_comp);
            if(status == OK)
            {
                is_equal = SDBMUTIL_CompareDVBServiceRef(&locator->loc.srv_ref,
                    &svc_comp.srv_ref);
                if(is_equal == TRUE)
                {
                    *serv_index = svc_slot;
                    serv_found = TRUE;
                    DBS_LOG_INFO3(("CheckIfServiceLocatorIsInTable: "
                        "Service found at Index[%d]", svc_slot));

                    break;
                }
            }
            else
            {
                DBS_LOG_INFO3(("CheckIfServiceLocatorIsInTable: "
                    "GetEPGServiceAtSlot failed at Index[%d]", svc_slot));

                break;
            }
            svc_slot = ons->service_info[svc_slot].next_service;
        }
    }

    return serv_found;
}
#endif

static STATUS GetDeliveryList(STORED_SERVICE *ons, USHORT *max_num_ts,
    DELIVERY_DESC *delivery_desc, UBYTE delivery_tag)
{
    USHORT ts_id = 0;
    USHORT network_id = 0;
    STATUS status = ERROR;
    USHORT  dd_index = 0;
    DELIVERY_TYPE delivery_type = 0;

    delivery_type = ONSUTIL_GetStoredDeliveryType(delivery_tag);

    DeliveryIteratorInit(ons, delivery_type);
    for (; dd_index < *max_num_ts; dd_index++)
    {
        status = DeliveryIteratorNext(ons, &ts_id, &network_id,
            &delivery_desc[dd_index]);

        if (status != OK)
        {
            break;
        }
    }
    *max_num_ts = dd_index;

    if (dd_index > 0)
    {
        status = OK;
    }

    return status;
}

static STATUS RemoveDeliveryList(STORED_SERVICE *ons,
    DELIVERY_TYPE delivery_type, ULONG mask)
{
    STATUS status = ERROR;

    DBS_DECLARE_FUNCTION("RemoveDeliveryList");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("RemoveDeliveryList delivery_type[%d] mask[%d]",
        delivery_type, mask));
    switch (delivery_type)
    {
        case DELIVERY_TYPE_SATELLITE:
        case DELIVERY_TYPE_CABLE:
        {
            ONSUTIL_RemoveDeliveryList(ons, delivery_type);
            status = OK;
        }
        case DELIVERY_TYPE_TERRESTRIAL:
        case DELIVERY_TYPE_TERRESTRIAL2:
        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
        {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            status = ONSUTIL_TerRemoveDeliveryList(ons, mask, delivery_type);
#else /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            ONSUTIL_RemoveDeliveryList(ons, delivery_type);
            status = OK;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            break;
        }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            ONSUTIL_RemoveDeliveryList(ons, delivery_type);
            status = OK;
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            DBS_LOG_ERROR(("RemoveDeliveryList: Invalid Delivery type[%d]",
                delivery_type));
            break;
    }

    DBS_LOG_INFO3(("RemoveDeliveryList returns[%d]", status));
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static STATUS UpdateONSChannelNumberWithBouquetChannel(STORED_SERVICE *ons,
    LOCATOR *loc, SERVICE_CHANNEL_NUM pseudo_channel_number)
{
    STATUS status = ERROR;
#if 0
    SERVICE_REF *svc1 = NULL;
    SERVICE_REF *svc2 = NULL;
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};
    if ((loc != NULL) &&
        (loc->extra_info.cache_info.cache_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        svc1 = &(loc->loc.srv_ref);

        ONSUTIL_GetStoredServiceAtSlot(ons,
            loc->extra_info.cache_info.cache_index, &svc_comp);

        svc2 = &svc_comp.srv_ref;
        if (SDBMUTIL_CompareDVBServiceRef(svc1, svc2) == TRUE)
        {
            ons->service_info[loc->extra_info.cache_info.cache_index].
                pseudo_ch_number = pseudo_channel_number;
            status = OK;
        }
        else
        {
            DBS_LOG_INFO3(("UpdateONSChannelNumberWithBouquetChannel "
                "service ref doesn't match at cache_index[%d]",
                loc->extra_info.cache_info.cache_index));
        }
    }
#endif
    return status;
}

#if 0
static void MarkAllBouquetPCNToInvalid(STORED_SERVICE* ons)
{
    USHORT count      = 0;
    USHORT slot       = 0;
    USHORT hidden_lcn = 0;
    USHORT range_idx = 0;

    CLIENT_GetBroadcasterHiddenLCN(&hidden_lcn);

    slot = ons->header->first_service_slot;
    for (count = 0; count < ons->header->num_services_stored; count++)
    {
        if (ons->service_info[slot].pseudo_ch_number !=
            INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
        {
            /* Don't modify the pseudo channel, if it is marked as hidden */
            if (!((hidden_lcn != 0) &&
                (ons->service_info[slot].pseudo_ch_number > hidden_lcn)))
            {
                ons->service_info[slot].pseudo_ch_number =
                    INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
            }
            slot = ons->service_info[slot].next_service;
        }
    }

    for (range_idx = 0; range_idx < f_pcn_bit_map.listsize; range_idx++)
    {
        ResetONSPCNBitMap(ons, range_idx);
    }
}

static STATUS ReOrderONServicesAccordingToBAT(SDBM_CLIENT_HANDLE handle,
    STORED_SERVICE *ons)
{
    DVB_SERVICE_INFO serv_info = {0};
    LOCATOR loc = {0};
    ONS_SERVICE_INFO ons_svc_info = {{{0}}};
    USHORT map_index = 0;
    USHORT bat_svc_index = 0;
    USHORT last_bat_service_index = INVALID_ONS_SERVICE_INDEX;

    STATUS status = ERROR;

    BOOLEAN store_to_persistentstore = FALSE;

    if (IsReOrdingRequired(ons) == TRUE)
    {
        DBS_LOG_INFO3(("ReOrderONServicesAccordingToBAT: ReOrding Needed"));
        MarkAllBouquetPCNToInvalid(ons);

        /* Query First BAT Service */
        status = SDBMBATDB_GetDvbServiceInfoByIndex(&serv_info, bat_svc_index);
        store_to_persistentstore = TRUE;
    }

    DBS_LOG_INFO3(("ReOrderONServicesAccordingToBAT: status[%d] "
        "store_to_persistentstore[%d]", status, store_to_persistentstore));

    while (status == OK)
    {
        loc.extra_info.cache_info.cache_type    = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
        loc.extra_info.cache_info.cache_index   = 0;
        loc.loc.srv_ref                         = serv_info.serv_ref;

        status = GetONSInfoFromLocator(ons, &loc, &ons_svc_info);
        if (status == OK)
        {
            UpdateONSChannelNumberWithBouquetChannel(ons, &loc, serv_info.pseudo_ch);
            if (TRUE == IsPCNInClientOrderingRange(serv_info.pseudo_ch, &map_index))
            {
                AddToPCNBitMapTable(ons, serv_info.pseudo_ch, map_index);
            }
            MoveServiceToTop(ons, loc.extra_info.cache_info.cache_index,
                &last_bat_service_index);
        }
        /* Query Next BAT Service */
        bat_svc_index++;
        status = SDBMBATDB_GetDvbServiceInfoByIndex(&serv_info, bat_svc_index);
    }

    if (store_to_persistentstore == TRUE)
    {
        UpdatePCNMapTable(ons);
        ONSUTIL_MarkAllSlotsInPCNMapTable(ons);

        SDBMFAVDB_ConvertBatToOnsService (handle);
        SDBMBLKDB_ConvertBatToOnsService (handle);

        status = OK;
    }

    CalculateNumberOfBATServicesStored(ons);

    return status;
}
#endif

static BOOLEAN IsTransportStreamStored(STORED_SERVICE *ons,
    DELIVERY_DESC *tuning_data, USHORT *found_ts_id)
{
    DELIVERY_DESC   delivery_desc       = {0};
    BOOLEAN         compare             = FALSE;
    DELIVERY_TYPE   delivery_type       = DELIVERY_TYPE_MAX;
    STATUS          status              = ERROR;
    USHORT          ts_id               = 0;
    USHORT          network_id          = 0;

    delivery_type = ONSUTIL_GetStoredDeliveryType(tuning_data->tag);

    status = DeliveryIteratorInit(ons, delivery_type);
    if (status == OK)
    {
        while ((status =/*intentional*/
            DeliveryIteratorNext(ons, &ts_id, &network_id, &delivery_desc)) == OK)
        {
            ONSUTIL_CompareSATDeliveryDescriptor(&delivery_desc,
                &tuning_data[0], &compare);

            if (compare == TRUE)
            {
                /* Transport stream already present, reuse the existing tsid */
                *found_ts_id  = ts_id;
                break;
            }
        }
    }

    return compare;
}

static STATUS DeliveryIteratorNext(STORED_SERVICE* ons,
    USHORT* ts_id, USHORT* network_id, DELIVERY_DESC* desc)
{
    STATUS          status          =   ERROR;
    ONS_DELIVERY   delivery_info   =   {0};
    DISEQC_MODE     disec_mode      =   0;
    UBYTE           nw_info         =   0;

    status = ONSUTIL_DeliveryIterator(ons, ITERATOR_OPERATION_NEXT,
        &delivery_info);

    if (status == OK)
    {
        if (desc != NULL)
        {
            ONSUTIL_ConvertToEPGDelivery(&delivery_info, desc, &disec_mode,
                &nw_info);
        }

        if ((ts_id != NULL) && (network_id != NULL))
        {
            *ts_id = delivery_info.ts_id;
            *network_id = delivery_info.network_id;
        }
    }

    return status;
}

static STATUS DeliveryIteratorInit(STORED_SERVICE* ons,
    DELIVERY_TYPE delivery_type)
{
    STATUS status = ERROR;
    ONS_DELIVERY delivery_info = {0};

    if ((delivery_type < DELIVERY_TYPE_MAX) ||
        (delivery_type == DELIVERY_TYPE_ALL))
    {
        delivery_info.type = delivery_type;

        status = ONSUTIL_DeliveryIterator(ons, ITERATOR_OPERATION_INIT,
            &delivery_info);
    }
    return status;
}
#if 0

static UBYTE GetNITActualVersionFromDB(STORED_SERVICE *ons)
{
    return ons->header->nit_actual_version;
}

static STATUS UpdateDelivery(STORED_SERVICE *ons, USHORT slot,
    DELIVERY_DESC *desc)
{
    STATUS status = ERROR;
    USHORT bucket_index = ONS_INVALID_SLOT_ID;
    DELIVERY_TYPE type = DELIVERY_TYPE_MAX;
    ONS_DELIVERY_BUCKET *bucket = NULL;

    type = ONS_DELIVERY_TYPE(ons->service_info[slot].flag_delivery_type);
    bucket = ONSUTIL_FindDeliveryBucketForSlot(ons,
        ons->service_info[slot].delivery_list_index, type, &bucket_index);

    if (bucket)
    {
        ONSUTIL_UpdateDeliveryDescriptor(type, bucket, bucket_index, desc);
        DBS_LOG_INFO3(("UpdateDelivery: Delivery Type[%d] Bucket Index[%d]",
            type, bucket_index));

        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("UpdateDelivery: Unable to locate the bucket for slot[%d] "
            "delivery type[%d]", slot, type));
    }
    return status;
}

static STATUS RemoveServiceAtSlot(STORED_SERVICE* ons, USHORT slot)
{
    STATUS          status                  =   ERROR;
    USHORT          updated_slots[5]        =   {0};
    USHORT          updated_slots_count     =   0;
    /* Indexes used for updating PCN Map Table */
    USHORT          prev_service_index      =   0;
    USHORT          next_service_index      =   0;
    USHORT          last_free_slot          =   0;
    DELIVERY_TYPE   delivery_type           =   DELIVERY_TYPE_MAX;

    /* Check for Error Condition */
    if (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        delivery_type = ONS_DELIVERY_TYPE(ons->service_info[slot].flag_delivery_type);

            status = RemoveDelivery(ons, ons->service_info[slot].delivery_list_index,
                delivery_type);

            DBS_LOG_INFO3(("RemoveServiceAtSlot: RemoveDelivery: status[%d] "
                "delivery index[%d] delivery type[%d]", status,
                ons->service_info[slot].delivery_list_index, delivery_type));

            prev_service_index = ons->service_info[slot].prev_service;
            next_service_index = ons->service_info[slot].next_service;
            last_free_slot     = ons->header->last_free_slot;

            /* Reset the service data at the slot */
            memset(&ons->service_info[slot], 0,
                sizeof(STORED_SERVICE_INFO) - (sizeof(USHORT) * 2));

            /* Mark the service as invalid */
            ons->service_info[slot].flag_delivery_type = DELIVERY_TYPE_INVALID;

            /* Delete the service at given slot from the Cache list*/
            if ((next_service_index != INVALID_ONS_SERVICE_INDEX) &&
                (prev_service_index != INVALID_ONS_SERVICE_INDEX))
            {
                /* prev_service_index - Needed for not going out of the list */
                /* next_service_index - Needed for not breaking the linked list
                    while deleting the last service when the list is full */
                ons->service_info[prev_service_index].next_service =
                                                            next_service_index;
                updated_slots[updated_slots_count++] = prev_service_index;
            }
            if(next_service_index != INVALID_ONS_SERVICE_INDEX)
            {
                ons->service_info[next_service_index].prev_service =
                                                            prev_service_index;
                updated_slots[updated_slots_count++] = next_service_index;
            }

            /* Link the removed slot to Last used slot, making it the last node
             * in the list */
            ons->service_info[last_free_slot].next_service = slot;
            updated_slots[updated_slots_count++] = last_free_slot;

            ons->service_info[slot].prev_service = last_free_slot;
            /* NULL will point to service at 0th index. */
            ons->service_info[slot].next_service = INVALID_ONS_SERVICE_INDEX;
            updated_slots[updated_slots_count++] = slot;

            /* Update last free slot in Header*/
            ons->header->last_free_slot = slot;

            /* Handle all edge cases. Update the header if necessary. */
            if(slot == ons->header->first_service_slot)
            {
                ons->header->first_service_slot = next_service_index;
            }
            if(slot == ons->header->last_used_slot)
            {
                ons->header->last_used_slot = prev_service_index;
            }

            ons->service_info_map_table[slot].pseudo_ch =
                                                INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
            ONSUTIL_MarkUpdatedSlotsInPCNMapTable(ons, updated_slots,
                updated_slots_count);

            /*De-crement count of services in cache*/
            ons->header->num_services_stored--;
            if (delivery_type < DELIVERY_TYPE_MAX)
            {
                /*De-crement count of services in cache w.r.t. delivery type*/
                ons->num_stored_services[delivery_type]--;
            }

            DBS_LOG_INFO3(("RemoveServiceAtSlot: Service Removed - "
                "No of service stored after removal[%d]",
                ons->header->num_services_stored));
            status = OK;
    }
    return status;
}

static USHORT GetONSListIndexOfSlot(STORED_SERVICE *ons,
    USHORT slot_num)
{
    USHORT          svc_slot        =   0xffff;
    USHORT          list_index      =   0;
    USHORT          ret_list_index  =   INVALID_ONS_SERVICE_INDEX;
    USHORT          count           =   0;

    svc_slot = ons->header->first_service_slot;

    for (count=0; count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED; count++,
            list_index++)
    {
        if(svc_slot == slot_num)
        {
            break;
        }
        /* Traverse to next service in the list.*/
        svc_slot = ons->service_info[svc_slot].next_service;
    }
    if (count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
        ret_list_index = list_index;

    DBS_LOG_INFO3(("GetListIndexOfSlot: List Index for the slot number[%d] is[%d]",
        slot_num, ret_list_index));

    return ret_list_index;
}
#endif

static STATUS RemoveDelivery(STORED_SERVICE* ons, USHORT slot,
    DELIVERY_TYPE type)
{
    STATUS                  status          = ERROR;
    USHORT                  usage_count     = 0;
    ONS_DELIVERY_BUCKET*    bucket          = NULL;
    USHORT                  bucket_index    = ONS_INVALID_SLOT_ID;

    DBS_DECLARE_FUNCTION("RemoveDelivery");
    DBS_LOG_FN_ENTRY();

    bucket = ONSUTIL_FindDeliveryBucketForSlot(ons, slot, type, &bucket_index);

    if (bucket != NULL)
    {
        usage_count = ONSUTIL_DecrementUsageCount(bucket, bucket_index);
        DBS_LOG_INFO3(("RemoveDelivery: Delivery Type[%d] Delivery Index[%d] "
            "New Usage Count [%d]", type, slot, usage_count));
        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("RemoveDelivery: Unable to locate the bucket for "
            "slot[%d] delivery type[%d]", slot, type));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static void InitialiseCache(STORED_SERVICE* ons)
{
#if 0
    USHORT                  slot_index      =   0;
#endif
    USHORT                  max_services    =   0;
    DELIVERY_TYPE           delivery_type   =   DELIVERY_TYPE_SATELLITE;
    ONS_DELIVERY_BUCKET*   bucket          =   NULL;
    ULONG                   bucket_size     =   0;

    max_services = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;

#if 0
    memset(ons->service_info, 0,
    sizeof(STORED_SERVICE_INFO) * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED);

    /* Creating the links to slots in the Cache*/
    for(slot_index=0; slot_index < max_services; slot_index++)
    {
        ons->service_info[slot_index].pseudo_ch_number      = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
        ons->service_info[slot_index].flag_delivery_type    = DELIVERY_TYPE_INVALID;
        ons->service_info[slot_index].prev_service          = slot_index - 1;
        ons->service_info[slot_index].next_service          = slot_index + 1;
    }

    /* Terminating the Cache at Head and Tail of the service list*/
    ons->service_info[0].prev_service                = INVALID_ONS_SERVICE_INDEX;
    ons->service_info[max_services-1].next_service   = INVALID_ONS_SERVICE_INDEX;
#endif

    /* Build Header */
    ons->header->first_service_slot = INVALID_ONS_SERVICE_INDEX;
    ons->header->last_used_slot     = INVALID_ONS_SERVICE_INDEX;
    ons->header->last_free_slot     = max_services - 1;
    ons->header->num_services_stored = 0;
    ons->header->bat_verion = 0;
    ons->header->nit_actual_version = 0;
    ons->header->network_id = 0;
    /* Do not Initialise the content_tag & modifed_time of service info header */

    /* Initialize the Delivery Cache if allocated */
    while (delivery_type < DELIVERY_TYPE_MAX)
    {
        bucket =  ons->delivery_bucket_list[delivery_type];
        while (bucket != NULL)
        {
            bucket_size = ONSUTIL_GetDeliverySize(bucket,
                    DELIVERY_COMPONENT_BUCKET);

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
        bucket = NULL;
        delivery_type++;
    }
}

#if 0
static STATUS AppendNewServiceInDb(STORED_SERVICE *ons,
    ONS_SERVICE_INFO *epg_svc_info, USHORT *new_svc_index)
{
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};
    STATUS status = ERROR;

    status = ONSUTIL_ConvertEPGFormatToStoredFormat(epg_svc_info, &svc_comp);
    if (OK == status)
    {
        status = AddOtherNetworkService(ons, &svc_comp, new_svc_index);
    }

    return status;
}
#endif

#if 0 /* this func is not used commenting becasue of warning */
static STATUS UpdateServiceInDb(STORED_SERVICE *ons, ONS_SERVICE_INFO *epg_svc_info,
    USHORT slot)
{
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};
    STATUS status = ERROR;

    if (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        status = ONSUTIL_ConvertEPGFormatToStoredFormat(
            epg_svc_info, &svc_comp);

        if (OK == status)
        {
            status = SetStoredServiceAtSlot(ons, &svc_comp, slot);

            if (OK == status)
            {
                /*Increment count of services in cache*/
                ons->header->num_services_stored++;
                if (svc_comp.delivery_info.type < DELIVERY_TYPE_MAX)
                {
                    /*Increment count of services in cache w.r.t. delivery type*/
                    ons->num_stored_services[svc_comp.delivery_info.type]++;
                }

            }
        }
    }

    return status;
}
#endif

#if 0
static STATUS UpdateServicePropertiesAtSlot(STORED_SERVICE *ons,
    ONS_SERVICE_INFO *epg_svc_info, USHORT slot)
{
    STATUS status = ERROR;
    STORED_SERVICE_INFO *dest_service = NULL;
    STORED_SERVICE_COMPONENTS svc_comp = {{0}};

    if ((epg_svc_info != NULL) && (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        status = ONSUTIL_ConvertEPGFormatToStoredFormat(epg_svc_info, &svc_comp);
        if (status == OK)
        {
            dest_service = &ons->service_info[slot];
            dest_service->serv_type = svc_comp.svc_info.serv_type;
            dest_service->flag_delivery_type = svc_comp.svc_info.flag_delivery_type;
            APIStrnCpy(dest_service->serv_name, svc_comp.svc_info.serv_name,
                EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);
            dest_service->genre_type = svc_comp.svc_info.genre_type;
            dest_service->record_replay_info = svc_comp.svc_info.record_replay_info;
            dest_service->pseudo_ch_number = svc_comp.svc_info.pseudo_ch_number;
        }
    }

    DBS_LOG_INFO3(( "UpdateServicePropertiesAtSlot: slot[%d] status[%d]",
        slot, status));
    return status;
}

static STATUS Rollback(STORED_SERVICE *ons)
{
    STATUS status = ERROR;

    InitialiseCache(ons);
    status = ReadCache(ons);

    /* Reset PCN Map Table to reset updated slot bits.
        This sets the number of updated slots to Zero */
    ResetPCNMapTable(ons);

    /* Genrerate the Pseudo Channel Numbers for the services */
    UpdatePCNMapTable(ons);

    DBS_LOG_INFO3(( "Rollback: Other Network List Rolled back - status[%d]", status));
    return status;
}
#endif

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static BOOLEAN DeliveryIteratorIsAlternateFreqPresent(STORED_SERVICE *ons)
{
    STATUS          status          =   ERROR;
    ONS_DELIVERY   delivery_info   =   {0};
    BOOLEAN         is_alt_freq     =   FALSE;

    status = ONSUTIL_DeliveryIterator(ons, ITERATOR_OPERATION_CURRENT,
        &delivery_info);

    if(status == OK)
    {
        if( (delivery_info.type == DELIVERY_TYPE_TERRESTRIAL) &&
            (delivery_info.delivery.ter.mfn_next_index != ONS_INVALID_SLOT_ID) )
        {
                is_alt_freq = TRUE;
        }
        else if( (delivery_info.type == DELIVERY_TYPE_TERRESTRIAL2) &&
            (delivery_info.delivery.ter2.mfn_next_index != ONS_INVALID_SLOT_ID) )
        {
                is_alt_freq = TRUE;
        }
        else if( (delivery_info.type == DELIVERY_TYPE_ISDB_TERRESTRIAL) &&
            (delivery_info.delivery.isdbt.mfn_next_index != ONS_INVALID_SLOT_ID) )
        {
            is_alt_freq = TRUE;
        }
    }
    return is_alt_freq;
}

static void DeliveryIteratorGetAlternateFreqList(STORED_SERVICE *ons,
    ULONG *freq, USHORT *freq_count)
{
    STATUS              status            = ERROR;
    ONS_DELIVERY       delivery_info     = {0};
    USHORT              count             = 0;
    USHORT              mfn_next_index    = 0;

    status = ONSUTIL_DeliveryIterator(ons, ITERATOR_OPERATION_CURRENT,
        &delivery_info);

    if (status == OK)
    {
        /* Adding all frequency, including first best frequency */
        while (count < *freq_count)
        {
            freq[count] = ONSUTIL_GetDeliveryFrequency(delivery_info);
            count++;
            mfn_next_index = ONSUTIL_GetMfnNextIndexFromDelivery(&delivery_info);
            if (mfn_next_index == ONS_INVALID_SLOT_ID)
            {
                break;
            }
            ONSUTIL_GetStoredDeliveryAtSlot(ons, mfn_next_index,
                delivery_info.type, &delivery_info);
        }
    }
    *freq_count = count;
}

#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

#if 0
static STATUS GetServiceNameBySlot(STORED_SERVICE *ons, USHORT slot,
    UBYTE *serv_name, USHORT *size)
{
    STATUS status = ERROR;

     if ((EPGE_MAX_OTHER_NETWORK_SERVICES_STORED > slot) && (0 < *size ))
    {
        if (*size > sizeof(ons->service_info[slot].serv_name))
        {
            *size = sizeof(ons->service_info[slot].serv_name);
        }

        memcpy(serv_name, ons->service_info[slot].serv_name,
            *size);

        serv_name[(*size) - 1] = '\0';
        status = OK;
    }

    return status;
}
#endif

#if 0
static STATUS GetDVBServiceExtendedInfoByLocator (STORED_SERVICE *ons,
    EXTENDED_DVB_SERVICE_INFO *ext_service_info, LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    ONS_SERVICE_INFO ons_info = {{{0}}};
    USHORT length = 0;

    if( (serv_loc != NULL) && (ext_service_info != NULL) )
    {
        status = GetONSInfoFromLocator(ons, serv_loc, &ons_info);
    }

    if(status == OK)
    {
        APIStrLen((const UBYTE *)(ons_info.short_name), &length);
        if(length > ext_service_info->title_length)
        {
            length = ext_service_info->title_length;
        }

        APIStrnCpy((UBYTE *)(ext_service_info->title),
                   (const UBYTE *)(ons_info.short_name), length);
        ext_service_info->title_length = (UBYTE)length;
        DBS_LOG_INFO3(("GetDVBServiceExtendedInfoByLocator: "
            "ONSInfo is retrieved from the list - Service Name[%s]",
            ons_info.short_name));
    }
    else
    {
        DBS_LOG_ERROR(("GetDVBServiceExtendedInfoByLocator: "
            "Invalid other Network Service information retrieved"));
    }

    return status;
}
#endif

static STATUS FlushOtherNwNITSections(void)
{
    STATUS status = ERROR;
    UBYTE *nit_data = NULL;

    DBS_DECLARE_FUNCTION("FlushOtherNwNITSections");
    DBS_LOG_FN_ENTRY();

    nit_data = (UBYTE *)DP_Malloc(EMPTY_NIT_O_LEN);
    if (nit_data != NULL)
    {
        memset(nit_data, 0, EMPTY_NIT_O_LEN);
        InitEmptyNitBuffer(nit_data);
        /* Flush NIT subtable - It will flush all the sections */
        status = APIRegisterSupplementarySection (nit_data);
        DBS_LOG_INFO3(("FlushOtherNwNITSections: "
            "APIRegisterSupplementarySection: return status[%d]", status));

        DP_Free(nit_data);
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

static USHORT GetOnStoredTotalDeliveryCount(STORED_SERVICE* ons)
{
    USHORT count = 0;

    DBS_DECLARE_FUNCTION("GetOnStoredTotalDeliveryCount");
    DBS_LOG_FN_ENTRY();

    count = ONSUTIL_GetTotalDeliveryCount(ons, MASK_DELIVERY_COUNT_UNIQUE);
    if (count > 0)
    {
        /* Iterator will be created for all types of delivery descriptors */
        DeliveryIteratorInit(ons, DELIVERY_TYPE_ALL);
    }

    DBS_LOG_INFO3(("GetOnStoredTotalDeliveryCount: count[%d]", count));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return count;
}

static STATUS GetNextDeliveryInformation(STORED_SERVICE* ons,
    DELIVERY_INFO *delivery_info, USHORT ts_index, USHORT* ts_id,
    USHORT* network_id, DELIVERY_DESC* desc)
{
    STATUS status = ERROR;

    if (delivery_info == NULL)
    {
        status = DeliveryIteratorNext(ons, ts_id, network_id, desc);
    }
    else
    {
        *ts_id = delivery_info[ts_index].ts_id;
        *network_id = delivery_info[ts_index].network_id;
        memcpy(desc, &delivery_info[ts_index].delivery_desc, sizeof(DELIVERY_DESC));
        /* By default returned as OK always, since its application provided
         * information */
        status = OK;
    }

    return status;
}

static USHORT GetMaxStoredONSByDeliveryType(ULONG del_type)
{
    USHORT max_stored_ons = 0;
    STATUS status = ERROR;
    USHORT range_idx = 0;
    USHORT list_size = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    DBS_DECLARE_FUNCTION("GetMaxStoredONSByDeliveryType");
    DBS_LOG_FN_ENTRY();

    list_size = GetRowCountOfPCNOrderingTable();

    /* Local varibale list_size is used instead of f_pcn_bit_map.listsize bcoz
     * f_pcn_bit_map get initialized in ONSIM_Init, but this API is being called
     * before that ONSTORE_Init */
    for (range_idx = 0; range_idx < list_size; range_idx++)
    {
        status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
                    &pcn_range, &type);
        if ((status == OK) && (type == ONS_CLIENT_PCN_ORDERING_TYPE_DELIVERY_TYPE))
        {
            if ((del_type & pcn_range->type_mask) == del_type)
            {
                max_stored_ons = (pcn_range->end_PCN - pcn_range->start_PCN) + 1;
                break;
            }
        }
    }

    DBS_LOG_INFO3(("GetMaxStoredONSByDeliveryType: count[%d]", max_stored_ons));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return max_stored_ons;
}

static void ResetNumStoredServiceCounter(STORED_SERVICE* ons,
    DELIVERY_TYPE del_type)
{
    ons->num_stored_services[del_type] = 0;
}

static void SetNumStoredServiceCounter(_in_ STORED_SERVICE* ons)
{
#if 0
    USHORT count = 0;
    USHORT slot = 0;
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_SATELLITE;

    slot = ons->header->first_service_slot;
    for (count = 0; (count < ons->header->num_services_stored) &&
            (count < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED) &&
            (slot != INVALID_ONS_SERVICE_INDEX); count++, slot++)
    {
        delivery_type = ONS_DELIVERY_TYPE(ons->service_info[slot].flag_delivery_type);
        if (delivery_type < DELIVERY_TYPE_MAX)
        {
            ons->num_stored_services[delivery_type]++;
        }
    }
#endif
}

static void ValidateMaxONSStoredCount(void)
{
    USHORT max_num_stored_serv = 0;
    USHORT temp_max_num_stored_serv = 0;
    ULONG srv_del_type = 0;
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_SATELLITE;

    DBS_DECLARE_FUNCTION("ValidateMaxONSStoredCount");
    DBS_LOG_FN_ENTRY();

    while (delivery_type < DELIVERY_TYPE_MAX)
    {
        ONSUTIL_ConvertDeliveryTypeToServiceDeliveryType(delivery_type,
            &srv_del_type);

        temp_max_num_stored_serv = GetMaxStoredONSByDeliveryType(srv_del_type);
        max_num_stored_serv = temp_max_num_stored_serv + max_num_stored_serv;
        delivery_type++;
    }
    if (max_num_stored_serv > EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        DBS_LOG_ERROR(("ValidateMaxONSStoredCount: max_num_stored_serv exceeds "
            "EPGE_MAX_OTHER_NETWORK_SERVICES_STORED"));
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

#ifdef FEATURE_BISS
static void RefreshBISSListOnFTAUpdate(_out_ NVRAM_BISS_CONFIG *biss_list,
        _out_ BOOLEAN *is_bisslist_refreshed)
{
    STATUS status = ERROR;
    USHORT nvram_index = 0;
    LOCATOR locator = {0};
    USHORT srv_index = 0;
    BOOLEAN ch_found = FALSE;

    *is_bisslist_refreshed = FALSE;
    status = STORAGE_API_GetBissConfigList(biss_list);
    if (status == OK)
    {
        for (nvram_index = EPGE_NV_BISS_START_USER_INDEX;
            (nvram_index < EPGE_NV_MAX_BISS_WORDS); nvram_index++)
        {
            if ((biss_list[nvram_index].service_id != 0) && (biss_list[nvram_index].original_network_id ==
                CLIENT_NIT_OTHER_NETWORK_ID))
            {
                /*Preparing locator*/
                locator.loc.srv_ref.service_id = biss_list[nvram_index].service_id;
                locator.loc.srv_ref.original_network_id = biss_list[nvram_index].original_network_id;
                locator.loc.srv_ref.transport_stream_id = biss_list[nvram_index].transport_stream_id;

                status = DBUTIL_IsServicePresentInONSStored(&locator, &ch_found);
                if ((OK == status) && (ch_found == FALSE))
                {
                    biss_list[nvram_index].service_id = 0;
                    biss_list[nvram_index].original_network_id = 0;
                    biss_list[nvram_index].transport_stream_id = 0;
                    biss_list[nvram_index].biss_key_type = 0;
                    *is_bisslist_refreshed = TRUE;
                }
            }
        }
    }
}
#endif

BOOLEAN ONSDB_IsPCNInClientOrderingRange(USHORT pseudo_ch, USHORT *client_pcn_map_index)
{
    BOOLEAN is_fta = FALSE;

    STATUS status = ERROR;
    USHORT range_idx = 0;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    DBS_DECLARE_FUNCTION("ONSDB_IsPCNInClientOrderingRange");
    DBS_LOG_FN_ENTRY();

    status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
        &pcn_range, &type);

    if (OK == status)
    {
        do {
            if ((pcn_range != NULL) && (pcn_range->valid_bit == TRUE) &&
                (pseudo_ch >= pcn_range->start_PCN) && (pseudo_ch <= pcn_range->end_PCN) &&
                (ONS_CLIENT_PCN_ORDERING_TYPE_NONE != type) && (NULL != client_pcn_map_index))
            {
                is_fta = TRUE;
                *client_pcn_map_index = range_idx;
                break;
            }

            range_idx++;
            status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
                &pcn_range, &type);
        }while (OK == status);
    }
    else
    {
        if (pseudo_ch >= CLIENT_GetFTABaseChannelNumber())
        {
            is_fta = TRUE;
        }
    }

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_fta;
}

USHORT* AllocPCNOffsetArray(void)
{
    USHORT *pcn_offsets = NULL;
    USHORT pcn_array_size = 0;

    /* '+1' to add FTA basechannel number by default if pcn range not defined by client */
    pcn_array_size = GetRowCountOfPCNOrderingTable() + 1;
    if (0 < pcn_array_size)
    {
        pcn_offsets = DP_Malloc(pcn_array_size * sizeof(USHORT));
        if (NULL != pcn_offsets)
        {
            memset(pcn_offsets, 0, (pcn_array_size * sizeof(USHORT)));
        }
    }

    return pcn_offsets;
}

void FreePCNOffsetArray(USHORT *pcn_offset_arr)
{
    /* Frees the memory if it is not NULL */
    if (NULL != pcn_offset_arr)
    {
        DP_Free((void *)pcn_offset_arr);
    }
}

STATUS UpdatePCN(_in_ DBS_SERVICE_INFO *svc_info,
    _in_out_ USHORT *pcn_offsets, _out_ USHORT *pcn)
{
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;
    USHORT range_idx = 0;
    STATUS status = OK;

    DBS_DECLARE_FUNCTION("UpdatePCN");
    DBS_LOG_FN_ENTRY();

    if ((pcn == NULL) || (NULL == pcn_offsets) || (NULL == svc_info))
    {
        status = ERROR;
    }
    else
    {
        while(OK == (status = CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
                &pcn_range, &type)))
        {
            if ((NULL != pcn_range) && (TRUE == pcn_range->valid_bit))
            {
                if (type == ONS_CLIENT_PCN_ORDERING_TYPE_SERVICE_TYPE)
                {
                    if((svc_info->serv_type & pcn_range->type_mask) == svc_info->serv_type)
                    {
                        break;
                    }
                }
                else if (type == ONS_CLIENT_PCN_ORDERING_TYPE_DELIVERY_TYPE)
                {
                    if ((svc_info->delivery_type & pcn_range->type_mask)
                        == svc_info->delivery_type)
                    {
                        break;
                    }
                }
            }

            range_idx++;
        }

        if (OK == status)
        {
            *pcn = pcn_range->start_PCN + pcn_offsets[range_idx];
            pcn_offsets[range_idx]++;
        }
        else
        {
            *pcn = (CLIENT_GetFTABaseChannelNumber() + pcn_offsets[range_idx]);
            pcn_offsets[range_idx]++;
            status = OK;
        }
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

