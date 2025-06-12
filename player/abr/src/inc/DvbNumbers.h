/*
    Copyright (c) NDS Limited 2007

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _DVB_NUMBERS_H
#define _DVB_NUMBERS_H

#ifdef __cplusplus
extern "C" {
#endif

/**
@brief DVB Numbers - Constants defined by DVB ETSI EN 300 468

This file defines DVB numbers as defined in DVB ETSI EN 300 468
*/
namespace etsi_dvb {

/******************************************************************************/

/**
 * @defgroup DVB_NUMBERS_UNINITIALISED_VALUES
 *
 * These numbers are the DVB defined uninitialised values
 *
 * @{
 */
 /* Defined in Draft ETSI TR 101 162 V1.2.1 (2001-01-30) as 16 bit numbers
    Therefore anything above 16bits is an illegal value */
enum DVB_UNINITIALISED_VALUES {
     DVB_UNINITIALISED_ORIGINAL_NETWORK_ID  = 0xFFFFFFFFU,    /**< Defines an uninitialised original network id value */
     DVB_UNINITIALISED_TRANSPORT_STREAM_ID  = 0xFFFFFFFFU,    /**< Defines an uninitialised transport stream id value */
     DVB_UNINITIALISED_SERVICE_ID           = 0xFFFFFFFFU,    /**< Defines an uninitialised service id value */
     DVB_UNINITIALISED_PROGRAM_ID           = 0xFFFFFFFFU,    /**< Defines an uninitialised program id value */
     DVB_INVALID_PDSD                       = 0xFFFFFFFFU     /**< Defines an uninitialised private data specifier descriptor value */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_NUMBERS_TIDS DVB Table ID Allocations
 *
 * These numbers are the DVB defined table ID allocations.
 *
 * @{
 */
enum DVB_TABLE_IDS {
/* User defined Table Ids */
#if defined (METADATA_SI_DVB_MH_UPDATE_CAROUSEL) || (defined (METADATA_SI_IP_CMDC) && !defined(METADATA_SI_XSI_SSR))
    TABLE_ID_USER_DEFINED_IOT   = 0x9AU,     /**< IOT Table ID */
#endif  /* METADATA_SI_DVB_MH_UPDATE_CAROUSEL OR (METADATA_SI_IP_CMDC AND NOT METADATA_SI_XSI_SSR) */
    TABLE_ID_NIT_A              = 0x40U,     /**< NIT (Actual, Table ID */
    TABLE_ID_NIT_O              = 0x41U,     /**< NIT (Other, Table ID */
    TABLE_ID_SDT_A              = 0x42U,     /**< SDT (Actual, Table ID */
    TABLE_ID_SDT_O              = 0x46U,     /**< SDT (Other, Table ID */
    TABLE_ID_BAT                = 0x4AU,     /**< BAT Table ID */
    TABLE_ID_EIT_PF_A           = 0x4EU,     /**< EIT-PF (Actual, Table ID */
    TABLE_ID_EIT_PF_O           = 0x4FU,     /**< EIT-PF (Other, Table ID */
    TABLE_ID_EIT_S_A            = 0x50U,     /**< EIT-S (Actual, base Table ID  (Range is from 0x50 to 0x5F, */
    TABLE_ID_EIT_S_O            = 0x60U,     /**< EIT-S (Other, base Table ID (Range is from 0x60 to 0x6F, */
    TABLE_ID_TDT                = 0x70U,     /**< Time and Date Table ID */
    TABLE_ID_TOT                = 0x73U      /**< Time Offset Table ID */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_NUMBERS_EIT_S_VALUES DVB EIT-S Values
 *
 * These numbers are for use with EIT-S tables.
 *
 * @{
 */
enum DVB_EIT_S_VALUES {
     DVB_EIT_S_TABLE_ID_BASE_MASK                = 0xF0u, /**< Mask to convert an EIT-S table ID to its base value. */
     DVB_EIT_S_TABLE_ID_PERIOD_MASK              = 0x0Fu, /**< Mask to convert an EIT-S table ID to its period offset 4-day period,. */
     DVB_EIT_S_MAX_SUBTABLES                     = 0x10u, /**< Maximum number of EIT subtables 4-day periods,. */
     DVB_EIT_S_DAYS_SCHEDULE_PER_SUBTABLE        = 4u,    /**< The number of days of schedule covered by a single EIT-S table ID. */
     DVB_EIT_S_MAX_DAYS_SCHEDULE                 = DVB_EIT_S_MAX_SUBTABLES * DVB_EIT_S_DAYS_SCHEDULE_PER_SUBTABLE, /**< Maximum number of days of schedule supported at the moment */
     DVB_EIT_S_SECTIONS_IN_SEGMENT               = 8u,    /**< Maximum number of sections in a segment. */
     DVB_EIT_S_SECTIONS_IN_DAY                   = 64u,   /**< Maximum number of sections in a day. */
     DVB_EIT_S_SEGMENTS_IN_DAY                   = 8u,    /**< Number of segments in a day. */
     DVB_EIT_S_SEGMENTS_IN_SUBTABLE              = 32u,   /**< Number of segments ina a subtable 4-day period,. */
     DVB_EIT_S_HOURS_IN_SEGMENT                  = 3u,    /**< Number of hours covered by a segment. */
     DVB_EIT_S_SECTION_NUMBER_SEGMENT_INDEX_MASK = 0x07u, /**< Mask to get index in segment from section number. */
     DVB_EIT_S_SECTION_NUMBER_TO_SEGMENT         = 3u,    /**< Do section_num >> DVB_EIT_S_SECTION_NUMBER_TO_SEGMENT, to get segment number. */
     DVB_EIT_S_SECTION_NUMBER_TO_DAY             = 6u,    /**< Do section_num >> DVB_EIT_S_SECTION_NUMBER_TO_DAY, to get day in subtable. */
     DVB_EIT_S_SECTION_NUMBER_OFFSET_IN_DAY_MASK = 0x3Fu  /**< Mask to convert the EIT-S section number into the section number offset within a day. */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_NUMBERS_SDT_RUNNING_STATUS DVB SDT Running Status
 *
 * These numbers are the DVB defined numbers for Running Status defined in the SDT.
 *
 * @{
 */
enum DVB_SDT_RUNNING_STATUS {
    DVB_RUNNING_STATUS_UNKNOWN      = 0x00U, /**< The running status is unknown */
    DVB_RUNNING_STATUS_NOT_RUNNING  = 0x01U, /**< The service is currently not running */
    DVB_RUNNING_STATUS_STARTING     = 0x02U, /**< The service is starting to run in a few seconds */
    DVB_RUNNING_STATUS_PAUSING      = 0x03U, /**< The service is paused */
    DVB_RUNNING_STATUS_RUNNING      = 0x04U  /**< The service is running */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_NUMBERS_SDT_SERVICE_TYPES DVB SDT Service Types
 *
 * These numbers are the DVB defined numbers for Service Type defined in the SDT.
 *
 * @{
 */
enum DVB_SDT_SERVICE_TYPES {
    DVB_SERVICE_ALL_TYPES                       = 0x00U,     /**< DVB reserved, used to signal all values */
    DVB_SERVICE_DTV                             = 0x01U,
    DVB_SERVICE_DRADIO                          = 0x02U,
    DVB_SERVICE_TELETEXT                        = 0x03U,
    DVB_SERVICE_NVOD_REF                        = 0x04U,
    DVB_SERVICE_NVOD_SHIFT                      = 0x05U,
    DVB_SERVICE_MOSAIC                          = 0x06U,
    DVB_SERVICE_ADVANCED_CODEC_DRADIO           = 0x0AU,
    DVB_SERVICE_ADVANCED_CODEC_MOSAIC           = 0x0BU,
    DVB_SERVICE_DATA                            = 0x0CU,
    DVB_SERVICE_RCS_MAP                         = 0x0EU,
    DVB_SERVICE_RCS_FLS                         = 0x0FU,
    DVB_SERVICE_MPEG2_HDTV                      = 0x11U,
    DVB_SERVICE_ADVANCED_CODEC_SD_DTV           = 0x16U,
    DVB_SERVICE_ADVANCED_CODEC_SD_NVOD_SHIFT    = 0x17U,
    DVB_SERVICE_ADVANCED_CODEC_SD_NVOD_REF      = 0x18U,
    DVB_SERVICE_ADVANCED_CODEC_HD_DTV           = 0x19U,
    DVB_SERVICE_ADVANCED_CODEC_HD_NVOD_SHIFT    = 0x1AU,
    DVB_SERVICE_ADVANCED_CODEC_HD_NVOD_REF      = 0x1BU,
    DVB_SERVICE_MH_DATA                         = 0xC1U,     /**< within user defined range */
    DVB_SERVICE_BDL                             = 0xC6U,     /**< within user defined range */
    DVB_SERVICE_PRIVATE_DTV                     = 0xD3U      /**< within user defined range */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_NUMBERS_DESCRIPTOR_TAGS DVB Descriptor tag definitions
 *
 * These numbers are the DVB defined descriptor tags.
 *
 * @{
 */
enum DVB_DESCRIPTOR_TAG {
    DVB_DT_NETWORK_NAME                 = 0x40U,
    DVB_DT_SERVICE_LIST                 = 0x41U,
    DVB_DT_STUFFING                     = 0x42U,
    DVB_DT_SAT_DELIVERY_SYSTEM          = 0x43U,         /**< DVB-S delivery descriptor */
    DVB_DT_CABLE_DELIVERY_SYSTEM        = 0x44U,         /**< DVB-C delivery descriptor */
    DVB_DT_RESERVED_FOR_FUTURE1         = 0x45U,
    DVB_DT_RESERVED_FOR_FUTURE2         = 0x46U,
    DVB_DT_BOUQUET_NAME                 = 0x47U,
    DVB_DT_SERVICE                      = 0x48U,
    DVB_DT_COUNTRY_AVALABILITY          = 0x49U,
    DVB_DT_LINKAGE                      = 0x4AU,
    DVB_DT_NVOD_REF                     = 0x4BU,
    DVB_DT_TIME_SHIFTED_SERVICE         = 0x4CU,
    DVB_DT_SHORT_EVENT                  = 0x4DU,
    DVB_DT_EXTENDED_EVENT               = 0x4EU,
    DVB_DT_TIME_SHIFTED_EVENT           = 0x4FU,
    DVB_DT_COMPONENT                    = 0x50U,
    DVB_DT_MOSAIC                       = 0x51U,
    DVB_DT_STREAM_IDENTIFIER            = 0x52U,
    DVB_DT_CA_IDENTIFIER                = 0x53U,
    DVB_DT_CONTENT                      = 0x54U,
    DVB_DT_PARENTAL_RATING              = 0x55U,
    DVB_DT_TELETEXT                     = 0x56U,
    DVB_DT_TELEPHONE                    = 0x57U,
    DVB_DT_LOCAL_TIME_OFFSET            = 0x58U,
    DVB_DT_SUBTITLES                    = 0x59U,
    DVB_DT_TERRESTRIAL_DELIVERY_SYSTEM  = 0x5AU,
    DVB_DT_MULTILINGUAL_NETWORK_NAME    = 0x5BU,
    DVB_DT_MULTILINGUAL_BOUQUET_NAME    = 0x5CU,
    DVB_DT_MULTILINGUAL_SERVICE_NAME    = 0x5DU,
    DVB_DT_MULTILINGUAL_COMPONENT_NAME  = 0x5EU,
    DVB_DT_PRIVATE_DATA_SPECIFIER       = 0x5FU,
    DVB_DT_SERVICE_MOVE                 = 0x60U,
    DVB_DT_SHORT_SMOTHING_BUFFER        = 0x61U,
    DVB_DT_FREQUENCY_LIST               = 0x62U,
    DVB_DT_PARTIAL_TRANSPORT_STREAM     = 0x63U,
    DVB_DT_DATA_BROADCAST               = 0x64U,
    DVB_DT_CA_SYSTEM                    = 0x65U,
    DVB_DT_DATA_BROADCAST_ID            = 0x66U,
    DVB_DT_AC3_DVB_AUDIO_STREAM         = 0x6AU,
    DVB_DT_CONTENT_IDENTIFIER           = 0x76U,
    DVB_DT_SAT_S2_DELIVERY_SYSTEM       = 0x79U,
    DVB_DT_EAC3_DVB_AUDIO_STREAM        = 0x7AU,
    DVB_PRIVATE_DATA_RANGE_START        = 0x80U
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_PARENTAL_RATINGS DVB Parental Rating Definitions
 *
 * These numbers are DVB defined within the DVB Parental Ratings system
 *
 * @{
 */
enum DVB_PARENTAL_RATINGS {
    DVB_PARENTAL_RATING_NONE    = 0x00U
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_PRIVATE_DATA_SPECIFIERS DVB Private Data Specifiers Definitions
 *
 * These numbers are DVB defined within the DVB private data specifier system
 *
 * @{
 */
enum DVB_PRIVATE_DATA_SPECIFIERS {
    DVB_PRIVATE_DATA_SPECIFIER_LEN     = 0x04UL,
    DVB_PRIVATE_DATA_SPECIFIER_BSKYB_1 = 0x02UL
};
/** @} */

/******************************************************************************/
/**
 * @defgroup DVB_DATA_BROADCAST_IDS DVB Data Broadacst Id Definitions
 *
 * These numbers are DVB-defined Data broadcast ID values
 *
 * @{
 */
enum DVB_DATA_BROADCAST_IDS {
    DVB_DATA_BROADCAST_ID_MHC  = 0x010BU /**< DVB Data broadcast ID descriptor for Media Highway Carousel stream */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_LT DVB Linkage Type Definitions
 *
 * Linkage types defined by the DVB protocol
 *
 * @{
 */
enum DVB_LINKAGE_TYPE {
     DVB_LT_RESERVED                     = 0x00U, /**< Reserved type */
     DVB_LT_INFORMATION_SERVICE          = 0x01U, /**< Information service */
     DVB_LT_EPG_SERVICE                  = 0x02U, /**< EPG service */
     DVB_LT_CA_REPLACEMENT_SERVICE       = 0x03U, /**< CA replacement service */
     DVB_LT_COMPLETE_BAT_OR_NIT_TS       = 0x04U, /**< TS containing complete Network/Bouquet SI */
     DVB_LT_SERVICE_REPLACEMENT_SERVICE  = 0x05U, /**< Service replacement service */
     DVB_LT_DATA_BROADCAST_SERVICE       = 0x06U, /**< Data broadcast service */
     DVB_LT_RCS_MAP                      = 0x07U, /**< RCS map */
     DVB_LT_MOBILE_HAND_OVER             = 0x08U, /**< Mobile hand-over */
     DVB_LT_SSU_SERVICE                  = 0x09U, /**< System Software Update Service*/
     DVB_LT_SSU_BAT_OR_NIT_TS            = 0x0AU, /**< TS containing SSU BAT or NIT */
     DVB_LT_IP_MAC_NOTIFICATION_SERVICE  = 0x0BU, /**< IP/MAC Notification Service */
     DVB_LT_INT_BAT_OR_NIT_TS            = 0x0CU, /**< TS containing INT BAT or NIT */
     DVB_LT_DEFAULT_TV                   = 0xD2U, /**< Linkage type for a default TV*/
     DVB_LT_PROMOTIONAL_SERVICE          = 0xD1U  /**< Linkage type for a promotional service*/
};
/** @} */


/******************************************************************************/
/**
 * @defgroup DVB_MISC DVB Miscellaneous Definitions
 *
 * Various values that don't belong in a particulare group
 *
 * @{
 */
enum DVB_MISC_VALUES {
    DVB_DESC_HEADER_LEN                 = 0x02u    /* Length in bytes of a descriptor tag and length field */
};
/**  @} */

} /* namespace */

#ifdef __cplusplus
}
#endif


#endif /* _DVB_NUMBERS_H */



