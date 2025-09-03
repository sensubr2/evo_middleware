/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_SYNC_H_
#define _PORT_SYNC_H_

/* Thread priorities enumeration.
 * The first three values must correspond to jtask_type and are for use by
 * the stack's task threads. 
 * THREAD_PRIORITY_OTHER is used by all additional threads required for
 * specific driver purposes. 
 * The priorities are ordered from highest to lowest (0 - highest) */
typedef enum {
    THREAD_PRIORITY_CONTROLLER = 0,
    THREAD_PRIORITY_CORE,
    THREAD_PRIORITY_DRIVER,
    THREAD_PRIORITY_OTHER
} os_thread_priority;

result_t os_thread_create(jthread_func func, void *arg, 
    os_thread_priority priority, void **handle);

uint32_t os_get_context(void);

result_t os_mutex_init(os_mutex_h *mtx);
void os_mutex_uninit(os_mutex_h mtx);
void os_mutex_lock(os_mutex_h mtx);
void os_mutex_unlock(os_mutex_h mtx);

void os_critical_enter(void);
void os_critical_leave(void);

result_t os_timer_init(os_timer_h *timer);
void os_timer_uninit(os_timer_h timer);
void os_timer_reset(os_timer_h timer, uint32_t msec, jthread_func func,
    void *arg);
void os_timer_stop(os_timer_h timer);
bool_t os_timer_pending(os_timer_h timer);
    
void os_delay_ns(uint32_t nsec);
void os_delay_us(uint32_t usec);
void os_delay_ms(uint32_t msec);

result_t os_msleep_init(os_msleep_h *msleep_h);
void  os_msleep_uninit(os_msleep_h msleep_h);
result_t os_msleep(os_msleep_h msleep_h, uint32_t timeout);
result_t os_wakeup(os_msleep_h msleep_h);

void os_get_time(os_time_t *time);
uint32_t os_get_hz(void);

/* context tracker (ISR, DSR or normal) */
#define NORMAL_CONTEXT 0x1
#define DSR_CONTEXT 0x2
#define ISR_CONTEXT 0x4
extern uint8_t curr_ctx;

#ifdef DEBUG
#define ASSERT_CONTEXT(valid_ctx)                               \
    do {                                                        \
        if (!((curr_ctx) & (valid_ctx)))                        \
        {                                                       \
            os_panic("%s (%d): %s context invaild here!\n",     \
                __FILE__, __LINE__,                             \
                (curr_ctx == ISR_CONTEXT) ?  "ISR" :            \
                (curr_ctx == DSR_CONTEXT) ? "DSR" : "NORMAL");  \
        }                                                       \
    } while (0)
#else

#define ASSERT_CONTEXT(valid_ctx)                               

#endif

#endif

