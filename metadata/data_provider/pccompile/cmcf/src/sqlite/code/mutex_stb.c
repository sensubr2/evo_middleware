/*
** 2007 August 14
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**    May you do good and not evil.
**    May you find forgiveness for yourself and forgive others.
**    May you share freely, never taking more than you give.
**
*************************************************************************
** This file contains the C functions that implement mutexes for NDS STB
**
** $Id: mutex_stb.c,v 1.13 2008/12/08 18:19:18 drh Exp $
*/
#include "ucos.h"
#include "sqliteInt.h"

/*
** The code in this file is only used if we are compiling multithreaded
** on NDS STB system.
*/
#ifdef SQLITE_MUTEX_STB

#define SQLITE_MAX_ALLOCATED_MUTEXS         (20) /* Max Number of mutexes
                                                    allocated for SQLite */

/* Internal Mutex Statuses */
#define SQLITE_MUTEX_STATUS_OK              (0)
#define SQLITE_MUTEX_STATUS_NOT_OK          (-1)

#ifndef false
#define false (0)
#endif
#ifndef true
#define true (1)
#endif

typedef int SQLITE_MUTEX_STATUS; /* Internal Mutex Status */
typedef OS_EVENT* SQLITE_Mutex_t; /* Mutex type */

/*
** Each recursive mutex is an instance of the following structure.
*/
struct sqlite3_mutex {
  SQLITE_Mutex_t mutex;     /* Mutex controlling the lock */
  int id;                           /* Mutex type */
  int nRef;                         /* Number of enterances */
  int owner;                        /* Thread holding this mutex */
};

/*
** pool of mutexes, since ucos doesn't support sem_destroy,
** when mutex is destroyed that mutex shall be added to free list.
*/
typedef struct SQLITE_MUTEX_POOL_MGMT
{
    SQLITE_Mutex_t mutexs[SQLITE_MAX_ALLOCATED_MUTEXS];
    int top;
    int mutex_count;
}SQLITE_MUTEX_POOL_MGMT;

/* mutex pool */
static SQLITE_MUTEX_POOL_MGMT f_sqlite_mutex_pool;
static SQLITE_Mutex_t f_protect_mutex_pool; /* a mutex to protect the pool */

/* protect mutex pool itself */
static void lock_mutex_pool()
{
  unsigned char sem_err = 0;
  OSSemPend(f_protect_mutex_pool, 0, &sem_err);
}

/* protect mutex pool itself */
static void unlock_mutex_pool()
{
  OSSemPost(f_protect_mutex_pool);
}

/*
** Create a mutex.
*/
static SQLITE_MUTEX_STATUS SQLITE_Mutex_Create(SQLITE_Mutex_t *mutex) {
  SQLITE_MUTEX_STATUS mutex_status = SQLITE_MUTEX_STATUS_OK;
  int l_index = 0;
  static char mutex_pool_lock = 0;
  int found_in_free_list = false;

  do
  {
      if (!mutex_pool_lock)
      {
        mutex_pool_lock = 1;
        f_protect_mutex_pool = OSSemCreate(1);
        if (NULL == f_protect_mutex_pool)
        {
#ifdef PRINTF_SUPPORTED
          printf("f_protect_mutex_pool create failed\n");
#endif
          mutex_status = SQLITE_MUTEX_STATUS_NOT_OK;
          mutex_pool_lock = 0;
          break;
        }
      }

      lock_mutex_pool();
      if (f_sqlite_mutex_pool.mutex_count < SQLITE_MAX_ALLOCATED_MUTEXS)
      {
        if (f_sqlite_mutex_pool.top != 0)
        {
            f_sqlite_mutex_pool.top -= 1;
            *mutex = f_sqlite_mutex_pool.mutexs[f_sqlite_mutex_pool.top];
            found_in_free_list = true;
#ifdef PRINTF_SUPPORTED
            printf("SQLITE_Mutex_Create found in free list\n");
#endif
        }

        if (found_in_free_list == false)
        {
          *mutex = OSSemCreate(1);
          if (*mutex != NULL)
          {
            f_sqlite_mutex_pool.mutex_count += 1;
          }
          else
          {
            mutex_status = SQLITE_MUTEX_STATUS_NOT_OK;
#ifdef PRINTF_SUPPORTED
            printf("SQLITE_Mutex_Create mutex create failed\n");
#endif
          }
        }
      }
      else
      {
#ifdef PRINTF_SUPPORTED
        printf("SQLITE_Mutex_Create exceeded SQLITE_MAX_ALLOCATED_MUTEXS\n");
#endif
      }
      unlock_mutex_pool();
  }while(false);

  return mutex_status;
}

/*
** Destroy a mutex, i.e., put the mutex into the free pool..
*/
static SQLITE_MUTEX_STATUS SQLITE_Mutex_Destroy(SQLITE_Mutex_t mutex) {
  SQLITE_MUTEX_STATUS mutex_status = SQLITE_MUTEX_STATUS_NOT_OK;
  int l_index = 0;

  if (NULL != mutex)
  {
    lock_mutex_pool();
    if (f_sqlite_mutex_pool.mutex_count < SQLITE_MAX_ALLOCATED_MUTEXS)
    {
        f_sqlite_mutex_pool.mutexs[f_sqlite_mutex_pool.top] = mutex;
        f_sqlite_mutex_pool.top += 1;
        f_sqlite_mutex_pool.mutex_count -= 1;
        mutex_status = SQLITE_MUTEX_STATUS_OK;
    }
    unlock_mutex_pool();
  }

  return mutex_status;
}

/*
** Lock a mutex.
*/
static SQLITE_MUTEX_STATUS SQLITE_Mutex_Lock(SQLITE_Mutex_t mutex) {
  unsigned char err = 0;

  OSSemPend(mutex, 0, &err);
  return SQLITE_MUTEX_STATUS_OK;
}

/*
** Unlock a mutex.
*/
static SQLITE_MUTEX_STATUS SQLITE_Mutex_Unlock(SQLITE_Mutex_t mutex) {
  OSSemPost(mutex);
  return SQLITE_MUTEX_STATUS_OK;
}

#if !defined(NDEBUG) || defined(SQLITE_DEBUG)
/*
** The sqlite3_mutex_held() and sqlite3_mutex_notheld() routine are
** intended for use only inside assert() statements.
*/
static int stbMutexHeld(sqlite3_mutex *p){
  return p->nRef!=0 && p->owner==OSGetTaskID();
}
static int stbMutexNotheld(sqlite3_mutex *p){
  return p->nRef==0 || p->owner!=OSGetTaskID();
}
#endif


/*
** Initialize and deinitialize the mutex subsystem.
*/
static int stbMutexInit(void){ return SQLITE_OK; }
static int stbMutexEnd(void){ return SQLITE_OK; }

/*
** The sqlite3_mutex_alloc() routine allocates a new
** mutex and returns a pointer to it.  If it returns NULL
** that means that a mutex could not be allocated.  SQLite
** will unwind its stack and return an error.  The argument
** to sqlite3_mutex_alloc() is one of these integer constants:
**
** <ul>
** <li>  SQLITE_MUTEX_FAST               0
** <li>  SQLITE_MUTEX_RECURSIVE          1
** <li>  SQLITE_MUTEX_STATIC_MASTER      2
** <li>  SQLITE_MUTEX_STATIC_MEM         3
** <li>  SQLITE_MUTEX_STATIC_PRNG        4
** </ul>
**
** The first two constants cause sqlite3_mutex_alloc() to create
** a new mutex.  The new mutex is recursive when SQLITE_MUTEX_RECURSIVE
** is used but not necessarily so when SQLITE_MUTEX_FAST is used.
** The mutex implementation does not need to make a distinction
** between SQLITE_MUTEX_RECURSIVE and SQLITE_MUTEX_FAST if it does
** not want to.  But SQLite will only request a recursive mutex in
** cases where it really needs one.  If a faster non-recursive mutex
** implementation is available on the host platform, the mutex subsystem
** might return such a mutex in response to SQLITE_MUTEX_FAST.
**
** The other allowed parameters to sqlite3_mutex_alloc() each return
** a pointer to a static preexisting mutex.  Three static mutexes are
** used by the current version of SQLite.  Future versions of SQLite
** may add additional static mutexes.  Static mutexes are for internal
** use by SQLite only.  Applications that use SQLite mutexes should
** use only the dynamic mutexes returned by SQLITE_MUTEX_FAST or
** SQLITE_MUTEX_RECURSIVE.
**
** Note that if one of the dynamic mutex parameters (SQLITE_MUTEX_FAST
** or SQLITE_MUTEX_RECURSIVE) is used then sqlite3_mutex_alloc()
** returns a different mutex on every call.  But for the static
** mutex types, the same mutex is returned on every call that has
** the same type number.
*/
static sqlite3_mutex *stbMutexAlloc(int iType){
  sqlite3_mutex *p;

  switch( iType ){
    case SQLITE_MUTEX_FAST:
    case SQLITE_MUTEX_RECURSIVE: {
      p = sqlite3MallocZero( sizeof(*p) );
      if( p ){
        p->id = iType;
        if (SQLITE_MUTEX_STATUS_OK !=
                SQLITE_Mutex_Create(&p->mutex) )
        {
#ifdef PRINTF_SUPPORTED
          printf("SQLITE Mutex Create Failed\n");
#endif
        }
        assert ( p->mutex != NULL );
      }
      break;
    }
    default: {
      static sqlite3_mutex staticMutexes[6];
      static int isInit = 0;
      while( !isInit ){
        int i;
        for(i=0; i<ArraySize(staticMutexes); i++){
          if (SQLITE_MUTEX_STATUS_OK !=
                SQLITE_Mutex_Create(&staticMutexes[i].mutex) )
          {
#ifdef PRINTF_SUPPORTED
            printf("SQLITE Mutex Create Failed\n");
#endif
          }
          assert ( staticMutexes[i].mutex != NULL );
        }
        isInit = 1;
      }
      assert( iType-2 >= 0 );
      assert( iType-2 < ArraySize(staticMutexes) );
      p = &staticMutexes[iType-2];
      p->id = iType;
      break;
    }
  }
  return p;
}


/*
** This routine deallocates a previously
** allocated mutex.  SQLite is careful to deallocate every
** mutex that it allocates.
*/
static void stbMutexFree(sqlite3_mutex *p){
  assert( p );
  assert( p->nRef==0 );
  assert( p->id==SQLITE_MUTEX_FAST || p->id==SQLITE_MUTEX_RECURSIVE );

  if (SQLITE_MUTEX_STATUS_OK !=
         SQLITE_Mutex_Destroy(p->mutex))
  {
#ifdef PRINTF_SUPPORTED
    printf("SQLite Destroy Mutex Failed\n");
#endif
  }
  sqlite3_free(p);
}

/*
** The sqlite3_mutex_enter() and sqlite3_mutex_try() routines attempt
** to enter a mutex.  If another thread is already within the mutex,
** sqlite3_mutex_enter() will block and sqlite3_mutex_try() will return
** SQLITE_BUSY.  The sqlite3_mutex_try() interface returns SQLITE_OK
** upon successful entry.  Mutexes created using SQLITE_MUTEX_RECURSIVE can
** be entered multiple times by the same thread.  In such cases the,
** mutex must be exited an equal number of times before another thread
** can enter.  If the same thread tries to enter any other kind of mutex
** more than once, the behavior is undefined.
*/
static void stbMutexEnter(sqlite3_mutex *p){
  unsigned char err;
  assert( p->id==SQLITE_MUTEX_RECURSIVE || stbMutexNotheld(p) );

#ifdef SQLITE_HOMEGROWN_RECURSIVE_MUTEX
  /* If recursive mutexes are not available, then we have to grow
  ** our own.  This implementation assumes that pthread_equal()
  ** is atomic - that it cannot be deceived into thinking self
  ** and p->owner are equal if p->owner changes between two values
  ** that are not equal to self while the comparison is taking place.
  ** This implementation also assumes a coherent cache - that
  ** separate processes cannot read different values from the same
  ** address at the same time.  If either of these two conditions
  ** are not met, then the mutexes will fail and problems will result.
  */
  {
    if( p->nRef>0 && (p->owner == OSGetTaskID()) ){
      p->nRef++;
    }else{
      SQLITE_Mutex_Lock(p->mutex);
      assert( p->nRef==0 );
      p->owner = OSGetTaskID();
      p->nRef = 1;
    }
  }
#else
  /* Use the built-in recursive mutexes if they are available.
  */
  SQLITE_Mutex_Lock(p->mutex);
  p->owner = OSGetTaskID();
  p->nRef++;
#endif

#ifdef SQLITE_DEBUG
  if( p->trace ){
    printf("enter mutex %p (%d) with nRef=%d\n", p, p->trace, p->nRef);
  }
#endif
}

static int stbMutexTry(sqlite3_mutex *p){
  int rc;
  assert( p->id==SQLITE_MUTEX_RECURSIVE || stbMutexNotheld(p) );

#ifdef SQLITE_HOMEGROWN_RECURSIVE_MUTEX
  /* If recursive mutexes are not available, then we have to grow
  ** our own.  This implementation assumes that pthread_equal()
  ** is atomic - that it cannot be deceived into thinking self
  ** and p->owner are equal if p->owner changes between two values
  ** that are not equal to self while the comparison is taking place.
  ** This implementation also assumes a coherent cache - that
  ** separate processes cannot read different values from the same
  ** address at the same time.  If either of these two conditions
  ** are not met, then the mutexes will fail and problems will result.
  */
  {
    if( p->nRef>0 && (p->owner == OSGetTaskID()) ){
      p->nRef++;
      rc = SQLITE_OK;
    }else if( SQLITE_MUTEX_STATUS_OK == SQLITE_Mutex_Lock(p->mutex) ){
      assert( p->nRef==0 );
      p->owner = OSGetTaskID();
      p->nRef = 1;
      rc = SQLITE_OK;
    }else{
      rc = SQLITE_BUSY;
    }
  }
#else
  /* Use the built-in recursive mutexes if they are available.
  */
  if( SQLITE_MUTEX_STATUS_OK == SQLITE_Mutex_Lock(p->mutex) ){
    p->owner = OSGetTaskID();
    p->nRef++;
    rc = SQLITE_OK;
  }else{
    rc = SQLITE_BUSY;
  }
#endif

#ifdef SQLITE_DEBUG
  if( rc==SQLITE_OK && p->trace ){
    printf("enter mutex %p (%d) with nRef=%d\n", p, p->trace, p->nRef);
  }
#endif
  return rc;
}

/*
** The sqlite3_mutex_leave() routine exits a mutex that was
** previously entered by the same thread.  The behavior
** is undefined if the mutex is not currently entered or
** is not currently allocated.  SQLite will never do either.
*/
static void stbMutexLeave(sqlite3_mutex *p){
  assert( stbMutexHeld(p) );
  p->nRef--;
  assert( p->nRef==0 || p->id==SQLITE_MUTEX_RECURSIVE );

#ifdef SQLITE_HOMEGROWN_RECURSIVE_MUTEX
  if( p->nRef==0 ){
    SQLITE_Mutex_Unlock(p->mutex);
  }
#else
  SQLITE_Mutex_Unlock(p->mutex);
#endif

#ifdef SQLITE_DEBUG
  if( p->trace ){
    printf("leave mutex %p (%d) with nRef=%d\n", p, p->trace, p->nRef);
  }
#endif
}

sqlite3_mutex_methods const *sqlite3DefaultMutex(void){
  static const sqlite3_mutex_methods sMutex = {
    stbMutexInit,
    stbMutexEnd,
    stbMutexAlloc,
    stbMutexFree,
    stbMutexEnter,
    stbMutexTry,
    stbMutexLeave,
#ifdef SQLITE_DEBUG
    stbMutexHeld,
    stbMutexNotheld
#else
    0,
    0
#endif
  };

  return &sMutex;
}
#endif /* SQLITE_MUTEX_STB */

