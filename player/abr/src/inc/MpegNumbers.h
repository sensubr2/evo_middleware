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

#ifndef _MPEG_NUMBERS_H
#define _MPEG_NUMBERS_H

/** @cond INTERNAL_API */

#ifdef __cplusplus
extern "C" {
#endif

/**
@brief MPEG Numbers - Constants defined by MPEG ISO/IEC 13818

This file defines MPEG numbers as defined in ISO/IEC 13818
*/

namespace iso13818_1 {

enum MPEG_INVALID_VALUES {
    MPEG_INVALID_VERSION    = 0xFFU /**< An invalid value for version numbers found in MPEG tables. */
};


/******************************************************************************/
/**
 * @defgroup MPEG_NUMBERS_TIDS MPEG Table ID Allocations
 *
 * These numbers are the MPEG defined table ID allocations.
 *
 * @{
 */
enum MPEG_TABLE_IDS {
    PAT_TABLE_ID = 0x00U, /**< PAT Table ID */
    CAT_TABLE_ID = 0x01U, /**< Conditional Access Table ID */
    PMT_TABLE_ID = 0x02U  /**< PMT Table ID */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup MPEG_NUMBERS_STREAM_TYPES MPEG Stream Type Allocations
 *
 * These numbers are the MPEG defined Stream Type allocations.
 *
 * In ISO/IEC 13818-1:2015 these can be found in Table 2-34 - Stream type assignments
 *
 * @{
 */
enum MPEG_STREAM_TYPES {
    MPEG_ST_INVALID_STREAM                         = 0x00U, /* ITU-T | ISO/IEC Reserved */
    MPEG_ST_MPEG_1_VIDEO                           = 0x01U, /* ISO/IEC 11172-2 Video */
    MPEG_ST_MPEG_2_VIDEO                           = 0x02U, /* ITU-T Rec. H.262 | ISO/IEC 13818-2 Video or ISO/IEC 11172-2 constrained parameter video stream */
    MPEG_ST_MPEG_1_AUDIO                           = 0x03U, /* ISO/IEC 11172-3 Audio */
    MPEG_ST_MPEG_2_AUDIO                           = 0x04U, /* ISO/IEC 13818-3 Audio */
    MPEG_ST_PRIVATE_SECTIONS                       = 0x05U, /* ITU-T Rec. H.222.0 | ISO/IEC 13818-1 private_sections */
    MPEG_ST_STREAM_PRIVATE_DATA                    = 0x06U, /* ITU-T Rec. H.222.0 | ISO/IEC 13818-1 PES packets containing private data */
    MPEG_ST_DSMCC_DATA                             = 0x0BU, /* ISO/IEC 13818-6 type B */
    MPEG_ST_MPEG_2_AUDIO_AAC                       = 0x0FU, /* ISO/IEC 13818-7 Audio with ADTS transport syntax */
    MPEG_ST_MPEG_4_VIDEO                           = 0x10U, /* ISO/IEC 14496-2 Visual */
    MPEG_ST_MPEG_4_AUDIO                           = 0x11U, /* ISO/IEC 14496-3 Audio with the LATM transport syntax as defined in ISO/IEC 14496-3*/
    MPEG_ST_MPEG_4_VIDEO_AVC                       = 0x1BU, /* AVC video stream as defined in ITU-T Rec. H.264 | ISO/IEC 14496-10 Video */
    MPEG_ST_MPEG_VIDEO_HEVC                        = 0x24U, /* HEVC video stream / ITU-T Rec. H.265 | ISO/IEC 23008-2 */
    MPEG_ST_MPEG_EAC3_AUDIO                        = 0x87U, /* Enhanced AC3 */

    // Apple Sample Encryption types. Documentation: https://developer.apple.com/library/ios/documentation/AudioVideo/Conceptual/HLS_Sample_Encryption/TransportStreamSignaling/TransportStreamSignaling.html#//apple_ref/doc/uid/TP40012862-CH3-SW1 

    MPEG_ST_MPEG_4_VIDEO_AVC_SAMPLE_ENCRYPTION     = 0xDB, /* H.264 */
    MPEG_ST_AUDIO_AAC_SAMPLE_ENCRYPTION            = 0xCF, /* AAC Audio */
    MPEG_ST_AUDIO_AC3_SAMPLE_ENCRYPTION            = 0xC1, /* AC3 Audio */
    MPEG_ST_AUDIO_AC3_ENHANCED_SAMPLE_ENCRYPTION   = 0xC2, /* AC3 enhanced Audio */
};
/** @} */


/**
 * @defgroup MPEG_NUMBERS_PRIV_STREAM_TYPES MPEG Private Stream Type Allocations
 *
 * These numbers are defined within the range of private MPEG stream types.
 *
 * @{
 */
enum MPEG_PRIV_STREAM_TYPES {
    MPEG_ST_SCTE_54_MPEG_2_VIDEO        = 0x80U, /**< SCTE(ATSC) MPEG-2 Video. */
    MPEG_ST_ATSC_A52_AC_3_AUDIO         = 0x81U  /**< ATSC AC-3 Audio. */
    };
/** @} */


/******************************************************************************/
/**
 * @defgroup MPEG_NUMBERS_DESCRIPTOR_TAGS MPEG Descriptor tag definitions
 *
 * These numbers are the MPEG defined descriptor tags.
 *
 * @{
 */
enum MPEG_DESCRIPTOR_TAGS {
    MPEG_DT_RESERVED_0                      = 0x00U,
    MPEG_DT_RESERVED_1                      = 0x01U,
    MPEG_DT_VIDEO_STREAM                    = 0x02U,
    MPEG_DT_AUDIO_STREAM                    = 0x03U,
    MPEG_DT_HIERARCHY                       = 0x04U,
    MPEG_DT_REGISTRATION                    = 0x05U,
    MPEG_DT_DATA_STREAM_ALIGNMENT           = 0x06U,
    MPEG_DT_TARGET_BACKGROUND_GRID          = 0x07U,
    MPEG_DT_VIDEO_WINDOW                    = 0x08U,
    MPEG_DT_CA                              = 0x09U,
    MPEG_DT_ISO_639_LANGUAGE                = 0x0AU,
    MPEG_DT_SYSTEM_CLOCK                    = 0x0BU,
    MPEG_DT_MULTIPLEX_BUFFER_UTILIZATION    = 0x0CU,
    MPEG_DT_COPYRIGHT                       = 0x0DU,
    MPEG_DT_MAXIMUM_BITRATE                 = 0x0EU,
    MPEG_DT_PRIVATE_DATA_INDICATOR          = 0x0FU,
    MPEG_DT_CAROUSEL_IDENTIFIER             = 0x13U,
    MPEG_DT_ASSOCIATION_TAG                 = 0x14U,
    MPEG_DT_MPEG_4_AVC_TAG                  = 0x28U,
    MPEG_DT_DATA_BROADCAST_ID               = 0x66U,
    MPEG_DT_ATSC_AC3_AUDIO_DESCRIPTOR       = 0x81U, /**< defined in ATSC A/52 */
    MPEG_DT_SCTE_CUE_IDENTIFIER             = 0x8AU, /**< defined in ANSI/SCTE 35 2007 */
    MPEG_DT_SKY_OPENTV                      = 0x90U,
    MPEG_DT_SKY_OPENTV_TRACK_TAG            = 0xFEU,
    MPEG_DT_SKY_OPENTV_TRACK_TAG_ATTRIBS    = 0xFDU,
    MPEG_DT_OTTABR_DELIVERY_SYSTEM          = 0xFEU  /**< OTT ABR delivery descriptor */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup MPEG_NUMBERS_AUDIO_TYPES MPEG Audio Type Allocations
 *
 * These numbers are the MPEG defined Audio Type allocations.
 *
 * @{
 */
enum MPEG_AUDIO_TYPES {
    MPEG_AT_UNDEFINED                   = 0x00U,
    MPEG_AT_CLEAN_EFFECTS               = 0x01U,
    MPEG_AT_HEARING_IMPAIRED            = 0x02U,
    MPEG_AT_VISUAL_IMPAIRED_COMMENTARY  = 0x03U
};
/** @} */


enum MPEG_SECTION_MAX_NUMBERS {
    MPEG_MAX_SECTION_LENGTH            = 4096U, /**< The maximum number of bytes in an MPEG section */
    MPEG_MAX_SECTIONS_IN_SUBTABLE      = 256U   /**< Maximum number of sections in subtable. */
};

/******************************************************************************/
/**
 * @defgroup MPEG_SCTE_DESCRIPTORS MPEG ANSI/SCTE 35 2007 Definitions
 *
 * These numbers are defined in ANSI/SCTE 35 2007
 *
 * @{
 */
enum MPEG_SCTE_DESCRIPTORS_LONG {
   MPEG_SCTE_SPLICE_FORMAT_IDENTIFIER     = 0x43554549U  /**< ASCII "CUEI" */
};

enum MPEG_SCTE_DESCRIPTORS {
    MPEG_SCTE_CUE_TYPE_SPLICE              = 0x00U, /**< Splice Insert/Splice Null/Splice Schedule */
    MPEG_SCTE_CUE_TYPE_ALL                 = 0x01U, /**< All Commands */
    MPEG_SCTE_CUE_TYPE_SEGMENTATION        = 0x02U, /**< Segmentation */
    MPEG_SCTE_CUE_TYPE_TIERED_SPLICE       = 0x03U, /**< Tiered Splicing */
    MPEG_SCTE_CUE_TYPE_TIERED_SEGMENTATION = 0x04U, /**< Tiered Segmentation */
    MPEG_SCTE_CUE_TYPE_PRIVATE_MESSAGE     = 0x80U  /**< Private Message */
};
/** @} */

/******************************************************************************/
/**
 * @defgroup MPEG_ATSC_DESCRIPTORS MPEG ATSC Definitions
 *
 * These numbers are defined in ATSC documents
 *
 * @{
 */
enum MPEG_ATSC_DESCRIPTORS {
    MPEG_ATSC_A52_BSMOD_ASSOC_SERV_VISUALLY_IMPAIRED = 0x02U, /**< Associated service: visually impaired (VI) */
    MPEG_ATSC_A52_BSMOD_INVALID                      = 0x0FU  /**< Invalid out-of-range value */
};
/** @} */


/******************************************************************************/
/**
 * @defgroup MPEG_NUMBERS_DESCRIPTOR_INTERNALS MPEG Descriptor internal definitions
 *
 * These numbers are MPEG defined  'internal' numbers, so e.g. a CRC length
 *
 * @{
 */
enum MPEG_DESCRIPTOR_INTERNALS {
    MPEG_PMT_CRC_LEN_BYTES              = 0x04U,
    MPEG_PMT_HDR_LEN_BYTES              = 0x0CU,
    MPEG_PMT_HDR_LEN_BYTES_AFTER_LENGTH = 0x09U,
    MPEG_PMT_ES_HDR_LEN_BYTES           = 0x05U
};
/** @} */


#ifdef __cplusplus
}
#endif

} /* namespace */

#endif /* _MPEG_NUMBERS_H */

