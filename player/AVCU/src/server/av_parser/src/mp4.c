#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "av_parser_priv.h"
#include "av_codec.h"
#include "parser_debug.h"
#include "avformat.h"

#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define MIN(a, b)   (((a) < (b)) ? a : b)
#define NUM_BYTES_TO_GIVE   (1024*1024*2)
#define NUM_MSECS_DATA      (3000)
#define INTERLEAVE_FACTOR   2U
#define INVALID_PTS         0xFFFFFFFF


#define OBJECT_TYPE_FTYP    MAKE_ID_LE('f','t','y','p')
#define OBJECT_TYPE_MOOV    MAKE_ID_LE('m','o','o','v')
#define OBJECT_TYPE_MDAT    MAKE_ID_LE('m','d','a','t')
#define OBJECT_TYPE_MVHD    MAKE_ID_LE('m','v','h','d')

#define OBJECT_TYPE_TRAK    MAKE_ID_LE('t','r','a','k')
#define OBJECT_TYPE_MDIA    MAKE_ID_LE('m','d','i','a')
#define OBJECT_TYPE_TKHD    MAKE_ID_LE('t','k','h','d')
#define OBJECT_TYPE_HDLR    MAKE_ID_LE('h','d','l','r')
#define OBJECT_TYPE_MDHD    MAKE_ID_LE('m','d','h','d')
#define OBJECT_TYPE_MINF    MAKE_ID_LE('m','i','n','f')
#define OBJECT_TYPE_STBL    MAKE_ID_LE('s','t','b','l')

#define OBJECT_TYPE_STSD    MAKE_ID_LE('s','t','s','d')
#define OBJECT_TYPE_STTS    MAKE_ID_LE('s','t','t','s')
#define OBJECT_TYPE_STCO    MAKE_ID_LE('s','t','c','o')
#define OBJECT_TYPE_CO64    MAKE_ID_LE('c','o','6','4')
#define OBJECT_TYPE_STSC    MAKE_ID_LE('s','t','s','c')
#define OBJECT_TYPE_STSS    MAKE_ID_LE('s','t','s','s')
#define OBJECT_TYPE_STSZ    MAKE_ID_LE('s','t','s','z')
#define OBJECT_TYPE_CTTS    MAKE_ID_LE('c','t','t','s')

#define OBJECT_TYPE_AVCC    MAKE_ID_LE('a','v','c','C')
#define OBJECT_TYPE_MP4A    MAKE_ID_LE('m','p','4','a')
#define OBJECT_TYPE_GLBL    MAKE_ID_LE('g','l','b','l')
#define OBJECT_TYPE_ESDS    MAKE_ID_LE('e','s','d','s')
#define OBJECT_TYPE_WAVE    MAKE_ID_LE('w','a','v','e')
#define OBJECT_TYPE_FRMA    MAKE_ID_LE('f','r','m','a')
#define OBJECT_TYPE_STRF    MAKE_ID_LE('s','t','r','f')
#define OBJECT_TYPE_ZERO    MAKE_ID_LE( 0,  0,  0,  0 ) /*Terminator atom. ONLY in qtff*/

/* data structure */
typedef struct mp4_stts_data_t
{
    /* These two values are read from stts table*/
    uint32_t sample_count, sample_delta;

    /*These values are computed*/
    uint32_t  first_sample;
    long long   start_duration;
}mp4_stts_data;

typedef struct mp4_stts_t
{
    uint32_t    sample_delta, last_index;
    uint32_t    range_start, range_end;

    uint32_t num_entries;
    mp4_stts_data *data;

    long long       stts_data_offset;
    uint32_t        total_num_windows;
    uint32_t        current_window_loaded;
    uint32_t        *first_sample_number_window;
    long long        *first_sample_time_offset;
    uint32_t        num_entries_in_window;
    uint32_t        num_entries_per_window;
}mp4_stts;

/* data structure */
typedef struct mp4_ctts_data_t
{
    /* These two values are read from ctts table*/
    int         sample_offset;

    /*These values are computed*/
    uint32_t  first_sample;
}mp4_ctts_data;

typedef struct mp4_ctts_t
{
    /*look up information*/
    uint32_t    last_index;
    int         sample_offset;
    uint32_t    range_start, range_end;

    uint32_t num_entries;
    uint32_t    dts_shift;
    mp4_ctts_data *data;    

    long long       ctts_data_offset;
    uint32_t        total_num_windows;
    uint32_t        current_window_loaded;
    uint32_t        *first_sample_number_window;
    uint32_t        num_entries_per_window;
}mp4_ctts;

typedef struct mp4_stco_t
{
    bool        co_64;
    uint32_t    num_entries;
    uint32_t    *offsets;
    unsigned long long    *offsets_64;

    /*Used to determine if it is interleaved or not*/
    unsigned long long    first_offset, last_offset, interleave_threshold_offset;

    /*Used in case of windowing*/
    uint32_t    current_idx, num_idx_loaded;
    long long     start_offset;
}mp4_stco;

typedef struct mp4_stsc_data_t
{
    /* These values are read from stsc table*/
    uint32_t first_chunk;
    uint32_t samples_per_chunk;

    /* Computed values */
    uint32_t samples_so_far;
}mp4_stsc_data;


typedef struct mp4_stsc_t
{
    uint32_t    samples_per_chunk, last_index;
    uint32_t    range_start, range_end;

    uint32_t        num_entries;
    mp4_stsc_data   *data;
}mp4_stsc;

typedef struct mp4_stsz_t
{
    uint32_t    default_sample_size;
    uint32_t    num_entries;
    uint32_t    *sample_size;

    /*Used in case of windowing*/
    uint32_t    current_idx, num_idx_loaded;
    long long     start_offset;
}mp4_stsz;

typedef struct mp4_stss_t
{
    uint32_t    num_entries;
    uint32_t    *sample_number;

    /*Last keyframe was read from this point*/
    uint32_t    current_idx;
}mp4_stss;

typedef struct mp4_metadata_t
{
    /*The track to which this information belongs to*/
    struct track_info_s *this_track;

    mp4_stts    stts;
    mp4_stco    stco;
    mp4_stsc    stsc;
    mp4_stsz    stsz;
    mp4_stss    stss;
    mp4_ctts    ctts;
    uint32_t    current_sample;

    uint32_t    current_chunk;

    /* This variable holds the offset of the last packet sent.
     * The next packet offset is obtained by adding the last packet size to this. When
     * the chunk is changed this variable gets updated*/
    long long     last_pkt_offset;

    /* Packets from one track are given until
     * remaining_samples_in_chunk > 0 || pkt < end_duration */
    int         remaining_samples_in_chunk;
    long long   end_duration, last_pts;
    int         num_bytes_given;
    uint32_t    pts_in_msec;
    bool        disabled;
    struct mp4_metadata_t *next;
    struct mp4_parser_struct_t *parser;
}mp4_metadata;


typedef struct mp4_parser_struct_t
{
    char                            filename[256];
    struct demux_input_protocol     ip;
    struct track_info_s             *tracks;
    uint32_t                        timescale;
    unsigned long long              duration;

    mp4_metadata                    *md, *current_md;

    bool                            is_interleaved;
    struct demux_input_protocol     *dup_ip_aud;

    /* Used for windowing */
    bool                            flag_secondary_ip;
    struct demux_input_protocol     *secondary_ip;
    uint32_t                        NUM_ENTRIES_WINDOWED;

}mp4_parser_t;

typedef struct mp4_object_t
{
    uint32_t tag;
    unsigned long long size;

    unsigned long long start_offset, end_offset;
}mp4_object;

void compute_default_sample_size_for_pcm(const mp4_parser_t *parser);
void open_secondary_input_handle(mp4_parser_t *parser);
#if 1
int check_if_file_is_interleaved(const mp4_parser_t *parser);
#endif
int  is_key_frame(mp4_metadata *md, uint32_t sample_number);
int  point_to_sample(const mp4_parser_t *parser, mp4_metadata *md, uint32_t current_sample);
uint32_t point_to_key_frame(const mp4_metadata *md,uint32_t sample_number,uint32_t flags);

uint32_t update_ctts_range(mp4_metadata *md, uint32_t sample_number);
uint32_t update_stsc_range(mp4_metadata *md, uint32_t sample_number);
uint32_t update_stts_range(mp4_metadata *md, uint32_t sample_number);
int      update_offsets_for_sample(const mp4_parser_t *parser, mp4_metadata *md, uint32_t sample_number);
int      update_stss(mp4_metadata *md, uint32_t sample_number);

uint32_t  get_sample_number(const mp4_parser_t *parser, mp4_metadata *md, long long milli_second_seek);
int       get_packet(mp4_parser_t *parser, struct media_packet *pkt);
void      get_next_track(mp4_parser_t *parser);
uint32_t  get_sample_duration(mp4_metadata *md, uint32_t sample_number);
uint32_t  get_ctts_value(mp4_metadata *md, uint32_t sample_number);
uint32_t  get_num_samples_in_chunk(mp4_metadata *md, uint32_t sample_number);
long long get_sample_offset(const mp4_parser_t *parser, mp4_metadata *md, uint32_t sample_number);
long long get_sample_pts(const mp4_metadata *md, const uint32_t sample_number);
uint32_t  get_chunk_number(const mp4_metadata *md, const uint32_t sample_number);
uint32_t  get_sample_size(const mp4_parser_t *parser, mp4_metadata *md, uint32_t sample_number);
long long get_chunk_offset(const mp4_parser_t *parser, mp4_metadata *md, uint32_t chunk_number);
mp4_object get_mp4_object(const mp4_parser_t *parser);
static bool is_mp4_seekable(const mp4_parser_t *parser);


int  mp4_seek(void *p_ctxt, long long milli_second_seek, uint32_t flags);
int  mp4_get_hdr(void *p_ctxt, struct parser_hdr_info *hdr);
int  mp4_shutdown(void **p_ctxt);
int  mp4_demux(void *p_ctxt, struct media_packet *pkt);
int  mp4_read_esds_descr(const mp4_parser_t *parser, int *len, int *tag);
int  mp4_init(void **ctxt, const char *filename, const struct demux_input_protocol *ip);
int  mp4_probe(const char *data, int len);


int parse_moov(mp4_parser_t *parser, mp4_object moov_obj);
int parse_trak(mp4_parser_t *parser, mp4_object trak_obj);
int parse_mdia(mp4_parser_t *parser, struct track_info_s *tk, mp4_object mdia_obj);
int parse_minf(mp4_parser_t *parser, struct track_info_s *tk, mp4_object minf_obj);
int parse_stbl(mp4_parser_t *parser, struct track_info_s *tk, mp4_object stbl_obj);
int parse_ctts(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stss_obj);
int parse_stss(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stss_obj);
int parse_stsz(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stsz_obj);
int parse_stsc(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stsc_obj);
int parse_stco(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stco_obj);
int parse_co64(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object co64_obj);
int parse_stts(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stts_obj);
int parse_stsd(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object stsd_obj);
int parse_esds(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object esds_obj);
int parse_glbl(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object glbl_obj);
int parse_wave(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object wave_obj);
int parse_avcc(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object avcc_obj);
int parse_strf(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object strf_obj);
int parse_mdhd(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object mdhd_obj);
int parse_hdlr(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object hdlr_obj);
int parse_tkhd(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object tkhd_obj);
int parse_mvhd(mp4_parser_t *parser, mp4_object mvhd_obj);
int parse_ftyp(const mp4_parser_t *parser, mp4_object obj);
void free_md_data(mp4_metadata *md);


#define INSERT_TIMING_INFORMATION
#ifdef INSERT_TIMING_INFORMATION

/*lint -e534*/
/*return value of some functions are not captured in vui insertion
 * as this the function call is just to keep track of whats those bits stand for*/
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

void bitReader_initialize(BitReader *b, uint8_t *data, int offset, int total_length);
void bitReader_copy_pps(BitReader *b, int sps_length, int sps_start_offset);
uint32_t bitReader_ReadBits(BitReader *b, int num_bits);
uint32_t bitReader_Peek(const BitReader *b);
 void bitReader_SetBit(BitReader *b, int value);
 int get_golomb_value(BitReader *b);
void parse_scaling_list(BitReader *b, int sizeOfScalingList);
void parse_av_config(struct track_info_s *vide, void *codec_data, int data_length, uint32_t units_per_tick, uint32_t time_scale);
 void bitReader_initialize(BitReader *b, uint8_t *data, int offset, int total_length)
{
    memset(b, 0, sizeof(BitReader));
    b->data = data;
    b->bit_number = 0x80;
    b->offset = offset;
    b->total_length = total_length;
}

 void bitReader_copy_pps(BitReader *b, int sps_length, int sps_start_offset)
{
    b->copied_length = (b->total_length - sps_start_offset) - sps_length;
    memcpy(b->copied_data, &b->data[sps_start_offset+sps_length], b->copied_length); 
}

 uint32_t bitReader_ReadBits(BitReader *b, int num_bits)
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
 uint32_t bitReader_Peek(const BitReader *b)
{
    uint32_t tmp = 0;
    
    tmp |= (b->data[b->offset] & b->bit_number) ? 1 : 0;

    return tmp;
}
 void bitReader_SetBit(BitReader *b, int value)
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


 int get_golomb_value(BitReader *b)
{
    int count = 0;
    uint32_t tmp;
    uint32_t returnValue = 0;

    while((tmp = bitReader_ReadBits(b, 1)) == 0)
    {
        count++;
    }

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

void parse_av_config(struct track_info_s *tk, void *codec_data, int data_length, uint32_t units_per_tick, uint32_t time_scale)
{
    BitReader b, b1;
    uint8_t *data = (uint8_t*)codec_data;
    int offset = 0, tmp, num_sequence_param;
    bool try_again = false;

    uint8_t *set_size_location;
    int num_sequence_param_len, re_building_vui = 0;

    LOG_FN_ENTRY();

    /*This is purposely added so we get all the traces here as of now
     * */
    offset = 5; /*Ignore first 5 bytes*/
    num_sequence_param = data[offset] & (uint8_t)0x1F; /*Ignore 3 bits from MSB as it should be set  to 1*/
    offset += 1;

    LOG_INFO("num_sequence_param : %d", num_sequence_param);

    if(num_sequence_param == 1)
    {
        int gaps_in_frame, pic_width_mbs_minus1, pic_height_maps_minus1, frame_mbs_only_flag;
        int level_idc, seq_param_set_id,log2maxNumMinus4, pic_order_cnt_type;
        int num_of_ref_frames, profile_idc, sps_start_offset = 0;

        set_size_location = &data[offset];
        num_sequence_param_len = data[offset];
        num_sequence_param_len = (uint32_t)num_sequence_param_len << 8U;
        num_sequence_param_len = (uint32_t)num_sequence_param_len | data[offset+1];

        LOG_INFO("num_sequence_param_len  :%d", num_sequence_param_len);
        offset += 2;

        sps_start_offset = offset;
        LOG_INFO("ignoring first byte : %x", data[offset]);
        offset += 1;

        bitReader_initialize(&b, data,offset, data_length);

        profile_idc = bitReader_ReadBits(&b, 8);
        LOG_INFO("profile_idx : %#x, %d", profile_idc, profile_idc);

        bitReader_ReadBits(&b, 1);/*Set 0 flag*/
        bitReader_ReadBits(&b, 1);/*Set 0 flag*/
        bitReader_ReadBits(&b, 1);/*Set 0 flag*/
        bitReader_ReadBits(&b, 1);/*Set 0 flag*/

        tmp = bitReader_ReadBits(&b, 4); /*Reserved all  should be 0*/

        if(tmp != 0)
        {
            LOG_ERROR("Reserved All should be zero : %d", tmp);
            LOG_FN_EXIT();
            return ;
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
        __UNUSED_VARIABLE(log2maxNumMinus4);

        pic_order_cnt_type = get_golomb_value(&b);
        LOG_INFO("pic_order_cnt_type : %#x", pic_order_cnt_type);
        __UNUSED_VARIABLE(pic_order_cnt_type);

        if(0 == pic_order_cnt_type)
        {
            int log2_max_pic_order_minus4;
            log2_max_pic_order_minus4 = get_golomb_value(&b);
            LOG_INFO("log2_max_pic_order_minus4 : %#x", log2_max_pic_order_minus4);
            __UNUSED_VARIABLE(log2_max_pic_order_minus4);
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

        int direct_8, frame_croping_flag, vui;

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

        do
        {            
            if((!vui) || (try_again == true))
            { 
                
                try_again = false;
            /*VUI box not present, hence add one*/
            int saved_offset = b.offset;
            int added_size   = 0;
                uint32_t i = 0, t;
            

            LOG_ERROR("######building vui information#########");
            
            /*copy the pps block to another memory so it can resued later*/
            bitReader_copy_pps(&b, num_sequence_param_len, sps_start_offset);


            LOG_ERROR("%d, %d", b.offset, b.bit_number);
            bitReader_SetBit(&b, 1); /*set the vui bit*/

            if(re_building_vui)
            {
                /*Since we are rebuilding vui, we delete the
                 * existing one and then create a  new one*/
                num_sequence_param_len = (b.offset - sps_start_offset) + 1;
            }

            saved_offset = b.offset;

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
                {
                    bitReader_SetBit(&b, 1);
                }
                else
                {
                    bitReader_SetBit(&b, 0);
                }
                t >>= 1;
            }
           
            t = 0x80000000;

            time_scale *= 2; /*added it so that video doesn't play at half the speed*/
            for(i =0; i < 32; i++)
            {
                if(time_scale & t)
                {
                    bitReader_SetBit(&b, 1);
                }
                else
                {
                    bitReader_SetBit(&b, 0);
                }
                t >>= 1;
            }

            /*Fixed Time Rate */
            bitReader_SetBit(&b, 1);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            bitReader_SetBit(&b, 0);
            LOG_ERROR("b4     %d, %#x", b.offset, b.bit_number);
            while(b.bit_number != 0x80)
            {
                bitReader_SetBit(&b, 1); /*Set the padding to make it byte aligned*/
            }

            LOG_ERROR("after %d, %#x", b.offset, b.bit_number);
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

                
                try_again = false;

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
                    try_again = true;                
            }
            else
            {
                LOG_INFO(" $$$$timing information found, return without adding anything $$$$$");
                return;
            }
        }
        }while(try_again == true);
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

        set_size_location[0] = ((uint32_t)num_sequence_param_len & (uint32_t)0xFF00)>>8U;
        set_size_location[1] = (uint32_t)num_sequence_param_len & (uint32_t)0x00FF;

        tk->extra_data = b.data;
        tk->extra_data_size = b.offset;
    }

    LOG_FN_EXIT();
    return ;
}

/*lint -e534*/
#endif

void free_md_data(mp4_metadata *md)
{
    parser_free(md->stco.offsets);
    parser_free(md->stco.offsets_64);
    parser_free(md->stts.data);
    parser_free(md->stts.first_sample_number_window);
    parser_free(md->stts.first_sample_time_offset);    
    parser_free(md->stsc.data);
    parser_free(md->stsz.sample_size);
    parser_free(md->stss.sample_number);
    parser_free(md->ctts.data);
    parser_free(md->ctts.first_sample_number_window);
}
/*function implementation*/
 mp4_object get_mp4_object(const mp4_parser_t *parser)
{
    mp4_object obj;

    LOG_FN_ENTRY();
    obj.start_offset = ip_ftell(&parser->ip);
    obj.size         = ip_read_be32(&parser->ip);
    obj.tag          = ip_read_le32(&parser->ip);
    obj.end_offset   = obj.start_offset + 8;

    LOG_INFO("object type '%s' %d", fourcc_to_str(obj.tag), (int)obj.size);

    if(ip_is_eof(&parser->ip)) /* Object tag = 0 is a valid tag in qtff */
    {
        obj.tag          = AV_FAILURE;
        obj.size         = 0;
        obj.start_offset = obj.end_offset = -1;
        LOG_ERROR("failed to read new mp4 object");
    }
    else
    {
        if(1 == obj.size)
        {
            obj.size = ip_read_be64(&parser->ip);
            obj.end_offset -= 8;
            LOG_INFO("size is 64 bit %llu", obj.size);
        }
        else if(0 == obj.size || (obj.size) < 0)
        {
            obj.size = /*-1*/ 0;
            LOG_ERROR("\n\n\t\tsize is 0 for object '%s', unhandled case, report back with the stream\n\n", fourcc_to_str(obj.tag));
        }
        else
        {
            obj.size -= 8;
        }
        obj.end_offset += obj.size;
        LOG_INFO("mp4Object(size:%lli, tag:(%s))", obj.size, fourcc_to_str(obj.tag));
    }
    LOG_FN_EXIT();
    return obj;
}

 int mp4_probe(const char *data, int len)
{
    uint8_t *ptr = (uint8_t*)(data+4);
    uint32_t tag;

    LOG_FN_ENTRY();
    tag = MAKE_ID_LE(ptr[0], ptr[1], ptr[2], ptr[3]);
    switch(tag)
    {
        case MAKE_ID_LE('f','t','y','p'):
        case MAKE_ID_LE('m','o','o','v'):
        case MAKE_ID_LE('m','d','a','t'):
        case MAKE_ID_LE('f','r','e','e'):
        case MAKE_ID_LE('s','k','i','p'):
        case MAKE_ID_LE('w','i','d','e'):
        case MAKE_ID_LE('m','f','r','a'):
        case MAKE_ID_LE('p','d','i','n'):
        case MAKE_ID_LE('m','o','o','f'):
        case MAKE_ID_LE('m','e','t','a'):
            LOG_FN_EXIT();
            return AV_SUCCESS;
        default:
            break;
    }
    LOG_FN_EXIT();
    return AV_FAILURE;
}

int mp4_init(void **ctxt, const char *filename, const struct demux_input_protocol *ip)
{
    mp4_parser_t **parser = (mp4_parser_t **)ctxt;

    LOG_FN_ENTRY();
    *parser = (mp4_parser_t *)parser_malloc(sizeof(mp4_parser_t));
    if(!*parser)
    {
        LOG_ERROR("Error allocating memory to parser");
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }
    memset(*parser, 0, sizeof(mp4_parser_t));
    memcpy(&((*parser)->ip), ip, sizeof(struct demux_input_protocol));
    snprintf((*parser)->filename, 256, "%s", filename);
    (*parser)->NUM_ENTRIES_WINDOWED = (ip_content_streamed(&(*parser)->ip)) ? 0x7FFFFFFF: 0x4000;
    if(ip_content_streamed(&(*parser)->ip))
    {
        LOG_ERROR("server does not support seek");
    }
    else
    {
        (*parser)->is_interleaved = true;
    }

    LOG_FN_EXIT();
    return AV_SUCCESS;
}

int parse_ftyp(const mp4_parser_t *parser, mp4_object obj)
{
    uint32_t tmp;

    LOG_FN_ENTRY();
    tmp = ip_read_le32(&parser->ip);
    LOG_INFO("major brand : %s", fourcc_to_str(tmp));

    tmp = ip_read_be32(&parser->ip);
    LOG_INFO("minor brand : %d", tmp);

    obj.size -= 8;
    while(obj.size != 0)
    {
        tmp = ip_read_le32(&parser->ip);
        LOG_INFO("compatiable brands : %s",  fourcc_to_str(tmp));        
        obj.size -= 4;
    }
    /*Symobol tmp is not accessed in release mode as LOG_INFO is not enabled*/
    __UNUSED_VARIABLE(tmp);

    LOG_FN_EXIT();
    return AV_SUCCESS;
}

int parse_mvhd(mp4_parser_t *parser, mp4_object mvhd_obj)
{
    int version, flags;

    LOG_FN_ENTRY();
    version = ip_read_byte(&parser->ip);
    flags = ip_read_be24(&parser->ip);
    __UNUSED_VARIABLE(flags);
    /* skip modification time and creation time 
     * if version is 0 then they are in 32 bits if version is 1 then they are in 64 bits*/
    ip_skip(&parser->ip, (0 == version) ? 8 : 16);
    parser->timescale = ip_read_be32(&parser->ip);
    if(0 == version)
    {
        parser->duration = ip_read_be32(&parser->ip);
    }
    else
    {
        parser->duration = ip_read_be64(&parser->ip);
    }

    /*FIXME: shouldn't we use ip_skip here*/
    if(ip_seek(&parser->ip, mvhd_obj.end_offset, SEEK_SET) != mvhd_obj.end_offset)
    {
        LOG_ERROR("ip_seek(%lli) failed", mvhd_obj.end_offset);
        LOG_FN_EXIT();
        return ERROR_IO;
    }
    LOG_INFO("version : %d, flags : %d, timescale : %u, duration : %.0lfs ", version, flags, parser->timescale, parser->duration*1.0/parser->timescale);
    LOG_FN_EXIT();
    return AV_SUCCESS;
}
int parse_tkhd(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object tkhd_obj)
{
    int version;

    LOG_FN_ENTRY();
    version = ip_read_byte(&parser->ip);
    ip_read_be24(&parser->ip); /*Read flags*/

    /*Skip the creation time and modification time.
     * Its 8 byte value if version = 1 else its a 4 byte value*/
    ip_skip(&parser->ip, (version == 1) ? 16 : 8);

    tk->track_id = ip_read_be32(&parser->ip);

    /*4 bytes reserved*/
    ip_read_be32(&parser->ip);

    if(1 == version)
    {
        tk->duration = (long long)ip_read_be64(&parser->ip);
    }
    else
    {
        tk->duration = ip_read_be32(&parser->ip);
    }

    /*skip reserved(8) + layer(2) + alternate_group(2) + volume(2) + reserved(2) + matrix(36) */
    ip_skip(&parser->ip, 52);

    /*At this point we dont know if the track is audio or video. So save the
     * width and height and make sure erase it later if the track is not video*/
    tk->u.vid.width = ip_read_be32(&parser->ip);
    tk->u.vid.height = ip_read_be32(&parser->ip);

    tk->u.vid.width = (tk->u.vid.width & 0xFFFF0000) >> 16;
    tk->u.vid.height = (tk->u.vid.height & 0xFFFF0000) >> 16;

    LOG_INFO("tkhd: version:%d, track_id:%d, duration(scaled):%lli, width:%d, height:%d", version, tk->track_id, tk->duration, tk->u.vid.width, tk->u.vid.height);

    LOG_FN_EXIT();
    return AV_SUCCESS;
}

int parse_hdlr(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object hdlr_obj)
{
    uint32_t type, string_size;

    LOG_FN_ENTRY();
    /*skip version(4) + pre_defined(4)*/
    ip_skip(&parser->ip, 8);

    type = ip_read_le32(&parser->ip);
    switch(type)
    {
        case MAKE_ID_LE('v', 'i', 'd', 'e'):
            {
                tk->track_type = TRACK_TYPE_VIDEO;
                break;
            }
        case MAKE_ID_LE('s', 'o', 'u', 'n'):
            {
                tk->track_type = TRACK_TYPE_AUDIO;
                break;
            }
        case MAKE_ID_LE('s', 'u', 'b', 'p'):
            {
                tk->track_type = TRACK_TYPE_SUBTITLE;
                break;
            }
        case MAKE_ID_LE('s', 'd', 's', 'm'):
            {
                tk->track_type = TRACK_TYPE_DATA;
                break;
            }
        case MAKE_ID_LE('o', 'd', 's', 'm'):
            {
                tk->track_type = TRACK_TYPE_DATA;
                break;
            }        
        default:
            {
                LOG_ERROR("unhandled track_type '%s', ignoring this track", fourcc_to_str(type));
                tk->codec_tag = type;
                tk->track_type = TRACK_TYPE_UNKNOWN;
                break;
            }
    }

    if(TRACK_TYPE_VIDEO != tk->track_type)
    {
        tk->u.vid.width = 0;
        tk->u.vid.height = 0;
    }
    /*12 bytes reserved*/
    ip_skip(&parser->ip, 12);

    /*The rest of the bytes belongs to the track name*/
    string_size = hdlr_obj.size - 24;
    tk->track_name = (char*)parser_malloc(string_size+1);
    memset(tk->track_name, 0, string_size+1);
    ip_read_n_bytes(&parser->ip, (uint8_t*)tk->track_name, string_size);
    LOG_INFO("track_type : %d, track_name : %s(%d)", tk->track_type, tk->track_name, string_size);

    LOG_FN_EXIT();
    return AV_SUCCESS;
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
        {
            return false;
        }
        if (strlen(mp4_lang_map[code]) == 0)
        {
            return false; 
        }
        memcpy(language, mp4_lang_map[code], 4);
        flag = true;
    }
    else
    {
        int i;
        for (i = 2; i >= 0; i--) 
        {
            language[i] = 0x60U + (code & 0x1fU);
            code >>= 5;
        }
        flag = true;
    }
    return flag;
}
int parse_mdhd(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object mdhd_obj)
{
    int version, language;

    LOG_FN_ENTRY();
    version = ip_read_byte(&parser->ip);

    /*Skip the flags*/
    ip_read_be24(&parser->ip);
    ip_skip(&parser->ip, (version == 1) ? 16 : 8);
    tk->timescale = ip_read_be32(&parser->ip);
    if(version == 1)
    {
        tk->duration = (long long)ip_read_be64(&parser->ip);
    }
    else
    {
        tk->duration = ip_read_be32(&parser->ip);
    }
    language = ip_read_be16(&parser->ip);
    lang_to_iso639(language, tk->lang);
    /*Skip pre_defined*/
    ip_skip(&parser->ip, 2);

    LOG_INFO("track_id: %d, timescale: %u, duration: %lli (%lf seconds)", tk->track_id, tk->timescale, tk->duration, tk->duration * 1.0/tk->timescale);

    LOG_FN_EXIT();
    return AV_SUCCESS;
}

int parse_avcc(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object avcc_obj)
{
    LOG_FN_ENTRY();
    tk->extra_data_size = (uint32_t)avcc_obj.size;
    tk->extra_data = (uint8_t*)parser_malloc(tk->extra_data_size+20);
    if(NULL == tk->extra_data)
    {
        tk->extra_data_size = 0;
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }
    LOG_INFO("video extra_data_size : %u", tk->extra_data_size);
    if(ip_read_n_bytes(&parser->ip, tk->extra_data, tk->extra_data_size) != tk->extra_data_size)
    {
        LOG_ERROR("ip_read_n_bytes(%d) failed", tk->extra_data_size);
        parser_free(tk->extra_data);
        tk->extra_data = NULL;
        tk->extra_data_size = 0;
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    tk->flags = 1;
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

#define MP4ESDescrTag                   0x03
#define MP4DecConfigDescrTag            0x04
#define MP4DecSpecificDescrTag          0x05

int mp4_read_esds_descr(const mp4_parser_t *parser, int *len, int *tag)
{
    uint32_t len_tmp = 0;
    int count = 4;
    LOG_FN_ENTRY();
    *tag = ip_read_byte(&parser->ip);

    while (count--)
    {
        uint32_t c = ip_read_byte(&parser->ip);
        len_tmp = (len_tmp<< 7U) | (c & (uint32_t)0x7f);
        if (!(c & (uint32_t)0x80))
        {
            break;
        }
    }
    *len = len_tmp;
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

/*Please refer siDecompressionParam Atom ('wave') from page 185 of qtff version  2012-08-14*/
int parse_wave(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object wave_obj)
{
    int ret = 0;
    mp4_object obj;
    LOG_FN_ENTRY();
    while(ip_ftell(&parser->ip) < wave_obj.end_offset)
    {
        obj = get_mp4_object(parser);
        LOG_INFO("type:'%s', size:%lli", fourcc_to_str(obj.tag), obj.size);
        /*For MPEG-4 audio ('mp4a'), this includes elementary stream descriptor ('esds'), format ('frma'), and
         * terminator atoms.
         */
        switch(obj.tag)
        {
            case OBJECT_TYPE_MP4A:
                {
                    LOG_INFO("MP4A atom");
                    ip_skip(&parser->ip, obj.size);
                    break;
                }
            case OBJECT_TYPE_FRMA:
                {
                    tk->codec_tag = ip_read_le32(&parser->ip);
                    tk->codec_id = find_audio_codec_id(tk->codec_tag);
                    LOG_INFO("codec_tag read : %u ('%s'), codec_id : %u", tk->codec_tag, fourcc_to_str(tk->codec_tag), tk->codec_id);
                    break;
                }
            case OBJECT_TYPE_ESDS:
                {
                    ret = parse_esds(parser, tk, obj);
                    if(0 != ret)
                    {
                        LOG_ERROR("parse_esds failed with errorCode : %d", ret);
                        LOG_FN_EXIT();
                        return ret;
                    }
                    break;
                }
            case OBJECT_TYPE_ZERO:
                {
                    LOG_INFO("TERMINATOR ATOM");
                    ip_skip(&parser->ip, obj.size);
                    break;
                }

            case AV_FAILURE:
                {
                    LOG_ERROR("parsing error");
                    LOG_FN_EXIT();
                    return ERROR_IO;
                }
            default:
                {
                    ip_skip(&parser->ip, obj.size);
                    break;
                }
        }
    }
    LOG_FN_EXIT();
    return 0;
}

int parse_esds(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object esds_obj)
{
    int tag, len;

    LOG_FN_ENTRY();
    /*Skip version(1) + flags(3)*/
    ip_skip(&parser->ip, 4);
    mp4_read_esds_descr(parser, &len, &tag);
    if (tag == MP4ESDescrTag)
    {
        /*skip ID(2)+priority(1)*/
        ip_skip(&parser->ip, 3);
    }
    else
    {
        /*Skip ID(2) */
        ip_skip(&parser->ip, 2);
    }

    mp4_read_esds_descr(parser, &len, &tag);
    if (tag == MP4DecConfigDescrTag)
    {
        uint32_t profile_id = ip_read_byte(&parser->ip);
        ip_read_byte(&parser->ip); /* stream type */
        ip_read_be24(&parser->ip); /* buffer size db */
        ip_read_be32(&parser->ip); /* max bitrate */
        tk->bitrate = ip_read_be32(&parser->ip); /* avg bitrate */

        tk->codec_tag = profile_id;
        mp4_read_esds_descr(parser, &len, &tag);
        if (tag == MP4DecSpecificDescrTag)
        {
            if((long long)len > 0x40000000U)  /*  (1U<<30U) */
            {
                THIS_SHOULD_NOT_HAPPEN();
                LOG_FN_EXIT();
                return -1;
            }
            tk->extra_data = parser_malloc(len);
            if (NULL == tk->extra_data)
            {
                LOG_ERROR("malloc(%d) failed", len);
                LOG_FN_EXIT();
                return ERROR_NOMEM;
            }
            if(ip_read_n_bytes(&parser->ip, tk->extra_data, (uint32_t)len) != len)
            {
                parser_free(tk->extra_data);
                tk->extra_data = NULL;
                tk->extra_data_size = 0;
                LOG_ERROR("ip_read_n_bytes() failed to read %d bytes", len);
                LOG_FN_EXIT();
                return ERROR_IO;
            }
            tk->extra_data_size = len;
        }
    }

    ip_seek(&parser->ip, esds_obj.end_offset, SEEK_SET);
    LOG_FN_EXIT();
    return AV_SUCCESS;
}


int parse_glbl(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object glbl_obj)
{
    LOG_FN_ENTRY();

    tk->extra_data = parser_malloc(glbl_obj.size);
    if (NULL == tk->extra_data)
    {
        LOG_ERROR("malloc(%lld) failed", glbl_obj.size);
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }
    if(ip_read_n_bytes(&parser->ip, tk->extra_data, (uint32_t)glbl_obj.size) != glbl_obj.size)
    {
        parser_free(tk->extra_data);
        tk->extra_data = NULL;
        tk->extra_data_size = 0;
        LOG_ERROR("ip_read_n_bytes() failed to read %lld bytes", glbl_obj.size);
        LOG_FN_EXIT();
        return ERROR_IO;
    }
    tk->extra_data_size = glbl_obj.size;

    ip_seek(&parser->ip, glbl_obj.end_offset, SEEK_SET);
    LOG_FN_EXIT();
    return AV_SUCCESS;
}


int parse_strf(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object strf_obj)
{
    int status = AV_SUCCESS;

    LOG_FN_ENTRY();
    tk->extra_data_size = (uint32_t)strf_obj.size - 40;
    LOG_ERROR("tk->extra_data_size : %u", tk->extra_data_size);     
    tk->extra_data = (unsigned char*)parser_malloc(tk->extra_data_size);
    ip_skip(&parser->ip,40);
    if(ip_read_n_bytes(&parser->ip,tk->extra_data,tk->extra_data_size) != tk->extra_data_size)
    {
        status = ERROR_IO;
    }

    LOG_FN_EXIT();
    return status;  
}
int parse_stsd(const mp4_parser_t *parser, struct track_info_s *tk, mp4_object stsd_obj)
{
    int ret;
    uint32_t entry_count = 0, i = 0;
    LOG_FN_ENTRY();
    /*Skip 1 bytes version and 3 bytes flags*/
    ip_skip(&parser->ip, 4);

    entry_count = ip_read_be32(&parser->ip);

    LOG_INFO("entry count : %u, %lli", entry_count, stsd_obj.size);
    for(i = 0; i < entry_count; i++)
    {
        long long size;
        size = ip_read_be32(&parser->ip);
        tk->codec_tag = ip_read_le32(&parser->ip);
        LOG_INFO("codec_tag: '%s', size : %u", fourcc_to_str(tk->codec_tag), size);

        if (size >= 16) 
        {
            /*skip reserved(6) + dref(2)*/
            ip_skip(&parser->ip, 8);
        }

        /*size(4)+codec_tag(4) + reserved(6) + dref(2)*/
        size -= 16;
        switch(tk->track_type)
        {
            case TRACK_TYPE_VIDEO:
                {
                    mp4_object obj;
                    /* pre_defined(2) + reserved(2) + predefined(12)*/
                    ip_skip(&parser->ip, 16);
                    tk->u.vid.width = ip_read_be16(&parser->ip);
                    tk->u.vid.height = ip_read_be16(&parser->ip);

                    LOG_INFO("width:%d,height:%d", tk->u.vid.width, tk->u.vid.height);

                    /*reserved(16) + width(2) + height(2)*/
                    size -= 20;

                    /*resolution(8) + reserved(4) + frame_count(2)+ compressor_name(32)*/
                    ip_skip(&parser->ip, 46);
                    tk->u.vid.bits_per_coded_sample = ip_read_be16(&parser->ip);
                    ip_read_be16(&parser->ip);   /*pre_defined(2)*/
                    size -= 50;

                    while(size > 8)
                    {
                        obj = get_mp4_object(parser);
                        LOG_INFO("type:'%s', size:%lli, size: %d", fourcc_to_str(obj.tag), obj.size, size);
                        switch(obj.tag)
                        {
                            case OBJECT_TYPE_AVCC:
                                {
                                    ret = parse_avcc(parser, tk, obj);
                                    if(0 != ret)
                                    {
                                        LOG_ERROR("parse_avcc failed with errorCode : %d", ret);
                                        LOG_FN_EXIT();
                                        return ret;
                                    }
                                    break;
                                }
                            case OBJECT_TYPE_ESDS:
                                {
                                    ret = parse_esds(parser, tk, obj);
                                    if(0 != ret)
                                    {
                                        LOG_ERROR("parse_esds failed with errorCode : %d", ret);
                                        LOG_FN_EXIT();
                                        return ret;
                                    }
                                    break;
                                }
                            case OBJECT_TYPE_GLBL:
                                {
                                    ret = parse_glbl(parser, tk, obj);
                                    if(0 != ret)
                                    {
                                        LOG_ERROR("parse_esds failed with errorCode : %d", ret);
                                        LOG_FN_EXIT();
                                        return ret;
                                    }
                                    break;
                                }
                            case OBJECT_TYPE_STRF:
                                {
                                    ret = parse_strf(parser, tk, obj);
                                    if(0 != ret)
                                    {
                                        LOG_ERROR("parse_strf failed with errorCode : %d", ret);
                                        LOG_FN_EXIT();
                                        return ret;
                                    }
                                    break;
                                }
                            case AV_FAILURE:
                                {
                                    LOG_ERROR("parsing error");
                                    LOG_FN_EXIT();
                                    return ERROR_IO;
                                }
                            default:
                                {
                                    ip_skip(&parser->ip,obj.size);
                                    break;
                                }
                        }
                        size -= (8 + obj.size);
                    }
                    ip_skip(&parser->ip, size);
                }
                break;
            case TRACK_TYPE_AUDIO:
                {
                    uint32_t version;
                    mp4_object obj;

                    version = ip_read_be16(&parser->ip);
                    LOG_INFO("version : %u", version);

                    ip_read_be16(&parser->ip); /* revision level */
                    ip_read_be32(&parser->ip); /* vendor */
                    size -= 8;

                    tk->u.aud.channel_count = ip_read_be16(&parser->ip);
                    tk->u.aud.sample_size = ip_read_be16(&parser->ip);
                    /*channel_count(2)+ sample_size(2)*/
                    size -= 4;

                    /*Skip predefined(2) + reserved(2)*/
                    ip_skip(&parser->ip, 4);
                    size -= 4;

                    tk->u.aud.sample_rate = ip_read_be32(&parser->ip)>>16;
                    /*sample_rate(4)*/
                    size -= 4;

                    if(version==1)
                    {
                        int tmp;
                        /*samples_per_frame*/
                        tmp = ip_read_be32(&parser->ip);
                        tmp = ip_read_be32(&parser->ip); /* bytes per packet */
                        tk->u.aud.bytes_per_frame = ip_read_be32(&parser->ip);
                        tmp =ip_read_be32(&parser->ip);
                        __UNUSED_VARIABLE(tmp);
                        size -= 16;
                    }
                    else if(2 == version)
                    {
                        unsigned long long tmp1;
                        int tmp;
                        tmp = ip_read_be32(&parser->ip);  /* sizeof struct */
                        tmp1 = ip_read_be64(&parser->ip);  /*  */
                        tk->u.aud.sample_rate = *(double *)&tmp1;
                        tk->u.aud.channel_count = ip_read_be32(&parser->ip);  /* number of channels */
                        tmp = ip_read_be32(&parser->ip); /* always 0x7F000000 */
                        tk->u.aud.sample_size = ip_read_be32(&parser->ip); /* bits per channel if sound is uncompressed */
                        tmp = ip_read_be32(&parser->ip); /* lpcm format specific flag */
                        tk->u.aud.bytes_per_frame = ip_read_be32(&parser->ip);
                        tmp =ip_read_be32(&parser->ip);

                        size -= 36;

                    }
                    else if(0 != version)
                    {
                        LOG_ERROR("unhandled version in stsd");
                        GOTO ERROR_HANDLING;
                    }

                    LOG_INFO("channel_count: %u, sample_size: %u, sample_rate: %u", tk->u.aud.channel_count, tk->u.aud.sample_size, tk->u.aud.sample_rate);
                    LOG_INFO("size : %d", size);
                    while(size > 8)
                    {
                        obj = get_mp4_object(parser);
                        LOG_INFO("type:'%s', size:%lli", fourcc_to_str(obj.tag), obj.size);
                        switch(obj.tag)
                        {
                            case OBJECT_TYPE_ESDS:
                                {
                                    ret = parse_esds(parser, tk, obj);
                                    if(0 != ret)
                                    {
                                        LOG_ERROR("parse_esds failed with errorCode : %d", ret);
                                        GOTO ERROR_HANDLING;
                                    }
                                    break;
                                }
                            /*Please refer siDecompressionParam Atom ('wave') from page 185 of qtff version  2012-08-14*/
                            case OBJECT_TYPE_WAVE:
                                {
                                    ret = parse_wave(parser, tk, obj);
                                    if(0 != ret)
                                    {
                                        LOG_ERROR("parse_wave failed with errorCode : %d", ret);
                                        GOTO ERROR_HANDLING;
                                    }
                                    break;
                                }
                            case AV_FAILURE:
                                {
                                    LOG_ERROR("parsing error");
                                    GOTO ERROR_HANDLING;
                                }
                            default:
                                {

                                    LOG_ERROR("type:'%s', size:%lli", fourcc_to_str(obj.tag), obj.size);
                                    ip_skip(&parser->ip, obj.size);
                                    break;
                                }
                        }
                        size -= (8 + obj.size);
                    }

                    ip_skip(&parser->ip, size);
                    break;
                }
            default:
                LOG_ERROR("unknown track type : %u",tk->track_type); 
                ip_skip(&parser->ip, size);
                break;
        }
    }
ERROR_HANDLING:
    if(ip_seek(&parser->ip, stsd_obj.end_offset, SEEK_SET) != stsd_obj.end_offset)
    {
        LOG_ERROR("ip_seek(%lli) failed", stsd_obj.end_offset);
        LOG_FN_EXIT();
        return ERROR_IO;
    }
    LOG_FN_EXIT();
    return AV_SUCCESS;
}
int parse_stts(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stts_obj)
{
    uint32_t i = 0, sample_cnt = 0, window_number = 0,window_sample_count=0;
    long long     duration_cnt = 0;

    LOG_FN_ENTRY();
    /*skip version(1) + flags(3)*/
    ip_skip(&parser->ip, 4);

    md->stts.num_entries = ip_read_be32(&parser->ip);
    LOG_INFO("num_entries : %u", md->stts.num_entries);

    if(0 == md->stts.num_entries)
    {
        md->stts.data = NULL;
        LOG_FN_EXIT();
        return AV_SUCCESS;
    }

    md->stts.num_entries_per_window = md->stts.num_entries;

    md->stts.total_num_windows = 1;

    if(md->stts.num_entries >= parser->NUM_ENTRIES_WINDOWED)
    {
        md->stts.total_num_windows = (uint32_t)(md->stts.num_entries/parser->NUM_ENTRIES_WINDOWED + 1);
        md->stts.num_entries_per_window = parser->NUM_ENTRIES_WINDOWED;
        md->stts.num_entries_in_window = parser->NUM_ENTRIES_WINDOWED;
    }
    else
    {
        md->stts.num_entries_in_window = md->stts.num_entries;
    }

    LOG_ERROR("num_windows: %u", md->stts.total_num_windows);
    md->stts.current_window_loaded = 0;
    md->stts.first_sample_number_window = (uint32_t*)parser_malloc((md->stts.total_num_windows+1)*sizeof(uint32_t));

    if(NULL == md->stts.first_sample_number_window)
    {
        LOG_ERROR("Malloc(%u) failed",(md->stts.total_num_windows+1)*sizeof(uint32_t) );
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    md->stts.first_sample_time_offset = (long long*)parser_malloc((md->stts.total_num_windows+1)*sizeof(long long));

    if(NULL == md->stts.first_sample_time_offset)
    {
        LOG_ERROR("Malloc(%u) failed",(md->stts.total_num_windows+1)*sizeof(long long) );
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }
    md->stts.data = (mp4_stts_data*)parser_malloc(sizeof(mp4_stts_data) * (md->stts.num_entries_per_window+1));
    if(NULL == md->stts.data)
    {
        md->stts.num_entries = 0;
        LOG_ERROR("malloc(%d) failed", sizeof(mp4_stts_data) * (md->stts.num_entries_per_window+1));
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    window_number = 0;
    md->stts.stts_data_offset = ip_ftell(&parser->ip);
    LOG_ERROR("stts data offset : %lli", md->stts.stts_data_offset);

    for(i = 0; i < md->stts.num_entries; i++)
    {

        uint32_t sample_count, sample_delta;
        sample_count  = ip_read_be32(&parser->ip);
        sample_delta = ip_read_be32(&parser->ip);

        /* Read only NUM ENTRIES WINDOWED elements into the data. The
         * other elements are read based on need*/
        if((i % md->stts.num_entries_per_window) == 0)
        {
            md->stts.first_sample_time_offset[window_number] = duration_cnt;        
            md->stts.first_sample_number_window[window_number] = sample_cnt;
            window_number++;
            LOG_INFO("windows Number %d> sample_cnt %u, duration_cnt = %lli", window_number, sample_cnt, duration_cnt);
        }
        if(i <= md->stts.num_entries_in_window)
        {
            md->stts.data[i].start_duration = duration_cnt;
            md->stts.data[i].first_sample  = sample_cnt;

            md->stts.data[i].sample_count = sample_count;
            md->stts.data[i].sample_delta = sample_delta;

            LOG_INFO("%u> %u, %u, %lli, pts:%.0lf", i, md->stts.data[i].first_sample, md->stts.data[i].sample_count, md->stts.data[i].start_duration, md->stts.data[i].start_duration*1000.0/md->this_track->timescale);
        }

        sample_cnt += sample_count;
        duration_cnt += sample_delta * sample_count;

        if (i <= md->stts.num_entries_per_window)
        {
            window_sample_count = sample_cnt;
        }

    }


    if(window_number >= md->stts.total_num_windows)
    {
        LOG_ERROR("ws: %d, %d\n", window_number, md->stts.total_num_windows);
    }


    if (i<=md->stts.num_entries_per_window)
    {
        md->stts.data[i].first_sample  = window_sample_count;
        md->stts.data[i].start_duration = duration_cnt;
    }
    else
    {
        md->stts.data[md->stts.num_entries_per_window].first_sample  = window_sample_count;
    }
    md->stts.first_sample_number_window[window_number] = 0x7fffffff;
    md->stts.first_sample_time_offset[window_number] = 0x7fffffff;


    /*Set the total duration in the last box. */

    md->last_pts = 0;
    md->pts_in_msec = 0;
    md->end_duration =(long long)(md->this_track->timescale*(NUM_MSECS_DATA/1000.0));
    md->stts.range_start = 0;
    md->stts.range_end = md->stts.data[0].sample_count;
    md->stts.sample_delta = md->stts.data[0].sample_delta;

    LOG_FN_EXIT();
    return AV_SUCCESS;
}


int parse_co64(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object co64_obj)
{
    uint32_t i = 0;

    LOG_FN_ENTRY();
    md->stco.co_64 = true;
    /*skip version(1) + flags(3)*/
    ip_skip(&parser->ip, 4);

    md->stco.num_entries = ip_read_be32(&parser->ip);
    LOG_INFO("num co64 entries : %u", md->stco.num_entries);


    md->stco.current_idx = 0;

    md->stco.num_idx_loaded =  md->stco.num_entries;
    if(md->stco.num_entries > parser->NUM_ENTRIES_WINDOWED)
    {
        open_secondary_input_handle((mp4_parser_t*)parser);
        md->stco.num_idx_loaded = parser->NUM_ENTRIES_WINDOWED;
    }

    md->stco.start_offset = ip_ftell(&parser->ip);




    md->stco.offsets_64 = (unsigned long long*)parser_malloc(md->stco.num_idx_loaded * sizeof(long long));
    if(NULL == md->stco.offsets_64)
    {
        md->stco.num_entries = 0;
        LOG_ERROR("malloc(%u) failed", md->stco.num_entries * sizeof(long long));
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    for(i = 0; i < md->stco.num_entries; i++)
    {
        unsigned long long offset_64;
        offset_64 = ip_read_be64(&parser->ip);
        if(i < md->stco.num_idx_loaded)
        {
            md->stco.offsets_64[i] = offset_64;
            LOG_INFO("stco_offset[%u] = %u", i, md->stco.offsets[i]);
    }

        md->stco.last_offset = offset_64;
    }

    md->stco.first_offset = md->stco.offsets_64[0];

    md->last_pkt_offset = md->stco.offsets_64[0];

    LOG_FN_EXIT();
    return AV_SUCCESS;
}

int parse_stco(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stco_obj)
{
    uint32_t i = 0;
    uint32_t interleave_threshold_entry_num = 0;

    LOG_FN_ENTRY();
    /*skip version(1) + flags(3)*/
    ip_skip(&parser->ip, 4);

    md->stco.num_entries = ip_read_be32(&parser->ip);
    LOG_INFO("num stco entries : %u", md->stco.num_entries);

    md->stco.current_idx = 0;

    md->stco.num_idx_loaded =  md->stco.num_entries;
    if(md->stco.num_entries > parser->NUM_ENTRIES_WINDOWED)
    {
        open_secondary_input_handle((mp4_parser_t*)parser);
        md->stco.num_idx_loaded = parser->NUM_ENTRIES_WINDOWED;
    }

    md->stco.start_offset = ip_ftell(&parser->ip);

    md->stco.offsets = (uint32_t*)parser_malloc(md->stco.num_idx_loaded * sizeof(uint32_t));
    if(NULL == md->stco.offsets)
    {
        md->stco.num_entries = 0;
        LOG_ERROR("malloc(%u) failed", md->stco.num_idx_loaded * sizeof(uint32_t));
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    interleave_threshold_entry_num = (INTERLEAVE_FACTOR == 1U) ? (md->stco.num_entries - 1) : (md->stco.num_entries / INTERLEAVE_FACTOR) ;

    for(i = 0; i < md->stco.num_entries ;i++)
    {
        uint32_t offset;
        offset = ip_read_be32(&parser->ip);
        if(i < md->stco.num_idx_loaded)
        {
            md->stco.offsets[i] = offset;
            LOG_INFO("stco_offset[%u] = %u", i, md->stco.offsets[i]);
        }

        if (i == interleave_threshold_entry_num)
        {
            md->stco.interleave_threshold_offset = offset;
        }
        
        md->stco.last_offset = offset;
    }

    md->stco.first_offset = md->stco.offsets[0];
    if(ip_seek(&parser->ip, stco_obj.end_offset, SEEK_SET) != stco_obj.end_offset)
    {
        LOG_ERROR("ip_seek(%lli) failed", stco_obj.end_offset);
        LOG_FN_EXIT();
        return ERROR_IO;
    }

    md->last_pkt_offset = md->stco.offsets[0];
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

int parse_stsc(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stsc_obj)
{
    uint32_t i = 0, sample_cnt = 0;

    LOG_FN_ENTRY();
    /*skip version(1) + flags(3)*/
    ip_skip(&parser->ip, 4);

    md->stsc.num_entries = ip_read_be32(&parser->ip);
    LOG_INFO("num_entries : %u", md->stsc.num_entries);

    if(0 == md->stsc.num_entries)
    {
        md->stsc.data = NULL;
        LOG_FN_EXIT();
        return AV_SUCCESS;
    }

    md->stsc.data = (mp4_stsc_data*)parser_malloc(sizeof(mp4_stsc_data) * (md->stsc.num_entries+1));
    if(NULL == md->stsc.data)
    {
        md->stsc.num_entries = 0;
        LOG_ERROR("malloc(%d) failed", sizeof(mp4_stsc_data) * md->stsc.num_entries);
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    sample_cnt = 0;
    for(i = 0; i < md->stsc.num_entries; i++)
    {
        md->stsc.data[i].first_chunk = ip_read_be32(&parser->ip);
        md->stsc.data[i].samples_per_chunk = ip_read_be32(&parser->ip);

        /*skip sample description index*/
        ip_skip(&parser->ip, 4);

        if(i)
        {
            sample_cnt +=(md->stsc.data[i].first_chunk - md->stsc.data[i-1].first_chunk) * md->stsc.data[i-1].samples_per_chunk;
            md->stsc.data[i].samples_so_far = sample_cnt;
        }
        else
        {
            md->stsc.data[i].samples_so_far = 0;
        }

        LOG_INFO("%u> %u, %u, %u", i, md->stsc.data[i].first_chunk, md->stsc.data[i].samples_per_chunk, md->stsc.data[i].samples_so_far);
    }
    /* Update the last index with the total number of samples
     * which is got from stsz. If it doesnt exist now it will be updated later*/
    if(md->stsz.num_entries != 0)
    {
        md->stsc.data[i].first_chunk = 0;
        md->stsc.data[i].samples_per_chunk = 0;
        md->stsc.data[i].samples_so_far = md->stsz.num_entries;

        md->stsc.samples_per_chunk = md->stsc.data[0].samples_per_chunk;
        md->stsc.range_end           = md->stsc.data[1].samples_so_far;
        md->stsc.last_index        = 0;
        md->stsc.range_start           = 0;

        LOG_INFO("stsc:%u> %u, %u, %u", i, md->stsc.data[i].first_chunk, md->stsc.data[i].samples_per_chunk, md->stsc.data[i].samples_so_far);
    }

    md->current_chunk = 0;
    md->remaining_samples_in_chunk = md->stsc.data[0].samples_per_chunk;

    LOG_FN_EXIT();
    return AV_SUCCESS;
}

/* Seconday input handle is used for windowing 
 * metadata only */
void open_secondary_input_handle(mp4_parser_t *parser)
{
    LOG_FN_ENTRY();
    /*check if secondary handle is alreay created*/
    if(parser->flag_secondary_ip == true)
    {
        LOG_FN_EXIT();
        return;
    }
    parser->secondary_ip = &parser->ip;
    parser->flag_secondary_ip = false;
    if(!ip_content_streamed(&parser->ip))
    {
        parser->secondary_ip = (struct demux_input_protocol *)parser_malloc(sizeof(struct demux_input_protocol));
        if(NULL == parser->secondary_ip)
        {
            LOG_ERROR("parser_malloc() failed");
            parser->secondary_ip = &parser->ip;
            parser->flag_secondary_ip = false;
            LOG_FN_EXIT();
            return ;
        }
        else if(ip_open_file(&parser->ip, parser->filename, parser->secondary_ip) != 0)
        {
            /*assign the master handle*/
            LOG_ERROR("ip_open_file(%s) failed", parser->filename);
            parser_free(parser->secondary_ip);
            parser->secondary_ip = &parser->ip;
            parser->flag_secondary_ip = false;
        }
        else
        {
            parser->flag_secondary_ip = true;
        }
    }
    LOG_FN_EXIT();
    return;
}

int parse_stsz(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stsz_obj)
{
    LOG_FN_ENTRY();
    /*skip version(1) + flags(3)*/
    ip_skip(&parser->ip, 4);

    md->stsz.default_sample_size = ip_read_be32(&parser->ip);
    md->stsz.num_entries = ip_read_be32(&parser->ip);
    LOG_INFO("default_sample_size:%u num_entries : %u",md->stsz.default_sample_size,  md->stsz.num_entries);

    if(0 == md->stsz.default_sample_size)
    {
        uint32_t i = 0;
        if(0 == md->stsz.num_entries)
        {
            md->stsz.sample_size = NULL;
            LOG_FN_EXIT();
            return AV_SUCCESS;
        }

        md->stsz.current_idx = 0;
        md->stsz.num_idx_loaded =  md->stsz.num_entries;
        if(md->stsz.num_entries > parser->NUM_ENTRIES_WINDOWED)
        {
            md->stsz.num_idx_loaded =  parser->NUM_ENTRIES_WINDOWED;
            open_secondary_input_handle((mp4_parser_t*)parser);
        }

        md->stsz.start_offset = ip_ftell(&parser->ip);

        md->stsz.sample_size = (uint32_t*)parser_malloc(sizeof(uint32_t) * md->stsz.num_idx_loaded);
        if(NULL == md->stsz.sample_size)
        {
            md->stsz.num_entries = 0;
            LOG_ERROR("malloc(%d) failed", sizeof(uint32_t) * md->stsz.num_idx_loaded);
            LOG_FN_EXIT();
            return ERROR_NOMEM;
        }

        for(i = 0; i < md->stsz.num_idx_loaded; i++)
        {
            md->stsz.sample_size[i] = ip_read_be32(&parser->ip);
            LOG_INFO("%u> %u", i, md->stsz.sample_size[i]);
        }
    }
    if(md->stsc.data != NULL)
    {
        /*set the number of samples in the last entry of stsc.*/
        int i = md->stsc.num_entries;
        md->stsc.data[i].first_chunk = 0;
        md->stsc.data[i].samples_per_chunk = 0;
        md->stsc.data[i].samples_so_far = md->stsz.num_entries;
        md->stsc.samples_per_chunk = md->stsc.data[0].samples_per_chunk;
        md->stsc.range_end         = md->stsc.data[1].samples_so_far;
        md->stsc.last_index        = 0;
        md->stsc.range_start       = 0;

        LOG_INFO("stsc:%u> %u, %u, %u", i, md->stsc.data[i].first_chunk, md->stsc.data[i].samples_per_chunk, md->stsc.data[i].samples_so_far);
    }
#if 0
    if(md->stts.data != NULL)
    {
        int i = md->stts.num_entries;
        /*set the last entries of stts*/
        md->stts.data[i].first_sample = md->stsz.num_entries;
    }
#endif
    if(ip_seek(&parser->ip, stsz_obj.end_offset, SEEK_SET) != stsz_obj.end_offset)
    {
        LOG_ERROR("ip_seek(%lli) failed", stsz_obj.end_offset);
        LOG_FN_EXIT();
        return ERROR_IO;
    }

    LOG_FN_EXIT();
    return AV_SUCCESS;
}

int parse_stss(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stss_obj)
{
    uint32_t i = 0;
    LOG_FN_ENTRY();
    /*skip version(1) + flags(3)*/
    ip_skip(&parser->ip, 4);

    md->stss.num_entries = ip_read_be32(&parser->ip);
    LOG_INFO("num_entries : %u", md->stss.num_entries);

    if(0 == md->stss.num_entries)
    {
        THIS_SHOULD_NOT_HAPPEN();
        md->stss.sample_number = NULL;
        LOG_FN_EXIT();
        return AV_SUCCESS;
    }

    md->stss.current_idx = 0;
    md->stss.sample_number = (uint32_t*)parser_malloc(sizeof(uint32_t) * md->stss.num_entries);
    if(NULL == md->stss.sample_number)
    {
        md->stss.num_entries = 0;
        LOG_ERROR("malloc(%d) failed", sizeof(uint32_t) * md->stss.num_entries);
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    for(i = 0; i < md->stss.num_entries; i++)
    {
        md->stss.sample_number[i] = ip_read_be32(&parser->ip);
        LOG_INFO("%u> %u", i, md->stss.sample_number[i]);
    }

    if(ip_seek(&parser->ip, stss_obj.end_offset, SEEK_SET) != stss_obj.end_offset)
    {
        LOG_ERROR("ip_seek(%lli) failed", stss_obj.end_offset);
        LOG_FN_EXIT();
        return ERROR_IO;
    }
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

/*Ctts is windowed that we'll have only some entries are read @ a time and not all
 * entries are read @ the same time.*/
int parse_ctts(const mp4_parser_t *parser, const struct track_info_s *tk, mp4_metadata *md, mp4_object stss_obj)
{
    uint32_t i = 0, sample_cnt = 0, window_number = 0,window_sample_count=0;
    LOG_FN_ENTRY();
    /*skip version(1) + flags(3)*/
    ip_skip(&parser->ip, 4);

    md->ctts.num_entries = ip_read_be32(&parser->ip);
    LOG_ERROR("num_entries : %u", md->ctts.num_entries);

    if(0 == md->ctts.num_entries)
    {
        md->ctts.data = NULL;
        LOG_FN_EXIT();
        return AV_SUCCESS;
    }

    md->ctts.num_entries_per_window = md->ctts.num_entries;

    md->ctts.total_num_windows = 1;
    if(md->ctts.num_entries >= parser->NUM_ENTRIES_WINDOWED)
    {
        md->ctts.total_num_windows = (uint32_t)(md->ctts.num_entries/parser->NUM_ENTRIES_WINDOWED + 1);
        md->ctts.num_entries_per_window = parser->NUM_ENTRIES_WINDOWED;
    }

    
    LOG_ERROR("num_windows: %u", md->ctts.total_num_windows);
    md->ctts.current_window_loaded = 0;
    md->ctts.first_sample_number_window = (uint32_t*)parser_malloc((md->ctts.total_num_windows+1)*sizeof(uint32_t));
    if(NULL == md->ctts.first_sample_number_window)
    {
        LOG_ERROR("Mallo(%u) failed",(md->ctts.total_num_windows+1)*sizeof(uint32_t) );
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    md->ctts.data = (mp4_ctts_data*)parser_malloc(sizeof(mp4_ctts_data) * (md->ctts.num_entries_per_window+1));
    if(NULL == md->ctts.data)
    {
        md->ctts.num_entries = 0;
        LOG_ERROR("malloc(%d) failed", sizeof(mp4_ctts_data) * (md->ctts.num_entries_per_window+1));
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }
    
    window_number = 0;
    md->ctts.ctts_data_offset = ip_ftell(&parser->ip);
    LOG_ERROR("ctts data offset : %lli", md->ctts.ctts_data_offset);
    for(i = 0; i < md->ctts.num_entries; i++)
    {
        uint32_t sample_count;
        int sample_offset;
        sample_count  = ip_read_be32(&parser->ip);
        sample_offset = (int)ip_read_be32(&parser->ip);
        /* Read only NUM ENTRIES WINDOWED elements into the data. The
         * other elements are read based on need*/
        if((i % md->ctts.num_entries_per_window) == 0)
        {
            md->ctts.first_sample_number_window[window_number] = sample_cnt;
            window_number++;
            LOG_INFO("windows Number %d> %u", window_number, sample_cnt);
        }
        if(i <= md->ctts.num_entries_per_window)
        {
            md->ctts.data[i].sample_offset = sample_offset;
        md->ctts.data[i].first_sample  = sample_cnt;
        }

        sample_cnt += sample_count;
        if (i <= md->ctts.num_entries_per_window)
        {
            window_sample_count = sample_cnt;
        }
        if(sample_offset < 0)
        {
            md->ctts.dts_shift = MAX(md->ctts.dts_shift, -sample_offset);
        }

        LOG_INFO("%u> %u, %d", i, md->ctts.data[i].first_sample, md->ctts.data[i].sample_offset);
    }

    if(window_number >= md->ctts.total_num_windows)
    {
        LOG_ERROR("ws: %d, %d\n", window_number, md->ctts.total_num_windows);
    }


    if (i<=md->ctts.num_entries_per_window)
    {
        md->ctts.data[i].first_sample  = window_sample_count;
    }
    else
    {
        md->ctts.data[md->ctts.num_entries_per_window].first_sample  = window_sample_count;
    }
    md->ctts.first_sample_number_window[window_number] = 0x7fffffff;
    /*set the last entries of ctts*/
    md->ctts.sample_offset = md->ctts.data[0].sample_offset;
    md->ctts.last_index = 0;
    md->ctts.range_start = 0;
    md->ctts.range_end = md->ctts.data[1].first_sample;

    LOG_FN_EXIT();
    return AV_SUCCESS;
}
int parse_stbl(mp4_parser_t *parser, struct track_info_s *tk, mp4_object stbl_obj)
{
    int ret = 0;
    mp4_object obj;
    mp4_metadata *md;
    bool flag = true;

    LOG_FN_ENTRY();
    md = (mp4_metadata*)parser_malloc(sizeof(mp4_metadata));
    if(NULL == md)
    {
        LOG_ERROR("malloc(%d) failed", sizeof(mp4_metadata));
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }
    memset(md, 0, sizeof(mp4_metadata));
    md->parser = parser;
    md->this_track = tk;

    while((ip_ftell(&parser->ip) < stbl_obj.end_offset) && (flag == true) && (0 == ret))
    {
        ret = 0;
        obj = get_mp4_object(parser);
        switch(obj.tag)
        {
            case OBJECT_TYPE_STSD:
                {
                    ret = parse_stsd(parser, tk, obj);
                    break;
                }
            case OBJECT_TYPE_STTS:
                {
                    ret = parse_stts(parser, tk, md, obj);
                    break;
                }
            case OBJECT_TYPE_STCO:
                {
                    ret = parse_stco(parser, tk, md, obj);
                    break;
                }
            case OBJECT_TYPE_CO64:
                {
                    ret = parse_co64(parser, tk, md, obj);
                    break;
                }
            case OBJECT_TYPE_STSC:
                {
                    ret = parse_stsc(parser, tk, md, obj);
                    break;
                }
            case OBJECT_TYPE_STSZ:
                {
                    ret = parse_stsz(parser, tk, md, obj);
                    break;
                }
            case OBJECT_TYPE_STSS:
                {
                    ret = parse_stss(parser, tk, md, obj);
                    break;
                }
            case OBJECT_TYPE_CTTS:
                {
                    ret = parse_ctts(parser, tk, md, obj);
                    break;
                }
            case AV_FAILURE:
                {
                    ret = ERROR_IO;
                    LOG_ERROR("Failed to read object");
                    flag = false;
                    break;
                }
            default:
                {
                    LOG_ERROR("unhandled object (type:('%s'), size:%lli)", fourcc_to_str(obj.tag), obj.size);
                    if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
                    {
                        LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
                        ret = ERROR_IO;
                        flag = false;
                    }
                    break;
                }
        }
    }

    if(0 == ret)
    {
        /* put a reference inside the track information*/
        tk->priv_data = (void*)md;

        /*add a reference into the parser*/
        if(NULL == parser->md)
        {
            parser->md = md;
        }
        else
        {
            mp4_metadata *tmp = parser->md;
            while(NULL != tmp->next)
            {
                tmp = tmp->next;
            }
            tmp->next = md;
        }
    }
    else
    {
        tk->priv_data = 0;
        free_md_data(md);
        parser_free(md);
    }
    LOG_FN_EXIT();
    return ret;
}

int parse_minf(mp4_parser_t *parser, struct track_info_s *tk, mp4_object minf_obj)
{
    int ret = 0;
    mp4_object obj;
    bool flag = true;

    LOG_FN_ENTRY();
    while((ip_ftell(&parser->ip) < minf_obj.end_offset) && (flag == true) && (ret == 0))
    {
        ret = 0;
        obj = get_mp4_object(parser);
        switch(obj.tag)
        {
            case OBJECT_TYPE_STBL:
                {
                    ret = parse_stbl(parser, tk, obj);
                    break;
                }
            case AV_FAILURE:
                {
                    LOG_ERROR("Failed to read object");
                    flag = false;
                    ret = ERROR_IO;
                    break;
                }
            default:
                {
                    LOG_ERROR("unhandled object (type:('%s'), size:%lli)", fourcc_to_str(obj.tag), obj.size);
                    if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
                    {
                        LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
                        flag = false;
                        ret = ERROR_IO;
                    }
                    break;
                }
        }
    }
    LOG_FN_EXIT();
    return ret;
}
int parse_mdia(mp4_parser_t *parser, struct track_info_s *tk, mp4_object mdia_obj)
{
    int ret = 0;
    mp4_object obj;
    bool flag = true;

    LOG_FN_ENTRY();
    while((ip_ftell(&parser->ip) < mdia_obj.end_offset) && (flag == true) && (ret == 0))
    {
        ret = 0;
        obj = get_mp4_object(parser);
        switch(obj.tag)
        {
            case OBJECT_TYPE_HDLR:
                {
                    ret = parse_hdlr(parser, tk, obj);
                    break;
                }
            case OBJECT_TYPE_MDHD:
                {
                    ret = parse_mdhd(parser, tk, obj);
                    break;
                }
            case OBJECT_TYPE_MINF:
                {
                    ret = parse_minf(parser, tk, obj);
                    break;
                }
            case AV_FAILURE:
                {
                    LOG_ERROR("Failed to read object");
                    flag = false;
                    ret = ERROR_IO;
                    break;
                }
            default:
                {
                    LOG_ERROR("unhandled object (type:('%s'), size:%lli)", fourcc_to_str(obj.tag), obj.size);
                    if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
                    {
                        LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
                        flag = false;
                        ret = ERROR_IO;
                    }
                    break;
                }
        }
    }
    LOG_FN_EXIT();
    return ret;
}
int parse_trak(mp4_parser_t *parser, mp4_object trak_obj)
{
    int ret = 0;
    mp4_object obj;
    bool flag = true;
    struct track_info_s *tk;

    LOG_FN_ENTRY();
    tk = new_track_info();
    if(NULL == tk)
    {
        LOG_ERROR("unable to allocate memory for the track");
        LOG_FN_EXIT();
        return ERROR_NOMEM;
    }

    while((ip_ftell(&parser->ip) < trak_obj.end_offset) && (flag == true) && (ret == 0))
    {
        ret = 0;
        obj = get_mp4_object(parser);
        switch(obj.tag)
        {
            case OBJECT_TYPE_TKHD:
                {
                    ret = parse_tkhd(parser, tk, obj);
                    break;
                }
            case OBJECT_TYPE_MDIA:
                {
                    ret = parse_mdia(parser, tk, obj);
                    break;
                }
            case AV_FAILURE:
                {
                    ret = ERROR_IO;
                    LOG_ERROR("Failed to read object");
                    flag = false;
                    break;
                }
            default:
                {
                    LOG_ERROR("unhandled object (type:('%s'), size:%lli) inside TRAK", fourcc_to_str(obj.tag), obj.size);
                    if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
                    {
                        LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
                        flag = false;
                        ret = ERROR_IO;
                    }
                    break;
                }
        }
    }

    if(ret == 0)
    {
        /*First compute the frame_rate then add this track into the track_list*/
        if(TRACK_TYPE_VIDEO == tk->track_type)
        {
            mp4_metadata *md = (mp4_metadata *)tk->priv_data;
            tk->u.vid.frame_rate = (double)md->stsz.num_entries*1.0/(tk->duration*1.0/tk->timescale);
#ifdef INSERT_TIMING_INFORMATION
            if(tk->flags == 1)
            {
                /*If timing info is not present then add one*/
                LOG_ERROR("time_scale : %u, units_per_tick : %u", (uint32_t)(tk->u.vid.frame_rate*1000), 1000);
                parse_av_config(tk, tk->extra_data,  tk->extra_data_size, 1000, (uint32_t)(tk->u.vid.frame_rate*1000));
            }
#endif
        }
        /*find the codec_id from the codec_tag*/
        switch(tk->track_type)
        {
            case TRACK_TYPE_VIDEO:
                {
                    tk->codec_id = find_video_codec_id(tk->codec_tag);
                    break;
                }
            case TRACK_TYPE_AUDIO:
                {
                    tk->codec_id = find_audio_codec_id(tk->codec_tag);
                    break;
                }
            case TRACK_TYPE_SUBTITLE:
            case TRACK_TYPE_UNKNOWN:
                {
                    tk->codec_id = find_subtitle_codec_id(tk->codec_tag);
                    if(tk->codec_id != INVALID_CODEC)
                    {
                        tk->track_type = TRACK_TYPE_SUBTITLE;
                        break;
                    }
                }
                /*dont break here*/
                /* FALLTHRU */
            default:
                {
                    LOG_ERROR("undefined stream type %u, tag:'%s' hence not trying to map codec id", tk->track_type, fourcc_to_str(tk->codec_tag));
                    tk->codec_id = INVALID_CODEC;
                    break;
                }
        }
        if(NULL == parser->tracks)
        {
            parser->tracks = tk;
        }
        else
        {
            struct track_info_s *tmp = parser->tracks;
            while(tmp->next != NULL)
            {
                tmp = tmp->next;
            }
            tmp->next = tk;
        }
    }
    else
    {
        /*Delete all the details of the track */
        delete_track_info(&tk);
    }
    LOG_FN_EXIT();
    return ret;
}
int parse_moov(mp4_parser_t *parser, mp4_object moov_obj)
{
    int ret = 0;
    mp4_object obj;
    bool flag = true;

    LOG_FN_ENTRY();
    while((ip_ftell(&parser->ip) < moov_obj.end_offset) && (flag == true) && (ret == 0))
    {
        ret = 0;
        obj = get_mp4_object(parser);
        switch(obj.tag)
        {
            case OBJECT_TYPE_MVHD:
                {
                    ret = parse_mvhd(parser, obj);
                    break;
                }

            case OBJECT_TYPE_TRAK:
                {
                    ret = parse_trak(parser, obj);
                    break;
                }

            case AV_FAILURE:
                {
                    LOG_ERROR("Failed to read object");
                    flag = false;
                    ret = ERROR_IO;
                    break;
                }

            default:
                {
                    LOG_ERROR("unhandled object (type:('%s'), size:%lli)", fourcc_to_str(obj.tag), obj.size);
                    if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
                    {
                        LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
                        flag = false;
                        ret = ERROR_IO;
                    }
                    break;
                }
        }
    }

    if(ip_seek(&parser->ip, moov_obj.end_offset, SEEK_SET) != moov_obj.end_offset)
    {
        flag = false;
        ret = ERROR_IO;
    }

    LOG_FN_EXIT();
    return ret;
}
#if 1
int check_if_file_is_interleaved(const mp4_parser_t *parser)
{
    int count = 0, i;
    mp4_metadata *md = parser->md;
    long long first_offset[32], interleave_threshold_offset[32];
    LOG_FN_ENTRY();
    while(md != NULL)
    {
        first_offset[count] = md->stco.first_offset;
        interleave_threshold_offset[count] = md->stco.interleave_threshold_offset;
        count++;
        LOG_ERROR("start_offet: %lli, interleave_threshold_offset: %lli", md->stco.first_offset, md->stco.interleave_threshold_offset);
        md = md->next;        
    }
    for(i = count-1; i > 0; i--)
    {
        int j;
        for(j = i-1; j >= 0; j--)
        {
            if(!((first_offset[j] > interleave_threshold_offset[i])||(interleave_threshold_offset[j] < first_offset[i])))
            {
                return 1;
            }

        }
    }
    return 0;
}
#endif


void compute_default_sample_size_for_pcm(const mp4_parser_t *parser)
{
    mp4_metadata *md = parser->md;

    LOG_FN_ENTRY();

    /* md->stsc.data[i].samples_per_chunk */
    while(md != NULL)
    {
        if(((md->this_track->codec_id & AUDIO_CODEC_ID_PCM) == AUDIO_CODEC_ID_PCM)&&(md->stsz.default_sample_size != 0))
        {
            mp4_metadata *md1 = parser->md;
            long long start_offset, end_offset;
            start_offset = get_chunk_offset(parser, md, 0);
            end_offset = get_chunk_offset(parser, md, 1);
            
            while(NULL != md1)
            {
                if(md->this_track->track_id != md1->this_track->track_id)
                {
                    long long tmp_offset = get_chunk_offset(parser, md1, 0);
                    long long tmp_offset1 = get_chunk_offset(parser, md1, md1->stco.num_entries-1);
                    if(!((tmp_offset > end_offset)|| (tmp_offset1 < start_offset)))
                    {
                        int i = 0;
                        for(i = 0; i < md1->stco.num_entries - 1; i++)
                        {
                            tmp_offset = get_chunk_offset(parser, md1, i);
                            if((tmp_offset > start_offset) && (tmp_offset < end_offset))
                            {
                                end_offset = tmp_offset;
                            }
                            else if(tmp_offset > end_offset)
                            {
                                break;
                            }
                        }
                    }
                }
                md1 = md1->next;
            }
            LOG_ERROR("old default sample size to %u", md->stsz.default_sample_size);
            md->stsz.default_sample_size = (end_offset - start_offset)/md->stsc.data[0].samples_per_chunk;
            LOG_ERROR("changing default sample size to %u = (%lli - %lli)/%u", md->stsz.default_sample_size, end_offset, start_offset, md->stsc.data[0].samples_per_chunk);
        }


        /*For some PCM sample codec_tag could be wrong. So confirm
         * it by comparing the codec_id to sample_size*/
        switch (md->this_track->codec_id) 
        {
            case AUDIO_CODEC_ID_PCM_S16LE:
            case AUDIO_CODEC_ID_PCM_S16BE:
                if (md->this_track->u.aud.sample_size == 8)
                {
                     md->this_track->codec_id= AUDIO_CODEC_ID_PCM_S8;
                }
                else if ( md->this_track->u.aud.sample_size== 24)
                {
                    md->this_track->codec_id = (md->this_track->codec_id == AUDIO_CODEC_ID_PCM_S16BE) ? AUDIO_CODEC_ID_PCM_S24BE : AUDIO_CODEC_ID_PCM_S24LE;
                }
                break;
            default:
                break;
        }

        /*Set the correct sample size*/
        switch (md->this_track->codec_id) 
        {
            case AUDIO_CODEC_ID_PCM_S16LE:
            case AUDIO_CODEC_ID_PCM_S16BE:
                 md->this_track->u.aud.sample_size = 16;
                 break;

            case AUDIO_CODEC_ID_PCM_S24LE:
            case AUDIO_CODEC_ID_PCM_S24BE:
                 md->this_track->u.aud.sample_size = 24;
                 break;

            case AUDIO_CODEC_ID_PCM_S32LE:
            case AUDIO_CODEC_ID_PCM_S32BE:
                 md->this_track->u.aud.sample_size = 32;
                 break;

            case AUDIO_CODEC_ID_PCM_S8:
                 md->this_track->u.aud.sample_size = 8;
                 break;

            default:
                break;
        }

        md = md->next;
    }
    LOG_FN_EXIT();
}

static bool is_mp4_seekable(const mp4_parser_t *parser)
{
    bool flag = false;
    mp4_metadata *md = parser->md;
    LOG_FN_ENTRY();
    while(NULL != md)
    {
        if(md->this_track->track_type == TRACK_TYPE_VIDEO)
        {
            if(md->stts.data == NULL)
            {
                LOG_INFO(" STTS data is NULL. Hence cant seek ");
            }
            else
            {
                flag = true;
            }
        }
        md = md->next;
    }

    return flag;

}

int  mp4_get_hdr(void *p_ctxt, struct parser_hdr_info *hdr)
{
    int ret = 0;
    bool flag = true, done = false;
    mp4_parser_t *parser = (mp4_parser_t *)p_ctxt;
    mp4_object obj;
    LOG_FN_ENTRY();

    ip_seek(&parser->ip, (long long)0, SEEK_SET);

    hdr->container_seekable = false;
    
    while(flag && (false == ip_is_eof(&parser->ip)) && (false == done) && (ret == 0))
    {
        ret = 0;
        obj = get_mp4_object(parser);
        switch(obj.tag)
        {

            case OBJECT_TYPE_FTYP:
                {
                    ret = parse_ftyp(parser, obj);
                    break;
                }
            case OBJECT_TYPE_MOOV:
                {
                    ret = parse_moov(parser, obj);
                    done = true;
                    break;
                }
            case OBJECT_TYPE_MDAT:
                {
                    /* There is no need to save the offset or any other information from
                     * mdat since all the offset are absoulte in mp4*/
                    LOG_INFO("we can skip MDAT object now as we parsing headers");
                    if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
                    {
                        flag = false;
                        ret = ERROR_IO;
                        LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
                    }
                    break;
                }
            case AV_FAILURE:
                {
                    LOG_ERROR("Failed to read object");
                    flag = false;
                    ret = ERROR_IO;
                    break;
                }
            default:
                {
                    LOG_ERROR("unhandled object type '%s', %lli", fourcc_to_str(obj.tag), obj.size);
                    /*TODO: Replace ip_seek with ip_skip?*/
                    if(ip_seek(&parser->ip, obj.end_offset, SEEK_SET) != obj.end_offset)
                    {
                        flag = false;
                        ret = ERROR_IO;
                        LOG_ERROR("ip_seek(%lli) failed", obj.end_offset);
                    }
                    break;
                }
        }
    }

    if((true == done) && (0 == ret))
    {
        hdr->duration = parser->duration;
        hdr->timescale = parser->timescale;
        hdr->tracks = parser->tracks;
        hdr->container_seekable = is_mp4_seekable(parser);
#if 1
        if(!ip_content_streamed(&parser->ip))
        {
            if(!check_if_file_is_interleaved(parser))
            {
                LOG_ERROR("file not intervealed");

                /* Open another handle */

                parser->dup_ip_aud = (struct demux_input_protocol *)parser_malloc(sizeof(struct demux_input_protocol));
                if(NULL == parser->dup_ip_aud)
                {
                    LOG_ERROR("parser_malloc() failed");
                    parser->dup_ip_aud = &parser->ip;
                    ret = ERROR_NOMEM;
                }
                else if(ip_open_file(&parser->ip, parser->filename, parser->dup_ip_aud) != 0)
                {
                    /*assign the master handle*/
                    LOG_ERROR("ip_open_file(%s) failed", parser->filename);
                    parser_free(parser->dup_ip_aud);
                    parser->dup_ip_aud = &parser->ip;
                }
                else
                {
                    parser->is_interleaved = false;
                }

            }
            else
            {
                LOG_ERROR("file interleaved");
            }
        }
#endif   

        compute_default_sample_size_for_pcm(parser);
        get_next_track(parser);
    }
    LOG_FN_EXIT();
    return ret;
}

int is_key_frame(mp4_metadata *md, uint32_t sample_number)
{
    int keyFrame = PKT_FLAGS_KEY_FRAME;
    LOG_FN_ENTRY();
    if(NULL != md->stss.sample_number)
    {
        keyFrame = 0;
        /*Add one to sample number as numbering starts from 1 in stss*/
        if(md->stss.sample_number[md->stss.current_idx] == (sample_number+1))
        {
            keyFrame = PKT_FLAGS_KEY_FRAME;
            md->stss.current_idx++;
            if(md->stss.current_idx == md->stss.num_entries)
            {
                md->stss.current_idx--;
            }
        }
    }
    LOG_FN_EXIT();
    return keyFrame;
}

uint32_t point_to_key_frame(const mp4_metadata *md,uint32_t sample_number,uint32_t flags)
{
    int returnValue = sample_number;
    uint32_t start, end;
    LOG_FN_ENTRY();
    if(NULL == md->stss.sample_number)
    {
    /* This may not be a problem as audio track will not have stss*/
    LOG_INFO("stss is null, this could be a audio track");
    }
    else if(sample_number== 0)
    {        
        returnValue =  md->stss.sample_number[sample_number];
    }
    else
    {
        start = 0;
        end = md->stss.num_entries-1;
        while(start <= end)
        {
          uint32_t half = start + ((end - start)>>1);
          uint32_t tmp, tmp1;
        
          if(half == 0)
          {
              returnValue =  md->stss.sample_number[end];          
              break;
          }
        
          if (((flags & (uint32_t)AVSEEK_FLAG_BACKWARD) != 0 ) && ((sample_number > 0) && (sample_number < md->stss.sample_number[1])))
          {
              returnValue = 0;
              break;
          }
                  
          tmp = md->stss.sample_number[half];
          tmp1 = md->stss.sample_number[half-1];

          if(sample_number == tmp)
          {
              returnValue =  md->stss.sample_number[half];
              break;
          }
          else if (sample_number == tmp1)
          {
              returnValue =  md->stss.sample_number[half-1];
              break;
          }
          else 
          {            
              if((sample_number < tmp) && (sample_number > tmp1))
              {
                  
                  if ((flags & (uint32_t)AVSEEK_FLAG_BACKWARD) != 0 )
                  {
                      returnValue =  md->stss.sample_number[half-1];
                      break;
                  }
                  else
                  {
                      returnValue =  md->stss.sample_number[half];
                      break;
                  }
              }
              else  if(sample_number > tmp)
              {
                  start = half+1;
              }
              else
              {
                  end = half-1;
              }
          }
        }
        if(end >= md->stss.num_entries)
        {
          THIS_SHOULD_NOT_HAPPEN();
          returnValue =  md->stss.sample_number[sample_number];
        }    
    }
    
    LOG_FN_EXIT();
    if(returnValue > 0)
    {
        returnValue--;
    }
    return returnValue;
}

int update_stss(mp4_metadata *md, uint32_t sample_number)
{
    int returnValue = AV_SUCCESS;
    uint32_t start, end;
    LOG_FN_ENTRY();
    if(NULL == md->stss.sample_number)
    {
        /* This may not be a problem as audio track will not have stss*/
        LOG_INFO("stss is null, this could be a audio track");
    }
    else if(sample_number== 0)
    {        
        md->stss.current_idx = 0;
    }
    else
    {
        start = 0;
        end = md->stss.num_entries-1;
        while(start <= end)
        {
            uint32_t half = start + ((end - start)>>1);
            uint32_t tmp, tmp1;

            if(half == 0)
            {
                break;
            }

            tmp = md->stss.sample_number[half];
            tmp1 = md->stss.sample_number[half-1];
            if((sample_number <= tmp) && (sample_number > tmp1))
            {
                md->stss.current_idx = half;
                LOG_FN_EXIT();
                return AV_SUCCESS;
            }
            else  if(sample_number > tmp)
            {
                start = half+1;
            }
            else
            {
                end = half-1;
            }
        }
        md->stss.current_idx = end;

        if(md->stss.current_idx >= md->stss.num_entries)
        {
            THIS_SHOULD_NOT_HAPPEN();
            returnValue = AV_FAILURE;
    }
    }
        
    LOG_FN_EXIT();
    return returnValue;
}

long long get_chunk_offset(const mp4_parser_t *parser, mp4_metadata *md, uint32_t chunk_number)
{
    long long offset = -1;
    LOG_FN_ENTRY();
    if(chunk_number >= md->stco.num_entries)
    {
        LOG_FN_EXIT();
        return offset;
    }
    if(NULL != md->stco.offsets)
    {
        mp4_stco *stco = &md->stco;
        if((chunk_number < stco->current_idx) || (chunk_number >= (stco->current_idx+stco->num_idx_loaded)))
        {
            int i;

            offset = chunk_number*4 + stco->start_offset;
            stco->current_idx = chunk_number;
            stco->num_idx_loaded = parser->NUM_ENTRIES_WINDOWED;
            if((chunk_number + stco->num_idx_loaded) > stco->num_entries)
            {
                stco->num_idx_loaded = stco->num_entries - chunk_number;
            }

            ip_seek(parser->secondary_ip, offset, SEEK_SET);
            for(i = 0; i < stco->num_idx_loaded; i++)
            {
                stco->offsets[i] = ip_read_be32(parser->secondary_ip);
                LOG_INFO("stco_offset[%u] = %u", i, stco->offsets[i]);
            }
        }

        offset = (long long)stco->offsets[chunk_number - stco->current_idx];
    }
    else if(NULL != md->stco.offsets_64)
    {
        mp4_stco *stco = &md->stco;
        if((chunk_number < stco->current_idx) || (chunk_number >= (stco->current_idx+stco->num_idx_loaded)))
        {
            int i;

            offset = chunk_number*8 + stco->start_offset;
            stco->current_idx = chunk_number;
            stco->num_idx_loaded = parser->NUM_ENTRIES_WINDOWED;
            if((chunk_number + stco->num_idx_loaded) > stco->num_entries)
            {
                stco->num_idx_loaded = stco->num_entries - chunk_number;
            }

            ip_seek(parser->secondary_ip, offset, SEEK_SET);
            for(i = 0; i < stco->num_idx_loaded; i++)
            {
                stco->offsets_64[i] = ip_read_be64(parser->secondary_ip);
                LOG_INFO("stco_offset[%u] = %u", i, stco->offsets[i]);
            }
        }

        offset = (long long)stco->offsets_64[chunk_number - stco->current_idx];
    }
    else
    {
        THIS_SHOULD_NOT_HAPPEN();
    }
    LOG_FN_EXIT();
    return offset;
}

uint32_t get_sample_size(const mp4_parser_t *parser, mp4_metadata *md, uint32_t sample_number)
{
    uint32_t sample_size = -1;
    LOG_FN_ENTRY();
    if(md->stsz.default_sample_size != 0)
    {
        sample_size = md->stsz.default_sample_size;
    }
    else if((NULL != md->stsz.sample_size) && (sample_number < md->stsz.num_entries))
    {
        mp4_stsz *stsz = &md->stsz;
        if((sample_number < stsz->current_idx) || (sample_number >= (stsz->current_idx+stsz->num_idx_loaded)))
        {
            int i;
            long long offset = sample_number*4 + stsz->start_offset;

            stsz->current_idx = sample_number;
            stsz->num_idx_loaded = parser->NUM_ENTRIES_WINDOWED;
            if((sample_number + stsz->num_idx_loaded) > stsz->num_entries)
            {
                stsz->num_idx_loaded = stsz->num_entries - sample_number;
            }

            if(ip_seek(parser->secondary_ip, offset, SEEK_SET) != offset)
            {
                LOG_ERROR("ip_seek(%lli) failed", offset);
                LOG_FN_EXIT();
                return -1;
            }
            for(i = 0; i < stsz->num_idx_loaded; i++)
            {
                stsz->sample_size[i] = ip_read_be32(parser->secondary_ip);
                LOG_INFO("stsz->sample_size[%u] = %u", i, stsz->sample_size[i]);
            }
        }

        sample_size = stsz->sample_size[sample_number - stsz->current_idx];
    }
    else
    {
        THIS_SHOULD_NOT_HAPPEN();
    }
    LOG_FN_EXIT();
    return sample_size;
}

uint32_t get_chunk_number(const mp4_metadata *md, const uint32_t sample_number)
{
    int i;
    LOG_FN_ENTRY();
    if(NULL == md->stsc.data)
    {
        LOG_ERROR("stsc is null");
        LOG_FN_EXIT();
        return -1;
    }
    for(i = 0; i < md->stsc.num_entries; i++)
    {
        uint32_t tmp = md->stsc.data[i].samples_so_far;
        if((sample_number >= tmp) && (sample_number < md->stsc.data[i+1].samples_so_far))
        {
            uint32_t chunk_number = md->stsc.data[i].first_chunk, first_sample_in_chunk;
            tmp = sample_number - md->stsc.data[i].samples_so_far;
            first_sample_in_chunk = md->stsc.data[i].samples_so_far;
            while(tmp >= md->stsc.data[i].samples_per_chunk)
            {
                tmp -= md->stsc.data[i].samples_per_chunk;
                first_sample_in_chunk += md->stsc.data[i].samples_per_chunk;
                chunk_number++;
            }
            LOG_INFO("chunk number : %u, sample_number: %u", chunk_number-1, sample_number);
            LOG_FN_EXIT();
            return chunk_number;
        }
    }
    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return -1;
}

long long get_sample_pts(const mp4_metadata *md, const uint32_t sample_number)
{
    int i;
    LOG_FN_ENTRY();
    if(NULL == md->stts.data)
    {
        LOG_ERROR("stsc is null");
        LOG_FN_EXIT();
        return -1;
    }
    for(i = 0; i < md->stts.num_entries; i++)
    {
        uint32_t tmp = md->stts.data[i].first_sample;
        if((sample_number >= tmp) &&  (sample_number <= md->stts.data[i+1].first_sample))
        {
            long long pts = md->stts.data[i].start_duration + md->stts.data[i].sample_delta * (sample_number - tmp);
            LOG_FN_EXIT();
            return pts;
        }
    }

    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return -1;
}

long long get_sample_offset(const mp4_parser_t *parser, mp4_metadata *md, uint32_t sample_number)
{
    int i;
    LOG_FN_ENTRY();
    if(NULL == md->stsc.data)
    {
        LOG_ERROR("stsc is null");
        LOG_FN_EXIT();
        return -1;
    }
    for(i = 0; i < md->stsc.num_entries; i++)
    {
        uint32_t tmp = md->stsc.data[i].samples_so_far;

        if((sample_number >= tmp) && (sample_number < md->stsc.data[i+1].samples_so_far))
        {
            uint32_t j = 0, chunk_number = md->stsc.data[i].first_chunk, first_sample_in_chunk;
            long long offset = 0;

            /*Find the chunk number for this sample*/
            tmp = sample_number - md->stsc.data[i].samples_so_far;
            first_sample_in_chunk = md->stsc.data[i].samples_so_far;
            while(tmp >= md->stsc.data[i].samples_per_chunk)
            {
                tmp -= md->stsc.data[i].samples_per_chunk;
                first_sample_in_chunk += md->stsc.data[i].samples_per_chunk;
                chunk_number++;
            }

            /*Compute the offset of the chunk*/
            md->current_chunk = chunk_number;
            LOG_INFO("chunk number : %u, %d", chunk_number-1, first_sample_in_chunk);
            offset = get_chunk_offset(parser, md, chunk_number-1);
            for(j = first_sample_in_chunk; j < sample_number; j++)
            {
                offset += get_sample_size(parser, md, j);
            }

            LOG_FN_EXIT();
            return offset;
        }
    }
    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return -1;
}

int update_offsets_for_sample(const mp4_parser_t *parser, mp4_metadata *md, uint32_t sample_number)
{
    int i;
    LOG_FN_ENTRY();
    if(NULL == md->stsc.data)
    {
        LOG_ERROR("stsc is null");
        LOG_FN_EXIT();
        return AV_FAILURE;
    }

    if(1 == md->stsc.num_entries)
    {
        long long offset;
        uint32_t samples_per_chunk = md->stsc.data[0].samples_per_chunk, j;

        md->current_chunk = sample_number/samples_per_chunk;
        md->remaining_samples_in_chunk = samples_per_chunk;

        offset = get_chunk_offset(parser, md, md->current_chunk);
        for(j = md->current_chunk * samples_per_chunk; j < sample_number; j++)
        {
            uint32_t size = get_sample_size(parser, md, j);
            if(size <= 0)
            {
                LOG_ERROR("get_sample_size() failed");
                LOG_FN_EXIT();
                return -1;
            }
            offset += size;
            md->remaining_samples_in_chunk--;
        }

        md->last_pkt_offset = offset;
        LOG_FN_EXIT();
        return AV_SUCCESS;
    }

    for(i = 0; i < md->stsc.num_entries; i++)
    {
        uint32_t tmp = md->stsc.data[i].samples_so_far;

        if((sample_number >= tmp) && (sample_number < md->stsc.data[i+1].samples_so_far))
        {
            uint32_t j = 0, chunk_number = md->stsc.data[i].first_chunk, first_sample_in_chunk;
            long long offset = 0;

            md->remaining_samples_in_chunk = md->stsc.data[i].samples_per_chunk;

            /*Find the chunk number for this sample*/
            tmp = sample_number - md->stsc.data[i].samples_so_far;
            first_sample_in_chunk = md->stsc.data[i].samples_so_far;
            while(tmp >= md->stsc.data[i].samples_per_chunk)
            {
                tmp -= md->stsc.data[i].samples_per_chunk;
                first_sample_in_chunk += md->stsc.data[i].samples_per_chunk;
                chunk_number++;
            }

            /*Compute the offset of the chunk*/
            md->current_chunk = chunk_number-1;
            LOG_INFO("chunk number : %u, %d", chunk_number-1, first_sample_in_chunk);
            offset = get_chunk_offset(parser, md, chunk_number-1);
            for(j = first_sample_in_chunk; j < sample_number; j++)
            {
                uint32_t size = get_sample_size(parser, md, j);
                if(size <= 0)
                {
                    LOG_ERROR("get_sample_size() failed");
                    LOG_FN_EXIT();
                    return -1;
                }
                offset += size;
                md->remaining_samples_in_chunk--;
            }

            md->last_pkt_offset = offset;
            LOG_FN_EXIT();
            return AV_SUCCESS;
        }
    }
    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return -1;
}

uint32_t update_stts_range(mp4_metadata *md, uint32_t sample_number)
{
    uint32_t start, end, tmp;
    LOG_FN_ENTRY();

    md->stts.last_index = 0;
    md->stts.range_start = 0;
    md->stts.range_end = 0;
    md->stts.sample_delta = 0;

    if(NULL == md->stts.data)
    {
        LOG_ERROR("stts is null");
        LOG_FN_EXIT();
        return AV_SUCCESS;  /* Revisit */
    }

    /*Check if the sample falls under the current window if not read the new windows*/
    if(!(sample_number >= md->stts.first_sample_number_window[md->stts.current_window_loaded]  &&
         sample_number < md->stts.first_sample_number_window[md->stts.current_window_loaded+1] ))
    {
        long long offset;
        uint32_t sample_cnt ;
        long long     duration_cnt = 0;

        int i = 0;
        LOG_INFO("we are in not in the correct window, choose the correct one");
        md->stts.current_window_loaded = -1;
        for(i = 0; i < md->stts.total_num_windows; i++)
        {
            if(sample_number >= md->stts.first_sample_number_window[i]  &&
               sample_number < md->stts.first_sample_number_window[i+1])
            {
                LOG_INFO("%d <= %d < %d",  md->stts.first_sample_number_window[i], sample_number,  md->stts.first_sample_number_window[i+1]  );
                md->stts.current_window_loaded = i;
                break;
            }
        }

        if(md->stts.current_window_loaded == -1)
        {
            LOG_ERROR("wrong window is chosen");
            LOG_FN_EXIT();
            return AV_FAILURE;
        }

        LOG_INFO("new windows number %d, sample_number: %u, first sample: %u", md->stts.current_window_loaded, sample_number, md->stts.first_sample_number_window[i]);

        offset = md->stts.stts_data_offset+md->stts.current_window_loaded*md->stts.num_entries_per_window*8;
        if(ip_seek(md->parser->secondary_ip, offset ,SEEK_SET) != offset)
        {
            LOG_ERROR("ip_seek(%lli) failed", offset);
            LOG_FN_EXIT();
            return ERROR_IO;
        }

        sample_cnt = md->stts.first_sample_number_window[md->stts.current_window_loaded];
        duration_cnt = md->stts.first_sample_time_offset[md->stts.current_window_loaded];

        md->stts.num_entries_in_window = MIN(md->stts.num_entries - md->stts.num_entries_per_window*md->stts.current_window_loaded,md->stts.num_entries_per_window);

        for(i = 0; i <= md->stts.num_entries_in_window; i++)
        {
            uint32_t sample_count, sample_delta;
            sample_count  = ip_read_be32(md->parser->secondary_ip);
            sample_delta = ip_read_be32(md->parser->secondary_ip);

            md->stts.data[i].start_duration = duration_cnt;
            md->stts.data[i].first_sample  = sample_cnt;

            md->stts.data[i].sample_count = sample_count;
            md->stts.data[i].sample_delta = sample_delta;

            sample_cnt += sample_count;
            duration_cnt += sample_delta * sample_count;

            LOG_INFO("%u> %u, %d", i, md->stts.data[i].first_sample, md->stts.data[i].sample_delta);
        }

        if (md->stts.num_entries_in_window < md->stts.num_entries_per_window )
        {
            /* Should we do anything for the last window ? */
        }

        md->stts.data[i].first_sample  = sample_cnt;

    }

    start = 0;
    end = md->stts.num_entries_in_window;

    while(start <= end)
    {
        uint32_t half = start + ((end - start)>>1);
        uint32_t first_sample = md->stts.data[half].first_sample;
        uint32_t sample_count = md->stts.data[half].sample_count;
        tmp = half;
        if((sample_number >= first_sample) && (sample_number < (first_sample + sample_count)))
        {
            md->stts.last_index    = half;
            md->stts.range_start   = first_sample;
            md->stts.range_end     = first_sample + sample_count;
            md->stts.sample_delta  = md->stts.data[md->stts.last_index].sample_delta;
            md->last_pts           = md->stts.data[half].start_duration + md->stts.data[half].sample_delta * (sample_number - first_sample);
            md->pts_in_msec        = (uint32_t)(md->last_pts *1000.0/md->this_track->timescale);

            /*decide how many seconds of data to give*/
            md->end_duration       = (long long)(md->last_pts + md->this_track->timescale * (NUM_MSECS_DATA/1000.0));
            LOG_FN_EXIT();
            return AV_SUCCESS;
        }
        else  if(sample_number > first_sample)
        {
            start = half+1;
        }
        else
        {
            end = half-1;
        }
    }

    if((sample_number >= md->stts.data[start].first_sample) && (sample_number < md->stts.data[start+1].first_sample))
    {
        md->stts.last_index    = start;
        md->stts.range_start   = md->stts.data[start].first_sample;
        md->stts.range_end     = md->stts.data[start+1].first_sample;
        md->stts.sample_delta  = md->stts.data[md->stts.last_index].sample_delta;
        md->last_pts           = md->stts.data[start].start_duration + md->stts.data[start].sample_delta * (sample_number - md->stts.data[tmp].first_sample);
        md->pts_in_msec        = (uint32_t)(md->last_pts *1000.0/md->this_track->timescale);

        /*decide how many seconds of data to give*/
        md->end_duration       = (long long)(md->last_pts + md->this_track->timescale * (NUM_MSECS_DATA/1000.0));

        LOG_FN_EXIT();
        return AV_SUCCESS;
    }

    if((sample_number > 0) && (md->stts.num_entries_per_window == 1))
    {
        /* This means there is only 1 entry in stts and only 1 sample with sample delta */
        
        md->last_pts = 0;
        md->pts_in_msec = 0;
        md->end_duration =(long long)(md->this_track->timescale*(NUM_MSECS_DATA/1000.0));
        md->stts.range_start = 0;
        md->stts.range_end = md->stts.data[0].sample_count;
        md->stts.sample_delta = md->stts.data[0].sample_delta;        
        LOG_FN_EXIT();    
        return AV_SUCCESS;
    }

    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return AV_FAILURE;
}
uint32_t update_stsc_range(mp4_metadata *md, uint32_t sample_number)
{
    uint32_t start, end;
    LOG_FN_ENTRY();
    if(NULL == md->stsc.data)
    {
        LOG_ERROR("stsc is null");
        LOG_FN_EXIT();
        return -1;
    }

    start = 0;
    end = md->stsc.num_entries;

    while(start <= end)
    {
        uint32_t half = start + ((end - start)>>1);
        uint32_t tmp = md->stsc.data[half].samples_so_far;

        if((sample_number >= tmp) && (sample_number < md->stsc.data[half+1].samples_so_far))
        {
            md->stsc.last_index   = half;
            md->stsc.range_start      = md->stsc.data[half].samples_so_far;
            md->stsc.range_end      = md->stsc.data[half+1].samples_so_far;
            md->stsc.samples_per_chunk = md->stsc.data[half].samples_per_chunk;
            LOG_FN_EXIT();
            return AV_SUCCESS;
        }
        else  if(sample_number > tmp)
        {
            start = half+1;
        }
        else
        {
            end = half-1;
        }
    }

    if((sample_number > 0) && (md->stsc.data[0].samples_per_chunk == 1) && (md->stsc.num_entries == 1 ))
    {
        /* This means there is only 1 chunk/entry in stsc and only 1 sample per chunk   */

        md->stsc.samples_per_chunk = md->stsc.data[0].samples_per_chunk;
        md->stsc.range_end         = md->stsc.data[1].samples_so_far;
        md->stsc.last_index        = 0;
        md->stsc.range_start       = 0;
        LOG_FN_EXIT();
        return AV_SUCCESS;

    }
    
    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return AV_FAILURE;
}
uint32_t get_num_samples_in_chunk(mp4_metadata *md, uint32_t sample_number)
{
    mp4_stsc *stsc = &(md->stsc);

    LOG_FN_ENTRY();
    if((sample_number >= stsc->range_start) && (sample_number < stsc->range_end))
    {
        LOG_FN_EXIT();
        return stsc->samples_per_chunk;
    }

    stsc->last_index++;
    if(stsc->last_index < stsc->num_entries)
    {
        stsc->range_start      = stsc->data[stsc->last_index].samples_so_far;
        stsc->range_end      = stsc->data[stsc->last_index+1].samples_so_far;
        stsc->samples_per_chunk = stsc->data[stsc->last_index].samples_per_chunk;

        if((sample_number >= stsc->range_start) && (sample_number < stsc->range_end))
        {
            LOG_FN_EXIT();
            return stsc->samples_per_chunk;
        }

        /* Control should not come here. This is error recover */
        LOG_ERROR("Error recovered. Please report back with the sample");
        update_stsc_range(md, sample_number);
        LOG_FN_EXIT();
        return stsc->samples_per_chunk;
    }

    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return -1;
}

uint32_t update_ctts_range(mp4_metadata *md, uint32_t sample_number)
{
    int32_t start, end;
    LOG_FN_ENTRY();
    if(NULL == md->ctts.data)
    {
        LOG_INFO("this may not a problem as ctts is not mandotary");
        LOG_FN_EXIT();
        return AV_SUCCESS;
    }

    /*Check if the sample falls under the current window if not read the new windows*/
    if(!(sample_number >= md->ctts.first_sample_number_window[md->ctts.current_window_loaded]  &&
         sample_number < md->ctts.first_sample_number_window[md->ctts.current_window_loaded+1] ))
    {
        long long offset;
        uint32_t sample_cnt ;
        int i = 0;
        LOG_INFO("we are in not in the correct window, choose the correct one");
        md->ctts.current_window_loaded = -1;
        for(i = 0; i < md->ctts.total_num_windows; i++)
        {
            if(sample_number >= md->ctts.first_sample_number_window[i]  &&
               sample_number < md->ctts.first_sample_number_window[i+1])
            {
                LOG_INFO("%d <= %d < %d",  md->ctts.first_sample_number_window[i], sample_number,  md->ctts.first_sample_number_window[i+1]  );
                md->ctts.current_window_loaded = i;
                break;
            }
        }

        if(md->ctts.current_window_loaded == -1)
        {
            LOG_ERROR("wrong window is chosen");
            LOG_FN_EXIT();
            return AV_FAILURE;
        }

        LOG_INFO("new windows number %d, sample_number: %u, first sample: %u", md->ctts.current_window_loaded, sample_number, md->ctts.first_sample_number_window[i]);        

        offset = md->ctts.ctts_data_offset+md->ctts.current_window_loaded*md->ctts.num_entries_per_window*8;
        if(ip_seek(md->parser->secondary_ip, offset ,SEEK_SET) != offset)
        {
            LOG_ERROR("ip_seek(%lli) failed", offset);
            LOG_FN_EXIT();
            return ERROR_IO;
        }

        sample_cnt = md->ctts.first_sample_number_window[md->ctts.current_window_loaded];
        for(i = 0; i < md->ctts.num_entries_per_window; i++)
        {
            uint32_t sample_count;
            int sample_offset;
            sample_count  = ip_read_be32(md->parser->secondary_ip);
            sample_offset = (int)ip_read_be32(md->parser->secondary_ip);
            
            md->ctts.data[i].sample_offset = sample_offset;
            md->ctts.data[i].first_sample  = sample_cnt;

            sample_cnt += sample_count;

            LOG_INFO("%u> %u, %d", i, md->ctts.data[i].first_sample, md->ctts.data[i].sample_offset);
        }

        md->ctts.data[i].first_sample  = sample_cnt;
        
    }

    start = 0;
    end = md->ctts.num_entries_per_window;

    while(start <= end)
    {
        uint32_t half = end - start;
        uint32_t tmp;
        half >>= 1; 
        half += start;  /* Effectively half = start + (end - start)/2 */
        tmp = md->ctts.data[half].first_sample;

        if((sample_number >= tmp) && (sample_number < md->ctts.data[half+1].first_sample))
        {
            md->ctts.last_index    = half;
            md->ctts.range_start   = md->ctts.data[half].first_sample;
            md->ctts.range_end     = md->ctts.data[half+1].first_sample;
            md->ctts.sample_offset = md->ctts.data[half].sample_offset;

            LOG_FN_EXIT();
            return AV_SUCCESS;
        }
        else  if(sample_number > tmp)
        {
            start = half+1;
        }
        else
        {
            end = half-1;
        }
    }

    if((sample_number >= md->ctts.data[start].first_sample) && (sample_number < md->ctts.data[start+1].first_sample))
    {
        md->ctts.last_index    = start;
        md->ctts.range_start   = md->ctts.data[start].first_sample;
        md->ctts.range_end     = md->ctts.data[start+1].first_sample;
        md->ctts.sample_offset = md->ctts.data[start].sample_offset;

        LOG_FN_EXIT();
        return AV_SUCCESS;
    }

    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return AV_FAILURE;
}
uint32_t get_ctts_value(mp4_metadata *md, uint32_t sample_number)
{
    mp4_ctts *ctts = &(md->ctts);

    LOG_FN_ENTRY();
    if(ctts->data == NULL)
    {
        /*This is not an error as ctts is not mandatory*/
        LOG_FN_EXIT();
        return AV_SUCCESS;
    }
   do
    {
    if((sample_number >= ctts->range_start) && (sample_number < ctts->range_end))
    {
        LOG_FN_EXIT();
        return ctts->sample_offset+ctts->dts_shift;
    }

    ctts->last_index++;

    if(ctts->last_index < md->ctts.num_entries_per_window)
    {
        ctts->range_start       = ctts->data[ctts->last_index].first_sample;
        ctts->range_end         = ctts->data[ctts->last_index+1].first_sample;
        ctts->sample_offset     = ctts->data[ctts->last_index].sample_offset;

        if((sample_number >= ctts->range_start) && (sample_number < ctts->range_end))
        {
            LOG_FN_EXIT();
            return ctts->sample_offset+ctts->dts_shift;
        }

        update_ctts_range(md, sample_number);
        LOG_FN_EXIT();
        return ctts->sample_offset+ctts->dts_shift;
    }
    else
    {
        LOG_INFO("last_index is >= %u hence update is required", ctts->last_index);
        if(update_ctts_range(md, sample_number) != AV_SUCCESS)
        {
            return 0;
        }
    }
    }while (1);
    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return AV_FAILURE;
}

uint32_t get_sample_duration(mp4_metadata *md, uint32_t sample_number)
{
    mp4_stts *stts = &(md->stts);

    LOG_FN_ENTRY();

   do
    {
    if((sample_number >= stts->range_start) && (sample_number < stts->range_end))
    {
        LOG_FN_EXIT();
        return stts->sample_delta;
    }

    stts->last_index++;
    if(stts->last_index < md->stts.num_entries_per_window)
    {
        stts->range_start      = stts->data[stts->last_index].first_sample;
        stts->range_end      = stts->data[stts->last_index].first_sample + stts->data[stts->last_index].sample_count;
        stts->sample_delta = stts->data[stts->last_index].sample_delta;

        if((sample_number >= stts->range_start) && (sample_number < stts->range_end))
        {
            LOG_FN_EXIT();
            return stts->sample_delta;
        }
        update_stts_range(md, sample_number);
        LOG_FN_EXIT();
        return stts->sample_delta;
    }
    else
    {
        LOG_INFO("last_index is >= %u hence update is required", stts->last_index);
        if(update_stts_range(md, sample_number) != AV_SUCCESS)
        {
            return 0;
        }
    }
    }while(1);
    THIS_SHOULD_NOT_HAPPEN();
    LOG_FN_EXIT();
    return -1;
}

int point_to_sample(const mp4_parser_t *parser, mp4_metadata *md, uint32_t current_sample)
{
    LOG_FN_ENTRY();
    if(md->current_sample == current_sample)
    {
       LOG_FN_EXIT();
       return AV_SUCCESS;
    }
    md->current_sample = current_sample;
    update_stts_range(md, current_sample);
    update_ctts_range(md, current_sample);
    update_stsc_range(md, current_sample);
    update_stss(md, current_sample);
    update_offsets_for_sample(parser, md, current_sample);
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

/* This function updates the current track meta data and then chooses the next 
 * track from which the frames must be given*/
void get_next_track(mp4_parser_t *parser)
{
    uint32_t        pts_in_ms = INVALID_PTS;
    long long        off1, off2;
    mp4_metadata    *tmp = parser->current_md, *md_low_pts = NULL;

    LOG_FN_ENTRY();

    /* Update the current track information if necessary*/
    if((NULL != tmp) && (0 == tmp->remaining_samples_in_chunk))
    {
        tmp->pts_in_msec = (uint32_t)(tmp->last_pts *1000.0/tmp->this_track->timescale);
        if(tmp->current_sample < tmp->stsz.num_entries)
        {
            tmp->current_chunk++;
            tmp->last_pkt_offset  = (long long)get_chunk_offset(parser, tmp, tmp->current_chunk);
            tmp->remaining_samples_in_chunk = get_num_samples_in_chunk(tmp,tmp->current_sample);
            if(0 >= tmp->remaining_samples_in_chunk)
            {
                THIS_SHOULD_NOT_HAPPEN();
                parser->current_md = NULL;
                LOG_FN_EXIT();
                return;
            }
        }
        else
        {
            /*Give one second of data. tmp->timescale refers to pts of 1 Sec*/
            tmp->end_duration = 0;
            tmp->pts_in_msec = INVALID_PTS;
            tmp->disabled = true;
        }
    }
    if((NULL != tmp) && (tmp->end_duration < tmp->last_pts))
    {
        /*Give (NUM_MSES_DATA) second of data. tmp->timescale refers to pts of 1 Sec*/
        tmp->end_duration = (long long)(tmp->last_pts + tmp->this_track->timescale * (NUM_MSECS_DATA/1000.0));
        tmp->pts_in_msec = (uint32_t)(tmp->last_pts *1000.0/tmp->this_track->timescale);
    }
    if((NULL != tmp) && (tmp->num_bytes_given >= NUM_BYTES_TO_GIVE))
    {
        LOG_ERROR("track data given : %d", tmp->num_bytes_given);
        tmp->num_bytes_given = -1;
        /*Give (NUM_MSEC_DATA/1000) second of data. tmp->timescale refers to pts of 1 Sec*/
        tmp->end_duration =(long long)(tmp->last_pts + tmp->this_track->timescale * (NUM_MSECS_DATA/1000.0));
        tmp->pts_in_msec = (uint32_t)(tmp->last_pts *1000.0/tmp->this_track->timescale);
    }
    /*END of track information updatation*/

    /*Find the track whose chunk comes first*/
    off1 = 0;
    tmp = parser->md;
    parser->current_md = NULL;
    while(NULL != tmp)
    {
        if(tmp->disabled != true)
        {
            if(tmp->pts_in_msec < pts_in_ms)
            {
                pts_in_ms = tmp->pts_in_msec;
                md_low_pts = tmp;
            }
            /*Choose only those chunks which have atleast one packet in them*/
            if(tmp->current_sample < tmp->stsz.num_entries)
            {
                off2 = (long long)get_chunk_offset(parser, tmp, tmp->current_chunk);
                if((!off1) || (off2 < off1))
                {
                    off1 = off2;
                    parser->current_md = tmp;
                }
            }
            else
            {
                tmp->remaining_samples_in_chunk = 0;
            }
        }
        if(tmp->num_bytes_given != -1)
        {
            tmp->num_bytes_given = 0;
        }
        tmp = tmp->next;
    }

    if((parser->current_md) && (parser->current_md->num_bytes_given == -1))
    {
        /* if we are here, then one of track has given more than 1MB of data.
         * SO make sure the other decoder dont strave by making sure
         * the high bitrate streams always lags in PTS*/
        parser->current_md->num_bytes_given = 0;
        parser->current_md = md_low_pts;
        LOG_INFO("change track if necessary");
    }
    else if((parser->current_md) && (parser->current_md->pts_in_msec - md_low_pts->pts_in_msec) >= (NUM_MSECS_DATA))
    {
        parser->current_md = md_low_pts;
        parser->current_md->num_bytes_given = 0;
    }
}


int get_packet(mp4_parser_t *parser, struct media_packet *pkt)
{
    int             returnValue = AV_FAILURE;
    long long       offset, pts;
    mp4_metadata    *md = parser->current_md;
    uint32_t        sample_number, size;
    int             ctts_offset = 0;
    bool           try_again = false;
    bool           usual_handling = true;
    LOG_FN_ENTRY();

    /*Choose the track from which data should be given if one of these conditions are met.
     * 1. The current track is NULL. happens when we read the first packet
     * 2. When we run out of samples in the chunk.
     * 3. When we have finished the quota (normally 1.5 seconds of data) and its time to get a new quota 
     * 4. If we have given too much of data from the same tracks. (normally 2MB of data)
     * */

    /*
          The 4th condition is removed as the third condition is sufficient to handle the swtich between the tracks to have a balance in giving the Audio 
          and Video packets. 
  
       */
    if( (NULL == md) || (md->remaining_samples_in_chunk == 0) || (md->end_duration <= md->last_pts))
    {
        get_next_track(parser);
    }

    do
    {
        try_again = false;
        md = parser->current_md;
        if(NULL == md)
        {
            /*EOF reached*/
            LOG_FN_EXIT();
            return ERROR_EOF;
        }

        /*Get the current sample to be given*/
        sample_number = md->current_sample++;
        if(sample_number >= md->stsz.num_entries)
        {
            md->remaining_samples_in_chunk = 0;
            LOG_ERROR("samples exhausted in track %d, sample_number : %u", md->this_track->track_id, sample_number);
            get_next_track(parser);
            try_again = true;
        }
    }while(try_again == true);

    offset  = md->last_pkt_offset;
    size    = get_sample_size(parser, md, sample_number);    
    pts     = md->last_pts;

    ctts_offset = get_ctts_value(md, sample_number);

    /* If the default_sample_size is set then we should give multiple packets 
     * together if the size is very less irrespective of weater it is PCM codec
     * or not*/

    if(/*((md->this_track->codec_id & AUDIO_CODEC_ID_PCM) == AUDIO_CODEC_ID_PCM)  && */
               (md->stsz.default_sample_size != 0) && (md->stsz.default_sample_size < 64))
    {
        uint32_t num_samples_to_give;

        pts = get_sample_pts(md, sample_number);
        num_samples_to_give = 1024;

        if(md->remaining_samples_in_chunk <= num_samples_to_give)
        {
            num_samples_to_give = md->remaining_samples_in_chunk;
            md->remaining_samples_in_chunk = 1;
        }
        else
        {
            md->remaining_samples_in_chunk -= (num_samples_to_give);
            md->remaining_samples_in_chunk++;
        }
        md->current_sample += (num_samples_to_give - 1);
        md->last_pts        = get_sample_pts(md, md->current_sample);

        size = (num_samples_to_give * get_sample_size(parser, md, md->current_sample));
    }

    LOG_INFO("offset: %lli, size:%u, pts:%lli, track_id:%u", offset, size, pts, md->this_track->track_id);

    md->num_bytes_given += size;
    md->last_pts        += get_sample_duration(md, sample_number);
    md->last_pkt_offset += size;

    md->remaining_samples_in_chunk--;

    if((offset != -1) && (size > 0))
    {
        pkt->track_id    = md->this_track->track_id;
        pkt->pts         = pts+ctts_offset;
        pkt->dts         = pts;
        pkt->pos         = offset;
        pkt->packet_size = size;
        pkt->packet_data = (uint8_t*)parser_malloc(size);
        pkt->flags       = is_key_frame(md, sample_number);
        if(NULL == pkt->packet_data)
        {
            LOG_ERROR("malloc(%u) failed", size);
            LOG_FN_EXIT();
            return ERROR_NOMEM;
        }

        if(!ip_content_streamed(&parser->ip))
        {
            usual_handling = false;
            if((parser->is_interleaved == false) && (md->this_track->track_type != TRACK_TYPE_VIDEO))
            {
                if(ip_seek(parser->dup_ip_aud, offset, SEEK_SET) != offset)
                {
                    LOG_ERROR("ip_seek(%lli) failed", offset);
                    parser_free(pkt->packet_data);
                    pkt->packet_data = NULL;
                    LOG_FN_EXIT();
                    return ERROR_IO;
                }
                if(ip_read_n_bytes(parser->dup_ip_aud, pkt->packet_data, size) != size)
                {
                    parser_free(pkt->packet_data);
                    pkt->packet_data = NULL;
                    LOG_ERROR("ip_read(%d) failed", size);
                    LOG_FN_EXIT();
                    return ERROR_IO;
                }
            }
            else
            {
                usual_handling = true;
            }

        }
        else
        {
            usual_handling = true;
        }

        if (usual_handling == true )
        {
        if(ip_seek(&parser->ip, offset, SEEK_SET) != offset)
        {
            LOG_ERROR("ip_seek(%lli) failed", offset);
            parser_free(pkt->packet_data);
            pkt->packet_data = NULL;
            LOG_FN_EXIT();
            return ERROR_IO;
        }
        if(ip_read_n_bytes(&parser->ip, pkt->packet_data, size) != size)
        {
            parser_free(pkt->packet_data);
            pkt->packet_data = NULL;
            LOG_ERROR("ip_read(%d) failed", size);
            LOG_FN_EXIT();
            return ERROR_IO;
        }
        }

        returnValue = 0;
    }
    else
    {
        THIS_SHOULD_NOT_HAPPEN();
    }
    LOG_FN_EXIT();
    return returnValue;
}

int  mp4_demux(void *p_ctxt, struct media_packet *pkt)
{
    int ret;
    mp4_parser_t *parser = (mp4_parser_t *)p_ctxt;
    LOG_FN_ENTRY();
    memset(pkt, 0, sizeof(struct media_packet));
    ret = get_packet(parser, pkt);
    LOG_FN_EXIT();
    return ret;
}

int mp4_shutdown(void **p_ctxt)
{
    mp4_parser_t **parser = (mp4_parser_t **)p_ctxt;
    LOG_FN_ENTRY();

    if(NULL != (*parser)->md)
    {
        mp4_metadata *md, *tmp;
        md = (*parser)->md;
        while(NULL != md)
        {
            tmp = md->next;
            free_md_data(md);
            parser_free(md);
            md = tmp;
        }
    }

    if(NULL != (*parser)->tracks)
    {
        struct track_info_s *tmp = (*parser)->tracks, *tmp1;
        while(NULL != tmp)
        {
            tmp1 = tmp->next;
            delete_track_info(&tmp);
            tmp = tmp1;
        }
    }

    if((*parser)->flag_secondary_ip)
    {
        ip_close_file((*parser)->secondary_ip);
        parser_free((*parser)->secondary_ip);
    }
    if((*parser)->dup_ip_aud)
    {
         if( (*parser)->dup_ip_aud != &(*parser)->ip)
        {    ip_close_file((*parser)->dup_ip_aud);
            parser_free((*parser)->dup_ip_aud);
        }
    } 
    parser_free(*parser);
    *parser = NULL;
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

uint32_t get_sample_number(const mp4_parser_t *parser, mp4_metadata *md, long long milli_second_seek)
{
    uint32_t sample_number = AV_FAILURE, start, end;
    long long  scaled_seek_point = 0;

    LOG_FN_ENTRY();
    if(milli_second_seek == 0)
    {
        /*LOG_FN_EXIT();
          return sample number 0 for the 0th second*/
        LOG_FN_EXIT();
        return 0;
    }

    mp4_stts  *stts = (mp4_stts*)(&md->stts);
    /*convert milli_second_seek to scaled duration of this track*/
    scaled_seek_point = (long long)((milli_second_seek * md->this_track->timescale * 1.0)/1000.0);

    if(stts->num_entries == 1)
    {
        LOG_ERROR("scaled_seek_point : %lli, ms: %lli", scaled_seek_point,milli_second_seek);
        sample_number = stts->data[0].first_sample + (scaled_seek_point + stts->data[0].sample_delta - 1)/stts->data[0].sample_delta;
    }
    else
    {
    /*Check if the sample falls under the current window if not read the new windows*/
    if(!(scaled_seek_point >= md->stts.first_sample_time_offset[md->stts.current_window_loaded]  &&
         scaled_seek_point < md->stts.first_sample_time_offset[md->stts.current_window_loaded+1] ))

    {
            long long offset;
            uint32_t sample_cnt ;
            long long     duration_cnt = 0;
    
            int i = 0;
            LOG_INFO("we are in not in the correct window, choose the correct one");
            md->stts.current_window_loaded = -1;
            for(i = 0; i < md->stts.total_num_windows; i++)
            {
                if(scaled_seek_point >= md->stts.first_sample_time_offset[i]  &&
                   scaled_seek_point < md->stts.first_sample_time_offset[i+1])
                {
                    LOG_INFO("%lli <= %lli < %lli",  md->stts.first_sample_time_offset[i], scaled_seek_point,  md->stts.first_sample_time_offset[i+1]  );
                    md->stts.current_window_loaded = i;
                    break;
                }
            }
    
            if(md->stts.current_window_loaded == -1)
            {
                LOG_ERROR("wrong window is chosen");
                LOG_FN_EXIT();
                return AV_FAILURE;
            }
    
            LOG_INFO("new windows number %d, scaled_seek_point: %lli, first sample: %lli", md->stts.current_window_loaded, scaled_seek_point, md->stts.first_sample_time_offset[i]);
    
            offset = md->stts.stts_data_offset+md->stts.current_window_loaded*md->stts.num_entries_per_window*8;
            if(ip_seek(md->parser->secondary_ip, offset ,SEEK_SET) != offset)
            {
                LOG_ERROR("ip_seek(%lli) failed", offset);
                LOG_FN_EXIT();
                return ERROR_IO;
            }
    
            sample_cnt = md->stts.first_sample_number_window[md->stts.current_window_loaded];
            duration_cnt = md->stts.first_sample_time_offset[md->stts.current_window_loaded];
            md->stts.num_entries_in_window = MIN(stts->num_entries - md->stts.num_entries_per_window*md->stts.current_window_loaded,md->stts.num_entries_per_window);

            for(i = 0; i <= md->stts.num_entries_in_window; i++)
            {
                uint32_t sample_count, sample_delta;
                sample_count  = ip_read_be32(md->parser->secondary_ip);
                sample_delta = ip_read_be32(md->parser->secondary_ip);
    
                md->stts.data[i].start_duration = duration_cnt;
                md->stts.data[i].first_sample  = sample_cnt;
    
                md->stts.data[i].sample_count = sample_count;
                md->stts.data[i].sample_delta = sample_delta;
    
                sample_cnt += sample_count;
                duration_cnt += sample_delta * sample_count;
    
                LOG_INFO("%u> %u, %d", i, md->stts.data[i].first_sample, md->stts.data[i].sample_delta);
            }
    
            md->stts.data[i].first_sample  = sample_cnt;
    
    }


        start = 0;
        end = stts->num_entries_in_window-1;

        while(start <= end)
        {
            uint32_t half = start + ((end - start)>>1);

            if((scaled_seek_point >= stts->data[half].start_duration) && (scaled_seek_point < stts->data[half+1].start_duration))
            {
                sample_number = stts->data[half].first_sample + (scaled_seek_point -stts->data[half].start_duration)/stts->data[half].sample_delta;
                LOG_FN_EXIT();
                return sample_number;
            }
            else if(scaled_seek_point > stts->data[half].start_duration)
            {
                start = half+1;
            }
            else
            {
                end = half-1;
            }
        }
    }

    LOG_FN_EXIT();
    return sample_number;
}

int mp4_seek(void *p_ctxt, long long milli_second_seek, uint32_t flags)
{
    uint32_t sample_number;
    mp4_parser_t *parser = (mp4_parser_t *)p_ctxt;
    mp4_metadata *md = parser->md;
    mp4_metadata *temp_md = parser->md;
    
    
    LOG_FN_ENTRY();

    while(NULL != md)
    {
        if(md->this_track->track_type == TRACK_TYPE_VIDEO)
        {
        sample_number = get_sample_number(parser, md, milli_second_seek);
        if(sample_number == AV_FAILURE)
        {
#if 0            
            LOG_ERROR("get_sample_number(%llims) failed", milli_second_seek);
            LOG_FN_EXIT();
            return ERROR_INVAL;
#endif
            LOG_ERROR("disabling track number %d\n", md->this_track->track_id);
            md->disabled = true;
        }
        else
        {

            if ((flags & (uint32_t)AVSEEK_FLAG_ANY) == 0 )
            {            
                sample_number = point_to_key_frame(md,sample_number,flags);
            }
        }

            {
                long long actual_pts;
                        
                /* if we do have video ES
                  2. Compute sample frame time of key - using get_sample_pts and we need to be aware and scaling back to milliseconds
                  3. work as usual for other ES */
            
                actual_pts = get_sample_pts(md, sample_number);
                milli_second_seek = ((actual_pts * 1000.0))/((md->this_track->timescale *1.0)) ;
            
            }


        if((md->current_sample != sample_number))
        {
            md->disabled = false;            
            md->remaining_samples_in_chunk = 0;
            md->end_duration = 0;
            md->last_pts = 0;
            md->num_bytes_given = 0;
            md->pts_in_msec = 0;
            point_to_sample(parser, md, sample_number);            
        }
        }
        md = md->next;
    }

    /* use the sample_number which is got for video and run for other tracks */
    /* here its assumed that there is only one video track */
    
    while(NULL != temp_md)
    {


        sample_number = get_sample_number(parser, temp_md, milli_second_seek);
        if(sample_number == AV_FAILURE)
        {
        #if 0            
            LOG_ERROR("get_sample_number(%llims) failed", milli_second_seek);
            LOG_FN_EXIT();
            return ERROR_INVAL;
        #endif
            LOG_ERROR("disabling track number %d\n", temp_md->this_track->track_id);
            temp_md->disabled = true;
        }

        
        if((temp_md->current_sample != sample_number) && (temp_md->this_track->track_type != TRACK_TYPE_VIDEO))
        {
            temp_md->disabled = false;            
            temp_md->remaining_samples_in_chunk = 0;
            temp_md->end_duration = 0;
            temp_md->last_pts = 0;
            temp_md->num_bytes_given = 0;
            temp_md->pts_in_msec = 0;
            point_to_sample(parser, temp_md, sample_number);            
        }
        temp_md = temp_md->next;
    }
    
    LOG_FN_EXIT();
    return AV_SUCCESS;
}

struct av_parser_registry_ctrl_t mp4_demux_ctrl =
{
    .mime = {'m','p','4','\0'},
    .probe = mp4_probe,
    .init  = mp4_init,
    .get_hdr = mp4_get_hdr,
    .demux = mp4_demux,
    .shutdown = mp4_shutdown,
    .seek = mp4_seek
};
