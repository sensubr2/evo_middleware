#ifndef AV_CODEC_H

/*Codec definitions*/
/*Video codec ids*/
#define VIDEO_CODEC                      (0x80000000U)
#define VIDEO_CODEC_ID_AVC               (VIDEO_CODEC | 0x1U)
#define VIDEO_CODEC_ID_MPEG2             (VIDEO_CODEC | 0x2U)
#define VIDEO_CODEC_ID_WMV1              (VIDEO_CODEC | 0x3U)
#define VIDEO_CODEC_ID_WMV2              (VIDEO_CODEC | 0x4U)
#define VIDEO_CODEC_ID_WMV3              (VIDEO_CODEC | 0x5U)
#define VIDEO_CODEC_ID_VC1               (VIDEO_CODEC | 0x6U)
#define VIDEO_CODEC_ID_MPEG2_DVR_MS      (VIDEO_CODEC | 0x7U)
#define VIDEO_CODEC_ID_MSMPEG4_V1        (VIDEO_CODEC | 0x8U)
#define VIDEO_CODEC_ID_MSMPEG4_V2        (VIDEO_CODEC | 0x9U)
#define VIDEO_CODEC_ID_MSMPEG4_V3        (VIDEO_CODEC | 0x10U)
#define VIDEO_CODEC_ID_MP4S              (VIDEO_CODEC | 0x11U)
#define VIDEO_CODEC_ID_MPG1              (VIDEO_CODEC | 0x12U)
#define VIDEO_CODEC_ID_MPG2              (VIDEO_CODEC | 0x13U)
#define VIDEO_CODEC_ID_RV40              (VIDEO_CODEC | 0x14U)
#define VIDEO_CODEC_ID_MPEG4             (VIDEO_CODEC | 0x15U)
#define VIDEO_CODEC_ID_RV20              (VIDEO_CODEC | 0x16U)
#define VIDEO_CODEC_ID_THEORA            (VIDEO_CODEC | 0x17U)
#define VIDEO_CODEC_ID_H264              (VIDEO_CODEC | 0x18U)
#define VIDEO_CODEC_ID_MPEG1VIDEO        (VIDEO_CODEC | 0x19U)
#define VIDEO_CODEC_ID_MPEG2VIDEO        (VIDEO_CODEC | 0x20U)
#define VIDEO_CODEC_ID_DVVIDEO           (VIDEO_CODEC | 0x21U)
#define VIDEO_CODEC_ID_FLV1              (VIDEO_CODEC | 0x22U)
#define VIDEO_CODEC_ID_VP6F              (VIDEO_CODEC | 0x23U)
#define VIDEO_CODEC_ID_VP6A              (VIDEO_CODEC | 0x24U)
#define VIDEO_CODEC_ID_CINEPAK           (VIDEO_CODEC | 0x25U)

/*Audio codec ids*/
#define AUDIO_CODEC                     (0x40000000U)
#define AUDIO_CODEC_ID_AAC              (AUDIO_CODEC | 0x1U)
#define AUDIO_CODEC_ID_MP2              (AUDIO_CODEC | 0x2U)
#define AUDIO_CODEC_ID_AC3              (AUDIO_CODEC | 0x4U)
#define AUDIO_CODEC_ID_EAC3             (AUDIO_CODEC | 0x5U)
#define AUDIO_CODEC_ID_MP3              (AUDIO_CODEC | 0x8U)
#define AUDIO_CODEC_ID_WMA_V1           (AUDIO_CODEC | 0x9U)
#define AUDIO_CODEC_ID_WMA_V2           (AUDIO_CODEC | 0xAU)
#define AUDIO_CODEC_ID_WMA_PRO          (AUDIO_CODEC | 0xBU)
#define AUDIO_CODEC_ID_WMA_LOSSLESS     (AUDIO_CODEC | 0xCU)
#define AUDIO_CODEC_ID_VORBIS           (AUDIO_CODEC | 0xDU)
#define AUDIO_CODEC_ID_WMA2             (AUDIO_CODEC | 0xEU)
#define AUDIO_CODEC_ID_AMR_NB           (AUDIO_CODEC | 0xFU)
#define AUDIO_CODEC_ID_COOK             (AUDIO_CODEC | 0x10U)
#define AUDIO_CODEC_ID_FLAC             (AUDIO_CODEC | 0x11U)
#define AUDIO_CODEC_ID_QDM2             (AUDIO_CODEC | 0x12U)
#define AUDIO_CODEC_ID_TTA              (AUDIO_CODEC | 0x13U)
#define AUDIO_CODEC_ID_MP1              (AUDIO_CODEC | 0x14U)
#define AUDIO_CODEC_ID_PCM_U8           (AUDIO_CODEC | 0x15U)
#define AUDIO_CODEC_ID_ADPCM_SWF        (AUDIO_CODEC | 0x16U)
#define AUDIO_CODEC_ID_SPEEX            (AUDIO_CODEC | 0x17U)
#define AUDIO_CODEC_ID_NELLYMOSER       (AUDIO_CODEC | 0x18U)
#define AUDIO_CODEC_ID_DTS              (AUDIO_CODEC | 0x19U)

/*PCM definitions*/
#define AUDIO_CODEC_ID_PCM              (AUDIO_CODEC | 0x800U)
#define AUDIO_CODEC_ID_PCM_S8           (AUDIO_CODEC_ID_PCM | 0x1U)
#define AUDIO_CODEC_ID_PCM_S16LE        (AUDIO_CODEC_ID_PCM | 0x2U)
#define AUDIO_CODEC_ID_PCM_S16BE        (AUDIO_CODEC_ID_PCM | 0x3U)
#define AUDIO_CODEC_ID_PCM_S32BE        (AUDIO_CODEC_ID_PCM | 0x4U)
#define AUDIO_CODEC_ID_PCM_S32LE        (AUDIO_CODEC_ID_PCM | 0x5U)
#define AUDIO_CODEC_ID_PCM_S24BE        (AUDIO_CODEC_ID_PCM | 0x6U)
#define AUDIO_CODEC_ID_PCM_S24LE        (AUDIO_CODEC_ID_PCM | 0x7U)


#define SUBTITLE_CODEC                  (0x20000000U)
#define SUBTITLE_CODEC_ID_TEXT          (SUBTITLE_CODEC | 0x1U)
#define SUBTITLE_CODEC_ID_SSA           (SUBTITLE_CODEC | 0x2U)
#define SUBTITLE_CODEC_ID_MOV_TEXT      (SUBTITLE_CODEC | 0x3U)
#define SUBTITLE_CODEC_ID_MP4S          (SUBTITLE_CODEC | 0x4U)
#define SUBTITLE_CODEC_ID_DVD_SUBTITLE  (SUBTITLE_CODEC | 0x5U)

#define INVALID_CODEC                   (unsigned int)0

uint32_t find_video_codec_id(const uint32_t profile_id);
uint32_t find_audio_codec_id(const uint32_t profile_id);
uint32_t find_subtitle_codec_id(const uint32_t profile_id);

#endif
