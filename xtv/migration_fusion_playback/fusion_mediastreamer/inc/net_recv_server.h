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


#ifndef NET_RX_SERVER_H
#define NET_RX_SERVER_H

/** @addtogroup net_recv_server net_recv_server
 * @{
 */

/**
 * 
 * @file   net_recv_server.h
 * @author Ariel Zentner
 * @date   Mon Dec 31 14:00:26 2007
 * 
 * @brief The net_recv_server is a worker thread that reads network packets
 * from the network stack.
 *
 * The purpose of this server is:
 * -# Protect the event manager thread from delays by transfering any call to
 * the NET layer to a different context.
 * -# Read continously from the network socket, in order to minimize
 * posibility of overflow due to mediastreamer delays. 
 * 
 *
 * The implementation details are as follows:
 * -# The server keeps one header which describes the most recent chunk of
 * contiguous data. It notifies the client (netsrc filter) that a chunk has
 * been received when one of the following conditions are met:
 *               - Data has been read from the network and it is the end of a
 *                  contigous chunk (e.g. end of I-frame).
 *               - Data has been read, threshold has been reset, or a chunk has
 *                  been released and as a result the amount of data in buffer
 *                  has is higher threshold.
 * -# Every chunk must begin in an addresses that complies with the given
 * alignment. If a chunk ends on a non-aligned address the server will pad
 * it's end with garbage bytes so that the next chunk will begin from an aligned
 * address.
 * -# If the server buffer is about to overflow, it will send an 'overflow'
 * notification, and stop reading from the network. It will resume reading when
 * more space has become available, i.e. the client has released a chunk.
 * 
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "destpush.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/**
 * @brief generic type that will change according to the specific server
 * (e.g. sml, rtp or udp)
 */
typedef void *NET_RX_SRV_OBJECT;

/**
 * @brief types of notifications sent by the net_recv_server
 */
typedef enum _NET_RX_SRV_NFY_TAG
{
    E_NET_RX_SRV_NFY_INVALID=0,
    
    E_NET_RX_SRV_CONSTRUCTED,	/*!< @brief server has been constructed */
    E_NET_RX_SRV_DESTRUCTED,	/*!< @brief server has been destructed */
    E_NET_RX_SRV_STARTED,	/*!< @brief server has started reading */
    E_NET_RX_SRV_STOPPED,	/*!< @brief server has stopped reading */
    E_NET_RX_SRV_SRC_RUNNING,	/*!< @brief data has started arriving on
				  the given net_src */
    E_NET_RX_SRV_SRC_TIMEOUT,	/*!< @brief data has stopped arriving on the
				  given net_src*/
    E_NET_RX_SRV_PTS_TO_NPT,	/*!< @brief mapping of PTS (presentation time
				  stamp) to NPT (normal play time). This mapping
				  (if present) is used to map a frames presentation
				  time to it's packets position in the file in
				  milli-seconds */
    E_NET_RX_SRV_CHUNK_READY,	/*!< @brief a chunk has been read into the
				  buffer */
    E_NET_RX_SRV_CHUNK_RELEASED, /*!< @brief a chunk has been release from the
				   buffer */
    E_NET_RX_SRV_OVERFLOW,	/*!< @brief buffer is about to overflow, data is
				 being discarded */
    E_NET_RX_SRV_SPEED_CHANGED,	/*!< @brief stream speed has changed */
    E_NET_RX_SRV_EMPTY_BUFFERS,	/*!< @brief buffers need to be emptied */
    E_NET_RX_SRV_PMT,		/*!< @brief a new PMT has been received */
    E_NET_RX_SRV_ERROR,		/*!< @brief an error has occured */
    
    E_NET_RX_SRV_NFY_LAST
} NET_RX_SRV_NFY_TAG;

/**
 * @brief info for server started notification
 */
typedef struct _NET_RX_SRV_SERVER_STARTED_INFO
{
    MS_STATUS ms_status;	/*!< @brief start status */
} NET_RX_SRV_SERVER_STARTED_INFO;

/**
 * @brief info for server constructed notification
 */
typedef struct _NET_RX_SRV_SERVER_CONSTRUCTED_INFO
{
    MS_STATUS ms_status;	/*!< @brief construction status */
} NET_RX_SRV_SERVER_CONSTRUCTED_INFO;

/**
 * @brief info for chunk ready notification
 */
typedef struct _NET_RX_SRV_CHUNK_READY_INFO
{
    MSCPP::DEST_PUSH_READ_NEEDED_INFO read_needed; /*!< @brief details of the chunk
					      that has been read into the buffer*/
} NET_RX_SRV_CHUNK_READY_INFO;

/**
 * @brief info for chunk released notification
 */
typedef struct _NET_RX_SRV_CHUNK_RELEASED_INFO
{
    unsigned int num_bytes;	/*!< @brief number of bytes that have been released
				  from the buffer*/
} NET_RX_SRV_CHUNK_RELEASED_INFO;

/**
 * @brief info for speed change notification
 */
typedef struct _NET_RX_SRV_SPEED_INFO
{
    XBOOL       is_key_frame;	/*!< @brief is the new speed, I-frame mode */
    int32_t     new_speed;	/*!< @brief the new speed */
    uint16_t    key_frame_per_sec; /*!< @brief number of I-frames per second
				     (assuming it's I-frame mode)*/
} NET_RX_SRV_SPEED_INFO;

/**
 * @brief info for new pmt notification
 */
typedef struct _NET_RX_SRV_PMT_INFO
{
    uint32_t     start_packet_num; /*!< @brief the packet from which the new
				     PMT is valid*/
    char        *p_pmt;		/*!< @brief pointer to the PMT data */
    int          pmt_len;	/*!< @brief length, in bytes, of the pmt data */
} NET_RX_SRV_PMT_INFO;

/**
 * @brief info for error notification
 */
typedef struct _NET_RX_SRV_ERROR_INFO
{
    MS_STATUS    ms_status;	/*!< @brief error status */
} NET_RX_SRV_ERROR_INFO;

/**
 * @brief generic notification struct
 */
typedef struct _NET_RX_SRV_NFY_DATA
{
    void               	*p_user_data; /*!< @brief user data that was passed
				       to the server in NET_RX_SRV_Construct */
    NET_RX_SRV_NFY_TAG 	 tag;	/*!< @brief type of notification  */
    union
    {
	NET_RX_SRV_SERVER_CONSTRUCTED_INFO  	server_constructed;/*!< @brief
								     construction info */
	NET_RX_SRV_SERVER_STARTED_INFO  	server_started;	/*!< @brief
								  starting info */
	NET_RX_SRV_CHUNK_READY_INFO  		chunk_ready; /*!< @brief  chunk
							       ready info*/
	NET_RX_SRV_CHUNK_RELEASED_INFO  	chunk_released;	/*!< @brief chunk
								  released info*/
	NET_RX_SRV_SPEED_INFO   		speed_change; /*!< @brief speed
							       change info*/
	NET_RX_SRV_PMT_INFO     		pmt; /*!< @brief pmt info */
	NET_RX_SRV_ERROR_INFO   		error; /*!< @brief error info */
	MS_NET_SRC              		net_src; /*!< @brief net_src info */
	MS_PTS_NPT              		pts_to_npt; /*!< @brief pts_to_npt
							      info */
    } u;			/*!< @brief union of all notification types */
} NET_RX_SRV_NFY_DATA;

/**
 * @brief  signature of the notification function of this server
 */
typedef void (*NET_RX_SRV_NFY_FUNC)(NET_RX_SRV_NFY_DATA *p_data);

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/


/**
*  @brief called before the NET_RX_SRV_Init, in order to declare the 
*  memory needed.
*  
*  @return MS_STATUS_OK if successful, else otherwise
*/
PUBFUNC MS_STATUS NET_RX_SRV_InitMemory(void);


/**
*  @brief Initializes the NET_RX_SRV  
*
*  @return MS_STATUS_OK, or MS_STATUS_ERROR/MS_STATUS_NO_MEMORY if failed 
*  @note Should be called only after memory allocation was done
*  by memory manager, i.e. after MEMORY_MGR_DeclarationsDone was called.
*/
PUBFUNC MS_STATUS NET_RX_SRV_Init(void);

/**
*  @brief Destroys the NET_RX_SRV, and frees the allocated memory
*/
PUBFUNC void NET_RX_SRV_Term(void);


/**
*  @brief Allocates new net recv server object.
*  @return MS_STATUS_OK, MS_STATUS_ERROR 
*/
PUBFUNC NET_RX_SRV_OBJECT *NET_RX_SRV_New(void);
  

/**
*  @brief Dellocates net recv server object.
*  @return MS_STATUS_OK, MS_STATUS_ERROR 
*/
PUBFUNC void NET_RX_SRV_Free(_in_ NET_RX_SRV_OBJECT     *p_this);


/**
*  @brief Construct an NET_RX_SRV object, and attach an NET callback 
*  function for the given xconnection.
*  @param p_this  pointer to this server object
*  @param xcon  xconnection related to this NET session
*  @param p_user_data  user data that will be returned in the notify function
*  @param nfy_func  the callback function to be called when events occur
*  @param p_buffer  pointer to buffer begin
*  @param buffer_size  size of buffer in bytes
*  @param initial_threshold  initial treshold in buffer
*  @param tp_size  size of transport packet (needed to create headers).
*  @param push_quantum  minimal quantum, which takes into consideration alignment.
*  @param p_srcs Pointer to array of net sources, only meaningfull if num_srcs
*  is greater than zero.
*  @param num_srcs Number of entries in array, may be zero if mediastreamer does
*  not need to know the ip addresses.
*  @return MS_STATUS_OK, MS_STATUS_ERROR
*/
PUBFUNC void NET_RX_SRV_Construct(
    _in_ NET_RX_SRV_OBJECT     *p_this,
    _in_ XCONNECTION            xcon,
    _in_ void                  *p_user_data,
    _in_ NET_RX_SRV_NFY_FUNC    nfy_func,
    _in_ char                	*p_buffer,
    _in_ unsigned int            buffer_size,
    _in_ int                     initial_threshold,
    _in_ unsigned int            tp_size,
    _in_ unsigned int            push_quantum,
    _in_ const MS_NET_SRC 	*p_srcs,
    _in_ int 			 num_srcs);


/**
*  @brief Destruct the NET_RX_SRV object, also detaching the NET
*  callback function.
*  @param p_this  pointer to this server object
*  @return MS_STATUS_OK, MS_STATUS_ERROR 
*/
PUBFUNC void NET_RX_SRV_Destruct(NET_RX_SRV_OBJECT *p_this);


/**
*  @brief Set the high threshold for the buffer. If data level in buffer
*  exceeds the threshold a CHUNK_READY event will be sent.
*  
*  The number of net packets received should not be more the "num_net_packets".
*  
*  @param p_this  this server object
*  @param threshold  threshold in bytes.
*
*  @note This request will be responded by an NET_RX_SRV_NFY_FUNC, with the tag
*  E_NET_RX_SRV_THRESHOLD_SET.
*/
PUBFUNC void NET_RX_SRV_SetThreshold (
    _in_ NET_RX_SRV_OBJECT   *p_this,
    _in_ unsigned int        threshold);


/**
*  @brief Starts reading data into the given buffer.
*  
*  @param p_this  this server object
*
*  @return
*
*  @note This request will be responded by an NET_RX_SRV_NFY_FUNC, with the tag
*  E_NET_RX_SRV_STARTED.
*/
PUBFUNC void NET_RX_SRV_Start (
    _in_ NET_RX_SRV_OBJECT   	*p_this);


/**
*  @brief Stop reading data.
*  
*  @param p_this  this server object
*  
*  @return
*
*  @note This request will be responded by an NET_RX_SRV_NFY_FUNC, with the tag
*  E_NET_RX_SRV_STOPPED.
*/
PUBFUNC void NET_RX_SRV_Stop (
    _in_ NET_RX_SRV_OBJECT   *p_this);


/**
*  @brief Stop reading data.
*  
*  @param p_this  this server object
*  @param num_bytes  number of bytes to be released
*  
*  @return
*
*  @note This request will be responded by an NET_RX_SRV_NFY_FUNC, with the tag
*  E_NET_RX_SRV_CHUNK_RELEASED_INFO.
*/
PUBFUNC void NET_RX_SRV_ReleaseChunk (
    _in_ NET_RX_SRV_OBJECT   *p_this,
    _in_ int                  num_bytes);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup net_recv_server
 */

#endif /* NET_RX_SERVER_H */
