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
**  IDENTIFIER	 : $Id: chunk_interface.h,v 1.5 2006/09/28 11:51:23 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 14 Septembre 2006 (11:10) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#ifndef _CHUNK_INTERFACE_H_
#define _CHUNK_INTERFACE_H_

/**int
 * get callbacks addresses to load sections
 * cb : contains the address in the memory area (8 bytes) where  callbacks addresses are copied.
 * the first four bytes : get_free_frame_cb
 * the next four bytes  : frame_delivery_cb
 */
extern void MhwchunkprocessgetCallBacks (unsigned long *cb);
/**
 * injector initialization
 */
extern long MhwChunkProcessInit (long cid);
/**
 * injector start
 */
extern int MhwChunkProcessStart (void);

/**
 * injector stop
 */
extern int MhwChunkProcessStop (void);
/**
 * injector abort
 */
extern int MhwChunkProcessAbort (void);
/**
 * EVT_DEMUX_COMPLETE_CHUNK event processing
 */
long demux_chunk_complete_event_cb (long client_id, long device_id, long p1, short p2);
/* long demux_chunk_complete_event_cb (long client_id, long device_id, long evt_code, long p1, short p2); */

extern void MhwChunkProcessInjectionONOFF (int mode) ;

extern void MhwSimulTRPInjection (void);
/**
 * ip tuner
 */
extern void ip_tuner_init (void);
extern int  start_ip_service (char *group, unsigned short port);
extern int  stop_ip_service (char *group, unsigned short port);
extern int stop_ip_data_channel (char *group, unsigned short port);
extern int start_ip_data_channel (char *group, unsigned short port);

struct CurrentIPService {
  unsigned char ipm [16];
  unsigned short port;
};

void getCurrentIPService(struct CurrentIPService*);

#endif /* _CHUNK_INTERFACE_H_ */
