/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"

#define OS_MSLEEP_POOL_SIZE 256
#define OS_MUTEX_POOL_SIZE  20

#define MSECS_TO_TICKS(ms) (ms * os_hz / 1000)

/* Mutex object structure */

typedef struct os_mutex_s {
    struct os_mutex_s   *next;
    uint32_t            thread_id;
    void                *sem;
} os_mutex_t;

/* Sleep object structure */

typedef struct os_msleep_s {
    struct os_msleep_s  *next;
    void                *sem;
    bool_t              woken;
} os_msleep_t;

static int_t        os_msleep_pool_size = 0;
static int_t        os_msleep_pool_in_use = 0;
static os_msleep_t  *os_msleep_pool = NULL;

static int_t        os_mutex_pool_size = 0;
static int_t        os_mutex_pool_in_use = 0;
static os_mutex_t   *os_mutex_pool = NULL;

/* global threads semaphore */
static void         *jthread_semaphore = NULL;

static uint32_t     os_hz = 0;
static int32_t      elapsed_seconds = 0;
static int32_t      last_ticks = 0;

/* threads context */
typedef struct {
    jthread_func    jthread_function;
    void           *jthread_param;
    void           *jthread_semaphore;
    unsigned long   jthread_h;
    int_t           running_threads;
} os_thread_ctx;
/* current thread indicator */
static int_t        this_thread;

#define OS_THREADS          (THREAD_PRIORITY_OTHER+1)
static os_thread_ctx threads[OS_THREADS];

/* TODO: remove this ifdef section when X_OS_NDS API will be ready */

#ifdef CONFIG_PACE

#include "w:/tools/dcu1_9_6/include/ostime.h"
#include "w:/tools/dcu1_9_6/include/semaphor.h"

#define X_NDS_OS_STATUS_TIMEOUT 2

#define X_NDS_OS_CreateSemaphore os_create_semaphore

static int os_create_semaphore(void **sem_handle, int  init_cnt)
{
    semaphore_t *sem;

    sem = semaphore_create_priority_timeout(init_cnt);

    if (!sem)
        return X_NDS_OS_STATUS_FAIL;

    *sem_handle = (void *)sem;

    return X_NDS_OS_STATUS_OK;
}

static int X_NDS_OS_RequestSemaphoreWithTimeout(void *sem, uint32_t timeout)
{
    clock_t ct;
    semaphore_t *tt;
    int result;

    DBG_V(DPORT_SYNC, ("X_NDS_OS_RequestSemaphoreWithTimeout: Enter %d\n",
        timeout));

    if (sem)
    {
    tt = (semaphore_t *)sem;

    if (timeout)
    {
        ct = time_plus(time_now(), timeout);
        result = semaphore_wait_timeout(tt, &ct);
    }
    else
    {
        result = semaphore_wait_timeout(tt, TIMEOUT_INFINITY);
    }

    if (result)
    {
        DBG_V(DPORT_SYNC, ("X_NDS_OS_RequestSemaphoreWithTimeout: "
            "Exit X_NDS_OS_STATUS_TIMEOUT\n"));
        return X_NDS_OS_STATUS_TIMEOUT;
    }

    DBG_V(DPORT_SYNC, ("X_NDS_OS_RequestSemaphoreWithTimeout: "
        "Exit X_NDS_OS_STATUS_OK\n"));
    }
    else
    {
        return (X_NDS_OS_STATUS_TIMEOUT);
    }


    return X_NDS_OS_STATUS_OK;
}
#endif

static void jthread_create_helper(void *dummy)
{
    void                   *arg;
    jthread_func            func;
    os_thread_ctx          *thread_ctx;
    void                   *semaphore;

    while (1)
    {
        DBG_V(DPORT_SYNC, ("jthread_create_helper is running\n"));
        /* get func, arg & context semaphore from the global threads array */
        thread_ctx = &threads[this_thread];
        func = thread_ctx->jthread_function;
        arg = thread_ctx->jthread_param;
        semaphore = thread_ctx->jthread_semaphore;
        
        /* release the global threads semaphore */
        if (X_NDS_OS_ReleaseSemaphore(jthread_semaphore) != X_NDS_OS_STATUS_OK)
        {
            DBG_E(DPORT_SYNC, ("SYNC: Error releasing thread helper sem\n"));
            break;
    }

        /* run the function */
    jsafe_enter();
    func(arg);
    jsafe_leave();

         /* lock the context semaphore and wait until it's released */
        if (X_NDS_OS_RequestSemaphore(semaphore) != X_NDS_OS_STATUS_OK)
        {
            DBG_E(DPORT_SYNC, ("SYNC: Error locking thread semaphore\n"));
            break;
        }

        DBG_V(DPORT_SYNC, ("jthread_create_helper is waiting\n"));

        if (X_NDS_OS_RequestSemaphore(semaphore) != X_NDS_OS_STATUS_OK)
        {
            DBG_E(DPORT_SYNC, ("SYNC: Error requesting thread semaphore\n"));
            break;
        }

        /* release the context semaphore */
        if (X_NDS_OS_ReleaseSemaphore(semaphore) != X_NDS_OS_STATUS_OK)
        {
            DBG_E(DPORT_SYNC, ("SYNC: Error releasing thread semaphore\n"));
            break;
        }
    }

    thread_ctx->running_threads--;
#ifdef CONFIG_NDS_DTV
    /* this point is unreachable, except for any above failures */
    for (;;)
        X_NDS_OS_Time_Delay(60 * os_hz);
#endif
}

/* Create new thread/process */

result_t os_thread_create(jthread_func func, void *arg,
    os_thread_priority priority ,void **handle)
{
    int_t nds_rc;
    uint_t thread_prio;
    uint32_t stack_size;
    os_thread_ctx *thread_ctx;

    ASSERT_CONTEXT(NORMAL_CONTEXT);
    
    DBG_X(DPORT_SYNC, ("os_create_thread: entered prio=%d\n", priority));

    /* global semaphore used to ensure that we aren't executed simultaneously */
    if (X_NDS_OS_RequestSemaphore(jthread_semaphore) != X_NDS_OS_STATUS_OK)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Error requesting thread helper semaphore\n"));
        return UWE_INVAL;
    }

    this_thread = priority;
    if (priority > THREAD_PRIORITY_OTHER)
    {
        DBG_W(DPORT_SYNC, ("SYNC: thread priority not recognized [%d]",
            priority));
        this_thread = THREAD_PRIORITY_OTHER;
    }

    switch (priority)
    {
    case THREAD_PRIORITY_CONTROLLER:
        thread_prio = CONFIG_THREAD_CONTROLLER_PRIORITY;
        stack_size = CONFIG_THREAD_CONTROLLER_STACK_SIZE;
        break;
    case THREAD_PRIORITY_CORE:
        thread_prio = CONFIG_THREAD_CORE_PRIORITY;
        stack_size = CONFIG_THREAD_CORE_STACK_SIZE;
        break;
    case THREAD_PRIORITY_DRIVER:
        thread_prio = CONFIG_THREAD_DRIVER_PRIORITY;
        stack_size = CONFIG_THREAD_DRIVER_STACK_SIZE;
        break;
    case THREAD_PRIORITY_OTHER:
     default:
        thread_prio = CONFIG_THREAD_OTHER_PRIORITY;
        stack_size = CONFIG_THREAD_OTHER_STACK_SIZE;
        break;
    }

    /* get context and update func & arg */
    thread_ctx = &threads[this_thread];
    thread_ctx->jthread_function = func;
    thread_ctx->jthread_param = arg;

    DBG_X(DPORT_SYNC, ("os_create_thread: thread %d has %d running instances\n",
        this_thread, thread_ctx->running_threads));

    /* if no running threads call CreateProcess */
    if (!thread_ctx->running_threads)
    {
        nds_rc = X_NDS_OS_CreateProcess("jthread", jthread_create_helper,
        thread_prio, stack_size, DEFAULT_THREAD_QUEUE_SIZE, 
            DEFAULT_THREAD_QUEUE_ITEM_SIZE, &thread_ctx->jthread_h);
    }
    else    /* try to reuse the running thread by releasing its semaphore */
    {
        nds_rc = X_NDS_OS_ReleaseSemaphore(thread_ctx->jthread_semaphore);
        if (nds_rc != X_NDS_OS_STATUS_OK)
        {
            DBG_I(DPORT_SYNC, ("SYNC: Failed to reuse thread prio %d\n",
                thread_prio));
            return UWE_INVAL;
        }
    }

    if (nds_rc != X_NDS_OS_STATUS_OK)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Failed to create thread [%d], prio %d\n", 
            nds_rc, thread_prio));
        return UWE_INVAL;
    }

    /* Success, update running threads */
    thread_ctx->running_threads++;

    DBG_I(DPORT_SYNC, ("Thread created successfully, prio %d (%d running)\n",
        thread_prio, thread_ctx->running_threads));
    
    if (handle)
        *handle = (void *)thread_ctx->jthread_h;

    return UWE_OK;
}

/* Return identifier for current execution context */

uint32_t os_get_context(void)
{
    uint32_t ctx;

    switch (curr_ctx)
    {
    case ISR_CONTEXT:
        ctx = 1;
        break;
    case DSR_CONTEXT:
    case NORMAL_CONTEXT:
        ctx = X_NDS_OS_Get_Task_Handle();
        break;
    default:
        DBG_E(DPORT_SYNC, ("SYNC: Invalid context %d\n"));
        ctx = 0;
    }

    return ctx;
}

/* Initialize a new mutex */

result_t os_mutex_init(os_mutex_h *mtx_h)
{
    os_mutex_t *mt;

    ASSERT_CONTEXT(NORMAL_CONTEXT);

    if (os_mutex_pool)
    {
        *mtx_h = (os_mutex_h)os_mutex_pool;
        os_mutex_pool = os_mutex_pool->next;

        os_mutex_pool_in_use++;

        return UWE_OK;
    }

    if (os_mutex_pool_size > OS_MUTEX_POOL_SIZE)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Can not create more than %d mutexs\n",
            os_mutex_pool_size));

        return UWE_NOMEM;
    }

    mt = (os_mutex_t *)jmalloc(sizeof(os_mutex_t), M_ZERO);

    if (!mt)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Error allocating mutex structure\n"));
        return UWE_NOMEM;
    }

    if (X_NDS_OS_CreateSemaphore(&mt->sem, 1) != X_NDS_OS_STATUS_OK)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Error allocating semaphore for mutex\n"));
        jfree(mt);
        return UWE_NOMEM;
    }

    os_mutex_pool_in_use++;
    os_mutex_pool_size++;
    *mtx_h = mt;

    DBG_I(DPORT_SYNC, ("SYNC: mutex pool increased to %d\n",
        os_mutex_pool_size));

    return UWE_OK;
}

/* Un-Initialize a mutex */

void os_mutex_uninit(os_mutex_h mtx_h)
{
    os_mutex_t *mt = (os_mutex_t *)mtx_h;

    ASSERT_CONTEXT(NORMAL_CONTEXT);

    if (mt->thread_id)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Free mutex - force unlock %d\n",
            mt->thread_id));
        os_mutex_unlock(mt);
    }

    mt->next = os_mutex_pool;
    os_mutex_pool = mt;

    os_mutex_pool_in_use--;
}

/* Lock mutex */

void os_mutex_lock(os_mutex_h mtx_h)
{
    os_mutex_t *mt = (os_mutex_t *)mtx_h;

    ASSERT_CONTEXT(NORMAL_CONTEXT);

    if (!mt)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Mutex is NULL !\n"));
        return;
    }
    
    if (X_NDS_OS_RequestSemaphore(mt->sem) != X_NDS_OS_STATUS_OK)
        DBG_E(DPORT_SYNC, ("SYNC: Failed locking mutex %p\n", mt));

    mt->thread_id = X_NDS_OS_Get_Task_Handle();
}

/* Un-Lock mutex */

void os_mutex_unlock(os_mutex_h mtx_h)
{
    os_mutex_t *mt = (os_mutex_t *)mtx_h;
    uint32_t thread_id = X_NDS_OS_Get_Task_Handle();

    ASSERT_CONTEXT(NORMAL_CONTEXT);
    
    if (!mt)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Mutex is NULL !\n"));
        return;
    }
    
    if (!mt->thread_id)
    {
        DBG_E(DPORT_SYNC, ("SYNC: UnLocking not locked (thread_id is NULL)\n"));
        return;
    }

    if (mt->thread_id != thread_id)
    {
        DBG_E(DPORT_SYNC, ("SYNC: UnLocking that locked by another thread "
            "(locked_thread_id is %d, current thread_id is %d)\n", 
            mt->thread_id, thread_id));
        return;
    }

    mt->thread_id = 0;

    if (X_NDS_OS_ReleaseSemaphore(mt->sem) != X_NDS_OS_STATUS_OK)
        DBG_E(DPORT_SYNC, ("SYNC: Failed unlocking mutex %p\n", mt));
}

/* Global critical_section lock / unlock */

/* lock */

void os_critical_enter(void)
{
  if (curr_ctx != ISR_CONTEXT)
        X_NDS_OS_Enter_Critical();
}

/* unlock */    

void os_critical_leave(void)
{
    if (curr_ctx != ISR_CONTEXT)
        X_NDS_OS_Exit_Critical();
}

#ifdef SINGLE_THREADED

/* Initialize new timer */

result_t os_timer_init(os_timer_h *timer)
{
    return UWE_NOTSUP;
}

/* Un-Initialize timer */

void os_timer_uninit(os_timer_h timer)
{
}

/* Reset/Start timer with specific timeout (in msec) */

void os_timer_reset(os_timer_h timer, uint32_t msec, jthread_func func, 
    void *arg)
{
}

/* Stop timer */

void os_timer_stop(os_timer_h timer)
{
}

/* Check if timer is waiting to run */
bool_t os_timer_pending(os_timer_h timer)
{
    return 0;
}

#endif

/* Delay execution for N micro-seconds (don't lose context) */

void os_delay_us(uint32_t usec)
{
    int_t i;
    uint32_t x = usec;

    /* TODO: Find a way to make this better */

    for (; x; x--)
        for (i = 0x12; i; i--);
}

/* Delay execution for N mili-seconds (may lose context) */

void os_delay_ms(uint32_t msec)
{
    uint32_t delay;

    ASSERT_CONTEXT(NORMAL_CONTEXT);

    DBG_V(DPORT_SYNC, ("os_delay_ms: Enter %d\n", msec));

    jsafe_leave();

    delay = msec * os_hz / 1000;

    if (!delay)
        delay = 1;

    X_NDS_OS_Time_Delay(delay);

    jsafe_enter();

    DBG_V(DPORT_SYNC, ("os_delay_ms: Ok\n"));
}

/* Initialize new sleep object */

result_t os_msleep_init(os_msleep_h *msleep_h)
{
    os_msleep_t *me;

    ASSERT_CONTEXT(NORMAL_CONTEXT);

    if (os_msleep_pool)
    {
        os_msleep_pool->woken = 0;
        *msleep_h = (os_msleep_h)os_msleep_pool;
        os_msleep_pool = os_msleep_pool->next;

        os_msleep_pool_in_use++;

        return UWE_OK;
    }

    if (os_msleep_pool_size > OS_MSLEEP_POOL_SIZE)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Can not create more than %d msleeps\n",
            os_msleep_pool_size));

        return UWE_NOMEM;
    }

    me = (os_msleep_t *)jmalloc(sizeof(os_msleep_t), M_ZERO);

    if (!me)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Error allocating msleep structure\n"));
        return UWE_NOMEM;
    }

    if (X_NDS_OS_CreateSemaphore(&me->sem, 0) != X_NDS_OS_STATUS_OK)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Error allocating semaphore for msleep\n"));
        jfree(me);
        return UWE_NOMEM;
    }

    os_msleep_pool_in_use++;
    os_msleep_pool_size++;
    *msleep_h = me;

    DBG_I(DPORT_SYNC, ("SYNC: Msleep pool increased to %d\n",
        os_msleep_pool_size));

    return UWE_OK;
}

/* Un-initialize sleep object */

void os_msleep_uninit(os_msleep_h msleep_h)
{
    os_msleep_t *me = (os_msleep_t *)msleep_h;

    ASSERT_CONTEXT(NORMAL_CONTEXT);

    me->woken = 0;
    me->next = os_msleep_pool;
    os_msleep_pool = me;

    os_msleep_pool_in_use--;
}

/* Sleep on msleep_h until woken up or timeout (in msec) expires */

result_t os_msleep(os_msleep_h msleep_h, uint32_t timeout)
{
    int_t nds_rc;
    os_msleep_t *me = (os_msleep_t *)msleep_h;
    uint32_t curr_tick = 0;
    uint32_t last_tick = 0;

    ASSERT_CONTEXT(NORMAL_CONTEXT);

    if (timeout)
    {
        curr_tick = X_NDS_OS_Get_Time_In_Ticks();
        last_tick =  curr_tick + MSECS_TO_TICKS(timeout);
        if (curr_tick == last_tick)
            last_tick++;
    }

    jsafe_leave();
    for (;;)
    {
        nds_rc = X_NDS_OS_RequestSemaphoreWithTimeout(me->sem,
            last_tick - curr_tick);       

        if (nds_rc != X_NDS_OS_STATUS_OK || me->woken)
            break;

        if (timeout)
        {
            curr_tick = X_NDS_OS_Get_Time_In_Ticks();
            if (curr_tick >= last_tick)
            {
                nds_rc = X_NDS_OS_STATUS_TIMEOUT;
                break;
            }
        }
    }
    jsafe_enter();

    me->woken = 0;

    switch (nds_rc)
    {
    case X_NDS_OS_STATUS_OK:
        return UWE_OK;

    case X_NDS_OS_STATUS_TIMEOUT:
        return UWE_TIMEDOUT;
    }

    DBG_E(DPORT_SYNC, ("SYNC: Error requesting msleep semaphore\n"));
    return UWE_INVAL;
}

/* Wakeup sleeper msleep_h */
result_t os_wakeup(os_msleep_h msleep_h)
{
    int_t nds_rc;
    os_msleep_t *me = (os_msleep_t *)msleep_h;

    ASSERT_CONTEXT(NORMAL_CONTEXT);

    me->woken = 1;
    nds_rc = X_NDS_OS_ReleaseSemaphore(me->sem);

    if (nds_rc != X_NDS_OS_STATUS_OK)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Error releasing msleep semaphore\n"));
        return UWE_INVAL;
    }

    return UWE_OK;
}

/* Get current time (real or from system boot) */

void os_get_time(os_time_t *time)
{
    unsigned long temp;

    if (curr_ctx == ISR_CONTEXT)
        temp = last_ticks;
    else
        temp = X_NDS_OS_Get_Time_In_Ticks();
    
    /* Check if ticks overflowed */
    
    if (temp < last_ticks)
    elapsed_seconds += ~0 - ((last_ticks - temp)  / os_hz);
    
    last_ticks = temp;

    time->tv_sec =  (temp / os_hz) + elapsed_seconds;
    time->tv_usec = ((temp * 1000 / os_hz) * 1000) % (1000 * 1000);
}

/* Get ticks-in-second */

uint32_t os_get_hz(void)
{
    return os_hz;
}

result_t os_sync_init()
{
    result_t rc;
    int_t    i;

    os_hz = X_NDS_OS_Time_Tick_Per_Sec();

    if (X_NDS_OS_CreateSemaphore(&jthread_semaphore, 1) != X_NDS_OS_STATUS_OK)
    {
        DBG_E(DPORT_SYNC, ("SYNC: Error creating thread helper semaphore\n"));
        rc = UWE_INVAL;
        goto Error;
    }

    for (i = 0; i <= THREAD_PRIORITY_OTHER; i++)
    {
        threads[i].running_threads = 0;
        if (X_NDS_OS_CreateSemaphore(&threads[i].jthread_semaphore, 1)
            != X_NDS_OS_STATUS_OK)
        {
            DBG_E(DPORT_SYNC, ("SYNC: Error creating threads semaphore\n"));
            rc = UWE_INVAL;
            goto Error;
        }
    }

    return UWE_OK;

Error:
    os_sync_uninit();

    return rc;
}

void os_sync_uninit()
{
    /* Free sleep object pool */

    if (os_msleep_pool)
    {
        int_t i;
        os_msleep_t *curr;

        for (i = 0; os_msleep_pool_in_use && i < 10; i++)
            os_delay_ms(1000);
        
        while (os_msleep_pool)
        {
            curr = os_msleep_pool;
            os_msleep_pool = curr->next;

            /* TODO: Destroy actual NDS semaphore when api available */
            jfree(curr);
        }
    }

    /* Free mutex object pool */

    if (os_mutex_pool)
    {
        int_t i;
        os_mutex_t *curr;

        for (i = 0; os_mutex_pool_in_use && i < 10; i++)
            os_delay_ms(1000);

        while (os_mutex_pool)
        {
            curr = os_mutex_pool;
            os_mutex_pool = curr->next;

            /* TODO: Destroy actual NDS semaphore when api available */
            jfree(curr);
        }
    }

    /* Destroy thread helper semaphore */

    if (jthread_semaphore)
    {
        /* TODO: Destroy actual NDS semaphore when api available */
    }
}

