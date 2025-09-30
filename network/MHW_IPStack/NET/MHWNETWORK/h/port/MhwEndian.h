/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : port
**
**  COMPOSANT    : MhwEndian.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwEndian.h,v 1.4 2006/10/19 12:50:25 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 19 Octobre 2006 (14:26) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifndef  _MHW_ENDIAN_H_
#define  _MHW_ENDIAN_H_

#include <MhwNetworkConfig.h>

#if !(defined(WIN32))

/* machine dependency */
/* ================== */

unsigned long	htonl (unsigned long);
unsigned short	htons (unsigned short);
unsigned long	ntohl (unsigned long);
unsigned short	ntohs (unsigned short);

#define	NTOHL(x)	((x) = ntohl((unsigned long)(x)))
#define	NTOHS(x)	((x) = ntohs((unsigned short)(x)))
#define	HTONL(x)	((x) = htonl((unsigned long)(x)))
#define	HTONS(x)	((x) = htons((unsigned short)(x)))

#else /* !WIN32 */
#undef __FreeBSD__
#include <winsock2.h>
#define __FreeBSD__ 4
#endif /* WIN32 */

#endif /* _MHW_ENDIAN_H_ */
