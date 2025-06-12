/*
 * default memory allocator for libavutil
 * Copyright (c) 2002 Fabrice Bellard
 *
 * This file is part of FFmpeg.
 *
 * FFmpeg is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * FFmpeg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with FFmpeg; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

/**
 * @file
 * default memory allocator for libavutil
 */

#define _XOPEN_SOURCE 600

#include "config.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#if HAVE_MALLOC_H
#include <malloc.h>
#endif

#include "avutil.h"
#include "mem.h"

#if CONFIG_ANALYZE_MEM
static void addNode(char *file ,int line, void *mem, int size);
static void removeNode(void *mem, char *file ,int line);
#endif


/* here we can use OS-dependent allocation functions */
#undef free
#undef malloc
#undef realloc

#ifdef MALLOC_PREFIX

#define malloc         AV_JOIN(MALLOC_PREFIX, malloc)
#define memalign       AV_JOIN(MALLOC_PREFIX, memalign)
#define posix_memalign AV_JOIN(MALLOC_PREFIX, posix_memalign)
#define realloc        AV_JOIN(MALLOC_PREFIX, realloc)
#define free           AV_JOIN(MALLOC_PREFIX, free)

void *malloc(size_t size);
void *memalign(size_t align, size_t size);
int   posix_memalign(void **ptr, size_t align, size_t size);
void *realloc(void *ptr, size_t size);
void  free(void *ptr);

#endif /* MALLOC_PREFIX */

#define ALIGN (HAVE_AVX ? 32 : 16)

/* NOTE: if you want to override these functions with your own
 * implementations (not recommended) you have to link libav* as
 * dynamic libraries and remove -Wl,-Bsymbolic from the linker flags.
 * Note that this will cost performance. */

static size_t max_alloc_size= INT_MAX;

void av_max_alloc(size_t max){
    max_alloc_size = max;
}

/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void *av_malloc_t(unsigned int size, char *file, int line)
#else
void *av_malloc(size_t size)
#endif
{
    void *ptr = NULL;
#if CONFIG_MEMALIGN_HACK
    long diff;
#endif

    /* let's disallow possible ambiguous cases */
    if (size > (max_alloc_size-32))
        return NULL;

#if CONFIG_MEMALIGN_HACK
    ptr = malloc(size+ALIGN);
    if(!ptr)
        return ptr;
    diff= ((-(long)ptr - 1)&(ALIGN-1)) + 1;
    ptr = (char*)ptr + diff;
    ((char*)ptr)[-1]= diff;
#elif HAVE_POSIX_MEMALIGN
    if (size) //OS X on SDK 10.6 has a broken posix_memalign implementation
    if (posix_memalign(&ptr,ALIGN,size))
        ptr = NULL;
#elif HAVE_MEMALIGN
    ptr = memalign(ALIGN,size);
    /* Why 64?
       Indeed, we should align it:
         on 4 for 386
         on 16 for 486
         on 32 for 586, PPro - K6-III
         on 64 for K7 (maybe for P3 too).
       Because L1 and L2 caches are aligned on those values.
       But I don't want to code such logic here!
     */
     /* Why 32?
        For AVX ASM. SSE / NEON needs only 16.
        Why not larger? Because I did not see a difference in benchmarks ...
     */
     /* benchmarks with P3
        memalign(64)+1          3071,3051,3032
        memalign(64)+2          3051,3032,3041
        memalign(64)+4          2911,2896,2915
        memalign(64)+8          2545,2554,2550
        memalign(64)+16         2543,2572,2563
        memalign(64)+32         2546,2545,2571
        memalign(64)+64         2570,2533,2558

        BTW, malloc seems to do 8-byte alignment by default here.
     */
#else
    ptr = malloc(size);
#endif

#if CONFIG_ANALYZE_MEM
	if(ptr)
		addNode(file, line, ptr, size);
#endif

    if(!ptr && !size)
    {
#if CONFIG_ANALYZE_MEM
		ptr = av_malloc_t(1, file, line);
#else
		ptr= av_malloc(1);
#endif
    }
	
    return ptr;
}

/* AVCU_CHANGE: redefine function to track who is allocating
	                      also added the res_ptr variable and changed the function to return at the end
 */
#if CONFIG_ANALYZE_MEM
void *av_realloc_t(void *ptr, unsigned int size, char *file, int line)
#else
void *av_realloc(void *ptr, size_t size)
#endif
{
	void *res_ptr;
#if CONFIG_MEMALIGN_HACK
    int diff;
#endif

    /* let's disallow possible ambiguous cases */
    if (size > (max_alloc_size-32))
        return NULL;

#if CONFIG_MEMALIGN_HACK
    //FIXME this isn't aligned correctly, though it probably isn't needed
    if(!ptr) return av_malloc(size);
    diff= ((char*)ptr)[-1];
    ptr= realloc((char*)ptr - diff, size + diff);
    if(ptr) ptr = (char*)ptr + diff;
    return ptr;
#else
    res_ptr = realloc(ptr, size + !size);
#endif

#if CONFIG_ANALYZE_MEM	
	if(res_ptr)
	{
		if (ptr)
			removeNode(ptr, file, line);
		addNode(file, line, res_ptr, size);
	}
#endif
	return res_ptr;
}

/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void *av_realloc_f_t(void *ptr, size_t nelem, size_t elsize, char *file, int line)
#else
void *av_realloc_f(void *ptr, size_t nelem, size_t elsize)
#endif 
{
    size_t size;
    void *r;

    if (av_size_mult(elsize, nelem, &size)) {
#if CONFIG_ANALYZE_MEM		
		av_free_t(ptr, file, line);
#else
		av_free(ptr);
#endif 
        return NULL;
    }
#if CONFIG_ANALYZE_MEM
	r = av_realloc_t(ptr, size, file, line);
	if (!r && size)
		av_free_t(ptr, file, line);
#else 
    r = av_realloc(ptr, size);
    if (!r && size)
        av_free(ptr);
#endif
    return r;
}



/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void av_free_t(void *ptr, char *file, int line)
#else
void av_free(void *ptr)
#endif
{
	/* Added the condition that there is an allocated resource  */	
	if (ptr)
	{
#if CONFIG_MEMALIGN_HACK
        free((char*)ptr - ((char*)ptr)[-1]);
#else
	    free(ptr);
#endif

#if CONFIG_ANALYZE_MEM
		removeNode(ptr, file, line);
#endif
	}
}

/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void av_freep_t(void *arg, char *file, int line)
#else
void av_freep(void *arg)
#endif
{
    void **ptr= (void**)arg;
#if CONFIG_ANALYZE_MEM
	av_free_t(*ptr, file, line);
#else
	av_free(*ptr);
#endif
    *ptr = NULL;
}

/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void *av_mallocz_t(unsigned int size, char *file, int line)
#else
void *av_mallocz(size_t size)
#endif
{
#if CONFIG_ANALYZE_MEM
	void *ptr = av_malloc_t(size, file, line);
#else
	void *ptr = av_malloc(size);
#endif
    if (ptr)
        memset(ptr, 0, size);
    return ptr;
}

/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void *av_calloc_t(size_t nmemb, size_t size, char *file, int line)
#else 
void *av_calloc(size_t nmemb, size_t size)
#endif
{
    if (size <= 0 || nmemb >= INT_MAX / size)
        return NULL;
#if CONFIG_ANALYZE_MEM
	return av_mallocz_t(nmemb * size, file, line);	
#else 
	return av_mallocz(nmemb * size);
#endif 
}

/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
char *av_strdup_t(const char *s, char *file, int line)
#else
char *av_strdup(const char *s)
#endif
{
    char *ptr= NULL;
    if(s){
        int len = strlen(s) + 1;
#if CONFIG_ANALYZE_MEM
		ptr = av_malloc_t(len, file, line);
#else
		ptr = av_malloc(len);
#endif
        if (ptr)
            memcpy(ptr, s, len);
    }
    return ptr;
}

/* add one element to a dynamic array */
/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void av_dynarray_add_t(void *tab_ptr, int *nb_ptr, void *elem, char *file, int line)
#else
void av_dynarray_add(void *tab_ptr, int *nb_ptr, void *elem)
#endif 
{
    /* see similar ffmpeg.c:grow_array() */
    int nb, nb_alloc;
    intptr_t *tab;

    nb = *nb_ptr;
    tab = *(intptr_t**)tab_ptr;
    if ((nb & (nb - 1)) == 0) {
        if (nb == 0)
            nb_alloc = 1;
        else
            nb_alloc = nb * 2;
#if CONFIG_ANALYZE_MEM
	    tab = av_realloc_t(tab, nb_alloc * sizeof(intptr_t), file, line);
#else 
        tab = av_realloc(tab, nb_alloc * sizeof(intptr_t));
#endif
        *(intptr_t**)tab_ptr = tab;
    }
    tab[nb++] = (intptr_t)elem;
    *nb_ptr = nb;
}

#if CONFIG_ANALYZE_MEM
/*AVCU_CHANGE:
   determine memory usage for indexing */
extern uint32_t av_calc_indexing_memory_usage(void);
extern void notiy_memory_peak(void);

#define REDUCE_MEM_TRACKING_DEBUG


/********************************************
 * memory tracking link list data structure *
 ********************************************/
typedef struct memNode_s
{
	char *file;
	int  line;
	void *mem;
	int  size;
	struct memNode_s *next;
}memNode_t;



/**********************************
 * memory tracking link list head *
 **********************************/
static memNode_t *m_firstNode = 0;
unsigned long m_memInUse = 0;
unsigned long m_max_mem_used = 0;


/**************************************
 * memory tracking link list routines *
 **************************************/
static void addNode(char *file ,int line, void *mem, int size)
{
 	memNode_t *p; 

	p = malloc(sizeof(memNode_t));
	p->file = file;
	p->line = line;
	p->mem  = mem;
	p->size = size;
	p->next = m_firstNode;
	m_firstNode = p;

	m_memInUse += size;
	if(m_memInUse > m_max_mem_used)
	{
		m_max_mem_used = m_memInUse;
		av_log(NULL, AV_LOG_ERROR, "<<<< change in m_max_mem_used = %d>>>> \n", m_max_mem_used);
		notiy_memory_peak();
	}
#ifndef	REDUCE_MEM_TRACKING_DEBUG
	av_log(NULL, AV_LOG_ERROR, "+++ Node has been added : f - %s, line - %d, MEM(%#x), size - %d, m_memInUse - %d\n", p->file, p->line, (unsigned long)mem, p->size, m_memInUse);
#endif
}



static void removeNode(void *mem, char *file ,int line)
{
	int hasFound = 0;
	memNode_t *p,*prev=0;

	for(p = m_firstNode; p!=0 ;p=p->next)
	{
		if(p->mem == mem)
		{
			hasFound = 1;
			m_memInUse -= p->size;
#ifndef	REDUCE_MEM_TRACKING_DEBUG
			av_log(NULL, AV_LOG_ERROR, "--- Node has been removed : f - %s, line - %d, MEM(%#x), size - %d, m_memInUse - %d\n", file, line, (unsigned long)mem, p->size, m_memInUse);
#endif
		if(prev)
			{
				prev->next = p->next;
			}
			else
			{
				m_firstNode	 = m_firstNode->next;
			}

			free(p);
			break;
		}
		prev = p;
	}

	if(hasFound == 0)
	{
		av_log(NULL, AV_LOG_ERROR, "!!!!! mem node MEM(%#x) didn't found\n", mem);
	}
}

/*************************************************
 * in TEST mode,  print out memory usage summary *
 *************************************************/

 /*function prototype - erquired for BCM toolchain */
void PrintNodes(void);

void PrintNodes(void)
{

	int sum = 0;
	memNode_t *p;

	for(p = m_firstNode; p!=0 ;p=p->next)
	{
	    av_log(NULL, AV_LOG_ERROR, "Size(%d) File(%s):L(%d) MEM(%#x)\n\r",p->size,p->file,p->line,p->mem);					
		sum += p->size;
	}
	av_log(NULL, AV_LOG_ERROR, "Memory in use(%d)\n\r",sum);
}

#endif


