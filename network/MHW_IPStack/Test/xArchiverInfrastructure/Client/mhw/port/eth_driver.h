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
**  IDENTIFIER	 : $Id: eth_driver.h,v 1.2 2005/07/11 09:56:53 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 11 Juillet 2005 (11:17) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#ifndef _PORT_ETH_DRVER_H_
#define _PORT_ETH_DRVER_H_

struct ifnet;

/**
 * The following structure : "EthernetDriver", allows the high layers (link layer protocol) to use all 
 * Ethernet drivers in the same way
 */

#define ETH_NAME_LEN 64
typedef struct {
  char name[ETH_NAME_LEN];
  long (*eth_init)      (struct ifnet *, char *mac_addr);
  long (*eth_send)      (const unsigned char* const packet, unsigned short length);
  void (*eth_terminate) (void);
} EthernetDriver;


/**
 * generic receive queue management
 * this queue is shared between HOST and Interrupt handler.
 */
extern void  drv_queue_init (void);
extern int   drv_enqueue    (void* pkt);
extern void* drv_dequeue    (void);
extern char* getFreeFrame   (void);

#endif /* _PORT_ETH_DRVER_H_ */
