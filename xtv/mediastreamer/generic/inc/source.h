#ifndef SOURCE_H
#define SOURCE_H

#include "ms_types.h"

/*----------------------------------------------------
 * NOTE: These definition are only for DERIVED classes from source classes (srcpull and srcpush)
 * --------------------------------------------------*/

/* Virtual function definitions */


/* Virtual table definition */

typedef enum POSITION_REFERENCE_
{
    E_POSITION_UNDEF = 0,
    E_POSITION_START,               /* relative to start of content */
    E_POSITION_END,                 /* relative to end of content */
    E_POSITION_CUR,                 /* relative to current position within content */
    E_POSITION_LAST
} POSITION_REFERENCE;

typedef enum _SRC_CMD_TAG
{
    E_SRC_CMD_UNDEF_TAG = 0,

    E_SRC_CMD_FRAME_PROCESSED_TAG,        /* usually frame decoded, optional, only in key frame mode */
    E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG, /* notify source that dest finished consuming data */
    E_SRC_CMD_SET_POSITION_TAG,            /* request change of position */
    E_SRC_CMD_REMUX_RESET,                /* request remux reset */
    E_SRC_CMD_FILE_READY,                 /* File is ready */ 
    E_SRC_CMD_HIT_ME,                     /* request read needed now, even if buffer is less than LCM  */ 
    E_SRC_CMD_READ_REQUERIMENT_INFO_TAG,
    E_SRC_CMD_FRAME_DECODED,       /* notify the src filter that a nframe was decoded */
    E_SRC_CMD_NO_ENCRYPTION,       /* notify src to avoid encryption */
    E_SRC_CMD_RANGE_INFO, /* contain the requested range. relevant for horizontal client on persistent connection. 
			     (send by netdest to range_limiter) */
    E_SRC_CMD_CONFIG_INBAND_POSITION, /* contain new position. inband means that we config it internally without being 
					 notified by upper MW component. relevant for horizontal client on persistent connection
					 (send by range_limiter to positioner) */
    E_SRC_CMD_RESUME_SUBTITLE,       /* notify the src filter that subtitle can be delivered now. Because video pts is matching with upcoming subtitle data.*/
    E_SRC_CMD_LAST_TAG
} SRC_CMD_TAG;

typedef struct _SRC_CMD_SET_POSITION_DATA
{
    MS_PACKET_NUMBER      position;      /* position in packets from start of item */
} SRC_CMD_SET_POSITION_DATA;

typedef struct _SRC_CMD_FRAME_PROCESSED_DATA
{
    XULONG                i_frame_id;   /* ID of the frame that was just processed */
} SRC_CMD_FRAME_PROCESSED_DATA;

typedef struct _SRC_CMD_FILE_READY_DATA
{
    MS_STATUS	ms_status;
	//XBOOL open_file; /*TODO - do we need it?*/
} SRC_CMD_FILE_READY_DATA;

typedef struct _SRC_CMD_READ_REQUIREMENTS_INFO
{
    XULONG 	quantum_size_bytes;
    XULONG 	alignment_bytes;
    XULONG 	read_timeout;
    XULONG      buffer_threshold_crossed_percentage; 
    XULONG      buffer_threshold_crossed_time_factor;
    XULONG      max_buffer_size;
    XBOOL 	should_pass_data;	
} SRC_CMD_READ_REQUIREMENTS_INFO;

struct SRC_CMD_PERSISTENT_CONNECTION_REQUESTED_RANGE
{
    RANGE_INFO range;
};

struct SRC_CMD_PERSISTENT_CONNECTION_CONFIG_POSITION
{
    XI64          start_time;
    XI64          start_packet;
};

typedef struct _SRC_CMD
{
    SRC_CMD_TAG	tag;
    union
    {
	SRC_CMD_SET_POSITION_DATA	set_position_data;
	SRC_CMD_FRAME_PROCESSED_DATA    frame_processed_data;
	SRC_CMD_FILE_READY_DATA		file_ready_data;
	SRC_CMD_READ_REQUIREMENTS_INFO 	read_requirements_info;
	SRC_CMD_PERSISTENT_CONNECTION_REQUESTED_RANGE range_info;
	SRC_CMD_PERSISTENT_CONNECTION_CONFIG_POSITION position;
  }data;	

} SRC_CMD;

#endif /* SOURCE_H */
