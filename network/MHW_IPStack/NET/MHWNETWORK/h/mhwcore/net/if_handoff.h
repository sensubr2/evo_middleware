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
**  COMPOSANT    : if_handoff.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: if_handoff.h,v 1.3 2006/05/03 12:22:48 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 12 Avril 2006 (11:02) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifndef _IF_HANDOFF_H_ 
#define _IF_HANDOFF_H_

#include <port/rt_api.h>

#define IF_HANDOFF(ifq, m, ifp, signal)				if_handoff(ifq, m, ifp, signal, 0)
#define IF_HANDOFF_ADJ(ifq, m, ifp, signal, adj)	if_handoff(ifq, m, ifp, signal, adj)

static __inline int if_handoff(struct ifqueue *ifq, struct mbuf *m, struct ifnet *ifp, unsigned int signal, int adjust) {
	int need_if_start = 0;
	int s = splimp();
 
	if (IF_QFULL(ifq)) {
		IF_DROP(ifq);
		splx(s);
		m_freem(m);
		return (0);
	}
	if (ifp != NET_NULL) {
		ifp->if_obytes += m->m_pkthdr.len + (unsigned long)adjust;
		if (m->m_flags & M_MCAST)
			ifp->if_omcasts++;
		need_if_start = !(ifp->if_flags & IFF_OACTIVE);
	}

	IF_ENQUEUE(ifq, m);
	if (signal != 0) net_sem_post (signal); /* wakeup the thread to eat this packet ;-)) */

	if (need_if_start)
		(*ifp->if_start)(ifp, m);
	splx(s);
	return (1);
}

#endif /* _IF_HANDOFF_H_ */
