#include "SSTSBuilder.h"


#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <cstring>

#define BITS_30_TO_32 ((int64_t)0x1C0000000ULL)
#define SHIFT_B32_TO_B3 (29)
#define BITS_15_TO_29 ((int64_t)0x3FFF8000)
#define SHIFT_B29_TO_B15 (14)
#define BITS_0_TO_14  ((int64_t)0x00007FFF)

static struct
{
    int64_t        pts;
    size_t        length;
} a_table[1024];

static struct
{
    int64_t        pts;
    int64_t        dts;
    size_t        length;
    /* dts oneday? */
} v_table[1024];

static uint8_t    a_buffer[   256*1024];
static uint8_t    v_buffer[16*1024*1024];
static off_t      a_ptr;
static off_t      v_ptr;
static off_t      a_idx;
static off_t      v_idx;
static int        a_cc;
static int        v_cc;

static ABR_RENDER_TYPE f_renderType = ABR_RENDER_TYPE_STOP;

int64_t g_firstDisplayPts = 0;


void ss_flushContent() {

    memset (a_buffer, 0, sizeof(a_buffer));
    memset (v_buffer, 0, sizeof(v_buffer));

    memset (a_table, 0, sizeof(a_table));
    memset (a_table, 0, sizeof(v_table));

    a_ptr = 0;
    a_idx = 0;

    v_ptr = 0;
    v_idx = 0;

    a_cc = 0;
    v_cc = 0;

}

static
void drop_oldest_audio_locked( const char* why ) {
    if ( why != NULL )
    {
        LOG_LOW("Dropping old audio frame because " +  why );
    }
    memmove( a_buffer, a_buffer + a_table[0].length, sizeof(a_buffer)-a_table[0].length );
    LOG_LOW("removing " + abr::porting::lexical_cast<abr::porting::string>( a_table[0].length));
    a_ptr -= a_table[0].length;
    LOG_LOW("adjusting table by " + abr::porting::lexical_cast<abr::porting::string>( sizeof(a_table[0])));
    memmove( a_table, a_table+1, sizeof(a_table)-sizeof(a_table[0]) );
    a_idx--;
    LOG_LOW(abr::porting::lexical_cast<abr::porting::string>( a_idx ) + "entries left in table");
}

static
int tswrite( uint8_t* source, int len, int64_t pts, int64_t dts, int pid, uint8_t stream_id, int cc, int want_pcr , FILE* dumpFile, UDP_SENDER_INFO udpSocket) {
    uint8_t ts[188];
    int64_t pcr;
    int todo;
    int head_len;

    int pes_len = len;
    if(want_pcr) {
        // video stream can support unknown length PES frames, so length is not required
        pes_len = 0;
    }
    assert( pes_len < 65527 );    /* ensure always fits in PES frame for now, 16bit 8 bytes used in len for PES */

    if ( dts == -1 ) {
        dts = pts;
    }

    pcr = dts;

    if ( pcr == -1 ) {
        want_pcr = 0;    /* cannot generate a PCR from a PTS if the PTS is invalid so skip it */
    }

    if ( pts < dts ) {
        pts = dts;        /* something to do with bframes and their time offsets from mp4 table */
    }

#if 0
    if ( stream_id == 0xE0 ) fprintf( stderr, "Video DTS %lld, PTS %lld\n", dts, pts );
#endif

    /* -- first frame */

    ts[ 0] = 0x47;
    ts[ 1] = 0x40 | ( ( pid >> 8 ) & 0x1F );    /* start indicator */
    ts[ 2] = ( pid & 0xFF );
    ts[ 3] = 0x30 | ( cc & 0x0F );    /* adapt + payload */
    ts[ 4] = 7;
    if ( want_pcr )
    {
        ts[ 5] = 0x10;        /* PCR present */
        ts[ 6] = ( pcr >> 25 ) & 0xFF;
        ts[ 7] = ( pcr >> 17 ) & 0xFF;
        ts[ 8] = ( pcr >>  9 ) & 0xFF;
        ts[ 9] = ( pcr >>  1 ) & 0xFF;
        ts[10] = ( pcr << 7 ) & 0x80;
        ts[11] = 0;
    }
    else
    {
        ts[ 5] = 0x00; /* empty flags */
        ts[ 6] = 0xFF; /* padding */
        ts[ 7] = 0xFF; /* padding */
        ts[ 8] = 0xFF; /* padding */
        ts[ 9] = 0xFF; /* padding */
        ts[10] = 0xFF; /* padding */
        ts[11] = 0xFF; /* padding */
    }
    ts[12] = 0x00;
    ts[13] = 0x00;
    ts[14] = 0x01;
    ts[15] = stream_id;
    /* 16,17 bytes are length */
    ts[18] = 0x84;    /* set data alignment indicator - always start video/audio after PES header */
    if ( pts == -1 ) {
        if(pes_len > 0) {
            ts[16] = ((  len + 3 ) >> 8 ) & 0xFF;
            ts[17] = ( len + 3 ) & 0xFF;
        } else {
            ts[16] = 0;
            ts[17] = 0;
        }

        ts[19] = 0x00;
        ts[20] = 0x00;
        head_len = 21;
    }
    else
    {
#if 0
        ts[16] = ((  len + 8 ) >> 8 ) & 0xFF;
        ts[17] = ( len + 8 ) & 0xFF;

        ts[19] = 0x80;
        ts[20] = 0x05;
        ts[21] = (0x20/*'0010'*/ | ((pts & BITS_30_TO_32) >> SHIFT_B32_TO_B3) | 0x01/*marker*/);
        ts[22] = (((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF00) >> 8;
        ts[23] = ((((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF) | 0x01/*marker*/);
        ts[24] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF00) >> 8);
        ts[25] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF) | 0x01/*marker*/);
        head_len = 26;
#else
        if(pes_len > 0) {
            ts[16] = ((  len + 13 ) >> 8 ) & 0xFF;
            ts[17] = ( len + 13 ) & 0xFF;
        } else {
            ts[16] = 0;
            ts[17] = 0;
        }
        ts[19] = 0xC0;
        ts[20] = 0x0A;
        ts[21] = (0x30/*'0011'*/ | ((pts & BITS_30_TO_32) >> SHIFT_B32_TO_B3) | 0x01/*marker*/);
        ts[22] = (((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF00) >> 8;
        ts[23] = ((((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF) | 0x01/*marker*/);
        ts[24] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF00) >> 8);
        ts[25] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF) | 0x01/*marker*/);

        ts[26] = (0x10/*'0001'*/ | ((dts & BITS_30_TO_32) >> SHIFT_B32_TO_B3) | 0x01/*marker*/);        /* DTS */
        ts[27] = (((dts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF00) >> 8;
        ts[28] = ((((dts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF) | 0x01/*marker*/);
        ts[29] = ((((dts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF00) >> 8);
        ts[30] = ((((dts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF) | 0x01/*marker*/);
        head_len = 31;
#endif
    }

    todo = 188 - head_len;

    if ( len <= todo ) {
        int i = 188-head_len-len;    /* i == padding */
        /* fits entirely in space, may need padding */
        memcpy( ts+head_len, source, len );
        ts[4] += i;
        memmove( ts+12+i, ts+12, 188-12-i );
        memset( ts+12, 255, i );
        len = 0;
    }
    else
    {
        /* frame is larger, copy what we can */
        memcpy( ts+head_len, source, todo );
        source+=todo;
        len-=todo;
    }

    if (dumpFile) {
        ::fwrite( ts, 1, 188, dumpFile );
    }
    if (udpSocket) {
        dumpTSOverSocket(udpSocket, (char*)ts, 188);
    }
    cc++;

    /* -- bulk frames if required */
    while ( len >= 184 ) {
        ts[ 0] = 0x47;
        ts[ 1] = 0x00 | ( ( pid >> 8 ) & 0x1F );
        ts[ 2] = ( pid & 0xFF );
        ts[ 3] = 0x10 | ( cc & 0x0F );
        memcpy( ts+4, source, 184 );
        source+=184;
        len-=184;

        if (dumpFile) {
            ::fwrite( ts, 1, 188, dumpFile );
        }
        if (udpSocket) {
            dumpTSOverSocket(udpSocket, (char*)ts, 188);
        }
        cc = cc + 1;
    }

    /* -- end frame if required */
    if ( len > 0 ) {
        ts[ 0] = 0x47;
        ts[ 1] = 0x00 | ( ( pid >> 8 ) & 0x1F );
        ts[ 2] = ( pid & 0xFF );
        ts[ 3] = 0x30 | ( cc & 0x0F );
        if ( len == 183 ) {
            ts[ 4] = 0;
            memcpy( ts+5, source, len );
        }
        else if ( len == 182 ) {
            ts[ 4] = 1;
            ts[ 5] = 0;
            memcpy( ts+6, source, len );
        }
        else {
            int i = 6;
            ts[ 4] = 1;
            ts[ 5] = 0;
            while ( ( i + len ) < 188 ) {
                ts[i++] = 0xFF;
                ts[4]++;
            }
            memcpy( ts+i, source, len );
        }

        if (dumpFile) {
            ::fwrite( ts, 1, 188, dumpFile );
        }
        if (udpSocket) {
            dumpTSOverSocket(udpSocket, (char*)ts, 188);
        }
        cc = cc + 1;
    }

    return cc;
}

static
int crc (const unsigned char *section, int length) {
    static unsigned long crc32_tab[256] =
    {
        0x00000000,0x04c11db7,0x09823b6e,0x0d4326d9,0x130476dc,0x17c56b6b,0x1a864db2,0x1e475005,0x2608edb8,0x22c9f00f,
        0x2f8ad6d6,0x2b4bcb61,0x350c9b64,0x31cd86d3,0x3c8ea00a,0x384fbdbd,0x4c11db70,0x48d0c6c7,0x4593e01e,0x4152fda9,
        0x5f15adac,0x5bd4b01b,0x569796c2,0x52568b75,0x6a1936c8,0x6ed82b7f,0x639b0da6,0x675a1011,0x791d4014,0x7ddc5da3,
        0x709f7b7a,0x745e66cd,0x9823b6e0,0x9ce2ab57,0x91a18d8e,0x95609039,0x8b27c03c,0x8fe6dd8b,0x82a5fb52,0x8664e6e5,
        0xbe2b5b58,0xbaea46ef,0xb7a96036,0xb3687d81,0xad2f2d84,0xa9ee3033,0xa4ad16ea,0xa06c0b5d,0xd4326d90,0xd0f37027,
        0xddb056fe,0xd9714b49,0xc7361b4c,0xc3f706fb,0xceb42022,0xca753d95,0xf23a8028,0xf6fb9d9f,0xfbb8bb46,0xff79a6f1,
        0xe13ef6f4,0xe5ffeb43,0xe8bccd9a,0xec7dd02d,0x34867077,0x30476dc0,0x3d044b19,0x39c556ae,0x278206ab,0x23431b1c,
        0x2e003dc5,0x2ac12072,0x128e9dcf,0x164f8078,0x1b0ca6a1,0x1fcdbb16,0x018aeb13,0x054bf6a4,0x0808d07d,0x0cc9cdca,
        0x7897ab07,0x7c56b6b0,0x71159069,0x75d48dde,0x6b93dddb,0x6f52c06c,0x6211e6b5,0x66d0fb02,0x5e9f46bf,0x5a5e5b08,
        0x571d7dd1,0x53dc6066,0x4d9b3063,0x495a2dd4,0x44190b0d,0x40d816ba,0xaca5c697,0xa864db20,0xa527fdf9,0xa1e6e04e,
        0xbfa1b04b,0xbb60adfc,0xb6238b25,0xb2e29692,0x8aad2b2f,0x8e6c3698,0x832f1041,0x87ee0df6,0x99a95df3,0x9d684044,
        0x902b669d,0x94ea7b2a,0xe0b41de7,0xe4750050,0xe9362689,0xedf73b3e,0xf3b06b3b,0xf771768c,0xfa325055,0xfef34de2,
        0xc6bcf05f,0xc27dede8,0xcf3ecb31,0xcbffd686,0xd5b88683,0xd1799b34,0xdc3abded,0xd8fba05a,0x690ce0ee,0x6dcdfd59,
        0x608edb80,0x644fc637,0x7a089632,0x7ec98b85,0x738aad5c,0x774bb0eb,0x4f040d56,0x4bc510e1,0x46863638,0x42472b8f,
        0x5c007b8a,0x58c1663d,0x558240e4,0x51435d53,0x251d3b9e,0x21dc2629,0x2c9f00f0,0x285e1d47,0x36194d42,0x32d850f5,
        0x3f9b762c,0x3b5a6b9b,0x0315d626,0x07d4cb91,0x0a97ed48,0x0e56f0ff,0x1011a0fa,0x14d0bd4d,0x19939b94,0x1d528623,
        0xf12f560e,0xf5ee4bb9,0xf8ad6d60,0xfc6c70d7,0xe22b20d2,0xe6ea3d65,0xeba91bbc,0xef68060b,0xd727bbb6,0xd3e6a601,
        0xdea580d8,0xda649d6f,0xc423cd6a,0xc0e2d0dd,0xcda1f604,0xc960ebb3,0xbd3e8d7e,0xb9ff90c9,0xb4bcb610,0xb07daba7,
        0xae3afba2,0xaafbe615,0xa7b8c0cc,0xa379dd7b,0x9b3660c6,0x9ff77d71,0x92b45ba8,0x9675461f,0x8832161a,0x8cf30bad,
        0x81b02d74,0x857130c3,0x5d8a9099,0x594b8d2e,0x5408abf7,0x50c9b640,0x4e8ee645,0x4a4ffbf2,0x470cdd2b,0x43cdc09c,
        0x7b827d21,0x7f436096,0x7200464f,0x76c15bf8,0x68860bfd,0x6c47164a,0x61043093,0x65c52d24,0x119b4be9,0x155a565e,
        0x18197087,0x1cd86d30,0x029f3d35,0x065e2082,0x0b1d065b,0x0fdc1bec,0x3793a651,0x3352bbe6,0x3e119d3f,0x3ad08088,
        0x2497d08d,0x2056cd3a,0x2d15ebe3,0x29d4f654,0xc5a92679,0xc1683bce,0xcc2b1d17,0xc8ea00a0,0xd6ad50a5,0xd26c4d12,
        0xdf2f6bcb,0xdbee767c,0xe3a1cbc1,0xe760d676,0xea23f0af,0xeee2ed18,0xf0a5bd1d,0xf464a0aa,0xf9278673,0xfde69bc4,
        0x89b8fd09,0x8d79e0be,0x803ac667,0x84fbdbd0,0x9abc8bd5,0x9e7d9662,0x933eb0bb,0x97ffad0c,0xafb010b1,0xab710d06,
        0xa6322bdf,0xa2f33668,0xbcb4666d,0xb8757bda,0xb5365d03,0xb1f740b4
    };

    int i;
    unsigned long crc32 = 0xffffffff;

    for (i = 0; i < length; i++) {
        crc32 = crc32_tab[(unsigned char)((crc32 >> 24) ^ section[i])] ^ (crc32 << 8);
    }

    return crc32; /* the section is valid if crc32 is null */
}

static
void tsheader(FILE* dumpFile, UDP_SENDER_INFO udpSocket) {
    uint8_t ts[188];
    uint32_t c;
    static int pat_cc = 0;
    static int pmt_cc = 0;

    /* PAT, indicates a single service PMT on pid 0x48 */
    uint8_t canned_pat[] = {0x47, 0x40, 0x00, 0x10,     /* TS Header, PID 0, start_indicator, CC 0 payload present */
                            0x00,                         /* pointer field ( sections starts in here  ) */
                            0x00, 0xb0, 0x0d, 0x00,     /* PAT */
                            0x00, 0xc3, 0x00, 0x00,
                            0x00, 0x01, 0xe0, 0x30,
                            0,0,0,0 };                    /* CRC */
    /* PMT, H264/AAC_ADTS, pid 49 is video, pid 50 is audio PCR on pid 50 */
    uint8_t canned_pmt[] = {0x47, 0x40, 0x30, 0x10,
                            0x00,
                            0x02, 0xb0, 0x1a, 0x00,
                            0x01, 0xc3, 0x00, 0x00,
                            0xe0, 0x31, 0xf0, 0x00,
                            0x1b, 0xe0, 0x31, 0xf0,
                            0x00, 0x0f, 0xe0, 0x32,
                            0xf0, 0x03, 0x7c, 0x01,
                            0x58,
                            0,0,0,0 };

    canned_pat[3] = ( canned_pat[3] & 0xF0 ) | ( pat_cc & 0x0F ); pat_cc++;
    canned_pmt[3] = ( canned_pmt[3] & 0xF0 ) | ( pmt_cc & 0x0F ); pmt_cc++;

    c = crc( canned_pat+5, sizeof(canned_pat)-9 );    /* CRC from table_id to end of section before crc */
    canned_pat[17] = ( c >> 24 ) & 255;
    canned_pat[18] = ( c >> 16 ) & 255;
    canned_pat[19] = ( c >>  8 ) & 255;
    canned_pat[20] = ( c >>  0 ) & 255;
    memset( ts, 0xff, 188 );
    memcpy( ts, canned_pat, sizeof(canned_pat) );

    if (dumpFile) {
        ::fwrite( ts, 1, 188, dumpFile );
    }
    if (udpSocket) {
        dumpTSOverSocket(udpSocket, (char*)ts, 188);
    }

    c = crc( canned_pmt+5, sizeof(canned_pmt)-9 );
    canned_pmt[30] = ( c >> 24 ) & 255;
    canned_pmt[31] = ( c >> 16 ) & 255;
    canned_pmt[32] = ( c >>  8 ) & 255;
    canned_pmt[33] = ( c >>  0 ) & 255;
    memset( ts, 0xff, 188 );
    memcpy( ts, canned_pmt, sizeof(canned_pmt) );

    if (dumpFile) {
        ::fwrite( ts, 1, 188, dumpFile );
    }
    if (udpSocket) {
        dumpTSOverSocket(udpSocket, (char*)ts, 188);
    }
}

void ss_updateRendering(ABR_RENDER_TYPE renderType) {
    f_renderType = renderType;
}

void ss_turnToTS(const ABR_PES *const pes, FILE* dumpFile, int videoId, int audioId, UDP_SENDER_INFO udpSocket) {

    int num_audio_to_send = 0;
    int num_video_to_send = 0;

    uint8_t*    pointer_audio;
    uint8_t*    pointer_video;
    int            audio_send;
    int            video_send;
    int            audio_send_len;
    int            video_send_len;
    int64_t     first_pts = -1;
    int64_t     last_pts = -1;

    /*
       1. If chunk is audio, Push audio onto audio Q (discard oldest frame if buffer full)

       2. If video Q is empty and video frame is not RAP/SYNC discard video frame and exit

       3. push video frame. If not enough space assert() for now. ( later drop either or both frames and log? )

       4. if we don't have two RAP/SYNC video frames exit.

       5. discard all audio before first video frame.

       6. if don't have audio up to the 2nd RAP exit

       7. Send PAT and mark as start of boundary
          send PMT

          we wish to send all video upto but not including 2nd RAP/SYNC, and all audio within that
          time period. probably interleaved, with PCR on video, and mark last packet and end boundary
    */
    LOG_LOW("data count is " + abr::porting::lexical_cast<abr::porting::string>( pes->_dataCount));


    // Walk through all the portions in the pes data
    unsigned int totalSize = 0;

    for (unsigned int i = 0; i < pes->_dataCount; ++i) {
        LOG_LOW("we are on number " + abr::porting::lexical_cast<abr::porting::string>( i));

        /* 1. */

        // Deal with an audio stream
        if ( pes->_id == audioId ) {
            for (;;) {
                if ( a_idx == sizeof(a_table)/sizeof(a_table[0]) ) {
                    drop_oldest_audio_locked( "frame table full\n" );
                    continue;
                }
                if (  static_cast<unsigned int>(a_ptr + pes->_data[i]._dataLength) >= static_cast<unsigned int>(sizeof(a_buffer))) {
                    LOG_LOW("data length is " + abr::porting::lexical_cast<abr::porting::string>( pes->_data[i]._dataLength));
                    LOG_LOW("we are " + abr::porting::lexical_cast<abr::porting::string>( a_ptr) + " through the buffer");
                    LOG_LOW("will go to " + abr::porting::lexical_cast<abr::porting::string>( (a_ptr + pes->_data[i]._dataLength)));
                    LOG_LOW("size of a_buffer is " + abr::porting::lexical_cast<abr::porting::string>( static_cast<unsigned int>(sizeof(a_buffer))));
                    drop_oldest_audio_locked( "frame buffer full\n" );
                    continue;
                }
                break;
            }

            a_table[ a_idx ].pts = pes->_pts;
            totalSize += pes->_data[i]._dataLength;

            memcpy( a_buffer + a_ptr, pes->_data[i]._data, pes->_data[i]._dataLength );
            a_ptr += pes->_data[i]._dataLength;
            LOG_LOW("PTR INCREMENTED BY " + abr::porting::lexical_cast<abr::porting::string>( pes->_data[i]._dataLength) + ", now equals " + abr::porting::lexical_cast<abr::porting::string>(a_ptr));
        }

        // Deal with a video stream
        if (pes->_id == videoId ) {

            /* 2. */

            /* 3. */
            LOG_LOW("vidx is " + abr::porting::lexical_cast<abr::porting::string>(v_idx) +
                    ". Pts is " + abr::porting::lexical_cast<abr::porting::string>(pes->_pts) +
                    " Vid table is " + abr::porting::lexical_cast<abr::porting::string>(v_ptr));
            // Check we havent run out of room in our video table
            if (v_idx == sizeof(v_table)/sizeof(v_table[0])) {
                LOG_ERROR("v_table size is screwy");
            }

            // Check we haven't run out of room in our video buffer
            if (static_cast<unsigned int>(v_ptr + pes->_data[i]._dataLength) >= static_cast<unsigned int>(sizeof(v_buffer))) {
                LOG_ERROR("data length larger than buffer size!");
            }

            // Update the pts in our video table so by the time we've been through all the portions it will contain the last pts
            v_table[ v_idx ].pts = pes->_pts;
            v_table[ v_idx ].dts = pes->_pts ;

            // Keep track of the total length of the pes
            totalSize += pes->_data[i]._dataLength;

            // store the actual content in the video buffer and increment the buffer pointer
            memcpy( v_buffer + v_ptr, pes->_data[i]._data, pes->_data[i]._dataLength);
            v_ptr += pes->_data[i]._dataLength;
            
            // set the first display pts
            if (!g_firstDisplayPts) {
                g_firstDisplayPts = pes->_pts;
            }
        }
    }

    // Update the video/audio tables with the pes length at this index
    if( pes->_id == videoId) {
        v_table[ v_idx ].length = totalSize;
        ++v_idx;
    } else if (pes->_id == audioId) {
        a_table[ a_idx ].length = totalSize;
        ++a_idx;
    }


    /* Buffer up data while we are in RENDER_TYPE_STOP mode.
       When we get a change of render type, either start sending data (for PLAY mode)
       or send a single frame (for STEP mode). After a STEP we go back to STOP. */

    if (f_renderType == ABR_RENDER_TYPE_PLAY) {

        for (int i = 0; i < v_idx; i++)
        {
            if ((first_pts == -1) && (v_table[i].pts > 0)) {
                first_pts = v_table[i].pts;
            } else if ((v_table[i].pts > 0) && (v_table[i].pts < first_pts)) {
                first_pts = v_table[i].pts;
            }
        }

        for (int i = v_idx-1; i >= 0; i--)
        {
            if ((v_table[i].pts > 0) && (v_table[i].pts > last_pts)) {
                last_pts = v_table[i].pts;
            }
        }

        /* 5. discard all audio before first video frame.
        LOG_LOW("Number of aud idx's : " + abr::porting::lexical_cast<abr::porting::string>( a_idx));
        while ( ( a_idx > 0 ) && ( a_table[ 0 ].pts < first_pts) ) {
            drop_oldest_audio_locked( "too old" );
        }
        */

        if (a_idx < 1) {
            goto end;
        }
/*
        if (a_table[a_idx-1].pts < last_pts) {
            last_pts = a_table[a_idx-1].pts;
        }

        for (int i = a_idx-1; i >= 0; i--) {
            if (a_table[i].pts <= last_pts) {
                num_audio_to_send = i;
                break;
            }
        }
        if (num_audio_to_send == 0) {
            goto end;
        }
*/

        LOG_LOW("First vid " + abr::porting::lexical_cast<abr::porting::string>(first_pts) +
                " last vid " + abr::porting::lexical_cast<abr::porting::string>(last_pts) +
                " first aud " + abr::porting::lexical_cast<abr::porting::string>(a_table[0].pts) +
                " last aud " + abr::porting::lexical_cast<abr::porting::string>(a_table[a_idx-1].pts));

        num_audio_to_send = a_idx;
        last_pts = a_table[a_idx-1].pts;

        if (last_pts < 0) {
            goto end;
        }

        num_video_to_send = 0;
        bool track_pts = false;

        for (int i = 0; i < v_idx; i++)
        {
            if ((v_table[i].pts > -1) && (v_table[i].pts < last_pts)) {
                track_pts = true;
                if(i == v_idx-1) {
                    num_video_to_send = i;
                }
            } else if (track_pts && (v_table[i].pts > last_pts)) {
                track_pts = false;
                num_video_to_send = i;
            }
        }

        if (num_video_to_send == 0) {
            goto end;
        }

    } else if (f_renderType == ABR_RENDER_TYPE_STEP) {
        f_renderType = ABR_RENDER_TYPE_STOP;

        num_audio_to_send = 0;
        num_video_to_send = v_idx;
    } else if ((pes->_data == NULL) && (f_renderType == ABR_RENDER_TYPE_STOP)) {
        ss_flushContent();
    }


    LOG_LOW("Transmit " +
        abr::porting::lexical_cast<abr::porting::string>(num_audio_to_send) +
        " audio packets and " +
        abr::porting::lexical_cast<abr::porting::string>(num_video_to_send) +
        " video packets. A[" + abr::porting::lexical_cast<abr::porting::string>(a_idx) + ":" +
        abr::porting::lexical_cast<abr::porting::string>(a_ptr) + "] V[" +
        abr::porting::lexical_cast<abr::porting::string>(v_idx) + ":" +
        abr::porting::lexical_cast<abr::porting::string>(v_ptr) + "]");

    tsheader(dumpFile, udpSocket);

    pointer_audio = a_buffer;
    pointer_video = v_buffer;
    audio_send = 0;
    video_send = 0;
    audio_send_len = 0;
    video_send_len = 0;
    LOG_LOW(" num_audio_to send: " + abr::porting::lexical_cast<abr::porting::string>( num_audio_to_send) +
        ", num_video_to_send: " + abr::porting::lexical_cast<abr::porting::string>( num_video_to_send));

    while ((num_audio_to_send > 0 ) || ( num_video_to_send > 0)) {
        bool send_audio = false;
        if ( num_video_to_send == 0) {
            send_audio = true;
        } else if ((a_table[ audio_send ].pts < v_table[ video_send ].pts ) && (num_audio_to_send > 0)) {
            send_audio = true;
        }

        if (send_audio) {
            a_cc = tswrite( pointer_audio, a_table[ audio_send ].length, a_table[ audio_send ].pts, -1, 50, 0xC0, a_cc, 0, dumpFile, udpSocket);
            pointer_audio += a_table[ audio_send ].length;
            audio_send_len += a_table[ audio_send ].length;
            LOG_LOW("will send a frame with the size " + abr::porting::lexical_cast<abr::porting::string>( a_table[ audio_send ].length));
            LOG_LOW("send audio " + abr::porting::lexical_cast<abr::porting::string>(audio_send));
            audio_send++;
            num_audio_to_send--;
            LOG_LOW(" num_audio_to send: " + abr::porting::lexical_cast<abr::porting::string>( num_audio_to_send) +
                ", num_video_to_send: " + abr::porting::lexical_cast<abr::porting::string>( num_video_to_send));
        } else {
            v_cc = tswrite( pointer_video, v_table[ video_send ].length, v_table[ video_send ].pts, v_table[ video_send ].dts, 49, 0xE0, v_cc, 1, dumpFile, udpSocket);
            pointer_video += v_table[ video_send ].length;
            video_send_len += v_table[ video_send ].length;
            LOG_LOW("send video " + abr::porting::lexical_cast<abr::porting::string>(video_send));
            video_send++;
            num_video_to_send--;
            LOG_LOW(" num_audio_to send: " + abr::porting::lexical_cast<abr::porting::string>( num_audio_to_send) +
                ", num_video_to_send: " + abr::porting::lexical_cast<abr::porting::string>( num_video_to_send));
        }
    }
    LOG_LOW("about to move vid");
    memmove( v_table, &v_table[ video_send ], ( v_idx - video_send ) * sizeof( v_table[0] ) );
    memmove( v_buffer, pointer_video, v_ptr - video_send_len );
    v_idx -= video_send;
    v_ptr -= video_send_len;

    LOG_LOW("about to send aud");
    memmove( a_table, &a_table[ audio_send ], ( a_idx - audio_send ) * sizeof( a_table[0] ) );
    memmove( a_buffer, pointer_audio, a_ptr - audio_send_len );
    a_idx -= audio_send;
    a_ptr -= audio_send_len;
    LOG_LOW("DECREACING PTR by " + abr::porting::lexical_cast<abr::porting::string>( audio_send_len) +
        ", sent " + abr::porting::lexical_cast<abr::porting::string>(audio_send) +
        " frames, now got " + abr::porting::lexical_cast<abr::porting::string>(a_ptr) +
        " data");
end:
    LOG_LOW("All done");
}
/* ------------------------------------------------------------------------------------------------------------------------- */

