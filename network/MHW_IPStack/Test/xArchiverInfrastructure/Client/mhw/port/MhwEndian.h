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
**  IDENTIFIER   : $Id: MhwEndian.h,v 1.2 2004/02/03 20:12:18 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 03 Fevrier 2004 (15:44)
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

#include "MhwNetworkConfig.h"

/* machine dependency */
/* ================== */

unsigned long   htonl (unsigned long);
unsigned short  htons (unsigned short);
unsigned long   ntohl (unsigned long);
unsigned short  ntohs (unsigned short);

#define NTOHL(x)    ((x) = ntohl((unsigned long)(x)))
#define NTOHS(x)    ((x) = ntohs((unsigned short)(x)))
#define HTONL(x)    ((x) = htonl((unsigned long)(x)))
#define HTONS(x)    ((x) = htons((unsigned short)(x)))

#endif /* _MHW_ENDIAN_H_ */
