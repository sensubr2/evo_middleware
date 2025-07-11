/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_helpers.h
 *  \brief Helpers for sdbm module.
 *
 *  \author Franklin Suvi J
 *  \see dvbsim.h servicequery.h
 *
 *  $$Author: Franklin Suvi J $
 */

#ifndef _SDBMHELPERS_H
#define _SDBMHELPERS_H


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/* This defines number of supported front ends by the project */
#define MAX_SUPPORTED_FRONT_ENDS (2)

#define NDS_GENRE_PRIV_DESC_TAG     (0xF6) /* Descriptor for getting the genre information with order*/

#define MAX_TRANSPONDERS            (100)

typedef enum _ALL_SDT_ACQUIRED_STATUS
{
    SDT_ACQ_UNKNOWN,
    SDT_ACQ_IN_PROGRESS,
    SDT_ACQ_PARTIAL,
    SDT_ACQ_COMPLETE
}ALL_SDT_ACQUIRED_STATUS;


typedef struct
    _SDT_ACQUISITION_INFO
    {
        USHORT sdt_collection_list[MAX_TRANSPONDERS+1];/*Cache to hold TSIDs of SDTs acquired, 1 byte to store Network ID*/
        ALL_SDT_ACQUIRED_STATUS sdt_acq_status;
        ULONG sdt_collected_count;
        ULONG total_ts_count;
    }SDT_ACQUISITION_INFO;

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
typedef struct
    _SKIP_CHANNEL_LINKAGE_INFO
    {
        LINKAGE_DESC_REQUEST_INFO request_info;
        LINKAGE_DESC_INFO linkage_service;
        BOOLEAN is_linkage_available;
    }SKIP_CHANNEL_LINKAGE_INFO;

typedef struct
    _SKIP_CHANNEL_LINKAGE_LIST_CACHE
    {
        SKIP_CHANNEL_LINKAGE_INFO linkage_info[EPGE_DVBSIM_MAX_NUM_SERVICES];
        USHORT num_linkages;
    }SKIP_CHANNEL_LINKAGE_LIST_CACHE;
#endif

typedef enum _SDBM_SERVICE_SUBSCRIPTION_FLAG
{
   SDBM_SERVICE_SUBSCRIPTION_FLAG_UNAUTHORIZED = 0x1,
   SDBM_SERVICE_SUBSCRIPTION_FLAG_AUTHORIZED   = 0x2,
   SDBM_SERVICE_SUBSCRIPTION_FLAG_NOT_AVAILALBLE = 0x4
} SDBM_SERVICE_SUBSCRIPTION_FLAG;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Provides the conversion from delivery tag to delivery type.
 *  \param[in] delivery_tag Delivery Tag.
 *  \return Delivery Type.
 */
SERVICE_DELIVERY_TYPE SDBMHELPERS_GetServiceDeliveryType (UBYTE delivery_tag);

/*! \brief Provides the Service Type Mask from Service Type.
 *  \param[in] service_type Service Type.
 *  \return Service Type Mask.
 */
ULONG SDBMHELPERS_ServTypeMaskFromServType (SERVICE_TYPE service_type);

/*! \brief Returns if the provided channel number is within the range.
 *  \param[in] pseudo_ch Pseudo Channel Number.
 *  \param[in] start_ch_num Start Channel Number.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMHELPERS_ProcessStartChannelNumber (ULONG pseudo_ch, ULONG start_ch_num);

/*! \brief Returns if the provided channel number is within the range.
 *  \param[in] pseudo_ch Pseudo Channel Number.
 *  \param[in] end_ch_num End Channel Number.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMHELPERS_ProcessEndChannelNumber (ULONG pseudo_ch, ULONG end_ch_num);

/*! \brief Returns if provide service reference and service mask.
 *  \param[in] service_ref Service Reference.
 *  \param[in] pseudo_ch Pseudo Channel Number.
 *  \param[in] service_exclusion_crieteria Service Exclusion Criteria.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMHELPERS_ProcessExclusionCriteria(SERVICE_REF service_ref, ULONG pseudo_ch, SERVICE_EXCLUSION_CRIETERIA *service_exclusion_crieteria);

/*! \brief This function returns TRUE if the given service index matches
 *  the given service genre.
 *  \param[in] service_ref Service Reference.
 *  \param[in] service_genre_info Service Genre information.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMHELPERS_ProcessServiceGenre (SERVICE_REF service_ref,
        DVB_SERVICE_GENRE_INFO *service_genre_info);

/*! \brief This function returns TRUE if the given service index matches
 *  the given service genre.
 *  \param[in] service_ref Service Reference.
 *  \param[in] service_genre_info Service Genre information.
 *  \param[in] order service order in a particular genre.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMHELPERS_ProcessServiceGenreOrder (SERVICE_REF service_ref,
        DVB_SERVICE_GENRE_INFO *service_genre_info, USHORT *order);

/*! \brief This function returns TRUE if the given service type matches
 *  radio service type.
 *  \param[in] service_type Service Type.
 *  \param[in] is_first_radio_service Is it the first radio service.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMHELPERS_ProcessRadioGrouping (SERVICE_TYPE service_type,
        BOOLEAN *is_first_radio_service);

/*! \brief This function returns TRUE if the given eit filter params matches
 *  required serv info.
 *  \param[in] filter_eit_info eit filter type.
 *  \param[in] serv_info serv info flag.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMHELPERS_ProcessEITInfo (UBYTE filter_eit_info, SERV_INFO *serv_info);

/*! \brief Provides the primary frontend type.
 *  \return Entry Point type.
 */
USHORT SDBMHELPERS_GetEntryPointType(void);

/*! \brief This function returns TRUE if the given service matches the passed
 *  filter params.
 *  \param[in] ULONG ca_type_mask.
 *  \param[in] UBYTE free_ca_mode.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMHELPERS_ProcessServiceCAType (ULONG ca_type_mask, UBYTE free_ca_mode);

BOOLEAN SDBMHELPERS_ProcessSearchString (UBYTE* srv_title, USHORT srv_length,
        UBYTE (*string)[MAX_STRING_NAME_LEN], USHORT string_search_criteria);

BOOLEAN SDBMHELPERS_IsHiddenChannel(_in_ SERVICE_CHANNEL_NUM pseudo_ch_number);

BOOLEAN SDBMHELPERS_IsValidServiceRef(_in_ SERVICE_REF* serv_ref);

STATUS SDBMHELPERS_GetCurrentTableVersion(_in_ TABLE_TYPE tbl_type,
    _out_ UBYTE *version_number);

STATUS SDBMHELPERS_CompareDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true);

STATUS SDBMHELPERS_CompareSATDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true);

void SDBMHELPERS_PrepareForSDTAcquisitionUpdates(void);

void SDBMHELPERS_ProcessSDTCollectionStatus(_in_ void *payload);

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
void SDBMHELPERS_ResetSkipChannelLinkageListCache(void);
#endif

BOOLEAN SDBMHELPERS_PopulateTransponderList(void);

void SDBMHELPERS_ProcessSDTAcquisitionTimedOutEvent(ULONG event, void *payload);

#endif

