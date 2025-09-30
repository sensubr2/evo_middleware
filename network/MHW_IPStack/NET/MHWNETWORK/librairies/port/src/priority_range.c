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
**  IDENTIFIER	 : $Id: priority_range.c,v 1.4 2006/12/15 09:21:30 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 15 Decembre 2006 (10:08) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
/** 
 * dans le cas WINDOWS (WIN32) =>
 * injector_process_priority = MHOK_MIN_P4_PRIO + 1;
**/
#if defined ST20TP4_CC2_0_0
unsigned int mvm_priority = 38;
unsigned int dli_chunk_injector_priority = 55;
unsigned int injector_process_priority = 53;
unsigned int rx_ip_priority = 54;
unsigned int rx_ethernet_priority = 55;
unsigned int dli_rx_ethernet_priority = 56;

#elif defined ST40_CC5_1_0

unsigned int mvm_priority = 40 /* MHOK_MAX_P3_PRIO */;
unsigned int dli_chunk_injector_priority = 56;
unsigned int injector_process_priority = 53;
unsigned int rx_ip_priority = 54;
unsigned int rx_ethernet_priority = 55;
unsigned int dli_rx_ethernet_priority = 52;
#else

/* #error "priority range is not defined for this target" */
unsigned int mvm_priority = 38;
unsigned int dli_chunk_injector_priority = 55;
unsigned int injector_process_priority = 53;
unsigned int rx_ip_priority = 54;
unsigned int rx_ethernet_priority = 55;
unsigned int dli_rx_ethernet_priority = 56;

#endif /* ST40_CC5_0_0 / ST20TP4_CC2_0_0 */
