/*
 * Copyright (c) 1994, David Greenman
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice unmodified, this list of conditions, and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * $FreeBSD: src/sys/kern/tty_subr.c,v 1.32 1999/08/28 00:46:21 peter Exp $
 */

/*
 * clist support routines
 */

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetMemory.h>
#include <port/internal.h>
#include <util/util.h>
#include <port/MhwMath.h>
#include <mhwcore/net/ppp_defs.h>
#include <port/MhwDevice.h>
#include <port/os_dep.h>
#include <port/rt_api.h>

#include <mhwcore/net/ppp_defs.h>
#include <mhwsys/clist.h>

/*  static */ void clist_init (void *);
/*  SYSINIT(clist, SI_SUB_CLIST, SI_ORDER_FIRST, clist_init, NET_NULL) */

static struct cblock *cfreelist = 0;
int cfreecount = 0;
static int cslushcount;
static int ctotcount;

#ifndef INITIAL_CBLOCKS
#define	INITIAL_CBLOCKS /*  50 */ 10
#endif

static struct cblock *cblock_alloc (void);
static void cblock_free (struct cblock *cblockp);
static void cblock_alloc_cblocks (int number);
static void cblock_free_cblocks (int number);

int q_to_b(struct clist *clistp, char *dest, int amount);
void catq(struct clist *src_clistp, struct clist *dest_clistp);
void clist_destroy(void);

/*  #include "opt_ddb.h" */
/*  #ifdef DDB */
/*  #include <ddb/ddb.h> */

/*  DB_SHOW_COMMAND(cbstat, cbstat) */
/*  { */
/*  	int cbsize = CBSIZE; */

/*  	printf( */
/*  	"tot = %d (active = %d, free = %d (reserved = %d, slush = %d))\n", */
/*  	       ctotcount * cbsize, ctotcount * cbsize - cfreecount, cfreecount, */
/*  	       cfreecount - cslushcount * cbsize, cslushcount * cbsize); */
/*  } */
/*  #endif */ /* DDB */

#ifdef DBG_CLIST_ALLOCATION
#define DBG_CLIST(msg) MhwTraces msg
#else
#define DBG_CLIST(msg)
#endif
/*
 * returns cfreecount value
 */
int getcFreeCount () {
  return cfreecount;
}
/*
 * Called from netstartup module
 */
/*  static  */
void clist_init(void *dummy) {
	/*
	 * Allocate an initial base set of cblocks as a 'slush'.
	 * We allocate non-slush cblocks with each initial ttyopen() and
	 * deallocate them with each ttyclose().
	 * We should adjust the slush allocation.  This can't be done in
	 * the i/o routines because they are sometimes called from
	 * interrupt handlers when it may be unsafe to call NetMalloc().
	 */
  cblock_alloc_cblocks(cslushcount = INITIAL_CBLOCKS);
}

/*
 * Called from netstartup module
 */
void clist_destroy() {
  cblock_free_cblocks(INITIAL_CBLOCKS);
}

/*
 * Remove a cblock from the cfreelist queue and return a pointer
 * to it.
 */
static __inline struct cblock * cblock_alloc() {
	struct cblock *cblockp;

#ifdef DBG_CLIST_ALLOCATION
	unsigned long thread_id =  net_thread_id ();
#endif
	cblockp = cfreelist;
	if (cblockp == NET_NULL)
		net_panic("clist reservation botch");
	cfreelist = cblockp->c_next;
	cblockp->c_next = NET_NULL;
	cfreecount -= CBSIZE;
	DBG_CLIST ((0, "[TID:0x%08x]mhwcore.tty_subr.cblock_alloc: <fl=0x%08x> <b=0x%08x> <cfreecount=%d>", thread_id, cfreelist, cblockp, cfreecount));
#ifdef MHWMEMORY_CHECK
	if (MhwMemCheckMemory(0) != 0)
	  MhwTraces(1, "\n\nmhwcore.tty_subr.cblock_alloc :  corruption !!!!!\n");
#endif
	return (cblockp);
}

/*
 * Add a cblock to the cfreelist queue.
 */
static __inline void cblock_free(struct cblock *cblockp) {
#ifdef DBG_CLIST_ALLOCATION
	unsigned long thread_id =  net_thread_id ();
#endif
	if (net_isset(cblockp->c_quote, CBQSIZE * NET_NBBY - 1))
		net_bzero(cblockp->c_quote, sizeof cblockp->c_quote);
	cblockp->c_next = cfreelist;
	cfreelist = cblockp;
	cfreecount += CBSIZE;
	DBG_CLIST ((0, "[TID:0x%08x]mhwcore.tty_subr.cblock_free: <new fl=0x%08x> <old fl=0x%08x> <b=0x%08x> <cfreecount=%d>", thread_id, cfreelist, cblockp->c_next, cblockp, cfreecount));
#ifdef MHWMEMORY_CHECK
	if (MhwMemCheckMemory(0) != 0)
	  MhwTraces(1, "\n\nmhwcore.tty_subr.cblock_free :  corruption !!!!!\n");
#endif
}

/*
 * Allocate some cblocks for the cfreelist queue.
 */
static void cblock_alloc_cblocks(int number) {
	int i;
	struct cblock *cbp;

	for (i = 0; i < number; ++i) {
		cbp = NetMallocAlign(sizeof *cbp, /*  M_TTYS, */ M_NOWAIT, CBLOCK);
		if (cbp == NET_NULL) {
			MhwTraces (0, "mhwcore.tty_subr.cblock_alloc_cblocks: M_NOWAIT NetMalloc failed, trying M_WAITOK\n");
			cbp = NetMallocAlign(sizeof *cbp, /*  M_TTYS, */ M_WAITOK, CBLOCK);
			if (cbp == NET_NULL)
			  net_panic ("\nmhwcore.tty_subr.cblock_alloc_cblocks : LACK OF MEMORY\n");
		}
		/*
		 * Freed cblocks have zero quotes and garbage elsewhere.
		 * Set the may-have-quote bit to force zeroing the quotes.
		 */
		net_setbit(cbp->c_quote, CBQSIZE * NET_NBBY - 1);
		DBG_CLIST ((0, "mhwcore.tty_subr.cblock_alloc_cblocks : <new block = 0x%08x> <cfreecount=%d>", cbp, cfreecount));
		cblock_free(cbp);
	}
	ctotcount += number;
}

/*
 * Set the cblock allocation policy for a a clist.
 * Must be called in process context at spltty().
 */
void clist_alloc_cblocks(struct clist *clistp, int ccmax, int ccreserved) {
	int dcbr = 0;

	/*
	 * Allow for wasted space at the head.
	 */
	if (ccmax != 0)
		ccmax += CBSIZE - 1;
	if (ccreserved != 0)
		ccreserved += CBSIZE - 1;

	clistp->c_cbmax = roundup(ccmax, CBSIZE) / CBSIZE;
	dcbr = roundup(ccreserved, CBSIZE) / CBSIZE - clistp->c_cbreserved;
	if (dcbr >= 0)
		cblock_alloc_cblocks(dcbr);
	else {
		if (clistp->c_cbreserved + dcbr < clistp->c_cbcount)
			dcbr = clistp->c_cbcount - clistp->c_cbreserved;
		cblock_free_cblocks(-dcbr);
	}
	clistp->c_cbreserved += dcbr;
	DBG_CLIST ((0, "mhwcore.tty_subr.clist_alloc_cblocks : <clist=0x%08x / cbres=%d / cbcount=%d> <cfreecount=%d>\n", 
				clistp, clistp->c_cbreserved, clistp->c_cbcount, cfreecount));
}

/*
 * Free some cblocks from the cfreelist queue back to the
 * system malloc pool.
 */
static void cblock_free_cblocks(int number) {
	int i;
	struct cblock * cb;
	DBG_CLIST ((0, "mhwcore.tty_subr.cblock_free_cblocks : <count to free = %d> <cfreecount=%d>", number, cfreecount));
	for (i = 0; i < number; ++i) {
	  cb = cblock_alloc();
	  DBG_CLIST ((0, "mhwcore.tty_subr.cblock_free_cblocks %d : <block to free = 0x%08x> <cfreecount=%d>", i, cb, cfreecount));
	  NetFree(cb/*  , M_TTYS */);
	}
	ctotcount -= number;
	DBG_CLIST ((0, "mhwcore.tty_subr.cblock_free_cblocks : <ctotcount = %d> <cfreecount=%d>", ctotcount, cfreecount));
}

/*
 * Free the cblocks reserved for a clist.
 * Must be called at spltty().
 */
void clist_free_cblocks(struct clist *clistp) {
	if (clistp->c_cbcount != 0)
		net_panic("freeing active clist cblocks");
	cblock_free_cblocks(clistp->c_cbreserved);
	clistp->c_cbmax = 0;
	clistp->c_cbreserved = 0;
	DBG_CLIST ((0, "mhwcore.tty_subr.clist_free_cblocks : <clist= 0x%08x / cbcount= %d> <cfreecount=%d>", clistp, clistp->c_cbcount, cfreecount));
}

/*
 * Get a character from the head of a clist.
 */
int net_getc(struct clist *clistp) {
	int chr = -1;
	int s;
	struct cblock *cblockp;

	s = spltty();

	/* If there are characters in the list, get one */
	if (clistp->c_cc) {
		cblockp = (struct cblock *)((int)clistp->c_cf & ~CROUND);
		chr = (unsigned char)*clistp->c_cf;

		/*
		 * If this char is quoted, set the flag.
		 */
		if (net_isset(cblockp->c_quote, clistp->c_cf - (char *)cblockp->c_info))
			chr |= TTY_QUOTE;

		/*
		 * Advance to next character.
		 */
		clistp->c_cf++;
		clistp->c_cc--;
		/*
		 * If we have advanced the 'first' character pointer
		 * past the end of this cblock, advance to the next one.
		 * If there are no more characters, set the first and
		 * last pointers to NET_NULL. In either case, free the
		 * current cblock.
		 */
		DBG_CLIST ((0, "mhwcore.tty_subr.net_getc(free): <block:0x%08x> <IN CB:%d> <vide=%d> <cfreecount=%d>", cblockp, (clistp->c_cf >= (char *)(cblockp+1)), clistp->c_cc, cfreecount));
		if ((clistp->c_cf >= (char *)(cblockp+1)) || (clistp->c_cc == 0)) {
			if (clistp->c_cc > 0) {
				clistp->c_cf = cblockp->c_next->c_info;
			} else {
				clistp->c_cf = clistp->c_cl = NET_NULL;
			}
			DBG_CLIST ((0, "mhwcore.tty_subr.net_getc(free)-: <clist=0x%08x> <bloc count=%d> <cblock=0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
			cblock_free(cblockp);
			if (--clistp->c_cbcount >= clistp->c_cbreserved)
				++cslushcount;
			DBG_CLIST ((0, "mhwcore.tty_subr.net_getc(free)+: <clist=0x%08x> <bloc count=%d> <cblock=0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
		}
	}

	splx(s);
	return (chr);
}

/*
 * Copy 'amount' of chars, beginning at head of clist 'clistp' to
 * destination linear buffer 'dest'. Return number of characters
 * actually copied.
 */
int
q_to_b(clistp, dest, amount)
	struct clist *clistp;
	char *dest;
	int amount;
{
	struct cblock *cblockp;
	struct cblock *cblockn;
	char *dest_orig = dest;
	int numc;
	int s;

	s = spltty();

	while (clistp && amount && (clistp->c_cc > 0)) {
		cblockp = (struct cblock *)((int)clistp->c_cf & ~CROUND);
		cblockn = cblockp + 1; /* pointer arithmetic! */
		numc = min(amount, (char *)cblockn - clistp->c_cf);
		numc = min(numc, clistp->c_cc);
		net_memcpy(dest, clistp->c_cf, numc);
		amount -= numc;
		clistp->c_cf += numc;
		clistp->c_cc -= numc;
		dest += numc;
		/*
		 * If this cblock has been emptied, advance to the next
		 * one. If there are no more characters, set the first
		 * and last pointer to NET_NULL. In either case, free the
		 * current cblock.
		 */
		DBG_CLIST ((0, "mhwcore.tty_subr.q_to_b(free): <block:0x%08x> <IN CB:%d> <vide=%d> <cfreecount=%d>", cblockp, (clistp->c_cf >= (char *)(cblockn)), clistp->c_cc, cfreecount));
		if ((clistp->c_cf >= (char *)cblockn) || (clistp->c_cc == 0)) {
			if (clistp->c_cc > 0) {
				clistp->c_cf = cblockp->c_next->c_info;
			} else {
				clistp->c_cf = clistp->c_cl = NET_NULL;
			}
			DBG_CLIST ((0, "mhwcore.tty_subr.q_to_b(free)-:<clist=0x%08x> <block count=%d> <cblock=0x%08> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
			cblock_free(cblockp);
			if (--clistp->c_cbcount >= clistp->c_cbreserved)
				++cslushcount;
			DBG_CLIST ((0, "mhwcore.tty_subr.q_to_b(free)+:<clist=0x%08x> <block count=%d> <cblock=0x%08> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
		}
	}

	splx(s);
	return (dest - dest_orig);
}

/*
 * Flush 'amount' of chars, beginning at head of clist 'clistp'.
 */
void net_ndflush(struct clist *clistp, int amount) {
	struct cblock *cblockp;
	struct cblock *cblockn;
	int numc;
	int s;

	s = spltty();

	while (amount && (clistp->c_cc > 0)) {
		cblockp = (struct cblock *)((int)clistp->c_cf & ~CROUND);
		cblockn = cblockp + 1; /* pointer arithmetic! */
		numc = min(amount, (char *)cblockn - clistp->c_cf);
		numc = min(numc, clistp->c_cc);
		amount -= numc;
		clistp->c_cf += numc;
		clistp->c_cc -= numc;
		/*
		 * If this cblock has been emptied, advance to the next
		 * one. If there are no more characters, set the first
		 * and last pointer to NET_NULL. In either case, free the
		 * current cblock.
		 */
		DBG_CLIST ((0, "mhwcore.tty_subr.net_ndflush(free): <block:0x%08x> <IN CB:%d> <vide=%d> <cfreecount=%d>", cblockp, (clistp->c_cf >= (char *)(cblockn)), clistp->c_cc, cfreecount));
		if ((clistp->c_cf >= (char *)cblockn) || (clistp->c_cc == 0)) {
			if (clistp->c_cc > 0) {
				clistp->c_cf = cblockp->c_next->c_info;
			} else {
				clistp->c_cf = clistp->c_cl = NET_NULL;
			}
			DBG_CLIST ((0, "mhwcore.tty_subr.net_ndflush(free)-:<clist=0x%08x> <block count=%d> <cblock=0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
			cblock_free(cblockp);
			if (--clistp->c_cbcount >= clistp->c_cbreserved)
				++cslushcount;
			DBG_CLIST ((0, "mhwcore.tty_subr.net_ndflush(free)+:<clist=0x%08x> <block count=%d> <cblock=0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
		}
	}

	splx(s);
}

/*
 * Add a character to the end of a clist. Return -1 is no
 * more clists, or 0 for success.
 */
int net_putc(int chr, struct clist *clistp) {
	struct cblock *cblockp;
	int s;

#ifdef DBG_CLIST_ALLOCATION
	unsigned long thread_id =  net_thread_id ();
#endif

	s = spltty();

	DBG_CLIST ((1, "[TID:0x%08x]mhwcore.tty_subr.net_putc : START", thread_id));
	if (clistp->c_cl == NET_NULL) {
		if (clistp->c_cbreserved < 1) {
			splx(s);
			MhwTraces (0, "net_putc to a clist with no reserved cblocks\n");
			DBG_CLIST ((1, "[TID:0x%08x]mhwcore.tty_subr.net_putc : END KO", thread_id));
			return (-1);		/* nothing done */
		}
		cblockp = cblock_alloc();
		clistp->c_cbcount = 1;
		clistp->c_cf = clistp->c_cl = cblockp->c_info;
		clistp->c_cc = 0;
		DBG_CLIST ((0, "[TID:0x%08x]mhwcore.tty_subr.net_putc(alloc1):<clist=0x%08x> <cblock=0x%08x> <cfreecount=%d>", thread_id, clistp, cblockp, cfreecount));
	} else {
		cblockp = (struct cblock *)((int)clistp->c_cl & ~CROUND);
		if (((int)clistp->c_cl & CROUND) == 0) {
			struct cblock *prev = (cblockp - 1);

			if (clistp->c_cbcount >= clistp->c_cbreserved) {
				if (clistp->c_cbcount >= clistp->c_cbmax
				    || cslushcount <= 0) {
					splx(s);

					DBG_CLIST ((1, "[TID:0x%08x]mhwcore.tty_subr.net_putc : END KO", thread_id));
					return (-1);
				}
				--cslushcount;
			}
			DBG_CLIST ((0, "[TID:0x%08x]mhwcore.tty_subr.net_putc(alloc2)-:<clist=0x%08x> <block cnt=%d> <cfreecount=%d>", thread_id, clistp, clistp->c_cbcount, cfreecount));
			cblockp = cblock_alloc();
			clistp->c_cbcount++;
			DBG_CLIST ((0, "[TID:0x%08x]mhwcore.tty_subr.net_putc(alloc2)+:<clist=0x%08x> <block cnt=%d> <b=0x%08x> <cfreecount=%d>", thread_id, clistp, clistp->c_cbcount, cblockp, cfreecount));
			prev->c_next = cblockp;
			clistp->c_cl = cblockp->c_info;
		}
	}

	/*
	 * If this character is quoted, set the quote bit, if not, clear it.
	 */
	if (chr & TTY_QUOTE) {
		net_setbit(cblockp->c_quote, clistp->c_cl - (char *)cblockp->c_info);
		/*
		 * Use one of the spare quote bits to record that something
		 * may be quoted.
		 */
		net_setbit(cblockp->c_quote, CBQSIZE * NET_NBBY - 1);
	} else
		net_clrbit(cblockp->c_quote, clistp->c_cl - (char *)cblockp->c_info);

	*clistp->c_cl++ = chr;
	clistp->c_cc++;

	splx(s);
	DBG_CLIST ((1, "[TID:0x%08x]mhwcore.tty_subr.net_putc : END OK", thread_id));
	return (0);
}

/*
 * Copy data from linear buffer to clist chain. Return the
 * number of characters not copied.
 */
int b_to_q(char *src, int amount, struct clist *clistp) {
	struct cblock *cblockp;
	char *firstbyte, *lastbyte;
	unsigned char startmask, endmask;
	int startbit, endbit, num_between, numc;
	int s;

	/*
	 * Avoid allocating an initial cblock and then not using it.
	 * c_cc == 0 must imply c_cbount == 0.
	 */
	if (amount <= 0)
		return (amount);

	s = spltty();

	/*
	 * If there are no cblocks assigned to this clist yet,
	 * then get one.
	 */
	if (clistp->c_cl == NET_NULL) {
		if (clistp->c_cbreserved < 1) {
			splx(s);
			MhwTraces (0, "b_to_q to a clist with no reserved cblocks.\n");
			return (amount);	/* nothing done */
		}
		cblockp = cblock_alloc();

		DBG_CLIST ((0, "mhwcore.tty_subr.b_to_q(clistp->c_cbcount = 1)-:<clist=0x%08x> <block count=%d> <cfreecount=%d>", clistp, clistp->c_cbcount, cfreecount));
		clistp->c_cbcount = 1;
		DBG_CLIST ((0, "mhwcore.tty_subr.b_to_q(clistp->c_cbcount = 1)=:<clist=0x%08x> <block count=%d> <cfreecount=%d>", clistp, clistp->c_cbcount, cfreecount));

		clistp->c_cf = clistp->c_cl = cblockp->c_info;
		clistp->c_cc = 0;
		DBG_CLIST ((0, "mhwcore.tty_subr.b_to_q (alloc): <clist =0x%08x> <first =0x%08x> <last =0x%08x> <cblock =0x%08x> <cfreecount=%d>", clistp, clistp->c_cf, clistp->c_cl, cblockp, cfreecount));
	} else {
		cblockp = (struct cblock *)((int)clistp->c_cl & ~CROUND);
	}

	while (amount) {
		/*
		 * Get another cblock if needed.
		 */
		if (((int)clistp->c_cl & CROUND) == 0) {
			struct cblock *prev = cblockp - 1;

			if (clistp->c_cbcount >= clistp->c_cbreserved) {
				if (clistp->c_cbcount >= clistp->c_cbmax
				    || cslushcount <= 0) {
					splx(s);
					return (amount);
				}
				--cslushcount;
			}

			DBG_CLIST ((0, "mhwcore.tty_subr.b_to_q(alloc)-:<clist=0x%08x> <block count=%d> <cfreecount=%d>", clistp, clistp->c_cbcount, cfreecount));
			cblockp = cblock_alloc();
			clistp->c_cbcount++;
			DBG_CLIST ((0, "mhwcore.tty_subr.b_to_q(alloc)+:<clist=0x%08x> <block count=%d> <cblock=0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));

			prev->c_next = cblockp;
			clistp->c_cl = cblockp->c_info;
			DBG_CLIST ((0, "mhwcore.tty_subr.b_to_q (alloc): <clist =0x%08x> <first =0x%08x> <last =0x%08x> <cblock =0x%08x> <cfreecount=%d>", clistp, clistp->c_cf, clistp->c_cl, cblockp, cfreecount));
		}

		/*
		 * Copy a chunk of the linear buffer up to the end
		 * of this cblock.
		 */
		numc = min(amount, (char *)(cblockp + 1) - clistp->c_cl);
		net_memcpy(clistp->c_cl, src, numc);

		/*
		 * Clear quote bits if they aren't known to be clear.
		 * The following could probably be made into a seperate
		 * "bitzero()" routine, but why bother?
		 */
		if (net_isset(cblockp->c_quote, CBQSIZE * NET_NBBY - 1)) {
			startbit = clistp->c_cl - (char *)cblockp->c_info;
			endbit = startbit + numc - 1;

			firstbyte = (unsigned char *)cblockp->c_quote + (startbit / NET_NBBY);
			lastbyte = (unsigned char *)cblockp->c_quote + (endbit / NET_NBBY);

			/*
			 * Calculate mask of bits to preserve in first and
			 * last bytes.
			 */
			startmask = NET_NBBY - (startbit % NET_NBBY);
			startmask = 0xff >> startmask;
			endmask = (endbit % NET_NBBY);
			endmask = 0xff << (endmask + 1);

			if (firstbyte != lastbyte) {
				*firstbyte &= startmask;
				*lastbyte &= endmask;

				num_between = lastbyte - firstbyte - 1;
				if (num_between)
					net_bzero(firstbyte + 1, num_between);
			} else {
				*firstbyte &= (startmask | endmask);
			}
		}

		/*
		 * ...and update pointer for the next chunk.
		 */
		src += numc;
		clistp->c_cl += numc;
		clistp->c_cc += numc;
		amount -= numc;
		/*
		 * If we go through the loop again, it's always
		 * for data in the next cblock, so by adding one (cblock),
		 * (which makes the pointer 1 beyond the end of this
		 * cblock) we prepare for the assignment of 'prev'
		 * above.
		 */
		cblockp += 1;

	}

	splx(s);
	return (amount);
}

/*
 * Get the next character in the clist. Store it at dst. Don't
 * advance any clist pointers, but return a pointer to the next
 * character position.
 */
char *net_nextc(struct clist *clistp, char *cp, int *dst) {
	struct cblock *cblockp;

	++cp;
	/*
	 * See if the next character is beyond the end of
	 * the clist.
	 */
	if (clistp->c_cc && (cp != clistp->c_cl)) {
		/*
		 * If the next character is beyond the end of this
		 * cblock, advance to the next cblock.
		 */
		if (((int)cp & CROUND) == 0)
			cp = ((struct cblock *)cp - 1)->c_next->c_info;
		cblockp = (struct cblock *)((int)cp & ~CROUND);

		/*
		 * Get the character. Set the quote flag if this character
		 * is quoted.
		 */
		*dst = (unsigned char)*cp | (net_isset(cblockp->c_quote, cp - (char *)cblockp->c_info) ? TTY_QUOTE : 0);

		return (cp);
	}

	return (NET_NULL);
}

/*
 * "Unput" a character from a clist.
 */
int net_unputc(struct clist *clistp) {
	struct cblock *cblockp = 0, *cbp = 0;
	int s;
	int chr = -1;


	s = spltty();

	if (clistp->c_cc) {
		--clistp->c_cc;
		--clistp->c_cl;

		chr = (unsigned char)*clistp->c_cl;

		cblockp = (struct cblock *)((int)clistp->c_cl & ~CROUND);

		/*
		 * Set quote flag if this character was quoted.
		 */
		if (net_isset(cblockp->c_quote, (unsigned char *)clistp->c_cl - cblockp->c_info))
			chr |= TTY_QUOTE;

		/*
		 * If all of the characters have been unput in this
		 * cblock, then find the previous one and free this
		 * one.
		 */
		DBG_CLIST ((0, "mhwcore.tty_subr.net_unputc(free): <block:0x%08x> (<IN CB:%d> && <vide=%d>) <cfreecount=%d>", cblockp, (clistp->c_cl <= (char *)cblockp->c_info), clistp->c_cc, cfreecount));
		if (clistp->c_cc && (clistp->c_cl <= (char *)cblockp->c_info)) {
			cbp = (struct cblock *)((int)clistp->c_cf & ~CROUND);

			while (cbp->c_next != cblockp)
				cbp = cbp->c_next;

			/*
			 * When the previous cblock is at the end, the 'last'
			 * pointer always points (invalidly) one past.
			 */
			clistp->c_cl = (char *)(cbp+1);
			DBG_CLIST ((0, "mhwcore.tty_subr.net_unputc (free)+: <clist =0x%08x> <first =0x%08x> <last =0x%08x> <cblock =0x%08x> <cfreecount=%d>", clistp, clistp->c_cf, clistp->c_cl, cblockp, cfreecount));
			cblock_free(cblockp);
			if (--clistp->c_cbcount >= clistp->c_cbreserved)
				++cslushcount;
			DBG_CLIST ((0, "mhwcore.tty_subr.net_unputc (free)-: <clist =0x%08x> <block count=%d> <cblock =0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
			cbp->c_next = NET_NULL;
		}
	}

	/*
	 * If there are no more characters on the list, then
	 * free the last cblock.
	 */
	DBG_CLIST ((0, "mhwcore.tty_subr.net_unputc(free): <last block:0x%08x> <vide=%d> <cfreecount=%d>", clistp->c_cl, clistp->c_cc, cfreecount));
	if ((clistp->c_cc == 0) && clistp->c_cl) {
		cblockp = (struct cblock *)((int)clistp->c_cl & ~CROUND);
		DBG_CLIST ((0, "mhwcore.tty_subr.net_unputc (free)-: <clist =0x%08x> <block count=%d> <cblock =0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
		cblock_free(cblockp);
		if (--clistp->c_cbcount >= clistp->c_cbreserved)
			++cslushcount;
		DBG_CLIST ((0, "mhwcore.tty_subr.net_unputc (free)+: <clist =0x%08x> <block count=%d> <cblock =0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
		clistp->c_cf = clistp->c_cl = NET_NULL;
	}

	splx(s);
	return (chr);
}

/*
 * Move characters in source clist to destination clist,
 * preserving quote bits.
 */
void catq(struct clist *src_clistp, struct clist *dest_clistp) {
	int chr, s;

	s = spltty();
	/*
	 * If the destination clist is empty (has no cblocks atttached),
	 * and there are no possible complications with the resource counters,
	 * then we simply assign the current clist to the destination.
	 */
	if (!dest_clistp->c_cf
	    && src_clistp->c_cbcount <= src_clistp->c_cbmax
	    && src_clistp->c_cbcount <= dest_clistp->c_cbmax) {
		dest_clistp->c_cf = src_clistp->c_cf;
		dest_clistp->c_cl = src_clistp->c_cl;
		src_clistp->c_cf = src_clistp->c_cl = NET_NULL;

		dest_clistp->c_cc = src_clistp->c_cc;
		src_clistp->c_cc = 0;
		dest_clistp->c_cbcount = src_clistp->c_cbcount;
		src_clistp->c_cbcount = 0;

		splx(s);
		return;
	}

	splx(s);

	/*
	 * XXX  This should probably be optimized to more than one
	 * character at a time.
	 */
	while ((chr = net_getc(src_clistp)) != -1)
		net_putc(chr, dest_clistp);
}



int dev_out(struct MhwSerialDev *t);

/*
 * envoyer les données contenus dans clistp sur le réseau physique ("amount" caractères)
 */
int dev_out(struct MhwSerialDev *t) {
  int desc = t->t_dev;
  struct clist *clistp = &t->t_outq;
  int amount = t->t_outq.c_cc;
  struct cblock *cblockp;
  struct cblock *cblockn;
  int s, numc, cnt = 0, i;

  s = spltty();

  while (clistp && amount && (clistp->c_cc > 0)) {
	cblockp = (struct cblock *)((int)clistp->c_cf & ~CROUND);
	cblockn = cblockp + 1; /* pointer arithmetic! */
	numc = min(amount, (char *)cblockn - clistp->c_cf);
	numc = min(numc, clistp->c_cc);
	DBG_CLIST ((0, "mhwcore.tty_subr.dev_out: <clist:0x%08x> <block:0x%08x> <amount=%d> <c_cc=%d> <cfreecount=%d>", clistp, cblockp, amount, clistp->c_cc, cfreecount));
#ifdef DBG_PPP_IO
	MhwTraces (1, "\n device write <thread name : %s>\n", GET_THREAD_NAME(net_thread_id ()));
#endif
	i = do_write (desc, clistp->c_cf, numc);
	if (i < 0) {
#ifdef DBG_THREAD_NAME
	  MhwTraces (1, "\n device write error <error:%d/%s>\n", i, GET_THREAD_NAME(net_thread_id ()));
#endif
	  splx(s);
	  return i;
	}
#ifdef RW_DUMP
	DUMP_IO(clistp->c_cf, numc, "device OUT : ");
#endif
	amount -= i;
	clistp->c_cf += i;
	clistp->c_cc -= i;
	cnt += i;
	/*
	 * If this cblock has been emptied, advance to the next
	 * one. If there are no more characters, set the first
	 * and last pointer to NET_NULL. In either case, free the
	 * current cblock.
	 */
	DBG_CLIST ((0, "mhwcore.tty_subr.dev_out(free): <block:0x%08x> <IN CB:%d> <vide=%d> <cfreecount=%d>", cblockp, (clistp->c_cf >= (char *)(cblockn)), clistp->c_cc, cfreecount));
	if ((clistp->c_cf >= (char *)cblockn) || (clistp->c_cc == 0)) {
	  if (clistp->c_cc > 0) {
		clistp->c_cf = cblockp->c_next->c_info;
	  } else {
		clistp->c_cf = clistp->c_cl = NET_NULL;
	  }
	  DBG_CLIST ((0, "mhwcore.tty_subr.dev_out (free)-:<clist =0x%08x> <block count=%d> <cblock =0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
	  cblock_free(cblockp);
	  if (--clistp->c_cbcount >= clistp->c_cbreserved)
		++cslushcount;
	  DBG_CLIST ((0, "mhwcore.tty_subr.dev_out (free)+: <clist =0x%08x> <block count=%d> <cblock =0x%08x> <cfreecount=%d>", clistp, clistp->c_cbcount, cblockp, cfreecount));
	}
  }
  splx(s);
  return (cnt);
}
