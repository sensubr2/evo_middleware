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
**  IDENTIFIER	 : $Id: ip_params.h,v 1.3 2006/12/14 16:01:51 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 12 Decembre 2006 (18:11) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#ifndef _IP_PARAMS_H_

struct Service_ID {
  char            name[16]; /* ip multicast address */
  unsigned short  port;
  unsigned short  pid_v; /* pid video */
  unsigned short  pid_a; /* pid audio */
  unsigned char  pid_type_v; /* pid type video */
  unsigned char  pid_type_a; /* pid type audio */
};

extern struct Service_ID serveur_multi [];

extern int IPINJ_Init  (void);
extern int IPINJ_Start (unsigned char* ip_multi, unsigned short port, unsigned int *channelID);
extern int IPINJ_Stop  (unsigned int id);

#endif /* _IP_PARAMS_H_ */
