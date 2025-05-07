/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "jos_internal.h"

#ifndef SINGLE_THREADED

/* Minimal interval between non DSR (level 0) tasks */
#define TASK_EXEC_INTERVAL 2

/* Task thread context structure */
typedef struct task_thread_s {
    jmsleep_h	        sleep_handle;
    struct jtask_s	list;
    void                *handle;
#define TASK_THREAD_SLEEP_HANDLE_INIT   0x01
#define TASK_THREAD_THREAD_INIT         0x02
#define TASK_THREAD_ACTIVE              0x04
#define TASK_THREAD_FINISHED            0x08
#define TASK_THREAD_PAUSED              0x10
    uint8_t             flags;

#ifdef DEBUG
# define TASK_THREAD_SLEEPING            0x01
# define TASK_THREAD_RUNNING             0x02
    uint8_t             state;
    uint32_t		task_runs;
    jtime_t		run_start;
    jtask_h		curr_task;
    uint32_t            context;
#endif
} *task_thread_h;

/* Array holding all task context information */
static struct task_thread_s    task_thread_arr[TASK_TYPE_COUNT];

/* Local function declarations */
static void             task_add(jtask_h task, jtime_t time, uint32_t timeout, 
    jthread_func cb, void *arg);
static void             task_remove(jtask_h task);
static void             task_stop_wait(jtask_h task);
static result_t         task_thread_init(jtask_type index);
static void             task_thread_uninit(jtask_type index);
static void             task_signal(jtask_type type, jtime_t *time);
#if defined(DEBUG) && !defined(CONFIG_TASK_SINGLE)
static void             task_monitor_thread(void *thread_arg);
#endif

/**
 * Function name:  jtask_init
 * Description: Initialize a new task
 * Parameters: 
 *     @task: Pointer to task to initialize
 *     @type: The type of the task
 *
 * Return value: result_t
 * Scope: global
 **/
result_t jtask_init(jtask_h *task, jtask_type type)
{
    result_t rc;
    
    if (!task)
        return UWE_INVAL;
    
    DBG_V(DJOS_SYNC, ("TASK: %d Initializing task %p\n", type, task));
    
    (*task) = jmalloc(sizeof(struct jtask_s), M_ZERO);
    if (!(*task))
        return UWE_NOMEM;

    DBG_X(DJOS_SYNC, ("TASK: %d Allocated %p for the task\n", type, *task));

    rc = jmsleep_init(&(*task)->sleep_handle);
    if (rc)
    {
        jfree(*task);
        return rc;
    }

    (*task)->type = type;
    return UWE_OK;
}

/**
 * Function name:  jtask_uninit
 * Description: Un-Initialize a task
 * Parameters: 
 *     @task: The task to un-initialize
 *
 * Return value: result_t
 * Scope: global
 **/
void jtask_uninit(jtask_h task)
{
    DBG_V(DJOS_SYNC, ("TASK: %d Starting task uninit %p\n", 
        task ? task->type : 99, task));
    
    if (!task)
        return;

#ifdef DEBUG
    if (task->state == JTASK_STOPPING)
        DBG_E(DJOS_SYNC, ("TASK: Request to uninit a task pending a stop\n"));
#endif

    jtask_stop(task);

    jmsleep_uninit(task->sleep_handle);
    
    jfree(task);
}

/**
 * Function name:  jtask_schedule
 * Description: Schedule a task to run in specified timeout
 * Parameters: 
 *     @task: Task handle created using task_init()
 *     @timeout: Minimum time in milliseconds to wait before executing
 *     @cb: Callback to call when timeout expires
 *     @arg: Argument to pass the callback
 *
 * Return value: result_t
 * Scope: global
 **/
#ifndef DEBUG
result_t jtask_schedule(jtask_h task, uint32_t timeout,
    jthread_func cb, void *arg)
#else
result_t jtask_schedule_d(jtask_h task, uint32_t timeout,
    jthread_func cb, void *arg, char *file, int_t line)
#endif
{
    jtime_t time;

    if (!task)
        return UWE_INVAL;

    DBG_I(DJOS_SYNC, ("TASK: %d Scheduling task %p in %ld [%p:%p]\n",
        task->type, task, timeout, cb, arg));

    jget_time(&time);

    jcritical_enter();
    {
        switch (task->state)
        {
        case JTASK_STOPPED:
            task->state = JTASK_PENDING;
            break;

        case JTASK_PENDING:
            task_remove(task);
            break;

        case JTASK_RUNNING:
            task->state = JTASK_RUN_N_PEND;
            break;

        case JTASK_RUN_N_PEND:
            task_remove(task);
            break;

        case JTASK_STOPPING:
            jcritical_leave();
            DBG_E(DJOS_SYNC, ("TASK: Trying to schedule a stopping task\n"));
            return UWE_INVAL;
        }

#ifdef DEBUG
        task->file = file;
        task->line = line;
#endif

        task_add(task, time, timeout, cb, arg);
    }
    jcritical_leave();

    /* Update the wakeup time of the relevant task thread */
    task_signal(task->type, &time);

    return UWE_OK;
}

/**
 * Function name:  task_remove
 * Description: Remove a task from the task list
 * Parameters: 
 *     @task: Handle of the task
 *
 * Return value: none
 * Scope: local
 **/
static void task_remove(jtask_h task)
{
    jtask_h *ptr;
    
    /* Find the task */
    for (ptr = &task_thread_arr[task->type].list.next;
        *ptr && *ptr != task; 
        ptr = &((*ptr)->next))
        ;

    KASSERT((*ptr), ("TASK: %d Stopping task that is not scheduled ! %p\n",
        task->type, task));

    /* Remove the task from the list */
    *ptr = (*ptr)->next;
    task->cb = NULL;
}

/**
 * Function name:  jtask_stop
 * Description: Stop a scheduled task
 * Parameters: 
 *     @task: Handle of the task
 *
 * Return value: none
 * Scope: global
 **/
void jtask_stop(jtask_h task)
{
    jtime_t time;
    jget_time(&time);

    KASSERT(task, ("TASK: NULL task passed to jtask_stop\n"));

    DBG_V(DJOS_SYNC, ("TASK: %d Stopping task %p cb - %p\n",
        task ? task->type : 99, task,
        task ? task->cb : (jthread_func)0xFFFF0000));

    jcritical_enter();

    switch (task->state)
    {
    case JTASK_STOPPED:
        jcritical_leave();
        return;
        
    case JTASK_PENDING:
        task_remove(task);
        task->state = JTASK_STOPPED;
        jcritical_leave();
        break;
        
    case JTASK_RUNNING:
        task->state = JTASK_STOPPING;
        jcritical_leave();

        task_stop_wait(task);
        return;
        
    case JTASK_RUN_N_PEND:
        task_remove(task);
        task->state = JTASK_STOPPING;
        jcritical_leave();
        
        task_stop_wait(task);
        break;
    }

    /* Update the wakeup time of the relevant task thread */
    task_signal(task->type, &time);
}

/**
 * Function name:  task_stop_wait
 * Description: Waits for a running task to finish.
 * Parameters:
 *     @task: The task to wait for.
 *
 * Return value:   None
 * Scope:          Local
 **/
static void task_stop_wait(jtask_h task)
{
#ifdef DEBUG
    if (jget_context() == task_thread_arr[task->type].context)
    {
        DBG_E(DJOS_SYNC, ("TASK: Task trying to stop itself !\n"));
        return;
    }
#endif

    while (task->state != JTASK_STOPPED)
    {
        DBG_E(DJOS_SYNC, ("TASK: Waiting for task %p to stop %d [%lx:%lx]\n",
            task, task->state, jget_context(), 
            task_thread_arr[task->type].context));

        jmsleep(task->sleep_handle, 0);
        
#ifdef DEBUG
        if (task->state == JTASK_STOPPED)
            DBG_I(DJOS_SYNC, ("TASK: Task %p stopped\n", task));
#endif
    }
}

/**
 * Function name:  task_add
 * Description: Add a task to the threads task schedule list
 * Parameters: 
 *     @task: Task to schedule
 *     @time: Current system time
 *     @timeout: In how many msecs the task should run
 *     @cb: Callback to call when timeout expires
 *     @arg: Argument to pass the callback
 *     Scope: local
 *    */
static void task_add(jtask_h task, jtime_t time, uint32_t timeout, 
    jthread_func cb, void *arg)
{
    jtask_h *ptr;

    DBG_V(DJOS_SYNC, ("TASK: %d Adding task %p in %ld\n",
	task->type, task, TIME_DIFF(time, task->timeout)));

    task->cb 	= cb;
    task->arg 	= arg;

    TIME_ADD_MS(&time, timeout);

    j_memcpy(&task->timeout, &time, sizeof(time));

    /* Insert into a (time to run) sorted list */
    for (ptr = &task_thread_arr[task->type].list.next; 
	*ptr && (TIME_OVER(task->timeout, (*ptr)->timeout));
	ptr = &(*ptr)->next)
        ;

    task->next = *ptr;
    *ptr = task;
}

/**
 * Function name:  task_signal
 * Description: Wake the task thread
 * next task.
 * Parameters: 
 *     @type: Type of thread to wake 
 *     @time: The current time
 *     Scope: local
 *    */
static void task_signal(jtask_type type, jtime_t *time)
{
    task_thread_h ctx = &(task_thread_arr[type]);

    /* If there are no tasks pending, let it sleep forever */
    if (!task_thread_arr[type].list.next)
    {
        DBG_X(DJOS_SYNC, ("TASK: %d No task, letting thread sleep\n", type));
        return;
    }
    
    /* If the thread needs waking up, do it ! */
    jwakeup(ctx->sleep_handle);
}

/**
 * Function name:  task_thread
 * Description: Main task thread, runs continiously dispatching tasks
 * Parameters: 
 *     @thread_arg: The type of the task thread
 *     Scope: local
 *    */
static void task_thread(void *thread_arg)
{
    jtask_h	task;
    jtime_t	time;
    jtask_type	type = (jtask_type)((uint32_t)thread_arg);
    jthread_func cb;
    void	*arg;
    int32_t     next_task_time;
    task_thread_h ctx = &(task_thread_arr[type]);

    LOCK_CHECK;

#ifdef DEBUG
    ctx->context = jget_context();
#endif

    DBG_I(DJOS_SYNC, ("TASK: %d Task thread created [%lx]\n", 
        type, ctx->context));

#ifndef CONFIG_TASK_SINGLE
    if (type == TASK_CLASS_DRIVER)
        CORE_SAFE_ENTER;
#endif

    /* Run executing tasks until stack uninit */
    while (ctx->flags & TASK_THREAD_ACTIVE)
    {
	/* Get current time */
	jget_time(&time);

	DBG_X(DJOS_SYNC, ("TASK: %d Task thread sleeping\n", type));

        /* Protected region (so DSR does not interfere) */
        jcritical_enter();
        {
            /* Get next task to execute */
            task = ctx->list.next;

            /* Calculate when next task should expire */
            if (!task)
            {
                /* No task will make msleep() sleep forever */
                next_task_time = 0;
            }
            else 
            {
                /* How long is it until the next task ? */
                next_task_time = TIME_DIFF(time, task->timeout);

                /* For lower priority tasks, we force the thread to 
                 * "rest" between tasks to allow more important things to run */
                if (task->type != TASK_CONTROLLER)
                    next_task_time = MAX(next_task_time, TASK_EXEC_INTERVAL);
            }
        }
        jcritical_leave();

        /* Check if to wake up immediately or sleep until needed */
        if (next_task_time > 0 || !task)
        {
            DBG_X(DJOS_SYNC, ("TASK: %d Going to sleep for %ld\n", 
                type, next_task_time));
            
#ifdef DEBUG
            ctx->state = TASK_THREAD_SLEEPING;
#endif
#ifndef CONFIG_TASK_SINGLE
            if (type == TASK_CLASS_DRIVER)
                CORE_SAFE_LEAVE;
#endif
             jmsleep(ctx->sleep_handle, next_task_time);

#ifndef CONFIG_TASK_SINGLE
            if (type == TASK_CLASS_DRIVER)
                CORE_SAFE_ENTER;
#endif
        }

#ifdef DEBUG
        ctx->state = TASK_THREAD_RUNNING;
        ctx->task_runs++;
#endif

        ctx->flags &= ~TASK_THREAD_PAUSED;

	DBG_I(DJOS_SYNC, ("TASK: %d Task thread wokeup\n", type));
	
        /* Protected region (so DSR does not interfere) */
        jcritical_enter();
        {
            /* Get first task */
            task = ctx->list.next;
            if (!task)
            {
                jcritical_leave();
                continue;
            }

#ifdef DEBUG
            if (task->state != JTASK_PENDING)
            {
                jcritical_leave();
                DBG_E(DJOS_SYNC, ("TASK: Task on list is not in "
                    "Pending state but in %d\n", task->state));
                continue;
            }
#endif

            KASSERT(task->cb, ("TASK: %d Scheduled task has no CB ! %p\n", 
                task->type, task));

            /* Get current time */
            jget_time(&time);

#ifdef DEBUG
            j_memcpy(&ctx->run_start, &time, sizeof(jtime_t));
#endif

            DBG_V(DJOS_SYNC, ("TASK: %d Task thread checking %p [%ld] %s\n",
                type, task, TIME_DIFF(time, task->timeout),
                TIME_OVER(time, task->timeout) ? "ready" : "not ready"));

            /* Check if its too soon to run the task */
            if (!TIME_OVER_MS(time, task->timeout))
            {
                jcritical_leave();
                DBG_V(DJOS_SYNC, ("TASK: %d Still not time for %p left %ld\n",
                    task->type, task, TIME_DIFF(time, task->timeout)));
                continue;
            }

            cb = task->cb;
            arg = task->arg;

#ifdef DEBUG
            ctx->curr_task = task;
#endif
            /* Remove from task list */
            task_remove(task);

            task->state = JTASK_RUNNING;

            DBG_I(DJOS_SYNC, ("TASK: %d Running task %p\n", task->type, task));
        }
        jcritical_leave();

	/* Call task's callback */
	cb(arg);
       
        jcritical_enter();
        switch (task->state)
        {
        case JTASK_RUNNING:
            task->state = JTASK_STOPPED;
            break;
        case JTASK_RUN_N_PEND:
            task->state = JTASK_PENDING;
            break;
        case JTASK_STOPPING:
            task->state = JTASK_STOPPED;
            /* Wakeup anyone who wants to know what happened 
             * to the thread/tasks */
            jwakeup(task->sleep_handle);

            break;
#ifdef DEBUG
        default:
            jcritical_leave();
            j_panic("TASK: Unexpected state of finished thread, %d\n",
                task->state);
#endif
        }
        jcritical_leave();
        
#ifdef DEBUG
	ctx->curr_task = NULL;
#endif
    }

#ifndef CONFIG_TASK_SINGLE
    if (type == TASK_CLASS_DRIVER)
        CORE_SAFE_LEAVE;
#endif

    DBG_I(DJOS_SYNC, ("TASK: %d Task thread shutting down\n", type));
    ctx->flags |= TASK_THREAD_FINISHED;
}

/**
 * Function name:  task_thread_init
 * Description: Initialize and start a single task thread
 * Parameters: 
 *     @index: Type of task thread to start
 *
 * Return value: result_t
 * Scope: local
 **/
static result_t task_thread_init(jtask_type index)
{
    result_t rc;
    task_thread_h ctx = &(task_thread_arr[index]);

    KASSERT(ctx, ("TASK: %d Trying to init a thread without a context\n", 
        index));

    j_memset(ctx, 0, sizeof(struct task_thread_s));

    /* Initialize thread sleep mutex */
    rc = jmsleep_init(&ctx->sleep_handle);
    if (rc)
	goto error;
    
    ctx->flags |= TASK_THREAD_SLEEP_HANDLE_INIT;

    /* Start the task thread */
#ifdef DEBUG
    ctx->state = TASK_THREAD_SLEEPING;
#endif

    ctx->flags |= TASK_THREAD_ACTIVE;

#if defined(DEBUG) && !defined(CONFIG_TASK_SINGLE)
#ifndef CONFIG_NO_DEBUG_THREAD
    if (index == TASK_DEBUG)
    {
        rc = jthread_create(task_monitor_thread, (void *)index, 
            (os_thread_priority)index, &ctx->handle);
    }
    else
#endif
#endif
    {
        rc = jthread_create(task_thread, (void *)index, 
            (os_thread_priority)index, &ctx->handle);
    }
    if (rc)
	goto error;
    
    ctx->flags |= TASK_THREAD_THREAD_INIT;

    return UWE_OK;

error:
    task_thread_uninit(index);

    return rc;
}

/**
 * Function name:  task_thread_uninit
 * Description: Uninitialize a single task thread
 * Parameters: 
 *     @index: Type of task thread to un-initialize
 *     Scope: local
 *    */
static void task_thread_uninit(jtask_type index)
{
    task_thread_h ctx = &(task_thread_arr[index]);

    DBG_I(DJOS_SYNC, ("TASK: %d Starting thread uninit\n", index));
   
    if (ctx->flags & TASK_THREAD_THREAD_INIT)
    {
        /* Check if there are any pending tasks left */
        if (ctx->list.next)
        {
#ifdef DEBUG
            jtask_h ptr;

            DBG_E(DJOS_SYNC, ("TASK: %d Task thread still has "
                "tasks left [%x]\n", index, ctx->list.next));

            for (ptr = ctx->list.next; ptr; ptr = ptr->next)
            {
                DBG_E(DJOS_SYNC, ("TASK: - Task %p timeout %d from [%s:%d]\n",
                    ptr, ptr->timeout, ptr->file, ptr->line));
            }
#endif
            ctx->list.next = NULL;
        }

        /* Signal thread that it should die */
        ctx->flags &= ~TASK_THREAD_ACTIVE;

        jwakeup(ctx->sleep_handle);

        /* Wait for thread to stop */
        while (!(ctx->flags & TASK_THREAD_FINISHED))
        {
            DBG_I(DJOS_SYNC, ("TASK: %d waiting for task to die\n", index));
            jdelay_ms(55);
        }
    }

    if (ctx->flags & TASK_THREAD_SLEEP_HANDLE_INIT)
    {
        ctx->flags &= ~TASK_THREAD_SLEEP_HANDLE_INIT;
	jmsleep_uninit(ctx->sleep_handle);
    }
}

/**
 * Function name:  task_threads_init
 * Description: Initialize all task threads
 * Parameters: 
 *
 * Return value: result_t
 * Scope: local
 **/
result_t task_threads_init(void)
{
    result_t rc = UWE_OK;
    int_t i;

    /* Start all the threads */
    for (i = 0; i < TASK_TYPE_COUNT && !rc; i++)
	rc = task_thread_init((jtask_type)i);

    /* If all is fine, return */
    if (rc) 
        goto error;
    
    return UWE_OK;

error:
    /* Un-Init what we did manage to start */
    for (i--; i >= 0; i--)
	task_thread_uninit((jtask_type)i);

    return rc;
}

/**
 * Function name:  task_threads_uninit
 * Description: Un-Initialize all the task threads
 * Parameters: 
 * Scope: local
 **/
void task_threads_uninit(void)
{
    int_t i;

    for (i = 0; i < TASK_TYPE_COUNT; i++)
	task_thread_uninit((jtask_type)i);
}

#if defined(DEBUG) && !defined(CONFIG_TASK_SINGLE)
/* Approximate time between stack getting stuck and developer 
 * resetting the pc */
#define TASK_MAX_REASONABLE_RUN_TIME 33000

/**
 * Function name:  task_list_dump
 * Description: Prints out the information about each task in the schedule
 * Parameters: 
 *     @index: Index of task thread
 *     Scope: local
 *    */
static void task_list_dump(jtask_type index)
{
    uint32_t i;
    jtask_h task;
    jtime_t time;
    task_thread_h ctx = &(task_thread_arr[index]);
    jget_time(&time);

    DBG_E(DJOS_SYNC, ("TASK: %d Dumping task list, Runs: %ld\n",
	index, ctx->task_runs));

    for (i = 0, task = ctx->list.next; task; i++, task = task->next)
    {
        DBG_E(DJOS_SYNC, ("TASK: %d %ld : task %p [%p:%p] in %ld - [%s:%d]\n",
            index, i, task, task->cb, task->arg, 
	    TIME_DIFF(time, task->timeout), task->file, task->line));
    }
}

/**
 * Function name:  task_monitor_check
 * Description: Check if current task is running too long and if there are tasks
 * that have been waiting too long
 * Parameters: 
 *     @index: Index of task thread to check
 *
 * Return value: 0 if there are no suspicious tasks and non-zero otherwise
 * Scope: local
 **/
static result_t task_monitor_check(jtask_type index)
{
    jtask_h task;
    jtime_t time;
    task_thread_h ctx = &(task_thread_arr[index]);
    int32_t run_time;
    result_t rc = UWE_OK;
    
    if (ctx->flags & TASK_THREAD_FINISHED)
	return UWE_OK;

    jget_time(&time);

    if (ctx->state == TASK_THREAD_RUNNING)
    {
	/* Check if current task has been running too long */
	run_time = TIME_DIFF(ctx->run_start, time);
	if (run_time > TASK_MAX_REASONABLE_RUN_TIME)
	{
	    DBG_E(DJOS_SYNC, ("TASK: %d Possible deadlock:\n", index));
	    DBG_E(DJOS_SYNC, ("  Task %p [%p:%p] "
		"from [%s:%d] run %ld msec\n",
		ctx->curr_task, ctx->curr_task->cb, 
		ctx->curr_task->arg, ctx->curr_task->file, 
                ctx->curr_task->line, run_time));
            rc = UWE_BUSY;
	}
    }
	
    /* Check if there are any tasks which have been waiting too long */
    for (task = ctx->list.next; task; task = task->next)
    {
	if (TIME_DIFF(time, task->timeout) < -TASK_MAX_REASONABLE_RUN_TIME)
	{
	    DBG_E(DJOS_SYNC, ("TASK: %d Possible deadlock:\n", index));
	    DBG_E(DJOS_SYNC, ("  Task %p [%p:%p] from [%s:%d] "
                "waiting for %ld msec\n", task, task->cb, task->arg, 
                task->file, task->line, -(TIME_DIFF(time, task->timeout))));
            rc = UWE_BUSY;
	}
    }

    return rc;
}

/**
 * Function name:  task_monitor_thread
 * Description: Runs deadlock detection on all task threads periodicaly
 * Parameters: 
 *     @thread_arg: Index of the task_monitor thread in task_array
 *     Scope: local
 *    */
static void task_monitor_thread(void *thread_arg)
{
    jtask_type type = (jtask_type)((uint32_t)thread_arg);
    task_thread_h ctx = &(task_thread_arr[type]);
    result_t rc;
    int_t i;
    uint_t last_thread =
#ifndef CONFIG_NO_DEBUG_THREAD
        TASK_DEBUG;
#else
        TASK_TYPE_COUNT;
#endif

    DBG_I(DJOS_SYNC, ("TASK: Task monitor thread created\n"));

    /* Run executing tasks until stack uninit */
    while (ctx->flags & TASK_THREAD_ACTIVE)
    {
        DBG_X(DJOS_SYNC, ("TASK: Task monitor thread running\n"));

        /* Check all thread lists for problems */
        for (i = 0; i < last_thread; i++)
        {
            rc = task_monitor_check((jtask_type)i);
            if (rc)
                task_list_dump((jtask_type)i);
        }

        jmsleep(ctx->sleep_handle, 5000);
    }

    DBG_I(DJOS_SYNC, ("TASK: Task monitor thread shutting down\n"));
    ctx->flags |= TASK_THREAD_FINISHED;
}

#endif

#endif

#ifndef SINGLE_THREADED
static jmutex_h CoreMtx;
static jmutex_h GlobalMtx;
#endif

#ifndef SINGLE_THREADED
void jcore_safe_enter(void)
{
    jmutex_lock(CoreMtx);
}

void jcore_safe_leave(void)
{
   jmutex_unlock(CoreMtx);
}

result_t jos_safe_init(void)
{
    return jmutex_init(&GlobalMtx);
}

void jos_safe_uninit(void)
{
    jmutex_uninit(GlobalMtx);
}

void jos_safe_enter(void)
{
    os_mutex_lock(GlobalMtx);
}

void jos_safe_leave(void)
{
    os_mutex_unlock(GlobalMtx);
}

void jos_mutex_lock(jmutex_h mtx_h)
{
    jsafe_leave();
    os_mutex_lock(mtx_h);
    jsafe_enter();
}

void jos_mutex_unlock(jmutex_h mtx_h)
{
    os_mutex_unlock(mtx_h);
}

#ifdef DEBUG_SYNC
typedef struct jsafe_info_s {
    uint32_t    locker_id;
    char        *locker_file;
    int         locker_line;
    bool_t      locked;
    os_mutex_h  os_handle;
} jsafe_info_t;

result_t jmutex_init_d(jmutex_h *mtx_h, char *file, int line)
{
    jsafe_info_t *info;
    result_t rc;
    
    info = jmalloc(sizeof(struct jsafe_info_s), M_ZERO);
    if (!info)
        return UWE_NOMEM;

    rc = os_mutex_init(&info->os_handle);
    if (rc)
    {
        jfree(info);
        return rc;
    }

    *mtx_h = (jmutex_h)info;

    return UWE_OK;
}

void jmutex_uninit_d(jmutex_h mtx_h, char *file, int line)
{
    jsafe_info_t *info = (jsafe_info_t *)mtx_h;
    KASSERT(info, ("JOS: No mutex handle given to jmutex_uninit [%s:%d]\n",
        file, line));

    KASSERT(!info->locked, ("JOS: Uninit at [%s:%d] of a "
        "mutex locked at [%s:%d]\n", file, line,
        info->locker_file, info->locker_line));

    os_mutex_uninit(info->os_handle);
    jfree(info);
}

void jos_mutex_lock_checked(jmutex_h mtx_h, char *file, int line)
{
    jsafe_info_t *info = (jsafe_info_t *)mtx_h;

    jcritical_enter();
    {
        KASSERT(info, ("JOS: No mutex handle given to mutex_lock [%s:%d]\n",
            file, line));

        KASSERT(!(info->locked && info->locker_id == jget_context()),
            ("JOS: Thread holding %s is trying to "
            "lock it again [%s:%d], last locked at [%s:%d]\n", 
            (mtx_h != GlobalMtx ? "mutex" : "Global"), file, line,
            info->locker_file, info->locker_line));
    }
    jcritical_leave();

    os_mutex_lock(info->os_handle);

    info->locked = 1;
    info->locker_file = file;
    info->locker_line = line;
    info->locker_id = jget_context();
}

void jos_safe_enter_d(char *file, int line)
{
    jos_mutex_lock_checked(GlobalMtx, file, line);
}

void jos_safe_leave_d(char *file, int line)
{
    jmutex_unlock_d(GlobalMtx, file, line);
}

bool_t jos_safe_check(char *file, int line)
{
    jsafe_info_t *global_info = GlobalMtx;

    KASSERT(global_info->locked, 
        ("JOS: GlobalMtx is not locked ! [%s:%d]\n", file, line));

    KASSERT(global_info->locker_id == jget_context(),
        ("JOS: Thread running at [%s:%d] while GlobalMtx is "
        "held by someone else, taken at [%s:%d]\n", file, line,
        global_info->locker_file, global_info->locker_line));

    DBG_X(DJOS_SYNC, ("JOS: Current thread at [%s:%d] %x taken GlobalMtx"
        "at [%s:%d]\n", file, line, jget_context(),
        global_info->locker_file, global_info->locker_line));

    return 1;
}

void jmutex_lock_d(jmutex_h mtx_h, char *file, int line)
{
    jos_safe_leave_d(file, line);
    jos_mutex_lock_checked(mtx_h, file, line);
    jos_safe_enter_d(file, line);
}

void jmutex_unlock_d(jmutex_h mtx_h, char *file, int line)
{
    jsafe_info_t *info = (jsafe_info_t *)mtx_h;
    
    KASSERT(info, ("JOS: No mutex handle given to jmutex_unlock [%s:%d]\n",
        file, line));

    KASSERT(info->locked, ("JOS: Unlocking %s without it "
        "being locked [%s:%d]\n",
        (mtx_h != GlobalMtx ? "mutex" : "Global"), file, line));

    KASSERT(info->locker_id == jget_context(),
        ("JOS: Unlocking %s at [%s:%d] that was locked "
        "by another thread at [%s:%d]\n", 
        (mtx_h != GlobalMtx ? "mutex" : "Global"), file, line,
        info->locker_file, info->locker_line));

    info->locked = 0;
    info->locker_id = 0;
    info->locker_file = "none";
    info->locker_line = 0;

    os_mutex_unlock(info->os_handle);
}

#endif
#endif

/* Internal JOS Critical Section lock */
static struct jcritical_lock_s jcritical_lock;

/**
 * Function name:  jos_sync_init
 * Description: Initialize all sync releated jos implementations
 * Parameters: 
 *
 * Return value: result_t
 * Scope: global
 **/
result_t jos_sync_init(void)
{
    result_t rc = UWE_OK;

    DBG_I(DJOS_SYNC, ("JOS: Starting sync init\n"));

#ifndef SINGLE_THREADED
# ifndef CONFIG_TEST_PORT
    rc = task_threads_init();
    if (rc)
        goto Exit;
# endif

    rc = jmutex_init(&CoreMtx);
    if (rc)
    {
        task_threads_uninit();
        goto Exit;
    }

 Exit:
#endif
       
    DBG_I(DJOS_SYNC, ("JOS: Finished sync init %d\n", rc));

    return rc;
}

/**
 * Function name:  jos_sync_uninit
 * Description: Un-initialize all sync releated jos implementations
 * Parameters: 
 * Scope: global
 **/
void jos_sync_uninit(void)
{
    DBG_I(DJOS_SYNC, ("JOS: Starting sync un-init\n"));
#ifndef SINGLE_THREADED
# ifndef CONFIG_TEST_PORT
    task_threads_uninit();
# endif
    jmutex_uninit(CoreMtx);

    KASSERT(!jcritical_lock.count, ("JOS: Still in critical section.\n"));
    jcritical_lock.count = 0;
# ifdef DEBUG_SYNC
    jcritical_lock.initialized = 0;
    jcritical_lock.locker_file = NULL;
    jcritical_lock.locker_line = 0;
# endif
#endif
    DBG_I(DJOS_SYNC, ("JOS: Finished sync un-init\n"));
}

void jos_critical_enter(void)
{
    /* first check then increase */
    if (!jcritical_lock.count)
        os_critical_enter();
    jcritical_lock.count++;
}

void jos_critical_leave(void)
{
    /* first decrease then check */
    jcritical_lock.count--;
    if (!jcritical_lock.count)
        os_critical_leave();
}

uint_t jos_critical_check(void)
{
    return jcritical_lock.count;
}

#ifdef DEBUG_SYNC
void jos_critical_enter_d(char *file, int_t line)
{
    DECLARE_FNAME("jos_critical_enter_d");

    if (!jcritical_lock.initialized)
    {
        jcritical_lock.count = 0;
#ifdef DEBUG_SYNC
        jcritical_lock.initialized = 1;
        jcritical_lock.locker_file = NULL;
        jcritical_lock.locker_line = 0;
#endif
    }

    DBG_V(DJOS_SYNC, ("%s: Entering count [%d] within [%s:%d]. previous enter "
        "within [%s:%d]\n", fname, jcritical_lock.count, file, line,
        jcritical_lock.locker_file ? jcritical_lock.locker_file : "none",
        jcritical_lock.locker_line));

    jos_critical_enter();	      

    jcritical_lock.locker_file = file;
    jcritical_lock.locker_line = line;
}

void jos_critical_leave_d(char *file, int_t line)
{       
    DECLARE_FNAME("jos_critical_leave_d");

    if (!jcritical_lock.initialized)
    {
        DBG_W(DJOS_SYNC, ("%s: Critical lock is not initialize, [%s,%d]\n",
            fname, file, line));
    }

    jos_critical_leave();

    DBG_V(DJOS_SYNC, ("%s: Leaving count [%d] within "
        "[%s:%d]. Last enter within [%s:%d]\n", fname,
        jcritical_lock.count, file, line, jcritical_lock.locker_file,
        jcritical_lock.locker_line));

    if (!jcritical_lock.count)
    {
        jcritical_lock.locker_line = 0;
        jcritical_lock.locker_file = NULL;
    }
}

uint_t jos_critical_check_d(char *file, int_t line)
{						      
    DECLARE_FNAME("jos_critical_check_d");

    DBG_V(DJOS_SYNC, ("%s: Checking depth count [%d] within"
        " [%s:%d]. Last enter within [%s:%d]\n", fname,
        jcritical_lock.count, file, line, 
        jcritical_lock.locker_file ? jcritical_lock.locker_file : "none",
        jcritical_lock.locker_line));

    return jos_critical_check();
}
#endif

