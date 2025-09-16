/******************************************************************************
  Copyright (C) 2004 : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Provides asynchrnous work with NET. Allows the client to send
            more than one NET packet in one request.

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Shali $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef NET_SEND_SERVER_H
#define NET_SEND_SERVER_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "ms_types.h"
typedef struct _TS_HEADER
{
    unsigned char sync_byte;
#ifdef __LITTLE_ENDIAN
    unsigned char transport_error_indicator:1;
    unsigned char payload_start_indicator:1;
    unsigned char transport_priority:1;
    unsigned char PID_A:5;
#else
    unsigned char PID_A:5;
    unsigned char transport_priority:1;
    unsigned char payload_start_indicator:1;
    unsigned char transport_error_indicator:1;
#endif
    unsigned char PID_B ;
#ifdef __LITTLE_ENDIAN
    unsigned char continuity_counter:4;
    unsigned char transport_scrambling_control:1;
    unsigned char adaption_field_control:3;
#else
    unsigned char adaption_field_control:3;
    unsigned char transport_scrambling_control:1;
    unsigned char continuity_counter:4;
#endif
} TS_HEADER;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _NET_CONTENT_HEADER
{
    TS_HEADER ts_header; /* First 32 bits */
#ifdef __LITTLE_ENDIAN
    unsigned char is_end_of_key_frame:1;
    unsigned char is_begin_of_key_frame:1;
    unsigned char is_end_of_reverse_block:1;
    unsigned char is_begin_of_reverse_block:1;
    unsigned char is_discontinuity:1;
    unsigned char is_end_of_file:1;
    unsigned char is_begin_of_file:1;
    unsigned char should_flush:1;     /*1 bytes*/
#else
    unsigned char should_flush:1;
    unsigned char is_begin_of_file:1;
    unsigned char is_end_of_file:1;
    unsigned char is_discontinuity:1;
    unsigned char is_begin_of_reverse_block:1;
    unsigned char is_end_of_reverse_block:1;
    unsigned char is_begin_of_key_frame:1;
    unsigned char is_end_of_key_frame:1;
#endif
#ifdef __LITTLE_ENDIAN
    unsigned char is_reverse_blocks:1; /* is the speed to be treated as reverse blocks mode */
    unsigned char is_key_frame:1;   /* is the speed to be treated as key frame mode */
    unsigned char is_smooth:1;
    unsigned char reserved:5 ; /* in key frame mode,specifies number of key frames to display per second */
#else
    unsigned char reserved:5 ; /* in key frame mode,specifies number of key frames to display per second */
    unsigned char is_smooth:1;
    unsigned char is_key_frame:1;   /* is the speed to be treated as key frame mode */
    unsigned char is_reverse_blocks:1; /* is the speed to be treated as reverse blocks mode */
#endif
    /*till here we have 34 bytes*/
    XULONG  	first_packet_number;  /* */
    XULONG      last_packet_number;
    XI64        first_packet_time_stamp;
    XI64        last_packet_time_stamp;
    XULONG      data_length;
    int         speed ;

} NET_CONTENT_HEADER;


typedef struct _NET_CONTENT_PACKET
{
    /* Fields of NET header that NET sends to the NET stack. */
    NET_CONTENT_HEADER    *p_content_header;
    /* Length of Content data. */
    int                 content_length;
    /* Content data. */
    char                *p_content;
    /* Length of additional content data if such exists. */
    int                 content_length_aux;
    /* Additional content data. */
    char                *p_content_aux;
} NET_CONTENT_PACKET;


/* notification that this server can make */
typedef enum _NET_SEND_SERVER_NFY_TYPE
{
    E_NET_SEND_SERVER_NFY_TYPE_INVALID,
    E_NET_SEND_SERVER_NFY_TYPE_CONTENT_SENT,
    E_NET_SEND_SERVER_NFY_TYPE_SEND_PMT_COMPLETE,
    E_NET_OPEN_FIFO_PATH_COMPLETE,
    E_NET_CLOSE_FIFO_PATH_COMPLETE,
    E_NET_SEND_SERVER_NFY_TYPE_LAST
} NET_SEND_SERVER_NFY_TYPE;

typedef struct _NET_SEND_SERVER_CONTENT_SENT_DATA
{
    unsigned int bytes_sent;
}
NET_SEND_SERVER_CONTENT_SENT_DATA;

typedef struct _NET_SEND_SERVER_NFY_INFO
{
    NET_SEND_SERVER_NFY_TYPE 	 type;
    void 			*p_user_data;
    MS_STATUS    		 ms_status;
    union
    {
        NET_SEND_SERVER_CONTENT_SENT_DATA  send_content_complete_data;
	int                                fifo_handle;
    }data;
} NET_SEND_SERVER_NFY_INFO;


/* singnature of the notification function of this server */
typedef void (*NET_SEND_SERVER_NFY_FUNC)(NET_SEND_SERVER_NFY_INFO *p_info);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS NET_SEND_SERVER_Init(void);
/*!<
  \Description: Initialize the NET Send Server.
  \Temporal Properties : synchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void NET_SEND_SERVER_SendContentPackets(
    _in_  XCONNECTION              xconnection,
#ifdef USE_FIFO_SIMULATOR
    _in_  int                      fifo_handle,
#endif
    _in_  NET_CONTENT_HEADER       *p_header,
    _in_  NET_CONTENT_PACKET  	   *p_packets,
    _in_  NET_SEND_SERVER_NFY_FUNC  p_nfy_func,
    _in_  void                     *p_user_data);

/*!<
  \Description: Send the given content packets through NET using the given
    xconnection and calls the notification function when done.
  \Parameters:
    \- xconnection - the xconnection which will be given to the NET when
       each packet is sent.
    \- num_packets - the number of content packets that the server is given.
    \- p_packets - pointer to the content packets to send.
    \- p_func - pointer to the callback function that will be called
                when all the packets are sent or when an error occurs.
    \- p_user_data : a pointer to a user data which will be returned with the
      notification function.
  \Temporal Properties : asynchrnous, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/




/**
 * @brief Open a fifo for write .
 *
 * @param p_fifo_path   fifo path
 * @param p_fifo_handle fifo handle output param
 * @param p_nfy_func    return function
 * @param p_user_data   cookie
 *
 * @temporal asynchronous, immediate
 */
PUBFUNC void NET_SEND_SERVER_OpenFifoPath(
    _in_   char             	   *p_fifo_path,
    _in_   int             	   *p_fifo_handle,
    _in_  NET_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data);


/**
 * @brief Close fifo for write.
 *
 * @param fifo_handle
 * @param p_nfy_func
 * @param p_user_data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
PUBFUNC void NET_SEND_SERVER_CloseFifoPath(
    _in_ int                      fifo_handle,
    _in_  NET_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data) ;


/*===========================================================================*/
PUBFUNC void NET_SEND_SERVER_Term(void);
/*!<
  \Description: Terminates the NET Send server and deallocates all resources.
  \Temporal Properties : synchronous, long
  \Returns:
\*===========================================================================*/



#endif /* NET_SEND_SERVER_H */
