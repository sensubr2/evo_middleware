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
**  IDENTIFIER	 : $Id: eth_stubs.c,v 1.1 2006/05/03 11:48:20 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 26 Avril 2006 (18:02) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#ifdef ETHERNET_DRV_STUBS

#include <port/Ethernet_Interface.h>

/* retrieve the list of ethernet interfaces on this STB */
void  eth_list_ids( int  *p_count,  eth_id_t  *p_ids ) {
  (void)p_count;
  (void)p_ids;
}


/* initialize a given ethernet interface. note that frames will not be
 * received/sent until a call the 'eth_start_top' is done, with parameter
 * 'start' to 1
 */
int  eth_init( eth_id_t                id,
                const unsigned char*    unique_mac_address,
                eth_get_free_frame_callback_t get_free_frame_cb,
  eth_filled_frame_delivery_callback_t frame_delivery_cb) {

  (void)id;
  (void)unique_mac_address;
  (void)get_free_frame_cb;
  (void)frame_delivery_cb;

  return -1;
}


/* start/stop a given ethernet interface. 'start' is a boolean that can
 * only take values 0 and 1.
 */
void  eth_start_stop( eth_id_t  id, int  start ) {
  (void)id;
  (void)start;
}


/* send a given ethernet frame to the network. the driver SHALL overwrite
 * the source MAC address and the trailing 16-bit CRC which are part of
 * the frame
 */
void  eth_send_frame ( eth_id_t      id,
                const unsigned char*  frame,
  unsigned int                frame_len ) {
  (void)id;
  (void)frame;
  (void)frame_len;
}


/* change/set an option for the interface, see below.
 * each option is identified by a unique integer, and carries an optional
 * pointer argument.
 *
 * returns 0 on success, or negative values in case of error
 */
int  eth_option( eth_id_t    id,
                 int         option_id,
  void*       option_arg ) {
  (void)id;
  (void)option_id;
  (void)option_arg;

  return -1;
}

/* finalize a given ethernet interface.
 */
void  eth_done( eth_id_t   id ) {
  (void)id;
}


#endif /* ETHERNET_DRV_STUBS */
