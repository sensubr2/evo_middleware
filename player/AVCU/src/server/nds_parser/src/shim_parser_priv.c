/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  parser utils
 *  File Name           :  shim_parser_priv.c
 *  Author              :  Babu Shanmugam
 *  Originated          :  28, July, 2009
 *
 *  Description         :  Codec parser program
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "shim_parser.h"
#include "shim_parser_priv.h"

/*lint -e569*/
/* lint warning on Loss of information (32 bits to 31 bits) doesn't happen here
 * because the character we use in making the ID doesnt ever lead to a number
 * with MSB bit set*/
static struct codec_profile_id_s cprofile[] = {
    {.codec_id = AUDIO_CODEC_ID_PCM_S16BE,            .profile_id = MAKE_ID('t', 'w', 'o', 's') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S16LE,            .profile_id = MAKE_ID('s', 'o', 'w', 't') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S32BE,            .profile_id = MAKE_ID('2', '3', 'n', 'i') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S32LE,            .profile_id = MAKE_ID('i', 'n', '3', '2') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S24BE,            .profile_id = MAKE_ID('4', '2', 'n', 'i') },
    {.codec_id = AUDIO_CODEC_ID_PCM_S24LE,            .profile_id = MAKE_ID('i', 'n', '2', '4') },

    {.codec_id = VIDEO_CODEC_ID_CINEPAK,              .profile_id = MAKE_ID('c', 'v', 'i', 'd')},

    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = 0x20},
    {.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = 0x21}, /*AVC*/

    {.codec_id = VIDEO_CODEC_ID_MPEG2_DVR_MS,         .profile_id = MAKE_ID('D', 'V', 'R', ' ')}, /*DVR */

    {.codec_id = VIDEO_CODEC_ID_WMV1,                 .profile_id = MAKE_ID('W', 'M', 'V', '1')}, /*WMV1*/
    {.codec_id = VIDEO_CODEC_ID_WMV1,                 .profile_id = MAKE_ID('w', 'm', 'v', '1')}, /*wmv1*/

    {.codec_id = AUDIO_CODEC_ID_WMA2,                 .profile_id = MAKE_ID('W', 'M', 'A', '2')}, /*WMV2*/
    {.codec_id = AUDIO_CODEC_ID_WMA2,                 .profile_id = MAKE_ID('w', 'm', 'a', '2')}, /*wmv2*/

    {.codec_id = VIDEO_CODEC_ID_WMV2,                 .profile_id = MAKE_ID('W', 'M', 'V', '2')}, /*WMV2*/
    {.codec_id = VIDEO_CODEC_ID_WMV2,                 .profile_id = MAKE_ID('w', 'm', 'v', '2')}, /*wmv2*/

    {.codec_id = VIDEO_CODEC_ID_WMV3,                 .profile_id = MAKE_ID('w', 'm', 'v', '3')}, /*wmv3*/
    {.codec_id = VIDEO_CODEC_ID_WMV3,                 .profile_id = MAKE_ID('W', 'M', 'V', '3')}, /*WMV3*/


    {.codec_id = VIDEO_CODEC_ID_MSMPEG4_V1,           .profile_id = MAKE_ID('M', 'P', '4', '1')}, /*MP41*/
    {.codec_id = VIDEO_CODEC_ID_MSMPEG4_V2,           .profile_id = MAKE_ID('M', 'P', '4', '2')}, /*MP42*/
    {.codec_id = VIDEO_CODEC_ID_MSMPEG4_V3,           .profile_id = MAKE_ID('M', 'P', '4', '3')}, /*MP43*/



    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = MAKE_ID('M', 'P', '4', 'A')},
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = MAKE_ID('m', 'p', '4', 'a')},
    {.codec_id = VIDEO_CODEC_ID_MP4S,                 .profile_id = MAKE_ID('M', 'P', '4', 'S')}, /*MP4S*/

    {.codec_id = VIDEO_CODEC_ID_MPG1,                 .profile_id = MAKE_ID('M', 'P', 'G', '1')}, /*MPG1*/
    {.codec_id = VIDEO_CODEC_ID_MPG1,                 .profile_id = MAKE_ID('m', 'p', 'g', '1')}, /*MPG1*/

    {.codec_id = VIDEO_CODEC_ID_MPG2,                 .profile_id = MAKE_ID('M', 'P', 'G', '2')}, /*MPG2*/
    {.codec_id = VIDEO_CODEC_ID_MPG2,                 .profile_id = MAKE_ID('m', 'p', 'g', '2')}, /*MPG2*/

    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('m', 'p', 'g', '4')}, /*MPG4*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('M', 'P', 'G', '4')}, /*MPG4*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('D', 'X', '5', '0')}, /*DX50*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('d', 'x', '5', '0')}, /*DX50*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('D', 'I', 'V', 'X')}, /*DIVX*/
    {.codec_id = VIDEO_CODEC_ID_AVC,                  .profile_id = MAKE_ID('d', 'i', 'v', 'x')}, /*DIVX*/
    {.codec_id = VIDEO_CODEC_ID_AVC,                  .profile_id = MAKE_ID('M', 'P', '4', 'V')}, /*MP4V*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('m', 'p', '4', 'v')}, /*MP4V*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('x', 'v', 'i', 'd')}, /*XVID*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('X', 'V', 'I', 'D')}, /*XVID*/
    {.codec_id = VIDEO_CODEC_ID_MPEG4,                .profile_id = MAKE_ID('F', 'M', 'P', '4')}, /*XVID*/

    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID('W', 'V', 'C', '1')}, /*WVC1*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID('w', 'v', 'c', '1')}, /*WVC1*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID('w', 'm', 'v', 'a')}, /*WMVA*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = MAKE_ID('W', 'M', 'V', 'A')}, /*WMVA*/
    {.codec_id = VIDEO_CODEC_ID_VC1,                  .profile_id = 0xA3},

    {.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = MAKE_ID('A', 'V', 'C', '1')},
    {.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = MAKE_ID('a', 'v', 'c', '1')},


    {.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = MAKE_ID('H', '2', '6', '4')},
    {.codec_id = VIDEO_CODEC_ID_H264,                 .profile_id = MAKE_ID('h', '2', '6', '4')},

    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = 0x40},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x61},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x62},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x63},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x64},
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = 0x65},
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = 0x66}, /*AAC main profile*/
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = 0x67}, /*AAC Low profile*/
    {.codec_id = AUDIO_CODEC_ID_AAC,                  .profile_id = 0x68}, /*AAC SSR profile*/
    {.codec_id = VIDEO_CODEC_ID_MPEG1VIDEO,           .profile_id = 0x6A},
    {.codec_id = AUDIO_CODEC_ID_AC3,                  .profile_id = 0xA5},
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = 0x55},
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = 0x69},
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = 0x6B},
    {.codec_id = AUDIO_CODEC_ID_WMA_V1,               .profile_id = 0x0160},
    {.codec_id = AUDIO_CODEC_ID_WMA_V2,               .profile_id = 0x0161},
    {.codec_id = AUDIO_CODEC_ID_WMA_PRO,              .profile_id = 0x0162}, /*WMA professional*/
    {.codec_id = AUDIO_CODEC_ID_WMA_LOSSLESS,         .profile_id = 0x0163}, /*WMA lossless*/
    {.codec_id = AUDIO_CODEC_ID_AC3,                  .profile_id = 0x2000},

    {.codec_id = AUDIO_CODEC_ID_AMR_NB,               .profile_id = MAKE_ID('s', 'a', 'm', 'r')}, /*MPG4*/
    {.codec_id = AUDIO_CODEC_ID_AMR_NB,               .profile_id = MAKE_ID('S', 'A', 'M', 'R')}, /*MPG4*/
    {.codec_id = AUDIO_CODEC_ID_MP1,                  .profile_id = MAKE_ID('.', 'm', 'p', '1')},
    {.codec_id = AUDIO_CODEC_ID_MP1,                  .profile_id = MAKE_ID('.', 'M', 'P', '1')},
    {.codec_id = AUDIO_CODEC_ID_MP2,                  .profile_id = MAKE_ID('.', 'm', 'p', '2')},
    {.codec_id = AUDIO_CODEC_ID_MP2,                  .profile_id = MAKE_ID('.', 'M', 'P', '2')},
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = MAKE_ID('.', 'm', 'p', '3')}, /*mp3 audio*/
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = MAKE_ID('.', 'M', 'P', '3')}, /*mp3 audio*/
    {.codec_id = AUDIO_CODEC_ID_MP3,                  .profile_id = 0x6D730055 }, /* MPEG layer 3 */
    {.codec_id = VIDEO_CODEC_ID_MPEG1VIDEO,           .profile_id = MAKE_ID('m', 'p', 'e', 'g') }, /* MPEG */
    {.codec_id = VIDEO_CODEC_ID_MPEG1VIDEO,           .profile_id = MAKE_ID('m', '1', 'v', '1') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('h', 'd', 'v', '1') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('h', 'd', 'v', '2') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('h', 'd', 'v', '3') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('h', 'd', 'v', '5') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('h', 'd', 'v', '6') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('h', 'd', 'v', '7') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('h', 'd', 'v', '8') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('m', 'x', '5', 'n') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('m', 'x', '5', 'p') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('m', 'x', '4', 'n') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('m', 'x', '4', 'p') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('m', 'x', '3', 'n') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('m', 'x', '3', 'p') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', '5', '9') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', '5', 'a') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', '5', 'b') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', '5', 'c') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', '5', 'd') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', '5', 'e') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', '5', 'f') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '1') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '2') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '3') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '4') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '5') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '6') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '7') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '8') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', '9') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', 'a') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', 'b') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', 'c') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', 'd') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', 'e') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('x', 'd', 'v', 'f') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('A', 'V', 'm', 'p') },
    {.codec_id = VIDEO_CODEC_ID_MPEG2VIDEO,           .profile_id = MAKE_ID('m', '2', 'v', '1') },


    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'c', 'p') }, /* DV PAL */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'c', ' ') }, /* DV NTSC */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'p', 'p') }, /* DVCPRO PAL produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', '5', 'p') }, /* DVCPRO50 PAL produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', '5', 'n') }, /* DVCPRO50 NTSC produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('A', 'V', 'd', 'v') }, /* AVID DV */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('A', 'V', 'd', '1') }, /* AVID DV100 */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'h', 'q') }, /* DVCPRO HD 720p50 */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'h', 'p') }, /* DVCPRO HD 720p60 */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'h', '1') },
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'h', '2') },
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'h', '4') },
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'h', '5') }, /* DVCPRO HD 50i produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'h', '6') }, /* DVCPRO HD 60i produced by FCP */
    {.codec_id = VIDEO_CODEC_ID_DVVIDEO,			 .profile_id = MAKE_ID('d', 'v', 'h', '3') }, /* DVCPRO HD 30p produced by FCP */


    {.codec_id = SUBTITLE_CODEC_ID_MOV_TEXT,          .profile_id = MAKE_ID('t', 'x', '3', 'g') },
    {.codec_id = SUBTITLE_CODEC_ID_MOV_TEXT,          .profile_id = MAKE_ID('t', 'e', 'x', 't') },

     /*Commented out because only in mp4 'mp4s' is considered as subtitle, Please see src/shim_mp4_demux.c file*/
 /*   {.codec_id = SUBTITLE_CODEC_ID_MP4S,              .profile_id = MAKE_ID('m', 'p', '4', 's') },*/
};
/*lint +e569*/

int decoder_find_codec(int profile_id){
    int n = sizeof(cprofile)/sizeof(struct codec_profile_id_s);
    int i = 0;

    LOG_FN_ENTRY();
    while( i < n ){
        if(cprofile[i].profile_id == profile_id)
        {
            LOG_INFO( "\n decoder_find_codec(profile_id : %#x) returned : %#x \n", profile_id, cprofile[i].codec_id);
            LOG_FN_EXIT();
            return cprofile[i].codec_id;
        }
        i++;
    }

    LOG_ERROR( "\n decoder_find_codec(profile_id : %#x) failed \n", profile_id);
    LOG_FN_EXIT();
    return 0;
}


unsigned int shim_get_byte(const unsigned char *s)
{
    return (unsigned int)s[0];
}
unsigned int shim_get_le16(const unsigned char *s)
{
    unsigned int val;
    val = shim_get_byte(s) | shim_get_byte(s+1) << 8;
    return val;
}

unsigned int shim_get_le24(const unsigned char *s)
{
    unsigned int val;
    val = shim_get_le16(s) | shim_get_byte(s+2) << 16;;
    return val;
}

unsigned int shim_get_le32(const unsigned char *s)
{
    unsigned int val;
    val = shim_get_le16(s) | shim_get_le16(s+2) << 16;;
    return val;
}

unsigned long long shim_get_le64(const unsigned char *s)
{
    unsigned long long val;
    val = (unsigned long long)shim_get_le32(s) | (unsigned long long)shim_get_le32(s+4) << 32;;
    return val;
}

uint32_t shim_get_be16(const unsigned char *s)
{
    unsigned int val;
    val = shim_get_byte(s) << 8 | shim_get_byte(s+1);
    return val;
}

uint32_t shim_get_be24(const unsigned char *s)
{
    unsigned int val;
    val = shim_get_be16(s) << 8 | shim_get_byte(s+2);
    return val;
}
uint32_t shim_get_be32(const unsigned char *s)
{
    unsigned int val;
    val = shim_get_be16(s) << 16 | shim_get_be16(s+2);
    return val;
}

unsigned long long shim_get_be64(const unsigned char *s)
{
    unsigned long long val;
    val = (unsigned long long)shim_get_be32(s) << 32 | (unsigned long long)shim_get_be32(s+4);
    return val;
}

