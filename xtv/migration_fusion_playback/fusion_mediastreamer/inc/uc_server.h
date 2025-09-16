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

/** @addtogroup uc_server uc_server
 * @{
 */
/**
 * 
 * @file   uc_server.h
 * @author Yigal Reiss
 * @date   Mon Jan 17 14:44:26 2011
 * 
 * @brief  
 * 
 * 
 */

#ifndef UCSRV_H
#define UCSRV_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "ms_port.h"
#include "avcu_api.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

#define MAX_STREAM_REQUEST (3)

#define UCSRV_ILLEGAL_TIME_STAMP AVCU_API_TIME_STAMP_ILLEGAL
#define UCSRV_REQUEST_TIMEOUT_INVALID	0xFFFFFFFF

/**
 * @brief Notification types for UC SERVER callbacks
 */
typedef enum _UCSRV_NFY_TYPE
{
    UCSRV_NFY_TYPE_INVALID,
    UCSRV_NFY_TYPE_CREATE_CONTEXT_COMPLETED,
    UCSRV_NFY_TYPE_FREE_CONTEXT_COMPLETED,
    UCSRV_NFY_TYPE_READ_REQUEST_COMPLETED,
    UCSRV_NFY_TYPE_SEEK_REQUEST_COMPLETED,
    UCSRV_NFY_TYPE_SET_STREAMING_REQUEST_COMPLETED,
    UCSRV_NFY_TYPE_GET_DURATION_REQUEST_COMPLETED,
    UCSRV_NFY_TYPE_UNSOLICITED_ERROR,
    UCSRV_NFY_TYPE_LAST
} UCSRV_NFY_TYPE;

/**
 * @brief Flags instructing the UC SERVER to perform maniuplations on the bitstream
 */
typedef enum _PROCESSING_FLAGS
{
    F_PROCESSING_FLAGS_NONE                    = 0x00,
    F_PROCESSING_FLAGS_ADD_PES                 = 0x01, /* The data from the bitstream should be wrapped in PES packets. 
							  The PES headers should contain PTSs at least after every discontinuity. */
    F_PROCESSING_FLAGS_VIDEO                   = 0x02, /* Indicates that the request is for a video stream */
    F_PROCESSING_FLAGS_AUDIO                   = 0x04, /* Indicates that the request is for a audio stream */
    F_PROCESSING_FLAGS_SUBS                    = 0x08, /* Indicates that the request is for a subtitles stream */
    F_PROCESSING_FLAGS_ADD_VC1_SEQUENCE_HEADER = 0x10, /* Instructs the UC SERVER to add VC1 sequence header to the beginning of the PES. */
    F_PROCESSING_FLAGS_HANDLE_VC1              = 0x20  /* Indicates that the stream is VC1. This requires emulation prevention to be done on the stream.*/

} PROCESSING_FLAGS;

typedef unsigned long F_PROCESSING_FLAGS;

typedef struct UCSRV_NFY_DATA UCSRV_NFY_DATA;
typedef void (*UCSRV_NFY_FUNC)(UCSRV_NFY_DATA *p_data);
/**
 * @brief Request regarding a single stream
 */
typedef struct _UCSRV_SINGLE_STREAM_REQUEST {
    AVCU_API_STREAM_ID      id;               /* Stream ID*/
    char                    *p_buffer;        /* Pointer to main buffer */
    XULONG                  num_bytes;        /* Number of bytes in the main buffer */
    char                    *p_buffer_aux;    /* Pointer to auxiliary buffer */
    XULONG                  num_bytes_aux;    /* Number of bytes in the auxiliary buffer */
    F_PROCESSING_FLAGS      processing_flags; /* Processing flags - see enumeration */
    AVCU_API_ES_PARAMS      *p_es_params;     /* Requested stream */
    int                     display_offset;   /* Offset in milliseconds. (Positive value shall delay presentation time) */
    XBOOL                   should_swap_endianes; /* indicates if we need to swap the endianes in case of PCM*/

} UCSRV_SINGLE_STREAM_REQUEST;

/**
 * @brief response regarding a single stream
 */
typedef struct _UCSRV_SINGLE_STREAM_RESPONSE {
    AVCU_API_STREAM_ID      id;               /* Stream ID*/
    char                   *p_buffer;         /* Pointer to main buffer */
    XULONG                  num_bytes;        /* Number of bytes in the main buffer */
    char                   *p_buffer_aux;     /* Pointer to auxiliary buffer */
    XULONG                  num_bytes_aux;    /* Number of bytes in the auxiliary buffer */
    int                     frames_returned;  /* Number of COMPLETE frames returned */
    XULONG                  first_frame_time; /* position of first frame returned via this response */
    XULONG                  last_frame_time;  /* position of last frame returned via this response */
    XULONG                  num_frames;       /* number of frames returned */

} UCSRV_SINGLE_STREAM_RESPONSE;

typedef struct _UCSRV_ERROR_HANDLING_USER_DATA
{
    UCSRV_NFY_FUNC cb;
    void *p_user_data;
} UCSRV_ERROR_HANDLING_USER_DATA;

/**
 * @brief Notification data for context creation
 */
typedef struct _UCSRV_CREATE_CONTEXT_NFY_DATA
{
    AVCU_API_CONTEXT_HANDLE ctx;                /* context that was created. */
    void                    *p_streams_info;    /* Descriptions of the streams (components) in the container which was opened */
} UCSRV_CREATE_CONTEXT_NFY_DATA;

/**
 * @brief Notification data for read request
 */
typedef struct _UCSRV_READ_RESPONSE_NFY_DATA {
    AVCU_API_CONTEXT_HANDLE       ctx;                    /* identifies the context for which the corresponding request was made */
    int                           num_streams;            /* number of streams in the response */
    int                           is_eof;                 /* indicates that end of content was reached */
    UCSRV_SINGLE_STREAM_RESPONSE  responses[MAX_STREAM_REQUEST]; /* list of responses. */
    XBOOL                         is_frame_complete;      /* Indicates whether the last chunk of data received from AVCU was 
							     completely copied into the response buffer.*/
    int                           position_in_last_frame; /* In case that the frame was not completely acquired, 
							     this is the zero-based byte position the incomplete frame. */
} UCSRV_READ_RESPONSE_NFY_DATA;

typedef struct _UCSRV_UNSOLICITED_ERROR_NFY_DATA {
    AVCU_API_CONTEXT_HANDLE       avcu_context;
} UCSRV_UNSOLICITED_ERROR_NFY_DATA;

typedef struct _UCSRV_GET_DURATION_NFY_DATA {
    uint32_t duration;
}UCSRV_GET_DURATION_NFY_DATA;
/* seek response */
typedef struct _UCSRV_SEEK_RESPONSE_NFY_DATA{
    XI64 seek_time ; 
    int  is_eof; 
}UCSRV_SEEK_RESPONSE_NFY_DATA; 
/**
 * @brief Generic notification data structure 
 */
struct UCSRV_NFY_DATA
{
    UCSRV_NFY_TYPE     type;           /* Notification type */
    void              *p_user_data;    /* Data that was passed with the request (as last parameter of each asynchronous function). */
    SYSTEM_STATUS      status;         /* status of the response */
    union
    {
	UCSRV_CREATE_CONTEXT_NFY_DATA      create_context_data;  /* data for create context response */
	UCSRV_READ_RESPONSE_NFY_DATA       read_response_data;   /* data for read request response */
	UCSRV_SEEK_RESPONSE_NFY_DATA       seek_response_data;  /* data returned from seek*/
	UCSRV_UNSOLICITED_ERROR_NFY_DATA   unsolicited_error_data; /* error information */
	UCSRV_GET_DURATION_NFY_DATA        get_duration_data;
    } data;
};
/**
 * @brief Generic callback for asynchronous functions of the server. 
 */

/**
 * @brief Read request information 
 */
typedef struct _UCSRV_READ_REQUEST {
    AVCU_API_CONTEXT_HANDLE         context;  /* context on which the request is made */

    int                             num_requests; /* number of stream requests in this request */

    UCSRV_SINGLE_STREAM_REQUEST   requests[MAX_STREAM_REQUEST]; /* distinct stream read requests */

    XBOOL                          *p_cancel_token; /* Pointer to a boolean. When the value pointed by field turns true, 
						       the server should stop the request and return what it has. */

    XBOOL                           do_seek; /* instructs Uc Server to perform seek before performing the read request */

    XULONG                          seek_position; /* Relevant only if "do_seek" is TRUE.
						      In this case the UC SERVER is instructed to seek to a new 
						      position before beginning to read frames. */
    AVCU_API_SEEK_DIRECTION         seek_direction;
    XBOOL                           set_min_position;
    
    XULONG                          minimum_position; /* In effect when set_min_position is TRUE.
							 Forces UC SERVER to return frames of at least "minimum position". 
							 When in effect, this field must be at least seek_position. */

    XBOOL                           set_max_position; 

    XULONG                          maximum_position; /* In effect when set_min_position is TRUE.
							 Forces UC SERVER to return frames of at least "minimum position". 
							 When in effect, this field must be at least seek_position. */

    XBOOL                           set_duration_limit;

    MS_DURATION                     duration_limit;   /* In effect only when set_duration_limit is TRUE. 
						         Limits the request to at most "duration_limit" millis/frames */

    XULONG                          timeout;   /* Timeout for the request, if timeout will expired before request has been served completely
						         request will ended, with the data read so far. timeout value can be UCSRV_REQUEST_TIMEOUT_INVALID, in this case
						         request will ended, after it will be served completely */
    int                             position_in_incomplete_frame; /* In case that the frame was not completely acquired in the previous request, 
								     as signaled in the response, this is the zero-based byte position the 
								     incomplete frame as provided in the response. */
} UCSRV_READ_REQUEST;


/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Initialize the UC Server
 * 
 * 
 * @return MS_STATUS_OK or MS_STATUS_ERROR
 * 
 * @temporal synchronous, immediate 
 *
 */
PUBFUNC MS_STATUS UCSRV_Init(void);

/** 
 * @brief Term the UC Server
 * 
 * 
 * @return MS_STATUS_OK or MS_STATUS_ERROR
 * 
 * @temporal synchronous, immediate 
 *
 */
PUBFUNC void UCSRV_Term(void);

/** 
 * @brief Creates a session context for a content file.
 * @pre UCSRV_Init was called.
 * 
 * @param url - locator of the content file.
 * @param dlna_content_format - content format (mime type) according to dlna specifications 
 * @param cb - callback to be called upon completion of the context creation operation
 * @param p_user_data - user data passed back to the callback (cb)
 * 
 * @temporal asynchronous, immediate
 */
PUBFUNC void UCSRV_CreateContext(char *url, char *dlna_content_format, UCSRV_NFY_FUNC cb, void *p_user_data, UCSRV_ERROR_HANDLING_USER_DATA *p_err_handle_user_data);

/** 
 * @brief Free a previously created context and its corresponding stream information object.
 * 
 * @param ctx context to free
 * @param p_streams_info stream information object to free
 * @param cb callback to call upon completion
 * @param p_user_data user data to pass to callback
 * 
 * @temporal asynchronous, immediate 
 */
PUBFUNC void UCSRV_FreeContext(AVCU_API_CONTEXT_HANDLE ctx, 
			       void *p_streams_info, 
			       UCSRV_NFY_FUNC cb,
			       void *p_user_data);
/** 
 * @brief Read stream packets from the container
 * 
 * @param p_request Information of the requested streams (see UCSRV_READ_REQUEST)
 * @param cb callback to be called 
 * @param p_user_data user data to be returned with the callback
 * 
 * @temporal asynchronous, immediate
 */
PUBFUNC void UCSRV_Read(UCSRV_READ_REQUEST *p_request,
			UCSRV_NFY_FUNC cb,
			void *p_user_data);

/** 
 * @brief Selects the streams to be demultiplexed. 
 * 
 * @param ctx    context on which to perform selection
 * @param video  Video stream selected
 * @param audio  Audio stream selected
 * @param subs   Subtitles stream selected
 * 
 * @temporal synchronous, immediate 
 * @post Further read requests should only be performed on the streams selected. 
 */
PUBFUNC void UCSRV_SelectStreams(AVCU_API_CONTEXT_HANDLE ctx, 
				 AVCU_API_STREAM_ID      video,
				 AVCU_API_STREAM_ID      audio,
				 AVCU_API_STREAM_ID      subs);

PUBFUNC void UCSRV_SetSubtitlesOffset(AVCU_API_CONTEXT_HANDLE ctx,
				      AVCU_API_STREAM_ID      subs,
				      AVCU_API_TIME_OFFSET    offset);


/** 
 * @brief set position against AVCU. will perform simple seek request. 
 * 
 * @param m_avcu_context played context. 
 * @param pos_time       position in milli to seek to . 
 * @param cb             callback function to return. 
 * @param p_user_data    cookie
 * 
 * @temporal asynchronous, long 
 */
PUBFUNC void UCSRV_SetPosition(AVCU_API_CONTEXT_HANDLE m_avcu_context,
			       XI64 pos_time,
			       AVCU_API_SEEK_DIRECTION seek_direction,
			       UCSRV_NFY_FUNC cb,
			       void *p_user_data);

PUBFUNC void UCSRV_SetStreamingStatus(
    AVCU_API_CONTEXT_HANDLE avcu_context,
    XBOOL is_streaming,
    UCSRV_NFY_FUNC cb,
    void *p_user_data);

/** 
 * @brief since the avcu worker thread can be stuck we call avcu from the event manager.
 as AVCU API says, this call will return imidiatelly since we don't want to stuck the 
 event manager thread so this call will only raise a flag in avcu and will do nothing else 
 * 
 * @param contextHandle played context. 
 * 
 * @temporal synchronous, immediate
 */

PUBFUNC void UCSRV_CancelCurrentAvcuOperation(AVCU_API_CONTEXT_HANDLE contextHandle);


/** 
 * @brief notify AVCU we will be start reading again from the net 
 * 
 * @param contextHandle context. 
 * 
 * @temporal synchronous, immediate
 */

PUBFUNC void UCSRV_ResumeAvcu(AVCU_API_CONTEXT_HANDLE contextHandle);

PUBFUNC void UCSRV_GetDuration(
    AVCU_API_CONTEXT_HANDLE avcu_context,
    uint32_t *p_content_duration);

PUBFUNC MS_STATUS UCSRV_ConvertAvcuError2MsError(SYSTEM_STATUS avcu_status);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

#endif /* UCSRV_H */

/** @} end addtogroup uc_server
 */


