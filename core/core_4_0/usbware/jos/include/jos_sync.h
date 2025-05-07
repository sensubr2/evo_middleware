#ifndef _JOS_SYNC_H_
#define _JOS_SYNC_H_

/* Task manipulation methods */
typedef enum {
    /* Soft interrupts */
    TASK_CONTROLLER =   THREAD_PRIORITY_CONTROLLER,

#ifndef CONFIG_TASK_SINGLE
    /* Core specific, non-blocking tasks */
    TASK_CORE =         THREAD_PRIORITY_CORE,

    /* Generic task for use by class & function drivers */
    TASK_CLASS_DRIVER = THREAD_PRIORITY_DRIVER,
    
#ifdef DEBUG
    /* Used by the monitor task, to catch deadlocks. 
     * Must be one before last */
#ifndef CONFIG_NO_DEBUG_THREAD
    TASK_DEBUG =        THREAD_PRIORITY_OTHER, 
#endif
#endif
#endif
    /* Must be last ! */
    TASK_TYPE_COUNT 
} jtask_type;

#ifndef SINGLE_THREADED
typedef struct jtask_s *jtask_h;

result_t jtask_init(jtask_h *task, jtask_type type);
void jtask_uninit(jtask_h task);
void     jtask_stop(jtask_h task);

# ifndef DEBUG
result_t jtask_schedule(jtask_h task, uint32_t timeout, 
    jthread_func cb, void *arg);
# else
#  define jtask_schedule(a,b,c,d)   \
    jtask_schedule_d(a,b,c,d, __FILE__, __LINE__)
result_t jtask_schedule_d(jtask_h task, uint32_t timeout, 
    jthread_func cb, void *arg, char *file, int_t line);
# endif

# define CORE_SAFE_ENTER        jcore_safe_enter()
# define CORE_SAFE_LEAVE        jcore_safe_leave()
void jcore_safe_enter(void);
void jcore_safe_leave(void);
#else
# define CORE_SAFE_ENTER        do { } while (0)
# define CORE_SAFE_LEAVE        do { } while (0)
#endif

#endif

