
#include <stdio.h>
#include <stdarg.h>
#include <termio.h>
#include <errno.h>
#include <unistd.h>

/* uCos include files */
#include "type.h"
#include "ucos.h"
#include "ucosdrv.h"
#include "ucospriv.h"


#ifdef MIPS_SDE5
typedef struct SP{
    pthread_mutex_t *source;
    pthread_mutexattr_t attr;
    BOOLEAN allocated;
    BOOLEAN deferredInit;
    OS_EVENT * pOsEvent;    
}SP;
#else
typedef struct SP{
    int source;
    int used;
    int flag;
}SP;
#endif

#define MAX_MUTEX_SIZE 1024
static struct SP sp[MAX_MUTEX_SIZE];
static int first_time = 1;

extern BOOLEAN OSRunning;

#if 0
int getpagesize()       /* memory page size */
{
    return(0x1000);
}
#endif

#ifdef MIPS_SDE5
int pthread_mutex_init (pthread_mutex_t *source, const pthread_mutexattr_t *attr)
{
    int i;

    if (first_time) {
        /* Initialize our mutex array */
        for (i=0; i<MAX_MUTEX_SIZE; i++) {
            sp[i].source = NULL;
            sp[i].allocated = FALSE;
            sp[i].deferredInit = FALSE;
            sp[i].pOsEvent = NULL;
        }
        first_time = 0;
        i = 0;
    } else {
        for (i=0; i<MAX_MUTEX_SIZE; i++) {
            if (!sp[i].allocated) {
                break;
            }    
        }
    }

    if (i<MAX_MUTEX_SIZE){      /*found empty one*/
        sp[i].allocated = TRUE;
        sp[i].source = source;
        memcpy(&((sp[i].source)->mx_mxa),  attr, sizeof(pthread_mutexattr_t));
        memcpy(&(sp[i].attr),  attr, sizeof(pthread_mutexattr_t));
        if (OSRunning) {
            sp[i].pOsEvent = OSSemCreate(1);
        } else {
            sp[i].deferredInit = TRUE;
        }
    } else {
        printf("Mutex init failure!!\n");
    }

    return 0;
}

int pthread_mutex_lock (pthread_mutex_t *source)
{
    int i;
    UBYTE ucosErr;

    for (i=0; i<MAX_MUTEX_SIZE; i++){
        if (sp[i].source == source)
            break;
    }

    if (i == MAX_MUTEX_SIZE){      /*not found, maybe no init?*/
        return 1;
    }

    /* If the OS isn't running, there's no multi-tasking, so 
       no problem
    */
    if (!OSRunning) {
        return 0;
    }

    /* We may have had to defer initialization of the semaphore
       if the OS wasn't ready. If this is the first time we
       see the deferredInit flag, init our semaphore and lock it.
    */
    if (sp[i].deferredInit) {
        sp[i].pOsEvent = OSSemCreate(1);
        if (sp[i].pOsEvent == NULL) {
            return 1;
        }
        sp[i].deferredInit = FALSE;
    }
    
    OSSemPend(sp[i].pOsEvent, 0, &ucosErr);

    if (ucosErr != OS_NO_ERR) {
        return 1;
    }

    return 0;
}

int pthread_mutex_trylock (pthread_mutex_t *a)
{
    return 0;
}

int pthread_mutex_unlock (pthread_mutex_t *source)
{
    int i;

    for (i=0; i<MAX_MUTEX_SIZE; i++){
        if (sp[i].source == source)
            break;
    }
    if (i == MAX_MUTEX_SIZE){      /*not found, maybe no init?*/
        return 1;
    }

    /* If the OS isn't running, there's no multi-tasking, so 
       no problem
    */
    if (!OSRunning) {
        return 0;
    }

    if (sp[i].pOsEvent == NULL) {
        /* Somehow we got called to unlock a mutex that hasn't been 
           initialized. Was this mutex locked before the OS was
           started, and unlocked afterward?
        */
        printf("Mutex unlock failure!!\n");
        return 1;
    }

    OSSemPost(sp[i].pOsEvent);

    return 0;
}

int pthread_mutexattr_init (pthread_mutexattr_t *a)
{
    return 0;
}

int pthread_mutexattr_setname_np (pthread_mutexattr_t *a, const char *b)
{
    return 0;
}

int _pthread_once (pthread_once_t *once, void(*func)())
{

//  printf("_pthread_once  0x%x, func 0x%x\n", (int)once, (int)func);

    func();
    once->state = PTHREAD_ONCE_DONE;

    return 0;
}

/*
 * In threaded mode, return a pointer to thread-private memory of
 * the same size as, and (initially) with the same contents as 'storage'. If
 * an error occurs, the 'error' parameter is returned.
 * In single-threaded mode, no storage is allocated. Instead, a pointer
 * to storage is always returned.
 * The 'cleanfn' function of the key structure is called to free the storage.
 * If 'cleanfn' is NULL, then free() is used. This hook can be useful for
 * getting rid of memory leaks.
 */

void *  _libc_private_storage(struct _thread_private_key_struct *thread,
                          void *storage, size_t size, void *error)
{
/*    void *buf; */
/*  printf("_libc_private_storage not implement\n"); */

#if 1
    return storage;
#else
    /* free will be called by thread, we will not take care of it */
    buf = (void*)malloc(size);
    if (buf == NULL)
        return NULL;
    memcpy(buf, storage, size);
    return buf;
#endif
}

int     ftrylockfile(FILE *a)
{
    return 0;
}

//void _iob(){}

#else
void pthread_mutex_init(int source, int used)
{
    int i;

    if (first_time){
        for (i=0; i<MAX_MUTEX_SIZE; i++)
            sp[i].flag = 0;
        first_time = 0;
        i = 0;
    }
    else{
    
        for (i=0; i<MAX_MUTEX_SIZE; i++){
            if (!sp[i].flag)
                break;
        }
    }

    if (i<MAX_MUTEX_SIZE){      /*found empty one*/
        sp[i].source = source;
        sp[i].used = 0;
        sp[i].flag = 1;
    }
}

int pthread_mutex_lock(int source)
{
    int i;

    for (i=0; i<MAX_MUTEX_SIZE; i++){
        if (sp[i].source == source)
            break;
    }

    if (i == MAX_MUTEX_SIZE){      /*not found, maybe no init?*/
        return 1;
    }


    if (sp[i].used){     /*someone using it now, return failed */
        return 1;
    }
    
    sp[i].used = 1;     /*ok, we use it */

    return(0);
}

void pthread_mutex_unlock(int source)
{
    int i;

    for (i=0; i<MAX_MUTEX_SIZE; i++){
        if (sp[i].source == source)
            break;
    }
    if (i == MAX_MUTEX_SIZE){      /*not found, maybe no init?*/
        return;
    }

    sp[i].used = 0;     /*ok, we free it */
}

void pthread_mutexattr_init(void *dest)
{
}

void pthread_mutexattr_setname_np(void *dest, char* src )
{
}

#endif

#if 0
int
_mon_printf (const char *fmt, ...)
{
    int             len;
    va_list         ap;

    va_start(ap, fmt);
    len = vfprintf (stdout, fmt, ap);
    va_end(ap);
    return (len);
}
#endif

void flockfile(FILE *fp)
{
}

void funlockfile(FILE *fp)
{
}

#if 0
void close(){}

void _pthread_once(){}

void ftrylockfile(){}

void _iob(){}
#endif
