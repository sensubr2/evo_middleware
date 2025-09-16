/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_pes_utils ms_pes_utils
 * @{
 */
/**
 * 
 * @file   ms_pes_utils.c
 * @author Amiel Fisher
 * @date   Wed Sep 26 22:24:21 2012
 * 
 * @brief  
 * 
 */
/***************************************************************************** \
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
#include "ms_xdebug.h"
#include "ms_pes_utils.h"
#include "ms.h" /*  for MS_COMPONENT_TYPE */
#include <string.h>
/***************************************************************************** \
\Definitions								    
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PES_UTILS_FILE_ID, "PES_UTILS");

#define MAX_PES_LENGTH (0xFFFF) /* pes header has a two bytes field for length */

#define PES_HEADER_BASIC_NO_PTS_SIZE (9) /* bytes in a pes header with no PTS */
#define PES_HEADER_BASIC_WITH_PTS_SIZE (PES_HEADER_BASIC_NO_PTS_SIZE + 5) /* bytes in a PES header without PTS */

/* The pes header for VC1 with sequence header and PTS is of variable size. The first 22 bytes are fixed and then comes the variable part. */
#define PES_HEADER_VC1_WITH_SEQUENCE_AND_PTS_KNOWN_SIZE (22) /* The The beginning of this template*/
#define PES_HEADER_VC1_WITH_SEQUENCE_AND_PTS_MAX_EXTRADATA_SIZE (37)  /* extradata has 24 bytes not including emulation prevention.
									 Since theoretically one byte can be added for every two '00', we add another 12 bytes (on top of the 24)
									 and one more byte for the stop bit ('80') added in the encapsulation process. */

#define PES_HEADER_VC1_WITH_PICTURE_AND_PTS_SIZE (PES_HEADER_BASIC_WITH_PTS_SIZE + 4)
#define PES_HEADER_VC1_WITH_PICTURE_NO_PTS_SIZE (PES_HEADER_BASIC_NO_PTS_SIZE + 4)

/* PTS has 33 bits. */
#define BITS_30_TO_32 ((int64_t)0x1C0000000LLU)
#define SHIFT_B32_TO_B3 (29)
#define BITS_15_TO_29 ((int64_t)0x3FFF8000)
#define SHIFT_B29_TO_B15 (14)
#define BITS_0_TO_14  ((int64_t)0x00007FFF)

#define VIDEO_STREAM_ID 0xE0
#define AUDIO_STREAM_ID 0xC0
#define SUBTITLES_STREAM_ID 0xBD

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

PRVFUNC void PES_HEADER_PrintHeader(char *p_header, int header_size);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/**
 * @brief Template for PES header with no PTS load buffer
 */
static unsigned char pes_prefix_basic_no_pts_load_buffer[] = {0x00, 0x00, 0x01, 
							      0xFF, /* stream id slot */
							      0xFF, 0xFF, /* packet length slot */
							      0x80, /* flags_1 */
							      0x00, /* flags_2 - no PTS */
							      0x00 /* pes header data length */ };


/**
 * @brief Template for PES header with no PTS
 */
static PES_PREFIX pes_prefix_basic_no_pts = {E_PES_PREFIX_TYPE_BASIC_NO_PTS,
					     PES_HEADER_BASIC_NO_PTS_SIZE,
					     pes_prefix_basic_no_pts_load_buffer};

/**
 * @brief Template for PES header with PTS load buffer
 */
static unsigned char pes_prefix_basic_with_pts_load_buffer[] = {0x00, 0x00, 0x01, 
								0xFF, /* stream id slot */
								0xFF, 0xFF, /* packet length slot */
								0x80, /* flags_1 */
								0x80, /* flags_2 - with PTS */
								0x05, /* pes header data length */
								0xFF, 0xFF, 0xFF, 0xFF, 0xFF /* PTS slot */};


/**
 * @brief Template for PES header with PTS
 */
static PES_PREFIX pes_prefix_basic_with_pts = {E_PES_PREFIX_TYPE_BASIC_WITH_PTS,
					       PES_HEADER_BASIC_WITH_PTS_SIZE,
					       pes_prefix_basic_with_pts_load_buffer};


/**
 * @brief Template for PES header with VC1 SPMP sequence header load buffer, picture start code and with PTS
 */
static unsigned char pes_prefix_vc1_with_sequence_header_with_pts_load_buffer[] = {0x00, 0x00, 0x01,
										   0xFF, /* stream id slot */
										   0xFF, 0xFF, /* packet length slot */
										   0x80, /* flags_1 */
										   0x80, /* flags_2 - with PTS */
										   0x05, /* pes header data length */
										   0xFF, 0xFF, 0xFF, 0xFF, 0xFF, /* PTS slot */
										   0x00, 0x00, 0x01, 0x0F,  /* sequence header start code */
										   0xFF, 0xFF, /* frame width slot */
										   0xFF, 0xFF, /* frame height slot */
										   0xFF, 0xFF, 0xFF, 0xFF, /* STRUCT_SEQUENCE_HEADER_C() slot */
										   0xFF, 0xFF, 0xFF, 0xFF, /* extra data start code (for DLNA only)*/
										   0xFF, 0xFF, 0xFF, 0xFF,
										   0xFF, 0xFF, 0xFF, 0xFF, /* STRUCT_SEQUENCE_HEADER_C() slot */
										   0xFF, 0xFF, 0xFF, 0xFF,
										   0xFF, 0xFF, 0xFF, 0xFF,
										   0xFF, 0xFF, 0xFF, 0xFF,
										   0xFF, 0xFF, 0xFF, 0xFF,
										   0xFF, 0xFF, 0xFF, 0xFF,
										   0xFF,
										   0xFF, 0xFF, 0xFF, 0xFF /* Picture start code (0x00 0x00 0x01 0x0D).
													     Note that this might not be the actual location. This is only the allocation */};

/**
 * @brief Template for PES header with VC1 SPMP sequence header, picture start code and with PTS
 */
static PES_PREFIX pes_prefix_vc1_with_sequence_header_with_pts = {E_PES_PREFIX_TYPE_VC1_SPMP_SEQUENCE_WITH_PTS,
								  -1, /* unknown since the header is of variable size */
								  pes_prefix_vc1_with_sequence_header_with_pts_load_buffer
};   

/**
 * @brief Template for PES header load buffer with VC1 SPMP picture start code and with PTS
 */
static unsigned char pes_prefix_vc1_with_picture_start_with_pts_load_buffer[] = {0x00, 0x00, 0x01,
										 0xFF, /* stream id slot */
										 0xFF, 0xFF, /* packet length slot */
										 0x80, /* flags_1 */
										 0x80, /* flags_2 - with PTS */
										 0x05, /* pes header data length */
										 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, /* PTS slot */
										 0x00, 0x00, 0x01, 0x0D /* Picture start code */};


/**
 * @brief Template for PES header with VC1 SPMP picture start code and with PTS
 */
static PES_PREFIX pes_prefix_vc1_with_picture_start_with_pts = {E_PES_PREFIX_TYPE_VC1_SPMP_PICTURE_WITH_PTS,
								PES_HEADER_VC1_WITH_PICTURE_AND_PTS_SIZE,
								pes_prefix_vc1_with_picture_start_with_pts_load_buffer
};
								
/**
 * @brief Template for PES header load buffer with VC1 SPMP picture start code and no PTS
 */
static unsigned char pes_prefix_vc1_with_picture_start_no_pts_load_buffer[] = {0x00, 0x00, 0x01,
									       0xFF, /* stream id slot */
									       0xFF, 0xFF, /* packet length slot */
									       0x80, /* flags_1 */
									       0x00, /* flags_2 - no PTS */
									       0x00, /* pes header data length */
									       0x00, 0x00, 0x01, 0x0D /* Picture start code */};

/**
 * @brief Template for PES header with VC1 SPMP picture start code and no PTS
 */
static PES_PREFIX pes_prefix_vc1_with_picture_start_no_pts = {E_PES_PREFIX_TYPE_VC1_SPMP_PICTURE_NO_PTS,
							      PES_HEADER_VC1_WITH_PICTURE_NO_PTS_SIZE,
							      pes_prefix_vc1_with_picture_start_no_pts_load_buffer
};



/*--------------------------------------------------------------------------------------------------------*/
/*                             Public functions                                                           */
/*--------------------------------------------------------------------------------------------------------*/
PUBFUNC PES_PREFIX* PES_UTILS_GetHeader(PES_CONTENT_DESCRIPTION   *p_content_description,
                                int64_t                    pts,
                                XBOOL                      is_pts_needed,
                                XBOOL                      is_start_of_frame,
                                XBOOL                      is_first_frame,
                                int                        max_bytes,
                                int                        *p_num_bytes_in_packet)
{
    XDEBUG_DEFINE_FUNC_INFO("PES_UTILS_GetHeader");

    PES_PREFIX *p_prefix = NULL;
    int         length = 0;
    int         extra_data_size =  p_content_description->extra_data_length; /* convenience */
    int         picture_start_code_position = 0;
    int         header_size = 0;

    /* first handle VC1 where the position in frame is 0 (i.e. not second PES of same frame) */
    if((p_content_description->is_VC1 == XTRUE) && is_start_of_frame == XTRUE)
    {
        if(p_content_description->should_add_vc1_sequence_header &&
           is_first_frame == XTRUE)
        {
            MS_ASSERT(extra_data_size >= 24 && extra_data_size <= PES_HEADER_VC1_WITH_SEQUENCE_AND_PTS_MAX_EXTRADATA_SIZE);
            picture_start_code_position = PES_HEADER_VC1_WITH_SEQUENCE_AND_PTS_KNOWN_SIZE + extra_data_size;
            /* If a sequence is requested, there should also be a PTS */
            MS_ASSERT(is_pts_needed == XTRUE);

            p_prefix = &pes_prefix_vc1_with_sequence_header_with_pts;

            p_prefix->buffer[18] = (char)((p_content_description->video_width >> 8) & 0xFF);
            p_prefix->buffer[19] = (char)(p_content_description->video_width & 0xFF);
            p_prefix->buffer[20] = (char)((p_content_description->video_height >> 8) & 0xFF);
            p_prefix->buffer[21] = (char)(p_content_description->video_height & 0xFF);

            memcpy(&p_prefix->buffer[PES_HEADER_VC1_WITH_SEQUENCE_AND_PTS_KNOWN_SIZE], p_content_description->p_extra_data, extra_data_size);

            p_prefix->buffer[picture_start_code_position] = 0x00;
            p_prefix->buffer[picture_start_code_position + 1] = 0x00;
            p_prefix->buffer[picture_start_code_position + 2] = 0x01;
            p_prefix->buffer[picture_start_code_position + 3] = 0x0D;	
            p_prefix->size = PES_HEADER_VC1_WITH_SEQUENCE_AND_PTS_KNOWN_SIZE + extra_data_size + 4 /* picture start code size*/;
        }
        else if(is_pts_needed == XTRUE)
        {
            p_prefix = &pes_prefix_vc1_with_picture_start_with_pts;	    
            XDEBUG_TRACE1_0("selected header: VC1 with pts");
            header_size = pes_prefix_vc1_with_picture_start_with_pts.size;
        }
        else /* illegal time stamp */
        {
            p_prefix = &pes_prefix_vc1_with_picture_start_no_pts;
            XDEBUG_TRACE1_0("selected header: VC1 no pts");
            header_size = pes_prefix_vc1_with_picture_start_no_pts.size;
        }
    }
    else /* not VC1, or VC1 second pes for same picture which is handld as regular PES start */
    {
        if((is_pts_needed == XFALSE) || (is_start_of_frame == XFALSE))
        {
            XDEBUG_TRACE1_0("selected header: basic no pts");

            p_prefix = &pes_prefix_basic_no_pts;
            header_size = pes_prefix_basic_no_pts.size;
        }
        else
        {
            XDEBUG_TRACE1_0("selected header: basic with pts");

            p_prefix = &pes_prefix_basic_with_pts;
            header_size = pes_prefix_basic_with_pts.size;
        }
    }

    /* update stream id */              
    if(p_content_description->stream_type == MS_COMPONENT_VIDEO)
    {
        p_prefix->buffer[3] = VIDEO_STREAM_ID;
    }
    else if(p_content_description->stream_type == MS_COMPONENT_AUDIO)
    {
        p_prefix->buffer[3] = AUDIO_STREAM_ID;
    }
    else if(p_content_description->stream_type == MS_COMPONENT_SUBTITLES)
    {
        p_prefix->buffer[3] = SUBTITLES_STREAM_ID;
    }
    else
    {
        /* just to suppress MISRA.IF.NO_ELSE warning */
    }

    if(p_num_bytes_in_packet != NULL)
    {
        if(XTRUE == p_content_description->is_secure)
        {
            /* copy entire packet */
            *p_num_bytes_in_packet = p_content_description->data_length;
        }
        else
        {
            *p_num_bytes_in_packet = MIN((p_content_description->data_length), MAX_BYTES_IN_PES_PACKET);
            *p_num_bytes_in_packet = MIN(*p_num_bytes_in_packet, (max_bytes - p_prefix->size));
        }

        /* update length */
        length = *p_num_bytes_in_packet + p_prefix->size - UNACCOUNTED_FOR_PES_BYTES; /* size of entire packet (headers + data) */   

       /* Sending length as 0 for PES header for Video streams to allow frame's > 65535 to be sent along to decoder.
       Specifies the number of bytes remaining in the packet after this field. Can be zero. 
       If the PES packet length is set to zero, the PES packet can be of any length. 
       A value of zero for the PES packet length can be used only when the PES packet payload is a video elementary stream */
        if((XTRUE == p_content_description->is_secure) && (MS_COMPONENT_VIDEO == p_content_description->stream_type))
       {
           length = 0;
       }

        p_prefix->buffer[4] = ((length & 0xFF00) >> 8);
        p_prefix->buffer[5] = (length & 0xFF);
    }

    if((is_pts_needed == XTRUE) && (is_start_of_frame == XTRUE))
    {
	p_prefix->buffer[9] = (0x20/*'0010'*/ | ((pts & BITS_30_TO_32) >> SHIFT_B32_TO_B3) | 0x01/*marker*/);
	p_prefix->buffer[10] = (((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF00) >> 8;
	p_prefix->buffer[11] = ((((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF) | 0x01/*marker*/);
	p_prefix->buffer[12] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF00) >> 8);
	p_prefix->buffer[13] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF) | 0x01/*marker*/);
    }

    XDEBUG_TRACE1_1("pes header size is %d", header_size);
    PES_HEADER_PrintHeader((char*)p_prefix->buffer, header_size);

    return p_prefix;
}


PRVFUNC void PES_HEADER_PrintHeader(char *p_header, int header_size)
{
/*     XDEBUG_DEFINE_FUNC_INFO("PrintHeader");     */
    
    char title[20];
    sprintf(title,"%s","pes header:");

/*     MSUTILS_PrintPacket(title, */
/* 			p_header,					       */
/* 			(XULONG)header_size); */

/* 	int i = 0; */
    
/*     while(i< header_size) */
/*     { */
/* 	if(header_size >= i+4) */
/* 	{ */
/* 	    XDEBUG_TRACE1_5("0x%2X 0x%2X 0x%2X 0x%2X 0x%2X", p_header[i], p_header[i+1], p_header[i+2], p_header[i+3], p_header[i+4]); */
/* 	} */
/* 	else if(header_size >= i+3) */
/* 	{ */
/* 	    XDEBUG_TRACE1_4("0x%2X 0x%2X 0x%2X 0x%2X", p_header[i], p_header[i+1], p_header[i+2], p_header[i+3]); */
/* 	} */
/* 	else if(header_size >= i+2) */
/* 	{ */
/* 	    XDEBUG_TRACE1_3("0x%2X 0x%2X 0x%2X", p_header[i], p_header[i+1], p_header[i+2]); */
/* 	} */
/* 	else if(header_size >= i+1) */
/* 	{ */
/* 	    XDEBUG_TRACE1_2("0x%2X 0x%2X", p_header[i], p_header[i+1]); */
/* 	} */
/* 	else if(header_size >= i) */
/* 	{ */
/* 	    XDEBUG_TRACE1_1("0x%2X", p_header[i]); */
/* 	} */

/* 	i+=5; */
/*     } */
    
    return;
}

