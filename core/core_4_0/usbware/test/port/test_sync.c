/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include "test_port.h"
#include <test.h>

#define UPPER_LIMIT_DELAY  30 /* % */

#define TIME_DIFF_USEC(start, end) \
	(((end).tv_sec - (start).tv_sec) * (1000 * 1000) + \
	((end).tv_usec - (start).tv_usec))

#define CHECK_DELAY(diff, start, end, delay, limit) \
(diff(start, end) >= (delay) && diff(start, end) <= \
((delay) * ((limit) + 100) / 100))

DEC_TEST(port_sync_delay_us)
{
    int32_t delay;
    os_time_t start, end;

    READ_PARAM_INT_OPTIONAL("delay", 	delay, 20 * 1000);

    os_get_time(&start);

    os_delay_us((uint32_t)delay);
    
    os_get_time(&end);

    if (!CHECK_DELAY(TIME_DIFF_USEC, start, end, delay, UPPER_LIMIT_DELAY))
    {
        /* Check if delay failed due to a low system tick precision */
        if (TIME_DIFF_USEC(start, end) > delay + (int32_t)(2000000 / os_get_hz()))
        {
            DBG_E(DTESTS, ("port_sync_delay_us: requested delay was %d, "
                "Actual delay was %d\n", delay, TIME_DIFF_USEC(start, end)));
            return UWE_TEST_FAILED;
        }
        DBG_W(DTESTS, ("Warning: low system tick precision- requested delay was"
            " %d, Actual delay was %d\n", delay, TIME_DIFF_USEC(start, end)));
    }

    return UWE_OK;
}

DEC_TEST(port_sync_delay_ms)
{
    int32_t delay, limit;
    os_time_t start, end;

    READ_PARAM_INT_OPTIONAL("delay", 	delay,	1000);
    READ_PARAM_INT_OPTIONAL("limit", 	limit,	UPPER_LIMIT_DELAY);

    os_get_time(&start);

    os_delay_ms((uint32_t)delay);
    
    os_get_time(&end);

    if (!CHECK_DELAY(TIME_DIFF, start, end, delay, limit))
    {
	DBG_E(DTESTS, ("port_sync_delay_ms: requested delay was %d, "
	    "Actual delay was %d\n", delay, TIME_DIFF(start, end)));
	return UWE_TEST_FAILED;
    }
	    
    return UWE_OK;
}

DEC_TEST(port_sync_delay_ms_short)
{
    TEST_TRY_PARAM(TEST_PORT_SYNC_DELAY_MS, "delay = 2 limit = 1000");
    return UWE_OK;
}
#ifndef SINGLE_THREADED
DEC_TEST(port_sync_msleep)
{
    int32_t delay;
    result_t rc;
    os_time_t start, end;
    void *sleep_handle = NULL; 

    READ_PARAM_INT_OPTIONAL("delay", 	delay,	1000);
    
    if (os_msleep_init(&sleep_handle))
    {
        DBG_E(DTESTS,("Out of memory\n"));
        return UWE_TEST_FAILED;
    }

    os_get_time(&start);

    rc = os_msleep(sleep_handle, (uint32_t)delay);
    
    os_get_time(&end);
    os_msleep_uninit(sleep_handle);

    /* Check that the return value is correct */
    if (rc != UWE_TIMEDOUT)
    {
	DBG_E(DTESTS, ("port_sync_msleep: expected UWE_TIMEDOUT, got %ld\n",
	    rc));
	return UWE_TEST_FAILED;
    }

    if (!CHECK_DELAY(TIME_DIFF, start, end, delay, UPPER_LIMIT_DELAY))
    {
	DBG_E(DTESTS, ("port_sync_msleep: requested delay was %d, "
	    "Actual delay was %d\n", delay, TIME_DIFF(start, end)));
	return UWE_TEST_FAILED;
    }
	    
    return UWE_OK;
}

uint32_t data_msleep;

static void test_thread_msleep(void *arg)
{
    os_delay_ms(1000);

    data_msleep = 26566;
    os_wakeup(arg);
    data_msleep = 26567;
}

DEC_TEST(port_sync_msleep_zero)
{
    result_t rc;
    void *handle; 
    void *sleep_handle = NULL;
    
    data_msleep = 1;

    if (os_msleep_init(&sleep_handle))
    {
        DBG_E(DTESTS,("Out of mem\n"));
        return UWE_NOMEM;
    }

    rc = os_thread_create(test_thread_msleep, sleep_handle, 
        THREAD_PRIORITY_CONTROLLER, &handle);
    if (rc)
    {
	RETURN_WITH_ERROR(DTESTS, rc, ("port_sync_msleep_zero: "
	    "os_thread_create failed\n"));
    }
    
    rc = os_msleep(sleep_handle, 0);
    if (rc == UWE_TIMEDOUT)
    {
	RETURN_WITH_ERROR(DTESTS, UWE_TEST_FAILED, ("port_sync_msleep_zero: "
	    "os_msleep returned UWE_TIMEDOUT\n"));
    }

    if (data_msleep == 26566)
    {
	RETURN_WITH_ERROR(DTESTS, UWE_TEST_FAILED, ("port_sync_msleep_zero: wake "
	    "caused a context switch\n"));
    }

    if (data_msleep != 26567)
    {
	RETURN_WITH_ERROR(DTESTS, UWE_TEST_FAILED, ("port_sync_msleep_zero: data "
	    "is corrupted\n"));
    }

    os_msleep_uninit(sleep_handle);
    return UWE_OK;
}

DEC_TEST(port_sync_wake_before_msleep)
{
    int32_t delay;
    result_t rc;
    os_time_t start, end;
    void * sleep_handle = NULL; 

    READ_PARAM_INT_OPTIONAL("delay", 	delay,	1000);

    if (os_msleep_init(&sleep_handle))
    {
	RETURN_WITH_ERROR(DTESTS, UWE_TEST_FAILED, ("port_sync_wake_before_msleep:"
	    " Unable to allocate sleep handle:\n"));
    }

    os_wakeup(sleep_handle); 

    os_get_time(&start);
   
    /* should return immediate */
    rc = os_msleep(sleep_handle, (uint32_t)delay);
    
    os_get_time(&end);

    os_msleep_uninit(sleep_handle);

    /* Check that the return value is correct */
    if (rc == UWE_TIMEDOUT)
    {
	RETURN_WITH_ERROR(DTESTS, UWE_TEST_FAILED, ("port_sync_wake_before_msleep:"
	    " os_msleep return UWE_TIMEDOUT\n"));
    }

    if (TIME_DIFF(start, end) >= delay )
    {
	RETURN_WITH_ERROR(DTESTS, UWE_TEST_FAILED, ("port_sync_wake_before_msleep:"
	    " os_msleep return after %d msec\n", TIME_DIFF(start, end)));
    }
	    
    return UWE_OK;
}

static void test_thread_create(void *arg)
{
    int_t *data = arg; 

    (*data) = 25;

    os_delay_ms(2 * 1000);

    (*data) = 100;
}

DEC_TEST(port_sync_thread_create)
{
    int_t data;
    result_t rc;
    void *handle;

    data = 5;

    rc = os_thread_create(test_thread_create, &data, 
        THREAD_PRIORITY_CONTROLLER, &handle);
    if (rc)
	return rc;

    /* Check that we got a handle */
    if (!handle)
	return UWE_TEST_FAILED;

    /* Give thread time to start and change 5 into 25 */
    os_delay_ms(1 * 1000);

    if (data != 25)
	return UWE_TEST_FAILED;

    data = 10;

    /* Give thread time to finish its 1sec sleep and change 10 into 100 */
    os_delay_ms(2 * 1000);

    if (data != 100)
	return UWE_TEST_FAILED;

    return UWE_OK;
}

uint32_t data_wakeup;

static void test_thread_wakeup(void *arg)
{
    void *sleep_h = NULL;

    if (os_msleep_init(&sleep_h))
    {
	DBG_E(DTESTS, ("test_thread_wakeup: failed to allocate sleep "
            "handle\n"));
        return;
    }
    
    os_msleep(sleep_h, 1000);

    data_wakeup = 2;

    /* Waking up test thread - should not cause a context switch */
    os_wakeup(arg);
    
    data_wakeup = 3;

    /* Test thread now should run and see data = 3 */
    os_msleep(sleep_h, 1000);

    data_wakeup = 4;

    os_msleep_uninit(sleep_h);

    /* Let the test know we finished */
    os_wakeup(arg);
}

DEC_TEST(port_sync_wakeup)
{
    result_t rc;
    void *handle;
    void *sleep_handle = NULL;

    if (os_msleep_init(&sleep_handle))
    {
	RETURN_WITH_ERROR(DTESTS, UWE_TEST_FAILED, ("port_sync_wakeup:"
	    " Unable to allocate sleep handle:\n"));
    }

    data_wakeup = 1;
    
    rc = os_thread_create(test_thread_wakeup, sleep_handle, 
        THREAD_PRIORITY_CONTROLLER, &handle);
    if (rc)
	return rc;

    os_msleep(sleep_handle, 10000);

    /* Check that wakeup made us run before thread had its second sleep 
     * and changed data to 4 */
    if (data_wakeup != 3)
	return UWE_TEST_FAILED;

    /* Wait for the test thread to die */
    os_msleep(sleep_handle, 10000);
    
    os_msleep_uninit(sleep_handle);

    return UWE_OK;
}

static jmutex_h mtx1, mtx2;

static void test_thread_mutex(void *arg)
{
    int_t *data = arg;
    
    jmutex_lock(mtx2);

    *data = 2;
   
    /* this mutex is already captured - switch context */
    jmutex_lock(mtx1);
    
    *data = 3;

    jmutex_unlock(mtx1);
    jmutex_unlock(mtx2);
}

DEC_TEST(port_sync_mutex)
{
    result_t rc;
    int_t stage;
    void *handle;
    os_msleep_h sleep_handle;
    
    stage = 1;
    
    rc = os_msleep_init(&sleep_handle);
    if (rc)
    {
        DBG_E(DTESTS, ("port_sync_mutex: Failed init sleep handle\n"));
        goto Error;
    }

    rc = jmutex_init(&mtx1);
    if (rc)
    {
        DBG_E(DTESTS, ("port_sync_mutex: Failed init mtx1\n"));
        goto Error;
    }

    rc = jmutex_init(&mtx2);
    if (rc)
    {
        DBG_E(DTESTS, ("port_sync_mutex: Failed init mtx2\n"));
        goto Error;
    }

    jmutex_lock(mtx1);
    
    rc = os_thread_create(test_thread_mutex, &stage, 
        THREAD_PRIORITY_CONTROLLER, &handle);
    if (rc)
    {
        DBG_E(DTESTS, ("port_sync_mutex: Failed creating thread\n"));
        goto Error;
    }
 
    /* switching context to test thread since the mutex is captured
     * we expect it to return immediatly */
    os_msleep(sleep_handle, 2000);

    /* This means the thread has locked mtx2 and waits on mtx1 */
    if (stage != 2)
    {
        DBG_E(DTESTS, ("port_sync_mutex: thread has locked mtx2 and waits on "
            "mtx1\n"));
	goto Error;
    }

    /* this should cause the test thread to capture mtx1 afer a context switch 
     * due to attempt to lock the captured mtx2 */ 
    jmutex_unlock(mtx1);

    /* this mutex is already captured - switch context */
    jmutex_lock(mtx2);

    /* Thread should have exited */
    if (stage != 3)
    {
        DBG_E(DTESTS, ("port_sync_mutex: thread didn't exit\n"));
	goto Error;
    }

    jmutex_unlock(mtx2);
    goto Exit;

Error:
    rc = UWE_TEST_FAILED;

Exit:
    
    if (mtx1)
        jmutex_uninit(mtx1);
    if (mtx2)
        jmutex_uninit(mtx2);
    if (sleep_handle)
        os_msleep_uninit(sleep_handle);

    return rc;
}
#endif

#define _CRITICAL_LIMIT 5
result_t test_critical(uint_t n)
{
    result_t rc = UWE_OK;
    if (!n)
    {
        if (n + jcritical_check() != _CRITICAL_LIMIT)
            return UWE_INVAL;
        return UWE_OK;
    }
    if (n + jcritical_check() != _CRITICAL_LIMIT)
        rc = UWE_INVAL;
    jcritical_enter();
    rc = test_critical(n-1);
    jcritical_leave();
    if (n + jcritical_check() != _CRITICAL_LIMIT)
        rc = UWE_INVAL;
    return rc;
}

DEC_TEST(port_sync_critical)
{
    result_t rc = UWE_OK;

    rc = test_critical(_CRITICAL_LIMIT);
    if (rc)
        RETURN_WITH_ERROR(DTESTS, rc, ("wrong critical count \n"));
    return rc;
}

DEC_TEST(port_sync_suite)
{
    TEST_TRY(TEST_PORT_SYNC_DELAY_US);
    TEST_TRY(TEST_PORT_SYNC_DELAY_MS);
    TEST_TRY(TEST_PORT_SYNC_DELAY_MS_SHORT);
#ifndef SINGLE_THREADED
    TEST_TRY(TEST_PORT_SYNC_THREAD_CREATE);
    TEST_TRY(TEST_PORT_SYNC_MSLEEP);
    TEST_TRY(TEST_PORT_SYNC_WAKE_BEFORE_MSLEEP);
    TEST_TRY(TEST_PORT_SYNC_WAKEUP);
    TEST_TRY(TEST_PORT_SYNC_MSLEEP_ZERO);
    TEST_TRY(TEST_PORT_SYNC_MUTEX);
#endif
    TEST_TRY(TEST_PORT_SYNC_CRITICAL);
    TEST_TRY(TEST_PORT_SYNC_TASK_SUITE);
    return UWE_OK;
}

DEC_TEST(port_sync_task_suite)
{
    TEST_TRY(TEST_PORT_SYNC_TASK_INIT);
    TEST_TRY(TEST_PORT_SYNC_TASK_SCHEDULE);
    TEST_TRY(TEST_PORT_SYNC_TASK_SCHEDULE_ZERO);
    TEST_TRY(TEST_PORT_SYNC_TASK_SCHEDULE_AGAIN);
    TEST_TRY(TEST_PORT_SYNC_TASK_ONCE);
    TEST_TRY(TEST_PORT_SYNC_TASK_STOP);
    TEST_TRY(TEST_PORT_SYNC_TASK_STOP_RUNNING);
    TEST_TRY(TEST_PORT_SYNC_TASK_UNINIT);
    return UWE_OK;
}

result_t task_threads_init(void);
void task_threads_uninit(void);

DEC_TEST(port_sync_task_init)
{
    return task_threads_init();
}

DEC_TEST(port_sync_task_uninit)
{
    task_threads_uninit();
    return UWE_OK;
}

static void test_thread_task(void *arg)
{
    int_t *data = arg;
    (*data) ++;
}

DEC_TEST(port_sync_task_schedule)
{
    int_t data;
    result_t rc;
    jtask_h task;

    data = 1;
    
    rc = jtask_init(&task, TASK_CONTROLLER);
    if (rc)
	return rc;

    jtask_schedule(task, 2000, test_thread_task, &data);

    jdelay_ms(1000);

    /* Task should not of fired by now */
    if (data != 1)
    {
        DBG_E(DTESTS, ("port_sync_task_schedule: Task should not of have fired "
            "by now\n"));
	return UWE_TEST_FAILED;
    }

    jdelay_ms(2000);

    /* Task should have fired by now */
    if (data != 2)
    {
        DBG_E(DTESTS, ("port_sync_task_schedule: Task should have fired by "
            "now\n"));
	return UWE_TEST_FAILED;
    }

    jtask_uninit(task);

    return UWE_OK;
}

void test_thread_task_zero(void *arg)
{
    int_t *data = arg;
    
    jdelay_us(1000 * 1000);

    (*data) ++;
}

DEC_TEST(port_sync_task_schedule_zero)
{
    int_t data;
    result_t rc;
    jtask_h task;

    data = 1;
    
    rc = jtask_init(&task, TASK_CONTROLLER);
    if (rc)
	return rc;

    jtask_schedule(task, 0, test_thread_task_zero, &data);

    /* Task should not of fired by now */
    if (data != 1)
	return UWE_TEST_FAILED;

    jdelay_ms(2000);

    /* Task should have fired by now */
    if (data != 2)
	return UWE_TEST_FAILED;

    jtask_uninit(task);

    return UWE_OK;
}

DEC_TEST(port_sync_task_schedule_again)
{
    int_t data;
    result_t rc;
    jtask_h task;

    data = 1;
    
    rc = jtask_init(&task, TASK_CONTROLLER);
    if (rc)
	return rc;

    jtask_schedule(task, 4000, test_thread_task, &data);

    jdelay_ms(1000);

    jtask_schedule(task, 1000, test_thread_task, &data);

    jdelay_ms(2000);

    /* Task should have fired by now */
    if (data != 2)
	return UWE_TEST_FAILED;

    jdelay_ms(2000);

    /* Task should not have fired again */
    if (data != 2)
	return UWE_TEST_FAILED;

    jtask_uninit(task);

    return UWE_OK;
}

DEC_TEST(port_sync_task_once)
{
    int_t data;
    result_t rc;
    jtask_h task;

    data = 1;
    
    rc = jtask_init(&task, TASK_CONTROLLER);
    if (rc)
	return rc;

    jtask_schedule(task, 1000, test_thread_task, &data);

    jdelay_ms(3000);

    /* Task should have fired only once */
    if (data != 2)
	return UWE_TEST_FAILED;

    jtask_uninit(task);

    return UWE_OK;
}

DEC_TEST(port_sync_task_stop)
{
    int_t data;
    result_t rc;
    jtask_h task;

    data = 1;
    
    rc = jtask_init(&task, TASK_CONTROLLER);
    if (rc)
	return rc;

    jtask_schedule(task, 2000, test_thread_task, &data);

    jdelay_ms(1000);

    /* Task should have fired by now */
    if (data != 1)
	return UWE_TEST_FAILED;

    jtask_stop(task);

    jdelay_ms(2000);

    /* Task should have been stopped */
    if (data != 1)
	return UWE_TEST_FAILED;

    jtask_uninit(task);

    return UWE_OK;
}

static void test_thread_long_task(void *arg)
{
    int_t *data = arg;
    (*data) ++;
    jdelay_ms(4000);
    (*data) ++;
}

DEC_TEST(port_sync_task_stop_running)
{
    int_t data;
    result_t rc;
    jtask_h task;

    data = 1;
    
    rc = jtask_init(&task, TASK_CONTROLLER);
    if (rc)
	return rc;

    jtask_schedule(task, 0, test_thread_long_task, &data);

    jdelay_ms(1000);

    /* Task should not have fired by now */
    if (data != 2)
    {
        DBG_I(DTESTS, ("Task didn't start\n"));
	return UWE_TEST_FAILED;
    }
    
    jtask_stop(task);
    
    /* Task should have been stopped */
    if (data != 3)
	return UWE_TEST_FAILED;

    jtask_uninit(task);

    return UWE_OK;
}

