/*
    Copyright (c) NDS Limited 20012

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _CODEC_NUMBERS_H
#define _CODEC_NUMBERS_H


#ifdef __cplusplus
extern "C" {
#endif

/**
@brief Codec Numbers

*/
namespace abr {

namespace codecs {

/******************************************************************************/
/* AUDIO Codecs                                                               */

// AAC
static const porting::uint32_t CODEC_AUDIO_AAC_1             = 0x2000U;

// AC3
static const porting::uint32_t CODEC_AUDIO_AC3_1             = 0x2000U;
static const porting::uint32_t CODEC_AUDIO_AC3_2             = 0x2001U;
static const porting::uint32_t CODEC_AUDIO_AC3_3             = 0x8192U;

// MPEG
static const porting::uint32_t CODEC_AUDIO_MPEG1_LAYER2      = 0x0080U;
static const porting::uint32_t CODEC_AUDIO_MPEG1_LAYER3_1    = 0x0055U;
static const porting::uint32_t CODEC_AUDIO_MPEG1_LAYER3_2    = 0x0085U;

// Microsoft
static const porting::uint32_t CODEC_AUDIO_MS_ADPCM_1        = 0x0017U;
static const porting::uint32_t CODEC_AUDIO_MS_ADPCM_2        = 0x0002U;

// PCM
static const porting::uint32_t CODEC_AUDIO_PCM               = 0x0001U;


/***************************************************************************************/
/* VIDEO Codecs                                                                        */
/* Video Codecs used FourCC codes                                                      */
/* FourCC values documented by Microsoft at:                                           */
/* https://msdn.microsoft.com/en-us/library/windows/desktop/aa370819%28v=vs.85%29.aspx */
/* https://msdn.microsoft.com/en-us/library/windows/desktop/bb970509%28v=vs.85%29.aspx */

static const porting::uint8_t FOURCC_SIZE                          = 4;
static const char CODEC_VIDEO_AVC1[FOURCC_SIZE]           =  {'A','V','C','1'}; // H.264 bitstream without start codes
static const char CODEC_VIDEO_H264[FOURCC_SIZE]           =  {'H','2','6','4'}; // H.264 bitstream with start codes.
static const char CODEC_VIDEO_HEVC[FOURCC_SIZE]           =  {'H','E','V','C'}; // H.265 bitstream

static const char CODEC_VIDEO_MPEG4_PART2_1[FOURCC_SIZE]  =  {'M','P','4','V'}; // MPEG-4 part 2 video.
static const char CODEC_VIDEO_MPEG4_PART2_2[FOURCC_SIZE]  =  {'M','4','S','2'}; // MPEG-4 part 2 video.
static const char CODEC_VIDEO_MPEG1[FOURCC_SIZE]          =  {'M','P','G','1'}; // MPEG-1 video..

static const char CODEC_VIDEO_WMV7[FOURCC_SIZE]           =  {'W','M','V','1'}; // Windows Media Video 7 codec.
static const char CODEC_VIDEO_WMV8[FOURCC_SIZE]           =  {'W','M','V','2'}; // Windows Media Video 8 codec.
static const char CODEC_VIDEO_WMV9[FOURCC_SIZE]           =  {'W','M','V','3'}; // Windows Media Video 9 codec
static const char CODEC_VIDEO_WMV9A_ADVANCED[FOURCC_SIZE] =  {'W','V','C','1'}; // SMPTE 421M ("VC-1"). Content encoded with Windows Media Video 9 Advanced Profile.
static const char CODEC_VIDEO_WMV9_1[FOURCC_SIZE]         =  {'W','V','P','2'}; // Windows Media Video 9.1 Image v2 codec.

}/* namespace */
} /* namespace */

#ifdef __cplusplus
}
#endif


#endif /* _CODEC_NUMBERS_H */



