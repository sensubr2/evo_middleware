/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : util
**
**  COMPOSANT    : uio.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: uio.c,v 1.5 2004/07/09 11:30:00 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 08 Juillet 2004 (11:08) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>
#include <port/MhwNetError.h>
#include <mhwsys/uio.h>
#include <util/util.h>

/**
 * uio
 */
int net_uiomove(cp, n, uio)
	register char * cp;
	register int n;
	register struct net_uio *uio;
{
	register struct net_iovec *iov;
	unsigned int cnt;
	int error = 0;
	if (!(uio->uio_rw == NET_UIO_READ || uio->uio_rw == NET_UIO_WRITE))
	  net_panic("uiomove: mode");
/*  	if (!(uio->uio_segflg != NET_UIO_USERSPACE))  */
/*  	  net_panic ("uiomove proc"); */

	while (n > 0 && uio->uio_resid) {
		iov = uio->uio_iov;
		cnt = iov->iov_len;
		if (cnt == 0) {
			uio->uio_iov++;
			uio->uio_iovcnt--;
			continue;
		}
		if (cnt > n)
		  cnt = n;
		
		if (uio->uio_rw == NET_UIO_READ) {
		  error = 0;
		  net_memcpy (iov->iov_base, cp, cnt);
		} else
		  net_memcpy (cp, iov->iov_base, cnt);

		iov->iov_base += cnt;
		iov->iov_len -= cnt;
		uio->uio_resid -= cnt;
		uio->uio_offset += cnt;
		cp += cnt;
		n -= cnt;
	}
	return (0);
}
