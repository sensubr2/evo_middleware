/*
 * Copyright (c) 1982, 1986, 1988, 1991, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OTHE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *	@(#)uipc_mbuf.c	8.2 (Berkeley) 1/4/94
 * $FreeBSD: src/sys/kern/uipc_mbuf.c,v 1.51.2.26 2003/06/23 18:10:18 silby Exp $
 */

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/rt_api.h>
#include <util/util.h>
#include <port/MhwMath.h>
#include <port/os_dep.h>

#include <mhwsys/mbuf.h>
#include <mhwsys/sysctl.h>
#include <mhwsys/domain.h>
#include <mhwsys/protosw.h>

/*  #ifdef INVARIANTS */
/* au cas ou !! */ /*  variable non définie;  */
/*  #include <machine/cpu.h> */
/*  #endif */

static int MbufAlloc (register int nmb, register int ncl, int how);

int     mbuf_wait; /* mbuf sleep time : 1 sec */

/*  static */ 
void mbinit (void *);
/*  SYSINIT(mbuf, SI_SUB_MBUF, SI_ORDER_FIRST, mbinit, NET_NULL) */

char	       *mclrefcnt;
struct mbstat  mbstat;
unsigned long   mbtypes[MT_NTYPES];
struct mbuf    *mmbfree;
union mcluster *mclfree;
int	           max_linkhdr;
int	           max_protohdr;
int	           max_hdr;
int	           max_datalen;
#ifdef MBUF_STRESS_TEST
int	           m_defragpackets;
int	           m_defragbytes;
int	           m_defraguseless;
int	           m_defragfailure;
int	           m_defragrandomfailures;
#endif

int	           nmbclusters;
int	           nmbufs;

/* compteur des taches en attentes de la liberation de mémoire dans le cas ou il n y en a plus */
unsigned int	       m_mballoc_wid = 0;
unsigned int	       m_clalloc_wid = 0;
/* semaphore pour attendre la liberation de mémoire dans le cas ou il n y en a plus */
unsigned int	       m_mballoc_sem;
unsigned int	       m_clalloc_sem;



static void	m_reclaim (void);

/**
 * The following constants are defined at the compilation time inside Makefile.
 * The following values are the default values.
 */
#ifndef NMBCLUSTERS
#define NMBCLUSTERS	(128) /*david */
#endif

#ifndef NMBUFS
#ifdef MBUF_PREMIERE_LOOP
#define NMBUFS		(nmbclusters * 3 + 300)
#else  /* !MBUF_PREMIERE_LOOP */
#define NMBUFS		(nmbclusters * 3)
#endif /* MBUF_PREMIERE_LOOP */
#endif

/*
 * Various simple arithmetic on memory which is atomic in the presence
 * of interrupts and multiple processors.
 */
#define atomic_add_char(P, V)	(*(unsigned char*)(P) += (V))  /* !! */

/*
 * Perform sanity checks of tunables declared above.
 */
/*static*/ 
/*  void tunable_mbinit(void *dummy) { */

  /*
   * This has to be done before VM init.
   */
/*    nmbclusters = NMBCLUSTERS; */
  /*  	TUNABLE_INT_FETCH("kern.ipc.nmbclusters", &nmbclusters); */
/*    nmbufs = NMBUFS; */
  /*  	TUNABLE_INT_FETCH("kern.ipc.nmbufs", &nmbufs); */
  /* Sanity checks */
/*    if (nmbufs < nmbclusters * 2) */
/*  	nmbufs = nmbclusters * 2;  */
/*    return; */
/*  } */

/*  SYSINIT(tunable_mbinit, SI_SUB_TUNABLES, SI_ORDER_ANY, tunable_mbinit, NET_NULL); */

/*static */ 
static int mbinit_done = 0;
void mbinit(void *dummy) {
  int s;

  if (mbinit_done == 1)
	return;

  nmbclusters        = NMBCLUSTERS;
  nmbufs             = NMBUFS;
  if (nmbufs < nmbclusters * 2)
	nmbufs = nmbclusters * 2;

  mmbfree = NET_NULL; mclfree = NET_NULL;
  mbstat.m_msize     = MSIZE;
  mbstat.m_mclbytes  = MCLBYTES;
  mbstat.m_minclsize = MINCLSIZE;
  mbstat.m_mlen      = MLEN;
  mbstat.m_mhlen     = MHLEN;

  mbuf_wait = 1*hz; /* 1 sec */
  m_mballoc_sem = net_sem_create (0);
  m_clalloc_sem = net_sem_create (0);

  s = splimp();
  if (MbufAlloc(nmbufs, nmbclusters, M_DONTWAIT) < 0) {
	net_panic("\nERROR => mbinit : MbufAlloc failed \n");
  } else
	mbinit_done = 1;
  splx(s);
#ifdef MBUF_DEBUG
	  MhwTraces (1, "\nmbinit <%x> - <%d>\n", mmbfree, mbtypes[MT_FREE]);
#endif
  return;
}

struct mbmemory mb_mem;
/**
 * if OK returns 0
 * otherwise returns value < 0
 */
int MbufAlloc (register int nmb, register int ncl, int how) {
  register char *addr, *ptr;
  int i, nbytes;

  if (mbinit_done == 1) {
#ifdef MBUF_DEBUG
	net_panic ("MbufAlloc : \"MbufAlloc\" already done\n");
#endif
	return 0;
  }

  /* alignement de la mémoire allouée sur 4K */
  nbytes = ((nmb+1) * MSIZE) + ((ncl+1) * MCLBYTES);
  MALLOC(addr, char *, nbytes/*  , type*/, M_NOWAIT);
  if (addr == 0)
	return (NET_ENOMEM);
  MhwTraces (9, "\n### MbufAlloc : Total allocated memory <%d K-bytes> ###\n", nbytes / 1024);
  net_memset ((char *)addr, 0, nbytes);
  mb_mem.base = addr;     /* début de la mémoire allouée */
  mb_mem.length = nbytes; /* longueur de la mémoire allouée */
  mb_mem.end = addr + mb_mem.length;
  mb_mem.cl_begin = ptr = (char *)((int)addr & ~(MCLBYTES - 1)) + MCLBYTES;
  for (i = 0; i < ncl; i++) {
	((union mcluster *)ptr)->mcl_next = mclfree;
	mclfree = (union mcluster *)ptr;
#ifdef MBUF_DEBUG
	MhwTraces (1, "# NDS.FR # clusters[%d] address : 0x%08x\n", i, (unsigned long*)ptr);
#endif
	ptr += MCLBYTES;
	mbstat.m_clfree++;
  }
  mbstat.m_clusters += ncl;
  MhwTraces (1, "### clusters count : %d\n", ncl);
  i = 0; 
  mb_mem.mb_begin = ptr;
  do {
	((struct mbuf *)ptr)->m_next = mmbfree;
	mmbfree = (struct mbuf *)ptr;
#ifdef MBUF_DEBUG
	MhwTraces (1, "# NDS.FR # mbuf[%d] address : 0x%08x\n", i, (unsigned long*)ptr);
#endif
	ptr += MSIZE;
	i++;
  } while (ptr + MSIZE < mb_mem.end);

  MhwTraces (1, "### mbufs count : %d\n", i);
  mbstat.m_mbufs += i;
  mbtypes[MT_FREE] += i;

  /* essayons d'utiliser la mémoire non utilisée à cause de l'alignement*/
  if (mb_mem.cl_begin - mb_mem.base > ncl)
	mclrefcnt = mb_mem.base;
  else if (mb_mem.end - ptr > ncl)
	mclrefcnt = ptr;
  else
	MALLOC(mclrefcnt, char *, ncl/*  , type*/, M_NOWAIT | M_ZERO); /*rarement*/
#ifdef MBUF_DEBUG
  MhwTraces (1, "\n [base : %x - fin : %x]\n number of allocated cluster : %d (start : %x)\n number of allocated mbufs   : %d (start : %x)\n", 
			 mb_mem.base, mb_mem.end, ncl, mb_mem.cl_begin, i, mb_mem.mb_begin);
  MhwTraces (1, "\ncluster ref counter : %x \n", mclrefcnt);
#endif
  return 0;
}

/*
 * if the call to the allocation macros (or, in some cases, functions)
 * is with M_WAIT, then it is necessary to rely solely on reclaimed mbufs.
 * Here we wait for an mbuf to be freed for a designated (mbuf_wait) time. 
 */
struct mbuf *m_mballoc_wait(int caller, int type) {
	struct mbuf *p;
	int s;

	s = splimp();
	m_mballoc_wid++;
	if ((WaitEvent ((void*)m_mballoc_sem, 0, "mballc", mbuf_wait)) == NET_EWOULDBLOCK)
		m_mballoc_wid--;
	splx(s);

	/*
	 * Now that we (think) that we've got something, we will redo an
	 * MGET, but avoid getting into another instance of m_mballoc_wait()
	 * XXX: We retry to fetch _even_ if the sleep timed out. This is left
	 *      this way, purposely, in the [unlikely] case that an mbuf was
	 *      freed but the sleep was not awakened in time. 
	 */
	p = NET_NULL;
	switch (caller) {
	case MGET_C:
		MGET(p, M_DONTWAIT, type);
		break;
	case MGETHDR_C:
		MGETHDR(p, M_DONTWAIT, type);
		break;
	default:
		net_panic("m_mballoc_wait: invalid caller (%d)", caller);
	}

	s = splimp();
	if (p != NET_NULL) {		/* We waited and got something... */
		mbstat.m_wait++;
		/* Wake up another if we have more free. */
		if (mmbfree != NET_NULL)
			MMBWAKEUP();
	}
	splx(s);
	return (p);
}

/*
 * If the allocation is called with M_WAIT, we rely on the mclfree union pointers.
 * If nothing is free, we will sleep for a designated amount of time (mbuf_wait) 
 * or until we're woken up due to sudden mcluster availability.
 */
char * m_clalloc_wait (void) {
	char * p;
	int s;

	/* "CLALLOC: CANNOT WAIT IN INTERRUPT" */

	/* Sleep until something's available or until we expire. */
	m_clalloc_wid++;
	if ((WaitEvent((void*)m_clalloc_sem, 0, "mclalc", mbuf_wait)) == NET_EWOULDBLOCK)
		m_clalloc_wid--;

	/*
	 * Now that we (think) that we've got something, we will redo and
	 * MGET, but avoid getting into another instance of m_clalloc_wait()
	 */
	p = NET_NULL;
	MCLALLOC(p, M_DONTWAIT);

	s = splimp();
	if (p != NET_NULL) {	/* We waited and got something... */
		mbstat.m_wait++;
		/* Wake up another if we have more free. */
		if (mclfree != NET_NULL)
			MCLWAKEUP();
	}

	splx(s);
	return (p);
}

/*
 * When MGET fails, ask protocols to free space when short of memory,
 * then re-attempt to allocate an mbuf.
 */
struct mbuf *m_retry(int i, int t) {
  register struct mbuf *m;
  
  /*
   * Must only do the reclaim if not in an interrupt context.
   */
  if (i == M_WAIT)
	m_reclaim();
  
  /*
   * Both m_mballoc_wait and m_retry must be nulled because
   * when the MGET macro is run from here, we deffinately do _not_
   * want to enter an instance of m_mballoc_wait() or m_retry() (again!)
   */
#ifdef MBUF_DEBUG
  {
	int _ms = splimp();

	if (mmbfree == NET_NULL)
	  MhwTraces (1, "\n<th name : %s> m_retry - <%d>\n", GET_THREAD_NAME(net_thread_id ()), mbtypes[MT_FREE]);

	m = mmbfree;
	if (m != NET_NULL) {
	  mmbfree = m->m_next;
	  m->m_next = NET_NULL;
	  m->m_nextpkt = NET_NULL;
	  mbtypes[MT_FREE]--;
	  m->m_type = t;
	  mbtypes[t]++;
	  m->m_data = m->m_dat;
	  m->m_flags = 0;
	  splx(_ms);
	  MhwTraces (1, "\n<th name : %s>  m_retry <%x> - <%d>\n", GET_THREAD_NAME(net_thread_id ()), m, mbtypes[MT_FREE]);
	} else
	  splx(_ms);
  }

#else
#define m_mballoc_wait(caller,type)    (struct mbuf *)0
#define m_retry(i, t)	(struct mbuf *)0
  MGET(m, i, t);
#undef m_retry
#undef m_mballoc_wait
#endif
  if (m != NET_NULL)
	mbstat.m_wait++;
  else {
	/*  		static int last_report ;  *//* when we did that (in ticks) */
	mbstat.m_drops++;
	/*  		if (ticks < last_report || (ticks - last_report) >= hz) { */
	/*  			last_report = ticks; */
	MhwTraces(1, "All mbufs exhausted [drain : %d / mbuf : %d / cluster : %d].\n", mbstat.m_drain, mbtypes[MT_FREE], mbstat.m_clfree);
	/*  		} */
  }  
  return (m);
}

/*
 * As above; retry an MGETHDR.
 */
struct mbuf *m_retryhdr(int i, int t) {
	register struct mbuf *m;

	/*
	 * Must only do the reclaim if not in an interrupt context. "MBALLOC: CANNOT WAIT IN INTERRUPT"
	 */
	if (i == M_WAIT)
		m_reclaim();
#ifdef MBUF_DEBUG
	{
	  int _ms = splimp();

	  if (mmbfree == NET_NULL)
		MhwTraces (1, "\n<th name : %s> m_retryhdr - <%d>\n", GET_THREAD_NAME(net_thread_id ()), mbtypes[MT_FREE]);
	  m = mmbfree;
	  if (m != NET_NULL) {
		mmbfree = m->m_next;
		mbtypes[MT_FREE]--;
		m->m_type = t;
		mbtypes[t]++;
		m->m_next = NET_NULL;
		m->m_nextpkt = NET_NULL;
		m->m_data = m->m_pktdat;
		m->m_flags = M_PKTHDR;
		m->m_pkthdr.rcvif = NET_NULL;
		SLIST_INIT(&m->m_pkthdr.tags);
		m->m_pkthdr.csum_flags = 0;
		splx(_ms);
		MhwTraces (1, "\n<th name : %s> mgethdr <%x> - <%d>\n", GET_THREAD_NAME(net_thread_id ()), m, mbtypes[MT_FREE]);
	  } else
		splx(_ms);
	}
#else
#define m_mballoc_wait(caller,type)    (struct mbuf *)0
#define m_retryhdr(i, t) (struct mbuf *)0
	MGETHDR(m, i, t);
#undef m_retryhdr
#undef m_mballoc_wait
#endif

	if (m != NET_NULL)
		mbstat.m_wait++;
	else {
		mbstat.m_drops++;
		MhwTraces(1, "All mbufs exhausted [drain : %d / mbuf : %d / cluster : %d].\n", mbstat.m_drain, mbtypes[MT_FREE], mbstat.m_clfree);
	}
	return (m);
}

static void m_reclaim () {
	register struct domain *dp;
	register struct protosw *pr;
	int s = splimp();

	for (dp = domains; dp; dp = dp->dom_next)
		for (pr = dp->dom_protosw; pr < dp->dom_protoswNPROTOSW; pr++)
			if (pr->pr_drain)
				(*pr->pr_drain)();
	splx(s);
	mbstat.m_drain++;
}

/*
 * Space allocation routines.
 * These are also available as macros
 * for critical paths.
 */
struct mbuf *m_get (int how, int type) {
	register struct mbuf *m;

	MGET(m, how, type);
	return (m);
}

struct mbuf *m_gethdr(int how, int type) {
	register struct mbuf *m;

	MGETHDR(m, how, type);
	return (m);
}

struct mbuf *m_getclr(int how, int type) {
	register struct mbuf *m;

	MGET(m, how, type);
	if (m == 0)
		return (0);
	net_bzero(mtod(m, char *), MLEN);
	return (m);
}

/*
 * m_getcl() returns an mbuf with an attached cluster.
 * Because many network drivers use this kind of buffers a lot, it is
 * convenient to keep a small pool of free buffers of this kind.
 * Even a small size such as 10 gives about 10% improvement in the
 * forwarding rate in a bridge or router.
 * The size of this free list is controlled by the sysctl variable
 * mcl_pool_max. The list is populated on m_freem(), and used in
 * m_getcl() if elements are available.
 */
static struct mbuf *mcl_pool;
static int mcl_pool_now;
static int mcl_pool_max = 0;
 
/*  SYSCTL_INT(_kern_ipc, OID_AUTO, mcl_pool_max, CTLFLAG_RW, &mcl_pool_max, 0, */
/*             "Maximum number of mbufs+cluster in free list"); */
/*  SYSCTL_INT(_kern_ipc, OID_AUTO, mcl_pool_now, CTLFLAG_RD, &mcl_pool_now, 0, */
/*             "Current number of mbufs+cluster in free list"); */

struct mbuf * m_getcl(int how, short type, int flags) {
	int s = splimp();
	struct mbuf *mp;

	if (flags & M_PKTHDR) {
		if (type == MT_DATA && mcl_pool) {
			mp = mcl_pool;
			mcl_pool = mp->m_nextpkt;
			mcl_pool_now--;
			splx(s);
			mp->m_nextpkt = NET_NULL;
			mp->m_data = mp->m_ext.ext_buf;
			mp->m_flags = M_PKTHDR|M_EXT;
			mp->m_pkthdr.rcvif = NET_NULL;
			mp->m_pkthdr.csum_flags = 0;
			return mp;
		} else
			MGETHDR(mp, how, type);
	} else
		MGET(mp, how, type);
	if (mp) {
		MCLGET(mp, how);
		if ( (mp->m_flags & M_EXT) == 0) {
			m_free(mp);
			mp = NET_NULL;
		}
	}
	splx(s);
	return mp;
}

/*
 * struct mbuf *
 * m_getm(m, len, how, type)
 *
 * This will allocate len-worth of mbufs and/or mbuf clusters (whatever fits
 * best) and return a pointer to the top of the allocated chain. If m is
 * non-null, then we assume that it is a single mbuf or an mbuf chain to
 * which we want len bytes worth of mbufs and/or clusters attached, and so
 * if we succeed in allocating it, we will just return a pointer to m.
 *
 * If we happen to fail at any point during the allocation, we will free
 * up everything we have already allocated and return NET_NULL.
 *
 */
struct mbuf * m_getm(struct mbuf *m, int len, int how, int type) {
	struct mbuf *top, *tail, *mp, *mtail = NET_NULL;

	NET_ASSERT(len >= 0, ("len is < 0 in m_getm"));

	MGET(mp, how, type);
	if (mp == NET_NULL)
		return (NET_NULL);
	else if (len > MINCLSIZE) {
		MCLGET(mp, how);
		if ((mp->m_flags & M_EXT) == 0) {
			m_free(mp);
			return (NET_NULL);
		}
	}
	mp->m_len = 0;
	len -= M_TRAILINGSPACE(mp);

	if (m != NET_NULL)
		for (mtail = m; mtail->m_next != NET_NULL; mtail = mtail->m_next);
	else
		m = mp;

	top = tail = mp;
	while (len > 0) {
		MGET(mp, how, type);
		if (mp == NET_NULL)
			goto failed;

		tail->m_next = mp;
		tail = mp;
		if (len > MINCLSIZE) {
			MCLGET(mp, how);
			if ((mp->m_flags & M_EXT) == 0)
				goto failed;
		}

		mp->m_len = 0;
		len -= M_TRAILINGSPACE(mp);
	}

	if (mtail != NET_NULL)
		mtail->m_next = top;
	return (m);

failed:
	m_freem(top);
	return (NET_NULL);
}

/*
 * MFREE(struct mbuf *m, struct mbuf *n)
 * Free a single mbuf and associated external storage.
 * Place the successor, if any, in n.
 *
 * we do need to check non-first mbuf for m_aux, since some of existing
 * code does not call M_PREPEND properly.
 * (example: call to bpf_mtap from drivers)
 */
#ifdef MBUF_DEBUG
struct mbuf *mfree(struct mbuf * m);
struct mbuf *mfree(struct mbuf * m) {
  int _ms = splimp();
  struct mbuf *_mm = (m);
  struct mbuf *n;

  NET_ASSERT(_mm->m_type != MT_FREE, ("freeing free mbuf"));
  mbtypes[_mm->m_type]--;
  if ((_mm->m_flags & M_PKTHDR) != 0)
	m_tag_delete_chain(_mm, NET_NULL);
  if (_mm->m_flags & M_EXT)
	MEXTFREE1(m);
  (n) = _mm->m_next;
  _mm->m_type = MT_FREE;
  mbtypes[MT_FREE]++;
  _mm->m_next = mmbfree;
  mmbfree = _mm;
  MhwTraces (1, "\n<th name : %s> mfree <%x> - <%d>\n", GET_THREAD_NAME(net_thread_id ()), _mm, mbtypes[MT_FREE]);
  MMBWAKEUP();
  splx(_ms);
  return n;
}
#define MFREE(m, n) n = mfree(m)
#else
#define	MFREE(m, n) MBUFLOCK(						\
	struct mbuf *_mm = (m);						\
									\
	NET_ASSERT(_mm->m_type != MT_FREE, ("freeing free mbuf"));		\
	mbtypes[_mm->m_type]--;						\
	if ((_mm->m_flags & M_PKTHDR) != 0)				\
		m_tag_delete_chain(_mm, NET_NULL);				\
	if (_mm->m_flags & M_EXT)					\
		MEXTFREE1(m);						\
	(n) = _mm->m_next;						\
	_mm->m_type = MT_FREE;						\
	mbtypes[MT_FREE]++;						\
	_mm->m_next = mmbfree;						\
	mmbfree = _mm;							\
	MMBWAKEUP();							\
)
#endif

struct mbuf *m_free(struct mbuf *m) {
  register struct mbuf *n;

  MFREE(m, n);
  return (n);
}

void m_freem(struct mbuf *m) {
	int s = splimp();

	/*
	 * Try to keep a small pool of mbuf+cluster for quick use in
	 * device drivers. A good candidate is a M_PKTHDR buffer with
	 * only one cluster attached. Other mbufs, or those exceeding
	 * the pool size, are just m_free'd in the usual way.
	 * The following code makes sure that m_next, m_type,
	 * m_pkthdr.aux and m_ext.* are properly initialized.
	 * Other fields in the mbuf are initialized in m_getcl()
	 * upon allocation.
	 */
        if (mcl_pool_now < mcl_pool_max && m && m->m_next == NET_NULL &&
            (m->m_flags & (M_PKTHDR|M_EXT)) == (M_PKTHDR|M_EXT) &&
            m->m_type == MT_DATA && M_EXT_WRITABLE(m) ) {
		m_tag_delete_chain(m, NET_NULL);
                m->m_nextpkt = mcl_pool;
                mcl_pool = m;
                mcl_pool_now++;
        } else {
		while (m)
			m = m_free(m);
	}
	splx(s);
}

/*
 * Mbuffer utility routines.
 */

/*
 * Lesser-used path for M_PREPEND:
 * allocate new mbuf to prepend to chain,
 * copy junk along.
 */
struct mbuf *
m_prepend(m, len, how)
	register struct mbuf *m;
	int len, how;
{
	struct mbuf *mn;

	MGET(mn, how, m->m_type);
	if (mn == (struct mbuf *)NET_NULL) {
		m_freem(m);
		return ((struct mbuf *)NET_NULL);
	}
	if (m->m_flags & M_PKTHDR)
		M_MOVE_PKTHDR(mn, m);
	mn->m_next = m;
	m = mn;
	if (len < MHLEN)
		MH_ALIGN(m, len);
	m->m_len = len;
	return (m);
}

/*
 * Make a copy of an mbuf chain starting "off0" bytes from the beginning,
 * continuing for "len" bytes.  If len is M_COPYALL, copy to end of mbuf.
 * The wait parameter is a choice of M_WAIT/M_DONTWAIT from caller.
 * Note that the copy is read-only, because clusters are not copied,
 * only their reference counts are incremented.
 */
#define MCFail (mbstat.m_mcfail)

struct mbuf *
m_copym(m, off0, len, wait)
	register struct mbuf *m;
	int off0, wait;
	register int len;
{
	register struct mbuf *n, **np;
	register int off = off0;
	struct mbuf *top;
	int copyhdr = 0;

	int align_to_ip_hdr = (len == M_ALIGN_TO_IP_HDR);

	if (align_to_ip_hdr)
	  len = M_COPYALL;

	NET_ASSERT(off >= 0, ("m_copym, negative off %d", off));
	NET_ASSERT(len >= 0, ("m_copym, negative len %d", len));
	if (off == 0 && m->m_flags & M_PKTHDR)
		copyhdr = 1;
	while (off > 0) {
		NET_ASSERT(m != NET_NULL, ("m_copym, offset > size of mbuf chain"));
		if (off < m->m_len)
			break;
		off -= m->m_len;
		m = m->m_next;
	}
	np = &top;
	top = 0;
	while (len > 0) {
		if (m == 0) {
			NET_ASSERT(len == M_COPYALL, 
			    ("m_copym, length > size of mbuf chain"));
			break;
		}
		MGET(n, wait, m->m_type);
		*np = n;
		if (n == 0)
			goto nospace;

		if (align_to_ip_hdr && !(((unsigned long)n->m_data) & 0x00000003))
		  n->m_data += 2; /*********** align to ip hdr ************/

		if (copyhdr) {
			if (!m_dup_pkthdr(n, m, wait))
				goto nospace;

			if (align_to_ip_hdr && !(((unsigned long)n->m_data) & 0x00000003))
			  n->m_data += 2; /*********** align to ip hdr ************/

			if (len == M_COPYALL)
				n->m_pkthdr.len -= off0;
			else
				n->m_pkthdr.len = len;
			copyhdr = 0;
		}
		n->m_len = min(len, m->m_len - off);
		if (m->m_flags & M_EXT) {
			n->m_data = m->m_data + off;

			if (align_to_ip_hdr && !(((unsigned long)n->m_data) & 0x00000003))
			  n->m_data += 2; /*********** align to ip hdr ************/

			if (m->m_ext.ext_ref == NET_NULL) {
				atomic_add_char(&mclrefcnt[mtocl(m->m_ext.ext_buf)], 1);
			} else {
				int s = splimp();

				(*m->m_ext.ext_ref)(m->m_ext.ext_buf,
				    m->m_ext.ext_size);
				splx(s);
			}
			n->m_ext = m->m_ext;
			n->m_flags |= M_EXT;
		} else
			net_memcpy(mtod(n, char *), mtod(m, char *)+off, (unsigned)n->m_len);
		if (len != M_COPYALL)
			len -= n->m_len;
		off = 0;
		m = m->m_next;
		np = &n->m_next;
	}
	if (top == 0)
		MCFail++;
	return (top);
nospace:
	m_freem(top);
	MCFail++;
	return (0);
}

/*
 * Copy an entire packet, including header (which must be present).
 * An optimization of the common case `m_copym(m, 0, M_COPYALL, how)'.
 * Note that the copy is read-only, because clusters are not copied,
 * only their reference counts are incremented.
 * Preserve alignment of the first mbuf so if the creator has left
 * some room at the beginning (e.g. for inserting protocol headers)
 * the copies also have the room available.
 */
struct mbuf *
m_copypacket(m, how)
	struct mbuf *m;
	int how;
{
	struct mbuf *top, *n, *o;

	MGET(n, how, m->m_type);
	top = n;
	if (!n)
		goto nospace;

	if (!m_dup_pkthdr(n, m, how))
		goto nospace;
	n->m_len = m->m_len;
	if (m->m_flags & M_EXT) {
		n->m_data = m->m_data;
		if (m->m_ext.ext_ref == NET_NULL)
			atomic_add_char(&mclrefcnt[mtocl(m->m_ext.ext_buf)], 1);
		else {
			int s = splimp();

			(*m->m_ext.ext_ref)(m->m_ext.ext_buf,
			    m->m_ext.ext_size);
			splx(s);
		}
		n->m_ext = m->m_ext;
		n->m_flags |= M_EXT;
	} else {
		n->m_data = n->m_pktdat + (m->m_data - m->m_pktdat );
		net_memcpy(mtod(n, char *), mtod(m, char *), n->m_len);
	}

	m = m->m_next;
	while (m) {
		MGET(o, how, m->m_type);
		if (!o)
			goto nospace;

		n->m_next = o;
		n = n->m_next;

		n->m_len = m->m_len;
		if (m->m_flags & M_EXT) {
			n->m_data = m->m_data;
			if (m->m_ext.ext_ref == NET_NULL) {
				atomic_add_char(&mclrefcnt[mtocl(m->m_ext.ext_buf)], 1);
			} else {
				int s = splimp();

				(*m->m_ext.ext_ref)(m->m_ext.ext_buf,
				    m->m_ext.ext_size);
				splx(s);
			}
			n->m_ext = m->m_ext;
			n->m_flags |= M_EXT;
		} else {
			net_memcpy(mtod(n, char *), mtod(m, char *), n->m_len);
		}

		m = m->m_next;
	}
	return top;
nospace:
	m_freem(top);
	MCFail++;
	return 0;
}

/*
 * Copy data from an mbuf chain starting "off" bytes from the beginning,
 * continuing for "len" bytes, into the indicated buffer.
 */
void m_copydata(m, off, len, cp)
	register struct mbuf *m;
	register int off;
	register int len;
	char * cp;
{
	register unsigned count;

	NET_ASSERT(off >= 0, ("m_copydata, negative off %d", off));
	NET_ASSERT(len >= 0, ("m_copydata, negative len %d", len));
	while (off > 0) {
		NET_ASSERT(m != NET_NULL, ("m_copydata, offset > size of mbuf chain : (off:%d) (len:%d) ", off, len));
		if (off < m->m_len)
			break;
		off -= m->m_len;
		m = m->m_next;
	}
	while (len > 0) {
		NET_ASSERT(m != NET_NULL, ("m_copydata, length > size of mbuf chain"));
		count = min(m->m_len - off, len);
		net_memcpy(cp, mtod(m, char *) + off, count);
		len -= count;
		cp += count;
		off = 0;
		m = m->m_next;
	}
}

/*
 * Copy a packet header mbuf chain into a completely new chain, including
 * copying any mbuf clusters.  Use this instead of m_copypacket() when
 * you need a writable copy of an mbuf chain.
 */
struct mbuf * _mhw_m_dup(struct mbuf *m, int how) {
	struct mbuf **p, *top = NET_NULL;
	int remain, moff, nsize;

	/* Sanity check */
	if (m == NET_NULL)
		return (0);
	NET_ASSERT((m->m_flags & M_PKTHDR) != 0, ("mhw_mbuf.m_dup : !PKTHDR"));

	/* While there's more data, get a new mbuf, tack it on, and fill it */
	remain = m->m_pkthdr.len;
	moff = 0;
	p = &top;
	while (remain > 0 || top == NET_NULL) {	/* allow m->m_pkthdr.len == 0 */
		struct mbuf *n;

		/* Get the next new mbuf */
		MGET(n, how, m->m_type);
		if (n == NET_NULL)
			goto nospace;
		if (top == NET_NULL) {		/* first one, must be PKTHDR */
			if (!m_dup_pkthdr(n, m, how))
				goto nospace;
			nsize = MHLEN;
		} else				/* not the first one */
			nsize = MLEN;
		if (remain >= MINCLSIZE) {
			MCLGET(n, how);
			if ((n->m_flags & M_EXT) == 0) {
				(void)m_free(n);
				goto nospace;
			}
			nsize = MCLBYTES;
		}
		n->m_len = 0;

		/* Link it into the new chain */
		*p = n;
		p = &n->m_next;

		/* Copy data from original mbuf(s) into new mbuf */
		while (n->m_len < nsize && m != NET_NULL) {
			int chunk = min(nsize - n->m_len, m->m_len - moff);

			net_memcpy(n->m_data + n->m_len, m->m_data + moff, chunk);
			moff += chunk;
			n->m_len += chunk;
			remain -= chunk;
			if (moff == m->m_len) {
				m = m->m_next;
				moff = 0;
			}
		}

		/* Check correct total mbuf length */
		NET_ASSERT((remain > 0 && m != NET_NULL) || (remain == 0 && m == NET_NULL), ("mhw_mbuf.mdup : bogus m_pkthdr.len"));
	}
	return (top);

nospace:
	m_freem(top);
	MCFail++;
	return (0);
}

/*
 * Concatenate mbuf chain n to m.
 * Both chains must be of the same type (e.g. MT_DATA).
 * Any m_pkthdr is not updated.
 */
void
m_cat(m, n)
	register struct mbuf *m, *n;
{
	while (m->m_next)
		m = m->m_next;
	while (n) {
		if (m->m_flags & M_EXT ||
		    m->m_data + m->m_len + n->m_len >= &m->m_dat[MLEN]) {
			/* just join the two chains */
			m->m_next = n;
			return;
		}
		/* splat the data from one into the other */
		ByteCopy(mtod(n, char *), mtod(m, char *) + m->m_len,
		    (unsigned int)n->m_len);
		m->m_len += n->m_len;
		n = m_free(n);
	}
}

void
m_adj(mp, req_len)
	struct mbuf *mp;
	int req_len;
{
	register int len = req_len;
	register struct mbuf *m;
	register int count;

	if ((m = mp) == NET_NULL)
		return;
	if (len >= 0) {
		/*
		 * Trim from head.
		 */
		while (m != NET_NULL && len > 0) {
			if (m->m_len <= len) {
				len -= m->m_len;
				m->m_len = 0;
				m = m->m_next;
			} else {
				m->m_len -= len;
				m->m_data += len;
				len = 0;
			}
		}
		m = mp;
		if (mp->m_flags & M_PKTHDR)
			m->m_pkthdr.len -= (req_len - len);
	} else {
		/*
		 * Trim from tail.  Scan the mbuf chain,
		 * calculating its length and finding the last mbuf.
		 * If the adjustment only affects this mbuf, then just
		 * adjust and return.  Otherwise, rescan and truncate
		 * after the remaining size.
		 */
		len = -len;
		count = 0;
		for (;;) {
			count += m->m_len;
			if (m->m_next == (struct mbuf *)0)
				break;
			m = m->m_next;
		}
		if (m->m_len >= len) {
			m->m_len -= len;
			if (mp->m_flags & M_PKTHDR)
				mp->m_pkthdr.len -= len;
			return;
		}
		count -= len;
		if (count < 0)
			count = 0;
		/*
		 * Correct length for chain is "count".
		 * Find the mbuf with last data, adjust its length,
		 * and toss data from remaining mbufs on chain.
		 */
		m = mp;
		if (m->m_flags & M_PKTHDR)
			m->m_pkthdr.len = count;
		for (; m; m = m->m_next) {
			if (m->m_len >= count) {
				m->m_len = count;
				break;
			}
			count -= m->m_len;
		}
		while (m->m_next)
			(m = m->m_next) ->m_len = 0;
	}
}

/*
 * Rearange an mbuf chain so that len bytes are contiguous
 * and in the data area of an mbuf (so that mtod and dtom
 * will work for a structure of size len).  Returns the resulting
 * mbuf chain on success, frees it and returns null on failure.
 * If there is room, it will add up to max_protohdr-len extra bytes to the
 * contiguous region in an attempt to avoid being called next time.
 */
#define MPFail (mbstat.m_mpfail)

struct mbuf *
m_pullup(n, len)
	register struct mbuf *n;
	int len;
{
	register struct mbuf *m;
	register int count;
	int space;

	/*
	 * If first mbuf has no cluster, and has room for len bytes
	 * without shifting current data, pullup into it,
	 * otherwise allocate a new mbuf to prepend to the chain.
	 */
	if ((n->m_flags & M_EXT) == 0 &&
	    n->m_data + len < &n->m_dat[MLEN] && n->m_next) {
		if (n->m_len >= len)
			return (n);
		m = n;
		n = n->m_next;
		len -= m->m_len;
	} else {
		if (len > MHLEN)
			goto bad;
		MGET(m, M_DONTWAIT, n->m_type);
		if (m == 0)
			goto bad;
		m->m_len = 0;
		if (n->m_flags & M_PKTHDR)
			M_MOVE_PKTHDR(m, n);
	}
	space = &m->m_dat[MLEN] - (m->m_data + m->m_len);
	do {
		count = min(min(max(len, max_protohdr), space), n->m_len);
		ByteCopy(mtod(n, char *), mtod(m, char *) + m->m_len,
		  (unsigned)count);
		len -= count;
		m->m_len += count;
		n->m_len -= count;
		space -= count;
		if (n->m_len)
			n->m_data += count;
		else
			n = m_free(n);
	} while (len > 0 && n);
	if (len > 0) {
		(void) m_free(m);
		goto bad;
	}
	m->m_next = n;
	return (m);
bad:
	m_freem(n);
	MPFail++;
	return (0);
}

/*
 * Partition an mbuf chain in two pieces, returning the tail --
 * all but the first len0 bytes.  In case of failure, it returns NET_NULL and
 * attempts to restore the chain to its original state.
 *
 * Note that the resulting mbufs might be read-only, because the new
 * mbuf can end up sharing an mbuf cluster with the original mbuf if
 * the "breaking point" happens to lie within a cluster mbuf. Use the
 * M_WRITABLE() macro to check for this case.
 */
struct mbuf *m_split(register struct mbuf *m0, int len0, int wait) {
	register struct mbuf *m, *n;
	unsigned len = len0, remain;

	for (m = m0; m && len > m->m_len; m = m->m_next)
		len -= m->m_len;
	if (m == 0)
		return (0);
	remain = m->m_len - len;
	if (m0->m_flags & M_PKTHDR) {
		MGETHDR(n, wait, m0->m_type);
		if (n == 0)
			return (0);
		n->m_pkthdr.rcvif = m0->m_pkthdr.rcvif;
		n->m_pkthdr.len = m0->m_pkthdr.len - len0;
		m0->m_pkthdr.len = len0;
		if (m->m_flags & M_EXT)
			goto extpacket;
		if (remain > MHLEN) {
			/* m can't be the lead packet */
			MH_ALIGN(n, 0);
			n->m_next = m_split(m, len, wait);
			if (n->m_next == 0) {
				(void) m_free(n);
				return (0);
			} else {
				n->m_len = 0;
				return (n);
			}
		} else
			MH_ALIGN(n, remain);
	} else if (remain == 0) {
		n = m->m_next;
		m->m_next = 0;
		return (n);
	} else {
		MGET(n, wait, m->m_type);
		if (n == 0)
			return (0);
		M_ALIGN(n, remain);
	}
extpacket:
	if (m->m_flags & M_EXT) {
		n->m_flags |= M_EXT;
		n->m_ext = m->m_ext;
		if (m->m_ext.ext_ref == NET_NULL)
			atomic_add_char(&mclrefcnt[mtocl(m->m_ext.ext_buf)], 1);
		else {
			int s = splimp();

			(*m->m_ext.ext_ref)(m->m_ext.ext_buf,
			    m->m_ext.ext_size);
			splx(s);
		}
		n->m_data = m->m_data + len;
	} else {
		ByteCopy(mtod(m, char *) + len, mtod(n, char *), remain);
	}
	n->m_len = remain;
	m->m_len = len;
	n->m_next = m->m_next;
	m->m_next = 0;
	return (n);
}
/*
 * Routine to copy from device local memory into mbufs.
 */
struct mbuf *
m_devget(buf, totlen, off0, ifp, copy)
	char *buf;
	int totlen, off0;
	struct ifnet *ifp;
	void (*copy) (char *from, char * to, unsigned int len);
{
	register struct mbuf *m;
	struct mbuf *top = 0, **mp = &top;
	register int off = off0, len;
	register char *cp;
	char *epkt;

	cp = buf;
	epkt = cp + totlen;
	if (off) {
		cp += off + 2 * sizeof(unsigned short);
		totlen -= 2 * sizeof(unsigned short);
	}
	MGETHDR(m, M_DONTWAIT, MT_DATA);
	if (m == 0)
		return (0);
	m->m_pkthdr.rcvif = ifp;
	m->m_pkthdr.len = totlen;
	m->m_len = MHLEN;

	while (totlen > 0) {
		if (top) {
			MGET(m, M_DONTWAIT, MT_DATA);
			if (m == 0) {
				m_freem(top);
				return (0);
			}
			m->m_len = MLEN;
		}
		len = min(totlen, epkt - cp);
		if (len >= MINCLSIZE) {
			MCLGET(m, M_DONTWAIT);
			if (m->m_flags & M_EXT)
				m->m_len = len = min(len, MCLBYTES);
			else
				len = m->m_len;
		} else {
			/*
			 * Place initial small packet/header at end of mbuf.
			 */
			if (len < m->m_len) {
				if (top == 0 && len + max_linkhdr <= m->m_len)
					m->m_data += max_linkhdr;
				m->m_len = len;
			} else
				len = m->m_len;
		}
		if (copy)
			copy(cp, mtod(m, char *), (unsigned)len);
		else
			ByteCopy(cp, mtod(m, char *), (unsigned)len);
		cp += len;
		*mp = m;
		mp = &m->m_next;
		totlen -= len;
		if (cp == epkt)
			cp = buf;
	}
	return (top);
}

/*
 * Copy data from a buffer back into the indicated mbuf chain,
 * starting "off" bytes from the beginning, extending the mbuf
 * chain if necessary.
 */
void
m_copyback(m0, off, len, cp)
	struct	mbuf *m0;
	register int off;
	register int len;
	char * cp;
{
	register int mlen;
	register struct mbuf *m = m0, *n;
	int totlen = 0;

	if (m0 == 0)
		return;
	while (off > (mlen = m->m_len)) {
		off -= mlen;
		totlen += mlen;
		if (m->m_next == 0) {
			n = m_getclr(M_DONTWAIT, m->m_type);
			if (n == 0)
				goto out;
			n->m_len = min(MLEN, len + off);
			m->m_next = n;
		}
		m = m->m_next;
	}
	while (len > 0) {
		mlen = min (m->m_len - off, len);
		ByteCopy(cp, off + mtod(m, char *), (unsigned)mlen);
		cp += mlen;
		len -= mlen;
		mlen += off;
		off = 0;
		totlen += mlen;
		if (len == 0)
			break;
		if (m->m_next == 0) {
			n = m_get(M_DONTWAIT, m->m_type);
			if (n == 0)
				break;
			n->m_len = min(MLEN, len);
			m->m_next = n;
		}
		m = m->m_next;
	}
out:	if (((m = m0)->m_flags & M_PKTHDR) && (m->m_pkthdr.len < totlen))
		m->m_pkthdr.len = totlen;
}

void
m_print(const struct mbuf *m)
{
	int len;
	const struct mbuf *m2;

	len = m->m_pkthdr.len;
	m2 = m;
	while (len) {
		MhwTraces(1, "%p %*D\n", m2, m2->m_len, (unsigned char *)m2->m_data, "-");
		len -= m2->m_len;
		m2 = m2->m_next;
	}
	return;
}

/*
 * "Move" mbuf pkthdr from "from" to "to".
 * "from" must have M_PKTHDR set, and "to" must be empty.
 */
void
m_move_pkthdr(struct mbuf *to, struct mbuf *from)
{
	NET_ASSERT((to->m_flags & M_EXT) == 0, ("m_move_pkthdr: to has cluster"));

	to->m_flags = from->m_flags & M_COPYFLAGS;
	to->m_data = to->m_pktdat;
	to->m_pkthdr = from->m_pkthdr;		/* especially tags */
	SLIST_INIT(&from->m_pkthdr.tags);	/* purge tags from src */
	from->m_flags &= ~M_PKTHDR;
}

/*
 * Duplicate "from"'s mbuf pkthdr in "to".
 * "from" must have M_PKTHDR set, and "to" must be empty.
 * In particular, this does a deep copy of the packet tags.
 */
int
m_dup_pkthdr(struct mbuf *to, struct mbuf *from, int how)
{
	to->m_flags = (from->m_flags & M_COPYFLAGS) | (to->m_flags & M_EXT);
	if ((to->m_flags & M_EXT) == 0)
		to->m_data = to->m_pktdat;
	to->m_pkthdr = from->m_pkthdr;
	SLIST_INIT(&to->m_pkthdr.tags);
	return (m_tag_copy_chain(to, from, how));
}

/*
 * Defragment a mbuf chain, returning the shortest possible
 * chain of mbufs and clusters.  If allocation fails and
 * this cannot be completed, NET_NULL will be returned, but
 * the passed in chain will be unchanged.  Upon success,
 * the original chain will be freed, and the new chain
 * will be returned.
 *
 * If a non-packet header is passed in, the original
 * mbuf (chain?) will be returned unharmed.
 */
struct mbuf *m_defrag(struct mbuf *m0, int how) {
	struct mbuf	*m_new = NET_NULL, *m_final = NET_NULL;
	int		progress = 0, length;

	if (!(m0->m_flags & M_PKTHDR))
		return (m0);

#ifdef MBUF_STRESS_TEST
	if (m_defragrandomfailures) {
		int temp = arc4random() & 0xff;
		if (temp == 0xba)
			goto nospace;
	}
#endif
	
	if (m0->m_pkthdr.len > MHLEN)
		m_final = m_getcl(how, MT_DATA, M_PKTHDR);
	else
		m_final = m_gethdr(how, MT_DATA);

	if (m_final == NET_NULL)
		goto nospace;

	if (m_dup_pkthdr(m_final, m0, how) == NET_NULL)
		goto nospace;

	m_new = m_final;

	while (progress < m0->m_pkthdr.len) {
		length = m0->m_pkthdr.len - progress;
		if (length > MCLBYTES)
			length = MCLBYTES;

		if (m_new == NET_NULL) {
			if (length > MLEN)
				m_new = m_getcl(how, MT_DATA, 0);
			else
				m_new = m_get(how, MT_DATA);
			if (m_new == NET_NULL)
				goto nospace;
		}

		m_copydata(m0, progress, length, mtod(m_new, char *));
		progress += length;
		m_new->m_len = length;
		if (m_new != m_final)
			m_cat(m_final, m_new);
		m_new = NET_NULL;
	}
#ifdef MBUF_STRESS_TEST
	if (m0->m_next == NET_NULL)
		m_defraguseless++;
#endif
	m_freem(m0);
	m0 = m_final;
#ifdef MBUF_STRESS_TEST
	m_defragpackets++;
	m_defragbytes += m0->m_pkthdr.len;
#endif
	return (m0);
nospace:
#ifdef MBUF_STRESS_TEST
	m_defragfailure++;
#endif
	if (m_new)
		m_free(m_new);
	if (m_final)
		m_freem(m_final);
	return (NET_NULL);
}

#ifdef MBUF_DEBUG
void mmbwakeup () {
	if (m_mballoc_wid) {
	  m_mballoc_wid--;
	  SendOneEvent((void*)m_mballoc_sem);
	}
}

void mclwakeup () {
	if (m_clalloc_wid) {
	  m_clalloc_wid--;
	  SendOneEvent ((void*)m_clalloc_sem);
	}
}

struct mbuf *mget (int how, int type) {
	struct mbuf *_mm;
	int _mhow = (how);
	int _mtype = (type);
	int _ms = splimp();

/*  	if (mmbfree == NET_NULL) */
/*  	  net_panic ("mbuf initialization not done"); */
	if (mmbfree == NET_NULL && _mhow == M_WAIT) {
	  MhwTraces (1, "\n<th name : %s> mget - <%d>\n", GET_THREAD_NAME(net_thread_id ()), mbtypes[MT_FREE]);
	  MhwNetUSleep (WAITING_DELAY); /* let the other thread freed memory */
	}
	_mm = mmbfree;
	if (_mm != NET_NULL) {
	  mmbfree = _mm->m_next;
	  mbtypes[MT_FREE]--;
	  _mm->m_type = _mtype;
	  mbtypes[_mtype]++;
	  _mm->m_next = NET_NULL;
	  _mm->m_nextpkt = NET_NULL;
	  _mm->m_len = 0;
	  _mm->m_data = _mm->m_dat;
	  _mm->m_flags = 0;
	  splx(_ms);
	  MhwTraces (1, "\n<th name : %s> mget <%x> - <%d>\n", GET_THREAD_NAME(net_thread_id ()), _mm, mbtypes[MT_FREE]);
	} else {
	  splx(_ms);
	  _mm = m_retry(_mhow, _mtype);
	  if (_mm == NET_NULL && _mhow == M_WAIT)
		_mm = m_mballoc_wait(MGET_C, _mtype);
	}
	return _mm;
}

struct mbuf *mgethdr (int how, int type) {
	struct mbuf *_mm;
	int _mhow = (how);
	int _mtype = (type);
	int _ms = splimp();
/*  	if (mmbfree == NET_NULL) */
/*  	  net_panic ("mbuf initialization not done"); */
	if (mmbfree == NET_NULL && _mhow == M_WAIT) {
	  MhwTraces (1, "\n<th name : %s> mgethdr - <%d>\n", GET_THREAD_NAME(net_thread_id ()), mbtypes[MT_FREE]);
	  MhwNetUSleep (WAITING_DELAY); /* let the other thread freed memory */
	}
	_mm = mmbfree;
	if (_mm != NET_NULL) {
	  mmbfree = _mm->m_next;
	  mbtypes[MT_FREE]--;
	  _mm->m_type = _mtype;
	  mbtypes[_mtype]++;
	  _mm->m_next = NET_NULL;
	  _mm->m_nextpkt = NET_NULL;
	  _mm->m_len = 0;
	  _mm->m_data = _mm->m_pktdat;
	  _mm->m_flags = M_PKTHDR;
	  _mm->m_pkthdr.rcvif = NET_NULL;
	  SLIST_INIT(&_mm->m_pkthdr.tags);
	  _mm->m_pkthdr.csum_flags = 0;
	  splx(_ms);
	  MhwTraces (1, "\n<th name : %s> mgethdr <%x> - <%d>\n", GET_THREAD_NAME(net_thread_id ()), _mm, mbtypes[MT_FREE]);
	} else {
	  splx(_ms);
	  _mm = m_retryhdr(_mhow, _mtype);
	  if (_mm == NET_NULL && _mhow == M_WAIT)
		_mm = m_mballoc_wait(MGETHDR_C, _mtype);
	}
	return _mm;
}

void mclget (struct mbuf* m, int how) {
  struct mbuf *_mm = (m);

  MCLALLOC(_mm->m_ext.ext_buf, (how));
  if (_mm->m_ext.ext_buf != NET_NULL) {
	_mm->m_data = _mm->m_ext.ext_buf;
	_mm->m_flags |= M_EXT;
	_mm->m_ext.ext_free = NET_NULL;
	_mm->m_ext.ext_ref = NET_NULL;
	_mm->m_ext.ext_size = MCLBYTES;
  }
}

void  mclfree1(char * p) {
  union mcluster *_mp = (union mcluster *)(p);

  NET_ASSERT(mclrefcnt[mtocl(_mp)] > 0, ("freeing free cluster"));
  if (--mclrefcnt[mtocl(_mp)] == 0) {
	_mp->mcl_next = mclfree;
	mclfree = _mp;
	mbstat.m_clfree++;
	MCLWAKEUP();
  }
  MhwTraces (1, "\n<th name : %s> mclfree1 <%x> - <%d>\n", GET_THREAD_NAME(net_thread_id ()), _mp, mbstat.m_clfree);
}

void  mextfree1(struct mbuf * m) {
  struct mbuf *_mm = (m);

  if (_mm->m_ext.ext_free != NET_NULL)
	(*_mm->m_ext.ext_free)(_mm->m_ext.ext_buf, _mm->m_ext.ext_size);
  else
	MCLFREE1(_mm->m_ext.ext_buf);
}

void  mac_m_prepend(struct mbuf * m, int plen, int how) {
	struct mbuf **_mmp = &(m);
	struct mbuf *_mm = *_mmp;
	int _mplen = (plen);
	int __mhow = (how);

	if (M_LEADINGSPACE(_mm) >= _mplen) {
		_mm->m_data -= _mplen;
		_mm->m_len += _mplen;
	} else
		_mm = m_prepend(_mm, _mplen, __mhow);
	if (_mm != NET_NULL && _mm->m_flags & M_PKTHDR)
		_mm->m_pkthdr.len += _mplen;
	*_mmp = _mm;
}

char * mclalloc (int how) {
  char * _mp;
  int _mhow = (how);
  int _ms = splimp();
  
/*    if (mclfree == NET_NULL) */
/*  	net_panic ("mbuf initialization not done"); */
  if (mclfree == NET_NULL && _mhow == M_WAIT) {
	MhwTraces (1, "\n<th name : %s> mclalloc - <%d>\n", GET_THREAD_NAME(net_thread_id ()), mbstat.m_clfree);
	MhwNetUSleep (WAITING_DELAY); /* let the other thread freed memory */
  }
  _mp = (char *)mclfree;
  if (_mp != NET_NULL) {
	mclrefcnt[mtocl(_mp)]++;
	mbstat.m_clfree--;
	mclfree = ((union mcluster *)_mp)->mcl_next;
	splx(_ms);
  } else {
	splx(_ms);
	if (_mhow == M_WAIT)
	  _mp = m_clalloc_wait();
  }
  MhwTraces (1, "\n<th name : %s> mclalloc <0x%08x> - <%d>\n", GET_THREAD_NAME(net_thread_id ()), _mp, mbstat.m_clfree);
  return _mp;
}
#endif
