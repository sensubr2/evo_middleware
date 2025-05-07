/*-
 * Copyright (c) 1992, 1993
 *      The Regents of the University of California.  All rights reserved.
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
 *      This product includes software developed by the University of
 *      California, Berkeley and its contributors.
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
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */
/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Treck qsort "C" library function
 *
 * Filename: trqsort.c
 * Author: Emmanuel
 * Date Created: 02/23/1999
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:42  $
 * Version:  $Revision:   1.3  $
 *
 */ 

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"



static char TM_FAR * med3( char TM_FAR * a,
                           char TM_FAR * b,
                           char TM_FAR * c,
                           ttCmpFuncPtr  cmpFuncPtr );

static void swapfunc( char TM_FAR * a, 
                      char TM_FAR * b, 
                      unsigned int  n, 
                      int           swaptype );

#define min(a, b)       ((a) < (b) ? a : b)

/*
 * Qsort routine from Bentley & McIlroy's "Engineering a Sort Function".
 */

#define SWAPINIT(a, es) \
    swaptype=(int)(((tt32Bit)(a)) % sizeof(ttS32Bit)||\
                es % sizeof(ttS32Bit) ? 2 : es == sizeof(ttS32Bit)? 0 : 1);

#define swap(a, b)                                          \
{                                                           \
    if (swaptype == 0)                                      \
    {                                                       \
        swapTempLong = *(ttS32Bit TM_FAR *)(a);             \
        *(ttS32Bit TM_FAR *)(a) = *(ttS32Bit TM_FAR *)(b);  \
        *(ttS32Bit TM_FAR *)(b) = swapTempLong;             \
    }                                                       \
    else                                                    \
    {                                                       \
        swapfunc(a, b, es, swaptype);                       \
    }                                                       \
}

#define vecswap(a, b, n, r)        if ((r) > 0) swapfunc(a, b, n, swaptype)

static char TM_FAR *
med3 ( char TM_FAR * a,
       char TM_FAR * b,
       char TM_FAR * c,
       ttCmpFuncPtr  cmpFuncPtr )
{
    return (*cmpFuncPtr)(a, b) < 0 ?
           ((*cmpFuncPtr)(b, c) < 0 ? b : ((*cmpFuncPtr)(a, c) < 0 ? c : a ))
          :((*cmpFuncPtr)(b, c) > 0 ? b : ((*cmpFuncPtr)(a, c) < 0 ? a : c ));
}

static void
swapfunc ( char TM_FAR * a, char TM_FAR * b, unsigned int n, int swaptype )
{
    register char TM_FAR *     pa;
    register char TM_FAR *     pb;
    register ttS32Bit TM_FAR * pal;
    register ttS32Bit TM_FAR * pbl;
             ttS32Bit          i;
             ttS32Bit          tl;
             char              tc;

    if (swaptype <= 1)
    {
        pal = (ttS32Bit TM_FAR *)a;
        pbl = (ttS32Bit TM_FAR *)b;
        i = (ttS32Bit)(n / sizeof (ttS32Bit));
        do
        {
            tl = *pal;
            *pal++ = *pbl;
            *pbl++ = tl;
        } while (--i > 0);
    }
    else
    {
        pa = (char TM_FAR *)a;
        pb = (char TM_FAR *)b;
        i = (ttS32Bit)(n / sizeof (char));
        do
        {
            tc = *pa;
            *pa++ = *pb;
            *pb++ = tc;
        } while (--i > 0);
    }
}

void tfQSort ( void TM_FAR * a,
               unsigned int  n,
               unsigned int  es,
               ttCmpFuncPtr  cmpFuncPtr )
{
    char TM_FAR *pa;
    char TM_FAR *pb;
    char TM_FAR *pc;
    char TM_FAR *pd;
    char TM_FAR *pl;
    char TM_FAR *pm;
    char TM_FAR *pn;
    ttS32Bit    swapTempLong;
    int         d;
    int         r;
    int         swaptype;
    int         swap_cnt;

    if ( (a != (void TM_FAR *)0) && (cmpFuncPtr != (ttCmpFuncPtr)0) )
    {
loop:
        SWAPINIT(a, es);
        swap_cnt = 0;
        if (n < 7)
        {
            for ( pm = (char TM_FAR *)a + es; pm < (char TM_FAR *)a + n * es;
                  pm += es )
            {
                for (pl = pm;    pl > (char TM_FAR *)a
                              && (*cmpFuncPtr)(pl - es, pl) > 0;
                     pl -= es)
                {
                    swap(pl, pl - es);
                }
            }
            goto qsortExit; /* return */
        }
        pm = (char TM_FAR *)a + (n / 2) * es;
        if (n > 7)
        {
/* JNS/8-2-99 BUGFIX 411 */                
            pl = (char TM_FAR *) a;
            pn = (char TM_FAR *)a + (n - 1) * es;
            if (n > 40)
            {
                d = (int)((n / 8) * es);
                pl = med3(pl, pl + d, pl + 2 * d, cmpFuncPtr);
                pm = med3(pm - d, pm, pm + d, cmpFuncPtr);
                pn = med3(pn - 2 * d, pn - d, pn, cmpFuncPtr);
            }
            pm = med3(pl, pm, pn, cmpFuncPtr);
        }
/* JNS/8-2-99 BUGFIX 411 */        
        swap((char TM_FAR *) a, pm);
        pa = pb = (char TM_FAR *)a + es;

        pc = pd = (char TM_FAR *)a + (n - 1) * es;
        for (;;)
        {
            while (pb <= pc && (r = (*cmpFuncPtr)(pb, a)) <= 0)
            {
                if (r == 0)
                {
                    swap_cnt = 1;
                    swap(pa, pb);
                    pa += es;
                }
                pb += es;
            }
            while (pb <= pc && (r = (*cmpFuncPtr)(pc, a)) >= 0)
            {
                if (r == 0)
                {
                    swap_cnt = 1;
                    swap(pc, pd);
                    pd -= es;
                }
                pc -= es;
            }
            if (pb > pc)
            {
                break;
            }
            swap(pb, pc);
            swap_cnt = 1;
            pb += es;
            pc -= es;
        }
        if (swap_cnt == 0)
        {  /* Switch to insertion sort */
            for ( pm = (char TM_FAR *)a + es; pm < (char TM_FAR *)a + n * es;
                  pm += es)
            {
                for (pl = pm;    pl > (char TM_FAR *)a
                              && (*cmpFuncPtr)(pl - es, pl) > 0;
                     pl -= es)
                {
                    swap(pl, pl - es);
                }
            }
            goto qsortExit; /* return */
        }

        pn = (char TM_FAR *)a + n * es;
        r = min((int)(pa - (char TM_FAR *)a), (int)(pb - pa));
/* JNS/8-2-99 BUGFIX 411 */                
        vecswap((char TM_FAR *) a, (char TM_FAR *)(pb - (char TM_FAR *)r),\
                                                               (unsigned)r, r);
        r = min((int)(pd - pc), (int)(pn - pd - (int)es));
        vecswap(pb, pn - r, (unsigned)r, r);
        r = (int)(pb - pa);
        if (r > (int)es)
        {
            tfQSort(a, (unsigned)r / es, es, cmpFuncPtr);
        }
        r = (int)(pd - pc);
        if (r > (int)es)
        {
        /* Iterate rather than recurse to save stack space */
            a = pn - r;
            n = (unsigned)r / es;
            goto loop;
        }
    }
qsortExit:
    return;
}
