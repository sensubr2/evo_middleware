/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#ifndef DESTINATION_HPP
#define DESTINATION_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#ifdef __cplusplus
extern "C"
{
#endif
#include "ms_types.h"
#include "ms_port.h"
#include "demuxchunkinput.h"
#ifdef __cplusplus
}
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{
#endif
#define DESTINATION_HEADER_GET_TOTAL_BYTES(header) \
    ((header).garbage_bytes_before + (header).packet_bytes_data + (header).garbage_bytes_after)

#define DESTINATION_HEADER_IS_FILE_DONE(header) \
    ((header).is_begin_of_file || (header).is_end_of_file)

#define DESTINATION_HEADER_IS_SPACE_REQUIRED(header) \
    ((header).space_required_info.is_additional_space_required == XTRUE)

#define IS_SMOOTH(set_speed_data) \
    (XBOOLIFY((set_speed_data).is_key_frame == XFALSE))

#define IS_FORWARD(set_speed_data) \
    (XBOOLIFY((set_speed_data).speed >= 0))

/*----------------------------------------------------
 * NOTE: These definition are only for DERIVED classes
 * from dest classes (destpull and destpush)
 * --------------------------------------------------*/

enum DEST_QUERY_TAG
{
    E_DEST_QUERY_TAG_INVALID = 0,

    E_DEST_QUERY_TAG_MAX_SPEED,
    E_DEST_QUERY_TAG_LAST_FILTER_POS,
    E_DEST_QUERY_TAG_READ_REQUIREMENTS,  /* block size quantum in bytes */
    E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS,
    E_DEST_QUERY_TAG_FILE_SIZE,

    E_DEST_QUERY_TYPE_LAST

};

struct DEST_QUERY_MAX_SPEED_DATA
{
    XBOOL  smooth;    /* _in_ XTRUE for smooth, XFALSE for key frame */
    XBOOL  direction;  /* _in_ XTRUE for forward, XFALSE for backward */
    XLONG  max_speed;  /* _out_ max supported speed for the set of parameters provided:
                 multiple of 1000 for smooth playback query
                 num of frames per sec for key fame playback query */
};

struct DEST_QUERY_LAST_FILTER_POS_DATA
{
    XBOOL has_advanced;
    XI64  packet_number64;
    XI64  packet_time64;
};


struct DEST_QUERY_READ_REQUIREMENTS_DATA
{
    XULONG  quantum_size_bytes; /* dest can only read in chunks of this size */
    XULONG  alignment_bytes;   /* dest can only read from addresses in this alignment */
    XLONG 	read_timeout; 	        /* dest wish to get RN in this timouts*/
};

struct DEST_QUERY_INTERMEDIATE_BUFFER_PARAMS
{
    XULONG  buffer_size;
    char    *p_buffer;
};

struct DEST_QUERY_FILE_SIZE_DATA
{
    XI64 num_bytes;
};

struct DEST_QUERY
{
    DEST_QUERY_TAG  tag;
    union
    {
        DEST_QUERY_MAX_SPEED_DATA         max_speed_data;
        DEST_QUERY_LAST_FILTER_POS_DATA   last_filter_pos_data;
        DEST_QUERY_READ_REQUIREMENTS_DATA read_requirements_data;
        DEST_QUERY_INTERMEDIATE_BUFFER_PARAMS    buffer_params;
	DEST_QUERY_FILE_SIZE_DATA         file_size_data;
    }
    data;
};


enum DEST_CMD_TAG
{
    E_DEST_CMD_UNDEF_TAG = 0,

    E_DEST_CMD_SET_SPEED_TAG,              /* request immediate change of video running speed */
    E_DEST_CMD_NEW_PACKET_OFFSET_TAG,    /* content will soon start from the specified packet number */
    E_DEST_CMD_SEEK_WRITE_TAG,           /*notify that in the next write nedd to seek acording to offset and origin*/
    E_DEST_CMD_UPDATE_FILE_TAG,          /* Different output destination */
    E_DEST_CMD_SEND_PMT_DATA,            /* notify destination that pmt data has been received */
    E_DEST_CMD_UPDATE_BUFFER_INFO,       /* notify destination about buffer paramters */
    E_DEST_CMD_ERROR_NOTIFICATION,       /* notify destination that error occur, and pumping is halted*/
    E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE, /* notify edge of file notification to the dest filter */
    E_DEST_CMD_STEP_IFRAME,              /* request the destination to step an Iframe that was already pushed to it */
    E_DEST_CMD_STREAMING_MODE,           /* Set the streaming mod to either playback content or live content */
    E_DEST_CMD_UNDERFLOW_RAISE_CHECK,    /* To check, any pending underflow events there or not for trick to play scenario. */
    E_DEST_CMD_LAST_TAG
};


struct DEST_CMD_SET_SPEED_DATA
{
    ITEM     *p_item;     /* this item could either be in running or prepared states */
    XLONG   speed;       /* speed where positive values are forward and negative are
							for reverse direction of play (i.e. 1000 is normal play,
							-2000 is reverse at double speed)*/
    XBOOL    is_reverse_blocks; /* is the speed to be treated as reverse blocks mode */
    XBOOL    is_key_frame;   /* is the speed to be treated as key frame mode */
    int      key_frame_display_interval;  /* in key frame mode, the amount of time each key frame should be displayed */
    bool     display_slave_mode; /* mark that logic of deciding when to display frames is outside MS, for eg: ABR-client lib. */
};

struct DEST_CMD_NEW_PACKET_OFFSET_DATA
{
    MS_PACKET_NUMBER packet_offset;
    XULONG           num_packets;
    XI64             packet_time;
};

struct DEST_CMD_SEEK_WRITE_DATA
{
	MS_SEEK_MODE  origin;
	XI64		   write_offset;
};

struct DEST_CMD_SEND_PMT_DATA
{
    const void        	*p_data;
    unsigned int         length;
    MS_PACKET_NUMBER  	 start_packet64;
};

struct DEST_CMD_UPDATE_FILE_DATA
{
    const char * p_file_name;
    XBOOL append_to_file;
    XBOOL open_file;
};

struct DEST_CMD_UPDATE_BUFFER_INFO
{
    char 	*p_buffer;
    uint32_t 	 size;
};

struct DEST_CMD_ERROR_NOTIFICATION_INFO
{
    MS_STATUS ms_status;
};

struct DEST_CMD_SEND_EDGE_OF_FILE_DATA
{
    /* true marks end of file.
       false marks begining of file */
    bool eof;
    /* true means that the stream was restarted and the previous eof/bof state should be reset */
    bool reset_previous_state;
};

struct DEST_CMD_STREAMING_MODE
{
    STREAMING_MODE mode;
};

struct DEST_CMD
{
    DEST_CMD_TAG tag;
    union
    {
        DEST_CMD_SET_SPEED_DATA         set_speed_data;
        DEST_CMD_NEW_PACKET_OFFSET_DATA new_packet_offset_data;
	DEST_CMD_SEND_PMT_DATA          send_pmt_data;
	DEST_CMD_SEEK_WRITE_DATA        seek_write_data;
	DEST_CMD_UPDATE_FILE_DATA       update_file_data;
	DEST_CMD_UPDATE_BUFFER_INFO 	update_buffer_info_data;
	DEST_CMD_ERROR_NOTIFICATION_INFO 	error_notification_data;
	DEST_CMD_SEND_EDGE_OF_FILE_DATA         edge_of_file_info;
	DEST_CMD_STREAMING_MODE                  streaming_mode;
    } data;
};

/**
 * @brief Dest content header in-band commands
 */
enum DEST_IN_BAND_CMD_TYPE
{
    DEST_IN_BAND_CMD_TYPE_INVALID        = 0,
    DEST_IN_BAND_CMD_TYPE_SPLICE_DISCONT = 1,
    DEST_IN_BAND_CMD_TYPE_STREAM_DISCONT = 2,
    DEST_IN_BAND_CMD_TYPE_LAST           = 3
};

enum DEST_IN_BAND_CMD_ACTION_TIME
{
    DEST_IN_BAND_CMD_ACTION_TIME_INVALID = 0x0,
    DEST_IN_BAND_CMD_ACTION_TIME_BEFORE  = 0x1,
    DEST_IN_BAND_CMD_ACTION_TIME_AFTER   = 0x2,
    DEST_IN_BAND_CMD_ACTION_TIME_LAST    = 0x4
};

struct DEST_IN_BAND_CMD
{
    DEST_IN_BAND_CMD_TYPE        type;
    DEST_IN_BAND_CMD_ACTION_TIME time_bitmask;
#ifdef ENABLE_DYNAMIC
    union
    {
	DemuxChunkSpliceInfo splice_discont_data;
    } data;
#endif /*ENABLE_DYNAMIC*/
};

/* this struct will hold the DRM sublicense or raw license info */
struct SUB_LICENSE_INFO
{
    XBOOL    is_valid;
    uint32_t length;
    uint8_t  info[64];
};

struct RAW_LICENSE_INFO
{
    XBOOL    is_valid;
    uint32_t length;
    uint8_t  *p_buf;
};

struct IV_INFO
{
    XBOOL    is_valid;
    uint32_t length;
    uint8_t  *p_buf;
};

struct DRM_INFO
{
    SUB_LICENSE_INFO sub_license_info;
    RAW_LICENSE_INFO raw_license_info;
    IV_INFO          iv_info;
};

struct SPACE_REQUIRED_INFO
{
    XBOOL    is_additional_space_required;
    XULONG   total_num_bytes_required;
};

typedef struct _PES_DATA_INFO
{
    XBOOL                is_pes_header_needed; /* indicate wheather PES header should be added to the data */
    XBOOL                is_pts_needed_in_pes_header; /* indicate if PTS field is needed in the PES  header */
    XI64                 pts;
    XBOOL  		 is_VC1; /* indivcate weather the content is in VC1 codec */
    XBOOL  		 should_add_vc1_sequence_header; /* may used if the content is in VC1 codec */
    XULONG 		 extra_data_length;              /* some extra data to be added to the pes header in some cases*/
    char   		*p_extra_data ;
    XULONG               video_height;
    XULONG               video_width;
    XBOOL                is_start_of_frame;
    XBOOL                is_first_frame;
}PES_DATA_INFO;
/* this struct is used to supply information about a chunk of data that is about
   to be read. */

#ifdef __cplusplus
class DEST_CONTENT_HEADER
{
public:

    DEST_CONTENT_HEADER();

    /* garbage bytes before packet_data */
    XULONG            	 garbage_bytes_before;
    /*
      TBD: How is this defined?
      the first byte of packet_data is the first byte of the file ???
    */
    XBOOL             	 is_begin_of_file;
    /*
       the first packet is not continuing the last packet of the
       previous chunk.
    */
    XBOOL             	 is_discontinuity;
    /*
      the ssrc as appears in the rtp header of this content
    */
    uint32_t 		ssrc;
    /*
       packet number and time of first bytes of packet_data, may only be
       the end part of the specified packet
    */
    MS_PACKET_NUMBER  	first_packet_number;
    /* if equals -1 => not supported */
    XI64              	first_packet_time_stamp;
    /* how many bytes are missing from begining or first packet */
    XULONG            	offset_into_first_packet;
    /* number of bytes of data that is part of wanted packets */
    XULONG            	packet_bytes_data;
    /* time stamp of the last packet (if equals -1 => not supported) */
    XI64              	 last_packet_time_stamp;

    /* in reverse block mode, marking whether this chunk is an
       begining/end of a smooth rewind block */
    XBOOL                is_begin_of_reverse_block;
    XBOOL                is_end_of_reverse_block;
    /*
       marked in key frame mode (based on MD info), flags if first
       or last packet of packet_bytes_data is start or end of a
       key frame (in such a case the first or last packet should be
       whole,
       i.e. packet_bytes_data - first_packet_length)%packet_length) == 0)
    */
    XBOOL             	 is_begin_of_key_frame;
    XBOOL             	 is_end_of_key_frame;
    /*
      marked in key frame mode, if the chunk is an excat I-Frame (i.e.
      a portion of data read from file using MDI I-Frame indexing),
      or if this is part of data read without I-Frame indexing:
      We read a big-enough chunk of data, stream it and let the decoder
      find the first I-Frame contained in it.
      Called "DVB" as in DVB there is no good I-Frame indexing.
      (PES start is known, but there could be PES per every frame,
      or per GOP, in which case we don't know I-Frame length).
    */
    XBOOL             	 is_dvb_i_frame;
    /*
       Unique, incremential ID of the I-Frame, given by positioner.
    */
    XULONG            	 i_frame_id;

    /*
       garbage bytes after packet_data, this garbage may only exist
       if the preread request for specified that there is more room
       in the reader's buffer than the actual amount of bytes
       requested.The read pointer in the source will be updated to
       point directly following garbage_bytes_after, i.e. the next
       read from the source will begin after this garbage
    */
    XULONG            	 garbage_bytes_after;
    /*
       the last byte of packat_data is the last byte of the file
    */
    XBOOL             	 is_end_of_file;
    XBOOL             	 is_change_in_period;
    XBOOL             	 is_eop_download_triggered;/* indicates that edge of the period download(subtitle refresh) retriggered. */
    XBOOL             	 is_packet_to_be_discard;/* indicates that packets to be discarded after subtitle refresh trigger. */

    PACKET_DESC *p_packet; /* points to start of packet list */
    XULONG no_of_packet; /* no of packets in the list */
    char                *p_src; /* pointer to location of the start of
				   the content block to read */
    XULONG               num_bytes; /* amount of data available at
				       the start position */
    char                *p_src_aux; /* pointer to location of auxiliary
				       data to read (used for wrap around) */
    XULONG               num_bytes_aux;	/* amount of auxiliary data available
					   at the auxiliary location */
    int 	 sync_number; /* a number that enable synchronization
				 with a commands channel (in a client-server architecture) */
	int 	chunk_number;
    /* dest in-band command data */
    DEST_IN_BAND_CMD     in_band_command;
    XBOOL                do_not_write_last_lcm; /*indicates whether to write last LCM */

    DRM_INFO drm_info;


    SPACE_REQUIRED_INFO space_required_info;

    PES_DATA_INFO        pes_data_info;

    /* this variable is only valid if is_end_of_file or is_begin_of_file is XTRUE
       it indicates if the edge of file the was hit is a virtual boundary
     */
    XBOOL                is_virtual_boundary_reached;

    XI64             encoded_PTS;

    XI64             decoded_PTS;
	XBOOL 			is_pts_same;
    XBOOL                is_end_of_chunk; /* used in case of persistent connection to horizontal client (e.g. DLNA).
					    indicates whether this is last chunk in the client's request.
					    set by range_limiter, verified by netdest.
					 */
	XBOOL            is_transcode_discontinuity;
    XBOOL            is_secure; /* true for Secured Video Pipeline flow */

    /*
       NOTE, if you add additional fields, make sure that default value is zero
       otherwise initializing the header by memset may cause unwanted behavior
     */

	/*
	  NOTE 2: IMPORTANT: When you add additional fields, make sure to update the Merge header and split header
	  functions accordingly, if needed. You may want to update the debug functions associated with printing 
	  header info as well.
	 */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

};
};
#endif
#endif /* DESTINATION_HPP */
