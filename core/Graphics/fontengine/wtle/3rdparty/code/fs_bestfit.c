
/* Copyright (C) 2008-2009, 2015 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_bestfit.c */

/******************************************************************************
 *
 * a size segregated (i.e.: multiple free list) dynamic memory sub-allocator
 * uses boundary tags for search-less combining of free blocks (Knuth)
 * uses bitarrays for search-less finding of best-fit small blocks (Paul)
 * larger blocks are grouped by size and selected using FIFO first fit
 *
 */

#include "fs_api.h"

#ifdef FS_INT_MEM

/* define to check the heap at EVERY fs__malloc,fs__free,fs__realloc */
/* good for finding a problem but  V E R Y  S L O W . */
#undef HEAP_DBG

#include "fs_bestfit.h"

#ifdef MSB32_GENERIC_TABLE_LOOKUP
/* the most significant bit in a byte ... bit 0 is the msb */
/* this is different from convention, but is useful here. */
static FS_CONST char msb8[] =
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
#endif

/* with the same bit ordering as in  msb8[] */
/* gte[n] is a mask with bits set at or right of bit n */
static FS_CONST FS_ULONG gte_mask[] =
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
static FS_CONST FS_ULONG eq_mask[] =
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
#define check_user_ptr(sp,user) check_ptr(sp,USER_TO_LP(user))
#define check_block(sp,user) check_ptr(sp,BLOCK_TO_LP(user))
#endif

/* count the leading zero's in a 32 bit integer x */
/* an assembly routine for Pentium Pro's under MS Visual C */
#if defined(_MSC_VER) && defined(_M_IX86) && _M_IX86 >= 600
/*lint -e438 Suppress symbol 'x' not used */
/*lint -e533 Suppress function should return a value*/
int __fastcall clz(unsigned int x)
{
    x = x;
    __asm
    {
        bsr ecx,ecx
        mov eax,31
        sub eax,ecx
    }
}
/*lint +e438 +e533*/
#endif

/**********************************************************************/
/************* debugging stuff ****************************************/
/**********************************************************************/

#ifdef DUMP_HEAP_BITS

#define putb(x) putchar((x)?'1':'-')

/**********************************************************************/

void putu(FS_ULONG x)
{
    FS_ULONG mask = 0x80000000;
    while (mask)
    {
        putb(x & mask);
        mask >>= 1;
    }
    putchar('\n');
}

/**********************************************************************/

void dump_heap_bits(FS_STATE *sp, char *s, _heap *heap)
{
    int j, k;
    _block *b = MPsp_PTR(_block, heap->last_split_block);

    k = NUM_SMALL_LISTS >> 5;
    FS_PRINTF(("\nsmall_bits %s\n", s));
    for (j = 0; j < k; j++)
    {
        putb(heap->small_bit_rows & eq_mask[j]);
        putchar(' ');
        putu(heap->small_bits[j]);
    }
    FS_PRINTF(("large_bits\n"));
    putu(heap->large_bits);

    FS_PRINTF(("last_split_block %p %lu\n", (void *)b, b ? b->num : 0));
}

#endif /* DUMP_HEAP_BITS */

#ifdef HEAP_DBG

void dump_heap(FS_STATE *sp)
{
    _heap *heap = &sp->server->heap;
    _block *first = MPsp_PTR(_block, heap->first_block);
    _block *last = MPsp_PTR(_block, heap->last_block);
    _block *blk = first;
    FS_ULONG *p, num;

    FS_PRINTF(("\ndump_heap - from the beginning\n"));

    blk = LP_TO_BLOCK(2 + BLOCK_TO_LP(first));
    do
    {
        p = BLOCK_TO_LP(blk);
        num = p[0] & ~BLOCK_IN_USE;
        FS_PRINTF(("%p\n", (void *)blk));
        FS_PRINTF(("    %8lu\n", p[0]));
        if (num < 2 || LP_TO_BLOCK(p + num - 1) > last)
        {
            FS_PRINTF(("** bad <num> field\n"));
            break;
        }

#if USE_DEAD_SPACE
        /* dead fields only meaningful for real,IN-USE blocks */
        if (num > 2 && (p[0] & BLOCK_IN_USE))
        {
            FS_PRINTF(("    %08lx\n", p[1]));
            FS_PRINTF(("    %08lx\n", p[num - 2]));
        }
#endif
        FS_PRINTF(("    %8lu\n", p[num - 1]));
        blk = LP_TO_BLOCK(p + num);
    }
    while (blk < last);

    FS_PRINTF(("\ndump_heap -- from the last\n"));
    p = BLOCK_TO_LP(last);
    num = p[-1] & ~BLOCK_IN_USE;
    blk = LP_TO_BLOCK(p - num);

    do
    {
        p = BLOCK_TO_LP(blk);
        num = p[0] & ~BLOCK_IN_USE;
        FS_PRINTF(("%p\n", (void *)blk));
        FS_PRINTF(("    %8lu\n", p[0]));
#if USE_DEAD_SPACE
        /* dead fields only meaningful for IN-USE blocks */
        if (num > 2 && (p[0] & BLOCK_IN_USE))
        {
            FS_PRINTF(("    %08lx\n", p[1]));
        }
#endif
        if (num < 2 || LP_TO_BLOCK(p + num - 1) > last)
        {
            FS_PRINTF(("** bad <num> field\n"));
            break;
        }

#if USE_DEAD_SPACE
        /* dead fields only meaningful for IN-USE blocks */
        if (num > 2 && (p[0] & BLOCK_IN_USE))
        {
            FS_PRINTF(("    %08lx\n", p[num - 2]));
        }
#endif
        FS_PRINTF(("    %8lu\n", p[num - 1]));

        num = p[-1] & ~BLOCK_IN_USE;
        blk = LP_TO_BLOCK(p - num);
        if (num < 2 || blk < first)
        {
            FS_PRINTF(("** bad <prev_num> %lu\n", num));
            break;
        }
    }
    while (blk > first);
}

/**********************************************************************/
/* p is supposed to be a pointer to a heap block (either free or in_use) */
static FS_ULONG check_ptr2(FS_STATE *sp, FS_ULONG *p)
{
    _heap *heap = &sp->server->heap;
    _block *first = MPsp_PTR(_block, heap->first_block);
    _block *last = MPsp_PTR(_block, heap->last_block);
    FS_ULONG *q, num;
    _block *blk;
    FS_ULONG min = MIN_BLOCK_SIZE;

    blk = LP_TO_BLOCK(p);

    /* all our addresses are on a "nice" boundary */
    if ((FS_ULONG )p & GRANULARITY)
        return sp->error = ERR_BLOCK_GRANULARITY;

    /* ? is start of the block in heap->mem */
    if (blk <= first)
        return sp->error = ERR_BLOCK_BEFORE_FIRST;
    if (blk >= last)
        return sp->error = ERR_BLOCK_AFTER_LAST;

    num = p[0] & ~BLOCK_IN_USE;
    if (num < min || num > heap->heapsize)
        return sp->error = ERR_BLOCK_SIZE;

    /* ? is end of the block in heap->mem */
    q = p + num - 1;
    blk = LP_TO_BLOCK(q);
    if (blk >= last)
        return sp->error = ERR_BLOCK_AFTER_LAST;

    /* ? is the block damaged */
    /* DEAD bits are only set for IN-USE blocks */
#if USE_DEAD_SPACE
    if ((p[0] & BLOCK_IN_USE) && (p[1] != DEAD || p[num - 2] != DEAD))
        return sp->error = ERR_BLOCK_DAMAGED;
#endif
    /* but this should be true for any block */
    if (p[0] != p[num - 1])
        return sp->error = ERR_BLOCK_DAMAGED;

    return sp->error = SUCCESS;
}

/**********************************************************************/

static FS_ULONG check_ptr(FS_STATE *sp, FS_ULONG *p)
{
    FS_ULONG err = check_ptr2(sp, p);
    if (err)
    {
        FS_PRINTF(("** check_ptr: %p %lu\n", (void *)p, err));
        dump_heap(sp);
        err = err;  /* set breakpoint here */
    }
    return err;
}

/**********************************************************************/

static int check_heap(FS_STATE *sp)
{
    _heap *heap = &sp->server->heap;
    int ok = true;
    int i, row, col;
    int a, b, c;
    FS_ULONG num;
    _block *head, *tail;

    if (heap->last_split_block)
    {
        num = MPsp_PTR(_block, heap->last_split_block)->num;
        num &= ~BLOCK_IN_USE;
        if (num < MIN_BLOCK_SIZE || num > heap->heapsize)
        {
            FS_PRINTF(("*** bad size in  last_split_block %lu\n", num));
            ok = false;
        }
    }

    /* small_bits */
    for (i = 0; i < NUM_SMALL_LISTS; i++)
    {
        row = i >> 5;
        col = i & 31;
        a = heap->small_lists[i] != 0;
        b = (heap->small_bit_rows & eq_mask[row]) != 0;
        c = (heap->small_bits[row] & eq_mask[col]) != 0;

        if (a != c || (a && !b))
        {
            FS_PRINTF(("*** bits for small slot %d bad\n", i));
            ok = false;
        }
    }

    /* large_bits */
    for (i = 0; i < NUM_LARGE_LISTS; i++)
    {
        a = heap->large_lists[i] != 0;
        b = (heap->large_bits & eq_mask[i]) != 0;
        if (a != b)
        {
            FS_PRINTF(("*** bits for large_slot %d bad\n", i));
            ok = false;
        }
    }

    /* small_lists */
    for (i = 0; i < NUM_SMALL_LISTS; i++)
    {
        head = tail = MPsp_PTR(_block, heap->small_lists[i]);
        if (tail)
        {
            check_block(sp, tail);
            if (sp->error)
            {
                FS_PRINTF(("*** check_ptr(%p) in small_lists[%d] is %lu\n", (void *)tail, i, sp->error));
                ok = false;
                break;
            }
            num = tail->num;
            if (num != (FS_ULONG)(OVERHEAD_WORDS + 2 + i * 2))
            {
                FS_PRINTF(("*** block %p is in the wrong small_bin\n", (void *)tail));
                ok = false;
                break;
            }
            while (tail->fwd)
            {
                check_block(sp, MPsp_PTR(_block, tail->fwd));
                if (sp->error)
                {
                    FS_PRINTF(("*** check_ptr(%p) in small_lists[%d] is %lu\n", (void *)MPsp_PTR(_block, tail->fwd), i, sp->error));
                    ok = false;
                    break;
                }
                num = MPsp_PTR(_block, tail->fwd)->num;
                if (num != (FS_ULONG)(OVERHEAD_WORDS + 2 + i * 2))
                {
                    FS_PRINTF(("*** block %p is in the wrong small_bin\n", (void *)MPsp_PTR(_block, tail->fwd)));
                    ok = false;
                    break;
                }
                tail = MPsp_PTR(_block, tail->fwd);
            }
        }
        if (head && MPsp_PTR(_block, head->bak) != tail)
        {
            FS_PRINTF(("*** (%p) head->bak != tail for small slot %d\n", (void *)head, i));
            ok = false;
        }
    }

    /* large_lists */
    for (i = 0; i < NUM_LARGE_LISTS; i++)
    {
        head = tail = MPsp_PTR(_block, heap->large_lists[i]);
        if (tail)
        {
            check_block(sp, tail);
            if (sp->error)
            {
                FS_PRINTF(("*** check_ptr(%p) in large_lists[%d] is %lu\n", (void *)tail, i, sp->error));
                ok = false;
                break;
            }
            while (tail->fwd)
            {
                check_block(sp, MPsp_PTR(_block, tail->fwd));
                if (sp->error)
                {
                    FS_PRINTF(("*** check_ptr(%p) in large_lists[%d] is %lu\n", (void *)MPsp_PTR(_block, tail->fwd), i, sp->error));
                    ok = false;
                    break;
                }
                tail = MPsp_PTR(_block, tail->fwd);
            }
        }
        if (head && MPsp_PTR(_block, head->bak) != tail)
        {
            FS_PRINTF(("*** (%p) head->bak != tail for large slot %d\n", (void *)head, i));
            ok = false;
        }
    }

    /* now cruise the heap */
    {
        _block *first = MPsp_PTR(_block, heap->first_block);
        _block *last = MPsp_PTR(_block, heap->last_block);
        _block *blk;
        FS_ULONG *p;
        int prev_in_use;

        /* from <first> */
        blk = first;
        {
            p = BLOCK_TO_LP(blk);
            num = p[0] & ~BLOCK_IN_USE;
            if (num != 2 || LP_TO_BLOCK(p + num - 1) > last)
            {
                FS_PRINTF(("** bad num %p %lu\n", (void *)p, num));
                ok = false;
            }
            if (p[0] != p[num - 1])
            {
                FS_PRINTF(("** bad size fields %p %lu %lu\n", (void *)p, p[0], p[num - 1]));
                ok = false;
            }
            if (!(p[0] & BLOCK_IN_USE))
            {
                FS_PRINTF(("** bad in use flag %p %lu\n", (void *)p, p[0]));
                ok = false;
            }
            prev_in_use = p[0] & BLOCK_IN_USE;

            blk = LP_TO_BLOCK(p + num);
        }
        while (blk < last)
        {
            p = BLOCK_TO_LP(blk);
            num = p[0] & ~BLOCK_IN_USE;
            if (num < MIN_BLOCK_SIZE || LP_TO_BLOCK(p + num - 1) > last)
            {
                FS_PRINTF(("** bad num %p %lu\n", (void *)p, num));
                ok = false;
                break;
            }
            if (p[0] != p[num - 1])
            {
                FS_PRINTF(("** bad size fields %p %lu %lu\n", (void *)p, p[0], p[num - 1]));
                ok = false;
                break;
            }
#if USE_DEAD_SPACE
            /*    inuse               &&          bad_dead_fields */
            if ((p[0] & BLOCK_IN_USE) && (p[1] != DEAD || p[num - 2] != DEAD))
            {
                FS_PRINTF(("** bad dead fields %p %08lx %08lx\n", (void *)p, p[1], p[num - 2]));
                ok  = false;
                break;
            }
#endif
            if (!prev_in_use && !(p[0] & BLOCK_IN_USE))
            {
                FS_PRINTF(("** adjacent free blocks, previous and this = %p\n", (void *)p));
                ok = false;
                break;
            }
            prev_in_use = p[0] & BLOCK_IN_USE;

            blk = LP_TO_BLOCK(p + num);
        }
        if (blk == last)
        {
            p = BLOCK_TO_LP(blk);
            num = p[0] & ~BLOCK_IN_USE;
            if (num != 2)
            {
                FS_PRINTF(("** bad num %p %lu\n", (void *)p, num));
                ok = false;
            }
            if (p[0] != p[num - 1])
            {
                FS_PRINTF(("** bad size fields %p %lu %lu\n", (void *)p, p[0], p[num - 1]));
                ok = false;
            }
            if (!(p[0] & BLOCK_IN_USE))
            {
                FS_PRINTF(("** bad in use flag %p %lu\n", (void *)p, p[0]));
                ok = false;
            }
        }
    }

    return ok;
}

#endif /* HEAP_DBG */

/*lint -e587  Warning 587: Warning -- Predicate '==' can be pre-determined and always evaluates to False */

/**********************************************************************/
/***************** the code *******************************************/
/**********************************************************************/

/* add <blk> as the TAIL of the proper list */
static void add_block(FS_STATE *sp, _block *blk)
{
    _heap *heap = &sp->server->heap;
    _block **lists;
    FS_ULONG slot, num, *p;

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap before add_block %p %d\n", blk, blk->num));
    check_heap(sp);
#endif

    if (blk == 0) return;

    p = BLOCK_TO_LP(blk);
    num = p[0] & ~BLOCK_IN_USE;

    /* blk is officially not in use, clear the IN_USE flags */
    p[0] &= ~BLOCK_IN_USE;
    p[num - 1] &= ~BLOCK_IN_USE;

    blk->fwd = NULL;
    slot = SMALL_SLOT(num);
    if (slot < NUM_SMALL_LISTS)
    {
        lists = heap->small_lists;
        if (lists[slot] == NULL)
        {
            /* make a new list */
            lists[slot] = blk;
            blk->bak = blk;
            /* slot and row are no longer empty */
            heap->small_bits[slot >> 5] |= eq_mask[slot & 31];
            heap->small_bit_rows |= eq_mask[slot >> 5];
        }
        else
        {
            /* append to the TAIL of list */
            _block *tail = (_block *)lists[slot]->bak;
            tail->fwd = blk;
            blk->bak = tail;
            lists[slot]->bak = blk;
        }
    }
    else
    {
        lists = heap->large_lists;
        slot = LARGE_SLOT(num);
        if (lists[slot] == NULL)
        {
            lists[slot] = blk;
            blk->bak = blk;
            /* slot is no longer empty */
            heap->large_bits |= eq_mask[slot];
        }
        else
        {
            /* append to TAIL of list */
            _block *tail = (_block *)lists[slot]->bak;
            tail->fwd = blk;
            blk->bak = tail;
            lists[slot]->bak = blk;
        }
    }
#ifdef HEAP_DBG
    FS_PRINTF(("check_heap after add_block\n"));
    check_heap(sp);
#endif
}

/**********************************************************************/

FS_ULONG __init_heap(FS_STATE *sp, FS_ULONG heapsize, FS_VOID *sys_heap)
{
    _heap *heap = &sp->server->heap;
    FS_ULONG num, *p;
    _block *blk;

    if (heapsize < ((2 * sizeof(FS_ULONG)) + sizeof(_block)))
        return ERR_MALLOC_FAIL;

    /* zero the heap structure */
    SYS_MEMSET(heap, 0, sizeof(_heap));

    if (sys_heap == NULL)
    {
        /* get a big block of memory from the OS */
        heapsize += GRANULARITY;
        heapsize &= ~GRANULARITY;
        /* -checkSourceCode */
        p = (FS_ULONG *) SYS_MALLOC(heapsize);
        /* +checkSourceCode */
        sp->server->iTypeOwnsHeap = true;
    }
    else
    {
        FS_ULONG internalHeapSize;

        /* use the passed in block of memory */

        internalHeapSize = heapsize;
        internalHeapSize += GRANULARITY;
        internalHeapSize &= ~GRANULARITY;
        if (internalHeapSize  > heapsize)
        {
            internalHeapSize -= (GRANULARITY + 1); /* i.e. 8*/
            internalHeapSize += GRANULARITY;
            internalHeapSize &= ~GRANULARITY;
        }
        heapsize = internalHeapSize;
        p  = sys_heap;
        sp->server->iTypeOwnsHeap = false;
    }

    if (p == 0)
        return ERR_MALLOC_FAIL;

    heap->mem = p;

    num = heapsize >> 2;
    heap->heapsize = heapsize;

    /* fake first block, 2 words, *permanently* in_use */
    /* just the leading and trailing size fields */
    p[0] = p[1] = 2 | BLOCK_IN_USE;
    blk = LP_TO_BLOCK(p);
    heap->first_block = blk;

    /* fake last block, 2 words, *permanently* in_use */
    /* just the leading and trailing size fields */
    p[num - 2] = p[num - 1] = 2 | BLOCK_IN_USE;
    blk = LP_TO_BLOCK(p + num - 2);
    heap->last_block = blk;

    /* the rest becomes a real free block . */
    /* the ONLY free block so blk->fwd = blk->bak = NULL; */
    /* starts p[2] ... ends at p[num-3] ... blocks=num-4 */
    p[2] = p[num - 3] = num - 4;
    blk = LP_TO_BLOCK(p + 2);
    blk->fwd = blk->bak = NULL;
    add_block(sp, blk);

#ifdef DUMP_LARGE_SLOTS
    {
        FS_ULONG j, k, l = 0xFFFFFFFF;
        FS_LONG m, n = 0x80000000;
        FS_INT64 u;
        for (j = 4; j <= 0xfffffffd; j += 2)
        {
            k = LARGE_SLOT(j);
            m = 31 - MSB32((j) - OVERHEAD_WORDS - 2) - LARGE_SLOT_ADJUST;
            if ((k != l) || (m != n))
            {
                u = ((FS_INT64)j - 2) * 4;
                FS_PRINTF(("%lu\t%I64d\t%lu\t%ld\n", j, u, k, m));
                l = k;
                n = m;
            }
        }
    }
#endif

    return SUCCESS;
}

/**********************************************************************/

void __term_heap(FS_STATE *sp)
{
    _heap *heap = &sp->server->heap;
    if (sp->server->iTypeOwnsHeap == true)
        /* -checkSourceCode */
        SYS_FREE(heap->mem);
        /* +checkSourceCode */
    SYS_MEMSET(heap, 0, sizeof(_heap));
}

/**********************************************************************/

static FS_ULONG unlink_block(FS_STATE *sp, _block *blk)
{
    _heap *heap = &sp->server->heap;
    _block **lists, *head, *tail;
    FS_ULONG slot, num = blk->num;
    int row, small;

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap before unlink_block %p %d\n", blk, blk->num));
    check_heap(sp);

    check_block(sp, blk);
    if (sp->error)
        return sp->error;
#endif

    slot = SMALL_SLOT(num);
    if (slot < NUM_SMALL_LISTS)
    {
        lists = heap->small_lists;
        small = 1;
    }
    else
    {
        slot = LARGE_SLOT(num);
        lists = heap->large_lists;
        small = 0;
    }
    head = lists[slot];  /*lint !e661 !e662*/

    /* wow ... <blk> *REALLY* should be on this list */
    /* something really crapped on the free lists... */
    if (head == NULL)
    {
#ifdef HEAP_DBG
        FS_PRINTF(("*** block %p not in slot %d \n", blk, slot));
#endif
        /* we have done nothing to block or free_bits or linked lists... guess we just quit. */
        return sp->error = ERR_FREE_LIST_DAMAGED;
    }
    tail = head->bak;

    /* ? list is a singleton */
    if (head->fwd == NULL)
    {
        lists[slot] = NULL;         /*lint !e661 !e662*/
        if (small)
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
        lists[slot]->bak = tail; /*lint !e661 !e662*/
    }

    /* ? removing the tail */
    else if (blk == tail)
    {
        head->bak = tail->bak;
        tail->bak->fwd = NULL;
    }
    /* somewhere in the middle */
    else
    {
        blk->bak->fwd = blk->fwd;
        blk->fwd->bak = blk->bak;
    }

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap after unlink_block\n"));
    check_heap(sp);
#endif

    return sp->error = SUCCESS;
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
static _block *large_alloc(FS_STATE *sp, FS_ULONG num)
{
    _heap *heap = &sp->server->heap;
    _block *last_split_block = heap->last_split_block;
    _block *blk = 0;
    _block **lists = heap->large_lists;
    int slot;       /* must be a SIGNED int. */
    FS_ULONG mask, *p, lsbremainder = 0xFFFFFFFF;

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap before large_alloc %d\n", num));
    check_heap(sp);
#endif

    /* size of the last_split_block is */
    if (last_split_block)
    {
        FS_ULONG lsb_num;
        lsb_num = last_split_block->num;
        lsb_num &= ~BLOCK_IN_USE;
        if (num <= lsb_num)
        {
            lsbremainder = lsb_num - num;
        }
    }

    slot = LARGE_SLOT(num);
    mask = gte_mask[slot] & heap->large_bits;

    /* in cases of request bigger than remaining memory, mask can equal 0 */

    while (mask)    /* loop in case we need to check in next slot */
    {
        FS_ULONG bestremainder = 0xFFFFFFFF;
        _block *bestblk = 0;

        slot = MSB32(mask);

        for (blk = lists[slot]; blk; blk = blk->fwd)
        {
            if (blk->num >= num)
            {
                FS_ULONG remainder = blk->num - num;

                if (remainder < bestremainder)
                {
                    bestremainder = remainder;
                    bestblk = blk;
                }
            }
        }
        if (bestblk)
        {
            if (bestremainder < lsbremainder)
            {
                blk = bestblk;

                unlink_block(sp, blk);
                if (sp->error)
                    return NULL;

                /* ? too small to split */
                if (bestremainder < MIN_BLOCK_SIZE)
                {
                    num = blk->num;
                    bestremainder = 0;
                }
                /* setup the new block */
                p = BLOCK_TO_LP(blk);
                p[0] = p[num - 1] = num | BLOCK_IN_USE;
                SET_DEAD(p, num);

                /* we split these two "if (extra)" pieces */
                /* to keep the heap in a consistent state */
                /* for the benefit of check_heap() */
                if (bestremainder)  /* put the extra in last_split_block */
                {
                    p += num;
                    p[0] = p[bestremainder - 1] = bestremainder | BLOCK_IN_USE;
                    SET_DEAD(p, bestremainder);

#ifdef SAVE_EXTRA_FROM_LARGE_IN_LAST_SPLIT_BLOCK
                    /* first put any existing last_split_block somewhere */
                    if (heap->last_split_block)
                    {
                        /* coalesce */
                        _block *lsb = heap->last_split_block;
                        sp->server->allocated += (lsb->num & ~BLOCK_IN_USE) * 4;
                        heap->last_split_block = NULL;
                        fs__free(sp, BLOCK_TO_USER(lsb));
                    }
                    heap->last_split_block = LP_TO_BLOCK(p);
#else
                    add_block(sp, LP_TO_BLOCK(p));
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
    }

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap after large_alloc(2)\n"));
    check_heap(sp);
#endif

    return blk;
}

/**********************************************************************/
/* free a block.  Do some reality checking on the pointer we are given. */
/* Try and detect damaged buffers, it's a bit more effective if _DEBUG defined */
/* IMPORTANT: historical precedent in iType requires that if fs__free() is
 * successful, it should NOT change STATE.error to reflect that.  STATE.error
 * should retain any value, potentially a pre-existing error that led us
 * to call FSS_free() for cleanup, UNLESS fs__free fails for some reason.
 */
FS_LONG fs__free(FS_STATE *sp, void *user)
{
    FS_ULONG save_sp_error;
    FS_ULONG *p, num, orig;
    _block *blk;

    save_sp_error = sp->error;

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap before fs__free %p\n", user));
    check_heap(sp);

    check_user_ptr(sp, user);
    if (sp->error)
        return sp->error;
#endif

    p = USER_TO_LP(user);

    /* ? block already free */
    if (!(p[0] & BLOCK_IN_USE)) /*lint !e613*/
    {
#ifdef HEAP_DBG
        sp->error = save_sp_error; /* in case check_user_ptr changed it */
#endif
        return SUCCESS; /* historical consistency, was ERR_BLOCK_IS_FREE */
    }
    orig = num = p[0] & ~BLOCK_IN_USE;  /*lint !e613*/

    /* ? merge with previous block if it's free */
    /* note: the fake first block lets us index off the start of p[] without concern */
    if ((p[-1] & BLOCK_IN_USE) == 0) /*lint !e613*/
    {
        FS_ULONG prev_num = p[-1];  /*lint !e613*/
        _block *pb;

        pb = LP_TO_BLOCK(p - prev_num); /*lint !e613*/

#ifdef HEAP_DBG
        {
            check_block(sp, pb);
            if (sp->error != SUCCESS)
                sp->error = sp->error;  /* breakpoint here      */
        }
#endif

        unlink_block(sp, pb);
        if (sp->error)
            return sp->error;
        p -= prev_num;          /*lint !e613*/
        num += prev_num;
        /* block in use and set dead are for check_heap */
        p[0] = p[num - 1] = num | BLOCK_IN_USE;
        SET_DEAD(p, num);
    }
    /* ? merge with fwd block if it is free */
    /* note: the fake last block lets us index off the end of p[] without concern */
    if ((p[num] & BLOCK_IN_USE) == 0) /*lint !e613*/
    {
        FS_ULONG next_num = p[num]; /*lint !e613*/
        _block *nb;

        nb = LP_TO_BLOCK(p + num);  /*lint !e613*/

#ifdef HEAP_DBG
        {
            check_block(sp, nb);
            if (sp->error != SUCCESS)
                sp->error = sp->error;  /* breakpoint here      */
        }
#endif

        unlink_block(sp, nb);
        if (sp->error)
            return sp->error;
        num += next_num;
        /* block in use and set dead are for check_heap */
        p[0] = p[num - 1] = num | BLOCK_IN_USE; /*lint !e613*/
        SET_DEAD(p, num);
    }
    blk = LP_TO_BLOCK(p);
    add_block(sp, blk);

    sp->server->allocated -= orig * 4;

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap after fs__free\n"));
    check_heap(sp);
#endif

    sp->error = save_sp_error; /* in case other calls, above, changed it */

    return SUCCESS; /* historical consistency, was sp->error = SUCCESS */
}

/**********************************************************************/

void * fs__malloc(FS_STATE *sp, FS_ULONG bytes)
{
    _heap *heap = &sp->server->heap;
    _block *last_split_block = heap->last_split_block;
    FS_ULONG num, slot, extra, mask;
    _block *blk = 0;
    FS_ULONG *p = 0;
    _block **lists = heap->small_lists;
    FS_ULONG lsb_num;
    void *r = 0;
    int try_large = 0;

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap before fs__malloc %d\n", bytes));
    check_heap(sp);
#endif

    sp->error = SUCCESS;

    /* round up to a suitable multiple of 8 bytes */
    bytes = (bytes + OVERHEAD + GRANULARITY) & ~GRANULARITY;
    if (bytes < MIN_BLOCK_SIZE_BYTES)
        bytes = MIN_BLOCK_SIZE_BYTES;

    /* number of FS_ULONGs in _block, and which slot the _block lives in */
    num = bytes >> 2;
    slot = SMALL_SLOT(num);

    lsb_num = 0;
    if (last_split_block)
    {
        lsb_num = last_split_block->num;
        lsb_num &= ~BLOCK_IN_USE;
    }
    if (slot < NUM_SMALL_LISTS)
    {
        FS_ULONG slot_inc = 0;
        do
        {
            /* if chosen slot non-empty, pop the corresponding linked list */
            if (lists[slot + slot_inc] != NULL)
            {
                slot += slot_inc;
                num += (2 * slot_inc);

                /* pop slot */
                blk = lists[slot];
                unlink_block(sp, blk);
                if (sp->error)
                    return NULL;

                /* set flags and DEAD */
                p = BLOCK_TO_LP(blk);
                p[0] = p[num - 1] = num | BLOCK_IN_USE;
                SET_DEAD(p, num);
                r = LP_TO_USER(p);

                break;
            }
            /* the next slot is a little bigger but not big enough to split */
            else slot_inc++;
        }
        while ((slot_inc < MAX_SLOT_INCREMENT) &&
                (slot + slot_inc) < NUM_SMALL_LISTS);

        if (!r)
        {
            /* try and use the last_split_block */
            if (num <= lsb_num)
            {
                extra = lsb_num - num;
                if (extra < MIN_BLOCK_SIZE)
                {
                    /* use it all */
                    num = lsb_num;
                    extra = 0;
                }
                /* set size and DEAD */
                blk = last_split_block;
                p = BLOCK_TO_LP(blk);
                p[0] = p[num - 1] = num | BLOCK_IN_USE; /*lint !e613*/
                SET_DEAD(p, num);
                r = LP_TO_USER(p);

                if (extra)
                {
                    /* the extra becomes the last split block */
                    p += num; /*lint !e613*/
                    p[0] = p[extra - 1] = extra | BLOCK_IN_USE;
                    SET_DEAD(p, extra);
                    heap->last_split_block = LP_TO_BLOCK(p);
                }
                else
                {
                    heap->last_split_block = 0;
                }
            }
            /* otherwise, split a new _block.  We know it will be too big. */
            else
            {
                FS_ULONG *small_bits;
                FS_ULONG small_bit_rows;
                FS_ULONG row, col;

                /* first, put current <last_split_block> somewhere else */
                if (last_split_block)
                {
                    /* coalesce */
                    sp->server->allocated += lsb_num * 4;
                    heap->last_split_block = NULL;
                    fs__free(sp, BLOCK_TO_USER(last_split_block));
                }
                small_bits = heap->small_bits;
                small_bit_rows = heap->small_bit_rows;

                /*** here's why we are maintining those bit-vectors ***/
                /*** find the smallest free block bigger than <num> words ***/
                row = slot >> 5;
                col = slot & 31;
                mask = small_bits[row] & gte_mask[col];
                if (mask)
                {
                    col = MSB32(mask);
                }
                else
                {
                    /*
                     * nothing in the original row of small_bits[] is big
                     * enough so find the next non-empty row of small_bits[]
                     * (note gte_mask[32]==0 ... so the following always works)
                     */
                    mask = small_bit_rows & gte_mask[row + 1];
                    if (mask)
                    {
                        row = MSB32(mask);
                        /* fwd non-empty column in that row is: */
                        mask = small_bits[row];
                        col = MSB32(mask);
                    }
                    else
                    {
                        /* nothing in any small_list */
                        try_large = 1;
                    }
                }
                if (!try_large)
                {
                    /* reconstruct the slot */
                    slot = (row << 5) | col;

                    /* pop slot */
                    blk = lists[slot];
                    unlink_block(sp, blk);
                    if (sp->error)
                        return NULL;

                    if (blk->num < num)
                    {
                        /* the block was not big enough ??? */
                        /* some *REALLY* bad happened to the free list */
                        sp->error = ERR_FREE_LIST_DAMAGED;
                        return NULL;
                    }
                    extra = blk->num - num;
                    if (extra < MIN_BLOCK_SIZE)
                    {
                        /* use it all */
                        num = blk->num;
                        extra = 0;
                    }
                    /* return front to the user */
                    p = BLOCK_TO_LP(blk);
                    p[0] = p[num - 1] = num | BLOCK_IN_USE;
                    SET_DEAD(p, num);
                    r = LP_TO_USER(p);

                    if (extra)
                    {
                        /* set remainder as last_split_block */
                        p += num;   /*lint !e613*/
                        p[0] = p[extra - 1] = extra | BLOCK_IN_USE;
                        SET_DEAD(p, extra);
                        heap->last_split_block = LP_TO_BLOCK(p);
                    }
                }
            }
        }
    }
    else try_large = 1;

    if (try_large)
    {
        blk = large_alloc(sp, num);

        if (!blk)
        {
            /* try and use the last_split_block */
            if (num <= lsb_num)
            {
                extra = lsb_num - num;
                if (extra < MIN_BLOCK_SIZE)
                {
                    /* use it all */
                    num = lsb_num;
                    extra = 0;
                }
                /* set size and DEAD */
                blk = last_split_block;
                p = BLOCK_TO_LP(blk);
                p[0] = p[num - 1] = num | BLOCK_IN_USE; /*lint !e613*/
                SET_DEAD(p, num);

                if (extra)
                {
                    /* the extra becomes the last split block */
                    p += num;   /*lint !e613*/
                    p[0] = p[extra - 1] = extra | BLOCK_IN_USE;
                    SET_DEAD(p, extra);
                    heap->last_split_block = LP_TO_BLOCK(p);
                }
                else
                {
                    heap->last_split_block = 0;
                }
            }
        }
        r = BLOCK_TO_USER(blk);
    }
#ifdef HEAP_DBG
    FS_PRINTF(("check_heap after fs__malloc\n"));
    check_heap(sp);
#endif

    if (r == 0 && sp->error == SUCCESS)
    {
        sp->error = ERR_MALLOC_FAIL;
    }
    if (r)
    {
        sp->server->allocated += (USER_TO_LP(r)[0] & ~BLOCK_IN_USE) * 4;
    }
    return r;
}

/**********************************************************************/

void *fs__realloc(FS_STATE *sp, void *user, FS_ULONG bytes)
{
    FS_ULONG *p, num, prev_num = 0, next_num = 0, new_num, grown, extra;
    FS_ULONG user_size;
    _block *blk;
    void *r;

    sp->error = SUCCESS;

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap before fs__realloc %p %d\n", user, bytes));
    check_heap(sp);

    if (user != NULL)
    {
        check_user_ptr(sp, user);
        if (sp->error)
            return NULL;
    }
#endif

    /* deal with some weird ideas */
    if (user == NULL)
        return fs__malloc(sp, bytes);
    if (bytes == 0)
    {
        fs__free(sp, user);
        return NULL;
    }
    p = USER_TO_LP(user);
    if (!(p[0] & BLOCK_IN_USE))
    {
        sp->error = ERR_BLOCK_IN_USE;
        return NULL;
    }
    num = p[0] & ~BLOCK_IN_USE;
    user_size = num * 4 - OVERHEAD;

    /* what are they asking for */
    bytes = (bytes + OVERHEAD + GRANULARITY) & ~GRANULARITY;
    if (bytes < MIN_BLOCK_SIZE_BYTES)
        bytes = MIN_BLOCK_SIZE_BYTES;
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
        if (extra < MIN_BLOCK_SIZE)
        {
            /* yes, but not enough extra space to use, so */
            return user;
        }
        else
        {
            /* user gets first part */
            p[0] = p[new_num - 1] = new_num | BLOCK_IN_USE;
            SET_DEAD(p, new_num);
            r = LP_TO_USER(p);

            /* the remainder returns to the heap */
            p += new_num;
            p[0] = p[extra - 1] = extra;
            add_block(sp, LP_TO_BLOCK(p));

            sp->server->allocated -= extra * 4;

#ifdef HEAP_DBG
            FS_PRINTF(("check_heap after fs__realloc(1)\n"));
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
        blk = LP_TO_BLOCK(p + num);
        unlink_block(sp, blk);
        if (sp->error)
            return NULL;

        /* expand forward into it */
        grown += next_num;
        p[0] = p[grown - 1] = grown | BLOCK_IN_USE;

        sp->server->allocated += next_num * 4;
    }
    else if (num + prev_num >= new_num)
    {
        void *udst, *usrc;
        /*  unlink bak free block */
        blk = LP_TO_BLOCK(p - prev_num);
        unlink_block(sp, blk);
        if (sp->error)
            return NULL;

        /* expand backward and copy */
        grown += prev_num;
        udst = LP_TO_USER(p - prev_num);
        usrc = LP_TO_USER(p);
        if (udst && usrc)
        {
            SYS_MEMMOVE(udst, usrc, user_size);        /* regions overlap: use memmove() NOT memcpy() */
        }
        p -= prev_num;
        p[0] = p[grown - 1] = grown | BLOCK_IN_USE;

        sp->server->allocated += prev_num * 4;
    }
    else if (num + prev_num + next_num >= new_num)
    {
        void *udst, *usrc;
        /* unlink fwd free block */
        blk = LP_TO_BLOCK(p + num);
        unlink_block(sp, blk);
        if (sp->error)
            return NULL;

        /* unlink bak free block */
        blk = LP_TO_BLOCK(p - prev_num);
        unlink_block(sp, blk);
        if (sp->error)
            return NULL;

        /* expand forward+backward and copy */
        grown += (prev_num + next_num);
        udst = LP_TO_USER(p - prev_num);
        usrc = LP_TO_USER(p);
        if (udst && usrc)
        {
            SYS_MEMMOVE(udst, usrc, user_size);        /* regions overlap: use memmove() NOT memcpy() */
        }
        p -= prev_num;
        p[0] = p[grown - 1] = grown | BLOCK_IN_USE;

        sp->server->allocated += (prev_num + next_num) * 4;
    }
    else /* can't expand the block ... do the malloc-copy-free thing */
    {
        r = fs__malloc(sp, bytes);
        if (r)
        {
            SYS_MEMCPY(r, user, user_size);
            fs__free(sp, user);
        }
#ifdef HEAP_DBG
        FS_PRINTF(("check_heap after fs__realloc(2)\n"));
        check_heap(sp);
#endif
        return r;
    }
    /* block has been expanded ... probably by too much. */
    extra = grown - new_num;
    if (extra >= MIN_BLOCK_SIZE)
    {
        /* return front to user */
        p[0] = p[new_num - 1] = new_num | BLOCK_IN_USE;
        SET_DEAD(p, new_num);
        r = LP_TO_USER(p);

        /* return the rest to the heap */
        p += new_num;
        p[0] = p[extra - 1] = extra;
        add_block(sp, LP_TO_BLOCK(p));

        sp->server->allocated -= extra * 4;
    }
    else
    {
        SET_DEAD(p, grown);
        r = LP_TO_USER(p);
    }

#ifdef HEAP_DBG
    FS_PRINTF(("check_heap after fs__realloc(3)\n"));
    check_heap(sp);
#endif

    return r;
}

#ifdef BLOCK_SIZE

/***********************************************************************
 * return the size of a user (IN_USE) pointer -- count of 32 bit words
 * you want bytes -- multiply by 4
 */
FS_ULONG __block_size(FS_STATE *sp, void *user)
{
    FS_ULONG *p;
#ifdef HEAP_DBG
    check_ptr(sp, user);
    if (sp->error)
        return 0;
#endif
    p = USER_TO_LP(user);
    return p[0] & ~BLOCK_IN_USE;
}

#endif /* BLOCK_SIZE */

/*lint +e587  Warning 587: Warning -- Predicate '==' can be pre-determined and always evaluates to False */

#endif /* FS_INT_MEM */
