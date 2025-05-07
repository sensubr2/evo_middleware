
/* Copyright (C) 2001-2007 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_mutex.c */


#include "fs_object.h"
#include "fs_mutex.h"
#include "fs_err.h"
#include <unistd.h>

#ifdef FS_MULTI_THREAD

#if (_POSIX_VERSION >= 199506L)
#include <pthread.h>
#endif

FS_LONG FS_create_mutex(FS_STATE *sp)
{
#if (_POSIX_VERSION >= 199506L)
    FS_LONG err;
    
    sp->FS_mutex_ptr = (FS_MUTEX)malloc(sizeof(pthread_mutex_t));
    if (!sp->FS_mutex_ptr)
    {
        sp->error = ERR_MALLOC_FAIL;
        return sp->error;
    }
    err = pthread_mutex_init((pthread_mutex_t *)sp->FS_mutex_ptr, NULL);
    if (err)
    {
        sp->error = ERR_MUTEX_CREATE;
        switch (err)
        {
        case EAGAIN:
#ifdef FS_DEBUG
            FS_PRINTF(("\n System resources (other than memory) are unavailable."));
#endif
            break;

        case EINVAL:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Attr does not refer to a valid condition variable attribute object."));
#endif
            break;

        case EFAULT:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Mutex or attr is an invalid pointer."));
#endif
            break;

        case ENOMEM:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Insufficient memory exists to initialize the mutex."));
#endif
            break;
        }
        return sp->error;
    }
    sp->error = SUCCESS;
#else

#ifdef FS_DEBUG
    FS_PRINTF(("\n FS_create_mutex() error - POSIX threads not supported"));
#endif

    sp->error = ERR_POSIX_THREADS_NOT_SUPP;

#endif

    return sp->error;
}

FS_LONG FS_obtain_mutex(FS_STATE *sp)
{
#if (_POSIX_VERSION >= 199506L)
    long err;

    err = pthread_mutex_lock((pthread_mutex_t *)sp->FS_mutex_ptr);
    if (err)
    {
        switch (err)
        {
        case EINVAL:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Mutex is not an initialized mutex."));
#endif
            break;

        case EFAULT:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Mutex is an invalid pointer."));
#endif
            break;

        case EDEADLK:
#ifdef FS_DEBUG
            FS_PRINTF(("\n The mutex type is PTHREAD_MUTEX_ERRORCHECK and an attempt was made to relock the mutex."));
#endif
            break;
        }
    }
    return err;

#else

#ifdef FS_DEBUG
    FS_PRINTF(("\n FS_obtain_mutex() error - POSIX threads not supported"));
#endif

    return (FS_LONG)ERR_POSIX_THREADS_NOT_SUPP;

#endif
}

FS_LONG FS_release_mutex(FS_STATE *sp)
{
#if (_POSIX_VERSION >= 199506L)
    FS_LONG err;

    err = pthread_mutex_unlock((pthread_mutex_t *)sp->FS_mutex_ptr);
    if (err)
    {
        switch (err)
        {
        case EINVAL:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Mutex is not an initialized mutex."));
#endif
            break;

        case EFAULT:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Mutex is an invalid pointer."));
#endif
            break;

        case EPERM:
#ifdef FS_DEBUG
            FS_PRINTF(("\n The calling thread does not own the mutex."));
#endif
            break;
        }
    }
    return err;

#else

#ifdef FS_DEBUG
    FS_PRINTF(("\n FS_release_mutex() error - POSIX threads not supported"));
#endif

    return (FS_LONG)ERR_POSIX_THREADS_NOT_SUPP;

#endif
}

FS_LONG FS_delete_mutex(FS_STATE *sp)
{
#if (_POSIX_VERSION >= 199506L)
    FS_LONG err;

    err = pthread_mutex_destroy((pthread_mutex_t *)sp->FS_mutex_ptr);
    if (err)
    {
        switch (err)
        {
        case EINVAL:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Mutex is not an initialized mutex."));
#endif
            break;

        case EFAULT:
#ifdef FS_DEBUG
            FS_PRINTF(("\n Mutex is an invalid pointer."));
#endif
            break;

        case EBUSY:
#ifdef FS_DEBUG
            FS_PRINTF(("\n The mutex is locked or in use by another thread."));
#endif
            break;
        }
    }
    free(sp->FS_mutex_ptr);

    sp->FS_mutex_ptr = (FS_MUTEX)0;

    return err;

#else

#ifdef FS_DEBUG
    FS_PRINTF(("\n FS_delete_mutex() error - POSIX threads not supported"));
#endif

    return (FS_LONG)ERR_POSIX_THREADS_NOT_SUPP;

#endif
}

#endif /* FS_MULTI_THREAD */
