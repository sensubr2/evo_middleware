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
**  IDENTIFIER	 : $Id: MhwDHCPApi.h,v 1.1 2006/07/03 16:06:22 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 22 Juin 2006 (18:06) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#ifndef _MHWDHCPAPI_H_
#define _MHWDHCPAPI_H_

int dhcp_renew (unsigned short port);
int dhcp_release (void);

#endif /* _MHWDHCPAPI_H_ */
