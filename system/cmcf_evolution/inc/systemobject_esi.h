/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/**
 * @brief System Object - Elementary Stream Info
 *
 *
*/

#ifndef SYSTEMOBJECT_ESI_H_
#define SYSTEMOBJECT_ESI_H_

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_ESI_ESTPID_INVALID             (0xFFFFFFFFU) /**< Invalid TPID */

/** @} */ /* SYSTEMOBJECT_ESI_ESTPID */


/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_AUDIO               (0x01U) /**< MPEG-1 Audio stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AUDIO               (0x02U) /**< MPEG-2 Audio stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_VIDEO               (0x03U) /**< MPEG-1 Video stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO               (0x04U) /**< MPEG-2 Video stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO               (0x05U) /**< MPEG-4 Video stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_DSMCC_CAROUSEL             (0x06U) /**< DSM-CC carousel stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_PES                 (0x07U) /**< MPEG-2 PES packet stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_AC3_AUDIO                  (0x08U) /**< AC3 Audio stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_AUDIO               (0x09U) /**< MPEG-4 Audio stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_TELETEXT                   (0x0AU) /**< Teletext stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_SUBTITLES                  (0x0BU) /**< Subtitles stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_PRIVATE_SECTIONS    (0x0CU) /**< Private sections stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_OTV_CAROUSEL               (0x0DU) /**< OTV carousel stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MH_CAROUSEL                (0x0EU) /**< MH Carousel stream type.
                                                                              This value will be set for streams with MPEG stream type SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_PRIVATE_SECTIONS
                                                                              if the data broadcast ID descriptor for that stream specifies that it is an MHCarousel stream */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_CNP                        (0x10U) /**< Chunk Notificaton Packet stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_RULES               (0x11U) /**< SCTE-35 rules Info*/
#define SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_SPLICE_INFO         (0x12U) /**< splice insert commands Info*/
#define SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AAC                 (0x13U) /**< MPEG-2 AAC stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_CLOSED_CAPTIONS            (0x14U) /**< Closed Caption Stream Information */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_NDS_CDT                    (0x15U) /**< NDS Code Download Type stream type */
#define SYSTEMOBJECT_ESI_STREAM_TYPE_HEVC_VIDEO                 (0x16U) /**< HEVC Video stream type*/
#define SYSTEMOBJECT_ESI_STREAM_TYPE_VP9_VIDEO                  (0x17U) /**< VP9 Video stream type*/

/** @} */ /* SYSTEMOBJECT_ESI_StreamTypes */

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_ESI_FLAG_DEFAULT_TRACK          (0x01U)  /**< Default Track Flag */
#define SYSTEMOBJECT_ESI_FLAG_NOT_DEFAULT_TRACK      (0x02U)  /**< Do Not Play As Default Track Flag  */

/** @} */ /* SYSTEMOBJECT_ESI_FLAGS */


/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_ESI_AUDIO_CHANNEL_LEFT          (0x00U)  /**< Left audio channel */
#define SYSTEMOBJECT_ESI_AUDIO_CHANNEL_RIGHT         (0x01U)  /**< Right audio channel */

/** @} */ /* SYSTEMOBJECT_ESI_AUDIO_CHANNEL */

#endif

