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
**  COMPOSANT    : select.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: select.c,v 1.23 2006/10/19 08:10:16 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 17 Octobre 2006 (12:57) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#if !defined (WIN32)

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/MhwNetMemory.h>
#include <port/internal.h>
#include <util/util.h>
#include <util/hash.h>
#include <port/MhwMath.h>
#include <port/rt_api.h>
#include <port/os_dep.h>
#include <port/netfile.h>

#include <mhwsys/socketvar.h>
#include <mhwsys/select.h>

/**
 * Pour une socket donnée, chaque thread voulant se mettre en attente d'un changement de comportement sur cell-ci, un lock est créé.
 * La structure suivante matérialise ce lock.
 * 
 */
struct selectLock {
  unsigned long selectorId;  /* id du thread (pour gérer les collisions)*/
  /* Synchronisation tool */
  unsigned int  selwait;     /* semaphore */
};

/**
 * Plusieur thread peuvent se mettre en attente d'un changement de comportement d'une socket.
 * la structure suivante matérialise cette liste.
 */
struct threadList {
  unsigned long selectorId; /* id du thread en attente sur ce canal */
  void *channel;            /* canal sur lequel on ecoute */
};

/**
 * La gestion des locks et des différentes listes de threads, utilise des tables de hash.
 *
 * Liste des Threads :
 * 
 *
 * LOCKs :
 * les locks sont stockés dans une table de hash. la clé utilisé est l'identificateur du thread.
 * Dans le cas de cette liste, les collisions ne sont pas utilisés et devront être éviter par le bon 
 * choix du nombre premier longueur de cette table.
 * 
 */
struct HashTable *thread_lock_list = NET_NULL;
struct HashTable *socket_thread_list = NET_NULL;

static int createThreadLock(struct selectLock* plock);
static int deleteThreadLock(struct selectLock* plock);

static void cleanChannel(void *channel, unsigned long thr);
static void cleanAfterSelect(unsigned long selectorId, mhwfd_mask **ibits, mhwfd_mask **obits, int nfd);
void selectEnd(void);

static int selscan(unsigned long selectorId, mhwfd_mask **ibits, mhwfd_mask **obits, int nfd, int *retval);
/* utilitaires ... */
void timevalfix(struct net_timeval *t1);
void timevaladd(struct net_timeval *t1, struct net_timeval *t2);
int itimerfix(struct net_timeval *tv);
void timevalsub(struct net_timeval *t1, struct net_timeval *t2);
int seltrue(unsigned int dev, int events, unsigned int selector);
/*  static void */ int selectinit(void *dummy);

#define	timevalcmp(tvp, uvp, cmp)				\
	(((tvp)->tv_sec == (uvp)->tv_sec) ?			\
	    ((tvp)->tv_usec cmp (uvp)->tv_usec) :	\
	    ((tvp)->tv_sec cmp (uvp)->tv_sec))

#ifdef DBG_SELECT
static long base_time = 0;
#endif

/*
 * Select system call.
 */
int mhw_select(int nd, mhwfd_set *fd_in, mhwfd_set *fd_ou, mhwfd_set *fd_ex, struct net_timeval *tvp) {
  struct selectLock s_lock;
  unsigned long selectorId = net_thread_id ();

	/*
	 * The magic 2048 here is chosen to be just enough for FD_SETSIZE
	 * infds with the new FD_SETSIZE of 1024, and more than enough for
	 * FD_SETSIZE infds, outfds and exceptfds with the old FD_SETSIZE
	 * of 256.
	 */
	mhwfd_mask s_selbits[mhw_howmany(2048, MHWNFDBITS)];
	mhwfd_mask *ibits[3], *obits[3], *selbits, *sbp;
	struct net_timeval atv, rtv, ttv;
	struct net_timespec ats;
	int s, error = 0, timo, retval = 0;
	unsigned int nbufbytes = 0, ncpbytes = 0, nfdbits = 0;

/* 	MhwTraces (1, "mhw_select <to : sec=%d / usec:%d>\n", tvp->tv_sec, tvp->tv_usec); */
#ifdef DBG_SELECT
	MhwTraces (1, "mhw_select <thread ID 0x%8x> : BEGIN ...\n", selectorId);

  if (base_time == 0)
	base_time = MhwTime (NET_NULL);
#endif

  s_lock.selectorId = selectorId;
  if (nd < 0) {
	MhwTraces (1, "port.mhw_select : Invalid descriptors \n");
	return (NET_EINVAL);
  }
	/*
	 * Allocate just enough bits for the non-null fd_sets.  Use the
	 * preallocated auto buffer if possible.
	 */
	nfdbits = roundup(nd, MHWNFDBITS);
	ncpbytes = nfdbits / NET_NBBY;
	nbufbytes = 0;
	if (fd_in != NET_NULL)
		nbufbytes += 2 * ncpbytes;
	if (fd_ou != NET_NULL)
		nbufbytes += 2 * ncpbytes;
	if (fd_ex != NET_NULL)
		nbufbytes += 2 * ncpbytes;
	if (nbufbytes <= sizeof s_selbits)
		selbits = &s_selbits[0];
	else
		selbits = NetMalloc(nbufbytes, /*  M_SELECT, */ M_WAITOK);

	/*
	 * Assign pointers into the bit buffers and fetch the input bits.
	 * Put the output buffers together so that they can be bzeroed
	 * together.
	 */
	sbp = selbits;

/* remplacer par net_memcpy dans la macro*/
/*  			error = copyin(name, ibits[x], ncpbytes);	  \ */
#define	getbits(name, x)                                  \
	do {								                  \
		if (name == NET_NULL)					              \
			ibits[x] = NET_NULL;				              \
		else {							                  \
			ibits[x] = sbp + nbufbytes / 2 / sizeof *sbp; \
			obits[x] = sbp;					              \
			sbp += ncpbytes / sizeof *sbp;			      \
			net_memcpy((char *)ibits[x], (char *)name, ncpbytes);	  \
		}							                      \
	} while (0)

	getbits(fd_in, 0);
	getbits(fd_ou, 1);
	getbits(fd_ex, 2);
#undef	getbits
	if (nbufbytes != 0)
		net_bzero(selbits, nbufbytes / 2);

	s = splnet (); /* ### */

	if ((tvp != NET_NULL) && ((tvp->tv_sec != 0) || (tvp->tv_usec != 0))) {
#ifdef DBG_SELECT
	  MhwTraces (1, "mhw_select : requested timeout => {%5d sec / %5d usec}\n", tvp->tv_sec, tvp->tv_usec);
#endif
		atv = *tvp;
		if ((error = itimerfix(&atv)) != 0) {
			error = NET_EINVAL;
			goto done_nosellock;
		}
/**
 * on n'utilise pas les condvar donc le timeout c'est un délai et non une date !
 */
#ifdef MHW_CV_USED
	  ats.tv_sec = MhwTime (NET_NULL);
#else /* CV_USED */
	  ats.tv_sec = 0;
#endif /* CV_USED */
		ats.tv_nsec = 0;

		rtv.tv_sec    = ats.tv_sec;
		rtv.tv_usec   = ats.tv_nsec / 1000;

		timevaladd(&atv, &rtv);
#ifdef DBG_SELECT
		MhwTraces (1, "mhw_select : current time => {%5d sec / %5d usec}\n", ats.tv_sec - base_time, ats.tv_nsec);
		MhwTraces (1, "mhw_select timeout : {%5d sec / %5d usec}\n", atv.tv_sec - base_time, atv.tv_usec);
#endif
	} else {
		atv.tv_sec = 0;
		atv.tv_usec = 0;
#ifdef DBG_SELECT
		MhwTraces (1, "mhw_select no timeout\n");
#endif
	}
	timo = 0;

	error = createThreadLock(&s_lock);
	if (error < 0) {
	  MhwTraces (1, "mhw_select => createThreadLock error\n");
	  error = -1;
	  goto done_nosellock;
	}

	error = putElement (thread_lock_list, (unsigned)selectorId, (void*)&s_lock);
	if (error == 0) {  /* nettoyage + tard */
	  MhwTraces (1, "mhw_select <thread ID 0x%8x> : putElement(thread_lock_list) error\n", selectorId);
	  error = -1;
	  goto done_nosellock;
	}
/* 	MhwTraces (1, "mhw_select : putElement (list:%x, id:%x, lock:%x)\n",  */
/* 			   (unsigned long)thread_lock_list, (unsigned long)selectorId, (unsigned long)&s_lock); */
retry:

#ifdef DBG_SELECT
	MhwTraces (1, "mhw_select <thread ID 0x%8x> : befor selscan { err:%5d / ret:%5d }\n", selectorId, error, retval);
#endif
	error = selscan (selectorId, ibits, obits, nd, &retval);

#ifdef DBG_SELECT
	MhwTraces (1, "mhw_select <thread ID 0x%8x> : after selscan { err:%5d / ret:%5d }\n", selectorId, error, retval);
#endif

	if (error || retval/*  || td->td_retval[0] */) {
	  goto done;
	}
	if (atv.tv_sec || atv.tv_usec) {
/* 	  MhwGetTimeOfDay (&ats); */
/**
 * on n'utilise pas les condvar donc le timeout c'est un délai et non une date !
 */
#ifdef CV_USED
	  ats.tv_sec = MhwTime (NET_NULL);
#else /* CV_USED */
	  ats.tv_sec = 0;
#endif /* CV_USED */

	  ats.tv_nsec = 0;

	  rtv.tv_sec    = ats.tv_sec;
	  rtv.tv_usec   = ats.tv_nsec / 1000;
	  if (timevalcmp(&rtv, &atv, >=)) {
		goto done;
	  }
	  ttv = atv;
	  timevalsub(&ttv, &rtv);
	  timo = ttv.tv_sec > 24 * 60 * 60 ? 24 * 60 * 60 * hz : net_tvtohz(&ttv);
	}

#ifdef DBG_SELECT
	{
	  int idx = 0;
	  while (idx < nd) {
		struct socket *so;
		struct net_file *f = getFile(idx);
		if (f == NET_NULL) {
		  MhwTraces (1, "mhw_select <thread ID 0x%8x> : no file for descriptor <%d> !!\n", selectorId, idx++);
		  continue;
/*  		  return (NET_EBADF); */
		}
		so = (struct socket*) f->f_data;
		if (so == NET_NULL) {
		  MhwTraces (1, "mhw_select <thread ID 0x%8x> : no socket for <%d> descriptor !!\n", selectorId, idx++);
		  continue;
/*  		  return (NET_EBADF); */
		}
		MhwTraces (1, "mhw_select <thread ID 0x%8x> : [so:0x%x] {Rx Flg : 0x%x / Tx Flg : 0x%x}\n", selectorId, so, (so)->so_rcv.sb_flags, (so)->so_snd.sb_flags);
		idx ++;
	  }
	}
	MhwTraces (1, "mhw_select <thread ID 0x%8x> sleeping\n", selectorId);
#endif

	if (timo > 0) {
#ifdef DBG_SELECT
	  long off;
#endif
	  ats.tv_sec= atv.tv_sec; ats.tv_nsec= atv.tv_usec * 1000;
#ifdef DBG_SELECT
	  MhwTraces (1, "%d> mhw_select:  net_cond_timedwait avant => sec=%5d / nsec=%5d\n", (off = MhwTime (NET_NULL)) - base_time, ats.tv_sec - base_time, ats.tv_nsec);
#endif

	  error = WaitEvent ((void *)s_lock.selwait, 0, "mhw_select", (atv.tv_sec * hz + atv.tv_usec / tick));

#ifdef DBG_SELECT
	  MhwTraces (1, "%d> mhw_select :  net_cond_timedwait après\n", (off = MhwTime (NET_NULL)) - base_time);
#endif
	} else
	  error = WaitEvent ((void *)s_lock.selwait, 0, "mhw_select", 0);

#ifdef DBG_SELECT
	MhwTraces (1, "mhw_select.wakeup <thread ID 0x%8x> : cond wakeup (error:%5d) ...\n", selectorId, error);
#endif

	if (error == 0) {
	  goto retry;
	}

done:

done_nosellock:

	cleanAfterSelect (selectorId, ibits, obits, nd);

#define	putbits(name, x)               \
	if (name) {                        \
	  net_memcpy(name, obits[x], ncpbytes);\
	  error = 0;                       \
	}
	if (error == 0) {
		putbits(fd_in, 0);
		putbits(fd_ou, 1);
		putbits(fd_ex, 2);
#undef putbits
	}
	if (selbits != &s_selbits[0])
		NetFree(selbits/*  , M_SELECT */);

#ifdef DBG_SELECT
	MhwTraces (1, "mhw_select END => (error code : %5d / result : %5d)\n", error, retval);
#endif
	getElement (thread_lock_list, selectorId); /* remove the lock from the global list */
	deleteThreadLock(&s_lock); /* free the lock */

/* 	MhwTraces (1, "mhw_select END => (error code : <%5d> / result : <%5d>)\n", error, retval); */

	splx (s); /* ### */

	return (error < 0 ? (error == NET_ETIMEDOUT ? 0 : error) : retval);
}

static int selscan(unsigned long selectorId, mhwfd_mask **ibits, mhwfd_mask **obits, int nfd, int *retval) {
	int msk, i, fd;
	mhwfd_mask bits;
	struct net_file *fp;
	int n = 0;
	/* Note: backend also returns POLLHUP/POLLERR if appropriate. */
	static int flag[3] = { POLLRDNORM, POLLWRNORM, POLLRDBAND };

#ifdef DBG_SELECT
	MhwTraces (1, "selscan    <thread ID 0x%8x> : BEGIN\n", selectorId);
#endif
	for (msk = 0; msk < 3; msk++) {
		if (ibits[msk] == NET_NULL)
			continue;
		for (i = 0; i < nfd; i += MHWNFDBITS) {
			bits = ibits[msk][i/MHWNFDBITS];
			/* ffs(int mask) not portable, mhwfd_mask is long */
			for (fd = i; bits && fd < nfd; fd++, bits >>= 1) {
				if (!(bits & 1))
					continue;
				if ((fp = getFile(fd)) == NET_NULL) {
					return (NET_EBADF);
				}
				if ((*fp->f_ops->fo_poll)(fp, flag[msk], NET_NULL/*  td->td_ucred */, selectorId)) {
/*  				if (fo_poll(fp, flag[msk], NET_NULL, selectorId)) { */
				  obits[msk][(fd)/MHWNFDBITS] |= ((mhwfd_mask)1 << ((fd) % MHWNFDBITS));
				  n++;
#ifdef DBG_SELECT
				  MhwTraces (1, "selscan    <thread ID 0x%8x> : poll => obits {nbre : %5d / mask : %8x}\n", selectorId, n, obits[msk][(fd)/MHWNFDBITS]);
#endif
				}
			}
		}
	}
/*  	td->td_retval[0] = n; */
	*retval = n;
#ifdef DBG_SELECT
	MhwTraces (1, "selscan    <thread ID 0x%8x> END (ret : %d)\n", selectorId, n);
#endif
	return (0);
}

int seltrue(unsigned int dev, int events, unsigned int selector) {
	return (events & (POLLIN | POLLOUT | POLLRDNORM | POLLWRNORM));
}

/*
 * Record a select request.
 */
void selrecord(unsigned int selector, void *channel) {
  struct selectLock* psellock;
	struct threadList *p;
#ifdef DBG_SELECT
  MhwTraces (1, "selrecord  <thread ID 0x%8x> channel : 0x%8x\n", selector, channel);
#endif

  psellock = getData (thread_lock_list, selector); /* l'élément n'est pas supprimé */
  /* est ce qu'un thread peut demander à écouter sur le même channel au même temps !?! non */
  p = (struct threadList*) NetMalloc (sizeof (struct threadList), 0);
  if (p != NET_NULL) {
	p->channel = channel;
	p->selectorId = selector;
	putElement (socket_thread_list, (unsigned int)channel, p);
  } else
	MhwTraces (1, "port.selrecord : LACK OF MEMORY\n", selector, channel);
}

/*
 * Do a wakeup when a selectable event occurs.
 * L'ensemble des threads en attente sur cette socket sont reveillés
 * 
 */
void selwakeup(void *channel) {
  struct threadList* t_list = 0;
  struct selectLock* p_lock = 0;
  unsigned long selectorId;

  do {
	/* */
	t_list = (struct threadList*) getElement (socket_thread_list, (unsigned int)channel);
	if (t_list == NET_NULL) {
/* 	  MhwTraces (1, "selwakeup : NULL Thread list <list:0x%x / channel:0x%x>\n", socket_thread_list, channel); */
	  break;
	}
	selectorId = t_list->selectorId;
	t_list->selectorId = 0; /* disparaitra après les tests */
	p_lock = (struct selectLock*) getData (thread_lock_list, (unsigned int)selectorId);
	NetFree (t_list);

#ifdef DBG_SELECT
	MhwTraces (1, "selwakeup  <thread ID 0x%8x> channel : 0x%8x\n", selectorId, channel);
#endif
	if (p_lock == NET_NULL) {
	  /* ce cas arrive dans le cas ou le select se termine sans attente après le selscan.
		 la cause peut être expiration du timeout, erreur, ...
		 ce bloc remplace et joue le rôle de l'ancienne fonction : clear_selinfo_list qui n'existe plus
		 ancien commentaire de cette fonction (clear_selinfo_list): 
		 Remove the references to the thread from all of the objects we were polling.
	  */
	  continue;
	}
	SendEvent ((void *)p_lock->selwait);
  } while (1);
}

/*  static void selectinit(void *); */
/*  SYSINIT(select, SI_SUB_LOCK, SI_ORDER_FIRST, selectinit, NET_NULL) */

/*  static void */
int selectinit(void *dummy) {
  thread_lock_list = createHashTable (101);
  if (thread_lock_list == NET_NULL) {
	MhwTraces(0, "selectinit : lack of memory => createHashTable\n");
	return -1;
  }
  socket_thread_list = createHashTable (101);
  if (socket_thread_list == NET_NULL) {
	removeList (thread_lock_list);
	MhwTraces(0, "selectinit : lack of memory => createHashTable\n");
	return -1;
  }
  return 0;
}

void selectEnd(void) {
  if (thread_lock_list)   {removeList (thread_lock_list);   thread_lock_list = NET_NULL; }
  if (socket_thread_list) {removeList (socket_thread_list); socket_thread_list = NET_NULL; }
}

int createThreadLock(struct selectLock* plock) {
  plock->selwait = net_sem_create (0);
  if (plock->selwait == -1) {/* error case */
	plock->selwait = 0;
	return -1;
  }
#ifdef DBG_SELECT
	MhwTraces (1, "createThreadLock => [th id : 0x%x]\n", plock->selectorId);
#endif
  return 0;
}

int deleteThreadLock(struct selectLock* plock) {
/* 	MhwTraces (1, "deleteThreadLock => [th id : 0x%x / lock:%x]\n", plock->selectorId, (unsigned long)plock); */
#ifdef DBG_SELECT
	MhwTraces (1, "deleteThreadLock => [th id : 0x%x / lock:%x]\n", plock->selectorId, (unsigned long)plock);
#endif
	if (plock->selwait) { net_sem_destroy (plock->selwait); plock->selwait = 0; }
  return 0;
}

/* utilitaire */
/* ========== */
/*
 * Check that a proposed value to load into the .it_value or
 * .it_interval part of an interval timer is acceptable, and
 * fix it to have at least minimal value (i.e. if it is less
 * than the resolution of the clock, round it up.)
 */
int itimerfix(struct net_timeval *tv) {
	if (tv->tv_sec < 0 || tv->tv_sec > 100000000 ||
	    tv->tv_usec < 0 || tv->tv_usec >= 1000000)
		return (NET_EINVAL);
	if (tv->tv_sec == 0 && tv->tv_usec != 0 && tv->tv_usec < tick)
		tv->tv_usec = tick;
	return (0);
}

/*
 * Add and subtract routines for timevals.
 * N.B.: subtract routine doesn't deal with
 * results which are before the beginning,
 * it just gets very confused in this case.
 * Caveat emptor.
 */
void timevaladd(struct net_timeval *t1, struct net_timeval *t2) {
	t1->tv_sec += t2->tv_sec;
	t1->tv_usec += t2->tv_usec;
	timevalfix(t1);
}

void timevalfix(struct net_timeval *t1) {
	if (t1->tv_usec < 0) {
		t1->tv_sec--;
		t1->tv_usec += 1000000;
	}
	if (t1->tv_usec >= 1000000) {
		t1->tv_sec++;
		t1->tv_usec -= 1000000;
	}
}

void timevalsub(struct net_timeval *t1, struct net_timeval *t2) {
	t1->tv_sec -= t2->tv_sec;
	t1->tv_usec -= t2->tv_usec;
	timevalfix(t1);
}


void cleanAfterSelect(unsigned long thr, mhwfd_mask **ibits, mhwfd_mask **obits, int nfd) {
  int msk, i, fd;
  mhwfd_mask bits;
  struct net_file *fp;
  struct socket *so;

  for (msk = 0; msk < 3; msk++) {
	if (ibits[msk] == NET_NULL)
	  continue;
	for (i = 0; i < nfd; i += MHWNFDBITS) {
	  bits = ibits[msk][i/MHWNFDBITS];
	  /* ffs(int mask) not portable, mhwfd_mask is long */
	  for (fd = i; bits && fd < nfd; fd++, bits >>= 1) {
		if (!(bits & 1))
		  continue;
		if ((fp = getFile(fd)) == NET_NULL) {
		  continue;
		}
		so = (struct socket*)fp->f_data;
		if (so != NET_NULL) {
		  cleanChannel((void*)&(so->so_snd.sb_sel), thr);
		  cleanChannel((void*)&(so->so_rcv.sb_sel), thr);
		}
	  }
	}
  }
}

void cleanChannel(void *channel, unsigned long thr) {
  struct threadList* t_list = 0;
  unsigned long      selectorId;
  t_list = (struct threadList*) getUniqElement (socket_thread_list, (unsigned int)channel, thr);
  if (t_list) {		
	t_list->selectorId = 0;
	t_list->channel = 0;
	NetFree (t_list);
  }
}
#endif /* WIN32 */
