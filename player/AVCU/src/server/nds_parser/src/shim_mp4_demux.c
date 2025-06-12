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
 *  Task/Module Name    :  MP4 utils
 *  File Name           :  mp4_demux.c
 *  Author              :  Babu Shanmugam
 *  Originated          :  28, July, 2009
 *
 *  Description         :  MP4 demux program
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <sys/time.h>
#include <time.h>
#include <math.h>
#include "libavutil/common.h"
#include "libavutil/error.h"
#include "shim_mp4_demux.h"

#define PARSER_IP_IS            ((parser->is))

#define PARSER_IP_FILE_HNDL     ((parser->is.user_data))

#define TRACK_IP_FILE_HNDL_MOOV     ((tr->ctxt_handle_moov))
#define TRACK_IP_FILE_HNDL_MDAT      ((tr->ctxt_handle_mdat))

/* This Macro defines the window size for CTTS box. 
 * The current value is to load 32k byte into mem 
 * at any given point of time. 32K can hold 8000
 * CTTS entries. Reducing This values may lead to more
 * number of seeks. The secondary byte IO which is used for
 * audio and data is used to read the data*/
static unsigned int SHIM_MP4_WINDOW_SIZE   = (0x8000);

/* Read 8192 entries of stsz and stco respectively. 
 * For STSZ and STCO it will take up 0x4000*4 = 0x16000 = 90K of buffer 
 * For STSZ and CO64 it will take up 0x2000*4 + 0x2000*8 = 0x24000 = 147K*/
static unsigned int NUM_CHUNKS_TO_LOAD = 0x4000;
/* Macro to enable Multiple Byte IO context to  have windowing 
 * and reduce seeks. If this macro is enabled but the http client
 * server doesn't support multiply ByteIO context then we use
 * the main handle for seek's */
static unsigned int SHIM_MP4_TRACK_BYTE_IO_CONTEXT = 1;
static unsigned int MP4_PARSER_MIN_LEN_FOR_WINDOWING = (256*1024); /*< 256K */
static unsigned int SHIM_PARSER_MP4_TRACKS_PTS_DIFFERENCE_THRESHOLD = 3000; /*1000 = 1 second*/
static unsigned int  MAX_CHUNK_DURATION = (1100); /*MAX chunk duration is allow is 1.1 sec. after than ByteIO will be enabled*/

long long get_chunk_offset(struct mp4_track_t *track, uint32_t index);
int num_samples_in_chunk(const struct mp4_track_t *tr, int chunk_index);
int which_chunk_f(const struct mp4_track_t *tr,unsigned long current_si);
unsigned long MP4_SAMPLE_INDEX(const struct mp4_track_t *tr, unsigned long current_si);
unsigned long  MP4_GET_SAMPLE_SIZE(const struct mp4_track_t *tr, unsigned long idx);
bool is_rap(const struct mp4_track_t *tr, unsigned long current_si);
int64_t sample_dts(const struct mp4_track_t *tr,  unsigned long current_si);
int sample_offset_within_chunk(const struct mp4_track_t *tr, unsigned long si);
int calc_num_samples_pending(struct mp4_track_t * const tr,unsigned long si);
unsigned int get_ctts_duration(const struct mp4_track_t *tr);
int64_t sample_pts(const struct mp4_track_t *tr, int64_t dts);
unsigned int estimate_chunk_duration(const struct mp4_track_t *tr);
double get_sample_duration(const struct mp4_track_t *tr,  unsigned long current_si);
static void fourcc_to_str(uint32_t tag, char* str_fourcc);

/*Below functions are used in inserting timing info into vui*/
typedef struct bitReader
{
    uint8_t *data;
    uint32_t offset;
    uint8_t bit_number;
    int total_length;

    uint8_t copied_data[256];
    int copied_length;
}BitReader;

static void bitReader_initialize(BitReader *b, uint8_t *data, int offset, int total_length);
static void bitReader_copy_pps(BitReader *b, int sps_length, int sps_start_offset);
static uint32_t bitReader_ReadBits(BitReader *b, int num_bits);
static uint32_t bitReader_Peek(const BitReader *b);
static void bitReader_SetBit(BitReader *b, int value);
static int get_golomb_value(BitReader *b);
void parse_scaling_list(BitReader *b, int sizeOfScalingList);
void parse_av_config(struct mp4_video_track_s  *vide, void *codec_data, int data_length, uint32_t units_per_tick, uint32_t time_scale);



#define PARSER_DEALLOCATE(mem_el)                 \
                do \
                {\
                    if (mem_el != NULL) \
                    {\
                        PARSER_FREE (mem_el); \
                        mem_el = NULL;\
                    } \
                }while(0);

double get_sample_duration(const struct mp4_track_t *tr,  unsigned long current_si)
{
    int sample_index = (MP4_SAMPLE_INDEX(tr, current_si));
    int start = 0, end = tr->num_stts_entries, half;
    unsigned int dts = 0;
    int flag = 0;
    do
    {
        half = start + ((end - start)/2);
        if((tr->stts[half].samples_so_far <= sample_index) &&
                (((half + 1 == end) || tr->stts[half + 1].samples_so_far > sample_index)))
        {
            flag = 1;
            break;
        }
        else if(tr->stts[half].samples_so_far > sample_index)
        {
            end = half;
        }
        else
        {
            start = half;
        }
    }
    while(0 == flag);

    dts = (tr->stts[half].sample_dur);
    /*Convert the scale to milli seconds*/
    dts = (unsigned int)((1000.0 * dts)/tr->tr_timescale);
    return dts;
}
unsigned int estimate_chunk_duration(const struct mp4_track_t *tr)
{
    unsigned int chunk_duration; 
    LOG_FN_ENTRY();
    chunk_duration = tr->num_samples_pending * (unsigned int)get_sample_duration(tr, tr->current_si + tr->num_samples_pending);
    LOG_INFO("chunk_duration : %d, trak_id : %d, sample_number : %lu", chunk_duration, tr->track_id, MP4_SAMPLE_INDEX(tr, tr->current_si)); 
    LOG_FN_EXIT();
    return chunk_duration;
}

unsigned long MP4_SAMPLE_INDEX(const struct mp4_track_t *tr, unsigned long current_si)
{
    int __index = 0;

    {

        __index = ((current_si) - tr->sample_info)/4;

    }

    return __index;
}

long long get_chunk_offset(struct mp4_track_t *tr, uint32_t idx)
{
    int tmp;
    long long offset = -1;
    struct mp4_parser_t *parser = tr->parser;

    LOG_FN_ENTRY();

    if(tr == NULL)
    {
        LOG_FN_EXIT();
        return offset;
    }

    tmp = idx - tr->first_chunk_loaded;

    if((tmp < 0) || (tmp >= tr->total_chunks_loaded))        
    {
        /* The index is out of the windowed entries. we need to read
         * the entries from the file again.*/
        int i;
        tr->first_chunk_loaded = idx;
        tr->total_chunks_loaded= NUM_CHUNKS_TO_LOAD;
        if((tr->total_chunks_loaded+idx) > tr->num_chunk_info)
    {
            tr->total_chunks_loaded= tr->num_chunk_info - idx;
    }

        if(tr->ci != NULL)
            ip_seek(PARSER_IP_IS, TRACK_IP_FILE_HNDL_MOOV, tr->co_offset + idx * 4, SEEK_SET);
        else if(tr->ci_64 != NULL)
            ip_seek(PARSER_IP_IS, TRACK_IP_FILE_HNDL_MOOV, tr->co_offset + idx * 8, SEEK_SET);

        LOG_INFO("loading stco again starting from idx %d to %d (track_id : %d)", idx, idx+tr->total_chunks_loaded, tr->track_id);
        for(i = 0; i < tr->total_chunks_loaded; i++)
{
            if(tr->ci != NULL)
    {
                unsigned int chunk_off_lo = (PARSER_GET_BE32(PARSER_IP_IS,TRACK_IP_FILE_HNDL_MOOV));
                tr->ci[i].offset = chunk_off_lo;
            }
            else if(tr->ci_64 != NULL)
        {
                long long chunk_off_lo = (PARSER_GET_BE64(PARSER_IP_IS,TRACK_IP_FILE_HNDL_MOOV));
                tr->ci_64[i].offset = chunk_off_lo;
    }
    else
    {
                /*TODO: We should never come here. If in case we are here 
                 * what should we do?. For now lets print an error and do
                 * nothing about the error*/
                LOG_ERROR("This should not happen. Please report back with sample used for testing");
            }
        }

      

    }

    if(tr->ci != NULL)
        {
        offset = (long long)tr->ci[idx - tr->first_chunk_loaded].offset;
        }
    else if(tr->ci_64 != NULL)
    {
        offset = tr->ci_64[idx - tr->first_chunk_loaded].offset;
    }

    LOG_FN_EXIT();
    return offset;
}

unsigned long  MP4_GET_SAMPLE_SIZE(const struct mp4_track_t *tr, unsigned long idx)
{
    int    __offset = tr->sample_info + (idx)*4;
    int    __sample_size = 0;
    int64_t    __file_offset = 0;

    struct mp4_parser_t *parser = tr->parser;    

    LOG_FN_ENTRY();
    if (parser->windowing_disabled == true)
    {
        if(tr->sample_info == 0)
        {
            LOG_ERROR( "sample info is NULL\n");
                LOG_FN_EXIT();
                return -EIO;
            }
        __sample_size = ((struct mp4_sample_info_s *)__offset)->sample_size;
        }
    else
        {
        /*read from the offset in the file*/
        
            __file_offset = (tr->stsz_offset + (__offset ));
            if ((ip_seek(PARSER_IP_IS, TRACK_IP_FILE_HNDL_MOOV, __file_offset, SEEK_SET)) != __file_offset)
            {
                LOG_ERROR( "Error seeking to Tracks context offset in stsz\n");
                LOG_FN_EXIT();
                return -EIO;
            }
        __sample_size = (TPARSER_GET_BE32(PARSER_IP_IS, TRACK_IP_FILE_HNDL_MOOV));
    }

    LOG_FN_EXIT();
    return __sample_size;
}
static int mp4_get_box_header(struct mp4_parser_t *parser,  uint64_t *box_len_ptr, int *box_type_ptr)
{
    unsigned char       box_hdr[8];
    unsigned char       large_box_hdr[8];
    int                 box_type = 0;
    uint64_t            len_box  = 0;

    LOG_FN_ENTRY();

    if ((IP_GET_64(PARSER_IP_IS, PARSER_IP_FILE_HNDL,box_hdr)))
    {
        /*Error*/
        LOG_ERROR("Error reading a box header\n");
        LOG_FN_EXIT();
        return -EIO;
    }
    len_box        = GET_BE32(box_hdr); /*it is important to initailize len box to 0. the macro sets only lower32*/
    if (!len_box)
    {
        int64_t curr_offset = ip_ftell(PARSER_IP_IS, PARSER_IP_FILE_HNDL);
        int64_t end_offset  = ip_seek(PARSER_IP_IS, PARSER_IP_FILE_HNDL, (int64_t)0, SEEK_END);
        /**/
        if (end_offset < 0)
        {
            LOG_ERROR("Unable to seeek to the end of file\n");
            LOG_FN_EXIT();
            return end_offset;
        }
        len_box = end_offset - curr_offset ;
    }
    else if (len_box == 1)
    {
        /*large box*/
        if ((IP_GET_64(PARSER_IP_IS, PARSER_IP_FILE_HNDL,large_box_hdr)))
        {
            /*Error*/
            LOG_ERROR("Error reading a box header\n");
            LOG_FN_EXIT();
            return -EIO;
        }

		len_box = (uint64_t)(((uint64_t)GET_BE32(large_box_hdr)) << 32) + (uint32_t)GET_BE32((large_box_hdr + 4))- (2*MP4_BOX_HDR_SIZE);       		
    }
    else
    {
        len_box  -= MP4_BOX_HDR_SIZE;
    }
    box_type  = GET_BE32((box_hdr + 4));

    *box_type_ptr  = box_type;
    *box_len_ptr   = len_box;
    parser->chunk_offset += MP4_BOX_HDR_SIZE;

    LOG_FN_EXIT();

    return 0;
}

static int parse_hdlr(struct mp4_parser_t *parser,  int len)
{
    unsigned char  *hdlr     = NULL;
    unsigned char  *hdlr_beg = NULL;
    int             hndlr_type = 0;
    char           *name     = NULL;
    char           *hdlr_type_c;
    struct          mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];
    int             str_len = 0;

    LOG_FN_ENTRY();

    hdlr_beg  = PARSER_MALLOC(len);
    if(!hdlr_beg)
    {
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    hdlr =hdlr_beg;

    if ((IP_GET_BUFFER(PARSER_IP_IS, PARSER_IP_FILE_HNDL, hdlr, len)))
    {
        PARSER_FREE(hdlr_beg);
        LOG_FN_EXIT();
        return -ENOMEM;
    }

    /*We are not bothered about the version and the flags*/
    hdlr += 8; /*version + flags, predefined*/
    hndlr_type = GET_BE32(hdlr);
    hdlr_type_c = (char *)hdlr;
    hdlr += 16; /*hdlr_type, reserved[3]*/
    name = (char *)hdlr;

    /*The specification clearly states that the string name field should be null
     * terminated. However, there are encodings which is not the case.
     * caterting for these */
    /*lint -e946*/
    /*subtracting pointer is here is not wrong as both the pointers
     * started off with the same location*/
    str_len = (len - (hdlr - hdlr_beg));
    /*line +e946*/
    tr->track_name = PARSER_MALLOC(str_len + 1);
    if(!tr->track_name)
    {
        PARSER_FREE(hdlr_beg);
        LOG_ERROR( "Error allocating memory to track_name\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    memset(tr->track_name, 0, str_len + 1);
    strncpy(tr->track_name,  name, str_len);
    tr->track_type = hndlr_type;

    if(tr->track_type == TRAK_TYP_SOUN)
    {
        LOG_INFO( "Num audio tracks so far = %d\n", parser->hdr_info->num_audio_tracks);
        parser->hdr_info->num_audio_tracks++;
    }
    else if(tr->track_type == TRAK_TYP_VIDE)
    {
        parser->hdr_info->num_video_tracks++;
    }
    else if(tr->track_type == TRAK_TYP_TEXT)
    {
        parser->hdr_info->num_subtitle_tracks++;
    }
    else if(tr->track_type == TRAK_TYP_SUBP)
    {
        tr->track_type = TRAK_TYP_TEXT;
        parser->hdr_info->num_subtitle_tracks++;
    }
    else
    {
        tr->track_type = TRAK_TYP_UNKNOWN; 
    }

    /*FIXME: add ALL the track types that can be selectable*/
    tr->enabled = ((tr->track_type == TRAK_TYP_VIDE) || (tr->track_type == TRAK_TYP_SOUN) || (tr->track_type == TRAK_TYP_TEXT) ) ? true :false;

    if(tr->track_type == TRAK_TYP_VIDE)
    {
        LOG_INFO(
                " HDLR: trak_id = %d, width = %d.0, height = %d.0,",
                tr->track_id,
                tr->u.vide.width, tr->u.vide.height);
    }
    else if(tr->track_type == TRAK_TYP_SOUN)
    {
        LOG_INFO( " HDLR: trak_id = %d, volume = %d, channel_count = %d, ",
                tr->track_id, tr->u.soun.volume, tr->u.soun.channel_count);
    }
    parser->chunk_offset += len;

    LOG_INFO( " HDLR: trak_type = %c%c%c%c, trak_name = %s\n",
            hdlr_type_c[0], hdlr_type_c[1], hdlr_type_c[2], hdlr_type_c[3],
            name);

    PARSER_FREE(hdlr_beg);
    LOG_FN_EXIT();
    return 0;
}

static void bitReader_initialize(BitReader *b, uint8_t *data, int offset, int total_length)
{
    memset(b, 0, sizeof(BitReader));
    b->data = data;
    b->bit_number = 0x80;
    b->offset = offset;
    b->total_length = total_length;
}

static void bitReader_copy_pps(BitReader *b, int sps_length, int sps_start_offset)
{
    b->copied_length = b->total_length - (sps_start_offset + sps_length);
    memcpy(b->copied_data, &b->data[sps_start_offset+sps_length], b->copied_length); 
}

static uint32_t bitReader_ReadBits(BitReader *b, int num_bits)
{
    uint32_t tmp = 0, i = 0;

    for(i = 0; i < num_bits; i++)
    {
        if(b->bit_number == 0x0)
        {
            b->bit_number = 0x80;
            b->offset++;
        }

        tmp <<= 1;
        tmp |= (b->data[b->offset] & b->bit_number) ? 1 : 0;
        b->bit_number >>= 1;
    }
    if(b->bit_number == 0x0)
    {
        b->bit_number = 0x80;
        b->offset++;
    }
    return tmp;
}
static uint32_t bitReader_Peek(const BitReader *b)
{
    uint32_t tmp = 0;
    
    tmp |= (b->data[b->offset] & b->bit_number) ? 1 : 0;

    return tmp;
}
static void bitReader_SetBit(BitReader *b, int value)
{
    if(value)
    {
        b->data[b->offset] |= b->bit_number;
    }
    else
    {
        b->data[b->offset] &= (uint8_t)~(b->bit_number);
    }
    b->bit_number >>= 1;
    if(b->bit_number == 0)
    {
        b->bit_number = 0x80;
        b->offset++;
    }
}


static int get_golomb_value(BitReader *b)
{
    int count = 0, tmp;
    uint32_t returnValue = 0;

    while((tmp = bitReader_ReadBits(b, 1)) == 0)
        count++;

    returnValue = 1;
    while(count > 0)
    {
        tmp = bitReader_ReadBits(b, 1);
        returnValue <<= 1;
        returnValue |= tmp;
        count--;
    }
    return returnValue-1;
}

void parse_scaling_list(BitReader *b, int sizeOfScalingList)
{
    int lastScale = 8, nextScale = 8;
    int j;
    for(j = 0; j < sizeOfScalingList; j++)
    {
        if(nextScale != 0)
        {
            int delta_scale = get_golomb_value(b);
            nextScale = (lastScale + delta_scale + 256)%256;
        }
        lastScale = (nextScale == 0) ? lastScale : nextScale;
    }
}

void parse_av_config(struct mp4_video_track_s  *vide, void *codec_data, int data_length, uint32_t units_per_tick, uint32_t time_scale)
{
    BitReader b, b1;
    uint8_t *data = (uint8_t*)codec_data;
    int offset = 0, tmp, num_sequence_param;
    int direct_8, frame_croping_flag, vui;
    uint8_t *set_size_location;
    int num_sequence_param_len, re_building_vui = 0;

    LOG_FN_ENTRY();

    /*This is purposely added so we get all the traces here as of now
     * */
    offset = 5; /*Ignore first 5 bytes*/
    num_sequence_param = data[offset] & 0x1F; /*Ignore 3 bits from MSB as it should be set  to 1*/
    offset += 1;

    LOG_INFO("num_sequence_param : %d", num_sequence_param);

    if(num_sequence_param == 1)
    {
        int gaps_in_frame, pic_width_mbs_minus1, pic_height_maps_minus1, frame_mbs_only_flag;
        int level_idc, seq_param_set_id,log2maxNumMinus4, pic_order_cnt_type;
        int num_of_ref_frames, profile_idc, sps_start_offset = 0;

        set_size_location = (uint8_t*)&data[offset];
        num_sequence_param_len = GET_BE16((&data[offset]));

        LOG_INFO("num_sequence_param_len  :%d", num_sequence_param_len);
        offset += 2;

        sps_start_offset = offset;
        LOG_INFO("ignoring first byte : %x", data[offset]);
        offset += 1;

        bitReader_initialize(&b, data,offset, data_length);

        profile_idc = bitReader_ReadBits(&b, 8);
        LOG_INFO("profile_idx : %#x, %d", profile_idc, profile_idc);

        /*lint -e534*/
        /* The return value is not captured as this 
         * funtion is called only to move the bit pointer ahead or 
         * for just for debugging purpose*/

        bitReader_ReadBits(&b, 1);/*Set 0 flag*/
        bitReader_ReadBits(&b, 1);/*Set 0 flag*/
        bitReader_ReadBits(&b, 1);/*Set 0 flag*/
        bitReader_ReadBits(&b, 1);/*Set 0 flag*/


        tmp = bitReader_ReadBits(&b, 4); /*Reserved all  should be 0*/

        if(tmp != 0)
        {
            LOG_INFO("Reserved All should be zero : %d", tmp);
        }
        level_idc = bitReader_ReadBits(&b, 8);
        LOG_INFO("level_idc : %#x", level_idc);

        seq_param_set_id = get_golomb_value(&b);
        LOG_INFO("seq_param_set_id : %#x", seq_param_set_id);

        /*Add the if loop here don't forget*/
        if(profile_idc == 100 || (profile_idc ==  110) || (profile_idc == 122) || (profile_idc == 144))
        {            
            int chroma_format_idc = 0, seq_scaling_matrix_present_flag = 0;
            chroma_format_idc = get_golomb_value(&b); /*chroma format idc*/
            if(3 == chroma_format_idc)
            {
                 bitReader_ReadBits(&b, 1); /*residual_colour_transform_flag*/
            }
            get_golomb_value(&b); /*bit_depth_luma_minus8*/
            get_golomb_value(&b); /*bit depth chroma minus8*/
            bitReader_ReadBits(&b, 1); /* qpprime y zero transform bypass flag*/
            seq_scaling_matrix_present_flag = bitReader_ReadBits(&b, 1);
            if(seq_scaling_matrix_present_flag)
            {
                int i;
                for(i = 0; i < 8; i++)
                {
                    int flag;
                    flag = bitReader_ReadBits(&b, 1);
                    if(flag)
                    {
                       if(i < 6)
                       {
                           parse_scaling_list(&b, 16);
                       }
                       else
                       {
                           parse_scaling_list(&b, 64);
                       }
                    }
                }

                LOG_ERROR("This part of the code is not tested. Please report back with the sample");
                LOG_ERROR("This part of the code is not tested. Please report back with the sample");
            }
        }
        log2maxNumMinus4 = get_golomb_value(&b);
        LOG_INFO("log2maxNumMinus4 : %x", log2maxNumMinus4);

        pic_order_cnt_type = get_golomb_value(&b);
        LOG_INFO("pic_order_cnt_type : %#x", pic_order_cnt_type);

        if(0 == pic_order_cnt_type)
        {
            int log2_max_pic_order_minus4;
            log2_max_pic_order_minus4 = get_golomb_value(&b);
            __UNUSED_VARIABLE(log2_max_pic_order_minus4);
            LOG_INFO("log2_max_pic_order_minus4 : %#x", log2_max_pic_order_minus4);
        }
        else if(1 == pic_order_cnt_type)
        {
            int num_ref_frame, i, non_ref_pic, top_to_bottom;
            bitReader_ReadBits(&b, 1); /**delta pic*/
            non_ref_pic = get_golomb_value(&b);/*non ref pic*/
            top_to_bottom = get_golomb_value(&b);/**top to bottom*/
            num_ref_frame = get_golomb_value(&b);

            LOG_INFO("top_to_bottom: %d", top_to_bottom);
            LOG_INFO("non_ref_pic : %d", non_ref_pic);
            LOG_INFO("num_of_ref_frames: %d", num_ref_frame);

            for(i = 0; i < num_ref_frame; i++)
            {
                int temp;
                temp = get_golomb_value(&b); /*offset for ref frame*/
                LOG_INFO("offset_for_ref[%d] = %d", i, temp);
            }
            LOG_ERROR("This part of the code is not tested. Please report back with the sample");
        }

        num_of_ref_frames = get_golomb_value(&b);
        LOG_INFO("num_of_ref_frames :%d", num_of_ref_frames);


        gaps_in_frame = bitReader_ReadBits(&b, 1);
        LOG_INFO("gaps_in_frame : %d", gaps_in_frame);

        pic_width_mbs_minus1 = get_golomb_value(&b);
        LOG_INFO("pic_width_mbs_minus1 : %d", pic_width_mbs_minus1);


        pic_height_maps_minus1 = get_golomb_value(&b);
        LOG_INFO("pic_height_mbs_minus1 : %d", pic_height_maps_minus1);

        frame_mbs_only_flag = bitReader_ReadBits(&b, 1);
        LOG_INFO("frame_mbs_only_flag : %d", frame_mbs_only_flag);

        if(!frame_mbs_only_flag)
        {
            /*MB adaptive frame stream flag*/
            bitReader_ReadBits(&b, 1);
        }
        

        direct_8 = bitReader_ReadBits(&b, 1);
        LOG_INFO("direct_8 : %d", direct_8);


        frame_croping_flag= bitReader_ReadBits(&b, 1);
        LOG_INFO("frame_croping_flag: %d", frame_croping_flag);

        if(frame_croping_flag)
        {
            get_golomb_value(&b);/*crop left*/
            get_golomb_value(&b);/*crop right*/
            get_golomb_value(&b);/*crop top*/
            get_golomb_value(&b);/*crop bottom*/
        }

        LOG_ERROR("%d, %d", b.offset, b.bit_number);

        vui = bitReader_Peek(&b);
        LOG_ERROR("vui : %#x", vui);

        b1 = b;
        if(!vui)
        {            
            /*VUI box not present, hence add one*/
            int saved_offset = b.offset;
            int added_size   = 0;
            uint32_t i, t;
            
Try_Again:

            LOG_ERROR("######building vui information#########");
            
            /*copy the pps block to another memory so it can resued later*/
            bitReader_copy_pps(&b, num_sequence_param_len, sps_start_offset);


            LOG_ERROR("%d, %d", b.offset, b.bit_number);
            bitReader_SetBit(&b, 1); /*set the vui bit*/

            if(re_building_vui)
            {
                /*Since we are rebuilding vui, I delete the
                 * existing one and then create a  new one*/
                num_sequence_param_len = (b.offset - sps_start_offset) + 1;
            }

            saved_offset = b.offset;
            added_size = 0;
            i = 0;

            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 1);

            t = 0x80000000;
            /* Frame Rate is computed as time_scale/units_per_tick */
            for(i =0; i < 32; i++)
            {
                if(units_per_tick & t)
                    bitReader_SetBit(&b, 1);
                else
                    bitReader_SetBit(&b, 0);
                t >>= 1;
            }
           
            t = 0x80000000;

            time_scale *= 2; /*added it so that video doesn't play at half the speed*/
            for(i =0; i < 32; i++)
            {
                if(time_scale & t)
                    bitReader_SetBit(&b, 1);
                else
                    bitReader_SetBit(&b, 0);
                t >>= 1;
            }

            /*Fixed Time Rate */
            bitReader_SetBit(&b, 1);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            LOG_ERROR("b4     %d, %#d", b.offset, b.bit_number);
            while(b.bit_number != 0x80)
            {
                bitReader_SetBit(&b, 1); /*Set the padding to make it byte aligned*/
            }

            LOG_ERROR("after %d, %#d", b.offset, b.bit_number);
            added_size = b.offset - saved_offset;
            
            LOG_ERROR("added_size : %d", added_size);
            num_sequence_param_len += (added_size-1);
            LOG_ERROR("added_size : %d", added_size);
            memcpy(&b.data[b.offset],&b.copied_data,  b.copied_length);
            b.offset +=  b.copied_length;
        }
        else        
        {
            int aspect_ratio_flag;
            LOG_INFO("vui is present, lets search for timing_info_now");

            /*Read the vui bit, previously its only peeked*/
            bitReader_ReadBits(&b, 1);

            aspect_ratio_flag = bitReader_ReadBits(&b, 1);
            LOG_INFO("aspect_ratio_flag : %d", aspect_ratio_flag);
            if(aspect_ratio_flag)
            {
                int aspect_ratio_idc = bitReader_ReadBits(&b, 8);
                LOG_INFO("aspect_ratio_idc : %d", aspect_ratio_idc);
                if(aspect_ratio_idc == 255 /*Extended_SAR*/ )
                {
                    int sar_width = bitReader_ReadBits(&b, 16);
                    int sar_height = bitReader_ReadBits(&b, 16);

                    __UNUSED_VARIABLE(sar_width);
                    __UNUSED_VARIABLE(sar_height);

                    LOG_INFO("sar_width : %d\nsar_height : %d", sar_width, sar_height);
                }
            }
            int overscan_info_present_flag = bitReader_ReadBits(&b, 1);
            LOG_INFO("overscan_info_present_flag : %d", overscan_info_present_flag);
            if(overscan_info_present_flag)
            {
                int overscan_appropriate_flag = bitReader_ReadBits(&b, 1);
                __UNUSED_VARIABLE(overscan_appropriate_flag);
                LOG_INFO("overscan_appropriate_flag : %d", overscan_appropriate_flag);
            }

            int video_signal_type_present_flag = bitReader_ReadBits(&b, 1);
            if(video_signal_type_present_flag)
            {
                int video_format = bitReader_ReadBits(&b, 3);
                int video_full_range_flag = bitReader_ReadBits(&b, 1);
                int colour_description_flag = bitReader_ReadBits(&b, 1);
                LOG_INFO("video_format : %d\n video_full_range_flag : %d\n colour_description_flag : %d",
                         video_format,
                         video_full_range_flag,
                         colour_description_flag);
                __UNUSED_VARIABLE(video_format);
                __UNUSED_VARIABLE(video_full_range_flag);
                if(colour_description_flag)
                {
                    int colour_primaries = bitReader_ReadBits(&b, 8);
                    int transfer_characteristics = bitReader_ReadBits(&b, 8);
                    int matrix_coefficients = bitReader_ReadBits(&b, 8);

                    __UNUSED_VARIABLE(colour_primaries);
                    __UNUSED_VARIABLE(transfer_characteristics);
                    __UNUSED_VARIABLE(matrix_coefficients);
                    LOG_INFO("colour_primaries : %d\n transfer_characteristics : %d\n matrix_coefficients : %d",
                               colour_primaries,
                               transfer_characteristics,
                               matrix_coefficients);
                }
            }
            int chroma_loc_info_flag = bitReader_ReadBits(&b, 1);
            if(chroma_loc_info_flag)
            {
                int chroma_sample_loc_type_top_field = get_golomb_value(&b);
                int chroma_sample_loc_type_bottom_field = get_golomb_value(&b);

                __UNUSED_VARIABLE(chroma_sample_loc_type_bottom_field);
                __UNUSED_VARIABLE(chroma_sample_loc_type_top_field);
                LOG_INFO("chroma_sample_loc_type_top_field : %d\n chroma_sample_loc_type_bottom_field : %d",
                          chroma_sample_loc_type_top_field,
                          chroma_sample_loc_type_bottom_field);
            }

            int timing_info_present_flag = bitReader_ReadBits(&b, 1);
            if(!timing_info_present_flag)
            {
                LOG_INFO("$$$$$timing info not present, lets build it$$$$$$$");
                LOG_INFO("sps_start_offset : %d, num_sequence_param_len : %d, offset : %d, %d", sps_start_offset, num_sequence_param_len, b.offset, b1.offset);
                b =b1;
                re_building_vui = 1;
                GOTO Try_Again;                
            }
            else
            {
                LOG_INFO(" $$$$timing information found, return without adding anything $$$$$");
                return;
            }
        }
    }
    else
    {
        LOG_ERROR("please report back with samples, this is unhandled case");
        return;
    }

    {
        /*escape code the new addition...*/
        int i;
        bool escape_coding = false;
        for (i = 0; i < b.offset; i++)
        {
            /*check for the start code emulation*/
            if ((i + 2 < b.offset) && (b.data[i] == 0 && b.data[i+1] == 0 && b.data[i+2] < 4))
            {
                escape_coding = true;
            }
        }

        if (escape_coding == true)
        {
            unsigned char *src = b.data; 
            unsigned char dest[256] ;
            int destpos = 0, temp = b.offset;
            /*memcpy to the source first*/
            for (i = 0; i < b.offset; i++)
            {
                /*check for the start code emulation*/
                if ((i + 2 < b.offset) && (src[i] == 0 && src[ i+1] == 0 && ((src[i+2] < 4) && (src[i+2] > 0))))
                {

                    dest[destpos++] = src[i++];
                    dest[destpos++] = src[i++];
                    dest[destpos++] = 0x03; /* emulation prevention byte*/
                    dest[destpos++] = src[i];

                }
                else
                {
                    dest[destpos++] = src[i];
                }

            }
            temp = destpos - b.offset;
            num_sequence_param_len += temp;
            memcpy(b.data, dest, destpos);
            b.offset = destpos;
        }

        set_size_location[0] = (num_sequence_param_len & 0xFF00)>>8;
        set_size_location[1] = num_sequence_param_len & 0x00FF;

        vide->codec_data = b.data;
        vide->codec_data_size = b.offset;
    }

    /*lint warning "Return value not captured" can be enabled here again*/
    /*lint -e534*/
#undef LOG_INFO
#define LOG_INFO(format, args...)      
    LOG_FN_EXIT();
    return ;
}
static int parse_avcc(const struct mp4_parser_t *parser, const unsigned char *avcc, int len)
{
    int profile = 0;
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];

    LOG_FN_ENTRY();
    profile = *avcc;
    tr->u.vide.nal_len = ((*(avcc + 4)) & 0x03) + 1;
    if(tr->u.vide.nal_len != 2 && tr->u.vide.nal_len != 4)
    {
        LOG_ERROR("nal_len should be either 2 or 4, but its %d, avcc data = 0x%x\n",
        tr->u.vide.nal_len, *(avcc + 1));
        LOG_FN_EXIT();
        return -EINVAL;
    }

    len -= 8;
    tr->u.vide.codec_data = PARSER_MALLOC(len+20);
    if(!tr->u.vide.codec_data)
    {
        LOG_ERROR( "Unable to allocate memory\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    tr->u.vide.codec_data_size = len;
    memcpy(tr->u.vide.codec_data, avcc, len);
    tr->has_avcc_box = 1;

    LOG_FN_EXIT();
    return 0;
}

static int parse_esds(const struct mp4_parser_t *parser, const unsigned char *esds, int len)
{
    unsigned char esd_len = 0;
    unsigned char dec_desc_len = 0;
    unsigned char dec_config_len = 0;
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];

    LOG_FN_ENTRY();
    esds += 4; /*version + flags*/
    if(*esds == 0x03)/*esd tag*/
    {
        while(*((unsigned char *)esds + 1) == 0x80) /*Stuffed Bytes*/
        {
            esds++;
        }
        esd_len = *(esds + 1);
        if(esd_len < 20)
        {
            LOG_ERROR( "esds: Invalid esd len\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }
        esds += 5; /*tag + len + version (2), urlflag | streamdep*/
    }
    else
    {
        esds += 4; /*tag + 3 bytes*/
    }

    /*Please refere ISO/IEC 14496-1 for more information on the following tags structures*/
    unsigned char dec_desc_tag = *esds++;
    if(dec_desc_tag == 0x04)
    {
        /*DecoderDescrTag*/
        unsigned char profile_id = 0;
        int dec_tag = 0;
        while(*((unsigned char *)esds) == 0x80) /*Stuffed Bytes*/
        {
            esds++;
        }

        dec_desc_len = *esds++; /*Not the actual calculation. Have to implement the actual mechanism*/
        if(dec_desc_len < 13)
        {
            LOG_ERROR("esds: invalid decoder desc len, expected to be >= 13, but it is %d\n", dec_desc_len);
            LOG_FN_EXIT();
            return -EINVAL;
        }
        profile_id = *esds++;
        LOG_INFO( "      ESDS: Profile ID = 0x%x\n", profile_id);
        /*skip 12 bytes*/
        esds += 12;
        /*Finished parsing the decoderDescriptor*/
        if((tr->codec_id = decoder_find_codec(profile_id)) == -1)
        {
            LOG_ERROR( "esds: Could not find a suitable codec\n");
        }
        else
        {
            LOG_INFO( "      ESDS: Find the codec, codec_id = 0x%x\n", tr->codec_id);
        }

        /*We come here to decoder specific info tag*/
        dec_tag = *esds++;
        if(dec_tag == 0x05)
        { /*DecoderSpecificInfo tag*/
            while(*((unsigned char *)esds) == 0x80) /*Stuffed Bytes*/
            {
                esds++;
            }
            dec_config_len = *esds++;
            if(dec_config_len < 2)
            {
                LOG_ERROR( "esds: decoder config len is invalid\n");
                LOG_FN_EXIT();
                return -EINVAL;
            }
            if(tr->track_type == TRAK_TYP_SOUN)
            {
                tr->u.soun.codec_data = PARSER_MALLOC(dec_config_len);
                tr->u.soun.codec_data_size = dec_config_len;
                memcpy(tr->u.soun.codec_data, esds, dec_config_len);
            }
            else if (tr->track_type == TRAK_TYP_VIDE)
            {
                tr->u.vide.codec_data = PARSER_MALLOC(dec_config_len);
                tr->u.vide.codec_data_size = dec_config_len;
                memcpy(tr->u.vide.codec_data, esds, dec_config_len);
            }
            else if (tr->track_type == TRAK_TYP_TEXT || tr->track_type == TRAK_TYP_SUBP)
            {
                tr->u.sub.codec_data = PARSER_MALLOC(dec_config_len);
                tr->u.sub.codec_data_size = dec_config_len;
                memcpy(tr->u.sub.codec_data, esds, dec_config_len);
            }
        }
        else if(dec_tag == 0x06)/*SLConfigDescrTag*/
        {
            unsigned char  SL_config_len = *esds++;
            unsigned char  predefined = *esds++;
            if(!predefined && SL_config_len < 15)
            {
                LOG_ERROR("SL_config len should be >15 for predefined = 0, but it is = %d\n", SL_config_len);
                LOG_FN_EXIT();
                return -EINVAL;
            }
        }
    }
    else
    {
        LOG_WARN( "descriptor tag = %x\n", dec_desc_tag);
    }
    LOG_FN_EXIT();
    return 0;
}

static int parser_audio_sample_version1_mp4(const struct mp4_parser_t *parser, const unsigned char *samp,
        int samp_len, unsigned short sample_version)
{
    int len = 0;
    int ret_code = 0;

    LOG_FN_ENTRY();
    if(sample_version  == 1)
    {
        samp += 16; /*samples_per_packet, bytes_per_packet, bytes_per_frame, bytes_per_sample*/
    }
    else if(sample_version == 2)
    {
        samp += 36;
        /* len(4), sample_rate(float64), channels(4),
         * reserved(4), bitsPerSample(4), flags(4), bytesPerFrame(4),
         * bytesPerSample(4)*/
    }
    else
    {
        LOG_ERROR( "Unknown sound version %d\n", sample_version);
        LOG_FN_EXIT();
        return -EINVAL;
    }
    len = GET_BE32(samp);
    /*This will definitely have a WAVE box - we dont need to check for the len*/
    while(GET_BE32((samp + 4)) != BOX_TYPE_WAVE)
    {
        samp += len;
        len = GET_BE32(samp);
    }
    LOG_INFO( "AUDIO: Found a WAVE box in stsd for audio of len %d\n", len);
    samp += 8; /*length + box header*/
    len = GET_BE32(samp);
    /*This will definitely have a ESDS box - we dont need to check for the len*/
    while(GET_BE32((samp + 4)) != BOX_TYPE_ESDS)
    {
        samp += len;
        len = GET_BE32(samp);
    }
    if(GET_BE32((samp + 4)) == BOX_TYPE_ESDS)
    {
        int esds_len = GET_BE32(samp);
        LOG_INFO( "     ESDS data found len = %d\n", esds_len);
        if((ret_code = parse_esds(parser, samp + 8, esds_len)) != 0)
        {
            LOG_ERROR( "     STSD: parser_esds failed for soun track\n");
            LOG_FN_EXIT();
            return ret_code;
        }
    }
    LOG_FN_EXIT();
    return 0;
}

static void fourcc_to_str(uint32_t tag, char* str_fourcc)
{
   char *ptr = (char*)&tag;
   sprintf(str_fourcc, "'%c', '%c', '%c', '%c'",ptr[0] == 0 ? ' ' : ptr[0],
                                           ptr[1] == 0 ? ' ' : ptr[1],
                                           ptr[2] == 0 ? ' ' : ptr[2],
                                           ptr[3] == 0 ? ' ' : ptr[3]);
}


static int parse_stsd(struct mp4_parser_t *parser, int len)
{
    struct mp4_track_t *tr  = &parser->tracks[parser->num_tracks - 1];
    int depth                   = 0;
    int ret_code                = 0;
    unsigned char *stsd         = NULL;
    unsigned char  *stsd_beg    = NULL;
    int codingname              = 0; ;

    LOG_FN_ENTRY();

    stsd = PARSER_MALLOC(len);
    if(!stsd)
    {
        LOG_ERROR( "Error allocating memory to parser\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    stsd_beg = stsd;

    if ((IP_GET_BUFFER(PARSER_IP_IS, PARSER_IP_FILE_HNDL, stsd, len)))
    {
        PARSER_FREE(stsd_beg);
        LOG_ERROR( "Error Reading buffer \n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }

    codingname = GET_LE32((stsd + 12));

    stsd += 12; /* version + flags, entry_count, size*/
    LOG_INFO(
            "   STSD: coding name = %c%c%c%c\n",
            *(stsd + 0), *(stsd + 1), *(stsd + 2), *(stsd + 3));
    tr->codec_tag = tr->codingname = codingname;
    /*tr->codec_tag = shim_get_be32((unsigned char *)&tr->codingname);*/
    stsd += 4; /*condingname*/
    stsd += 8; /*reserved[6] (1) + data ref index(2),*/

    if(tr->track_type == TRAK_TYP_VIDE)
    {
        /*video stsd*/
        unsigned short width = 0, height = 0, frame_count = 0;
        int box_len = 0;
        char *compr_name = 0x0;

        stsd += 16; /*redefined + reserved, predefined[3]*/
        width = GET_BE16(stsd);
        height = GET_BE16((stsd + 2));
        stsd += 16; /*height + widht, hor_resolution, vert_resolution, reserved*/
        frame_count = GET_BE16(stsd);
        stsd += 2; /*framecount(2)*/
        compr_name = (char *)(stsd  + 1);
        LOG_INFO(
                "     VIDEO: width = %d, height = %d, frame_count = %d, compr_name = %s -\n",
                width, height, frame_count, compr_name);
        tr->u.vide.height = height;
        tr->u.vide.width  = width;
        stsd += 32; /*compressorName*/
        depth = GET_BE16(stsd);
        if(GET_BE16((stsd + 2)) != 0xFFFF)
        {
            PARSER_FREE(stsd_beg);
            LOG_ERROR( "STSD: Predefined value is not fine = %4x\n", GET_BE16((stsd + 1)));
            LOG_FN_EXIT();
            return -EINVAL;
        }
        stsd += 4; /*depth*/

        box_len = GET_BE32(stsd);
        /*This will definitely have a ESDS box - we dont need to check for the len*/
        while( (GET_BE32((stsd + 4)) != BOX_TYPE_ESDS) &&
                (GET_BE32((stsd + 4)) != BOX_TYPE_AVCC) &&
                (GET_BE32((stsd + 4)) != BOX_TYPE_STRF) &&
                (stsd < (stsd_beg + len)))
        {
            stsd += box_len;
            box_len = GET_BE32(stsd);
            if(box_len == 0)
                break;
        }

        if(stsd > (stsd_beg + len))
        {
            PARSER_FREE(stsd_beg);
            LOG_ERROR( "Error either AVCC or esds should be present\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }
        if(GET_BE32((stsd + 4)) == BOX_TYPE_AVCC)
        {
            int avcc_len = GET_BE32(stsd);
            LOG_INFO( "AVCC data found len = %d\n", avcc_len);
            if((ret_code = parse_avcc(parser, stsd + 8, avcc_len)) != 0)
            {
                PARSER_FREE(stsd_beg);
                LOG_ERROR( "     STSD: parse_avcc failed for vide track\n");
                LOG_FN_EXIT();
                return ret_code;
            }
        }
        else if(GET_BE32((stsd + 4)) == BOX_TYPE_ESDS)
        {
            int esds_len = GET_BE32(stsd);
            if((ret_code = parse_esds(parser, stsd + 8, esds_len)) != 0)
            {
                PARSER_FREE(stsd_beg);
                LOG_ERROR( "     STSD: parser_esds failed for vide track\n");
                LOG_FN_EXIT();
                return ret_code;
            }
        }
        else if(GET_BE32((stsd + 4)) == BOX_TYPE_STRF)
        {
            int strf_len  =  GET_BE32(stsd) - 8;
            stsd += 8;            
            if(strf_len >= 40)
            {
                strf_len = strf_len - 40 ;
                stsd += 40 ;
                tr->u.vide.codec_data = PARSER_MALLOC(strf_len);
                tr->u.vide.codec_data_size = strf_len;
                memcpy(tr->u.vide.codec_data, stsd, strf_len);
            }
            stsd += strf_len;
        }
        else
        {
            char t[8];
            int  mb = GET_BE32((stsd + 4));
            memcpy(t, &mb, 4);
            t[4] = '\0';
            LOG_WARN( "VIDEO:Error unknow box type in video stsd - box = %s\n", t);
        }
    }
    else if(tr->track_type == TRAK_TYP_SOUN)
    {
        /*audio stsd*/
        unsigned short channel_count = 0, sample_size = 0, predefined = 0;
        unsigned int sample_rate = 0;
        unsigned short sample_version = 0;
        short comp_id = 0;
        sample_version = GET_BE16(stsd);
        stsd += 8; /*version(2), revision(2), vendor(4) - qttf spec*/
        tr->u.soun.channel_count = channel_count = GET_BE16(stsd);
        tr->u.soun.aud_sample_size = sample_size = GET_BE16((stsd + 2));
        stsd += 4; /*channel_count + sample_size*/
        if((predefined = GET_BE16(stsd)) != 0)
        {
            LOG_WARN( "STSD: Audio: predefined is not 0, its = %d\n", predefined);
        }
        comp_id = GET_BE16(stsd); /*For mov files - refer qttf spec*/
        stsd += 4; /* predfined + reserved */

        sample_rate = GET_BE32(stsd);
        sample_rate >>= (2*8);
        stsd += 4; /*samplerate*/
        tr->u.soun.sample_rate = sample_rate;
        if(codingname == CODING_MP4A)
        {
            LOG_INFO("AUDIO: channel_count = %d, sample_size = %d\n", channel_count, sample_size);
            if(comp_id == -2 && (sample_version != 0))
            {
                if ((ret_code = parser_audio_sample_version1_mp4(parser, stsd, (len - (stsd - stsd_beg)),
                                sample_version)) != 0)
                {
                    LOG_ERROR( "     STSD: sample version1 fail\n");
                    LOG_FN_EXIT();
                    return -EIO;
                }

                parser->chunk_offset += len;
                PARSER_FREE(stsd_beg);

                LOG_FN_EXIT();
                return ret_code;
            }
            if(GET_BE32((stsd + 4)) == BOX_TYPE_ESDS)
            {
                int esds_len = GET_BE32(stsd);
                LOG_INFO( "     ESDS data found len = %d\n", esds_len);
                if((ret_code = parse_esds(parser, stsd + 8, esds_len)) != 0)
                {
                    PARSER_FREE(stsd_beg);
                    LOG_ERROR( "     STSD: parser_esds failed for soun track\n");
                    parser->chunk_offset += len;
                    LOG_FN_EXIT();
                    return ret_code;
                }
            }
        }
        else if(codingname == CODING_AC_3)
        {
            tr->codec_id = AUDIO_CODEC_ID_AC3;
        }
        else if((codingname == CODING_PCM16LE) || (codingname == CODING_PCM16BE))
        {
            LOG_INFO( "AUDIO: is a raw 16 bit pcm of sample_rate %d\n", sample_rate);
        }
        else if((codingname == CODING_MP1) || (codingname == CODING_MP2)|| (codingname == CODING_MP3))
        {
            LOG_WARN( "AUDIO: MPEG encoding -- %c\n", tr->codec_tag);
        }
        else
        {
            char codec_name[8];
            /*Unknow codec data*/
            memcpy(codec_name, &codingname, sizeof(codingname));
            codec_name[sizeof(codingname)] = '\0';
            LOG_ERROR( "AUDIO: Unkown codec name %s, %d\n", codec_name, len);
            LOG_FN_EXIT();
            /* Not returning here since, one more attempt based on  string will be done in the header
             * section. That might get the codec mapping right,
             */
        }
    }
    else if((tr->track_type == TRAK_TYP_TEXT) || (tr->track_type == TRAK_TYP_SUBP))
    {

        if(tr->codec_tag != MAKE_ID('m', 'p', '4', 's'))
        {
            tr->u.sub.codec_data = PARSER_MALLOC(len - 24);
            if(NULL == tr->u.sub.codec_data)
            {
                LOG_ERROR("PARSER_MALLOC(%d) failed", len-24);
                LOG_FN_EXIT();
                return -ENOMEM;
            }
            tr->u.sub.codec_data_size = len - 24;
            memcpy(tr->u.sub.codec_data, stsd, len-24);            
        }
        else
        {
            if(GET_BE32((stsd + 4)) == BOX_TYPE_ESDS)
            {
                int esds_len = GET_BE32(stsd);
                LOG_INFO( "     ESDS data found len = %d\n", esds_len);
                if((ret_code = parse_esds(parser, stsd + 8, esds_len)) != 0)
                {
                    LOG_ERROR( "     STSD: parser_esds failed for soun track\n");
                    LOG_FN_EXIT();
                    return ret_code;
                }
            }
        }
    }
    else if(tr->track_type == TRAK_TYP_UNKNOWN)
    {
        if(tr->codec_tag == MAKE_ID('m', 'p', '4', 's'))
        {
            tr->track_type = TRAK_TYP_TEXT;
            parser->hdr_info->num_subtitle_tracks++;
        }
    }
    else 
    {
    	char tmp_fourcc[32];
		fourcc_to_str(tr->track_type, tmp_fourcc);
        LOG_ERROR( "What kind of track is this? track_type : 0x%x , type : %s \n", tr->track_type,tmp_fourcc);
    }

    parser->chunk_offset += len;
    PARSER_FREE(stsd_beg);
    LOG_FN_EXIT();
    return 0;
}

static int parse_stsc(struct mp4_parser_t *parser, int len)
{
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];
    int i = 0, flags, entry_count;
    int samples_so_far = 0;
    unsigned char version;

    LOG_FN_ENTRY();

    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    flags = (PARSER_GET_BE24(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    entry_count = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));

    if(version || flags)
    {
        LOG_FN_EXIT();
        return -EINVAL;
    }
    LOG_INFO( "   STSC: entry_count = %d\n", entry_count);
    tr->s2c = PARSER_MALLOC(entry_count*sizeof(struct mp4_sample2chunk_info_s));
    if(!tr->s2c)
    {
        LOG_ERROR( "Error allocating memory for the stsc contents\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    tr->num_s2c = entry_count;
    for( i = 0; i < entry_count; i++)
    {
        int first_chunk = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        int samples_per_chunk = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 4);
        tr->s2c[i].first_chunk = first_chunk;
        tr->s2c[i].samples_per_chunk = samples_per_chunk;
        if(i)
        {
            samples_so_far += (first_chunk - tr->s2c[i - 1].first_chunk) * tr->s2c[i - 1].samples_per_chunk;
        }
        tr->s2c[i].samples_so_far = samples_so_far;
    }

    LOG_FN_EXIT();
    return 0;
}

static int parse_stsz(struct mp4_parser_t *parser, int len)
{
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];
    int i = 0, flags, sample_size, sample_count;
    unsigned char version;
    LOG_FN_ENTRY();

    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    flags = (PARSER_GET_BE24(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    sample_size = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    sample_count = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));

    if(version || flags){
        LOG_FN_EXIT();
        return -EINVAL;
    }

    LOG_INFO("STSZ: sample_count = %d, sample_size = %d\n", sample_count, sample_size);
    /*sample size set so get the entries*/
    if (!sample_count)
    {
        sample_count = (len  -  12)/4;
    }
    tr->num_sample_info = sample_count;

    if(sample_size)
    {
        tr->sample_info = 0;
        tr->sample_size_const = sample_size;
        LOG_FN_EXIT();
        return 0;
    }

    tr->sample_size_const = 0;
    if (parser->windowing_disabled == true)
    {
        tr->current_si = tr->sample_info = (unsigned long)PARSER_MALLOC(
                sample_count*sizeof(struct mp4_sample_info_s ));
        if(!tr->current_si)
        {
            LOG_ERROR( "Error allocating memory for current_si\n");
            LOG_FN_EXIT();
            return -ENOMEM;
        }

        /*sample count = 0 then*/
        for(i = 0; i < sample_count; i++)
        {
            int entry_size = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
            ((struct mp4_sample_info_s *)tr->sample_info)[i].sample_size = entry_size;
        }
    }
    else/*windowing enabled*/
    {
        int64_t stsz_offset = 0;
        /* The current version relies on on-demand loading of the stsz entries.
         * we just store the current offset in the track
         * and set the track's byteIo context to this place.
         */
        stsz_offset =  ip_ftell(PARSER_IP_IS, PARSER_IP_FILE_HNDL);
        if ((ip_seek(PARSER_IP_IS, TRACK_IP_FILE_HNDL_MOOV, stsz_offset, SEEK_SET)) != stsz_offset)
        {
            LOG_ERROR( "Error seeking to Tracks context offset in stsz\n");
            LOG_FN_EXIT();
            return -EIO;
        }

        tr->stsz_offset     = stsz_offset;
        tr->stsz_end_offset = stsz_offset + (len -12);
        /*currently storing for just one sample.
         * This can be extended to a fixed window size.
         * In the context of windowing
         * currently, the current_si and sample_info shall refer to just the current sample
         */
        tr->current_si = tr->sample_info = 0;
        /*skip the main context to the end of the box.*/
        if (ip_skip(PARSER_IP_IS, PARSER_IP_FILE_HNDL, (len - 12)) != (parser->chunk_offset + len -12))
        {
            LOG_ERROR( "Error in skipping to the next box\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }
        parser->chunk_offset += (len - 12);

    }

    LOG_FN_EXIT();
    return 0;
}



static int parse_stz2(struct mp4_parser_t *parser,  int len)
{
    LOG_FN_ENTRY();
    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, len);
    LOG_ERROR("\n <---- STZ2 is not implemented --->\n");
    LOG_FN_EXIT();
    return -ENOSYS;
}

static int parse_stco(struct mp4_parser_t *parser, int len)
{
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];
    unsigned char version;
    int i = 0, flags, entry_count;
    LOG_FN_ENTRY();


    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    flags = (PARSER_GET_BE24(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    entry_count = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));

    if(0 == entry_count)
    {
        LOG_WARN("stco entry count is 0");
        LOG_FN_EXIT();
        return 0;
    }
    if(version || flags)
    {
        LOG_FN_EXIT();
        return -EINVAL;
    }

    LOG_INFO( "   STCO: entry_count = %d, for track_id = %d\n", entry_count, tr->track_id);

    tr->num_chunk_info = entry_count;
    tr->first_chunk_loaded = 0;
    tr->total_chunks_loaded= entry_count;

    if(entry_count > NUM_CHUNKS_TO_LOAD)
    {
        /*Enable the windowing for STCO contents*/
        tr->total_chunks_loaded = NUM_CHUNKS_TO_LOAD;
    }
    tr->ci = PARSER_MALLOC(tr->total_chunks_loaded * sizeof(struct mp4_chunk_info_s));
    if(!tr->ci)
    {
        LOG_ERROR( "Error allocating memory for chunk info\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }

    /* Save the offset of stco entries as we need this if in case windowing is enabled
     * for stco*/
    tr->co_offset = ip_ftell(PARSER_IP_IS, PARSER_IP_FILE_HNDL);
    for(i = 0; i < tr->total_chunks_loaded; i++)
    {
        unsigned int chunk_off_lo = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        tr->ci[i].offset = chunk_off_lo;
    }

    if(tr->total_chunks_loaded < tr->num_chunk_info)
    {
        PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, (tr->num_chunk_info - tr->total_chunks_loaded)<<2);
    }    
    LOG_FN_EXIT();
    return 0;
}

static int parse_co64(struct mp4_parser_t *parser, int len)
{
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];
    unsigned char version;
    int i = 0, flags, entry_count;

    LOG_FN_ENTRY();

    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    flags = (PARSER_GET_BE24(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    entry_count = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    if(version || flags)
    {
        LOG_FN_EXIT();
        return -EINVAL;
    }

    tr->num_chunk_info = entry_count;
    tr->first_chunk_loaded = 0;
    tr->total_chunks_loaded= entry_count;

    if(entry_count > NUM_CHUNKS_TO_LOAD)
    {
        tr->total_chunks_loaded = NUM_CHUNKS_TO_LOAD;
    }
    LOG_INFO( "   CO64: entry_count = %d, for track_id = %d\n", entry_count, tr->track_id);
    tr->ci_64 = PARSER_MALLOC(tr->total_chunks_loaded* sizeof(struct mp4_chunk_info_64_s));
    if(!tr->ci_64)
    {
        LOG_ERROR( "Error allocating memory for chunk info\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }


    tr->co_offset = ip_ftell(PARSER_IP_IS, PARSER_IP_FILE_HNDL);
    for(i = 0; i < tr->total_chunks_loaded; i++)
    {
        long long chunk_off_lo = (PARSER_GET_BE64(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        tr->ci_64[i].offset = chunk_off_lo;
    }

    if(tr->total_chunks_loaded < tr->num_chunk_info)
    {
        PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, (tr->num_chunk_info - tr->total_chunks_loaded)<<3);
    }   

    LOG_FN_EXIT();
    return 0;
}


static int parse_stts(struct mp4_parser_t *parser, int len)
{
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];
    int  tot_dur = 0, samples_so_far = 0;
    int sample_cnt = 0;
    unsigned char version;
    int i = 0, flags, entry_count;

    LOG_FN_ENTRY();

    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    flags = (PARSER_GET_BE24(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    entry_count = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));


    if(version || flags)
    {
        LOG_FN_EXIT();
        return -EINVAL;
    }

    LOG_INFO( "   STTS: entry_count = %d\n",
            entry_count);

    tr->stts = PARSER_MALLOC(entry_count*sizeof(struct mp4_stts_info_s));
    if(!tr->stts)
    {
        LOG_ERROR( "Error allocating memory for stts_mem\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    tr->num_stts_entries = 0;
    tr->time_rate = 0.0;

    while(i < entry_count)
    {
        sample_cnt = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        tr->stts[tr->num_stts_entries].sample_dur = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        tr->stts[i].start_dur = tot_dur;
        tr->stts[i].samples_so_far = samples_so_far;
        tr->stts[i].sample_cnt = sample_cnt;
        samples_so_far += sample_cnt;
        tot_dur += (sample_cnt * tr->stts[tr->num_stts_entries].sample_dur);
        tr->num_stts_entries++;
        i++;
    }
    tr->time_rate = (float)tot_dur/(parser->dur_timescaled);

    LOG_INFO( "   STTS: tot_dur = %d, time_rate = %f\n", tot_dur, tr->time_rate);
    LOG_FN_EXIT();
    return 0;
}

static int parse_stss(struct mp4_parser_t *parser, int len)
{
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];
    int i = 0, flags, entry_count;
    unsigned char version;

    LOG_FN_ENTRY();

    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    flags = (PARSER_GET_BE24(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    entry_count = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    if(version || flags){
        LOG_FN_EXIT();
        return -EINVAL;
    }

    LOG_INFO( "   STSS: tr %d, entry_count = %d\n", tr->track_id, entry_count);
    if(entry_count > 0)
    {
        tr->num_stss_entries = entry_count;
        if(0 != entry_count)
        {
            tr->stss = PARSER_MALLOC(entry_count*sizeof(int));
            if(!tr->stss)
            {
                LOG_ERROR( "Error allocating memory to the video_buffer\n");
                LOG_FN_EXIT();
                return -ENOMEM;
            }
            while(i < entry_count){
                int sample_num = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
                tr->stss[i] = sample_num;
                i++;
            }
        }
    }

    LOG_FN_EXIT();
    return 0;
}

static int parse_ctts(struct mp4_parser_t *parser, int len)
{
    struct mp4_track_t *tr  = &(parser->tracks[parser->num_tracks - 1]);
    unsigned long i         = 0;
    unsigned long j         = 0;
    unsigned long count     = 0, entries;
    unsigned long wndw_num_ctts_entries = (SHIM_MP4_WINDOW_SIZE /(sizeof(struct ctts_data_s)));


    struct ctts_window_s  *ctts         = &(tr->ctts);
    unsigned int total_sample_count = 0;
    int flags;
    char version;
    LOG_FN_ENTRY();

    version   = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    flags     = (PARSER_GET_BE24(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    entries   = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    if(version || flags)
    {
        LOG_FN_EXIT();
        return -EINVAL;
    }

    LOG_INFO("CTTS: tr %d, entries = %lu\n", tr->track_id, entries);

    if(len < 8)
    {
        LOG_ERROR( "CTTS len is less than 8\n");
        LOG_FN_EXIT();
        return  -EINVAL;
    }


    if(SHIM_MP4_WINDOW_SIZE == 0x7fffffff)
    {
        ctts->num_of_index_entries = 1;
        wndw_num_ctts_entries = entries;
    }
    else
    {
        ctts->num_of_index_entries =(unsigned long)((entries +(wndw_num_ctts_entries -1))/wndw_num_ctts_entries);
    }
    ctts->index_sample_num = (uint32_t*)PARSER_MALLOC((ctts->num_of_index_entries) * sizeof(uint32_t));
    if (!ctts->index_sample_num)
    {
        LOG_FN_EXIT();
        return -ENOMEM;
    }

    ctts->ctts_data = (struct ctts_data_s *) PARSER_MALLOC( wndw_num_ctts_entries * sizeof(struct ctts_data_s));
    if(!ctts->ctts_data)
    {
        LOG_FN_EXIT();
        return -ENOMEM;
    }

    ctts->entries = entries;

    /* Initial settings for the window 0 --
     * Load the first window */
    ctts->ctts_offset = ip_ftell(PARSER_IP_IS, PARSER_IP_FILE_HNDL);
    ctts->current_window_loaded = 0;    ctts->current_offset        = 0;
    ctts->current_sample        = 0;
    ctts->num_ctts_entries      = 0;

    LOG_INFO( "num_of_index_entries : %d, %lu", ctts->num_of_index_entries, entries);
    LOG_INFO( "wndw_num_ctts_entries : %lu\n\n", wndw_num_ctts_entries);
    count = 0;
    /* For the first window  - load data as well as the index information */
    for ( i = 0, j = 0; (count < ctts->entries) && (j < wndw_num_ctts_entries) ; j++, count++)
    {
        unsigned int sample_count = (unsigned int) (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        int          duration     = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        /* sum */
        total_sample_count    += sample_count; /*total count accumulation for this index*/

        ctts->ctts_data[j].count    = sample_count;
        ctts->ctts_data[j].duration = duration;

        /*Store the lowest value that we have in this file*/
        if(duration < 0)
            ctts->dts_shift = (ctts->dts_shift > (-duration) ? ctts->dts_shift : -duration) ;
    }

    ctts->sample_count = ctts->ctts_data[0].count;

    ctts->num_ctts_entries    = count;
    ctts->index_sample_num[i] = total_sample_count;

    LOG_INFO( "Count = %lu, ctts->index_sample_num[%lu] =  %lu\n",
            count ,i, ctts->index_sample_num[i]);

    /* i = 1 is important; continue loading the indexes for rest of the windows*/
    for(i = 1; i < ctts->num_of_index_entries; i++)
    {

        for ( j = 0; (count < ctts->entries) && (j < wndw_num_ctts_entries) ; j++, count++)
        {
            unsigned int sample_count = (unsigned int) (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
            int     duration = (unsigned int) (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
            /* sum */
            total_sample_count    += sample_count; /*total count accumulation for this index*/

            if(duration < 0)
            {
                ctts->dts_shift = (ctts->dts_shift > (-duration) ? ctts->dts_shift : -duration) ;
            }
        }

        ctts->index_sample_num[i] = total_sample_count;
        LOG_INFO( "Count = %lu, ctts->index_sample_num[%d] =  %d\n",
                count ,i, ctts->index_sample_num[i]);
    }

    LOG_FN_EXIT();
    return 0;
}


static int parse_stbl(struct mp4_parser_t *parser, int len)
{
    int tmp_len = len;


    LOG_FN_ENTRY();

    while(tmp_len > 0){
        uint64_t    box_len = 0;
        int         box_type = 0;
        int         ret = 0;


        if (mp4_get_box_header(parser, &box_len, &box_type))
        {
            LOG_ERROR( "Failed looking for a box header in STBL\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }
        tmp_len -= MP4_BOX_HDR_SIZE;

        if (!box_len)
        {
            LOG_INFO( " Box = %08x, is empty\n", box_type);
            /* Over riding the original box to empty box.*/
            box_type = BOX_TYPE_EMPTY;
        }

        switch (box_type)
        {
            case BOX_TYPE_CTTS:
                {
                    LOG_INFO( "Parsing ctts  len = [%llu]\n", box_len);
                    ret = parse_ctts(parser, box_len);
                    break;                
                }
            case  BOX_TYPE_STSD:
                    {
                        LOG_INFO( "Parsing STSD  len = [%llu]\n", box_len);
                        ret = parse_stsd(parser,  box_len);
                        break;
                    }
            case  BOX_TYPE_STSC:
                    {
                        LOG_INFO( "Parsing STSC  len = [%llu]\n", box_len);
                        ret = parse_stsc(parser,  box_len);
                        break;
                    }
            case  BOX_TYPE_STSZ:
                    {
                        LOG_INFO( "Parsing STSZ  len = [%llu]\n", box_len);
                        ret = parse_stsz(parser,  box_len);
                        break;
                    }
            case  BOX_TYPE_STZ2:
                    {
                        LOG_INFO( "Parsing STZ2  len = [%llu]\n", box_len);
                        ret = parse_stz2(parser,  box_len);
                        break;
                    }
            case  BOX_TYPE_STCO:
                    {
                        LOG_INFO( "Parsing STCO  len = [%llu]\n", box_len);
                        ret = parse_stco(parser,  box_len);
                        break;
                    }
            case BOX_TYPE_CO64:
                    {
                        LOG_INFO( "Parsing CO64  len = [%llu]\n", box_len);
                        ret = parse_co64(parser,  box_len);
                        break;
                    }
            case  BOX_TYPE_STTS:
                    {
                        LOG_INFO( "Parsing STTS  len = [%llu]\n", box_len);
                        ret = parse_stts(parser,  box_len);
                        break;
                    }
            case  BOX_TYPE_STSS:
                    {
                        LOG_INFO( "Parsing STSS  len = [%llu]\n", box_len);
                        ret = parse_stss(parser,  box_len);
                        break;
                    }

            default:
                    {
                        LOG_INFO( "Not parsing this box  type = [%d], len = [%llu]  in STBL \n", box_type, box_len);
                        PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, box_len);
                        break;
                    }

        }
        if(ret != 0){
            LOG_ERROR( "Error parsing the sub atom\n");
            LOG_FN_EXIT();
            return ret;
        }

        tmp_len -= box_len;
    }

    LOG_FN_EXIT();
    return 0;
}

static int parse_minf(struct mp4_parser_t *parser, int len)
{
    int tmp_len = len;

    LOG_FN_ENTRY();

    while(tmp_len > 0){
        uint64_t    box_len = 0;
        int         box_type = 0;
        int         ret = 0;


        if (mp4_get_box_header(parser, &box_len, &box_type))
        {
            LOG_ERROR( "Failed looking for a box header in MINF\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }
        tmp_len -= MP4_BOX_HDR_SIZE;

        if (!box_len)
        {
            LOG_INFO( " Box = %08x, is empty\n", box_type);
            /* Over riding the original box to empty box.*/
            box_type = BOX_TYPE_EMPTY;
        }


        switch (box_type)
        {
            case  BOX_TYPE_STBL:
                {
                    LOG_INFO( "Parsing STBL  len = [%d]\n", box_len);
                    ret = parse_stbl(parser, box_len);
                    break;
                }
            default:
                {
                    LOG_INFO( "Not parsing this box  type = [%d], len = [%d]  in MINF \n", box_type, box_len);
                    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, box_len);
                    break;
                }

        }
        if(ret != 0)
        {
            LOG_ERROR( "Error parsing the sub atom\n");
            LOG_FN_EXIT();
            return ret;
        }

        tmp_len -= box_len;
    }

    LOG_FN_EXIT();
    return 0;
}

static bool lang_to_iso639(unsigned code, char *language)
{
    bool flag = false;
    static const char mp4_lang_map[][4] = 
    {
        {'e','n','g','\0'}, {'f','r','a','\0'}, {'g','e','r','\0'}, {'i','t','a','\0'}, {'d','u','t','\0'}, {'s','v','e','\0'}, {'s','p','a','\0'}, {'d','a','n','\0'}, {'p','o','r','\0'}, {'n','o','r','\0'},
		{'h','e','b','\0'}, {'j','p','n','\0'}, {'a','r','a','\0'}, {'f','i','n','\0'}, {'g','r','e','\0'}, {'i','c','e','\0'}, {'m','l','t','\0'}, {'t','u','r','\0'}, {'h','r'    ,'\0'}, {'c','h','i','\0'},
		{'u','r','d','\0'}, {'h','i','n','\0'}, {'t','h','a','\0'}, {'k','o','r','\0'}, {'l','i','t','\0'}, {'p','o','l','\0'}, {'h','u','n','\0'}, {'e','s','t','\0'}, {'l','a','v','\0'}, {            '\0'},
		{'f','o'    ,'\0'}, {            '\0'}, {'r','u','s','\0'}, {'c','h','i','\0'}, {            '\0'}, {'i','r','i','\0'}, {'a','l','b','\0'}, {'r','o','n','\0'}, {'c','e','s','\0'}, {'s','l','k','\0'},
		{'s','l','v','\0'}, {'y','i','d','\0'}, {'s','r'    ,'\0'}, {'m','a','c','\0'}, {'b','u','l','\0'}, {'u','k','r','\0'}, {'b','e','l','\0'}, {'u','z','b','\0'}, {'k','a','z','\0'}, {'a','z','e','\0'},
		{'a','z','e','\0'}, {'a','r','m','\0'}, {'g','e','o','\0'}, {'m','o','l','\0'}, {'k','i','r','\0'}, {'t','g','k','\0'}, {'t','u','k','\0'}, {'m','o','n','\0'}, {            '\0'}, {'p','u','s','\0'},
		{'k','u','r','\0'}, {'k','a','s','\0'}, {'s','n','d','\0'}, {'t','i','b','\0'}, {'n','e','p','\0'}, {'s','a','n','\0'}, {'m','a','r','\0'}, {'b','e','n','\0'}, {'a','s','m','\0'}, {'g','u','j','\0'},
		{'p','a'    ,'\0'}, {'o','r','i','\0'}, {'m','a','l','\0'}, {'k','a','n','\0'}, {'t','a','m','\0'}, {'t','e','l','\0'}, {            '\0'}, {'b','u','r','\0'}, {'k','h','m','\0'}, {'l','a','o','\0'},
		{'v','i','e','\0'}, {'i','n','d','\0'}, {'t','g','l','\0'}, {'m','a','y','\0'}, {'m','a','y','\0'}, {'a','m','h','\0'}, {'t','i','r','\0'}, {'o','r','m','\0'}, {'s','o','m','\0'}, {'s','w','a','\0'},
		{            '\0'}, {'r','u','n','\0'}, {            '\0'}, {'m','l','g','\0'}, {'e','p','o','\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'},
		{            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'},
		{            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'},
		{            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {            '\0'}, {'w','e','l','\0'}, {'b','a','q','\0'},
		{'c','a','t','\0'}, {'l','a','t','\0'}, {'q','u','e','\0'}, {'g','r','n','\0'}, {'a','y','m','\0'}, {'t','a','t','\0'}, {'u','i','g','\0'}, {'d','z','o','\0'}, {'j','a','v','\0'}
    };
    if (code < 138) 
    {
        if (code >= sizeof(mp4_lang_map)/sizeof(mp4_lang_map[0]))
            return false;
        if (strlen(mp4_lang_map[code]) == 0)
            return false; 

        memcpy(language, mp4_lang_map[code], 4);
        flag = true;
    }
    else
    {
        int i;
        for (i = 2; i >= 0; i--) 
        {
            language[i] = 0x60 + (code & 0x1f);
            code >>= 5;
        }
        flag = true;
    }
    return flag;
}
static int parse_mdhd(struct mp4_parser_t *parser, int len){
    struct mp4_track_t *tr = &parser->tracks[parser->num_tracks - 1];
    int timescale = 0;
    int duration  = 0;
    int version = 0, language = 0;
    LOG_FN_ENTRY();

    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));

    if(0 == version)
    {
        /*version + flags, creation_time, modification_time*/
        PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 11);
        timescale = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        duration  = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        language = (PARSER_GET_BE16(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        len -= 22;
        PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, len);
        LOG_INFO( "   STSS: timescale = %d, duration = %d\n", timescale, duration);
    }
    else
    {
        PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 19);
        timescale = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        duration  = (uint32_t)(PARSER_GET_BE64(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        language = (PARSER_GET_BE16(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
        len -= 34;
        PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, len);
        LOG_INFO( "   STSS: timescale = %d, duration = %d\n", timescale, duration);

    }

    lang_to_iso639(language, tr->lang);
    LOG_INFO(">>language : %s", tr->lang);
    tr->tr_duration = duration;
    tr->tr_timescale = timescale ? timescale : parser->time_scale;
    LOG_FN_EXIT();
    return 0;
}

static int parse_mdia(struct mp4_parser_t *parser, int len)
{
    int tmp_len = len;

    LOG_FN_ENTRY();

    while(tmp_len > 0)
    {
        uint64_t    box_len = 0;
        int         box_type = 0;
        int         ret = 0;

        if (mp4_get_box_header(parser, &box_len, &box_type))
        {
            LOG_ERROR( "Failed looking for a box header in MDIA\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }
        tmp_len -= MP4_BOX_HDR_SIZE;

        if (!box_len)
        {
            LOG_INFO( " Box = %08x, is empty\n", box_type);
            /* Over riding the original box to empty box.*/
            box_type = BOX_TYPE_EMPTY;
        }


        switch (box_type)
        {
            case BOX_TYPE_HDLR:
                {
                    LOG_INFO( "Parsing HDLR  len = [%d]\n", box_len);
                    ret = parse_hdlr(parser,  box_len);
                    break;
                }
            case BOX_TYPE_MINF:
                {
                    LOG_INFO( "Parsing MINF  len = [%d]\n", box_len);
                    ret = parse_minf(parser, box_len);
                    break;
                }
            case BOX_TYPE_MDHD:
                {
                    LOG_INFO( "Parsing MDHD  len = [%d]\n", box_len);
                    ret = parse_mdhd(parser, box_len);
                    break;
                }
            default:
                {
                    LOG_INFO( "Not parsing this box  type = [%d], len = [%d]  in MDIA \n", box_type, box_len);
                    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, box_len);
                    break;
                }

        }
        if(ret != 0)
        {
            LOG_ERROR( "Error parsing the sub atom\n");
            LOG_FN_EXIT();
            return ret;
        }

        tmp_len -= box_len;
    }

    LOG_FN_EXIT();
    return 0;
}

static int parse_tkhd(struct mp4_parser_t *parser, int len)
{
    unsigned char       version         = 0;
    int                 flags           = 0;
    int                 trak_id         = 0;
    int                 layer           = 0;
    int                 volume          = 0;
    int                 width, height   = 0;
    long long           duration        = 0;
    struct mp4_track_t  *tr             =  &parser->tracks[parser->num_tracks - 1];

    LOG_FN_ENTRY();

    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    if(!((version == 0) || (version == 1))){
        LOG_FN_EXIT();
        return -ENOSYS;
    }
    len--;

    flags   = (PARSER_GET_BE24(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
	len -= 3;
	if(version == 0)
	{
		/*creation(4), modification time(4)*/
		PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 8);
		len -= 8;

		trak_id = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
		len -= 4;

		/*reserved*/
		PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 4);
		len -= 4;

		duration = (long long)(PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
		len -= 4;
	}
	else if(version == 1)
	{
		/*creation(8), modification time(8)*/
		PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 16);
		len -= 16;

		trak_id = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
		len -= 4;

		/*reserved*/
		PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 4);
		len -= 4;	

		duration = (PARSER_GET_BE64(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
		len -= 8;
	}

	/*reserved[2]*/
	PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 8);
	len -= 8;

    layer = (PARSER_GET_BE16(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
	len -= 2;

    /*alternate_grp*/
    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 2);
    len -= 2;

    volume = (PARSER_GET_BE16(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
	len -= 2;
    /*REVIIST: should we stop the parsing if the condition fails? */
    if(volume != 0x0100 && volume != 0x00)
    {
        LOG_ERROR( "Invalid volume %d\n", volume);
        LOG_FN_EXIT();
        return -EINVAL;
    }

    /*reserved*/
    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 2);
    len -= 2;

    /*matrix[9]*/
    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 36);
	len -= 36;

    width = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
	len -= 4;
    height = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    len -= 4;

    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, len);
    if(tr->track_type == TRAK_TYP_VIDE){
        tr->u.vide.height = (height & 0xFFFF0000) >> 16;
        tr->u.vide.width  = (width & 0xFFFF0000) >> 16;
    }else if(tr->track_type == TRAK_TYP_SOUN)
        tr->u.soun.volume = volume;

    LOG_FN_EXIT();
    return 0;
}

static int parse_trak(struct mp4_parser_t *parser, int len)
{
    int tmp_len = len;
    struct mp4_track_t *tr = NULL;

    LOG_FN_ENTRY();
    if(parser->num_tracks)
    {
        parser->tracks = PARSER_REALLOC(parser->tracks,sizeof(struct mp4_track_t)*(parser->num_tracks + 1));
        if(NULL == parser->tracks)
        {
            LOG_ERROR( "Error allocating memory for the tracks\n");
            LOG_FN_EXIT();
            return -ENOMEM;
        }

        memset(&parser->tracks[parser->num_tracks], 0, sizeof(struct mp4_track_t));
    }
    else
    {
        parser->tracks = PARSER_MALLOC(sizeof(struct mp4_track_t));
        if(!parser->tracks){
            LOG_ERROR( "Error allocating memory for the tracks\n");
            LOG_FN_EXIT();
            return -ENOMEM;
        }
        memset(parser->tracks, 0, sizeof(struct mp4_track_t));
    }

    parser->num_tracks++;
    parser->tracks[parser->num_tracks - 1].track_id = parser->num_tracks;

    tr = &parser->tracks[parser->num_tracks - 1];
    tr->parser = parser;
    tr->ctxt_handle_moov = tr->ctxt_user_data_moov = PARSER_IP_FILE_HNDL;


    while(tmp_len > 0)
    {
        uint64_t    box_len     = 0;
        int         box_type    = 0;
        int         ret         = 0;

        if (mp4_get_box_header(parser, &box_len, &box_type))
        {
            LOG_ERROR( "Failed looking for a box header in TRAK\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }
        tmp_len -= MP4_BOX_HDR_SIZE;


        if (!box_len)
        {
            LOG_INFO( " Box = %08x, is empty\n", box_type);
            /* Over riding the original box to empty box.*/
            box_type = BOX_TYPE_EMPTY;
        }

        switch (box_type)
        {
            case BOX_TYPE_TKHD:
                {
                    LOG_INFO( "Parsing TKHD  len = [%d]\n", box_len);
                    ret = parse_tkhd(parser, box_len);
                    break;
                }
            case BOX_TYPE_MDIA:
                {
                    LOG_INFO( "Parsing MDIA  len = [%d]\n", box_len);
                    ret = parse_mdia(parser, box_len);
                    break;
                }
            default:
                {
                    LOG_INFO( "Not parsing this box  type = [%d], len = [%d]  in TRAK \n", box_type, box_len);
                    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, box_len);
                    break;
                }
        }
        if(ret != 0)
        {
            LOG_ERROR( "Error parsing the sub atom\n");
            LOG_FN_EXIT();
            return ret;
        }

        tmp_len  -= box_len ;
    }

    if(tr->track_type == TRAK_TYP_VIDE || tr->track_type == TRAK_TYP_SOUN || tr->track_type == TRAK_TYP_TEXT)
    {
        /*if windowing is enabled ... duplicate the track context*/
        LOG_INFO( "------Windowing %s ----------\n", (parser->windowing_disabled == false) ? "ENABLED": "DISABLED");
        if (parser->windowing_disabled == false)
        {
            if(tr->track_type == TRAK_TYP_VIDE)
            {
                if (ip_dup_input(PARSER_IP_IS, parser->filename, (&tr->ctxt_handle_moov), (&tr->ctxt_user_data_moov)))
                {
                    /* REVISIT: We'll assign the main handle to the moov box.
                     * But ths causes exessive seeks.
                     * Shouldn't we disable the windowing insted of assiging the main handle ?*/
                    LOG_ERROR( "Error duplicating moov for the track, use the main byteIO context \n");
                    tr->ctxt_handle_moov = tr->ctxt_user_data_moov = PARSER_IP_FILE_HNDL;
                    tr->del_moov_ctxt = false;
                }
                else
                {
                    tr->del_moov_ctxt = true;
                }
            }
            else
            {
                if(parser->ctxt_user_data_moov == 0)
                {
                    if (ip_dup_input(PARSER_IP_IS, parser->filename, (&parser->ctxt_handle_moov), (&parser->ctxt_user_data_moov)))
                    {
                        /* REVISIT: We'll assign the main handle to the moov box.
                         * But ths causes exessive seeks.
                         * Shouldn't we disable the windowing insted of assiging the main handle ?*/
                        LOG_ERROR( "Error duplicating moov for the track, use the main byteIO context \n");
                        parser->ctxt_handle_moov = parser->ctxt_user_data_moov = PARSER_IP_FILE_HNDL;
                    }
                }
                tr->ctxt_handle_moov = parser->ctxt_handle_moov;
                tr->ctxt_user_data_moov = parser->ctxt_user_data_moov;
                tr->del_moov_ctxt = false;
            }
        }
    }
    else
    {
#if 0
        parser->num_tracks--;
        if(parser->num_tracks == 1)
        {
            PARSER_FREE(parser->tracks);
        }
        else
        {
            parser->tracks = PARSER_REALLOC(parser->tracks,sizeof(struct mp4_track_t)*(parser->num_tracks));
        }
#else
        tr->enabled = false;
#endif
    }
    LOG_FN_EXIT();
    return 0;
}

static int parse_mvhd(struct mp4_parser_t *parser, int len)
{
    unsigned char version;
    /*int flags             = GET_BE24((mvhd + 1));*/
    int timescale = 0, duration = 0;

    LOG_FN_ENTRY();

    version = (PARSER_GET_BYTE(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    if(version)
    {
        LOG_ERROR( "Not implemented for version %d\n", version);
        LOG_FN_EXIT();
        return -ENOSYS;
    }
    len--;

    /*flags + version*/
    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 3);
    /*creation_time, modification time*/
    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, 8);
    len -= 11 /*8+3*/;

    parser->time_scale = timescale = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    parser->dur_timescaled = duration = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
    len -=8 /*4+4*/;

    LOG_INFO(" MVHD: parser->timescale = %d, duration = %d\n", timescale, duration);
    parser->duration_secs = (duration/timescale);

    if(0 == parser->time_scale)
        parser->time_scale = 1;

    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, len);

    /*Nothing need*/
    LOG_FN_EXIT();
    return 0;
}


static int parse_moov_box(struct mp4_parser_t *parser, int moov_len)
{
    uint64_t    len_box         = 0;
    int         box_type        = 0;
    int         rc = 0;
    LOG_FN_ENTRY();

    /*
     * windowing is on by default. The same shall
     * be turned off for small files. If moov box size
     * is len <64K opening multiple read contexts (byteIO in ffmpeg)
     * shall only be detrimental.
     */
    if ( moov_len < MP4_PARSER_MIN_LEN_FOR_WINDOWING)
    {
        parser->windowing_disabled = true;
    }


    while (moov_len)
    {
        LOG_INFO( "Parser =  %p moov len =  %d\n",
                parser,
                moov_len);

        if (mp4_get_box_header(parser, &len_box, &box_type))
        {
            LOG_ERROR( "Failed looking for a box header in moov\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }

        if (!len_box)
        {
            LOG_INFO( " Box = %08x, is empty\n", box_type);
            /* Over riding the original box to empty box.*/
            box_type = BOX_TYPE_EMPTY;
        }

        switch (box_type)
        {
            case BOX_TYPE_MVHD:
                {
                    LOG_INFO( "Parsing MVHD  len = [%d]\n", len_box);
                    rc = parse_mvhd(parser, len_box);
                    break;
                }
            case BOX_TYPE_TRAK:
                {
                    LOG_INFO( "Parsing TRAK  len = [%d]\n", len_box);
                    rc = parse_trak(parser, len_box);
                    break;
                }
            default:
                {
                    LOG_INFO( "Not parsing this box  type = [%d], len = [%d] \n", box_type, len_box);
                    PARSER_SKIP_BYTES(PARSER_IP_IS, PARSER_IP_FILE_HNDL, len_box);
                    break;
                }
        }

        if(rc != 0)
        {
            LOG_ERROR( "Error parsing the sub atom\n");
            LOG_FN_EXIT();
            return rc;
        }

        moov_len -= (len_box + MP4_BOX_HDR_SIZE);

    }

    LOG_FN_EXIT();
    return 0;
}


static int mp4_register_input_proto(void *ctxt, const struct demux_input_proto *is)
{
    struct mp4_parser_t *parser = (struct mp4_parser_t *)ctxt;

    if(is->is_streamed)
    {
        /* Seeks are not possible so set the optimal 
         * settings which will avoid seek */
        SHIM_MP4_TRACK_BYTE_IO_CONTEXT = 0;
        NUM_CHUNKS_TO_LOAD               = 0x7fffffff;
        SHIM_MP4_WINDOW_SIZE             = 0x7fffffff;
        MP4_PARSER_MIN_LEN_FOR_WINDOWING = 0x7fffffff; /*Disable windowing */
        SHIM_PARSER_MP4_TRACKS_PTS_DIFFERENCE_THRESHOLD = 1000000; /*1000 = 1 second*/
        MAX_CHUNK_DURATION                      = (0x7fffffff);
        parser->windowing_disabled       = true;
    }
    else
    {
        /* read 8192 entries of stsz and stco respectively. 
         * For STSZ and STCO it will take up 0x4000*4 = 0x16000 = 90K of buffer 
         * For STSZ and CO64 it will take up 0x2000*4 + 0x2000*8 = 0x24000 = 147K*/
        NUM_CHUNKS_TO_LOAD                  = 0x2000; 

        SHIM_MP4_WINDOW_SIZE                = 0x8000;
        SHIM_MP4_TRACK_BYTE_IO_CONTEXT = 1;
        MP4_PARSER_MIN_LEN_FOR_WINDOWING = (256*1024); /*< 256K */
        SHIM_PARSER_MP4_TRACKS_PTS_DIFFERENCE_THRESHOLD = 3000; /*1000 = 1 second*/
        MAX_CHUNK_DURATION                      = (1100);
    }
    parser->is  = *is;
    return 0;
}

static int mp4_register_output_proto(void *ctxt, const struct demux_output_proto *os)
{
    struct mp4_parser_t *parser = (struct mp4_parser_t *)ctxt;
    parser->os = *os;
    return 0;
}

static int mp4_parser_init(void **ctxt, const char *filename)
{
    struct mp4_parser_t **parser = (struct mp4_parser_t **)ctxt;

    LOG_FN_ENTRY();
    *parser = PARSER_MALLOC(sizeof(struct mp4_parser_t));
    if(!*parser)
    {
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    memset(*parser, 0, sizeof(struct mp4_parser_t));
    memcpy((*parser)->filename, filename, (strlen(filename)));
    LOG_FN_EXIT();
    return 0;
}

static int mp4_parser_shutdown(void **ctxt)
{
    struct mp4_parser_t **p = (struct mp4_parser_t **)ctxt;
    struct mp4_parser_t *parser = *p;
    bool flag = true;    int i = 0;

    LOG_FN_ENTRY();

    for(i = 0; i < parser->num_tracks; i++)
    {
        struct mp4_track_t tr = parser->tracks[i];

        if(tr.ctts.index_sample_num) PARSER_FREE(tr.ctts.index_sample_num);
        if(tr.ctts.ctts_data)        PARSER_FREE(tr.ctts.ctts_data);
        if(tr.sample_info)           PARSER_FREE((struct mp4_sample_info_s *)tr.sample_info);
        if(tr.track_name)            PARSER_FREE(tr.track_name);
        if(tr.stts)                  PARSER_FREE(tr.stts);
        if(tr.stss)                  PARSER_FREE(tr.stss);
        if(tr.ci)                    PARSER_FREE(tr.ci);
        if(tr.ci_64)                 PARSER_FREE(tr.ci_64);
        if(tr.s2c)                   PARSER_FREE(tr.s2c);
        if(tr.sample_size_array)     PARSER_FREE(tr.sample_size_array);

        if(tr.track_type == TRAK_TYP_VIDE && (tr.del_moov_ctxt == true) && (0 != tr.ctxt_handle_moov))
        {
            ip_close_input(PARSER_IP_IS, tr.ctxt_handle_moov, tr.ctxt_user_data_moov);
        }
    }

    if(parser->ctxt_handle_moov && (parser->ctxt_handle_moov != PARSER_IP_FILE_HNDL) && (0 != parser->ctxt_handle_moov))
    {
        ip_close_input(PARSER_IP_IS, parser->ctxt_handle_moov, parser->ctxt_user_data_moov);
    }

    if((true == flag) && (0 != parser->secondary_ctxt_handle) && (PARSER_IP_FILE_HNDL != parser->secondary_ctxt_handle))
    {
        ip_close_input(PARSER_IP_IS, parser->secondary_ctxt_handle, parser->secondary_ctxt_user_data);
    }
    if(parser->tracks)
        PARSER_FREE(parser->tracks);
    if(parser->hdr_info && parser->hdr_info->aud_info)
        PARSER_FREE(parser->hdr_info->aud_info);
    if(parser->hdr_info && parser->hdr_info->vid_info)
        PARSER_FREE(parser->hdr_info->vid_info);
    if(parser->hdr_info && parser->hdr_info->sub_info)
        PARSER_FREE(parser->hdr_info->sub_info);
    if(parser->hdr_info)PARSER_FREE(parser->hdr_info);
    PARSER_FREE(parser);
    LOG_FN_EXIT();
    return 0;
}

static int mp4_select_track(void *ctxt, int track_type, int track_id, int enable_disable)
{
    struct mp4_parser_t *parser = (struct mp4_parser_t *)ctxt;
    int    tr_type = 0;
    struct mp4_track_t *tr = &parser->tracks[0], **sel_track = 0x0;
    int loop = 0;

    LOG_FN_ENTRY();

    if(track_type == TRACK_TYPE_VIDEO)
    {
        tr_type = TRAK_TYP_VIDE;
        sel_track = &parser->sel_vid_track;
    }
    else if(track_type == TRACK_TYPE_AUDIO)
    {
        tr_type = TRAK_TYP_SOUN;
        sel_track = &parser->sel_aud_track;
    }
    else
    {
        LOG_ERROR( "Track type seems to be not valid\n");
        LOG_FN_EXIT();
        return -EINVAL;
    }
    if(enable_disable == TRACK_ENABLE)
    {
        while(loop < parser->num_tracks)
        {
            if((tr[loop].track_id == track_id) && tr[loop].track_type == tr_type)
            {
                LOG_INFO( "Found the track with track id %d [ %s ]\n",
                        tr[loop].track_id, tr[loop].track_name);
                break;
            }
            loop++;
        }

        if(loop >= parser->num_tracks)
        {
            LOG_ERROR( "We could not find the track with the information you have passed\n");
            LOG_FN_EXIT();
            return -EINVAL;
        }
        *sel_track = &tr[loop];
    }
    else
    {
        *sel_track = NULL;
    }
    LOG_FN_EXIT();
    return 0;
}

static int mp4_moov_finished_event(const struct mp4_parser_t *parser)
{
    int i = 0, j = 0;
    int aud_track_num = 0, vid_track_num = 0, sub_track_num = 0;

    LOG_FN_ENTRY();;
    parser->hdr_info->aud_info = PARSER_MALLOC(sizeof(struct media_audio_hdr_info_s)*parser->hdr_info->num_audio_tracks);
    if(!parser->hdr_info->aud_info)
    {
        LOG_ERROR( "Error allocating memory to the audio_buffer\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    memset (parser->hdr_info->aud_info, 0, (sizeof(struct media_audio_hdr_info_s)*parser->hdr_info->num_audio_tracks));

    parser->hdr_info->vid_info = PARSER_MALLOC(sizeof(struct media_video_hdr_info_s)*parser->hdr_info->num_video_tracks);
    if(!parser->hdr_info->vid_info)
    {
        LOG_ERROR( "Error allocating memory to the video_buffer\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    memset (parser->hdr_info->vid_info, 0, (sizeof(struct media_video_hdr_info_s)*parser->hdr_info->num_video_tracks));

    parser->hdr_info->sub_info = PARSER_MALLOC(sizeof(struct media_subtitle_hdr_info_s)*parser->hdr_info->num_subtitle_tracks);
    if(!parser->hdr_info->sub_info)
    {
        LOG_ERROR( "Error allocating memory to the video_buffer\n");
        LOG_FN_EXIT();
        return -ENOMEM;
    }
    memset (parser->hdr_info->sub_info, 0, (sizeof(struct media_subtitle_hdr_info_s)*parser->hdr_info->num_subtitle_tracks));

    parser->hdr_info->media_fourcc = MP4_FOUR_CC;
    parser->hdr_info->duration = parser->duration_secs * 1000;
    for(i = 0; i < parser->num_tracks; i++)
    {
        struct mp4_track_t *tr = &parser->tracks[i];
        if(parser->tracks[i].track_type == TRAK_TYP_SOUN)
        {
            struct media_audio_hdr_info_s *ah = &parser->hdr_info->aud_info[aud_track_num];
            ah->channel_count = tr->u.soun.channel_count;


            if(!((tr->codec_id != 0) && (-1 != tr->codec_id)))
            {
                tr->codec_id = ah->codec_id = decoder_find_codec(tr->codec_tag);
                if(tr->codec_id == 0)
                {
                    LOG_ERROR("decoder_find_codec(%#x) failed", tr->codec_tag);
                    tr->enabled = false;
                }
            }

            switch (tr->codec_id) 
            {
                case AUDIO_CODEC_ID_PCM_S16LE:
                case AUDIO_CODEC_ID_PCM_S16BE:
                    if (tr->u.soun.aud_sample_size == 8)
                    {
                        tr->codec_id = AUDIO_CODEC_ID_PCM_S8;
                    }
                    else if (tr->u.soun.aud_sample_size == 24)
                    {
                        tr->codec_id = tr->codec_id == AUDIO_CODEC_ID_PCM_S16BE ? AUDIO_CODEC_ID_PCM_S24BE : AUDIO_CODEC_ID_PCM_S24LE;
                    }
                    break;
                default:
                    break;
            }

            switch(tr->codec_id)
            {
                case AUDIO_CODEC_ID_PCM_S8:
                        tr->u.soun.aud_sample_size = 8;
                        break;
                case AUDIO_CODEC_ID_PCM_S16BE:
                case AUDIO_CODEC_ID_PCM_S16LE:
                        tr->u.soun.aud_sample_size = 16;
                        break;
                case AUDIO_CODEC_ID_PCM_S24BE:
                case AUDIO_CODEC_ID_PCM_S24LE:                        
                        tr->u.soun.aud_sample_size = 24;
                        break;
                case AUDIO_CODEC_ID_PCM_S32BE:
                case AUDIO_CODEC_ID_PCM_S32LE:
                        tr->u.soun.aud_sample_size = 32;
                        break;
            }

            ah->codec_id = tr->codec_id;
            ah->codec_tag = tr->codec_tag;
            ah->bps = ah->sample_size = tr->u.soun.aud_sample_size;
            ah->track_id = tr->track_id;
            ah->track_name = tr->track_name;
            ah->codec_data = (char *)tr->u.soun.codec_data;
            ah->codec_data_size = tr->u.soun.codec_data_size;
            ah->sample_rate = tr->u.soun.sample_rate;
            memcpy(ah->lang, tr->lang, 4);
            ah->scale = 1000; /*tr->tr_timescale;*/

            aud_track_num++;
        }
        else if(parser->tracks[i].track_type == TRAK_TYP_VIDE)
        {
            double dur_secs = (double)tr->tr_duration/tr->tr_timescale;
            struct media_video_hdr_info_s *vd = &parser->hdr_info->vid_info[vid_track_num];
            if((tr->codec_id != 0) && (-1 != tr->codec_id))
                vd->codec_id = tr->codec_id;
            else
            {
                tr->codec_id = vd->codec_id = decoder_find_codec(tr->codec_tag);
                if(tr->codec_id == 0)
                {
                    LOG_ERROR("decoder_find_codec(%#x) failed", tr->codec_tag);
                    tr->enabled = false;
                }
            }
            vd->codec_tag = tr->codec_tag;
            vd->height = tr->u.vide.height;
            vd->track_id = tr->track_id;
            vd->track_name = tr->track_name;
            vd->width = tr->u.vide.width;
            vd->frame_rate = tr->num_sample_info/dur_secs;

            if(tr->has_avcc_box)
            {
                /*If timing info is not present then add one*/
                uint32_t duration = (uint32_t)((tr->tr_duration * 100.0)/tr->tr_timescale);
                uint32_t num_samples = tr->num_sample_info * 100;
                LOG_ERROR("num_samples : %u, duration_in_sec : %lf", tr->num_sample_info, tr->tr_duration*1.0/tr->tr_timescale);
                LOG_ERROR("time_scale : %u, units_per_tick : %u", num_samples, duration);
                parse_av_config(&tr->u.vide, tr->u.vide.codec_data,  tr->u.vide.codec_data_size, duration, num_samples);
            }

            vd->codec_data = (char *)tr->u.vide.codec_data;
            vd->codec_data_size = tr->u.vide.codec_data_size;
            memcpy(vd->lang, tr->lang, 4);
            vd->scale = 1000; /*tr->tr_timescale;*/
            vid_track_num++;
        }
        else if(parser->tracks[i].track_type == TRAK_TYP_TEXT)
        {
            struct media_subtitle_hdr_info_s *sb = &parser->hdr_info->sub_info[sub_track_num];
            sb->track_id = tr->track_id;
            sb->codec_tag = tr->codec_tag;

            /* IMPORTANT
             * mp4s is used to identify mpeg4 video in asf.
             * in mp4 it is used as subtitles*/
            if(tr->codec_tag != MAKE_ID('m', 'p', '4', 's'))
            {
                sb->codec_id = decoder_find_codec(tr->codec_tag);
                if(tr->codec_id == 0)
                {
                    LOG_ERROR("decoder_find_codec(%#x) failed", tr->codec_tag);
                    tr->enabled = false;
                }
            }
            else
                sb->codec_id = SUBTITLE_CODEC_ID_MP4S;

            sb->codec_data = (char *)tr->u.sub.codec_data;
            sb->codec_data_size = tr->u.sub.codec_data_size;
            memcpy(sb->lang, tr->lang, 4);
            sub_track_num++;
            LOG_INFO("subtitle codec_id : 0x%x\n", sb->codec_id);
        }
        else
        {
            continue;
        }

        tr->current_si = tr->sample_info;
    }

    /*Check and confirm the sample size particularly when the sample size is uniform*/
    {
        long long cur_off = 0;
        long long nxt_off = 0;
        int num_smp = 0;

        if(parser->num_tracks == 1)
        {               
            if(parser->tracks[0].sample_size_const && parser->tracks[0].num_chunk_info > 1)
            {
                struct mp4_track_t *tr = &parser->tracks[0];
                num_smp = num_samples_in_chunk(&parser->tracks[0], 0);
                parser->tracks[0].sample_size_const = (get_chunk_offset(tr, 1) - get_chunk_offset(tr, 0))/num_smp;
            }
        }
        else
        {
            for( i = 0; i < parser->num_tracks; i++)
            {
                num_smp = num_samples_in_chunk(&parser->tracks[i], 0);
                if(parser->tracks[i].sample_size_const && parser->tracks[i].num_sample_info > 1)
                {
                cur_off = get_chunk_offset(&parser->tracks[i], 0);
                nxt_off = get_chunk_offset(&parser->tracks[i], 1);

                    for(j = 0; j < parser->num_tracks; j++)
                    {
                        bool flag = false;
                        int start = 0, half, end = parser->tracks[j].num_chunk_info;
                        struct mp4_track_t *tr = &parser->tracks[j];

                        if(j == i)
                        {
                            continue;
                        }
                        do
                        {
                            half = start + (end - start)/2;
                        if(((get_chunk_offset(tr, half) > cur_off) && (get_chunk_offset(tr, half) < nxt_off)) ||
                                    (half == end + 1) || (start == half))
                            {
                            if((get_chunk_offset(tr, half) > cur_off) && (get_chunk_offset(tr, half) < nxt_off))
                                {
                                nxt_off = get_chunk_offset(tr, half);
                                    end = half; /*attempting to scale down further */
                                }
                                else /*the only reason we are here is because of half=start*/
                                {
                                    flag = true;
                                    break;
                                }
                                /*we found a first instance, we try to look back
                                 * further for there can be more than once such
                                 * occurence.
                                 */
                            }
                        else if(get_chunk_offset(tr, half) < cur_off)
                            {
                                start = half;
                            }
                            else
                            {
                                end = half;
                            }
                        }
                        while(flag == false);
                        parser->tracks[i].sample_size_const = (nxt_off - cur_off)/num_smp;
                        LOG_INFO( "Making the sample size of track %d to be %d\n",
                                parser->tracks[i].track_id,
                                parser->tracks[i].sample_size_const);

                    }
                }
            }
        }
    }

    LOG_FN_EXIT();
    return 0;
}

static bool mp4_get_media_hdr(const void *ctxt, struct media_hdr_info_s *out_hdr)
{
    const struct mp4_parser_t *parser = (struct mp4_parser_t *)ctxt;
    if(parser->moov_finished)
    {
        *out_hdr = *(parser->hdr_info);
        return true; /*true*/
    }
    return false; /*false*/
}

int which_chunk_f(const struct mp4_track_t *tr, unsigned long current_si)
{
    bool flag = false;
    int sample_index = (MP4_SAMPLE_INDEX(tr, current_si));
    int s2c_offset = 0;
    int chunk_index = 0;
    /*Do a binary search in s2c to get the chunk info*/
    int start = 0, end = tr->num_s2c, half;
    do
    {
        half = start + ((end - start)/2);
        if((tr->s2c[half].samples_so_far <= sample_index) &&
                ((half + 1 == end) || (tr->s2c[half + 1].samples_so_far > sample_index)))
        {
            flag = true;
            break;
        }
        else if(tr->s2c[half].samples_so_far > sample_index)
        {
            end = half;
        }
        else
        {
            start = half;
        }
    }
    while(flag == false);
    s2c_offset = sample_index - tr->s2c[half].samples_so_far;

    /*float problem*/
    if(tr->s2c[half].samples_per_chunk == 0)
    {
        chunk_index = tr->s2c[half].first_chunk ;
    }
    else
        chunk_index = (tr->s2c[half].first_chunk - 1) + (s2c_offset/tr->s2c[half].samples_per_chunk);
    return chunk_index;
}

int num_samples_in_chunk(const struct mp4_track_t *tr, int chunk_index)
{
    bool flag = false;
    int start = 0, half = 0, end = tr->num_s2c;
    chunk_index = chunk_index + 1; /*Because what we strore is the absolute chunk number*/

    if(0 == end)
    {
        return 0;
    }
    do
    {
        half = start + ((end - start)/2);
        if((tr->s2c[half].first_chunk <= chunk_index) && (((half + 1 == end) || tr->s2c[half + 1].first_chunk > chunk_index)))
        {
            flag = true;
            break;
        }
        else if(tr->s2c[half].first_chunk > chunk_index)
        {
            end = half;
        }
        else
        {
            start = half;
        }
    }
    while(false == flag);
    return tr->s2c[half].samples_per_chunk;
}

bool is_rap(const struct mp4_track_t *tr, unsigned long current_si)
{
    bool flag = false;
    int sample_index = (MP4_SAMPLE_INDEX(tr, current_si));
    int start = 0, end = tr->num_stss_entries, half;
    sample_index += 1; /*Because what's stored in stss is absolute number*/
    LOG_FN_ENTRY();

    if (!tr->stss)
    {
        LOG_FN_EXIT();

        /*If there is no STSS that means all the frames are keyframes*/
        return true;
    }

    do
    {
        half = start + ((end - start)/2);
        if((tr->stss[half] == sample_index) || (start == half))
        {
            if(tr->stss[half] == sample_index)
            {
                flag = true;
            }
            break;
        }
        else if(tr->stss[half] > sample_index)
        {
            end = half;
        }
        else
        {
            start = half;
        }
    }
    while(flag == false);
    LOG_FN_EXIT();
    return flag;
}

/*FIXME: How do we return an invalid pts-- 0 is valid... -1 is invalid.. pts -- int?? */
unsigned int get_ctts_duration(const struct mp4_track_t *tr)
{    
    unsigned int pts = 0;
    unsigned long si_index = (MP4_SAMPLE_INDEX(tr, tr->current_si));
    struct ctts_window_s  *ctts  = (struct ctts_window_s *)&(tr->ctts);
    int tmp = ctts->current_window_loaded;
    unsigned long first_sample = 0, last_sample = 0;
    struct mp4_parser_t *parser = tr->parser;

    LOG_FN_ENTRY();
    if(!ctts->index_sample_num)
    {
        LOG_FN_EXIT();
        return 0;
    }

    if (tmp)
    {
        first_sample = ctts->index_sample_num[tmp-1];
    }

    last_sample = ctts->index_sample_num[tmp];


    if((si_index >= first_sample) && (si_index < last_sample))
    {
sample_this_index:
        LOG_INFO( "si_index = %lu, sample = %lu\n", si_index, ctts->current_sample);
        LOG_INFO( "window = %lu, first_sample = %lu, last_sample = %lu\n", tmp, first_sample, last_sample);
        LOG_INFO( "SAMPLE IN WINDOW \n");
        /*Check if its within the reach*/
        if((si_index >= ctts->current_sample) && (si_index < (ctts->current_sample + ctts->sample_count)))
        {
            LOG_INFO( "SAMPLE IN RANGE \n");
            pts = ctts->ctts_data[ctts->current_offset].duration;
        }
        else if(si_index > (ctts->current_sample + ctts->sample_count))
        {
            int i;
            LOG_INFO( "SAMPLE NOT IN RANGE %d, %d, %d>>>\n", si_index, ctts->current_sample, ctts->sample_count);
            ctts->current_sample += ctts->sample_count;
            ctts->current_offset++;
            ctts->sample_count = ctts->ctts_data[ctts->current_offset].count;

            for(i = ctts->current_offset; i < ctts->num_ctts_entries; i++)
            {
                if((si_index >= ctts->current_sample) && (si_index < (ctts->current_sample + ctts->sample_count)))
                {
                    pts = ctts->ctts_data[ctts->current_offset].duration;
                }
                else
                {
                    ctts->current_sample += ctts->sample_count;
                    ctts->current_offset++;
                    ctts->sample_count = ctts->ctts_data[ctts->current_offset].count;
                }
            }
        }
        else
        {
            int i;
            LOG_INFO( "SAMPLE NOT IN RANGE <<<\n");
            ctts->current_sample += ctts->sample_count;
            ctts->current_offset++;
            ctts->sample_count = ctts->ctts_data[ctts->current_offset].count;

            for(i = ctts->current_offset; i >=  0; i--)
            {
                if((si_index >= ctts->current_sample) && (si_index < (ctts->current_sample + ctts->sample_count)))
                {
                    pts = ctts->ctts_data[ctts->current_offset].duration;
                }
                else
                {

                    ctts->current_offset--;
                    ctts->sample_count = ctts->ctts_data[ctts->current_offset].count;
                    ctts->current_sample -= ctts->sample_count;
                }
            }
        }
        ctts->current_sample++;
        ctts->sample_count--;
        if(0 == ctts->sample_count)
        {
            ctts->current_offset++;
            ctts->sample_count = ctts->ctts_data[ctts->current_offset].count;
        }
    }
    else if(si_index >= last_sample)
    {
        int i = 0;
        unsigned long wndw_num_ctts_entries = (SHIM_MP4_WINDOW_SIZE /(sizeof(struct ctts_data_s))) ;
        first_sample = 0;

        /*get the window...*/
        for (i = tmp; i < ctts->num_of_index_entries;  i++)
        {
            if (i)
            {
                first_sample = ctts->index_sample_num[i-1];
            }
            last_sample = ctts->index_sample_num[i];

            if((si_index >= first_sample) && (si_index < last_sample))
            {
                /*found the window*/
                tmp = i;
                break;
            }
        }

        LOG_INFO( "Window Reload (%d)>>>>> \n", tmp);
        (ip_seek(PARSER_IP_IS, PARSER_IP_FILE_HNDL, (int64_t)(ctts->ctts_offset + SHIM_MP4_WINDOW_SIZE*tmp), SEEK_SET));
        for(i = 0; ((i + (wndw_num_ctts_entries * tmp)) < ctts->entries) && (i < wndw_num_ctts_entries); i++)
        {
            unsigned int sample_count   = (unsigned int) (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
            int          duration       = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
            ctts->ctts_data[i].count    = sample_count;
            ctts->ctts_data[i].duration = duration;
        }

        ctts->num_ctts_entries      = i;
        ctts->current_window_loaded = tmp;
        ctts->current_sample        = first_sample;
        ctts->sample_count          = ctts->ctts_data[0].count;
        ctts->current_offset        = 0;

        /*go back and look for the current sample*/
        GOTO sample_this_index;
    }
    else if(si_index < first_sample)
    {
        int i = 0;
        unsigned long wndw_num_ctts_entries = (SHIM_MP4_WINDOW_SIZE /(sizeof(struct ctts_data_s))) ;
        first_sample = 0;

        /*Load the windows, page fault*/

        /*get the window...*/
        for (i = 0; i < tmp;  i++)
        {
            if (i)
            {
                first_sample = ctts->index_sample_num[i-1];
            }
            last_sample = ctts->index_sample_num[i];

            if((si_index >= first_sample) && (si_index < last_sample))
            {
                /*found the window*/
                tmp = i;
                break;
            }

        }

        LOG_ERROR( "Window Reload (%d) <<<<< \n", tmp);
        /*read the entries to the ctts window*/
        (ip_seek(PARSER_IP_IS, PARSER_IP_FILE_HNDL, (int64_t)(ctts->ctts_offset + SHIM_MP4_WINDOW_SIZE*tmp), SEEK_SET));
        for(i = 0; ((i + (wndw_num_ctts_entries * tmp)) < ctts->entries) && (i < wndw_num_ctts_entries); i++)
        {
            unsigned int sample_count   = (unsigned int) (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
            int          duration       = (PARSER_GET_BE32(PARSER_IP_IS, PARSER_IP_FILE_HNDL));
            ctts->ctts_data[i].count    = sample_count;
            ctts->ctts_data[i].duration = duration;
        }
        ctts->num_ctts_entries      = i;
        ctts->current_window_loaded = tmp;
        ctts->current_sample        = first_sample;
        ctts->sample_count          = ctts->ctts_data[0].count;
        ctts->current_offset        = 0;

        GOTO sample_this_index;
    }

    LOG_FN_EXIT();
    return pts + ctts->dts_shift;
}

/*dts value should be in milli seconds*/
int64_t sample_pts(const struct mp4_track_t *tr, int64_t dts)
{
    unsigned int pts = get_ctts_duration(tr);
    /*convert the pts to milli second  scale*/
    pts = (unsigned int)((pts * 1000)/tr->tr_timescale);
    return (pts+dts);
}


int64_t sample_dts(const struct mp4_track_t *tr,  unsigned long current_si)
{
    int sample_index = (MP4_SAMPLE_INDEX(tr, current_si));
    int start = 0, end = tr->num_stts_entries, half;
    int stts_offset = 0;
    unsigned int dts = 0;
    bool flag = false;
    do
    {
        half = start + ((end - start)/2);
        if((tr->stts[half].samples_so_far <= sample_index) &&
            (((half + 1 == end) || tr->stts[half + 1].samples_so_far > sample_index)))
        {
            flag = true;
            break;
        }
        else if(tr->stts[half].samples_so_far > sample_index)
        {
            end = half;
        }
        else
        {
            start = half;
        }
    }
    while(false == flag);
    stts_offset = sample_index - tr->stts[half].samples_so_far;
    dts = tr->stts[half].start_dur + (stts_offset * tr->stts[half].sample_dur);

    /*Convert the scale to milli seconds*/
    dts = (unsigned int)(((unsigned long long)dts * 1000)/tr->tr_timescale);
    return dts;
}

int sample_offset_within_chunk(const struct mp4_track_t *tr, unsigned long si)
{
    unsigned long current_si = tr->current_si;
    int nsic = num_samples_in_chunk(tr, tr->current_chunk);
    int sample_index = (MP4_SAMPLE_INDEX(tr, current_si));
    int nssf = nsic - tr->num_samples_pending; /*Num samples so far in this chunk*/
    int offset = 0;
    if(!tr->sample_size_const)
    {
        while(nssf > 0)
        {
            int sample_size = (MP4_GET_SAMPLE_SIZE(tr, (sample_index - nssf)));
            offset += sample_size;
            nssf--;
        }
    }
    else
    {
        offset = nssf*tr->sample_size_const;
    }

    return offset;
}

int calc_num_samples_pending(struct mp4_track_t * const tr, unsigned long si)
{
    unsigned long samplei = si;
    int num_samples_this_chunk;
    int ns_so_far = 0;

    tr->current_chunk = which_chunk_f(tr, samplei);
    if(tr->num_chunk_info == 1)
    {
        ns_so_far = (samplei - tr->sample_info)/4;
    }
    else
    {
        while((samplei >= tr->sample_info) && (which_chunk_f(tr, samplei) == tr->current_chunk))
        {
            ns_so_far++;
            samplei -= 4;
        }
        ns_so_far -= 1; /*We have moved to the previous chunk in the above loop*/
    }
    num_samples_this_chunk     = num_samples_in_chunk(tr, tr->current_chunk);
    tr->num_samples_this_chunk = num_samples_this_chunk;
    tr->num_samples_pending    = num_samples_this_chunk - ns_so_far;
    return 0;
}

static int mp4_seek(void *ctxt, int milli_sec_seek, int track)
{
    struct mp4_parser_t *parser = (struct mp4_parser_t *)ctxt;
    int    start = 0, end = 0;
    struct mp4_track_t *tr = 0x0, *selected_track = NULL;
    unsigned long si[32] = { 0 }, selected_si = 0;
    int64_t selected_chunk_offset = 0;
    unsigned long long calc_pts = 0x0;
    int64_t result_offset = 0, least_off = 0;
    int interleaved = true;
    int num_chunks = parser->tracks[0].num_chunk_info;
    int tmp = 0;

    LOG_FN_ENTRY();

    if((milli_sec_seek > (1000 * parser->duration_secs)) || (milli_sec_seek < 0))
    {
        LOG_ERROR( "milli_sec_seek(%d) no in range , should be between 0 and total duration(%d)\n",
                    milli_sec_seek/1000, parser->duration_secs);
        /*less than 0, seek to 0. greater than duration seek to last.*/
        if (milli_sec_seek < 0)
        {
            milli_sec_seek = 0;
        }
        else
        {
            LOG_FN_EXIT();
            return -EINVAL;

        }
    }
    calc_pts = milli_sec_seek;
    while(tmp < parser->num_tracks)
    {
        tr = &parser->tracks[tmp];
        start = 0;
        end   = tr->num_sample_info;
        si[tmp] = 0x0;
        if (milli_sec_seek)
        {
            while(1)
            {
                int offset = (start + end)/2;
                int dts_sample = sample_dts(tr,
                        tr->sample_info?(unsigned long) &(((struct mp4_sample_info_s *)tr->sample_info)[offset])
                        :offset*4);
                if((dts_sample == calc_pts) || (start == offset) || (end == offset))
                {
                    if(dts_sample == calc_pts)
                        start = end = offset;
                    si[tmp] = tr->current_si = tr->sample_info?(unsigned long) &(((struct mp4_sample_info_s *)tr->sample_info)[offset])
                        :offset*4;
                    calc_num_samples_pending(tr, si[tmp]);
                    break;
                }
                else if(calc_pts > dts_sample)
                {
                    start = offset;
                }
                else if(calc_pts < dts_sample)
                {
                    end = offset;
                }
            }
        }
        else /*seek to 0*/
        {
            /*force offset to 0*/
            start = end = 0;
            si[tmp] = tr->current_si = tr->sample_info?(unsigned long) &(((struct mp4_sample_info_s *)tr->sample_info)[0]) :0;
            calc_num_samples_pending(tr, si[tmp]);
        }

        if((start < 0 || start > tr->num_sample_info) && (end < 0 || end > tr->num_sample_info))
        {
            LOG_ERROR( "start (%d) or end (%d) is not in range ( 0 - %d)\n", start, end, tr->num_sample_info);
            LOG_FN_EXIT();
            return -EFAULT;
        }
        if(start != end)
        {
            LOG_WARN( "start (%d) and end (%d) should be equal\n", start, end);
        }
  
        if(num_chunks != tr->num_chunk_info)interleaved = false;
        LOG_INFO(
                "%d: track_id = %d, chunk_offset = %lli, offset_within = %d, dts = %#x, num_samples_pending = %d\n",
                tmp,
                tr->track_id,
                get_chunk_offset(tr, which_chunk_f(tr, si[tmp])),
                sample_offset_within_chunk(tr, si[tmp]),
                sample_dts(tr, si[tmp]),
                tr->num_samples_pending);
        tmp++;
    }

    if(!selected_track)
    {
        tr = &parser->tracks[0];
        /*We have only audio, no video tracks found*/
        selected_track = tr; /*Select the first track as the reference*/
        selected_si = selected_track->current_si;
        selected_chunk_offset = get_chunk_offset(tr, which_chunk_f(tr, selected_si));
        calc_num_samples_pending(selected_track, selected_si);
    }
    if(interleaved)
    {
        int l = 0;
        least_off = 0;
        while(l < parser->num_tracks)
        {
            tr = &parser->tracks[l];

            if((tr != selected_track) &&
                    ((get_chunk_offset(tr, which_chunk_f(tr, si[l])) < selected_chunk_offset) ||
                     (tr->num_samples_pending != num_samples_in_chunk(tr, tr->current_chunk))))
            {
                unsigned long s = si[l];
                int ns_so_far = num_samples_in_chunk(tr, tr->current_chunk) - tr->num_samples_pending;
                /*Make the sample to be the first sample in the chunk*/
                while(ns_so_far > 0)
                {
                    s -= 4;
                    ns_so_far--;
                }
                /*Move chunkwise if the offset is lesser than the selected one*/
                while(get_chunk_offset(tr, tr->current_chunk) < selected_chunk_offset)
                {
                    s+= (num_samples_in_chunk(tr, tr->current_chunk)*4);
                    tr->current_chunk++;
                }
                si[l] = s;
                tr->current_si = si[l];
                tr->current_chunk = which_chunk_f(tr, s);
                tr->num_samples_pending = num_samples_in_chunk(tr, tr->current_chunk);
                
            }
            LOG_INFO(
                    "%d: track_id = %d, chunk_offset = %lli, offset_within = %d, dts = %#x\n",
                    l, tr->track_id,
                    get_chunk_offset(tr, which_chunk_f(tr, si[l])),
                    sample_offset_within_chunk(tr, si[l]),
                    sample_dts(tr, si[l]));
            l++;
        }
    }
    else
    {
        int l = 0;
        while(l < parser->num_tracks)
        {
            tr = &parser->tracks[l];
            if((tr != selected_track) && (sample_dts(tr, tr->current_si) < sample_dts(selected_track, selected_si)))
            {
                int sel_dts = sample_dts(selected_track, selected_si);
                while(sample_dts(tr, tr->current_si) < sel_dts)tr->current_si += 4;
                calc_num_samples_pending(tr, tr->current_si);
            }
            LOG_INFO(
                    "%d: track_id = %d, chunk_offset = %lli, offset_within = %d, dts = %#x, is_key_track = %d\n",
                    l, tr->track_id,
                    get_chunk_offset(tr, which_chunk_f(tr, tr->current_si)),
                    sample_offset_within_chunk(tr, tr->current_si),
                    sample_dts(tr, tr->current_si),
                    tr == selected_track);
            l++;
        }
    }

    /*Seek to the obtained byte offset*/
    result_offset = sample_offset_within_chunk(selected_track, selected_si) + selected_chunk_offset;
    LOG_INFO( "calc_pts = %#x, obtained_pts = %#x, result_offset = %d\n",
            milli_sec_seek,
            sample_dts(selected_track, selected_si), result_offset);
    parser->cur_track = selected_track;

    if((ip_seek(PARSER_IP_IS, PARSER_IP_FILE_HNDL, (int64_t)result_offset, SEEK_SET) != -1))
    {
        tr = selected_track;
        parser->data_size = selected_track->sample_size_const?selected_track->sample_size_const:
            (MP4_GET_SAMPLE_SIZE(tr, (MP4_SAMPLE_INDEX(tr, selected_track->current_si))));
        selected_track->current_si = selected_si;
        parser->hdr_status = MP4_HDR_SEEKED;
        parser->media_data_read = (int64_t)result_offset;
        calc_num_samples_pending(selected_track, selected_track->current_si);
        LOG_INFO( "selecting tr %d as the key track - num samples pending = %d, current_si = %p\n",
                selected_track->track_id, selected_track->num_samples_pending,
                selected_track->current_si);
    }

    LOG_FN_EXIT();
    return 0;
}


static int mp4_get_chunk_info(int p_ctxt, enum which_chunk wc,
        struct parser_chunk_info *chunk_info)
{
    struct mp4_parser_t *parser = (struct mp4_parser_t *)p_ctxt;
    struct mp4_track_t  *cur_track = NULL;
    int i = 0;

    LOG_FN_ENTRY();

    if (!parser->moov_finished)
    {
        /* We don't use chunk info to parse. Hence set
         * the necessary flag.*/
        chunk_info->dont_read_flag = true;
        chunk_info->chunk_size = 0;
        chunk_info->chunk_offset = 0;
        LOG_FN_EXIT();
        return 0;
    }

    /*moov not finished*/
    if(parser->hdr_status == MP4_HDR_SEEKED)
    {
        chunk_info->dont_read_flag = true;
        parser->chunk_offset = chunk_info->chunk_offset = parser->media_data_read;
        parser->chunk_size = chunk_info->chunk_size   = parser->data_size;
        parser->hdr_status = 0;
        LOG_FN_EXIT();
        return 0;
    }

    if(parser->num_tracks <= 0)
    {
        LOG_ERROR( "No tracks to play\n");
        LOG_FN_EXIT();
        return -EINVAL;
    }

loop_again:
    /*moov finished ...now for the data...*/
    cur_track = parser->cur_track;
    if (cur_track->enabled == false)
    {
        struct mp4_track_t *track = NULL;
        for(track = &parser->tracks[0]; track < &parser->tracks[parser->num_tracks - 1]; track++)
        {
            if (track == cur_track)
            {
                continue;
            }
            if((track->enabled == true) && (track->current_chunk < track->num_chunk_info))
            {
                parser->cur_track = cur_track = track;
                break;
            }
        }
    }

    LOG_INFO( "cur_track->enabled = %d\n",cur_track->enabled);
    do
    {
        LOG_INFO( "cur_track->num_samples_pending = %d\n", cur_track->num_samples_pending);
        if(cur_track->num_samples_pending  < 0)
        {
            LOG_ERROR("no samples pending");
            LOG_FN_EXIT();
            return -1;
        }

        if(!cur_track->num_samples_pending)
        {
            struct mp4_track_t *tr = NULL/*,  *tmp = NULL*/;
            if (cur_track->current_chunk < (cur_track->num_chunk_info))
            {
                cur_track->current_chunk++;

                if(cur_track->current_chunk >= cur_track->num_chunk_info)
                {
                    for(tr = &parser->tracks[0]; tr <= &parser->tracks[parser->num_tracks - 1] ; tr++)
                    {
                        if(tr == cur_track)
                        {
                            continue;
                        }

                        if(tr->enabled == true && (tr->current_chunk < tr->num_chunk_info))
                        {
                            parser->cur_track = cur_track  = tr;
                            GOTO loop_again;
                        }
                    }
                }
                else
                {
                    /*Update the samples count and pending samples count*/                    
                    cur_track->num_samples_this_chunk = num_samples_in_chunk(cur_track, cur_track->current_chunk);
                    cur_track->num_samples_pending = cur_track->num_samples_this_chunk; 
                    cur_track->chunk_duration = estimate_chunk_duration(cur_track);


                    if((cur_track->current_chunk < cur_track->num_chunk_info) && !cur_track->num_samples_pending)
                    {
                        /*There can be a empty chunk - means chunk with 0 samples*/
                        GOTO loop_again;
                    }
                }
            }
        }
        for(i = 0; i < parser->num_tracks; i++)
        {
            int cur_dts = sample_dts(cur_track, cur_track->current_si);

            if((parser->tracks[i].enabled == true) && (cur_track != &parser->tracks[i]) &&
                    (((parser->tracks[i].current_si - parser->tracks[i].sample_info)/4) <
                     parser->tracks[i].num_sample_info))
            {

                int this_dts = sample_dts(&parser->tracks[i], parser->tracks[i].current_si);

                if(((abs(cur_dts - this_dts) > SHIM_PARSER_MP4_TRACKS_PTS_DIFFERENCE_THRESHOLD) && (this_dts < cur_dts)))
                {
                    LOG_INFO( "Switching tracks for greater than THRESHOLD  off=[%lli],cur_off=[%lli]\n",
                            get_chunk_offset(&parser->tracks[i], parser->tracks[i].current_chunk),
                            get_chunk_offset(cur_track, cur_track->current_chunk));
                    cur_track = parser->cur_track = &parser->tracks[i];
                }
                else if((cur_track->codec_id & AUDIO_CODEC_ID_PCM) != AUDIO_CODEC_ID_PCM)
                {
                    long long offset_diff = get_chunk_offset(&parser->tracks[i], parser->tracks[i].current_chunk) - get_chunk_offset(cur_track, cur_track->current_chunk);

                    if (((parser->non_interleaved == false) && (parser->cur_track->chunk_duration < MAX_CHUNK_DURATION))
                            && ((abs(cur_dts - this_dts) <= SHIM_PARSER_MP4_TRACKS_PTS_DIFFERENCE_THRESHOLD))
                            && (offset_diff < 0))
                    {
                        LOG_INFO( "Switching lesser newOoffset=[%lli],currOffset=[%lli] %d, %d\n",
                                get_chunk_offset(&parser->tracks[i], parser->tracks[i].current_chunk),
                                get_chunk_offset(cur_track, cur_track->current_chunk),
                                cur_track->num_samples_this_chunk,
                                cur_track->track_type == TRAK_TYP_VIDE);

                        cur_track = parser->cur_track = &parser->tracks[i];
                    }
                }
            }
        }
    }
    while(0);

    LOG_INFO( "Cur_track = [%d], count = [%d]\n", cur_track->track_id,
            cur_track->current_chunk);
    if(((cur_track->current_si - cur_track->sample_info)/4) < cur_track->num_sample_info)
    {
        chunk_info->dont_read_flag = true;
        if((cur_track->codec_id & AUDIO_CODEC_ID_PCM) == AUDIO_CODEC_ID_PCM)
        {
            /*PCM usually has very less sample size,
             * so its efficient if we club many samples
             * together as a single sample
             */
            if(cur_track->sample_size_const)
            {
                cur_track->opt_num_samples = (4096/cur_track->sample_size_const);
                if(cur_track->num_samples_pending < cur_track->opt_num_samples)
                {
                    cur_track->opt_num_samples = cur_track->num_samples_pending;
                }

                chunk_info->chunk_size = cur_track->opt_num_samples * cur_track->sample_size_const;
                parser->chunk_size = chunk_info->chunk_size;

                chunk_info->chunk_offset = get_chunk_offset(cur_track, cur_track->current_chunk) +
                    sample_offset_within_chunk(cur_track, cur_track->current_si);
                parser->chunk_offset = chunk_info->chunk_offset;
            }
        }
        else
        {
            struct mp4_track_t *tr = cur_track;
            parser->chunk_size = chunk_info->chunk_size   = cur_track->sample_size_const?
                cur_track->sample_size_const:
                (MP4_GET_SAMPLE_SIZE(tr, (MP4_SAMPLE_INDEX(tr, cur_track->current_si))));
            parser->chunk_offset = chunk_info->chunk_offset = get_chunk_offset(cur_track, cur_track->current_chunk) +
                sample_offset_within_chunk(cur_track, cur_track->current_si);

        }

    }
    else
    {
        chunk_info->chunk_size = 0;
        chunk_info->chunk_offset = parser->media_data_read;
        LOG_INFO( "There are no more samples\n");
        LOG_FN_EXIT();
        return AVERROR_EOF;
    }

    LOG_INFO( "chunk_size = %lld, chunk_offset = %lld, chunk_type = %s\n",
            chunk_info->chunk_size, chunk_info->chunk_offset,
            (chunk_info->chunk_type == CHUNK_TYPE_AUDIO)?"AUDIO":"VIDEO");
    LOG_FN_EXIT();
    return 0;
}



static int mp4_probe(const char *data, int len)
{
    int retValue = 0;
    unsigned int tag;
    tag = shim_get_le32((unsigned char*)(data + 4));
    switch(tag)
    {
        case MAKE_ID('f','t','y','p'):
        case MAKE_ID('m','o','o','v'):
        case MAKE_ID('m','d','a','t'):
        case MAKE_ID('f','r','e','e'):
        case MAKE_ID('s','k','i','p'):
        case MAKE_ID('w','i','d','e'):
        case MAKE_ID('m','f','r','a'):
        case MAKE_ID('p','d','i','n'):
        case MAKE_ID('m','o','o','f'):
        case MAKE_ID('m','e','t','a'):
            break;
        default:
            retValue= 1;
            break;
    }
    /*Stubbing it, implement later*/
    return retValue;
}

static bool parser_check_non_interleaved(const struct mp4_parser_t *parser)
{
    struct mp4_track_t *tr  = NULL;
    struct mp4_track_t *tr2 = NULL;
    bool   non_interleaved  = false;

    LOG_FN_ENTRY();

    if(parser->num_tracks != 0)
    { 
        for (tr = &parser->tracks[0]; (NULL != tr) && (tr <= &parser->tracks[parser->num_tracks - 1]); tr++)
        {
            if(NULL == tr)
            {
                LOG_ERROR("this should never happen!!!! skipping this track");
                continue;
            }
            if (tr->enabled == false)
            {
                continue;
            }

            for (tr2 = tr+1; tr2 <= &parser->tracks[parser->num_tracks - 1]; tr2++)
            {
                if (tr2->enabled == false)
                {
                    continue;
                }

                /* if the track's first chunk is placed after the mid of any of other track
                 * then this file would be considered a non interleaved*/
                if ((get_chunk_offset(tr, (tr->num_chunk_info/2)) <= get_chunk_offset(tr2, 0)) || (get_chunk_offset(tr2,(tr2->num_chunk_info/2)) <= get_chunk_offset(tr, 0)))
                {
                    LOG_INFO( "Non interleaved\n");
                    non_interleaved = true;
                    break;
                }
            }
        }
    }

    LOG_FN_EXIT();
    return non_interleaved;
}

static int mp4_demux(const void *ctxt, const unsigned char *data, int data_len)
{
    uint64_t    len_box     = 0;
    int         box_type    = 0;
    int         rc          = 0;
    struct mp4_parser_t *parser = (struct mp4_parser_t *)ctxt;

    LOG_FN_ENTRY();

    /*check if we have parsed moov. Nothing can happen with out moov*/
    if(!parser->moov_finished)
    {
    	// seek to 0 
		ip_seek(PARSER_IP_IS, PARSER_IP_FILE_HNDL, (long long)0, SEEK_SET);
        bool moov_found = false;
        do
        {

            /*skip till the box type is not moov.*/
            if (mp4_get_box_header(parser, &len_box, &box_type))
            {
                LOG_ERROR( "Error in reading a box header\n");
                LOG_FN_EXIT();
                return -EINVAL;

            }

            parser->chunk_offset = ip_ftell(PARSER_IP_IS, PARSER_IP_FILE_HNDL);
            if (!len_box)
            {
                LOG_INFO( " Box = %08x, is empty\n", box_type);
                /* Over riding the original box to empty box.*/
                box_type = BOX_TYPE_EMPTY;
            }

            switch (box_type)
            {
                case BOX_TYPE_MOOV:
                    {
                        moov_found = true;
                        break;
                    }
                case BOX_TYPE_MDAT:
                    {
                        LOG_INFO( " MDAT before moov box -- %d\n", box_type);
                    }
                    /* FALLTHRU */
                default:
                    {
                        LOG_INFO( " Looking for moov and found  box -- %d\n", box_type);
                        if (ip_skip(PARSER_IP_IS, PARSER_IP_FILE_HNDL, len_box) != (parser->chunk_offset + len_box))
                        {
                            LOG_ERROR( "Error in skipping to the next box\n");
                            LOG_FN_EXIT();
                            return -EINVAL;
                        }
                        parser->chunk_offset += len_box;
                        continue;
                    }

            }

            if (true == moov_found)
            {
                break;
            }
        }
        while(moov_found == false);

        /*moov box found, parse it*/
        if(!parser->hdr_info)
        {
            parser->hdr_info = PARSER_MALLOC(sizeof(struct media_hdr_info_s));
            if(!parser->hdr_info)
            {
                LOG_ERROR( "Error allocating memory for hdr_info\n");
                LOG_FN_EXIT();
                return -ENOMEM;
            }
            memset(parser->hdr_info, 0, sizeof(struct media_hdr_info_s));
            /*FIXME: media_hdr... info update? */
            /* parser->hdr_info->media_hdr_start = ;
             *  parser->hdr_info->media_hdr_size  = len_box;
             */
        }
        /*parse moov*/
        if (parse_moov_box(parser, len_box))
        {
            LOG_ERROR( "Failed to parse the moov box\n");
            LOG_FN_EXIT();
            rc =  -EINVAL;

            goto FREEUP_MEMORY_ON_FAILURE;

        }

        rc = mp4_moov_finished_event(parser);
        if(rc == -1)
        {
            LOG_ERROR( "mp4_moov_finished_event failed\n");
            LOG_FN_EXIT();
            goto FREEUP_MEMORY_ON_FAILURE;
        }
        parser->moov_finished = 1;
        if(parser->num_tracks > 0)
        {
            int i;
            long long offset = get_chunk_offset(&parser->tracks[0], 0);
            struct mp4_track_t      *first_track;

            first_track = &parser->tracks[0];
            for(i = 0; i < parser->num_tracks; i++)
            {
                parser->cur_track = &parser->tracks[i];
                parser->cur_track->num_samples_pending =  num_samples_in_chunk(parser->cur_track, parser->cur_track->current_chunk);
                parser->cur_track->num_samples_this_chunk = parser->cur_track->num_samples_pending;                
                
                parser->cur_track->chunk_duration = estimate_chunk_duration(parser->cur_track);
                /*The First track used be the one with minimum offset*/
                if(offset > get_chunk_offset(parser->cur_track, 0))
                {
                    offset = get_chunk_offset(parser->cur_track, 0);
                    first_track = parser->cur_track;
                }
            }

            parser->cur_track = first_track;
        }

        parser->media_data_read =  parser->chunk_offset;

        /*Check if the file is interleaved.
         * This is a very hard task. There can be seemingly interleaved but
         * with long video and audio runs. Such detection is normally hard to detect.
         * The idea here is if the runs are such that 1/Nth file is non interleaved we
         * declare so. where n=2,4.
         */
        parser->non_interleaved =  parser_check_non_interleaved(parser);

        parser->secondary_ctxt_handle   = parser->secondary_ctxt_user_data  = PARSER_IP_FILE_HNDL;
        /*if non interleaved -- open a new context  ... per track again*/
        if(SHIM_MP4_TRACK_BYTE_IO_CONTEXT)
        {
            struct mp4_track_t *tr  = NULL;

            int  ctxt_handle_mdat = 0;
            int  ctxt_user_data_mdat = 0;
#if 0            
            /* Create One new connection which could be shared between
             * all others tracks expect video */
            if (ip_dup_input(PARSER_IP_IS, parser->filename, (&ctxt_handle_mdat), (&ctxt_user_data_mdat)))
            {
                LOG_ERROR( "Error duplicating moov for the track, use the main byteIO context\n");
                /*Failed to create a new connection, we'll use the main handle :) */
                ctxt_handle_mdat = ctxt_user_data_mdat = PARSER_IP_FILE_HNDL;
            }
#endif            
            parser->secondary_ctxt_handle     = ctxt_handle_mdat;
            parser->secondary_ctxt_user_data  = ctxt_user_data_mdat;

            if(parser->num_tracks == 0)
            {
                LOG_ERROR("Number of tracks are 0");
                LOG_FN_EXIT();
                rc = -EINVAL;
                goto FREEUP_MEMORY_ON_FAILURE;
            }

            for (tr = &parser->tracks[0]; tr <= &parser->tracks[parser->num_tracks - 1]; tr++)
            {
                if (tr->enabled == false)
                {
                    continue;
                }

                /* Use the main context for video as the main connection has
                 * * 64K memory will other connection has 32K mem*/
                if (tr->track_type == TRAK_TYP_VIDE)
                {
                    tr->ctxt_handle_mdat = tr->ctxt_user_data_mdat = PARSER_IP_FILE_HNDL;
                    continue;
                }

                tr->ctxt_user_data_mdat = ctxt_user_data_mdat;
                tr->ctxt_handle_mdat = ctxt_handle_mdat;
            }
        }
    }
    else
    {
        LOG_INFO( " -- demuxing non MOOV data_len = %d\n", data_len);
        if(((parser->cur_track->current_si -
                        parser->cur_track->sample_info)/4) < parser->cur_track->num_sample_info)
        {
            struct mp4_track_t *sel_track = parser->cur_track;
            struct mp4_track_t *tr = parser->cur_track;

            int sample_size = sel_track->sample_size_const? sel_track->sample_size_const: (MP4_GET_SAMPLE_SIZE(tr, (MP4_SAMPLE_INDEX(tr, sel_track->current_si))));
            if(parser->cur_track->opt_num_samples)
            {
                sample_size *= parser->cur_track->opt_num_samples;
            }
            if(data_len != sample_size)
            {
               sample_size = data_len;
            }

            {
                char *c = NULL;
                LOG_INFO("samples this chunk = %d\n", parser->cur_track->num_samples_this_chunk);
                int ctxt_handle = PARSER_IP_FILE_HNDL;
                if(SHIM_MP4_TRACK_BYTE_IO_CONTEXT)
                {
                    /*REVISIT : Is this condition required?*/
                    if((parser->cur_track->codec_id & AUDIO_CODEC_ID_PCM) == AUDIO_CODEC_ID_PCM)
                    {
                        /*If its PCM force the secondary handle to be used*/
                        ctxt_handle =  parser->secondary_ctxt_user_data;
                    }
                    /* We use the other ByteIO context on two conditions
                     *
                     * 1. If is a non interleaved files
                     * 2. If the file is interleaved and if there is a long run
                     * */
                    else if (( parser->non_interleaved == true)
                          || ((parser->non_interleaved == false)
                          && (parser->cur_track->chunk_duration > MAX_CHUNK_DURATION)))
                    {

                        LOG_INFO( "non_il = %d tr_typ = %s, num_smpls_this_chk = %d\n",
                                parser->non_interleaved,
                                (parser->cur_track->track_type == TRAK_TYP_VIDE) ? "VIDEO" : "AUDIO",
                                parser->cur_track->num_samples_this_chunk);
                        if(parser->cur_track->track_type != TRAK_TYP_VIDE)
                            ctxt_handle =  parser->secondary_ctxt_user_data;  
                        else
                            ctxt_handle = PARSER_IP_FILE_HNDL;
                    }

                    if(ctxt_handle == 0)
                    {
                        int  ctxt_handle_mdat = 0;
                        int  ctxt_user_data_mdat;
                        /* Create One new connection which could be shared between
                         * all others tracks expect video */
                        if (ip_dup_input(PARSER_IP_IS, parser->filename, (&ctxt_handle_mdat), (&ctxt_user_data_mdat)))
                        {
                            LOG_ERROR( "Error duplicating moov for the track, use the main byteIO context\n");
                            /*Failed to create a new connection, we'll use the main handle :) */
                            ctxt_handle_mdat = ctxt_user_data_mdat = PARSER_IP_FILE_HNDL;
                        }
                        parser->secondary_ctxt_handle     = ctxt_handle_mdat;
                        parser->secondary_ctxt_user_data  = ctxt_user_data_mdat;

                        tr->ctxt_handle_mdat = ctxt_handle_mdat;
                        tr->ctxt_user_data_mdat = ctxt_user_data_mdat;

                        ctxt_handle = TRACK_IP_FILE_HNDL_MDAT;
                    }

                }

                if(parser->chunk_offset != ip_seek(PARSER_IP_IS, ctxt_handle, parser->chunk_offset, SEEK_SET))
                {
                    LOG_ERROR( "Unable to seek to %lli\n", parser->chunk_offset);
                    LOG_FN_EXIT();
                    return -1;
                }

                /* Allocate memory for the packet, its client's responsibility
                 * to free this memory*/
                c = (char*)PARSER_MALLOC(parser->chunk_size);
                if(NULL == c)
                {
                    LOG_ERROR( "Unable to allocate %d bytes of mem\n", parser->chunk_size);
                    LOG_FN_EXIT();
                    return -1;
                }
                if(parser->chunk_size != ip_read(PARSER_IP_IS, ctxt_handle, (c), (parser->chunk_size)))
                {
                    PARSER_FREE(c);
                    LOG_ERROR( "Unable to read to %ld bytes, for tr %d, from offset %lld\n", parser->chunk_size, parser->cur_track->track_id, parser->chunk_offset);
                    LOG_FN_EXIT();
                    return -1;
                }
                if(sel_track->track_type == TRAK_TYP_SOUN)
                {
                    LOG_INFO( "Current track is AUDIO of size %d\n", data_len);
                    if(parser->os.write_audio)
                    {
                        long long dts = (long long)sample_dts(sel_track, sel_track->current_si);
                        parser->os.write_audio(parser->os.user_data,  sel_track->track_id,
                                c, data_len, dts, dts, 0);
                    }
                }
                else if(sel_track->track_type == TRAK_TYP_VIDE)
                {
                    LOG_INFO( "Current track is VIDEO is %d\n", data_len);
                    if(parser->os.write_video)
                    {
                        long long dts = (long long)sample_dts(sel_track, sel_track->current_si);
                        long long pts = (long long)sample_pts(sel_track, dts);
                        parser->os.write_video(parser->os.user_data, sel_track->track_id,
                                c, data_len, pts, dts,
                                is_rap(sel_track, sel_track->current_si) ? FLAGS_KEY_FRAME : 0);
                    }
                }
                else if(sel_track->track_type == TRAK_TYP_TEXT)
                {
                    LOG_INFO( "Current track is DATA is %d\n", data_len);
                    if(parser->os.write_data)
                    {
                        int64_t dts = (int64_t)sample_dts(sel_track, sel_track->current_si);
                        int64_t pts = (int64_t)sample_pts(sel_track, dts);
                        parser->os.write_data(parser->os.user_data, sel_track->track_id, c, data_len,
                                pts, dts,
                                is_rap(sel_track, sel_track->current_si) ? FLAGS_KEY_FRAME : 0);
                    }
                }
                else
                {
                    LOG_WARN( "Not handling this track's sample as its neither video nor audio\n");
                    PARSER_FREE(c);
                }
                parser->chunk_offset = parser->chunk_size = 0;
            }

            if(!sel_track->opt_num_samples)
            {
                sel_track->current_si += 4;
                sel_track->num_samples_pending--;
            }
            else
            {
                sel_track->current_si += sel_track->opt_num_samples * 4;
                sel_track->num_samples_pending -= sel_track->opt_num_samples;
            }
            LOG_INFO( "end of demux - num_samples_pending = %d\n", sel_track->num_samples_pending);
        }
        else
        {
            LOG_ERROR( "Parsing UnSuccessfull,"
                    " current_si = %p, diff = %d, max_num_samples = %d, tr = %d\n",
                    parser->cur_track->current_si,
                    ((parser->cur_track->current_si - parser->cur_track->sample_info)/4),
                    parser->cur_track->num_sample_info,
                    parser->cur_track->track_id);
            LOG_FN_EXIT();
            return -1;
        }
        parser->media_data_read += (unsigned long long)data_len;
    }

    LOG_FN_EXIT();
    return 0;

FREEUP_MEMORY_ON_FAILURE:
        {
            struct mp4_track_t      *tr;
			int i;
			i = parser->num_tracks;
            while(i !=0)
            {
                tr = &parser->tracks[parser->num_tracks -1];

                if(tr->track_type == TRAK_TYP_SOUN)
                {
                    PARSER_DEALLOCATE(tr->u.soun.codec_data);
                }
                else if (tr->track_type == TRAK_TYP_VIDE)
                {
                    PARSER_DEALLOCATE(tr->u.vide.codec_data);
                }
                else if (tr->track_type == TRAK_TYP_TEXT || tr->track_type == TRAK_TYP_SUBP)
                {
                    PARSER_DEALLOCATE(tr->u.sub.codec_data);
                }
                i--;
            }

            return rc;
        }    
}


struct parser_registry_ctrl_t mp4_demux_ctrl = {
    .mime = "mp4",
    .probe = mp4_probe,
    .init = mp4_parser_init,
    .get_hdr_info = mp4_get_media_hdr,
    .register_input_proto = mp4_register_input_proto,
    .register_output_proto = mp4_register_output_proto,
    .select_track = mp4_select_track,
    .get_chunk_info = mp4_get_chunk_info,
    .demux = mp4_demux,
    .shutdown = mp4_parser_shutdown,
    .seek = mp4_seek
};

