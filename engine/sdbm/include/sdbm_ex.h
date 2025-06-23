/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_ex.h
 *  \brief Service Database Manager module.
 *
 *  Interfaces to the Service List Manager Module to cater only Appengine's
 *  requests. This file can be removed when the refractoring done for MFN.
 *
 *  \author Chinnusamy R
 *  \see onstore.h
 *
 */

#ifndef _SDBM_EX_H_
#define _SDBM_EX_H_


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef enumerations                            *
 ******************************************************************************/
/* Important: DELIVERY_TYPE should be moved to sdbm.h when sdbm_ex.h removed */
/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/* Important: SDBM_CLIENT_HANDLE should be moved to sdbm.h when sdbm_ex.h removed */
/*! Handle to the Service Database Manager client. */
typedef void* SDBM_CLIENT_HANDLE;

/* Satellite Delivery Info Schema
   Size = 16 bytes */
typedef struct _SDBM_SATELLITE_DELIVERY
{
    UBYTE   checksum;           /* First MSB bit indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   flag;               /* modulation (5), polarisation (2),
                                   west_east (1) */
    UBYTE   satellite_id;
    ULONG   frequency;
    ULONG   symbol_rate_fec_inner; /* symbol rate (28 bits), fec inner (4 bits) */
    USHORT  ts_id;
    USHORT  network_id;

} SDBM_SATELLITE_DELIVERY;

/* Cable Delivery Info Schema
   Size = 16 bytes */
typedef struct _SDBM_CABLE_DELIVERY
{
    UBYTE   checksum;           /* First bit MSB indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   modulation;
    UBYTE   fec_inner_outer;    /* fec inner (4 bits), fec outer (4 bits) */
    ULONG   frequency;
    ULONG   symbol_rate;
    USHORT  ts_id;
    USHORT  network_id;

} SDBM_CABLE_DELIVERY;

/* Terrestrial Delivery Info Schema
   Size = 20 bytes */
typedef struct _SDBM_TERRESTRIAL_DELIVERY
{
    UBYTE   checksum;           /* First MSB bit indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   bandwidth;
    UBYTE   hie_cons_trans;     /* heirarchy (3), contellation (2),
                                   transmission mode (2), other frequency flag (1)*/
    UBYTE   code_rate_guard;    /* Code Rate high (3), low (3), guard_interval (2)*/
    UBYTE   flag;               /* free (6), Found in MFN Scan (1),
                                   is first entry in MFN TS list (1)*/
    UBYTE   signal_strength;    /* signal_level */
    UBYTE   signal_quality;     /* Signal_margin */
    USHORT  mfn_next_index;     /* Specifies the next index in the list which
                                   maps to the same ts & nw id, used for MFN */
    USHORT  reserved;
    ULONG   frequency;
    USHORT  ts_id;
    USHORT  network_id;

} SDBM_TERRESTRIAL_DELIVERY;

/* Terrestrial2 Delivery Info Schema
   Size = 20 bytes */
typedef struct _SDBM_TERRESTRIAL2_DELIVERY
{
    UBYTE   checksum;           /* First MSB bit indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   bandwidth_other_freq_flag; /*free(3), bandwidth(4), other frequency flag(1)*/
    UBYTE   guard_trans_iomode;  /*guard_interval (3), transmission mode(3),
                               iomode (2)*/
    UBYTE   reserved;
    UBYTE    flag;               /* free (6), Found in MFN Scan (1),
                                   is first entry in MFN TS list (1)*/
    UBYTE   signal_strength;    /* signal_level */
    UBYTE   signal_quality;     /* Signal_margin */
    USHORT  plp_id;
    USHORT  mfn_next_index;     /* Specifies the next index in the list which
                                   maps to the same ts & nw id, used for MFN */
    USHORT  ts_id;
    USHORT  network_id;
    ULONG   frequency;

} SDBM_TERRESTRIAL2_DELIVERY;

/* ISDBT Delivery Info Schema
   Size = 20 bytes */
typedef struct _SDBM_ISDBT_DELIVERY
{
    UBYTE   checksum;           /* First MSB bit indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   guard_trans_mode;  /* free(2), guard_interval(2), transmission_mode(2)*/
    UBYTE   flag;               /* free (6), Found in MFN Scan (1),
                                   is first entry in MFN TS list (1)*/
    UBYTE   signal_strength;    /* signal_level */
    UBYTE   signal_quality;     /* Signal_margin */
    USHORT  mfn_next_index;     /* Specifies the next index in the list which
                                   maps to the same ts & nw id, used for MFN */
    USHORT  ts_id;
    USHORT  network_id;
    ULONG   frequency;
    ULONG   reserved;

} SDBM_ISDBT_DELIVERY;

typedef struct _SDBM_ATSCT_DELIVERY
{
    UBYTE   checksum;          
    UBYTE   usage_count;       
    UBYTE   modulation;
    ULONG   frequency;
    USHORT  ts_id;
    USHORT  network_id;
} SDBM_ATSCT_DELIVERY;

typedef union _SDBM_DELIVERY_LIST
{
    void                        *common;
    SDBM_SATELLITE_DELIVERY     *sat;
    SDBM_CABLE_DELIVERY         *cab;
    SDBM_TERRESTRIAL_DELIVERY   *ter;
    SDBM_TERRESTRIAL2_DELIVERY  *ter2;
    SDBM_ISDBT_DELIVERY         *isdbt;
    SDBM_ATSCT_DELIVERY         *atsct;

} SDBM_DELIVERY_LIST;

/*! \brief Delivery Info Bucket Header
   Multiple buckets can be allocated for a delivery type
   Single Linked list is maintained
   Size = 8 bytes + 4 bytes time + 16 bytes reserved +
   12 bytes (non-persistent data - only for cache) */
typedef struct _SDBM_DELIVERY_BUCKET
{
    UBYTE                           checksum;
    UBYTE                           file_version;
    UBYTE                           delivery_type;
    UBYTE                           reserved_1;
    USHORT                          delivery_count; /* No of valid delivery entries */
    USHORT                          delivery_bucket_size; /* Max no of delivery slots in bucket */
    ULONG                           modified_time;
    ULONG                           reserved_2; /* These reserved bytes will be */
    ULONG                           reserved_3; /* used based on the delivery */
    ULONG                           reserved_4; /* type, so common name is used */
    ULONG                           reserved_5; /* refer SDBM_DELVIERY_HEADER_INFO for specific details */
    ULONG                           modified_flag;  /* Non Persistent Entry */
    struct _SDBM_DELIVERY_BUCKET    *next_bucket;   /* Non Persistent Entry */
    SDBM_DELIVERY_LIST              list;          /* Non Persistent Entry */

} SDBM_DELIVERY_BUCKET;

/*! \brief Stored Delivery Format used to get all types of delivery info */
typedef struct _SDBM_DELIVERY
{
    DELIVERY_TYPE   type;
    USHORT          ts_id;          /* Common Param - Easy access */
    USHORT          network_id;     /* Common Param - Easy access */
    union
    {
        SDBM_SATELLITE_DELIVERY     sat;
        SDBM_CABLE_DELIVERY         cab;
        SDBM_TERRESTRIAL_DELIVERY   ter;
        SDBM_TERRESTRIAL2_DELIVERY  ter2;
        SDBM_ISDBT_DELIVERY         isdbt;
        IP_DELIVERY                 ip;
        SDBM_ATSCT_DELIVERY         atsct;
    } delivery;

} SDBM_DELIVERY;

STATUS SDBM_API_ResetONSPCNMapTable(SDBM_CLIENT_HANDLE handle);

STATUS SDBM_API_MarkAllSlotsInONSPCNMapTable(SDBM_CLIENT_HANDLE handle);

STATUS SDBM_API_UpdateONSPCNMapTable(SDBM_CLIENT_HANDLE handle);

STATUS SDBM_API_GetEPGDeliveryBucket(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE delivery_type, SDBM_DELIVERY_BUCKET **bucket);

STATUS SDBM_API_GetEPGDeliveryBucketUsageCount(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, USHORT *count);

STATUS SDBM_API_IsAdditionalDeliveryInEPGDeliveryBucket(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, BOOLEAN *is_add_delvery);

STATUS SDBM_API_IsFoundInMFNScan(SDBM_CLIENT_HANDLE handle,SDBM_DELIVERY_BUCKET* bucket,
     USHORT bucket_index, BOOLEAN *is_found);

STATUS SDBM_API_GetEPGDeliveryInfo(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,
    SDBM_DELIVERY* delivery_info);

STATUS SDBM_API_GetTsNwIdMatchingStatus(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, USHORT ts_id,
    USHORT network_id, BOOLEAN *is_matching);

STATUS SDBM_API_GetFreqMatchOrLastInMFN(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index,ULONG frequency,
    BOOLEAN *is_matching);

STATUS SDBM_API_SwapBestMFNFreq(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index, ULONG frequency);

STATUS SDBM_API_TerRemoveMfnDeliverySignalValue(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY_BUCKET* bucket, USHORT bucket_index);

STATUS SDBM_API_GetMfnNextIndexFromDelivery(SDBM_CLIENT_HANDLE handle,
    SDBM_DELIVERY* delivery_info, USHORT *next_index);

STATUS SDBM_API_FindDeliveryBucketForSlot(SDBM_CLIENT_HANDLE handle, USHORT slot,
    DELIVERY_TYPE type, SDBM_DELIVERY_BUCKET **bucket, USHORT* slot_in_bucket_ptr);

STATUS SDBM_API_WriteCache(SDBM_CLIENT_HANDLE handle,
    ULONG modified_slot_count, USHORT* modified_slots);

STATUS SDBM_API_AddEPGDelivery(SDBM_CLIENT_HANDLE handle,
    DELIVERY_DESC_INFO* desc_info, ULONG mask, USHORT *desc_index);

/*! \brief To update the NIT actual table ID in DB
 *
 *  \param[in] handle of the client
 *  \param[in] table_type could be BAT/NIT
 *  \param[in] version
 *
 *  \return STATUS
 */
STATUS SDBM_API_UpdateNITActualIDInONSDB(SDBM_CLIENT_HANDLE handle,
    USHORT table_type, USHORT table_id);

STATUS SDBM_API_GetNITActualVersionFromDB(SDBM_CLIENT_HANDLE handle,
    UBYTE *stored_ver);

#endif /* _SDBM_EX_H_ */

