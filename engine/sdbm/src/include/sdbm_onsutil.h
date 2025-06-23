/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/

/*! \file ons_util.h
 *  \brief Utility functions of Other network service module defined here
 *
 *  \author
 *  \see
 */

#ifndef _SDBM_ONSUTIL_H_
#define _SDBM_ONSUTIL_H_

/*#define ONS_ENABLE_WRITE_TIME_PROFILE*/

/*******************************************************************************
 *                            Typedef enumerations                            *
 ******************************************************************************/

/* While getting the delivery bucket size, the size will vary for cached
   bucket and the stored file (because in stored file the unnecessary members
   like modified_flag, next_bucket are removed). So while getting the delivery
   size, the purpose of the query needs to be specified via below enum, either
   for file or for cached bucket */
typedef enum _DELIVERY_COMPONENT
{
    DELIVERY_COMPONENT_FILE,
    DELIVERY_COMPONENT_BUCKET

} DELIVERY_COMPONENT;

/* While traversing the delivery descriptor list, an iterator is used to
   simplify the operation, various iterator options are listed below */
typedef enum ITERATOR_OPERATION
{
    ITERATOR_OPERATION_INIT,
    ITERATOR_OPERATION_FIRST,
    ITERATOR_OPERATION_NEXT,
    ITERATOR_OPERATION_CURRENT,
    ITERATOR_OPERATION_MAX

} ITERATOR_OPERATION;

/* Delivery Match Result
   While comparing the delivery information, three possible results can arise,
   which can be not matching or only TS id and Nw ID are matching or all
   delivery information are matching */
typedef enum _DELIVERY_MATCH
{
    DELIVERY_MATCH_NONE,
    DELIVERY_MATCH_ONLY_TS_NW_ID,
    DELIVERY_MATCH_TS_NW_ID_FREQ,
    DELIVERY_MATCH_ALL
} DELIVERY_MATCH;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

STATUS SDBMONSUTIL_GetEPGServiceInfoFromONSInfo(ONS_SERVICE_INFO *ons_info,
    EPG_SERVICE_INFO *serv_info, USHORT slot);

STATUS SDBMONSUTIL_InitializeStorage(STORED_SERVICE *ons);

STATUS SDBMONSUTIL_NVRAMWriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
    USHORT* modified_slots);

STATUS SDBMONSUTIL_ConvertEPGFormatToStoredFormat(ONS_SERVICE_INFO* ons_info,
    STORED_SERVICE_COMPONENTS* svc_comp);

STATUS SDBMONSUTIL_ConvertStoredFormatToEPGFormat(STORED_SERVICE_COMPONENTS* svc_comp,
    ONS_SERVICE_INFO* epg_svc_info);

STATUS SDBMONSUTIL_ValidateServiceCacheWithDeliveryCache(STORED_SERVICE* ons);

STATUS SDBMONSUTIL_ValidateServiceHeaderCacheWithServiceCache(STORED_SERVICE* ons);

STATUS SDBMONSUTIL_RunDisasterRecovery(STORED_SERVICE* ons);

STATUS SDBMONSUTIL_ValidateModifiedTime(STORED_SERVICE* ons);

void SDBMONSUTIL_GetModifiedTime(STORED_SERVICE *ons, ULONG *modified_time);

DELIVERY_MATCH SDBMONSUTIL_CompareDelivery(DELIVERY_TYPE delivery_type,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,SDBM_DELIVERY* desc);

STATUS SDBMONSUTIL_GetStoredServiceAtSlot(STORED_SERVICE* ons, USHORT slot,
        STORED_SERVICE_COMPONENTS* svc_comp);

void SDBMONSUTIL_ConvertToStoredDelivery( DELIVERY_TYPE delivery_type,
    DELIVERY_DESC_INFO* desc_info,
    SDBM_DELIVERY* delivery_info);

void SDBMONSUTIL_CopyDeliveryToBucket(DELIVERY_TYPE delivery_type,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    SDBM_DELIVERY* desc);

USHORT SDBMONSUTIL_GetTotalDeliveryCount(STORED_SERVICE* ons, ULONG count_mask);

SDBM_DELIVERY_BUCKET* SDBMONSUTIL_AllocateDeliveryBucket(STORED_SERVICE* ons,
    DELIVERY_TYPE type);

STATUS SDBMONSUTIL_DeliveryIterator(STORED_SERVICE* ons, ITERATOR_OPERATION op,
    SDBM_DELIVERY* delivery_info);

STATUS SDBMONSUTIL_GetDeliveryInfo(SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, SDBM_DELIVERY* delivery_info);

void SDBMONSUTIL_ConvertToEPGDelivery(SDBM_DELIVERY* delivery_info,
    DELIVERY_DESC* desc, DISEQC_MODE* disec_mode,
    UBYTE* satellite_id);

USHORT SDBMONSUTIL_DecrementUsageCount(SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

USHORT SDBMONSUTIL_IncrementUsageCount(SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

void  SDBMONSUTIL_UpdateDeliveryDescriptor(DELIVERY_TYPE delivery_type,
    SDBM_DELIVERY_BUCKET *bucket, USHORT bucket_index,
    DELIVERY_DESC *desc);

void SDBMONSUTIL_GetSatelliteDeliveryParams(EPG_DELIVERY_DESC* epg_desc,
    DELIVERY_DESC* desc);

#ifdef FEATURE_CABLE_SUPPORT
void SDBMONSUTIL_GetCableDeliveryParams(EPG_DELIVERY_DESC_EX* epg_desc,
    DELIVERY_DESC* desc);
#endif /* FEATURE_CABLE_SUPPORT */

SDBM_DELIVERY_BUCKET* SDBMONSUTIL_FindDeliveryBucketForSlot(STORED_SERVICE* ons,
    USHORT slot, DELIVERY_TYPE type, USHORT* slot_in_bucket_ptr);

USHORT SDBMONSUTIL_GetUsageCount(SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index);

void SDBMONSUTIL_MarkUpdatedSlotsInPCNMapTable(STORED_SERVICE* ons,
    USHORT* updated_slots, USHORT n_services);

void SDBMONSUTIL_MarkAllSlotsInPCNMapTable(STORED_SERVICE* ons);

DELIVERY_TYPE SDBMONSUTIL_GetStoredDeliveryType(UBYTE delivery_tag);

void SDBMONSUTIL_GetDeliveryCount(STORED_SERVICE* ons, DELIVERY_TYPE type,
    ULONG count_mask, USHORT* delivery_count, USHORT* delivery_size);

USHORT SDBMONSUTIL_SetDeliveryInfo(STORED_SERVICE *ons, SDBM_DELIVERY* desc,
        SDBM_DELIVERY_BUCKET *bucket, USHORT desc_index,
        USHORT first_free_slot, ULONG mask);

ULONG SDBMONSUTIL_GetDeliverySize(STORED_SERVICE* ons, SDBM_DELIVERY_BUCKET* bucket,
    DELIVERY_COMPONENT delivery_comp);

void SDBMONSUTIL_RemoveDeliveryList(STORED_SERVICE *ons, DELIVERY_TYPE delivery_type);

/*! \brief Compares the delivery info
 *
 *  \param[in] 'delivery_type'
 *  \param[in] 'bucket'
 *  \param[in] 'bucket_index'
 *  \param[in] 'desc'
 *  \retval DELIVERY_MATCH
 */
DELIVERY_MATCH SDBMONSUTIL_CompareDelivery(DELIVERY_TYPE delivery_type,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    SDBM_DELIVERY* desc);

STATUS SDBMONSUTIL_GetStoredDeliveryAtSlot(STORED_SERVICE* ons,
    USHORT delivery_list_index, DELIVERY_TYPE delivery_type,
    SDBM_DELIVERY* delivery_info);

/*! \brief Converts to stored delivery
 *
 *  \param[in] 'delivery_type'
 *  \param[in] 'desc_info'
 *  \param[out] 'delivery_info'
 *  \retval void
 */
void SDBMONSUTIL_ConvertToStoredDelivery(DELIVERY_TYPE delivery_type,
    DELIVERY_DESC_INFO* desc_info, SDBM_DELIVERY* delivery_info);

void SDBMONSUTIL_CopyDeliveryToBucket(DELIVERY_TYPE delivery_type,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    SDBM_DELIVERY* desc);

STATUS SDBMONSUTIL_GetDeliveryInfo(SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, SDBM_DELIVERY* delivery_info);

//#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
void SDBMONSUTIL_AddMfnDeliveryInfo(STORED_SERVICE* ons, USHORT desc_index,
    SDBM_DELIVERY* desc);

BOOLEAN SDBMONSUTIL_MarkDeliveryFlag(SDBM_DELIVERY_BUCKET *bucket, USHORT bucket_index,
    UBYTE mask);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
STATUS SDBMONSUTIL_TerRemoveDeliveryList(STORED_SERVICE *ons, ULONG mask,
    DELIVERY_TYPE delivery_type);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

void SDBMONSUTIL_SwapBestMFNFreq(STORED_SERVICE* ons, SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ULONG frequency);

ULONG SDBMONSUTIL_GetDeliveryFrequency(SDBM_DELIVERY delivery_info);

BOOLEAN SDBMONSUTIL_IsTsNwIdMatching(SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    USHORT ts_id, USHORT network_id);

BOOLEAN SDBMONSUTIL_IsFreqMatchOrLastInMFN(SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ULONG frequency);

BOOLEAN SDBMONSUTIL_IsFoundInMFNScan(SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

BOOLEAN SDBMONSUTIL_IsAdditionalDelivery(SDBM_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

USHORT SDBMONSUTIL_GetMfnNextIndexFromDelivery(SDBM_DELIVERY* delivery_info);

void SDBMONSUTIL_TerRemoveMfnDeliverySignalValue(STORED_SERVICE *ons,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index);

//#endif/* FEATURE_TERRESTRIAL_MFN_SUPPORT */

 void SDBMONSUTIL_ConvertDeliveryTypeToServiceDeliveryType(
    _in_ DELIVERY_TYPE del_type, _in_ ULONG *srv_del_type);

#ifdef FEATURE_FFS
/*! \brief Gives the delivery file name
 *
 *  \param[in] 'delivery_type' for which file name required
 *  \param[out] 'file_name' Pointer which will be filled with actual file name
 *  \retval void
 */
STATUS SDBMONSUTIL_GetDeliveryFileName(DELIVERY_TYPE delivery_type,
    UBYTE* file_name);

STATUS SDBMONSUTIL_FFSReadCache(STORED_SERVICE* ons);

STATUS SDBMONSUTIL_FFSWriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
    USHORT* modified_slots);

void SDBMONSUTIL_InitialiseContentTag(STORED_SERVICE* ons);

ULONG SDBMONSUTIL_GetServiceListFileSize(STORED_SERVICE *ons);

void SDBMONSUTIL_GetNextDeliveryFileName(DELIVERY_TYPE delivery_type,
    UBYTE* file_name);
#endif /* FEATURE_FFS */

#endif /* _SDBM_ONSUTIL_H_ */

