/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/

/*! \file ons_db.h
 *  \brief
 *  Interface to deal with Other Network Service Service cache maintanence
 *  and persistent storage
 *
 *  \author
 *  \see
 */


#ifndef _SDBM_ONSDB_H_
#define _SDBM_ONSDB_H_

/* Other Network Service Module Specific Debugs */
#ifdef _DEBUG
#define ONS_ENABLE_DEBUG_ASSERT
#endif

/*#define ONS_ENABLE_CONTENT_DBG*/
/*#define ONS_ENABLE_CONTENT_DBG_ALL_CONTENTS*/

/* Other Network Service Module Specific Debugs Definitions */
#ifdef ONS_ENABLE_CONTENT_DBG_ALL_CONTENTS
#ifndef ONS_ENABLE_CONTENT_DBG
#define ONS_ENABLE_CONTENT_DBG
#endif
#endif

#ifdef ONS_ENABLE_CONTENT_DBG
#define CONTENT_DBG(x) printf x;printf("\n");
#else
#define CONTENT_DBG(x)
#endif

#ifdef ONS_ENABLE_DEBUG_ASSERT
#define SDBM_ONSDB_ASSERT (((STORED_SERVICE_INFO*)0)->checksum++)
#else
#define SDBM_ONSDB_ASSERT
#endif /* ONS_ENABLE_DEBUG_ASSERT */

/* File related macros */
#define ONS_FFS_MAX_FILE_NAME_LEN       (32)
#define ONS_FFS_SERVICE_INFO_FILE_NAME  ("FTA_3_SER_00.bin")
#define ONS_FFS_SAT_INITIAL_FILE_NAME   ("FTA_3_SAT_00.bin")
#define ONS_FFS_CAB_INITIAL_FILE_NAME   ("FTA_3_CAB_00.bin")
#define ONS_FFS_TER_INITIAL_FILE_NAME   ("FTA_3_TER_00.bin")
#define ONS_FFS_IP_INITIAL_FILE_NAME    ("FTA_3_IPX_00.bin")
#define ONS_FFS_TER2_INITIAL_FILE_NAME  ("FTA_3_TE2_00.bin")
#define ONS_FFS_ISDBT_INITIAL_FILE_NAME ("FTA_3_IST_00.bin")
#define ONS_FFS_ATSCT_INITIAL_FILE_NAME ("FTA_3_ATT_00.bin")

#define ONS_DELIVERY_BUCKET_RESET_FLAG              (2)
#define ONS_DELIVERY_BUCKET_SIZE_IN_FILE    (sizeof(SDBM_DELIVERY_BUCKET) - (sizeof(ULONG) * 3))
#define ONS_DELIVERY_TYPE(type)             (STORED_SERVICE_INFO_FLAG_DELIVERY_MASK & (type))

/* Numeric Constants for ISTBT Frequency conversion */
#define ONS_ISDBT_CONVERSION_FACTOR_DIV         (100000)
#define ONS_ISDBT_CONVERSION_FACTOR_MUL         (7)

/* FFS File version Details */
/* Service file version is started from 14 specifying the new attempt to keep
   the file version with ENGINE to make use for internal mapper decisions,
   External mapper might not be needed as of today*/
#define ONS_FFS_SERVICE_FILE_VERSION_INITIAL        (14)

/* In this FFS file version, the network id value is mapperd to satellite id
   At the beginning the corresponding mapper is started , if the box
   ffs file version is less than the current FFS version */
#define ONS_FFS_SERVICE_FILE_VERSION_15             (15)

/*This Current FFS file version */
#define ONS_FFS_SERVICE_FILE_VERSION_CURRENT        (ONS_FFS_SERVICE_FILE_VERSION_15)

#define SERVICE_NOT_FOUND_MAX_MASK          (0x03)
#define SERVICE_NOT_FOUND_RESET_MASK        (0xFC)

/* Mask values to determine the 'flag_delivery_type' present in the
   STORED_SERVICE_INFO */
#define STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK  (0x80)
#define STORED_SERVICE_INFO_FLAG_EIT_PF_MASK        (0x40)
#define STORED_SERVICE_INFO_FLAG_EIT_SC_MASK        (0x20)
#define STORED_SERVICE_INFO_FLAG_DELIVERY_MASK      (0x0f)
/* FLAG value for delivery bucket modification */
#define ONS_DELIVERY_BUCKET_MODIFIED_FLAG           (1)

/* FLAG value for delivery modification */
#define ONS_DELIVERY_MODIFIED_MASK                  (0x80)

/* Mask & shift values to determine the 'flag' present in the
   SDBM_SATELLITE_DELIVERY */
#define DELIVERY_SAT_POLARISATION_MASK          (0x01)
#define DELIVERY_SAT_ROLL_OFF_FACTOR_MASK       (0x18)
#define DELIVERY_SAT_MODULATION_MASK    		(0x1F)
#define DELIVERY_SAT_MODULATION_SHIFT           (1)
#define DELIVERY_SAT_WEST_EAST_MASK             (0x01)
#define DELIVERY_SAT_WEST_EAST_SHIFT            (7)
/* Mask & shift values to determine the 'symbol_rate_fec_inner' present in
   the SDBM_SATELLITE_DELIVERY */
#define DELIVERY_SAT_SYMBOL_RATE_SHIFT          (4)
#define DELIVERY_SAT_SYMBOL_RATE_MASK           (0x0fffffff)
#define DELIVERY_SAT_FEC_INNER_MASK             (0x0f)

/* Mask & shift values to determine the 'fec_inner_outer' present in the
   SDBM_CABLE_DELIVERY */
#define DELIVERY_CAB_FEC_MASK                   (0x0f)
#define DELIVERY_CAB_FEC_INNER_SHIFT            (0x04)

/* Mask & shift values to determine the 'hie_cons_trans' present in the
   SDBM_TERRESTRIAL_DELIVERY */
#define DELIVERY_TER_HEIRARCHY_MASK             (0x07)
#define DELIVERY_TER_HEIRARCHY_SHIFT            (0x05)
#define DELIVERY_TER_CONSTEL_MASK               (0x03)
#define DELIVERY_TER_CONSTEL_SHIFT              (0x03)
#define DELIVERY_TER_TRANS_MODE_MASK            (0x03)
#define DELIVERY_TER_TRANS_MODE_SHIFT           (0x01)
#define DELIVERY_TER_OTHER_FREQ_FLAG_MASK       (0x01)

/* Mask & shift values to determine the 'code_rate_guard' present in the
   SDBM_TERRESTRIAL_DELIVERY */
#define DELIVERY_TER_CODE_RATE_HIGH_MASK        (0x07)
#define DELIVERY_TER_CODE_RATE_HIGH_SHIFT       (0x05)
#define DELIVERY_TER_CODE_RATE_LOW_MASK         (0x07)
#define DELIVERY_TER_CODE_RATE_LOW_SHIFT        (0x02)
#define DELIVERY_TER_GUARD_INTERVAL_MASK        (0x03)
#define DELIVERY_TER_GUARD_INTERVAL_SHIFT       (0x00)

/*Mask & shift values to determine the 'bandwidth_other_freq_flag'
   present in the SDBM_TERRESTRIAL2_DELIVERY*/
#define DELIVERY_TER2_BANDWIDTH_MASK            (0x0f)
#define DELIVERY_TER2_BANDWIDTH_SHIFT           (0x01)
#define DELIVERY_TER2_OTHER_FREQ_FLAG_MASK      (0x01)

/*Mask & shift values to determine the 'guard_trans_iomode'
   present in the SDBM_TERRESTRIAL2_DELIVERY*/
#define DELIVERY_TER2_GUARD_INTERVAL_MASK       (0x07)
#define DELIVERY_TER2_GUARD_INTERVAL_SHIFT      (0x05)
#define DELIVERY_TER2_TRANS_MODE_MASK           (0x07)
#define DELIVERY_TER2_TRANS_MODE_SHIFT          (0x02)
#define DELIVERY_TER2_IO_MODE_MASK              (0x03)

/* Mask values to determine the 'flag' present in the
   SDBM_TERRESTRIAL_DELIVERY
   Only first delivery entry will be marked as mfn scan found delivery
   and not the additional deliveries */
#define DELIVERY_TER_FLAG_FOUND_IN_MFN_SCAN             (0x01)
#define DELIVERY_TER_FLAG_FIRST_IN_MULTIPLE_FREQ_LIST   (0x02)


#define ONS_GENRE_MASK  (1)
#define INVALID_TS_ID   (0)
#define INVALID_NW_ID   (0)

#define SET_OTHER_NETWORK_SERVICE_BIT               (0x8000)

#if 0
typedef enum
_OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE
{
    OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE_BLOCK,
    OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE_RECORD
} OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE;
#endif

/* Other Network Chaneel Info
   Stores the mapping between cache and pseudo channel number and other required
   channel info */
typedef struct _ONS_CHANNEL_INFO
{
    SERVICE_CHANNEL_NUM     pseudo_ch;      /* Auto generated channel number */
    UBYTE                   serv_status;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    USHORT                  serv_user_info;
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
} ONS_CHANNEL_INFO;

/* Service Info Header
   Size = 12 bytes + 4 bytes time + 16 bytes reserved*/
typedef struct _STORED_SERVICE_HEADER
{
    UBYTE    checksum;
    UBYTE    file_version;
    USHORT first_service_slot;
    USHORT last_used_slot;
    USHORT last_free_slot;
    USHORT num_services_stored;
    UBYTE    content_tag;
    UBYTE    bat_verion;     /* BAT Table version when last scan performed */
    ULONG   modified_time;          /* Time of writing (commit) the file */
    USHORT service_name_len;       /* Size of service name in the file */
    UBYTE  nit_actual_version;  /*whenever there is a change in the nit
                                  version MFN scan should be performed
                                  for this purpose we are storing it.*/
    UBYTE  reserved_2;
    USHORT network_id;

    USHORT reserved_3;
    ULONG  reserved_4;
    ULONG  reserved_5;

} STORED_SERVICE_HEADER;

/* Service Info Schema for Content Tag = ONS_CONTENT_TAG_1
   24 bytes if EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME = 11
   flag_delivery_type - from MSB = 0th bit - free ca mode,
                        next 1st bit - eit pf flag,
                        next 1 bit - eit sc flag
                        next 1 bit - Not used
                        next 4 bits -  delivery tye*/
typedef struct _STORED_SERVICE_INFO_TAG_1
{
    UBYTE       checksum;
    UBYTE       serv_type;
    USHORT      next_service;
    USHORT      service_id;
    USHORT      delivery_list_index;
    UBYTE       serv_name[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME];
                        /* need to increase carefully - should follow pattern
                            (like 11, 15, 31 [(n * 4) -1]) */
    UBYTE       flag_delivery_type;
    ULONG       reserved;

} STORED_SERVICE_INFO_TAG_1;

/* Service Info Schema for Content Tag = ONS_CONTENT_TAG_2
   28 bytes if EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME = 11
   flag_delivery_type - from MSB = 0th bit - free ca mode,
                        next 1st bit - eit pf flag,
                        next 1 bit - eit sc flag
                        next 1 bit - Not used
                        next 4 bits -  delivery tye*/
typedef struct _STORED_SERVICE_INFO_TAG_2
{
    UBYTE       checksum;
    UBYTE       serv_type;
    USHORT      next_service;
    USHORT      service_id;
    USHORT      delivery_list_index;
    UBYTE       serv_name[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME];
    USHORT      pseudo_ch_number;
    UBYTE       flag_delivery_type;
    UBYTE       not_found_counter;
    USHORT      genre_type;
    UBYTE       record_replay_info;
    UBYTE       reserved_2;

} STORED_SERVICE_INFO_TAG_2;

/* Service Info Schema for Cache
   28 bytes where EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME = 11 */
typedef struct _STORED_SERVICE_INFO
{
    UBYTE       checksum;
    UBYTE       serv_type;
    USHORT      pseudo_ch_number;
    USHORT      service_id;
    USHORT      delivery_list_index;
    UBYTE       serv_name[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME]; /* should be multiples of 4 */
    UBYTE       flag_delivery_type;
    UBYTE       not_found_counter;  /* Bit 0-1: Counter for not found services.
                                                0=Found, !0=Not Found
                                       Bit 2-7: Not used */
    UBYTE       record_replay_info;
    USHORT      genre_type;
    USHORT      prev_service;       /* Should be at the end only */
    USHORT      next_service;

} STORED_SERVICE_INFO;

/* Terrestrial header info - see SDBM_DELVIERY_HEADER_INFO for the usage */
typedef struct _SDBM_TERRESTRIAL_HEADER_INFO
{
    UBYTE  nit_actual_version;

} SDBM_TERRESTRIAL_HEADER_INFO;

/* As the header info stored for satellite, cable & terrestrial are common, for
   accessing the header info and wrtiting back the modified header info in to
   the bucket (file) use this common base structure */
typedef struct _DELIVERY_HEADER_BASE
{
    ULONG reserved_2;
    ULONG reserved_3;
    ULONG reserved_4;
    ULONG reserved_5;

 } DELIVERY_HEADER_BASE;

/* Delivery Header information
   16 bytes of information has been used to store the header information for
   a delivery type, this information content may vary based on the delivery
   type, this structure contains the common header information details */
typedef struct _SDBM_DELVIERY_HEADER_INFO
{
    DELIVERY_TYPE   type;
    union
    {
        DELIVERY_HEADER_BASE base;
        SDBM_TERRESTRIAL_HEADER_INFO ter_header;
    } header;

} SDBM_DELVIERY_HEADER_INFO;

/* Other Network Cache Info
   Master repoistory which contains all the cache information like service info,
   delivery info, filter info, stored service map table info */
typedef struct _STORED_SERVICE
{
    STORED_SERVICE_HEADER       *header;
    STORED_SERVICE_INFO         *service_info;
    SDBM_DELIVERY_BUCKET        *delivery_bucket_list[DELIVERY_TYPE_MAX];
    USHORT num_stored_services[DELIVERY_TYPE_MAX];
    ONS_CHANNEL_INFO            *service_info_map_table;
                                /* Service info map which has pseudo channel,
                                basic service info & modified service info*/
    BOOLEAN                     is_cache_reset;
    SDBM_ONS_ERROR              reset_reason;
    SDBM_DB_INFO                info;
} STORED_SERVICE;

/* Stored Service Info (includes service & delivery details)
   Service Refrence is part of two different strucutres, for easy access,
   it has been copied to a new entry */
typedef struct _STORED_SERVICE_COMPONENTS
{
    SERVICE_REF             srv_ref;
    STORED_SERVICE_INFO     svc_info;
    SDBM_DELIVERY           delivery_info;

} STORED_SERVICE_COMPONENTS;

/*****************************************************************************
* Function Name :   SDBMONSDB_InitGlobals
* Description   :   Initialises the Other Network Storage Global variables
*
* Parameters    :   None
*
* Returns       :   Void
*****************************************************************************/
void SDBMONSDB_InitGlobals(void);


/*****************************************************************************
* Function Name :   SDBMONSDB_RunFlashMapper
* Description   :   Runs the Flash mapper (old flash file formats. Flash Mapper
*                   for ONS has to be run before calling persistent store init
*                   because reset settings other network servives will try to
*                   write the flash file, since the mapper is not executed,
*                   write will fail and other network service will not be reset.
*                   To avoid this, run flash mapper before all inits.
*
* Parameters    :   None
*
* Returns       :   Void
*****************************************************************************/
void SDBMONSDB_RunFlashMapper(void);


/*****************************************************************************
*
* Function Name :   SDBMONSDB_Init
* Description   :   Initialises the Other Network Storage and read the
*                   persistent data and updates the cahce
*
* Parameters    :   None
*
* Returns       :   STATUS - if not OK, Other Network Cache is not read
*                   from persistent storage
*
*****************************************************************************/
STATUS SDBMONSDB_Init(SDBM_CLIENT_HANDLE handle);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_GetONSServiceAtSlot
* Description   :   Get the stored service info in EPG format at the given slot
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : slot - Slot to fetch the service in the list
*                   OUT: epg_svc_info - epg service info
*
* Returns       :   STATUS - if not OK, Error fetching the service info
*
*****************************************************************************/
STATUS SDBMONSDB_GetONSServiceAtSlot(SDBM_CLIENT_HANDLE handle, USHORT slot,
    ONS_SERVICE_INFO* ons_svc_info);

STATUS SDBMONSDB_GetONSInfoFromLocator(SDBM_CLIENT_HANDLE handle, LOCATOR *loc,
    ONS_SERVICE_INFO *ons_svc_info);

STATUS SDBMONSDB_UpdateTableVersion(SDBM_CLIENT_HANDLE handle,
    USHORT table_type, UBYTE version);

STATUS SDBMONSDB_UpdateNITActualID(SDBM_CLIENT_HANDLE handle, USHORT table_type,
    USHORT table_id);

STATUS SDBMONSDB_GetServiceAvailablityBySlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot, BOOLEAN *is_available);

STATUS SDBMONSDB_GetEPGServiceInfoByIndex(SDBM_CLIENT_HANDLE handle,
    EPG_SERVICE_INFO *serv_info, USHORT slot);

STATUS SDBMONSDB_GetServiceLocatorByIndex(SDBM_CLIENT_HANDLE handle,
    LOCATOR *service_locator, USHORT slot);

STATUS SDBMONSDB_MoveService(SDBM_CLIENT_HANDLE client_handle,
    USHORT cur_index, USHORT to_index, BOOLEAN is_moving_to_last_index);

STATUS SDBMONSDB_SwapServicesAt(SDBM_CLIENT_HANDLE client_handle,
    USHORT svc1_slot, USHORT svc2_slot);

STATUS SDBMONSDB_GetOtherNetworkServiceStoredStatus(
    SDBM_CLIENT_HANDLE client_handle, LOCATOR* locator, USHORT *slot,
    BOOLEAN *is_stored);

STATUS SDBMONSDB_FindNearestChannelNumber(SDBM_CLIENT_HANDLE handle,
    SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *ons_chan_num,
    BOOLEAN *ch_found);

STATUS SDBMONSDB_GetSlotIndexFromChannelNumber(SDBM_CLIENT_HANDLE handle,
    USHORT pseudo_channel_num, BOOLEAN find_nearest_serv, USHORT *slot);

STATUS SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(SDBM_CLIENT_HANDLE handle,
    USHORT slot, USHORT *pseudo_chanel_num);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_GetStoredServiceContainer
* Description   :   Get the Other Network Cache Info which acts as entry to
*                   all types of cache information for stored entries
*
* Parameters    :   None
*
* Returns       :   STORED_SERVICE* - Cache Info
*
*****************************************************************************/
STORED_SERVICE* SDBMONSDB_GetStoredServiceContainer(void);

STATUS SDBMONSDB_InitialiseBlockedInfoInOnsChannelInfo(SDBM_CLIENT_HANDLE handle,
    BOOLEAN flush);

STATUS SDBMONSDB_InitialiseFavouriteInfoInOnsChannelInfo(SDBM_CLIENT_HANDLE handle,
    BOOLEAN flush);

#ifdef FEATURE_SKIPPED_SERVICE
STATUS SDBMONSDB_InitialiseSkippedInfoInOnsChannelInfo(SDBM_CLIENT_HANDLE handle,
    BOOLEAN flush);
#endif /* FEATURE_SKIPPED_SERVICE */

STATUS SDBMONSDB_ProcessServiceGenre(SDBM_CLIENT_HANDLE handle,
    DVB_SERVICE_GENRE_INFO *service_genre_info, USHORT slot, BOOLEAN *service_found);

STATUS SDBMONSDB_CheckIfServiceLocatorIsInTable(SDBM_CLIENT_HANDLE handle,
    LOCATOR *locator, USHORT *serv_index, BOOLEAN *service_found);

STATUS SDBMONSDB_GetFirstBroadcasterNetworkService(SDBM_CLIENT_HANDLE handle,
    LOCATOR *serv_loc, SERVICE_TYPE svc_type);

STATUS SDBMONSDB_GetDeliveryList(SDBM_CLIENT_HANDLE handle,
    USHORT *max_num_ts, DELIVERY_DESC *delivery_desc,
    UBYTE delivery_tag);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_RemoveDeliveryList
* Description   :   Remove the delivery list for the given delivery type based
*                   on a operation mask
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : delivery_type - Delivery Type
*                   IN : mask - Operation mask for removing delivery
*
* Returns       :   STATUS - if not OK, Error in removing delivery list
*
*****************************************************************************/
STATUS SDBMONSDB_RemoveDeliveryList(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE delivery_type, ULONG mask);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_AddEPGDelivery
* Description   :   Add the delivery descriptor to the correponding delivery
*                   list, check if already present, if present increment the
*                   usage count and return the index, if not present add it at
*                   the first free slot in the list, increment the delivery
*                   count in header and return the index
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : desc_info - EPG format Delivery descriptor info to add
*                   IN : mask - Addition mask (added by MFN scan or service )
*
* Returns       :   USHORT - Index in the delivery list (across all buckets)
*
*****************************************************************************/
STATUS SDBMONSDB_AddEPGDelivery(SDBM_CLIENT_HANDLE handle,
    DELIVERY_DESC_INFO* desc_info, ULONG mask, USHORT *desc_index);

STATUS SDBMONSDB_WriteCacheInDB(SDBM_CLIENT_HANDLE handle,
    ULONG modified_slot_count, USHORT* modified_slots);

STATUS SDBMONSDB_GetEPGDeliveryBucket(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE delivery_type, SDBM_DELIVERY_BUCKET **bucket);

STATUS SDBMONSDB_GetEPGDeliveryBucketUsageCount(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, USHORT *count);

STATUS SDBMONSDB_IsAdditionalDelivery(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, BOOLEAN *is_add_delvery);

STATUS SDBMONSDB_IsFoundInMFNScan(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, BOOLEAN *is_found);

STATUS SDBMONSDB_GetEPGDeliveryInfo(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    SDBM_DELIVERY* delivery_info);

STATUS SDBMONSDB_GetTsNwIdMatchingStatus(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, USHORT ts_id,
    USHORT network_id, BOOLEAN *is_matching);

STATUS SDBMONSDB_GetFreqMatchOrLastInMFN(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,ULONG frequency,
    BOOLEAN *is_matching);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_SwapBestMFNFreq
* Description   :   If registered alternate frequency is locked instead of
*                   best freq, make the alternate frequency as the best freq in
*                   delivery list
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : ts_id - TS id for the locked Delivery
*                   IN : nw_id - Network id for the locked Delivery
*                   IN : frequency - Alternate freq locked
*                   IN : delivery_type :- Terrestrial or Terrestrial 2
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS SDBMONSDB_SwapBestMFNFreq(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, ULONG frequency);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
STATUS SDBMONSDB_TerRemoveMfnDeliverySignalValue(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

STATUS SDBMONSDB_GetMfnNextIndexFromDelivery(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY* delivery_info, USHORT *next_index);

STATUS SDBMONSDB_FindDeliveryBucketForSlot(SDBM_CLIENT_HANDLE handle, USHORT slot,
    DELIVERY_TYPE type, SDBM_DELIVERY_BUCKET **bucket, USHORT* slot_in_bucket_ptr);

/*****************************************************************************
*
* Function Name :   ONSTOER_WriteCache
* Description   :   Writes all the cached info to the persistent storage.
*                   Persistent Storage can be FFS or NVRAM
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : modified_slot_count - Number of slots to be written
*                        if equals to max number of store service, then the
*                        complete service cache has to be written
*                   IN : modified_slots - List of Slot number which are
*                        modified, NULL if modified_slot_count is max value
*
* Returns       :   STATUS - if not OK, Error in writing the cache
*
*****************************************************************************/
STATUS SDBMONSDB_WriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
    USHORT* modified_slots);


/*****************************************************************************
* Function Name :   SDBMONSDB_RemoveServiceList
* Description   :   Remove services from the cache based on the mask value
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : mask - Mask based on which the remove operation has
                                to be executed
*
* Returns       :   STATUS - OK if successfull, ERROR otherwise.
*
*****************************************************************************/
STATUS SDBMONSDB_RemoveServiceList(SDBM_CLIENT_HANDLE handle, ULONG mask);

STATUS SDBMONSDB_UpdateONSChannelNumberWithBouquetChannel(SDBM_CLIENT_HANDLE handle,
        LOCATOR *loc, SERVICE_CHANNEL_NUM pseudo_channel_number);

STATUS SDBMONSDB_CommitDB(SDBM_CLIENT_HANDLE handle);

STATUS SDBMONSDB_ReOrderONServicesAccordingToBAT(SDBM_CLIENT_HANDLE handle);

STATUS SDBMONSDB_GetTransportStreamStoredStatus(SDBM_CLIENT_HANDLE handle,
    DELIVERY_DESC *tuning_data, BOOLEAN *is_ts_stored, USHORT *found_ts_id);

STATUS SDBMONSDB_GetNITActualVersionFromDB(SDBM_CLIENT_HANDLE handle,
    UBYTE *stored_ver);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_GetStoredDeliveryType
* Description   :   Gets the stored delivery type by giving the middleware
*                   delivery tag
*
* Parameters    :   IN : delivery_tag - MW delivery tag value
*
* Returns       :   DELIVERY_TYPE - Stored delivery type
*
*****************************************************************************/
STATUS SDBMONSDB_GetStoredDeliveryType(UBYTE delivery_tag,
    DELIVERY_TYPE *del_type);


STATUS SDBMONSDB_ResetUserInfo(SDBM_CLIENT_HANDLE handle, USHORT reset_bit_mask);

STATUS SDBMONSDB_UpdateUserInfo(SDBM_CLIENT_HANDLE handle, USHORT user_mask,
    USHORT ons_slot_index);

STATUS SDBMONSDB_ResetPCNMapTable(SDBM_CLIENT_HANDLE handle);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_MarkAllSlotsInPCNMapTable
* Description   :   Mark all the slots in the service cache as updated slots
*                   which has to be used while writing based on the threshold
*
* Parameters    :   IN : ons - Other Network Info Cache
*
* Returns       :   void
*
*****************************************************************************/
STATUS SDBMONSDB_MarkAllSlotsInPCNMapTable(SDBM_CLIENT_HANDLE handle);

STATUS SDBMONSDB_UpdatePCNMapTable(SDBM_CLIENT_HANDLE handle);

STATUS SDBMONSDB_UpdateExistingServices(SDBM_CLIENT_HANDLE handle,
    USHORT slot, ONS_SERVICE_INFO *ons_info);

STATUS SDBMONSDB_CopyHideNotFoundServices(SDBM_CLIENT_HANDLE handle);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_RemoveServiceAtSlot
* Description   :   Remove service at the given slot in the service list
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : slot - Slot to remove service in the list
*
* Returns       :   STATUS - if not OK, Error in removing from list
*
*****************************************************************************/
STATUS SDBMONSDB_RemoveServiceAtSlot(SDBM_CLIENT_HANDLE handle, USHORT slot);

STATUS SDBMONSDB_EnableAllEITScheduleInfo(SDBM_CLIENT_HANDLE handle);

STATUS SDBMONSDB_DisableAllEITScheduleInfo(SDBM_CLIENT_HANDLE handle);

STATUS SDBMONSDB_GetONSLastStorageTime(SDBM_CLIENT_HANDLE handle,
    ULONG *time_in_sec);

STATUS SDBMONSDB_GetONSListIndexOfSlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot_num, USHORT *ret_list_index);

STATUS SDBMONSDB_GetStatusOfPCNBelongsToONS(SDBM_CLIENT_HANDLE handle,
    SERVICE_CHANNEL_NUM pcn, BOOLEAN *belongs_to_ons);

STATUS SDBMONSDB_RefreshOnBatUpdate(SDBM_CLIENT_HANDLE handle, UBYTE version_number);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_GetTotalDeliveryCount
* Description   :   Gets the total delivery descriptor count stored acroos all
*                   delivery types
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : count_mask - Delivery count mask (unique or all)
*
* Returns       :   USHORT - Number of delivery descriptors
*
*****************************************************************************/
STATUS SDBMONSDB_GetTotalDeliveryCount(SDBM_CLIENT_HANDLE handle,
    ULONG count_mask, USHORT *tot_delivery_count);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_DeliveryIteratorNext
* Description   :   Fetches the next element in th list
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   OUT: ts_id - Transport stream id of the delivey descriptor
*                   OUT: network_id - Netowork id of the delivey descriptor
*                   OUT: desc - Delivery Descriptor in EPG format
*
* Returns       :   STATUS - if not OK, Error to fetch the element
*
*****************************************************************************/
STATUS SDBMONSDB_DeliveryIteratorNext(SDBM_CLIENT_HANDLE handle,
    USHORT* ts_id, USHORT* network_id, DELIVERY_DESC* desc);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_DeliveryIteratorInit
* Description   :   Simple interator function used to iterate through all the
*                   delivery descriptors in the list - Iterator should be
*                   initiated based on the delivery type - if delivery type is
*                   DELIVERY_TYPE_ALL, then iterator will iterate through list
*                   of all delivery types
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : delivery_type - delivery type to iterate
 *
* Returns       :   STATUS - if not OK, Error initialisation
*
*****************************************************************************/
STATUS SDBMONSDB_DeliveryIteratorInit(SDBM_CLIENT_HANDLE handle,
        DELIVERY_TYPE delivery_type);


/*****************************************************************************
*
* Function Name :   SDBMONSDB_InitialiseCache
* Description   :   Intialises the cache by invalidation all the data
*
* Parameters    :   IN : ons - Other Network Info Cache
*
* Returns       :   void
*
*****************************************************************************/
STATUS SDBMONSDB_InitialiseCache(SDBM_CLIENT_HANDLE handle);

STATUS SDBMONSDB_RollbackDB(SDBM_CLIENT_HANDLE handle);

STATUS SDBMONSDB_AppendNewServiceInDB(SDBM_CLIENT_HANDLE handle,
    ONS_SERVICE_INFO *epg_svc_info, USHORT *new_svc_index);

STATUS SDBMONSDB_UpdateServiceInDB(SDBM_CLIENT_HANDLE handle,
    ONS_SERVICE_INFO *epg_svc_info, USHORT slot);

STATUS SDBMONSDB_CreateFilteredList(SDBM_CLIENT_HANDLE handle,
    SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *filter);

STATUS SDBMONSDB_GetNumOfServices(SDBM_CLIENT_HANDLE handle,
    USHORT *num_services_stored);

STATUS SDBMONSDB_RegisterNITOthersInfo(SDBM_CLIENT_HANDLE handle, BOOLEAN flush,
    DELIVERY_INFO_PARAM *del_info_param);

STATUS SDBMONSDB_GetServiceNameBySlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot_index, UBYTE *service_name, USHORT *size);

STATUS SDBMONSDB_GetDVBServiceExtendedInfoByLocator (SDBM_CLIENT_HANDLE handle,
        EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc);

BOOLEAN SDBMONSDB_IsServiceStored(STORED_SERVICE *ons, LOCATOR* locator,
    USHORT max_services, USHORT *slot);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_SetNVRAMServiceAtSlot
* Description   :   Set the given NVRAM service info at the given slot
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : nvram_svc_info - NVRAM service Info
*                   IN : slot - Slot to add the service info in the list
*
* Returns       :   STATUS - if not OK, Error in adding the service info to list
*
*****************************************************************************/
STATUS SDBMONSDB_SetNVRAMServiceAtSlot(STORED_SERVICE* ons,
                            NVRAM_OTHER_NETWORK_SERVICE_INFO * nvram_svc_info,
                            USHORT slot);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_SetEPGServiceAtSlot
* Description   :   Set the given EPG service info at the given slot
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : epg_svc_info - EPG service Info
*                   IN : slot - Slot to add the service info in the list
*
* Returns       :   STATUS - if not OK, Error in adding the service info to list
*
*****************************************************************************/
STATUS SDBMONSDB_SetEPGServiceAtSlot(STORED_SERVICE* ons, ONS_SERVICE_INFO* epg_svc_info,
        USHORT slot);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_AddDelivery
* Description   :   Add the delivery descriptor to the correponding delivery
*                   list, check if already present, if present increment the
*                   usage count and return the index, if not present add it at
*                   the first free slot in the list, increment the delivery
*                   count in header and return the index
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   IN : desc - Delivery descriptor to add
*                   IN : mask - Delivery added by MFN scan or service scan
*
* Returns       :   USHORT - Index in the delivery list (across all buckets)
*
*****************************************************************************/
USHORT SDBMONSDB_AddDelivery(STORED_SERVICE* ons, SDBM_DELIVERY* desc,
    ULONG mask);

/*****************************************************************************
*
* Function Name :   SDBMONSDB_DeliveryIteratorFirst
* Description   :   Fetches the first element in th list
*
* Parameters    :   IN : ons - Other Network Info Cache
*                   OUT: ts_id - Transport stream id of the delivey descriptor
*                   OUT: network_id - Netowork id of the delivey descriptor
*                   OUT: desc - Delivery Descriptor in EPG format
*
* Returns       :   STATUS - if not OK, Error to fetch the element
*
*****************************************************************************/
STATUS SDBMONSDB_DeliveryIteratorFirst(STORED_SERVICE* ons,
    USHORT* ts_id, USHORT* network_id, DELIVERY_DESC* desc);

USHORT SDBMONSDB_GetMaxStoredONSByDeliveryType(ULONG del_type);

STATUS SDBMONSDB_GetDeliveryTypeMatchingStatus(SDBM_CLIENT_HANDLE handle,
    ULONG delivery_type_mask, USHORT slot_num, BOOLEAN *is_match);

STATUS SDBMONSDB_GetServiceDeliveryType(SDBM_CLIENT_HANDLE handle,
    USHORT slot_num, DELIVERY_TYPE *delivery_type);

STATUS SDBMONSDB_CheckMaxStoredLimitExceeds(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE del_type, BOOLEAN *is_limit_exceeds);

STATUS SDBMONSDB_CheckIfPseudoChIsInDb (SDBM_CLIENT_HANDLE handle,
        USHORT pseudo_ch, BOOLEAN *ch_found, USHORT *slot,
        BOOLEAN find_nearest_serv);


#endif /* _SDBM_ONSDB_H_ */


