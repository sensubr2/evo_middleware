/*****************************************************************************
 *
 * Copyright (C) 2008-2009, 2010, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 * Confidential information of Monotype Imaging Inc.
 *
 * tsintmem.c
 *
 * Note: This source file was adapted from the fs_bestfit.c file of iType. 
 *  
 *  The following substitutions were made to change the typedefs from those
 *  of iType to those of WTLE:
 *
 *          original                new
 *          --------                ------------
 *          FS_VOID                 void
 *          FS_BYTE                 TsByte
 *          FS_LONG                 TsInt32, TsResult
 *          FS_ULONG                TsUInt32, TsResult
 *          FS_STATE                TsMemMgr
 *
 *          SYS_MEMSET              TS_MEMSET
 *          SYS_MEMMOVE             TS_MEMMOVE
 *          SYS_MEMCPY              TS_MEMCPY
 *          SYS_MALLOC              TS_MALLOC
 *          SYS_FREE                TS_FREE
 *
 *          FS_PRINTF               TS_PRINTF
 *
 *          SUCCESS                 TS_OK
 *          ERR_MALLOC_FAIL         TS_ERR_MALLOC_FAIL
 *          ERR_*                   <new TS_err macros>
 *
 *          _heap                   _tsheap
 *          _block                  tsblock
 *
 *          These would be an issue if multiprocess were enabled in iType and
 *          internal memory in WTLE.
 *
 *          MP_memOFF               TSMP_memOFF
 *          MP_OFF                  TSMP_OFF
 *          MPsp_OFF                TSMPsp_OFF
 *          MPgs_OFF                TSMPgs_OFF
 *          MP_memPTR               TSMP_memPTR
 *          MP_PTR                  TSMP_PTR
 *          MPsp_PTR                TSMPsp_PTR
 *          MPgs_PTR                TSMPgs_PTR
 
 ***************************************************************************/



/******************************************************************************
 *
 * a size segregated (ie: multiple free list) dynamic memory sub-allocator
 * uses boundary tags for search-less combining of free blocks (Knuth)
 * uses bitarrays for seach-less finding of best-fit small blocks (Paul)
 * larger blocks are grouped by size and selected using FIFO first fit
 *
 * swp 7/21/08
 */

#include "tsbase.h"
#include "tsintmem.h"
#include "pvmem.h"



#ifdef TS_INT_MEM

/* define to check the heap at EVERY __malloc,__free,__realloc */
/* good for finding a problem but  V E R Y  S L O W . */
#undef HEAP_DBG

#ifdef TS_NEED_MSB8
/* the most significant bit in a byte ... bit 0 is the msb */
/* this is different from convention, but is useful here. */
static TS_CONST char msb8[] =
{
    8, 7, 6, 6, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
#endif /* TS_NEED_MSB8 */


/* with the same bit ordering as in  msb8[] */
/* gte[n] is a mask with bits set at or right of bit n */
static TS_CONST TsUInt32 gte_mask[] =
{
    0xFFFFFFFF, 0x7FFFFFFF, 0x3FFFFFFF, 0x1FFFFFFF,
    0x0FFFFFFF, 0x07FFFFFF, 0x03FFFFFF, 0x01FFFFFF,
    0x00FFFFFF, 0x007FFFFF, 0x003FFFFF, 0x001FFFFF,
    0x000FFFFF, 0x0007FFFF, 0x0003FFFF, 0x0001FFFF,
    0x0000FFFF, 0x00007FFF, 0x00003FFF, 0x00001FFF,
    0x00000FFF, 0x000007FF, 0x000003FF, 0x000001FF,
    0x000000FF, 0x0000007F, 0x0000003F, 0x0000001F,
    0x0000000F, 0x00000007, 0x00000003, 0x00000001,
    0x00000000  /* yes, this is not an error. gte_mask[32]==0 */
};

/* with the same bit ordering as in  msb8[] */
/* eq[n] is a mask with bits set at bit n */
static TS_CONST TsUInt32 eq_mask[] =
{
    0x80000000, 0x40000000, 0x20000000, 0x10000000,
    0x08000000, 0x04000000, 0x02000000, 0x01000000,
    0x00800000, 0x00400000, 0x00200000, 0x00100000,
    0x00080000, 0x00040000, 0x00020000, 0x00010000,
    0x00008000, 0x00004000, 0x00002000, 0x00001000,
    0x00000800, 0x00000400, 0x00000200, 0x00000100,
    0x00000080, 0x00000040, 0x00000020, 0x00000010,
    0x00000008, 0x00000004, 0x00000002, 0x00000001,
};

#ifdef HEAP_DBG
#define check_user_ptr(sp,user) check_ptr(sp,TS_USER_TO_LP(user))
#define check_block(sp,user) check_ptr(sp,TS_BLOCK_TO_LP(user))
#endif

/* count the leading zero's in a 32 bit integer x */
/* an assembly routine for Pentium Pro's under MS Visual C */
#if defined(_MSC_VER) && defined(_M_IX86) && _M_IX86 >= 600
/*lint -e533 */ /* tell Lint not to complain that the function should return a value */
int __fastcall tsclz(unsigned int x)
{
    TS_UNUSED_PARAMETER(x);     /* MJT -- fix warning */
    __asm
    {
        bsr ecx,ecx
        mov eax,31
        sub eax,ecx
    }
}
/*lint +e533 */ /* turn lint warning back on */
#endif

/**********************************************************************/
/************* debugging stuff ****************************************/
/**********************************************************************/
#ifdef HEAP_DBG

static void ts_dump_heap(TsMemMgr *sp)
{
    _tsheap *heap = &sp->heap;
    tsblock *first = TSMPsp_PTR(tsblock,heap->first_block);
    tsblock *last = TSMPsp_PTR(tsblock,heap->last_block);
    tsblock *blk = first;
    TsUInt32 *p,num;

    TS_PRINTF(("\ndump_heap - from the beginning\n"));

    blk = TS_LP_TO_BLOCK(2+TS_BLOCK_TO_LP(first));
    do
    {
        p = TS_BLOCK_TO_LP(blk);
        num = p[0] & ~BLOCK_IN_USE;
        TS_PRINTF(("%p\n",(void *)blk));
        TS_PRINTF(("    %8lu\n",p[0]));  
        if (num < 2 || TS_LP_TO_BLOCK(p+num-1) > last)
        {
            TS_PRINTF(("** bad <num> field\n"));
            break;
        }

#if USE_DEAD_SPACE
        /* dead fields only meaningful for real,IN-USE blocks */
        if (num > 2 && (p[0] & BLOCK_IN_USE))
        {
            TS_PRINTF(("    %08lx\n",p[1]));  
            TS_PRINTF(("    %08lx\n",p[num-2]));  
        }
#endif
        TS_PRINTF(("    %8lu\n",p[num-1]));  
        blk = TS_LP_TO_BLOCK(p+num);
    } while (blk < last);

    TS_PRINTF(("\ndump_heap -- from the last\n"));
    p = TS_BLOCK_TO_LP(last);
    num = p[-1] & ~BLOCK_IN_USE;
    blk = TS_LP_TO_BLOCK(p-num);

    do
    {
        p = TS_BLOCK_TO_LP(blk);
        num = p[0] & ~BLOCK_IN_USE;
        TS_PRINTF(("%p\n",(void *)blk));
        TS_PRINTF(("    %8lu\n",p[0]));  
#if USE_DEAD_SPACE
        /* dead fields only meaningful for IN-USE blocks */
        if (num > 2 && (p[0] & BLOCK_IN_USE))
        {
            TS_PRINTF(("    %08lx\n",p[1]));  
        }
#endif
        if (num < 2 || TS_LP_TO_BLOCK(p+num-1) > last)
        {
            TS_PRINTF(("** bad <num> field\n"));
            break;
        }

#if USE_DEAD_SPACE
        /* dead fields only meaningful for IN-USE blocks */
        if (num > 2 && (p[0] & BLOCK_IN_USE))
        {
            TS_PRINTF(("    %08lx\n",p[num-2]));  
        }
#endif
        TS_PRINTF(("    %8lu\n",p[num-1])); 

        num = p[-1] & ~BLOCK_IN_USE;
        blk = TS_LP_TO_BLOCK(p-num);
        if (num < 2 || blk < first)
        {
            TS_PRINTF(("** bad <prev_num> %lu\n",num));
            break;
        }
    } while (blk > first);

}

/**********************************************************************/
/* p is supposed to be a pointer to a heap block (either free or in_use) */
static TsResult check_ptr2(TsMemMgr *sp, TsUInt32 *p)
{
    _tsheap *heap = &sp->heap;
    tsblock *first = TSMPsp_PTR(tsblock,heap->first_block);
    tsblock *last = TSMPsp_PTR(tsblock,heap->last_block);
    TsUInt32 *q,num;
    tsblock *blk;
    TsUInt32 min = TS_MIN_BLOCK_SIZE;

    blk = TS_LP_TO_BLOCK(p);

    /* all our addresses are on a "nice" boundary */
    if ((TsUInt32 )p & GRANULARITY)
        return sp->error = TS_ERR_BLOCK_GRANULARITY;

    /* ? is start of the block in heap->mem */
    if (blk <= first)
        return sp->error = TS_ERR_BLOCK_BEFORE_FIRST;
    if (blk >= last)
        return sp->error = TS_ERR_BLOCK_AFTER_LAST;

    num = p[0] & ~BLOCK_IN_USE;
    if (num < min || num > heap->heapsize)
        return sp->error = TS_ERR_BLOCK_SIZE;

    /* ? is end of the block in heap->mem */
    q = p + num - 1;
    blk = TS_LP_TO_BLOCK(q);
    if (blk >= last)
        return sp->error = TS_ERR_BLOCK_AFTER_LAST;

    /* ? is the block damaged */
    /* DEAD bits are only set for IN-USE blocks */
#if USE_DEAD_SPACE
    if ((p[0] & BLOCK_IN_USE) && (p[1] != DEAD || p[num-2] != DEAD))
        return sp->error = TS_ERR_BLOCK_DAMAGED;
#endif
    /* but this should be true for any block */
    if (p[0] != p[num-1])
        return sp->error = TS_ERR_BLOCK_DAMAGED;

    return sp->error = TS_OK;
}

/**********************************************************************/

static TsResult check_ptr(TsMemMgr *sp, TsUInt32 *p)
{
    TsResult err = check_ptr2(sp,p);
    if (err)
    {
        TS_PRINTF(("** check_ptr: %p %ld\n",(void *)p,err));
        ts_dump_heap(sp);
        err=err;    /* set breakpoint here */
    }
    return err;
}

/**********************************************************************/

static int check_heap(TsMemMgr *sp)
{
    _tsheap *heap = &sp->heap;
    int ok = TRUE;
    int i,row,col;
    int a,b,c;
    TsUInt32 num;
    tsblock *head,*tail;

    if (heap->last_split_block)
    {
        num = TSMPsp_PTR(tsblock,heap->last_split_block)->num;
        num &= ~BLOCK_IN_USE;
        if (num < TS_MIN_BLOCK_SIZE || num > heap->heapsize)
        {
            TS_PRINTF(("*** bad size in  last_split_block %lu\n",num));
            ok = FALSE;
        }
    }

    /* small_bits */
    for (i=0; i<NUM_SMALL_LISTS; i++)
    {
        row = i >> 5;
        col = i & 31;
        a = heap->small_lists[i] != 0;
        b = (heap->small_bit_rows & eq_mask[row]) != 0;
        c = (heap->small_bits[row] & eq_mask[col]) != 0;

        if (a != c || (a && !b))
        {
            TS_PRINTF(("*** bits for small slot %d bad\n",i));
            ok = FALSE;
        }
    }

    /* large_bits */
    for (i=0; i<NUM_LARGE_LISTS; i++)
    {
        a = heap->large_lists[i] != 0;
        b = (heap->large_bits & eq_mask[i]) != 0;
        if (a != b)
        {
            TS_PRINTF(("*** bits for large_slot %d bad\n",i));
            ok = FALSE;
        }
    }

    /* small_lists */
    for (i=0; i<NUM_SMALL_LISTS; i++)
    {
        head = tail = TSMPsp_PTR(tsblock,heap->small_lists[i]);
        if (tail)
        {
            check_block(sp,tail);
            if (sp->error)
            {
                TS_PRINTF(("*** check_ptr(%p) in small_lists[%d] is %lu\n",(void *)tail,i,sp->error));
                ok = FALSE;
                break;
            }
            num = tail->num;
            if (num != (TsUInt32)(TS_OVERHEAD_WORDS+2+i*2))
            {
                TS_PRINTF(("*** block %p is in the wrong small_bin\n",(void *)tail));
                ok = FALSE;
                break;
            }
            while (tail->fwd)
            {
                check_block(sp,TSMPsp_PTR(tsblock,tail->fwd));
                if (sp->error)
                {
                    TS_PRINTF(("*** check_ptr(%p) in small_lists[%d] is %lu\n",(void *)TSMPsp_PTR(tsblock,tail->fwd),i,sp->error));
                    ok = FALSE;
                    break;
                }
                num = TSMPsp_PTR(tsblock,tail->fwd)->num;
                if (num != (TsUInt32)(TS_OVERHEAD_WORDS+2+i*2))
                {
                    TS_PRINTF(("*** block %p is in the wrong small_bin\n",(void *)TSMPsp_PTR(tsblock,tail->fwd)));
                    ok = FALSE;
                    break;
                }
                tail = TSMPsp_PTR(tsblock,tail->fwd);
            }
        }
        if (head && TSMPsp_PTR(tsblock,head->bak) != tail)
        {
            TS_PRINTF(("*** (%p) head->bak != tail for small slot %d\n",(void *)head,i));
            ok = FALSE;
        }
    }

    /* large_lists */
    for (i=0; i<NUM_LARGE_LISTS; i++)
    {
        head = tail = TSMPsp_PTR(tsblock,heap->large_lists[i]);
        if (tail)
        {
            check_block(sp,tail);
            if (sp->error)
            {
                TS_PRINTF(("*** check_ptr(%p) in large_lists[%d] is %lu\n",(void *)tail,i,sp->error));
                ok = FALSE;
                break;
            }
            while (tail->fwd)
            {
                check_block(sp,TSMPsp_PTR(tsblock,tail->fwd));
                if (sp->error)
                {
                    TS_PRINTF(("*** check_ptr(%p) in large_lists[%d] is %lu\n",(void *)TSMPsp_PTR(tsblock,tail->fwd),i,sp->error));
                    ok = FALSE;
                    break;
                }
                tail = TSMPsp_PTR(tsblock,tail->fwd);
            }
        }
        if (head && TSMPsp_PTR(tsblock,head->bak) != tail)
        {
            TS_PRINTF(("*** (%p) head->bak != tail for large slot %d\n",(void *)head,i));
            ok = FALSE;
        }
    }

    /* now cruise the heap */
    {
        tsblock *first = TSMPsp_PTR(tsblock,heap->first_block);
        tsblock *last = TSMPsp_PTR(tsblock,heap->last_block);
        tsblock *blk;
        TsUInt32 *p;
        int prev_in_use;

        /* from <first> */
        blk = first;
        {
            p = TS_BLOCK_TO_LP(blk);
            num = p[0] & ~BLOCK_IN_USE;
            if (num != 2 || TS_LP_TO_BLOCK(p+num-1) > last)
            {
                TS_PRINTF(("** bad num %p %lu\n",(void *)p,num));
                ok = FALSE;
            }
            if (p[0] != p[num-1])
            {
                TS_PRINTF(("** bad size fields %p %lu %lu\n",(void *)p,p[0],p[num-1]));
                ok = FALSE;
            }
            if (!(p[0] & BLOCK_IN_USE))
            {
                TS_PRINTF(("** bad in use flag %p %lu\n",(void *)p,p[0]));
                ok = FALSE;
            }
            prev_in_use = p[0] & BLOCK_IN_USE;

            blk = TS_LP_TO_BLOCK(p+num);
        }
        while (blk < last)
        {
            p = TS_BLOCK_TO_LP(blk);
            num = p[0] & ~BLOCK_IN_USE;
            if (num < TS_MIN_BLOCK_SIZE || TS_LP_TO_BLOCK(p+num-1) > last)
            {
                TS_PRINTF(("** bad num %p %lu\n",(void *)p,num));
                ok = FALSE;
                break;
            }
            if (p[0] != p[num-1])
            {
                TS_PRINTF(("** bad size fields %p %lu %lu\n",(void *)p,p[0],p[num-1]));
                ok = FALSE;
                break;
            }
#if USE_DEAD_SPACE
            /*    inuse               &&          bad_dead_fields */
            if ((p[0] & BLOCK_IN_USE) && (p[1] != DEAD || p[num-2] != DEAD))
            {
                TS_PRINTF(("** bad dead fields %p %08lx %08lx\n",(void *)p,p[1],p[num-2]));
                ok  = FALSE;
                break;
            }
#endif
            if (!prev_in_use && !(p[0] & BLOCK_IN_USE))
            {
                TS_PRINTF(("** adjacent free blocks, previous and this = %p\n",(void *)p));
                ok = FALSE;
                break;
            }
            prev_in_use = p[0] & BLOCK_IN_USE;

            blk = TS_LP_TO_BLOCK(p+num);
        }
        if (blk == last)
        {
            p = TS_BLOCK_TO_LP(blk);
            num = p[0] & ~BLOCK_IN_USE;
            if (num != 2)
            {
                TS_PRINTF(("** bad num %p %lu\n",(void *)p,num));
                ok = FALSE;
            }
            if (p[0] != p[num-1])
            {
                TS_PRINTF(("** bad size fields %p %lu %lu\n",(void *)p,p[0],p[num-1]));
                ok = FALSE;
            }
            if (!(p[0] & BLOCK_IN_USE))
            {
                TS_PRINTF(("** bad in use flag %p %lu\n",(void *)p,p[0]));
                ok = FALSE;
            }
        }
    }

    return ok;
}

#endif /* HEAP_DBG */

/**********************************************************************/
/***************** the code *******************************************/
/**********************************************************************/

/* add <blk> as the TAIL of the proper list */
/*static*/ void ts_add_block(TsMemMgr *sp, tsblock *blk)
{
    _tsheap *heap = &sp->heap;
    tsblock **lists;
    TsUInt32 slot,num,*p;

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap before add_block %p %d\n", blk, blk->num)); 
    check_heap(sp);
#endif

    p = TS_BLOCK_TO_LP(blk);
    num = p[0] & ~BLOCK_IN_USE;

    /* blk is officially not in use, clear the IN_USE flags */
    p[0] &= ~BLOCK_IN_USE;
    p[num-1] &= ~BLOCK_IN_USE;

    blk->fwd = NULL;
    slot = TS_SMALL_SLOT(num);
    if (slot < NUM_SMALL_LISTS)
    {
        lists = heap->small_lists;
        if (lists[slot] == NULL)
        {
            /* make a new list */
            lists[slot] = TSMPsp_OFF(blk);
            blk->bak = TSMPsp_OFF(blk);
            /* slot and row are no longer empty */
            heap->small_bits[slot >> 5] |= eq_mask[slot & 31];
            heap->small_bit_rows |= eq_mask[slot >> 5];
        }
        else
        {
            /* append to the TAIL of list */
            tsblock *tail = TSMPsp_PTR(tsblock, TSMPsp_PTR(tsblock,lists[slot])->bak);
            tail->fwd = TSMPsp_OFF(blk);
            blk->bak = TSMPsp_OFF(tail);
            TSMPsp_PTR(tsblock,lists[slot])->bak = TSMPsp_OFF(blk);
        }
    }
    else
    {
        lists = heap->large_lists;
        slot = TS_LARGE_SLOT(num);
        if (lists[slot] == NULL)
        {
            lists[slot] = TSMPsp_OFF(blk);
            blk->bak = TSMPsp_OFF(blk);
            /* slot is no longer empty */
            heap->large_bits |= eq_mask[slot];
        }
        else
        {
            /* append to TAIL of list */
            tsblock *tail = TSMPsp_PTR(tsblock, TSMPsp_PTR(tsblock,lists[slot])->bak);
            tail->fwd = TSMPsp_OFF(blk);
            blk->bak = TSMPsp_OFF(tail);
            TSMPsp_PTR(tsblock,lists[slot])->bak = TSMPsp_OFF(blk);
        }
    }
#ifdef HEAP_DBG
    TS_PRINTF(("check_heap after add_block\n")); 
    check_heap(sp);
#endif
}

/**********************************************************************/

static TsResult unlink_block(TsMemMgr *sp, TS_CONST tsblock *blk)
{
    _tsheap *heap = &sp->heap;
    tsblock **lists,*head,*tail;
    TsUInt32 slot,num = blk->num;
    int row,small;

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap before unlink_block %p %d\n", blk, blk->num)); 
    check_heap(sp);

    check_block(sp,blk);
    if (sp->error)
        return sp->error;
#endif

    slot = TS_SMALL_SLOT(num);
    if (slot < NUM_SMALL_LISTS)
    {
        lists = heap->small_lists;
        small = 1;
    }
    else
    {
        slot = TS_LARGE_SLOT(num);
        lists = heap->large_lists;
        small = 0;
    }
    head = TSMPsp_PTR(tsblock, lists[slot]);   /*lint !e661 !e662*/

    /* wow ... <blk> *REALLY* should be on this list */
    /* something really crapped on the free lists... */
    if (head==NULL)
    {
#ifdef HEAP_DBG
        TS_PRINTF(("*** block %p not in slot %d \n",blk,slot));
#endif
        /* we have done nothing to block or free_bits or linked lists... guess we just quit. */
        return sp->error = TS_ERR_FREE_LIST_DAMAGED;
    }
    tail = TSMPsp_PTR(tsblock,head->bak);

    /* ? list is a singleton */
    if (head->fwd == NULL)
    {
        lists[slot] = NULL;         /*lint !e661 !e662*/
        if (small != 0)
        {
            /* slot is now empty */
            row = slot >> 5;
            heap->small_bits[row] &= ~eq_mask[slot & 31];
            /* row might be empty */
            if (heap->small_bits[row] == 0)
                heap->small_bit_rows &= ~eq_mask[row];
        }
        else
        {
            /* slot is now empty */
            heap->large_bits &= ~eq_mask[slot]; /*lint !e661 !e662*/
        }
    }

    /* ? removing the head ... know head->fwd != NULL */
    else if (blk == head)
    {
        lists[slot] = head->fwd;    /*lint !e661 !e662*/
        TSMPsp_PTR(tsblock,lists[slot])->bak = TSMPsp_OFF(tail); /*lint !e661 !e662*/
    }

    /* ? removing the tail */
    else if (blk == tail)
    {
        head->bak = tail->bak;
        TSMPsp_PTR(tsblock,tail->bak)->fwd = NULL;
    }
    /* somewhere in the middle */
    else
    {
        TSMPsp_PTR(tsblock,blk->bak)->fwd = blk->fwd;
        TSMPsp_PTR(tsblock,blk->fwd)->bak = blk->bak;
    }

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap after unlink_block\n"));
    check_heap(sp);
#endif

    return sp->error = TS_OK;
}

/**********************************************************************/
/*
 * this is a FIFO ordered FIRST-FIT ... which some studies suggest
 * is almost as effective in reducing fragmentation as BEST-FIT
 * in real world programs
 *
 * it is not particularly fast ... but the VAST majority of
 * of allocations within iType are handled by the very fast small
 * block allocator -- so the speed of large_alloc() should not be
 * a major issue.
 *
 * <num> is the number of 32-bit words in the desired _block
 * **usually** called with num > 2048 (> 8192 bytes)
 * however, can be called with num as small as 4.
 */
static tsblock *large_alloc(TsMemMgr *sp, TsUInt32 num)
{
    _tsheap *heap = &sp->heap;
    tsblock *last_split_block = TSMPsp_PTR(tsblock,heap->last_split_block);
    tsblock *blk = 0;
    tsblock **lists = heap->large_lists;
    int slot;       /* must be a SIGNED int. */
    TsUInt32 mask, *p, lsbremainder=0xFFFFFFFF;

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap before large_alloc %d\n", num)); 
    check_heap(sp);
#endif

    /* size of the last_split_block is */
    if (last_split_block != NULL)
    {
        TsUInt32 lsb_num;
        lsb_num = last_split_block->num;
        lsb_num &= ~BLOCK_IN_USE;
        if (num <= lsb_num)
        {
            lsbremainder=lsb_num - num;
        }
    }
#if 0
    /* can we get it from last_split_block? */
    if (num <= lsb_num)
    {
        extra = lsb_num - num;
        if (extra < TS_MIN_BLOCK_SIZE)
        {
            /* use it all */
            num = lsb_num;
            extra = 0;
        }

        /* set size and DEAD */
        blk = last_split_block;
        p = TS_BLOCK_TO_LP(blk);
        p[0] = p[num-1] = num|BLOCK_IN_USE;
        SET_DEAD(p,num);

        if (extra)
        {
            /* the extra becomes the last split block */
            p += num;
            p[0] = p[extra-1] = extra|BLOCK_IN_USE;
            SET_DEAD(p,extra);
            heap->last_split_block = MPsp_OFF(TS_LP_TO_BLOCK(p));
        }
        else
        {
            heap->last_split_block = 0;
        }

#ifdef HEAP_DBG
        TS_PRINTF(("check_heap after large_alloc(1)\n"));
        check_heap(sp);
#endif
        return blk;
    }
#endif
    slot = TS_LARGE_SLOT(num);
    mask = gte_mask[slot] & heap->large_bits;

    if (mask == 0)      /* MJT -- bugfix. TODO - see if Jeff's fix is different */
        return blk;

    do /* in case we need to check in next slot */
    {
        TsUInt32 bestremainder = 0xFFFFFFFF;
        tsblock *bestblk = 0;

        slot = TSMSB32(mask);

        if(slot >= NUM_LARGE_LISTS) /* make lint happy */
        {
            TS_ASSERT(0); /* should never get here, so assert */
            return NULL;
        }

        for (blk = TSMPsp_PTR(tsblock,lists[slot]); blk != 0; blk=TSMPsp_PTR(tsblock,blk->fwd))
        {
            if (blk->num >= num)
            {
                TsUInt32 remainder = blk->num - num;

                if (remainder < bestremainder)
                {
                    bestremainder = remainder;
                    bestblk = blk;
                }
            }
        }
        if (bestblk != NULL)
        {
            if (bestremainder < lsbremainder)
            {
                blk = bestblk;

                unlink_block(sp,blk);
                if (sp->error != TS_OK)
                    return NULL;

                /* ? too small to split */
                if (bestremainder < TS_MIN_BLOCK_SIZE)
                {
                    num = blk->num;
                    bestremainder = 0;
                }
                /* setup the new block */
                p = TS_BLOCK_TO_LP(blk);
                p[0] = p[num-1] = num|BLOCK_IN_USE;
                SET_DEAD(p,num);

                /* we split these two "if (extra)" pieces */
                /* to keep the heap in a consistent state */
                /* for the benefit of check_heap() */
                if (bestremainder != 0)  /* put the extra in last_split_block */
                {
                    p += num;
                    p[0] = p[bestremainder-1] = bestremainder|BLOCK_IN_USE;
                    SET_DEAD(p,bestremainder);

#ifdef SAVE_EXTRA_FROM_LARGE_IN_LAST_SPLIT_BLOCK
                    /* first put any existing last_split_block somewhere */
                    if (heap->last_split_block)
                    {
                        /* coalesce */
                        _block *lsb = MPsp_PTR(_block,heap->last_split_block);
                        sp->server->allocated += (lsb->num & ~BLOCK_IN_USE)*4;
                        heap->last_split_block = NULL;
                        __ts_free(sp,BLOCK_TO_USER(lsb));
                    }
                    heap->last_split_block = MPsp_OFF(TS_LP_TO_BLOCK(p));
#else
                    ts_add_block(sp,TS_LP_TO_BLOCK(p));
#endif
                }
            }
            break;
        }

        /*
         * It is possible that everything in the initial list was too small;
         * so look at the next larger non-empty list. Nothing in it can be too small.
         *     eg: a slot holds [2K-4K) word size blocks, we're looking for a 3K block
         *     but there are only blocks smaller than 3K.  Next slot holds [4K-8K)
         *     so anything in it will be larger than the 3K we are looking for.
         * So we will stop at the initial blk in the fwd non-empty large list.
         * Rather than duplicating code, we use the evil "do {} while (!blk)".
         */
        mask &= ~eq_mask[slot];

    } while (mask != 0);

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap after large_alloc(2)\n"));
    check_heap(sp);
#endif

    return blk;
}

/**********************************************************************/
/* free a block.  Do some reality checking on the pointer we are given. */
/* Try and detect damaged buffers, it's a bit more effective if _DEBUG defined */
/* IMPORTANT: historical precedent in iType requires that if __free() is
 * successful, it should NOT change STATE.error to reflect that.  STATE.error
 * should retain any value, potentially a pre-existing error that led us
 * to call FSS_free() for cleanup, UNLESS __free fails for some reason.
 */
TsResult __ts_free(TsMemMgr *sp, void *user)
{
    TsResult save_sp_error;
    TsUInt32 *p,num,orig;
    tsblock *blk;

    /* the calling function should detect and handle NULL pointer */
    if (user == NULL)
        return TS_ERR_ARGUMENT_IS_NULL_PTR;

    save_sp_error = sp->error;


#ifdef HEAP_DBG
    TS_PRINTF(("check_heap before __ts_free %p\n", user)); 
    check_heap(sp);

    check_user_ptr(sp,user);
    if (sp->error)
        return sp->error;
#endif

    p = TS_USER_TO_LP(user);

    /* ? block already free */
    if (0 == (p[0] & BLOCK_IN_USE)) /*lint !e613*/
    {
#ifdef HEAP_DBG
        sp->error = save_sp_error; /* in case check_user_ptr changed it */
#endif
        return TS_OK; /* historical consistency, was ERR_BLOCK_IS_FREE */
    }
    orig = num = p[0] & ~BLOCK_IN_USE;  /*lint !e613*/

    /* ? merge with previous block if it's free */
    /* note: the fake first block lets us index off the start of p[] without concern */
    if ((p[-1] & BLOCK_IN_USE)==0)  /*lint !e613*/
    {
        TsUInt32 prev_num = p[-1];  /*lint !e613*/
        tsblock *pb;

        pb = TS_LP_TO_BLOCK(p - prev_num); /*lint !e613*/

#ifdef HEAP_DBG
        {
            check_block(sp,pb);
            if (sp->error != TS_OK)
                sp->error = sp->error;  /* breakpoint here      */
        }
#endif

        unlink_block(sp,pb);
        if (sp->error != TS_OK) 
            return sp->error;
        p -= prev_num;          /*lint !e613*/
        num += prev_num;
        /* block in use and set dead are for check_heap */
        p[0] = p[num-1] = num|BLOCK_IN_USE;
        SET_DEAD(p,num);
    }
    /* ? merge with fwd block if it is free */
    /* note: the fake last block lets us index off the end of p[] without concern */
    if ((p[num] & BLOCK_IN_USE)==0) /*lint !e613*/
    {
        TsUInt32 next_num = p[num]; /*lint !e613*/
        tsblock *nb;

        nb = TS_LP_TO_BLOCK(p + num);  /*lint !e613*/

#ifdef HEAP_DBG
        {
            check_block(sp,nb);
            if (sp->error != TS_OK)
                sp->error = sp->error;  /* breakpoint here      */
        }
#endif

        unlink_block(sp,nb);
        if (sp->error != TS_OK)
            return sp->error;
        num += next_num;
        /* block in use and set dead are for check_heap */
        p[0] = p[num-1] = num|BLOCK_IN_USE; /*lint !e613*/
        SET_DEAD(p,num);
    }
    blk = TS_LP_TO_BLOCK(p);
    ts_add_block(sp,blk);

    sp->allocated -= orig*4;

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap after __ts_free\n"));
    check_heap(sp);
#endif

    sp->error = save_sp_error; /* in case other calls, above, changed it */

    return TS_OK; /* historical consistency, was sp->error = SUCCESS */
}

/**********************************************************************/

void * __ts_malloc(TsMemMgr *sp, TsUInt32 bytes)
{
    _tsheap *heap = &sp->heap;
    tsblock *last_split_block = TSMPsp_PTR(tsblock,heap->last_split_block);
    TsUInt32 num,slot,extra,mask;
    tsblock *blk = 0;
    TsUInt32 *p = 0;
    tsblock **lists = heap->small_lists;
    TsUInt32 lsb_num, orig_request;
    void *r = 0;
    int try_large = 0;

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap before __ts_malloc %d\n", bytes)); 
    check_heap(sp);
#endif

    sp->error = TS_OK;
    orig_request = bytes;


    /* round up to a suitable multiple of 8 bytes */
    bytes = (bytes + TS_OVERHEAD + GRANULARITY) & ~GRANULARITY;
    if (bytes < TS_MIN_BLOCK_SIZE_BYTES)
        bytes = TS_MIN_BLOCK_SIZE_BYTES;
    
    /* number of TsUInt32s in _block, and which slot the _block lives in */
    num = bytes >> 2;
    slot = TS_SMALL_SLOT(num);

    lsb_num = 0;
    if (last_split_block != NULL)
    {
        lsb_num = last_split_block->num;
        lsb_num &= ~BLOCK_IN_USE;
    }
    if (slot < NUM_SMALL_LISTS)
    {
        TsUInt32 slot_inc = 0;
        do
        {
            /* if chosen slot non-empty, pop the corresponding linked list */
            if (lists[slot+slot_inc] != NULL)
            {
                slot += slot_inc;
                num += (2 * slot_inc);

                /* pop slot */
                blk = TSMPsp_PTR(_block, lists[slot]);
                unlink_block(sp,blk);
                if (sp->error != TS_OK)
                    return NULL;

                /* set flags and DEAD */
                p = TS_BLOCK_TO_LP(blk);
                p[0] = p[num-1] = num|BLOCK_IN_USE;
                SET_DEAD(p,num);
                r = TS_LP_TO_USER(p);

                break;
            }
            /* the next slot is a little bigger but not big enough to split */
            else slot_inc++;

        } while ((slot_inc < TS_MAX_SLOT_INCREMENT) &&
                 (slot + slot_inc) < NUM_SMALL_LISTS);

        if (r == NULL)
        {
            /* try and use the last_split_block */
            if (num <= lsb_num)
            {
                extra = lsb_num - num;
                if (extra < TS_MIN_BLOCK_SIZE)
                {
                    /* use it all */
                    num = lsb_num;
                    extra = 0;
                }
                /* set size and DEAD */
                blk = last_split_block;
                p = TS_BLOCK_TO_LP(blk);
                p[0] = p[num-1] = num|BLOCK_IN_USE; /*lint !e613*/
                SET_DEAD(p,num);
                r = TS_LP_TO_USER(p);

                if (extra != 0)
                {
                    /* the extra becomes the last split block */
                    p += num; /*lint !e613*/
                    p[0] = p[extra-1] = extra|BLOCK_IN_USE;
                    SET_DEAD(p,extra);
                    heap->last_split_block = TSMPsp_OFF(TS_LP_TO_BLOCK(p));
                }
                else
                {
                    heap->last_split_block = 0;
                }
            }
            /* otherwise, split a new _block.  We know it will be too big. */
            else
            {
                TsUInt32 *small_bits;
                TsUInt32 small_bit_rows;
                TsUInt32 row,col;

                /* first, put current <last_split_block> somewhere else */
                if (last_split_block != NULL)
                {
                    /* coalesce */
                    sp->allocated += lsb_num * 4;
                    heap->last_split_block = NULL;
                    __ts_free(sp, TS_BLOCK_TO_USER(last_split_block));
                }
                small_bits = heap->small_bits;
                small_bit_rows = heap->small_bit_rows;

                /*** here's why we are maintining those bit-vectors ***/
                /*** find the smallest free block bigger than <num> words ***/
                row = slot >> 5;
                col = slot & 31;
                mask = small_bits[row] & gte_mask[col];
                if (mask != 0)
                {
                    col = TSMSB32(mask);
                }
                else
                {
                    /*
                     * nothing in the original row of small_bits[] is big
                     * enough so find the next non-empty row of small_bits[]
                     * (note gte_mask[32]==0 ... so the following always works)
                     */
                    mask = small_bit_rows & gte_mask[row+1];        /* Klocwork note: KW reports an error here; */
                                                                    /* that gte_mask[33] may be accessed; not a */
                                                                    /* problem since row will never be > 31.    */
                    if (mask != 0)
                    {
                        row = TSMSB32(mask);
                        /* fwd non-empty column in that row is: */
                        mask = small_bits[row];
                        col = TSMSB32(mask);
                    }
                    else
                    {
                        /* nothing in any small_list */
                        try_large = 1;
                    }
                }
                if (try_large == 0)
                {
                    /* reconstruct the slot */
                    slot = (row << 5) | col;

                    /* pop slot */
                    blk = TSMPsp_PTR(_block,lists[slot]);
                    unlink_block(sp,blk);
                    if (sp->error != TS_OK)
                        return NULL;

                    if (blk->num < num)
                    {
                        /* the block was not big enough ??? */
                        /* some *REALLY* bad happened to the free list */
                        sp->error = TS_ERR_FREE_LIST_DAMAGED;
                        return NULL;
                    }
                    extra = blk->num - num;
                    if (extra < TS_MIN_BLOCK_SIZE)
                    {
                        /* use it all */
                        num = blk->num;
                        extra = 0;
                    }
                    /* return front to the user */
                    p = TS_BLOCK_TO_LP(blk);
                    p[0] = p[num-1] = num|BLOCK_IN_USE;
                    SET_DEAD(p,num);
                    r = TS_LP_TO_USER(p);

                    if (extra != 0)
                    {
                        /* set remainder as last_split_block */
                        p += num;   /*lint !e613*/
                        p[0] = p[extra-1] = extra|BLOCK_IN_USE;
                        SET_DEAD(p,extra);
                        heap->last_split_block = TSMPsp_OFF(TS_LP_TO_BLOCK(p));
                    }
                }
            }
        }
    }
    else try_large = 1;

    if (try_large != 0)
    {
        blk = large_alloc(sp,num);

        if (blk == NULL)
        {
            /* try and use the last_split_block */
            if (num <= lsb_num)
            {
                extra = lsb_num - num;
                if (extra < TS_MIN_BLOCK_SIZE)
                {
                    /* use it all */
                    num = lsb_num;
                    extra = 0;
                }
                /* set size and DEAD */
                blk = last_split_block;
                p = TS_BLOCK_TO_LP(blk);
                p[0] = p[num-1] = num|BLOCK_IN_USE; /*lint !e613*/
                SET_DEAD(p,num);

                if (extra != 0)
                {
                    /* the extra becomes the last split block */
                    p += num;   /*lint !e613*/
                    p[0] = p[extra-1] = extra|BLOCK_IN_USE;
                    SET_DEAD(p,extra);
                    heap->last_split_block = TSMPsp_OFF(TS_LP_TO_BLOCK(p));
                }
                else
                {
                    heap->last_split_block = 0;
                }
            }
        }
        r = TS_BLOCK_TO_USER(blk);
    }
#ifdef HEAP_DBG
    TS_PRINTF(("check_heap after __ts_malloc\n"));
    check_heap(sp);
#endif

    if (r == NULL && sp->error == TS_OK)
    {
        sp->error = TS_ERR_MALLOC_FAIL;
    }
    if (r != NULL)
    {
        TsUInt32 allocated;

        allocated = (TS_USER_TO_LP(r)[0] & ~BLOCK_IN_USE)*4;
        sp->allocated += allocated;
        if (allocated > (orig_request + TS_OVERHEAD))
        {
            TsByte *pp = (TsByte *)r + orig_request;
            TS_MEMSET(pp, 0, allocated - (orig_request + TS_OVERHEAD));
        }
    }
    return r;
}

/**********************************************************************/

void *__ts_realloc(TsMemMgr *sp, void *user, TsUInt32 bytes)
{
    TsUInt32 *p, num, prev_num=0, next_num=0, new_num, grown, extra;
    TsUInt32 user_size, orig_request;
    tsblock *blk;
    void *r;

    sp->error = TS_OK;
    orig_request = bytes;

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap before __ts_realloc %p %d\n", user, bytes)); 
    check_heap(sp);

    if (user!=NULL)         /* MJT -- fix case where realloc called with NULL initial pointer */
        check_user_ptr(sp,user); 
    if (sp->error)
        return NULL;
#endif

    /* deal with some weird ideas */
    if (user==NULL)
        return __ts_malloc(sp,bytes);
    if (bytes==0)
    {
        __ts_free(sp,user);
        return NULL;
    }
    p = TS_USER_TO_LP(user);
    if (0 == (p[0] & BLOCK_IN_USE))
    {
        sp->error = TS_ERR_BLOCK_IN_USE;
        return NULL;
    }
    num = p[0] & ~BLOCK_IN_USE;
    user_size = num*4 - TS_OVERHEAD;

    /* what are they asking for */
    bytes = (bytes + TS_OVERHEAD + GRANULARITY) & ~GRANULARITY;
    if (bytes < TS_MIN_BLOCK_SIZE_BYTES)
        bytes = TS_MIN_BLOCK_SIZE_BYTES;
    new_num = bytes >> 2;

    /* some unusual behaviors... */
    if (new_num == num)
    {
        /* no effective change in size */
        return user;
    }
    else if (new_num < num)
    {
        /* ? decrease in size */
        extra = num - new_num;
        if (extra < TS_MIN_BLOCK_SIZE)
        {
            /* yes, but not enough extra space to use, so */
            return user;
        }
        else
        {
            /* user gets first part */
            p[0] = p[new_num - 1] = new_num|BLOCK_IN_USE;
            SET_DEAD(p,new_num);
            r = TS_LP_TO_USER(p);

            /* the remainder returns to the heap */
            p += new_num;
            p[0] = p[extra-1] = extra;
            ts_add_block(sp,TS_LP_TO_BLOCK(p));

            sp->allocated -= extra*4;

#ifdef HEAP_DBG
            TS_PRINTF(("check_heap after __ts_realloc(1)\n"));
            check_heap(sp);
#endif
            return r;
        }
    }

    /* try and expand the block into previous/next free blocks */
    /* size of previous block (if free) */
    if ((p[-1] & BLOCK_IN_USE) == 0)
        prev_num = p[-1];

    /* size of next block (if free) */
    if ((p[num] & BLOCK_IN_USE) == 0)
        next_num = p[num];

    grown = num;

    if (num + next_num >= new_num)
    {
        /* unlink fwd free block */
        blk = TS_LP_TO_BLOCK(p + num);
        unlink_block(sp,blk);
        if (sp->error != TS_OK)
            return NULL;

        /* expand forward into it */
        grown += next_num;
        p[0] = p[grown-1] = grown|BLOCK_IN_USE;

        sp->allocated += next_num*4;
    }
    else if (num + prev_num >= new_num)
    {
        void *udst, *usrc;
        /*  unlink bak free block */
        blk = TS_LP_TO_BLOCK(p - prev_num);
        unlink_block(sp,blk);
        if (sp->error != TS_OK)
            return NULL;

        /* expand backward and copy */
        grown += prev_num;
        udst = TS_LP_TO_USER((p-prev_num));
        usrc = TS_LP_TO_USER(p);
        /*lint -e774*/ /* tell lint that yes, we really do want this check even though lint thinks it is superfluous */
        if ((udst!=NULL) && (usrc!=NULL))
        {
            TS_MEMMOVE(udst, usrc, user_size);        /* regions overlap: use memmove() NOT memcpy() */
        }
        /*lint +e774*/
        p -= prev_num;
        p[0] = p[grown-1] = grown|BLOCK_IN_USE;

        sp->allocated += prev_num*4;
    }
    else if (num + prev_num + next_num >= new_num)
    {
        void *udst, *usrc;
        /* unlink fwd free block */
        blk = TS_LP_TO_BLOCK(p + num);
        unlink_block(sp,blk);
        if (sp->error != TS_OK)
            return NULL;

        /* unlink bak free block */
        blk = TS_LP_TO_BLOCK(p - prev_num);
        unlink_block(sp,blk);
        if (sp->error != TS_OK)
            return NULL;

        /* expand forward+backward and copy */
        grown += (prev_num + next_num);
        udst = TS_LP_TO_USER((p-prev_num));
        usrc = TS_LP_TO_USER(p);
        /*lint -e774*/ /* tell lint that yes, we really do want this check even though lint thinks it is superfluous */
        if ((udst!=NULL) && (usrc!=NULL))
        {
            TS_MEMMOVE(udst, usrc, user_size);        /* regions overlap: use memmove() NOT memcpy() */
        }
        /*lint +e774*/
        p -= prev_num;
        p[0] = p[grown-1] = grown|BLOCK_IN_USE;

        sp->allocated += (prev_num + next_num)*4;
    }
    else /* can't expand the block ... do the malloc-copy-free thing */
    {
        r = __ts_malloc(sp,bytes);
        if (r != NULL)
        {
            TS_MEMCPY(r,user,user_size);
            __ts_free(sp,user);
            if (orig_request < bytes)
            { 
                TsByte *pp =  (TsByte *)r + orig_request;
                TS_MEMSET(pp, 0, bytes-orig_request);
            }
        }
#ifdef HEAP_DBG
        TS_PRINTF(("check_heap after __ts_realloc(2)\n"));
        check_heap(sp);
#endif
        return r;
    }
    /* block has been expanded ... probably by too much. */
    extra = grown - new_num;
    if (extra >= TS_MIN_BLOCK_SIZE)
    {
        /* return front to user */
        p[0] = p[new_num - 1] = new_num|BLOCK_IN_USE;
        SET_DEAD(p,new_num);
        r = TS_LP_TO_USER(p);
        if (bytes > (orig_request + TS_OVERHEAD))
        {
            TsByte *pp = (TsByte *)r + orig_request;
            TS_MEMSET(pp, 0, bytes - (orig_request + TS_OVERHEAD));
        }
        
        /* return the rest to the heap */
        p += new_num;
        p[0] = p[extra-1] = extra;
        ts_add_block(sp, TS_LP_TO_BLOCK(p));

        sp->allocated -= extra*4;
    }
    else
    {
        SET_DEAD(p,grown);
        r = TS_LP_TO_USER(p);
    }

#ifdef HEAP_DBG
    TS_PRINTF(("check_heap after __ts_realloc(3)\n"));
    check_heap(sp);
#endif

    return r;
}

#endif /* TS_INT_MEM */
