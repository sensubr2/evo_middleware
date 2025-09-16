/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : evo_mtrace.c
 *       Author       : shrinivask,
 *       Created      : 05/18/2015 09:36:58 AM
 *       Originated   :
 *       Description  : mtrace / malloc tracer for Evolution stack
 *
 ******************************************************************************/
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <malloc.h>
#include <assert.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <execinfo.h>
#include <pthread.h>

#include <signal.h>

#include <features.h>

#include <time.h>

/*

sample trace file
=================

= Start
@ ./mor_epg_PROJ:[0x4006ae] + 0x6bd1460 0xa
@ ./mor_epg_PROJ:[0x400720] + 0x6bd1480 0x64
@ ./mor_epg_PROJ:[0x400732] < 0x6bd1460
@ ./mor_epg_PROJ:[0x400732] > 0x6bd14f0 0x80
@ ./mor_epg_PROJ:[0x400745] + 0x6bd1580 0x78
@ ./mor_epg_PROJ:[0x40078d] - 0x6bd1480
= End

trace file symbol information

'+'     = allocation with malloc / calloc
'-'     = deallocation with free
'<'     = heap address deallocated with realloc
'>'     = new heap address i,e allocated with realloc

*/

static void *(*f_orig_malloc)(size_t size);
static void  (*f_orig_free)(void *ptr);
static void *(*f_orig_realloc)(void *ptr, size_t size);
static void *(*f_orig_calloc)(size_t num, size_t size);

#ifndef __UCLIBC__
extern void *(__libc_malloc)(size_t size);
#else
extern void *(__uc_malloc)(size_t size);
#endif

void __attribute__ ((constructor)) evo_init( void );
void __attribute__ ((destructor)) evo_clean( void );

#define DEMANGLECXX

static FILE *_mallstream = NULL;
static const char _mallenv[]= "MALLOC_TRACE";

/*
 * Demangling functions are calling malloc(). Do not trace these allocations
 * (infinite loop).
 */
#ifndef __cplusplus
typedef enum {false, true} bool;
#endif
static __thread bool _in_trace = false;

static bool init = true;

/*
 *  Trace buffer - configuration.
 */
#define STACK_DEPTH                 (6)             /* stack frames to log for backtrace            */
#define MAX_STACK_INFO_STR_LEN      (100)           /* stack info prefix and postfix total length   */
#define MAX_STACK_ADDR_STR_LEN      (15)            /* string length of address (in hex) fer stack  */
/* result - total print buffer size */
#define MAX_PRINT_BUFFER_SZ         (MAX_STACK_INFO_STR_LEN + (STACK_DEPTH * MAX_STACK_ADDR_STR_LEN))

typedef struct {
    void *stack[STACK_DEPTH];
    void *caller;
    int stack_depth;
} evo_mtr_stack_t;

typedef enum {
    EVO_MTR_UNDEFINED,
    EVO_MTR_MALLOC,                                     /* Trace operation is malloc */
    EVO_MTR_CALLOC,                                     /* Trace operation is calloc */
    EVO_MTR_REALLOC,                                    /* Trace operation is realloc */
    EVO_MTR_FREE                                        /* Trace operation is free */
} evo_mtr_operation_t;                                  /* memory tace operation */

/* data for malloc / calloc */
typedef struct {
    void                       *p_address;              /* allocated address */
    size_t                      size;                   /* allocated size */
} evo_alloc_data_t;                                     /* used for both malloc and  calloc */

/* data for realloc */
typedef struct {
    void                       *p_address;              /* pointer to be reallocated */
    void                       *p_realloc;              /* reallocated address */
    size_t                      size;                   /* reallocated size */
} evo_relloc_data_t;                                    /* realloc */

/* data for free */
typedef struct {
    void                       *p_address;              /* address to free up */
} evo_free_data_t;

typedef struct {
    evo_mtr_operation_t         m_operation;           /* mtrace operation */
    union {
        evo_alloc_data_t       *evo_alloc_data;         /* data holder for allocation */
        evo_relloc_data_t      *evo_realloc_data;       /* data holder for re allocation */
        evo_free_data_t        *evo_free_data;          /* data holder for free */
    } hdr;
} evo_mtrace_data_t;

static void dump_trace_info(evo_mtr_stack_t *mtrace, evo_mtrace_data_t *trace_data)
{
    char print_buffer[MAX_PRINT_BUFFER_SZ] = { 0 };
    int sz = MAX_PRINT_BUFFER_SZ;
    int write_idx = 0;
    int i = 0;
    evo_alloc_data_t *p_alloc_data = NULL;
    evo_relloc_data_t *p_realloc_data = NULL;
    evo_free_data_t *p_free_data = NULL;

    if (NULL == _mallstream)
    {
        return;
    }

    if (mtrace->stack_depth - 1 == 1) {
        /* internal malloc & operations for relloc */
        return;
    }

    switch (trace_data->m_operation)
    {
        /* malloc and calloc are treated equivalently! */
        case EVO_MTR_MALLOC:
        case EVO_MTR_CALLOC:
            p_alloc_data = trace_data->hdr.evo_alloc_data;
            write_idx += snprintf (print_buffer + write_idx, sz - write_idx, "@ [%p] ",
                                   mtrace->caller);
            write_idx += snprintf (print_buffer + write_idx, sz - write_idx, "+ %p %#zx\n",
                                   p_alloc_data->p_address, p_alloc_data->size);
            break;
        case EVO_MTR_REALLOC:
            p_realloc_data = trace_data->hdr.evo_realloc_data;
            write_idx += snprintf (print_buffer + write_idx, sz - write_idx, "@ [%p] ",
                                   mtrace->caller);
            write_idx += snprintf (print_buffer + write_idx, sz - write_idx, "< %p\n",
                                   p_realloc_data->p_address);
            write_idx += snprintf (print_buffer + write_idx, sz - write_idx, "@ [%p] ",
                                   mtrace->caller);
            write_idx += snprintf (print_buffer + write_idx, sz - write_idx, "+ %p %#zx\n",
                                   p_realloc_data->p_realloc, p_realloc_data->size);
            break;
        case EVO_MTR_FREE:
            p_free_data = trace_data->hdr.evo_free_data;
            write_idx += snprintf (print_buffer + write_idx, sz - write_idx, "@ [%p] ",
                                   mtrace->caller);
            write_idx += snprintf (print_buffer + write_idx, sz - write_idx, "- %p\n",
                                   p_free_data->p_address);
            break;
        default:
            break;
    }

    write_idx += snprintf(print_buffer + write_idx, sz - write_idx, "**[ Stack: %u\n",
                          mtrace->stack_depth - 1);

    /* skip the first stack frame */
    for (i = 1; i< mtrace->stack_depth; i++)
    {
        write_idx += snprintf(print_buffer + write_idx, sz - write_idx, "[%p]\n",
                              mtrace->stack[i]);
    }

    write_idx += snprintf(print_buffer + write_idx, sz - write_idx, "**] Stack\n\n");

    fprintf(_mallstream, "%s", print_buffer);
    fflush(_mallstream);
}

void free(void * ptr)
{
    bool oldval = false;
    evo_mtr_stack_t mtr = { {NULL} };
    evo_mtrace_data_t trace_data = { 0 };
    evo_free_data_t free_data = { NULL };

    if (ptr == NULL)
        return;

    if (!f_orig_free)
    {
        evo_init();
    }

    if (!_mallstream) {
        (f_orig_free)(ptr);
        return;
    }

    /* The alloc/free operation is a result of the API calls we make to resolve
     * symbols while in a mem trace on this thread.  Do not log this.
     */
    oldval = __sync_val_compare_and_swap(&_in_trace, false, true);
    if (false == oldval)
    {
        assert(oldval == false && _in_trace == true);

        trace_data.m_operation = EVO_MTR_FREE;
        free_data.p_address = ptr;
        trace_data.hdr.evo_free_data = &free_data;

        mtr.stack_depth = backtrace(mtr.stack, STACK_DEPTH);
        mtr.caller = mtr.stack[1];

        dump_trace_info(&mtr, &trace_data);

        oldval = __sync_val_compare_and_swap(&_in_trace, true, false);
        assert(oldval == true && _in_trace == false);
    }

    f_orig_free (ptr);
}

void * malloc (size_t size)
{
    evo_mtrace_data_t trace_data = { 0 };
    evo_alloc_data_t alloc_data = { NULL };
    bool oldval = false;
    evo_mtr_stack_t mtr = { {NULL} };

    if (!f_orig_malloc)
    {
        evo_init();
    }

    if (!_mallstream)
    {
        return (f_orig_malloc)(size);
    }

    trace_data.m_operation = EVO_MTR_MALLOC;
    alloc_data.p_address = (void *) (f_orig_malloc)(size);
    alloc_data.size = size;

    trace_data.hdr.evo_alloc_data = &alloc_data;

    oldval = __sync_val_compare_and_swap(&_in_trace, false, true);
    if (false == oldval)
    {
        assert(oldval == false && _in_trace == true);

        mtr.stack_depth = backtrace(mtr.stack, STACK_DEPTH);
        mtr.caller = mtr.stack[1];
        dump_trace_info(&mtr, &trace_data);

        oldval = __sync_val_compare_and_swap(&_in_trace, true, false);
        assert(oldval == true && _in_trace == false);
    }

    return (alloc_data.p_address);
}

void * calloc(size_t num, size_t size)
{
    evo_mtrace_data_t trace_data = { 0 };
    evo_alloc_data_t alloc_data = { NULL };
    bool oldval = false;
    evo_mtr_stack_t mtr = { {NULL} };

    /* This is to address init time dlsym crash for calloc.                     */
    /* Overriding calloc requires dlsym call to find address of calloc. dlsym   */
    /* internally uses calloc to parse through shared libs so catch 22.         */
    /* solution :-                                                              */
    /* If init is true i,e f_orig_calloc  is not mapped, use libc / uClibc      */
    /* internal allocation routines. interal calloc routines are intensionally  */
    /* not used as it again calls malloc.                                       */
    if (init == true)
    {
#ifndef __UCLIBC__
        char *p = __libc_malloc(num * size);
#else
        char *p = __uc_malloc(num * size);
#endif
        memset (p, 0x00, num * size);
        return p;
    }

    if (!f_orig_calloc)
    {
        evo_init();
    }

    if (!_mallstream)
    {
        return (f_orig_calloc)(num, size);
    }

    trace_data.m_operation = EVO_MTR_CALLOC;
    alloc_data.p_address = (void *) (f_orig_calloc)(num, size);
    alloc_data.size = num * size;

    trace_data.hdr.evo_alloc_data = &alloc_data;

    oldval = __sync_val_compare_and_swap(&_in_trace, false, true);
    if (false == oldval)
    {
        assert(oldval == false && _in_trace == true);

        mtr.stack_depth = backtrace(mtr.stack, STACK_DEPTH);
        mtr.caller = mtr.stack[1];

        dump_trace_info(&mtr, &trace_data);

        oldval = __sync_val_compare_and_swap(&_in_trace, true, false);
        assert(oldval == true && _in_trace == false);
    }

    return (alloc_data.p_address);

}

void* realloc (void* ptr, size_t size)
{
    evo_mtrace_data_t trace_data = { 0 };
    evo_relloc_data_t realloc_data = { NULL };
    bool oldval = false;
    evo_mtr_stack_t mtr = { {NULL} };

    if (!f_orig_realloc)
    {
        evo_init();
    }

    if (!_mallstream)
    {
        return (f_orig_realloc)(ptr, size);
    }

    trace_data.m_operation = EVO_MTR_REALLOC;
    realloc_data.p_address = ptr;
    realloc_data.p_realloc = (void *) (f_orig_realloc)(ptr, size);
    realloc_data.size = size;

    trace_data.hdr.evo_realloc_data = &realloc_data;

    oldval = __sync_val_compare_and_swap(&_in_trace, false, true);
    if (false == oldval)
    {
        assert(oldval == false && _in_trace == true);

        mtr.stack_depth = backtrace(mtr.stack, STACK_DEPTH);
        mtr.caller = mtr.stack[1];

        dump_trace_info(&mtr, &trace_data);

        oldval = __sync_val_compare_and_swap(&_in_trace, true, false);
        assert(oldval == true && _in_trace == false);
    }

    return (realloc_data.p_realloc);
}

void evo_mtrace (void)
{
    char *mallfile;
    FILE *mallstream = NULL;

    printf("mtrace() substitute for Evolution\n");

    /* Don't panic if we're called more than once.  */
    if (_mallstream != NULL)
        return;

    mallfile = getenv (_mallenv);

    if (mallfile != NULL)
    {
        mallstream = fopen (mallfile, "w");

        if (mallstream != NULL)
        {
            /* Make sure we close the file descriptor on exec.  */
            int flags = fcntl (fileno (mallstream), F_GETFD, 0);
            if (flags >= 0)
            {
                flags |= FD_CLOEXEC;
                fcntl (fileno (mallstream), F_SETFD, flags);
            }

            fprintf (mallstream, "= Start\n");
            _mallstream = mallstream;
        }
    }
}

void evo_muntrace (void)
{
    if (_mallstream == NULL)
      return;

    fprintf (_mallstream, "= End\n");
    fclose (_mallstream);
    _mallstream = NULL;
}

/*
    I am not able to get the constructors working with evolution image
    however it works fine with sample programs. I suspect some driver helpers
    are using malloc with in constructors, and there is no way to prioritize them.
    see - https://sourceware.org/ml/libc-help/2009-06/msg00000.html

    Further I don't see any logs from LD_DEBUG=all on MIPS platfrom,
    so basically no way to debug this.
*/

void __attribute__ ((constructor)) evo_init( void )
{
    /* If already called, dont proceed */
    if (f_orig_malloc) {
        return;
    }

    f_orig_malloc = (void* (*)(size_t))dlsym(RTLD_NEXT, "malloc");
    f_orig_calloc = (void* (*)(size_t, size_t))dlsym(RTLD_NEXT, "calloc");
    f_orig_realloc = (void* (*)(void *, size_t))dlsym(RTLD_NEXT, "realloc");
    f_orig_free = (void (*)(void*))dlsym(RTLD_NEXT, "free");

    if ((NULL == f_orig_malloc) || (NULL == f_orig_calloc)
        || (NULL == f_orig_realloc) || (NULL == f_orig_free))
    {
        printf("evo_mtrace : [null] hooks cannot proceed\n");
        exit( 0 );
    }

    evo_mtrace();

    init = false;
}

void __attribute__ ((destructor)) evo_clean( void )
{
    evo_muntrace();
}

