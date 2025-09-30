/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: Ethernet_Interface.h,v 1.1 2006/02/21 11:37:52 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 15 Fevrier 2006 (10:52) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#ifndef  _ETHERNET_INTERFACE_H_
#define _ETHERNET_INTERFACE_H_

/* the following types are shared between the Middleware and DLI
 * all functions, except the callbacks, must be defined within the DLI
 */

/* handle to ethernet port instance -- this is an opaque pointer type */
typedef struct eth_t  *eth_id_t;


/* retrieve the list of ethernet interfaces on this STB */
void  eth_list_ids( int  *p_count,  eth_id_t  *p_ids );


/* get free block of memory whose size is 2048 bytes */
typedef unsigned char* (*eth_get_free_frame_callback_t)( eth_id_t   id);

/* Deliver valid frame to the middleware */
typedef void (*eth_filled_frame_delivery_callback_t)( eth_id_t id, unsigned char *frame);

/* initialize a given ethernet interface. note that frames will not be
 * received/sent until a call the 'eth_start_top' is done, with parameter
 * 'start' to 1
 */
int  eth_init( eth_id_t                id,
                const unsigned char*    unique_mac_address,
                eth_get_free_frame_callback_t get_free_frame_cb,
				eth_filled_frame_delivery_callback_t frame_delivery_cb);


/* start/stop a given ethernet interface. 'start' is a boolean that can
 * only take values 0 and 1.
 */
void  eth_start_stop( eth_id_t  id, int  start );


/* send a given ethernet frame to the network. the driver SHALL overwrite
 * the source MAC address and the trailing 16-bit CRC which are part of
 * the frame
 */
void  eth_send_frame ( eth_id_t              id,
                const unsigned char*  frame,
                unsigned int                frame_len );

/* change/set an option for the interface, see below.
 * each option is identified by a unique integer, and carries an optional
 * pointer argument.
 *
 * returns 0 on success, or negative values in case of error
 */
int  eth_option( eth_id_t    id,
                 int         option_id,
                 void*       option_arg );

/* finalize a given ethernet interface.
 */
void  eth_done( eth_id_t   id );


/* this is an 'option_id' used to join a multicast group
 * the corresponding 'option_arg' should point to a 4-byte multicast IP
 * address.
 */
#define  ETH_OPTION_JOIN_GROUP    0x0501


/* this is an 'option_id' used to leave a multicast group
 * the corresponding 'option_arg' should point to a 4-byte multicast IP
 * address that was previously joined with ETH_OPTION_JOIN_GROUP.
 */
#define  ETH_OPTION_LEAVE_GROUP   0x0502


/* this is an 'option_id' used to retrieve the unique MAC address
 * of a given ethernet interface. 'option_arg' should point to a 6-byte
 * buffer where the driver will store the MAC address
 */
#define  ETH_OPTION_GET_MAC_ADDRESS  0x503


/* this is an 'option_id' used to retrieve statistics for a given
 * ethernet interface. 'option_arg' should point to a eth_stats_t
 * structure (defined below) which will be filled by the driver
 */
#define  ETH_OPTION_GET_STATS        0x504


typedef struct eth_stats_t
{
  unsigned long  tx_frames;        /* number of frames transmitted */
  unsigned long  tx_frames_error;  /* number of frames not transmitted */
  unsigned long  rx_frames;        /* number of frames received */
  unsigned long  rx_frames_error;  /* number of frames received with errors */

} eth_stats_t;

#endif /* _ETHERNET_INTERFACE_H_ */

