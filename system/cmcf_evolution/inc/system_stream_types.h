/*
    Copyright (c) NDS Limited 2006-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SYSTEM_STREAM_TYPES_H_
#define SYSTEM_STREAM_TYPES_H_

/**
 * @addtogroup SYSTEM_COMMON
 *
 * @{
 */
#define SYSTEM_STREAM_TYPE_ENC_UNDEF                  (0x00000000U)    /*!< @brief undefined Encoding format */
#define SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG1            (0x00000001U)    /*!< @brief Video Encoding format for MPEG1 */
#define SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG2            (0x00000002U)    /*!< @brief Video Encoding format for MPEG2 */
#define SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC        (0x00000003U)    /*!< @brief Video Encoding format for MPEG4_AVC */
#define SYSTEM_STREAM_TYPE_VIDEO_ENC_VC1              (0x00000004U)    /*!< @brief Video Encoding format for VC1 */
#define SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_P2         (0x00000005U)    /*!< @brief Video Encoding format for MPEG4_P2 */
#define SYSTEM_STREAM_TYPE_VIDEO_ENC_YUV422           (0x00000006U)    /*!< @brief Video Encoding format for YUV422 */
#define SYSTEM_STREAM_TYPE_VIDEO_ENC_YUV420           (0x00000007U)    /*!< @brief Video Encoding format for YUV420 */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3              (0x00000008U)    /*!< @brief Audio Encoding format for AC3 */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_DTS              (0x00000009U)    /*!< @brief Audio Encoding format for DTS */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS         (0x0000000AU)    /*!< @brief Audio Encoding format for AAC_ADTS */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_LOAS         (0x0000000BU)    /*!< @brief Audio Encoding format for AAC_LOAS */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3_PLUS         (0x0000000CU)    /*!< @brief Audio Encoding format for AC3_PLUS */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_MPEG_ISO         (0x0000000DU)    /*!< @brief Audio Encoding format for MPEG_ISO */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_DOLBY_TRUE_HD    (0x0000000EU)    /*!< @brief Audio Encoding format for Dolby TrueHD */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA9             (0x0000000FU)    /*!< @brief Audio Encoding format for WMA9 */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA_PRO          (0x00000010U)    /*!< @brief Audio Encoding format for WMA PRO */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_PCM              (0x00000011U)    /*!< @brief Audio Encoding format for PCM */
#define SYSTEM_STREAM_TYPE_SUBTITLE_ENC_SRT           (0x00000012U)    /*!< @brief Subtitle Codec for SRT */
#define SYSTEM_STREAM_TYPE_AUDIO_ENC_LPCM             (0x00000013U)    /*!< @brief Audio Encoding format for LPCM */
#define SYSTEM_STREAM_TYPE_ENC_PROFILE_ANY            (0x00000014U)    /*!< @brief encodedFormatProfile indicating to accept any format profile for video decoder */

#define SYSTEM_STREAM_TYPE_CLOSED_CAPTIONS            (0x00000015U)    /*!< @brief Closed Captions(Picture User Data) Stream Information */

#define SYSTEM_STREAM_TYPE_SUBTITLE_ENC_TTML          (0x00000017U)    /*!< @brief Subtitle Codec for Timed Text Mark-up Language subtitles*/
#define SYSTEM_STREAM_TYPE_VIDEO_ENC_HEVC             (0x00000018U)    /*!< @brief HEVC Codec*/

#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_8          (0x00000001U)     /*!< @ brief PCM Sampling rate 8khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_11_025     (0x00000002U)     /*!< @ brief PCM Sampling rate 11.025khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_12         (0x00000004U)     /*!< @ brief PCM Sampling rate 12khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_16         (0x00000008U)     /*!< @ brief PCM Sampling rate 16khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_22_05      (0x00000010U)     /*!< @ brief PCM Sampling rate 22.05khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_24         (0x00000020U)     /*!< @ brief PCM Sampling rate 24khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_32         (0x00000040U)     /*!< @ brief PCM Sampling rate 32khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_44_1       (0x00000080U)     /*!< @ brief PCM Sampling rate 44.1khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_48         (0x00000100U)     /*!< @ brief PCM Sampling rate 48khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_64         (0x00000200U)     /*!< @ brief PCM Sampling rate 64khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_88_2       (0x00000400U)     /*!< @ brief PCM Sampling rate 88.2khz*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_96         (0x00000800U)     /*!< @ brief PCM Sampling rate 96khz*/

#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_SIZE_16_16      (0x00000001U)     /*!< @ brief PCM Sampling size for 16 bits*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_SIZE_18_24      (0x00000002U)     /*!< @ brief PCM Sampling size for 18 and 24 bits*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_SIZE_20_32      (0x00000004U)     /*!< @ brief PCM Sampling size for 20 and 32 bits*/
#define SYSTEM_STREAM_TYPE_PCM_SAMPLE_SIZE_24_32      (0x00000008U)     /*!< @ brief PCM Sampling size for 24 and 32 bits*/

#define SYSTEM_STREAM_TYPE_PCM_FORMAT_BE              (0x00000001U)     /*!< @ brief PCM Format BE*/
#define SYSTEM_STREAM_TYPE_PCM_FORMAT_LE              (0x00000002U)     /*!< @ brief PCM Format LE*/
#define SYSTEM_STREAM_TYPE_PCM_FORMAT_SIGNED          (0x00000004U)     /*!< @ brief PCM Format SIGNED*/
#define SYSTEM_STREAM_TYPE_PCM_FORMAT_UNSIGNED        (0x00000008U)     /*!< @ brief PCM Format UNSIGNED*/
#define SYSTEM_STREAM_TYPE_PCM_FORMAT_STEREO          (0x00000010U)     /*!< @ brief PCM Format STEREO*/
#define SYSTEM_STREAM_TYPE_PCM_FORMAT_MONO            (0x00000020U)     /*!< @ brief PCM Format MONO */


/* @} */

#endif /* SYSTEM_STREAM_TYPES_H_ */

