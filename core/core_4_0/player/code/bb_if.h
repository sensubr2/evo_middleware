/*************************************************************************************************************
                           bb_if.h  -  BBClientSDK 
                             -------------------
    begin                : Sun Jan 25 2004
    copyright            : (C) 2004 by BitBand Technologies Ltd. All right reserved.
    email                : gena@bitband.com
--------------------------------------------------------------------------------------------------------------
    BitBand Video Client - Version 2.0
--------------------------------------------------------------------------------------------------------------
Copyright (C) BitBand Technologies Ltd. 2000-2004, All rights Reserved.
This program contains proprietary information and/or trade secrets of BitBand Technologies Ltd.
It is provided under a license agreement containing restrictions of warranty, use,
disclosure and redistribution,and is also protected by Copyright, patent and other intellectual
and industrial property laws.Reverse engineering, disassembly
or decompilation of this program is prohibited.

--------------------------------------------------------------------------------------------------------------
                                Modifications
--------------------------------------------------------------------------------------------------------------
    Name            Ver             Date            Description
    -----------     ---------   ------------    --------------------------------------------------------------
    Gena.R          2.0                         - Initial version
    Gena            2.0.18      27/04/2004      - Add function bbsdk_update_decoder_data_size
                                                - Func. bbsdk_get_current_pos changet 
                                                    to bbsdk_get_current_pos_msec and
                                                    func. bbsdk_get_duration to bbsdk_get_duration_msec  
                    2.0.24      01/06/2004      - Add new function - bbsdk_set_decoder_data_size
                    2.0.26      06/06/2004      - Add parameter lastPTS to bbsdk_fast_forward and 
                                                    bbsdk_fast_backward functions                                            
                    2.0.31      21/06/2004      - Add new function bbsdk_get_data_from_pos
                    2.0.32      08/07/2004      - Add new function bbsdk_set_total_play_time
                    2.0.33      14/07/2004      - Add new functions bbsdk_cfg_load_param_mem and bbsdk_cfg_load_param_url
                    2.0.34      18/07/2004      - Add new function bbsdk_set_external_buf
    Gena.R          2.1.00      15/08/2004      - Add IPv6 support
                    2.1.03      02/09/2004      - Add new function bbsdk_get_cur_pos_msec_by_pts 
                    2.1.06      10/10/2004      - Add new function bbsdk_is_encrypted
                    2.1.10      29/11/2004      - Add new functions bbsdk_get_state, bbsdk_get_recv_pack_num, bbsdk_get_lost_pack_num
                    2.1.11      03/01/2005      - Add new function bbsdk_play_ex
                    2.1.22      28/08/2005      - Add new function bbplst_set_pltv_entry_options
                    2.1.22      31/08/2005      - Add new function bbsdk_set_utc_time
                    2.1.30      29/04/2006      - Add a new function bbsdk_pltv_stop and bbsdk_plst_get_entry_id
                    2.1.30      29/05/2006      - Add a new function bbsdk_get_entry_pltv_timer
                    2.1.32      27/06/2006      - Add a new function bbsdk_seek_ex
**************************************************************************************************************/

#ifndef BB_IF_H
#define BB_IF_H

#include <stdio.h>
#include <time.h>

#ifdef __cplusplus
extern "C" 
{
#endif

typedef void * HBBSDK;

/* Content media types */
typedef enum {
    NONE_BBMT,
    MPEG1_SYSTEM_BBMT,
    MPEG2_PROGRAM_BBMT,
    MPEG2_TRANSPORT_BBMT,
    MPEG4_PROGRAM_BBMT,
    MPEG4_TRANSPORT_BBMT,
	UNKNOWN_BBMT = 100
} BB_MEDIA_TYPE;

/* RTSP transpor protocol types */
typedef enum {
    RTSP_UDP,
    RTSP_RTP,
    RTSP_TCP
} RTSP_TRANSP;

/* Stream types */
typedef enum 
{ 
	NO_STRM,
	HTTP_STRM,
	RTSP_STRM,
	UDP_STRM,
    IGMP_STRM,
	RTP_STRM,
	SLV_STRM,
    FTP_STRM,
    FILE_STRM
} STREAM_TYPE;

/* Configuration parameters */
typedef enum {
    NONE_PARAM,
    /* Debug parameters */
    DEBUG_LEVEL_PARAM, REMOTE_DEBUG_PARAM, 

    /* Global parameters */
    USER_AGENT_PARAM, STBID_PARAM, LOOP_ENABLED_PARAM,
    LOAD_CONFIG_TIMEOUT_PARAM, LOAD_PLIST_TIMEOUT_PARAM,
    SRV_NFOUND_DELAY_PARAM, FIND_SRV_RETRIES_PARAM,
    MAX_BITRATE_PARAM, LOCAL_IP_PARAM, LOCAL_IF_NAME_PARAM,
	SGATEWAY_IP_PARAM,
    DECODER_BUF_SIZE_PARAM, UPDATE_TIME_FROM_SG_PARAM,

    /* Buffer management parameters */
    BUF_SIZE_SEC_PARAM, MAX_BUF_SIZE_KBYTE_PARAM, DEF_BUF_SIZE_KBYTE_PARAM, 
    
    /* Thread priority parameters */
    RT_THREAD_PRIORITY_PARAM, NRT_THREAD_PRIORITY_PARAM,
    
    /* HTTP parameters */
    HTTP_FSRV_TIMEOUT_PARAM, HTTP_GOOD_LOAD_PARAM, 
    HTTP_CONN_TIMEOUT_PARAM, HTTP_RESP_TIMEOUT_PARAM,  HTTP_DRECV_TIMEOUT_PARAM,
    /* HTTP fast seek param */
    HTTP_FSEEK_FRAME_PARAM, HTTP_FILTER_ENABLE_PARAM,

    /* RTSP parameters */
    RTSP_FSRV_BY_DESCR_PARAM, RTSP_FSRV_TIMEOUT_PARAM, RTSP_GOOD_LOAD_PARAM, 
    RTSP_CONN_TIMEOUT_PARAM, RTSP_RESP_TIMEOUT_PARAM,  
    RTSP_TCP_CONN_TIMEOUT_PARAM, RTSP_DRECV_TIMEOUT_PARAM,
    RTSP_MAX_RETR_PARAM, RTSP_QOS_MAX_REC_PARAM,
    
    /* RTSP data transfer protocol UDP/RTP/TCP */
    RTSP_PROTOCOL_PARAM,
    
    PLTV_DELAY_PARAM,
    
    /* RTSP speed parameters */
    RTSP_MAX_SPEED_X100_PARAM, RTSP_BUF_TOP_MSEC_PARAM, RTSP_BUF_LOW_MSEC_PARAM,
    
    /* RTSP position calculation */
    RTSP_CONTIN_BY_PTS_PARAM, RTSP_TCP_BUF_LIMIT_PARAM, 
    
    /* RTSP/RTP/UDP UDP port parameters */
    RTSP_UDP_PORT_START_PARAM, RTSP_UDP_PORT_NUMB_PARAM,
    RTSP_UMAP_TIMEOUT_SEC_PARAM,
	
	RTSP_KEEPALIVE_NUM_PARAM, 

    /* UDP/RTP/MCAST/SLIVE Parameters */
    UDP_RECON_DELAY_PARAM,
    UDP_MAX_RETR_PARAM,
    UDP_DRECV_TIMEOUT_PARAM,
    UDP_FEC_DISABLE_PARAM
} CONF_PARAM_ID;

typedef enum
{
    BBSDK_ERROR_OK = 0x0,
    
    /* General errors */
    BBSDK_MEMORY_ERROR,    
    BBSDK_SOCKET_ERROR,
    
    /* Encryption error */
    BBSDK_CRYPTO_DISABLED       = 0x10,    
    BBSDK_CRYPTO_KEY_ERROR,    
    
    /* Server reponce error */
    BBSDK_SRV_RECONNECT         = 0x100,
    BBSDK_SRV_FIND_RETRIES_ERROR,   
    
    BBSDK_SRV_REP_UNKNOWN       = 0x1000,
    BBSDK_SRV_REP_TIMEOUT,
    BBSDK_SRV_REP_ERROR,
    BBSDK_SRV_HEADER_ERROR,   
    BBSDK_SRV_REP_NOT_ENOUGH_BANDWIDTH, 

    BBSDK_RTP_HEADER_ERROR,    
    BBSDK_DATA_RECV_TIMEOUT,
    
    /* Other errors */
    BBSDK_INTERN_ERROR          = 0x10000,
    BBSDK_PLAY_OVER_ERROR,
    BBSDK_PLTV_TIMEOUT,
    BBSDK_PLTV_WINDOW,

    /* Flag of critical error */
    BBSDK_CRITICAL_ERROR        = 0x8000000 
} BBSDK_ERROR;


/* debug levels definition */
typedef enum { ERROR_MSG = 1, WARNING_MSG = 2, INFO_MSG = 4, DEBUG_MSG = 8, DEBUG_RT_MSG = 0x10 } DEBUG_MSG_TYPE;

enum { SEEK_ENABLED = 1, FFORW_ENABLED = 2, FBACK_ENABLED = 4 };

typedef enum { ERROR_BB_STATE = -1, STOP_BB_STATE = 0, PLAY_BB_STATE, PAUSE_BB_STATE, FFORW_BB_STATE, FBACK_BB_STATE } BBSDK_STATE;

typedef int int32;
typedef unsigned int uint32;

#define DISABLE_LONGLONG
#if defined(DISABLE_LONGLONG)
		typedef long int64;
		typedef uint32 uint64;
#else
	#if defined(_WIN32)
		typedef __int64 int64;
		typedef unsigned __int64 uint64;
	#else
		typedef long long int64;
		typedef unsigned long long uint64;
	#endif
#endif
typedef unsigned char BOOL_T;
#define TRUE_T 1
#define FALSE_T 0

/** 
* Request next key (must be non block !) 
* @param udata 
* pointer to user object
*
* @param kplid 
* KPLID 
*/ 
extern void bbsdk_request_next_key(void* udata, char* kplid); 

/** 
* Request kplv
* @param udata 
* pointer to user object
* 
* @param kplid 
* KPLID 
* 
* @param kplv 
* pointer to buffer for kplv 
* 
* @param kplv_size 
* size of buffer 
*/
extern char* bbsdk_get_kplv(void* udata, char* kplid, char* kplv, int kplv_size);


extern void bbsdk_msleep(uint32 msec);
extern void debug_msg(DEBUG_MSG_TYPE type, char* msg, ...);
extern char* bbsdk_get_utc_str(char* buf, int size, time_t time_info);

/* ------------ Logs and debug message functions --------------*/

/**
  * Set debug level
  * @param level
  *        mask of debug levels 
  */
void bbsdk_set_debug_level( uint32 level );

/**
  * Set log file
  * @param log_file 
  *        log file handle 
  */
void bbsdk_set_log_file( FILE* log_file );


/* ------------ Create/Destroy BB SDK --------------*/

/**
  * Create BitBand SDK object
  * @param udata
  *        Pointer to user object (passed to user functions)
  */
HBBSDK bbsdk_create(void* udata);

/**
  * Close and destruct object
  * @param h
  *
  */
void bbsdk_close( HBBSDK h );

/**
  * Set external buffer
  * @param h
  *        BitBand SDK object handle
  * @param unsigned char* buf
  *        Pointer to buffer
  * @param size
  *        Size of buffer
  */
void bbsdk_set_external_buf( HBBSDK h, unsigned char* buf,  uint32 size );

/*------------- Configuration managment functions --------------*/

/**
  * Load configuration parameters from file
  * @param h
  *        BitBand SDK object handle
  * @param FileName
  *        Path and file name for read parameters
  */
BOOL_T bbsdk_cfg_load_param( HBBSDK h, char* FileName );

/**
  * Load configuration parameters from memory
  * @param h
  *        BitBand SDK object handle
  * @param mem
  *        pointer to memory
  */
BOOL_T bbsdk_cfg_load_param_mem( HBBSDK h, char* mem );

/**
  * Load configuration parameters from URL
  * @param h
  *        BitBand SDK object handle
  * @param URL
  *        URL for configuration download
  */
BOOL_T bbsdk_cfg_load_param_url( HBBSDK h, char* url );

/**
  * Save configuration parameters to file
  * @param h
  *        BitBand SDK object handle
  * @param FileName
  *        Path and file name for store parameters
  */
BOOL_T bbsdk_cfg_save_param( HBBSDK h, char* FileName );

/**
  * Change parameter
  * @param h
  *        BitBand SDK object handle
  * @param ParamId
  *        ID of Parameter
  * @param Value
  *        Pointer to value
  * @param Size
  *        Size of value
  */
BOOL_T bbsdk_cfg_set_param( HBBSDK h, int ParamId, void* Value, int Size );

/**
  * Get parameter
  * @param h
  *        BitBand SDK object handle
  * @param ParamId
  *        ID of parameter
  * @param Value
  *        Pointer to value
  * @param Size
  *        Size of value
  */
BOOL_T bbsdk_cfg_get_param( HBBSDK h, int ParamId, void* Value, int Size );

/**
* Print list of parameters
* @param h
  *        BitBand SDK object handle
*/
void bbsdk_cfg_print_param(HBBSDK h);


/* ------------ Play list managment functions --------------*/

/**
  * Open play list from local file
  * @param h
  *        BitBand SDK object handle
  * @param FileName
  *        Open play list from file
  */
BOOL_T bbsdk_plst_open_file( HBBSDK h,  char* FileName );

/**
  * Download play list from URL
  * @param h
  *        BitBand SDK object handle
  * @param URL
  *        Download play list from URL
  */
BOOL_T bbsdk_plst_open_url( HBBSDK h,  char* URL );

/**
  * Open PlayList from memory
  * @param h
  *        BitBand SDK object handle
  * @param Buf
  *        Pointer to buffer contain play list
  * @param Size
  *        Size of buffer
  */
BOOL_T bbsdk_plst_open_mem( HBBSDK h,  char* Buf, int Size );

/**
  * Add new entry to PlayList
  * @param h
  *        BitBand SDK object handle
  * @param URL
  *        Pointer to URL
  */
int bbsdk_plst_add_entry( HBBSDK h,  char* URL );

/**
  * Add alternative Host IP
  * @param h
  *        BitBand SDK object handle
  * @param EntryID
  *
  * @param HostIP
  *        Addition Host IP
  * @param Prior
  *        Host Priority (0-255 0 - Highest)
  */
BOOL_T bbsdk_plst_add_host( HBBSDK h, int EntryID,  char* HostIP, int Prior );

/**
  * Set entry options
  * @param h
  *        BitBand SDK object handle
  * @param EntryId
  *        Entry ID
  * @param SeekEnable
  *        Enable seeking for this entry
  * @param StartTime
  *        Play start time (in msec)
  * @param Duration
  *        Play duration (in msec)  -1 - Play from start time to end of asset
  */
BOOL_T bbsdk_plst_set_entry_options( HBBSDK h, int EntryId, BOOL_T SeekEnable, uint32 StartTime, uint32 Duration);


/**
  * Set PAUSE/LIVE TV options
  * @param h
  *        BitBand SDK object handle
  * @param PLTvWinMin
  *        PLTV window size (in minutes) value <= 0 - not limited
  * @param PLTvTimerMin
  *        PLTV timer (in minutes) value <= 0 - not limited
  */
BOOL_T bbsdk_plst_set_pltv_entry_options( HBBSDK h, int EntryId, unsigned int PLTVWinMin, unsigned int PLTVTimerMin );

/**
  * Get entry Id by channel IP and Port
  * @param h
  *        BitBand SDK object handle
  * @param Channel IP (string) or 
  *        IP[:Port] in this case the Port parameter should be equal  0
  * @param Port
  *        Channel Port number
  * return -1 if not found
  */
int bbsdk_plst_get_entry_id( HBBSDK h, char* ChannelIP, int Port );

/* ------------ Stream managment function ------------------*/

/**
  * Play selected entry from position
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Number of entry
  * @param Position
  *        Start position (msec)
  */
BOOL_T bbsdk_play( HBBSDK h, int EntryNum, uint32 Position);

/**
  * Play selected entry from position
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Number of entry
  * @param Position
  *        Start position (msec)
  * @param Scale
  *        Play scale
  */
BOOL_T bbsdk_play_ex( HBBSDK h, int EntryNum, uint32 Position, int Scale);


/**
  * Pause stream
  * @param h
  *
  */
BOOL_T bbsdk_pause( HBBSDK h );

/**
  * Continue normal plaing.
  * @param h
  *        BitBand SDK object handle
  * @param last_pts
  *        Last video PTS transfered to decoder
  */
BOOL_T bbsdk_continue( HBBSDK h, uint64 last_pts );

/**
  * Stop stream
  * @param h
  *
  */
BOOL_T bbsdk_stop( HBBSDK h );

/**
  * Stop pltv sesion and return back to live stream
  * @param h
  *
  */
BOOL_T bbsdk_pltv_stop( HBBSDK h );

/**
  * Play fast forward stream with intended scale.
  * @param h
  *        BitBand SDK object handle
  * @param Scale
  *        Scale factor
  * @param last_pts
  *        Last video PTS VideoPTS from decoder
  */
BOOL_T bbsdk_fast_forward( HBBSDK h, int Scale, uint64 last_pts );

/**
  * Play fast backward stream with intended scale.
  * @param h
  *        BitBand SDK object handle
  * @param Scale
  *        Scale factor
  * @param last_pts
  *        Last video PTS VideoPTS from decoder
  */
BOOL_T bbsdk_fast_backward( HBBSDK h, int Scale, uint64 last_pts );

/**
  * Seek stream to intended position (in milliseconds) local/global
  * @param h
  *        BitBand SDK object handle
  * @param Position
  *        Seeking position (msec)
  * @param Global
  *        Type of seek operation Local/Global
  */
BOOL_T bbsdk_seek( HBBSDK h, uint32 Position, BOOL_T Global );

/**                
  * Seek stream to target position (in milliseconds) local/global
  * @param h
  *        BitBand SDK object handle
  * @param Position
  *        Seeking position (msec)
  * @param Scale
  *        Scale factor
  * @param Global
  *        Type of seek operation Local/Global
  */
BOOL_T bbsdk_seek_ex( HBBSDK h, uint32 Position, int Scale, BOOL_T Global );

/**
  * Play next play list entry
  * @param h
  *
  */
BOOL_T bbsdk_play_next_entry( HBBSDK h );

/**
  * Play previous play list entry
  * @param h
  *
  */
BOOL_T bbsdk_play_prev_entry( HBBSDK h );

/**
  * Read data to buffer
  * @param h
  *        BitBand SDK object handle
  * @param unsignedChar*Buf
  *        Pointer to buffer
  * @param Size
  *        Size of buffer
  */
int bbsdk_read_data( HBBSDK h, unsigned char* Buf, int Size );

/**
  * Read data to buffer without deleting from ring buffer
  * @param h
  *        BitBand SDK object handle
  * @param uint32 Pos
  *        Offset from begin of ring buffer
  * @param unsignedChar*Buf
  *        Pointer to buffer
  * @param Size
  *        Size of buffer
  */
int bbsdk_get_data_from_pos( HBBSDK h,  uint32 Pos, unsigned char* Buf, uint32 Size);

/*-------------------- Stream information function ----------------*/
                                                                     
/**
  * Indicate of discontinuity. After arrive discontinue function ReadData return -1. For
  * continuing reading data need call to bbsdk_reset_discontinue function.
  * @param h
  *
  */
BOOL_T bbsdk_is_discontinuity( HBBSDK h );

/**
  * Reset discontinuity flag
  * @param h
  *
  */
BOOL_T bbsdk_reset_discontinuity( HBBSDK h );

/**
  * Indicate end of play list.
  * @param h
  *
  */
BOOL_T bbsdk_end_of_playlist( HBBSDK h );

/**
  * Return Number of entys
  * @param h
  *
  */
int bbsdk_get_entry_number( HBBSDK h);

/**
  * Return curent entry number
  * @param h
  *
  */
int bbsdk_get_cur_entry( HBBSDK h);

/**
  * Return TRUE if new entry
  * @param h
  *
  */
int bbsdk_is_new_entry( HBBSDK h);

/**
  * Return (depends of type) local/global position in milliseconds
  * @param h
  *
  * @param Global
  *        Type of position Local/Global
  */
uint32 bbsdk_get_current_pos_msec( HBBSDK h, BOOL_T Global );

/**
  * Return (depending on type) local/global position in milliseconds by PTS
  * @param h
  *        BitBand SDK object handle
  * @param last_pts
  *        Last video PTS VideoPTS from decoder
  * @param Global
  *        Type of position Local/Global
  */
uint32 bbsdk_get_cur_pos_msec_by_pts( HBBSDK h, uint64 last_pts, BOOL_T Global );

/**
  * Return (depends of type) local/total duration in milliseconds
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Number of entry (-1 - Total)
  */
uint32 bbsdk_get_duration_msec( HBBSDK h, int EntryNum );

/**
  * Get current or selected entry author
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Entry number (-1 - current)
  */
char* bbsdk_get_entry_author( HBBSDK h, int EntryNum );

/**
  * Get current or selected entry protocol
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Entry number (-1 - current)
  */
STREAM_TYPE bbsdk_get_entry_protocol( HBBSDK h, int EntryNum );

/**
  * Get current or selected entry title
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Entry number (-1 - current)
  */
char* bbsdk_get_entry_title( HBBSDK h, int EntryNum );

/**
  * Get current or selected entry PLTV mode
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Entry number (-1 - current)
  */
BOOL_T bbsdk_get_entry_pltv( HBBSDK h, int EntryNum );


/**
  * Return current or selected entry PLTV window size in sec
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Entry number (-1 - current)
  */
int32 bbsdk_get_entry_pltv_window( HBBSDK h, int EntryNum );

/**
  * Return current or selected entry PLTV timer in sec
  * @param h
  *        BitBand SDK object handle
  * @param EntryNum
  *        Entry number (-1 - current)
  */
int32 bbsdk_get_entry_pltv_timer( HBBSDK h, int EntryNum );

/**
  * Check if current entry seekable
  * @param h
  *        BitBand SDK object handle
  */
int bbsdk_get_seekable_state( HBBSDK h );

/**
  * Return buffer size
  * @param h
  *
  */
uint32 bbsdk_get_buffer_size( HBBSDK h );

/**
  * Return size of data existed in buffer.
  * @param h
  *
  */
uint32 bbsdk_get_buf_data_size( HBBSDK h );


/**
  * Return bitrate of current stream
  * @param h
  *        BitBand SDK object handle
  */
unsigned int bbsdk_get_bitrate(HBBSDK h);

/**
  * Return content type of current stream
  * @param h
  *        BitBand SDK object handle
  */
int bbsdk_get_cont_type(HBBSDK h);


/**
  * Return number of received packets
  * @param h
  *        BitBand SDK object handle
  */
uint32 bbsdk_get_recv_pack_num(HBBSDK h);

/**
  * Return number of lost packets
  * @param h
  *        BitBand SDK object handle
  */
uint32 bbsdk_get_lost_pack_num(HBBSDK h);

/**
  * Return TRUE if content encrypted
  * @param h
  *        BitBand SDK object handle
  */
BOOL_T bbsdk_is_encrypted(HBBSDK h);


/**
  * Return IP of current selected server.
  * @param h
  *        BitBand SDK object handle
  */
char* bbsdk_get_server_ip(HBBSDK h);

/**
  * Return SDK error.
  */
uint32 bbsdk_get_error(HBBSDK h);

/**
  * Return current scale factor.
  * @param h
  *        BitBand SDK object handle
  */
int bbsdk_get_scale(HBBSDK h);

/**
  * Return last start position (msec).
  */
uint32 bbsdk_get_last_start_pos(HBBSDK h);


/**
  * Update actually decoder data size.
  * @param h
  *        BitBand SDK object handle
  */
void bbsdk_set_decoder_data_size(HBBSDK h, uint32 size);


/**
  * Set total play time (minutes).
  * @param h
  *        BitBand SDK object handle
  * @param time
  *        total play time in minutes, 0 - reset total play time
  */
void bbsdk_set_total_play_time(HBBSDK h, int time_min);

/**
  * Return current SDK state.
  * @param h
  *        BitBand SDK object handle
 */
BBSDK_STATE bbsdk_get_state(HBBSDK h);

/**
  * Set UTC time.
  * @param time
 */
void bbsdk_set_utc_time(time_t time_info);

/**
  * Return version of SDK.
  * @param h
  *        BitBand SDK object handle
  */
uint32 bbsdk_get_version(void);
#ifndef _WIN32
extern char* strupr(char* str);
#endif


#ifdef __cplusplus
}
#endif

#endif /* BB_IF_H */

