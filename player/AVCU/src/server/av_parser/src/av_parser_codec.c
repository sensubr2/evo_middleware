#include "av_parser_priv.h"
#include "av_codec.h"

#include "parser_debug.h"

struct codec_profile_id_s
{    
    unsigned int profile_id;
    unsigned int codec_id;
};

const struct codec_profile_id_s video_codec_profiles[] = {
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID_LE('W', 'V', 'C', '1')}, /*WVC1*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID_LE('w', 'v', 'c', '1')}, /*WVC1*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID_LE('w', 'm', 'v', 'a')}, /*WMVA*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID_LE('W', 'M', 'V', 'A')}, /*WMVA*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID_LE('v', 'c', '-', '1')}, /*VC1*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = 0xA3},

    {.codec_id = VIDEO_CODEC_ID_WMV1,                 .profile_id = MAKE_ID_LE('W', 'M', 'V', '1')}, /*WMV1*/
	{.codec_id = VIDEO_CODEC_ID_WMV1,                 .profile_id = MAKE_ID_LE('w', 'm', 'v', '1')}, /*wmv1*/
	
    {.codec_id = VIDEO_CODEC_ID_WMV2,                 .profile_id = MAKE_ID_LE('W', 'M', 'V', '2')}, /*WMV2*/   
    {.codec_id = VIDEO_CODEC_ID_WMV2,                 .profile_id = MAKE_ID_LE('w', 'm', 'v', '2')}, /*wmv2*/

    {.codec_id = VIDEO_CODEC_ID_WMV3,                 .profile_id = MAKE_ID_LE('W', 'M', 'V', '3')}, /*WMV3*/
    {.codec_id = VIDEO_CODEC_ID_WMV3,                 .profile_id = MAKE_ID_LE('w', 'm', 'v', '3')}, /*wmv3*/

	{.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = MAKE_ID_LE('A', 'V', 'C', '1')},
    {.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = MAKE_ID_LE('a', 'v', 'c', '1')},
	{.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = MAKE_ID_LE('H', '2', '6', '4')},
    {.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = MAKE_ID_LE('h', '2', '6', '4')},
    {.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = 0x21}, /*AVC*/

    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('m', 'p', '4', 'v')},
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('m', 'p', 'g', '4')}, /*MPG4*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('M', 'P', 'G', '4')}, /*MPG4*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('D', 'X', '5', '0')}, /*DX50*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('d', 'x', '5', '0')}, /*DX50*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('D', 'I', 'V', 'X')}, /*DIVX*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('x', 'v', 'i', 'd')}, /*XVID*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('X', 'V', 'I', 'D')}, /*XVID*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID_LE('F', 'M', 'P', '4')}, /*XVID*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = 0x20},

    {.codec_id = VIDEO_CODEC_ID_MP4S,                 .profile_id = MAKE_ID_LE('M', 'P', '4', 'S')}, 

    {.codec_id = VIDEO_CODEC_ID_MSMPEG4_V1,           .profile_id = MAKE_ID_LE('M', 'P', '4', '1')}, /*MP41*/
    {.codec_id = VIDEO_CODEC_ID_MSMPEG4_V2,           .profile_id = MAKE_ID_LE('M', 'P', '4', '2')}, /*MP42*/
    {.codec_id = VIDEO_CODEC_ID_MSMPEG4_V3,           .profile_id = MAKE_ID_LE('M', 'P', '4', '3')}, /*MP43*/

    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'c', 'p') }, /* DV PAL */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'c', ' ') }, /* DV NTSC */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'p', 'p') }, /* DVCPRO PAL produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', '5', 'p') }, /* DVCPRO50 PAL produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', '5', 'n') }, /* DVCPRO50 NTSC produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('A', 'V', 'd', 'v') }, /* AVID DV */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('A', 'V', 'd', '1') }, /* AVID DV100 */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'h', 'q') }, /* DVCPRO HD 720p50 */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'h', 'p') }, /* DVCPRO HD 720p60 */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'h', '1') },
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'h', '2') },
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'h', '4') },
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'h', '5') }, /* DVCPRO HD 50i produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'h', '6') }, /* DVCPRO HD 60i produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			  .profile_id = MAKE_ID_LE('d', 'v', 'h', '3') }, /* DVCPRO HD 30p produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_CINEPAK,              .profile_id = MAKE_ID_LE('c', 'v', 'i', 'd')},
    {.codec_id = VIDEO_CODEC_ID_MPEG2_DVR_MS,         .profile_id = MAKE_ID_LE('D', 'V', 'R', ' ')}, /*DVR */

    {.codec_id = VIDEO_CODEC_ID_MPG1,                 .profile_id = MAKE_ID_LE('M', 'P', 'G', '1')}, /*MPG1*/
    {.codec_id = VIDEO_CODEC_ID_MPG1,                 .profile_id = MAKE_ID_LE('m', 'p', 'g', '1')}, /*MPG1*/

    {.codec_id = VIDEO_CODEC_ID_MPG2,                 .profile_id = MAKE_ID_LE('M', 'P', 'G', '2')}, /*MPG2*/
    {.codec_id = VIDEO_CODEC_ID_MPG2,                 .profile_id = MAKE_ID_LE('m', 'p', 'g', '2')}, /*MPG2*/

    {.codec_id = VIDEO_CODEC_ID_AVC,                  .profile_id = MAKE_ID_LE('d', 'i', 'v', 'x')}, /*DIVX*/
    {.codec_id = VIDEO_CODEC_ID_AVC,                  .profile_id = MAKE_ID_LE('M', 'P', '4', 'V')}, /*MP4V*/

    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x61},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x62},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x63},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x64},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x65},

    {.codec_id = VIDEO_CODEC_ID_MPEG1VIDEO,           .profile_id = 0x6A},

    {.codec_id = VIDEO_CODEC_ID_MPEG1VIDEO,           .profile_id = MAKE_ID_LE('m', 'p', 'e', 'g') }, /* MPEG */
    {.codec_id = VIDEO_CODEC_ID_MPEG1VIDEO,           .profile_id = MAKE_ID_LE('m', '1', 'v', '1') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('h', 'd', 'v', '1') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('h', 'd', 'v', '2') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('h', 'd', 'v', '3') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('h', 'd', 'v', '5') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('h', 'd', 'v', '6') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('h', 'd', 'v', '7') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('h', 'd', 'v', '8') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('m', 'x', '5', 'n') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('m', 'x', '5', 'p') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('m', 'x', '4', 'n') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('m', 'x', '4', 'p') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('m', 'x', '3', 'n') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('m', 'x', '3', 'p') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', '5', '9') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', '5', 'a') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', '5', 'b') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', '5', 'c') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', '5', 'd') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', '5', 'e') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', '5', 'f') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '1') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '2') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '3') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '4') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '5') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '6') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '7') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '8') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', '9') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', 'a') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', 'b') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', 'c') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', 'd') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', 'e') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('x', 'd', 'v', 'f') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('A', 'V', 'm', 'p') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID_LE('m', '2', 'v', '1') },

};

const struct codec_profile_id_s audio_codec_profiles[] = {
    {.codec_id = AUDIO_CODEC_ID_PCM_S16BE,            .profile_id = MAKE_ID_BE('s', 'o', 'w', 't') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S16LE,            .profile_id = MAKE_ID_LE('s', 'o', 'w', 't') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S32BE,            .profile_id = MAKE_ID_BE('i', 'n', '3', '2') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S32LE,            .profile_id = MAKE_ID_LE('i', 'n', '3', '2') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S24BE,            .profile_id = MAKE_ID_BE('i', 'n', '2', '4') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S24LE,            .profile_id = MAKE_ID_LE('i', 'n', '2', '4') },

    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = MAKE_ID_LE('M', 'P', '4', 'A')},
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = MAKE_ID_LE('m', 'p', '4', 'a')},
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = 0x66}, /*AAC main profile*/
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = 0x67}, /*AAC Low profile*/
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = 0x68}, /*AAC SSR profile*/
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = 0x40},

    {.codec_id = AUDIO_CODEC_ID_AC3,                  .profile_id = MAKE_ID_LE('a', 'c', '-', '3')},
    {.codec_id = AUDIO_CODEC_ID_AC3,                  .profile_id = 0xA5},
    {.codec_id = AUDIO_CODEC_ID_AC3,                  .profile_id = 0x2000},

    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = MAKE_ID_LE('.', 'm', 'p', '3')}, 
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = MAKE_ID_LE('m', 's', '\0', 'U')}, 
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = MAKE_ID_LE('.', 'M', 'P', '3')}, /*mp3 audio*/
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = 0x6D730055 }, /* MPEG layer 3 */
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = 0x55},
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = 0x69},
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = 0x6B},

    {.codec_id = AUDIO_CODEC_ID_WMA_V1,               .profile_id = 0x0160},
    {.codec_id = AUDIO_CODEC_ID_WMA_V2,               .profile_id = 0x0161},
    {.codec_id = AUDIO_CODEC_ID_WMA_PRO,              .profile_id = 0x0162}, /*WMA professional*/
    {.codec_id = AUDIO_CODEC_ID_WMA_LOSSLESS,         .profile_id = 0x0163}, /*WMA lossless*/  

    {.codec_id = AUDIO_CODEC_ID_AMR_NB,               .profile_id = MAKE_ID_LE('s', 'a', 'm', 'r')}, /*MPG4*/
    {.codec_id = AUDIO_CODEC_ID_AMR_NB,               .profile_id = MAKE_ID_LE('S', 'A', 'M', 'R')}, /*MPG4*/
    {.codec_id = AUDIO_CODEC_ID_MP1,                  .profile_id = MAKE_ID_LE('.', 'm', 'p', '1')},
    {.codec_id = AUDIO_CODEC_ID_MP1,                  .profile_id = MAKE_ID_LE('.', 'M', 'P', '1')},
    {.codec_id = AUDIO_CODEC_ID_MP2,                  .profile_id = MAKE_ID_LE('.', 'm', 'p', '2')},
    {.codec_id = AUDIO_CODEC_ID_MP2,                  .profile_id = MAKE_ID_LE('.', 'M', 'P', '2')},

    {.codec_id = AUDIO_CODEC_ID_WMA2,                 .profile_id = MAKE_ID_LE('W', 'M', 'A', '2')}, /*WMV2*/
    {.codec_id = AUDIO_CODEC_ID_WMA2,                 .profile_id = MAKE_ID_LE('w', 'm', 'a', '2')}, /*wmv2*/ 
};

const struct codec_profile_id_s subtitle_codec_profiles[] = {
    {.codec_id = SUBTITLE_CODEC_ID_MOV_TEXT,          .profile_id = MAKE_ID_LE('t', 'x', '3', 'g') },
    {.codec_id = SUBTITLE_CODEC_ID_MOV_TEXT,          .profile_id = MAKE_ID_LE('t', 'e', 'x', 't') },
    {.codec_id = SUBTITLE_CODEC_ID_MP4S,              .profile_id = MAKE_ID_LE('m', 'p', '4', 's')},
};

static uint32_t find_codec_id(const uint32_t profile_id, const struct codec_profile_id_s *codec_list, const uint32_t list_size)
{
    uint32_t codec_id = INVALID_CODEC;
    uint32_t i = 0;
    while(i < list_size)
    {
        if(codec_list[i].profile_id == profile_id)
        {
            codec_id = codec_list[i].codec_id;
            break;
        }
        i++;
    }
    return codec_id;
}

uint32_t find_video_codec_id(const uint32_t profile_id)
{
    uint32_t codec_id;
    LOG_FN_ENTRY();
    codec_id = find_codec_id(profile_id, video_codec_profiles, sizeof(video_codec_profiles)/sizeof(struct codec_profile_id_s));
    if(INVALID_CODEC == codec_id)
    {
        LOG_ERROR("unable to map profile_id : %#x (%s)", profile_id, fourcc_to_str(profile_id));
    }
    LOG_FN_EXIT();
    return codec_id;
}

uint32_t find_audio_codec_id(const uint32_t profile_id)
{
    uint32_t codec_id;
    LOG_FN_ENTRY();
    codec_id = find_codec_id(profile_id, audio_codec_profiles, sizeof(audio_codec_profiles)/sizeof(struct codec_profile_id_s));
    if(INVALID_CODEC == codec_id)
    {
        LOG_ERROR("unable to map profile_id : %#x (%s)", profile_id, fourcc_to_str(profile_id));
    }
    LOG_FN_EXIT();
    return codec_id;
}
uint32_t find_subtitle_codec_id(const uint32_t profile_id)
{
    uint32_t codec_id;
    LOG_FN_ENTRY();
    codec_id = find_codec_id(profile_id, subtitle_codec_profiles, sizeof(subtitle_codec_profiles)/sizeof(struct codec_profile_id_s));
    if(INVALID_CODEC == codec_id)
    {
        LOG_ERROR("unable to map profile_id : %#x (%s)", profile_id, fourcc_to_str(profile_id));
    }
    LOG_FN_EXIT();   
    return codec_id;
}
