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

#ifndef _ONS_UTIL_H_
#define _ONS_UTIL_H_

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

STATUS ONSUTIL_GetEPGServiceInfoFromONSInfo(ONS_SERVICE_INFO *ons_info,
    EPG_SERVICE_INFO *serv_info, USHORT slot);

STATUS ONSUTIL_InitializeStorage(STORED_SERVICE *ons);

STATUS ONSUTIL_NVRAMWriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
    USHORT* modified_slots);

STATUS ONSUTIL_ConvertEPGFormatToStoredFormat(ONS_SERVICE_INFO* ons_info,
    STORED_SERVICE_COMPONENTS* svc_comp);

STATUS ONSUTIL_ConvertStoredFormatToEPGFormat(STORED_SERVICE_COMPONENTS* svc_comp,
    ONS_SERVICE_INFO* epg_svc_info);

STATUS ONSUTIL_ValidateServiceCacheWithDeliveryCache(STORED_SERVICE* ons);

STATUS ONSUTIL_ValidateServiceHeaderCacheWithServiceCache(STORED_SERVICE* ons);

STATUS ONSUTIL_RunDisasterRecovery(STORED_SERVICE* ons);

STATUS ONSUTIL_ValidateModifiedTime(STORED_SERVICE* ons);

void ONSUTIL_GetModifiedTime(STORED_SERVICE *ons, ULONG *modified_time);

DELIVERY_MATCH ONSUTIL_CompareDelivery(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,ONS_DELIVERY* desc);

STATUS ONSUTIL_GetStoredServiceAtSlot(STORED_SERVICE* ons, USHORT slot,
        STORED_SERVICE_COMPONENTS* svc_comp);

void ONSUTIL_ConvertToStoredDelivery( DELIVERY_TYPE delivery_type,
    DELIVERY_DESC_INFO* desc_info,
    ONS_DELIVERY* delivery_info);

void ONSUTIL_CopyDeliveryToBucket(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    ONS_DELIVERY* desc);

USHORT ONSUTIL_GetTotalDeliveryCount(STORED_SERVICE* ons, ULONG count_mask);

ONS_DELIVERY_BUCKET* ONSUTIL_AllocateDeliveryBucket(STORED_SERVICE* ons,
    DELIVERY_TYPE type);

STATUS ONSUTIL_DeliveryIterator(STORED_SERVICE* ons, ITERATOR_OPERATION op,
    ONS_DELIVERY* delivery_info);

STATUS ONSUTIL_GetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info);

void ONSUTIL_ConvertToEPGDelivery(ONS_DELIVERY* delivery_info,
    DELIVERY_DESC* desc, DISEQC_MODE* disec_mode,
    UBYTE* satellite_id);

USHORT ONSUTIL_DecrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

USHORT ONSUTIL_IncrementUsageCount(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

void  ONSUTIL_UpdateDeliveryDescriptor(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index,
    DELIVERY_DESC *desc);

void ONSUTIL_GetSatelliteDeliveryParams(EPG_DELIVERY_DESC* epg_desc,
    DELIVERY_DESC* desc);

#ifdef FEATURE_CABLE_SUPPORT
void ONSUTIL_GetCableDeliveryParams(EPG_DELIVERY_DESC_EX* epg_desc,
    DELIVERY_DESC* desc);
#endif /* FEATURE_CABLE_SUPPORT */

ONS_DELIVERY_BUCKET* ONSUTIL_FindDeliveryBucketForSlot(STORED_SERVICE* ons,
    USHORT slot, DELIVERY_TYPE type, USHORT* slot_in_bucket_ptr);

USHORT ONSUTIL_GetUsageCount(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index);

void ONSUTIL_MarkUpdatedSlotsInPCNMapTable(STORED_SERVICE* ons,
    USHORT* updated_slots, USHORT n_services);

void ONSUTIL_MarkAllSlotsInPCNMapTable(STORED_SERVICE* ons);

DELIVERY_TYPE ONSUTIL_GetStoredDeliveryType(UBYTE delivery_tag);

void ONSUTIL_GetDeliveryCount(STORED_SERVICE* ons, DELIVERY_TYPE type,
    ULONG count_mask, USHORT* delivery_count, USHORT* delivery_size);

USHORT ONSUTIL_SetDeliveryInfo(STORED_SERVICE *ons, ONS_DELIVERY* desc,
        ONS_DELIVERY_BUCKET *bucket, USHORT desc_index,
        USHORT first_free_slot, ULONG mask);

ULONG ONSUTIL_GetDeliverySize(ONS_DELIVERY_BUCKET* bucket,
        DELIVERY_COMPONENT delivery_comp);

void ONSUTIL_RemoveDeliveryList(STORED_SERVICE *ons, DELIVERY_TYPE delivery_type);

/*! \brief Compares the delivery info
 *
 *  \param[in] 'delivery_type'
 *  \param[in] 'bucket'
 *  \param[in] 'bucket_index'
 *  \param[in] 'desc'
 *  \retval DELIVERY_MATCH
 */
DELIVERY_MATCH ONSUTIL_CompareDelivery(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    ONS_DELIVERY* desc);

STATUS ONSUTIL_GetStoredDeliveryAtSlot(STORED_SERVICE* ons,
    USHORT delivery_list_index, DELIVERY_TYPE delivery_type,
    ONS_DELIVERY* delivery_info);

/*! \brief Converts to stored delivery
 *
 *  \param[in] 'delivery_type'
 *  \param[in] 'desc_info'
 *  \param[out] 'delivery_info'
 *  \retval void
 */
void ONSUTIL_ConvertToStoredDelivery(DELIVERY_TYPE delivery_type,
    DELIVERY_DESC_INFO* desc_info, ONS_DELIVERY* delivery_info);

void ONSUTIL_CopyDeliveryToBucket(DELIVERY_TYPE delivery_type,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    ONS_DELIVERY* desc);

STATUS ONSUTIL_GetDeliveryInfo(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ONS_DELIVERY* delivery_info);

//#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
void ONSUTIL_AddMfnDeliveryInfo(STORED_SERVICE* ons, USHORT desc_index,
    ONS_DELIVERY* desc);

BOOLEAN ONSUTIL_MarkDeliveryFlag(ONS_DELIVERY_BUCKET *bucket, USHORT bucket_index,
    UBYTE mask);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
STATUS ONSUTIL_TerRemoveDeliveryList(STORED_SERVICE *ons, ULONG mask,
    DELIVERY_TYPE delivery_type);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

void ONSUTIL_SwapBestMFNFreq(STORED_SERVICE* ons, ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ULONG frequency);

ULONG ONSUTIL_GetDeliveryFrequency(ONS_DELIVERY delivery_info);

BOOLEAN ONSUTIL_IsTsNwIdMatching(ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    USHORT ts_id, USHORT network_id);

BOOLEAN ONSUTIL_IsFreqMatchOrLastInMFN(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index, ULONG frequency);

BOOLEAN ONSUTIL_IsFoundInMFNScan(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

BOOLEAN ONSUTIL_IsAdditionalDelivery(ONS_DELIVERY_BUCKET* bucket,
    USHORT bucket_index);

USHORT ONSUTIL_GetMfnNextIndexFromDelivery(ONS_DELIVERY* delivery_info);

void ONSUTIL_TerRemoveMfnDeliverySignalValue(STORED_SERVICE *ons,
    ONS_DELIVERY_BUCKET* bucket, USHORT bucket_index);

//#endif/* FEATURE_TERRESTRIAL_MFN_SUPPORT */

 void ONSUTIL_ConvertDeliveryTypeToServiceDeliveryType(
    _in_ DELIVERY_TYPE del_type, _in_ ULONG *srv_del_type);

#ifdef FEATURE_FFS
/*! \brief Gives the delivery file name
 *
 *  \param[in] 'delivery_type' for which file name required
 *  \param[out] 'file_name' Pointer which will be filled with actual file name
 *  \retval void
 */
STATUS ONSUTIL_GetDeliveryFileName(DELIVERY_TYPE delivery_type,
    UBYTE* file_name);

STATUS ONSUTIL_FFSReadCache(STORED_SERVICE* ons);

STATUS ONSUTIL_FFSWriteCache(STORED_SERVICE* ons, ULONG modified_slot_count,
    USHORT* modified_slots);

void ONSUTIL_InitialiseContentTag(STORED_SERVICE* ons);

ULONG ONSUTIL_GetServiceListFileSize(STORED_SERVICE *ons);

void ONSUTIL_GetNextDeliveryFileName(DELIVERY_TYPE delivery_type,
    UBYTE* file_name);
#endif /* FEATURE_FFS */

BOOLEAN ONSUTIL_IsValidServiceRef(_in_ SERVICE_REF* serv_ref);

STATUS ONSUTIL_CompareSATDeliveryDescriptor(DELIVERY_DESC *desc_1,
        DELIVERY_DESC *desc_2, BOOLEAN *is_true);

DELIVERY_TYPE ONSUTIL_GetStoredDeliveryTypeFromServiceDeliveryType(
                                            SERVICE_DELIVERY_TYPE delivery_type);

SYSTEM_STATUS FillDbsServiceInfoParams(ONS_SERVICE_INFO  *ons_serv_info,
                                              DBS_SERVICE_INFO  *dbs_service_info,
                                              USHORT            *pcn_offsets,
                                              UBYTE             descriptor_index,
                                              DELIVERY_TYPE     delivery_type);

SYSTEM_STATUS InsertRecord(ONS_SERVICE_INFO *ons_serv_info,
        DBS_SERVICE_INFO    *dbs_service_info);

#endif /* _ONS_UTIL_H_ */

