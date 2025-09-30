/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>

#include "bitops.h"
#include "ums_test.h"

#include "th_thread.h"

/* Simple Pthread wrapper */

/* For now, we support 32 threads */
static pthread_t f_thread[32];

static uint32_t f_thread_bitmap = 0u;
static sem_t f_bitmap_sem;

static bool f_sem_init = false;

static int alloc_thread(void)
{
    int t;

    /* lock */
    sem_wait(&f_bitmap_sem);

    t = get_ls_set_bit_32(~f_thread_bitmap);

    if (t < 32)
    {
        f_thread_bitmap |= 1u << t;
    }
    else
    {
        t = -1; /* err */
    }

    /* unlock */
    sem_post(&f_bitmap_sem);

    return t;
}

static void free_thread(int t)
{

    /* lock */
    sem_wait(&f_bitmap_sem);

    f_thread_bitmap &= ~(1u << t);

    /* unlock */
    sem_post(&f_bitmap_sem);
}

int thread_start(void *(*fn)(void *), void *arg)
{
    int err;
    int t;

    if (!f_sem_init)
    {
        sem_init(&f_bitmap_sem, 0, 1);
        f_sem_init = true;
    }

    t = alloc_thread();

    if (t >= 0)
    {
        /* If we need to, add pthread attr stuff here */

        err = pthread_create(&f_thread[t], NULL, fn, arg);
        if (!err)
        {
            err = t;
        }
        else
        {
            DBG(("Failed to spawn thread (Error %d)\n", err));
        }
    }
    else
    {
        err = -1;
    }

    /* return -ve error number, or positive thread identifier. */
    return err;
}

void thread_join(int thread_id)
{
    int err;
    void *val;

    err = pthread_join(f_thread[thread_id], &val);

    switch (err)
    {
    case ESRCH:
    case 0:
        free_thread(thread_id);
        break;

    case EDEADLK:
    case EINVAL:
    default:
        DBG(("Failed to join thread %d", thread_id));
        break;
    }

    /* If no more threads, destroy sem */
    if (!f_thread_bitmap)
    {
        sem_destroy(&f_bitmap_sem);
        f_sem_init = false;
    }

    return;
}
