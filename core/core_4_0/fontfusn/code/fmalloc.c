/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Font Fusion interface
*  Task/Module Name    :  More efficient substitute for core memory allocation API
*  File Name           :  fmalloc.c
*  Author              :  Steve Taylor
*  Originated          :  C Baudouin (DBMAN/smem.c)
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   TAYLORST  $$Date:   Mar 02 2000 14:15:06  $
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* for memcpy */
#include "type.h"
#include "apitype.h"

/* SteveT: define this to use the standard RTL version of malloc */
/*#if defined(_WINDOWS) && defined(_DEBUG)
#define USE_MALLOC
#else
#undef USE_MALLOC
#endif*/

#ifdef OUTPUT_DEBUG_INFO
extern void cli_print(char *fmt, ...);
#include <stdio.h>
static size_t dbg_fmemcount=0;
static size_t dbg_fmemalloc=0;
static size_t dbg_fmemhigh=0;
static size_t dbg_fmemlargest=0;
#endif /* OUTPUT_DEBUG_INFO */

#if defined(USE_MALLOC)
#if !defined(_WIN32)
static size_t _msize( void *memblock )
{
    return 0;
}
#else
extern size_t _msize( void *memblock );
#endif
#endif

#ifndef USE_MALLOC

#define MEMSIZE     ((size_t)(280 * 1024))    /* 280 kBytes */
static void *fmalloc_memory[MEMSIZE/(size_t)sizeof(void *)];
static void *fmalloc_buffer_base = fmalloc_memory;
static void *fmalloc_buffer_top = fmalloc_memory + (MEMSIZE/((size_t)sizeof(void *))); 

/* memory Header */

typedef struct mem_header
{
    struct mem_header *next_m_head;
    size_t size;
} MEM_HEADER;

static MEM_HEADER *fmalloc_free_list;
static BOOLEAN fmalloc_Initialised=FALSE;

static void FMALLOC_initialise(void);

#define MEM_ADDPTR(p, offset) ((MEM_HEADER *)((void **)(p) + (offset)))
#define MEM_SUBPTR(p, offset) ((MEM_HEADER *)((void **)(p) - (offset)))

/***************************************************************************
 Name:          FMALLOC_initialise
 Function:      Inititialises memory pool, Note amount of bytes available
                per pool = NBLOCKS * (size_t)sizeof(void *), NBLOCKS <= 65534
 Parameters:    m_store:
                memory (void *m_array[NBLOCKS]), size: (NBLOCKS)
 Changes:       *
 Returns:       *
 ***************************************************************************/

static void FMALLOC_initialise(void)
{
    MEM_HEADER *p;
    size_t size = MEMSIZE/(size_t)sizeof(void *);

    memset(fmalloc_memory, 0xFA, size); /* SteveT: 'tag' unused memory */

    p = (MEM_HEADER *)fmalloc_memory;
    p->next_m_head = p;
    p->size = size;
    fmalloc_free_list = p;
}
#endif /* USE_MALLOC */

/* STB definitions of standard memory management routines: */
void *FONT_malloc(size_t size)
{
    void *ptr;
#ifdef USE_MALLOC
    ptr = malloc(size);
#ifdef OUTPUT_DEBUG_INFO
    if (ptr)
    {
        dbg_fmemalloc+=size;
        dbg_fmemcount++;
    }
#endif /* OUTPUT_DEBUG_INFO */
#else /* !USE_MALLOC */
    MEM_HEADER *p, *pp, *bestpp;
    size_t nblocks, bestsize;

    if (!fmalloc_Initialised)
    {
        FMALLOC_initialise();
        fmalloc_Initialised=TRUE;
    }

    nblocks = ((size_t)(size + (size_t)sizeof(MEM_HEADER) + (size_t)sizeof(void *) - 1) / (size_t)sizeof(void *));
    /* Find smallest area to fit block in */
    pp = fmalloc_free_list;
    bestpp = NULL;
    bestsize = (size_t)-1;
    do
    {
       p = pp->next_m_head;
       if (p->size >= nblocks && p->size < bestsize)
       {
           bestpp = pp;
           bestsize = p->size;
           if (p->size == nblocks) break;  /* Found exact fit */      
       }
       pp = p;
    }    
    while(pp != fmalloc_free_list);

    if (bestpp == NULL)
    {
        pp=NULL;
    }
    else
    {
        p = bestpp->next_m_head;

        if (p->size <= (nblocks + ((size_t)sizeof(MEM_HEADER) - 1) / (size_t)sizeof(void *))) 
        {
             if (p == p->next_m_head) return(NULL);  /* Do not remove last free block */
             nblocks = p->size; 
             bestpp->next_m_head = p->next_m_head;
             pp = p;
        }
        else
        {
            p->size -= nblocks;
            pp = MEM_ADDPTR(p, p->size);
        }

        pp->size = nblocks;
        pp->next_m_head = NULL;
        fmalloc_free_list = bestpp;
    }

#ifdef OUTPUT_DEBUG_INFO
    if (pp)
    {
        dbg_fmemcount++;
        dbg_fmemalloc+=((pp->size * (size_t)sizeof(void *)) - (size_t)sizeof(MEM_HEADER));
    }
#endif

	if( pp != NULL )
	{
		/* Mangle pointer as it points to MEM_HEADER */
		ptr = (void *)MEM_ADDPTR(pp, (size_t)(sizeof(MEM_HEADER)/sizeof(void *)));
		memset(ptr, 0xdd, (size_t)size);
	}
	else
	{
		ptr = NULL;
	}
#endif /* USE_MALLOC */

#ifdef OUTPUT_DEBUG_INFO
    if (dbg_fmemhigh < dbg_fmemalloc)
        dbg_fmemhigh = dbg_fmemalloc;
    if (size>dbg_fmemlargest)
        dbg_fmemlargest=size;
#endif /* OUTPUT_DEBUG_INFO */
    if (ptr)
    {
        return ptr;
    }
    else
    {
#ifdef OUTPUT_DEBUG_INFO
        cli_print("FONT_malloc(%d) failed!\n", size);
#endif
        return NULL; /* for a breakpoint */
    }
}

void FONT_free(void *memblock)
{
    size_t size;
#ifdef USE_MALLOC
    size=_msize(memblock);
    free(memblock);
#ifdef OUTPUT_DEBUG_INFO
    dbg_fmemalloc-=size;
    dbg_fmemcount--;
#endif
#else /* !USE_MALLOC */
    MEM_HEADER *mhead;
	MEM_HEADER *p, *mptr_end;

    if (fmalloc_Initialised)
    {
        if (memblock)
        {
            /* Mangle pointer as it points to MEM_HEADER */
            mhead=MEM_SUBPTR(memblock, (size_t)(sizeof(MEM_HEADER)/sizeof(void *)));
            size=((mhead->size * (size_t)sizeof(void *))-(size_t)sizeof(MEM_HEADER));

	        if (mhead < (MEM_HEADER *)fmalloc_buffer_base || mhead >= (MEM_HEADER *)fmalloc_buffer_top)
	        {
		        return;
	        }
	        
	        /* Locate free list before and after block */
	        for (p = fmalloc_free_list; !(mhead > p && mhead < p->next_m_head); p = p->next_m_head)
		        if (p >= p->next_m_head && (mhead > p || mhead < p->next_m_head)) break;

	        mptr_end = MEM_ADDPTR(mhead, mhead->size);
	        if (mptr_end > (MEM_HEADER *)fmalloc_buffer_top)
	        {
		        return;
	        }
	        
	        if (mhead < p) /* p must point to the rightmost free block. */
	        {
		        if (mptr_end > p->next_m_head) 
		        {
			        /* The section extends into the next free area. */
			        return; 	
		        }	
	        }
	        else if (mhead > p) 
	        {
		        if ((p < p->next_m_head) && (mptr_end > p->next_m_head))
		        {
			        /* The section extends into the next free area. */
			        return;
		        }	
	        }
	        else
	        {
		        /* mhead is equal to p; but this is impossible since p marks a free zone. */
		        return;
	        }
    
	        /* Merge block with lower block if possible */
	        if (MEM_ADDPTR(p, p->size) == mhead)
	        {
		        p->size += mhead->size;
		        mhead = p;
	        }
	        else
	        {
		        mhead->next_m_head = p->next_m_head;
		        p->next_m_head = mhead;
	        }

	        /* Merge block with upper block if possible */
	        if (mptr_end == mhead->next_m_head)
	        {
		        mhead->size += mhead->next_m_head->size;
		        mhead->next_m_head = mhead->next_m_head->next_m_head;
	        }

	        fmalloc_free_list = mhead;

            memset(memblock, 0xee, size);
#ifdef OUTPUT_DEBUG_INFO
            dbg_fmemcount--;
            dbg_fmemalloc-=size;
#endif
        }
    }
#endif /* USE_MALLOC */
}

void *FONT_realloc(void *memblock, size_t new_size)
{
    void *ptr=NULL;
#ifdef USE_MALLOC
    size_t old_size=_msize(memblock);
    ptr=realloc(memblock, new_size);
#ifdef OUTPUT_DEBUG_INFO
    if (ptr)
    {
        dbg_fmemalloc-=old_size;
        dbg_fmemalloc+=new_size;
    }
#endif /* OUTPUT_DEBUG_INFO */
#else /* !USE_MALLOC */
    size_t old_size;

    if (memblock)
    {
        /* Mangle pointer as it points to MEM_HEADER */
        MEM_HEADER *mhead=MEM_SUBPTR(memblock, (size_t)sizeof(MEM_HEADER)/(size_t)sizeof(void *));
        old_size=(mhead->size * (size_t)sizeof(void *)) - (size_t)sizeof(MEM_HEADER);
    }
    else
    {
        old_size=0;
    }

    if ((ptr=FONT_malloc(new_size))!=NULL)
    {
        if (memblock)
        {
            if (old_size)
            {
                memcpy(ptr, memblock, (size_t)((old_size < new_size) ? old_size : new_size)); /* yes - there will be crap at the end of the block... */
            }
            FONT_free(memblock);
        }
    }
#endif /* USE_MALLOC */

    if (ptr)
        return ptr;
    else
    {
#ifdef OUTPUT_DEBUG_INFO
        cli_print("FONT_realloc failed!\n");
#endif
        return NULL; /* for a breakpoint */
    }
}


