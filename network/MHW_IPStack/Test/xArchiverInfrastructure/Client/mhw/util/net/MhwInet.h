/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : net
**
**  COMPOSANT    : MhwInet.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwInet.h,v 1.2 2004/02/03 20:12:18 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 02 Fevrier 2004 (20:59) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifndef _MHW_INET_H_
#define _MHW_INET_H_

#include <mhwcore/netinet/in.h>
#include <mhwcore/net/if_dl.h>

int            inet_aton(const char *cp, struct in_addr *pin);
unsigned long  inet_addr(const char *cp);
unsigned long  inet_network(const char *cp);
char           *inet_ntoa(struct in_addr in);
struct in_addr inet_makeaddr(unsigned long net, unsigned long host);
unsigned long  inet_lnaof(struct in_addr in);
unsigned long  inet_netof(struct in_addr in);
char           *link_ntoa(const struct sockaddr_dl *sdl);
void           link_addr(const char *addr, struct sockaddr_dl *sdl);

#endif /* _MHW_INET_H_  */


