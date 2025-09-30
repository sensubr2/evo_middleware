/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */
#include <stdlib.h>

#include <errno.h>

#include <systemitc_api.h>
#include <assert.h>
#include <http_scheduler.h>
#include "http_async_ext.h"
#include <http_api.h>
#include "http_dbg.h"

#define HTTP_SCHEDULER_TIME_WINDOW_MS                 50
#define HTTP_SCHEDULER_SLEEPING_TIME_IF_NOTHING_MS    1000
#define HTTP_SCHEDULER_STRERROR_R_BUFFER_SIZE         64U


#define HTTP_SCHEDULER_INVALID_TIMEOUT 				0x7FFFFFFF

/* alarm id that will be called inside the client callback */
http_scheduler_alarm_id g_stored_alarm_id = NULL;

/* flag to mark if recursive alarm needs to be destroyed */
bool g_stored_alarm_to_be_destroyed = false;

typedef struct http_scheduler_fds
{
        int *fd_list;
        size_t fd_list_length;
}http_scheduler_fds_t;


/*********************************************/
/* internal functions to handle ALARMS */
/*********************************************/
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
static SYSTEM_STATUS http_scheduler_intern_find_alarm_node_and_data_by_id(SYSTEMUTIL_DLIST_List_t alarm_list,
                                                                          const http_scheduler_alarm_id id,
                                                                          SYSTEMUTIL_DLIST_ListNode_t * nodeToFind,
                                                                          http_scheduler_alarm_t ** dataToFind);

static SYSTEM_STATUS http_scheduler_intern_insert_alarm(const http_scheduler_handle_t *sched_hdl,
                                                        int msec_timeout,
                                                        http_scheduler_alarm_cb alarm_callback,
                                                        uint32_t option_flags,
                                                        void * userctx,
                                                        http_scheduler_alarm_id * id);

/* static function to sort alarm links by expiration date */
static int32_t http_scheduler_compare_with_exp_date_cb(const void *dataLeft,
                                                       const void *dataRight);

static SYSTEM_STATUS http_scheduler_intern_alarm_reschedule_by_id(const http_scheduler_handle_t *sched_hdl,
                                                                  http_scheduler_time_ref time_ref,
                                                                  int msec_timeout,
                                                                  const http_scheduler_alarm_id id);

static struct timeval http_scheduler_milliseconds_to_timeval(int timer_in_msec);

/* Computes the next timeout value to be passed to a poll() call according to the pending timeout dates */
static SYSTEM_STATUS http_scheduler_compute_alarms(http_scheduler_handle_t *sched_hdl,
                                                   int *msec_timeout);

/* intern function to process timeouts */
static SYSTEM_STATUS http_scheduler_process_and_remove_alarm_nodes( http_scheduler_handle_t * sched_hdl);

/* intern function to integrate newly added alarms */
static SYSTEM_STATUS http_scheduler_refresh_alarms(const SYSTEMUTIL_DLIST_List_t *alarm_list);

static int32_t http_scheduler_check_hot_alarms(int32_t ref_msec_time,
                                               const http_scheduler_alarm_t * data_to_check,
                                               int32_t msec_time_window);

static int32_t http_scheduler_timeval_to_milliseconds(struct timeval timer);

static int32_t http_scheduler_compare_with_given_alarm_id_cb(const void *list,
                                                             const void *givenId);

/* Actual Issue: During IP client boot up, http response was not received from gateway for device
information (http://<Gateway IP>:4730/devices/) query.

Analysis: Since we have enabled the SET_TIME_IN_KERNEL, in the boot up default time is set as build
time (ex:15Apr19 13:00:00) and if we query time via gettimeofday() api it will return the same.
During IP client boot up, time information (http://<<Gatway IP>>/middleware/client/time) and
device information (http://<Gateway IP>:4730/devices/) are queried from gateway. If time response
is received before device information, current time will be set in the kernel and time will be changed
to current time (ex: 16Apr19 12:00:00). Due to this forward time change http scheduler alarm is
expired (InactivityTimeout=300 in http.cfg) for device information query and IP client is not receiving
http response for device information.

This issue is applicable for gateway and IVP whenever the time is changed to future due to TDT/TOT
or any other sources.

This time switch is happening due to gettimeofday() api is used in http scheduler. Since
SET_TIME_IN_KERNEL features is enabled we have to use monotonic time and modified the same to fix
it.
*/
#ifdef SET_TIME_IN_KERNEL
static void http_scheduler_get_timeval (struct timeval *tvnow);
#endif
#endif

/*********************************************/
/* internal functions to handle FILE DESCRIPTORS */
/*********************************************/

/* internal functions to add/delete a fd or group of fd in the DLIST */
static SYSTEM_STATUS http_scheduler_add_fds_node(http_scheduler_handle_t *sched_hdl,
                                                 int *fd_list, size_t fd_list_length,
                                                 unsigned short subscription_events_bitmask,
                                                 http_scheduler_fd_to_monitor_cb action_callback,
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
                                                 const http_scheduler_alarm_id *idle_timeout_id,
#endif
                                                 http_scheduler_group_of_fd_id  *group_id,
                                                 void * userctx);

static SYSTEM_STATUS http_scheduler_del_fds_node(http_scheduler_handle_t *sched_hdl,
                                                 int *fd_list, size_t fd_list_length);


/* internal callback to retrieve a node in the DLIST following the given file descriptor(s) */
static int32_t http_scheduler_compare_with_given_fds_cb(const void *list,
                                                        const void *givenFds);


/* internal functions to add/delete te internal itc */
static SYSTEM_STATUS http_scheduler_intern_add_itc_node(http_scheduler_handle_t *sched_hdl,
                                                        int fd,
                                                        http_scheduler_fd_to_monitor_cb action_callback,
                                                        void * userctx);

static SYSTEM_STATUS http_scheduler_intern_delete_itc_node(SYSTEMUTIL_DLIST_List_t fd_to_monitor_list);


/* callback to process intern itc messages */
static void http_scheduler_process_intern_itc_cb(http_scheduler_handle_t *sched_hdl,
                                                 void *user_ctx,
                                                 int fd,
                                                 unsigned short event);

/* internal tool function to retrieve the data from the fd */
static http_scheduler_fd_to_monitor_t * http_scheduler_intern_get_data_node_from_fd(http_scheduler_handle_t *sched_hdl,
                                                                                    http_scheduler_fds_t *fd_field);


#ifdef HTTP_HANDLE_GROUP_OF_FD
/* internal callback to retrieve a node in the DLIST following the given group ID */
static int32_t http_scheduler_compare_with_given_group_of_fd_id_cb(const void *list,
                                                                   const void *givenId);

/* static function to point on the groups that were processed in order to reset them */
static SYSTEM_STATUS http_scheduler_reset_groups_of_fd(SYSTEMUTIL_DLIST_List_t fd_to_monitor_list);

#endif
/*********************************************/
/* internal functions to handle intern ITC */
/*********************************************/

SYSTEM_STATUS http_scheduler_intern_itc_create( http_itc_t **itc );

SYSTEM_STATUS http_scheduler_intern_itc_send( const http_itc_t *itc,
                                              const http_scheduler_itc_msg_t *msg);

SYSTEM_STATUS http_scheduler_intern_itc_receive( http_itc_t *itc,
                                                 http_scheduler_itc_msg_t *msg,
                                                 int32_t timeout);

SYSTEM_STATUS http_scheduler_intern_itc_destroy( http_itc_t *itc);

SYSTEM_STATUS http_scheduler_intern_itc_get_read_fd( const http_itc_t *itc,
                                                     int *fd);

static SYSTEM_STATUS http_scheduler_update( http_scheduler_handle_t *sched_hdl);

/*********************************************/
/* internal global values */
/*********************************************/

/* global counter of itc intitialisation*/
int gHttpItcInitialised = 0;

/***************************Scheduler APIs**************************************/

SYSTEM_STATUS http_scheduler_create( const SYSTEMUTIL_CTX_Context *ctx,
                                     http_scheduler_handle_t **sched_hdl)
{
    http_scheduler_handle_t *l_handle = NULL;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    uint32_t l_i = 0U;
    bool l_result = true;
    int l_intern_itc_fd = 0;

    SCHEDULER_DBG_ENTER(("http_scheduler_create"));

#if defined (DEBUG)
    /* check for input parameters */
    if((ctx == NULL) || (sched_hdl == NULL))
    {
        SCHEDULER_DBG_PRINT_E(("an input parameter is NULL."));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    l_handle = (http_scheduler_handle_t *)prvHTTP_ASYNC_MEMMAN_Malloc(sizeof(http_scheduler_handle_t));
    if(l_handle == NULL)
    {
        SCHEDULER_DBG_PRINT_F(("scheduler allocate pb"));
        l_status = HTTP_API_E_OUT_OF_MEMORY;
        goto error;
    }
    memset(l_handle,0,sizeof(http_scheduler_handle_t));
    /* fills in with arguments and insert it in the list*/
    l_handle->ctx = *ctx;
    SCHEDULER_DBG_PRINT_I(("registered ctx in the scheduler %#x",l_handle->ctx));

    l_handle->windows_time_ms = HTTP_SCHEDULER_TIME_WINDOW_MS;

    /* unactive fd */
    for( l_i = 0U; l_i < HTTP_SCHEDULER_MAX_FD_TO_MONITOR ; l_i++ )
    {
        l_handle->fd_to_check[l_i].fd = -1;
        /* ADE : set the bitmask ? */
    }
    /* sched_hdl->fd_to_check_nb = 0U; */

    l_status =  http_scheduler_intern_itc_create(&l_handle->itc);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_F(("http_scheduler_intern_itc_create failed with %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Create(&l_handle->fd_to_monitor_list, l_handle->ctx, HTTP_SCHEDULER_MAX_FD_TO_MONITOR);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_F(("scheduler DLIST create failed with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    SCHEDULER_DBG_PRINT_I(("scheduler created fd_to_monitor DList %#x",l_handle->fd_to_monitor_list));

    /* register a node containing intern itc data */
    l_status = http_scheduler_intern_itc_get_read_fd(l_handle->itc, &l_intern_itc_fd);
    if (HTTP_API_E_OK != l_status)
    {
        SCHEDULER_DBG_PRINT_E(("can't retrieve intern itc fd, failed with %#x",l_status));
        goto error;
    }

    l_status = http_scheduler_intern_add_itc_node(l_handle,l_intern_itc_fd,
                                                  http_scheduler_process_intern_itc_cb, NULL);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't create intern itc handle, failed with %#x",l_status));
        goto error;
    }

    l_status = SYSTEMUTIL_THR_MutexInit(&l_handle->update_lock, NULL, l_handle->ctx);
    if( !SYSTEM_STATUS_IS_OK(l_status) )
    {
        SCHEDULER_DBG_PRINT_E(("can't create internal mutex, failed with %#x",l_status));
        goto error;
    }

    l_status = SYSTEMUTIL_THR_MutexInit(&l_handle->fdlist_lock, NULL, l_handle->ctx);
    if( !SYSTEM_STATUS_IS_OK(l_status) )
    {
    	SCHEDULER_DBG_PRINT_E(("can't create internal mutex, failed with %#x",l_status));
    	goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Create(&l_handle->sched_alarm_list, l_handle->ctx, HTTP_SCHEDULER_MAX_ALARM);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_F(("scheduler DLIST create failed with %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
    SCHEDULER_DBG_PRINT_I(("scheduler created alarm DList %#x",l_handle->sched_alarm_list));

    l_handle->initialised = true;
    *sched_hdl = l_handle;
    SCHEDULER_DBG_PRINT_I(("The sched_hdl %#x has been created.", *sched_hdl));
    l_status = HTTP_API_E_OK;


    error:
    if(l_status != HTTP_API_E_OK)
    {
        if(l_handle != NULL)
        {
            if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != l_handle->fd_to_monitor_list)
            {
                (void)SYSTEMUTIL_DLIST_IsEmpty(l_handle->fd_to_monitor_list,&l_result);
                if(l_result == false)
                {
                    (void)http_scheduler_intern_delete_itc_node(l_handle->fd_to_monitor_list);
                }

                (void)SYSTEMUTIL_DLIST_Destroy(l_handle->fd_to_monitor_list);
                l_handle->fd_to_monitor_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
            if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != l_handle->sched_alarm_list)
            {
                (void)SYSTEMUTIL_DLIST_Destroy(l_handle->sched_alarm_list);
                l_handle->sched_alarm_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
            if(l_handle->itc != NULL)
            {
                (void)http_scheduler_intern_itc_destroy( l_handle->itc );
            }
            prvHTTP_ASYNC_MEMMAN_Free(l_handle);
            l_handle = NULL;
        }
    }

    SCHEDULER_DBG_RETURN(("http_scheduler_create"),l_status);
}

SYSTEM_STATUS http_scheduler_destroy(http_scheduler_handle_t *sched_hdl)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_itc_msg_t   l_sched_itc_msg;
    SYSTEMUTIL_DLIST_Count_t l_count;
    SYSTEMUTIL_DLIST_ListNode_t l_intern_itc_node;
    bool l_is_empty = false;

    SCHEDULER_DBG_ENTER(("http_scheduler_destroy"));

#if defined (DEBUG)
    if(sched_hdl == NULL)
    {
        SCHEDULER_DBG_PRINT_E(("invalid input parameter"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    SCHEDULER_DBG_PRINT_I(("Destroying sched_hdl %#x...", sched_hdl));

#if defined (DEBUG)
    if(sched_hdl->initialised == false)
    {
        SCHEDULER_DBG_PRINT_E(("session not initialised, can't destroy"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    l_status = SYSTEMUTIL_DLIST_Count(sched_hdl->fd_to_monitor_list, &l_count);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't count fd_to_monitor list,failed with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(l_count != 1U)
    {
        SCHEDULER_DBG_PRINT_W(("can not destroy scheduler, fd still registered !"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_IsEmpty(sched_hdl->sched_alarm_list, &l_is_empty);
    assert( (int)(l_status == SYSTEMUTIL_STATUS_OK) );
    if(l_is_empty == false)
    {
        SCHEDULER_DBG_PRINT_W(("can not destroy scheduler, alarm still registered !"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
    l_sched_itc_msg.type = (http_scheduler_itc_msg_type_t)ITC_CLOSE_SCHEDULER;

    l_status = http_scheduler_intern_itc_send(sched_hdl->itc, &l_sched_itc_msg);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_W(("failed to send itc message with %#x error status !",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = SYSTEMUTIL_THR_MutexDestroy(&sched_hdl->update_lock);
    if( !SYSTEM_STATUS_IS_OK(l_status) )
    {
        SCHEDULER_DBG_PRINT_E(("can't destroy internal mutex, failed with %#x",l_status));
        goto error;
    }

    l_status = SYSTEMUTIL_THR_MutexDestroy(&sched_hdl->fdlist_lock);
    if( !SYSTEM_STATUS_IS_OK(l_status) )
    {
    	SCHEDULER_DBG_PRINT_E(("can't destroy internal mutex, failed with %#x",l_status));
    	goto error;
    }

    /* destroy the scheduler handle */

    l_status = SYSTEMUTIL_DLIST_Destroy(sched_hdl->sched_alarm_list);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_W(("failed to destroy alarm list %#x !",&sched_hdl->sched_alarm_list));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
    sched_hdl->sched_alarm_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    /* destroy intern itc link */
    l_intern_itc_node = SYSTEMUTIL_DLIST_First(sched_hdl->fd_to_monitor_list);
    if(l_intern_itc_node == NULL)
    {
        SCHEDULER_DBG_PRINT_W(("found intern itc node but can't access it !"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = http_scheduler_intern_delete_itc_node(sched_hdl->fd_to_monitor_list);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_E(("failed to destroy intern itc node with %#x !", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Destroy(sched_hdl->fd_to_monitor_list);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_W(("failed to destroy fd_to_monitor list %#x !",&sched_hdl->fd_to_monitor_list));
    }
    sched_hdl->fd_to_monitor_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    l_status = http_scheduler_intern_itc_destroy(sched_hdl->itc);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_E(("failed to destroy intern itc %#x !",&sched_hdl->itc));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    sched_hdl->nb_fd_to_check = 0U;

    prvHTTP_ASYNC_MEMMAN_Free(sched_hdl);
    sched_hdl = NULL;

    error:
    SCHEDULER_DBG_RETURN(("http_scheduler_destroy"),l_status);
}

/*
 * API function to add an fd_to_monitor node in the scheduler. after adding the link, it sends an itc message
 * to update the scheduler. If idle_timeout_callback set by client, scheduler will call this cb after msec_idle_timeout elapsed
 * if no action was required on the file descriptor. If an action happened, an internal alarm will then be re-scheduled at the current time
 * plus the msec_idle_timeout.
 */

SYSTEM_STATUS http_scheduler_add_fd_to_monitor(http_scheduler_handle_t *sched_hdl,
                                               int fd,
                                               unsigned short subscription_events_bitmask,
                                               http_scheduler_fd_to_monitor_cb action_callback,
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
                                               http_scheduler_alarm_cb idle_timeout_callback,
                                               int msec_idle_timeout,
#endif
                                               void * userctx,
                                               bool protected)
{

    SYSTEM_STATUS l_status = HTTP_API_E_OK;
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
    http_scheduler_alarm_id l_idle_timeout_id = HTTP_SCHEDULER_INVALID_ALARM_ID;
#endif

    SCHEDULER_DBG_ENTER(("http_scheduler_add_fd_to_monitor"));

#if defined (DEBUG)
    /* test the entry values */
    if((sched_hdl == NULL)
            || (action_callback == NULL)
            || (fd < 0)
            || (subscription_events_bitmask == 0U) )
    {
        SCHEDULER_DBG_PRINT_E(("bad parameters in file descriptor adding callback"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        SCHEDULER_DBG_PRINT_W(("scheduler not yet initialised ! "));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
    /* idle_timeout property needed */
    if((msec_idle_timeout != -1) && (idle_timeout_callback != NULL))
    {
        l_status = http_scheduler_intern_insert_alarm( sched_hdl, msec_idle_timeout, idle_timeout_callback,
                                                       HTTP_SCHEDULER_ALARM_FLAG_IDLE_TIMEOUT, userctx, &l_idle_timeout_id);
        if(l_status != HTTP_API_E_OK)
        {
            SCHEDULER_DBG_PRINT_E(("couldn't insert idle timeout, failed with %#x !",l_status));
            goto error;
        }
    }
#endif

    if(protected)
    {
    	(void)SYSTEMUTIL_THR_MutexLock( &sched_hdl->fdlist_lock);
    }

    l_status = http_scheduler_add_fds_node( sched_hdl,
                                            &fd,
                                            1U,
                                            subscription_events_bitmask,
                                            action_callback,
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
                                            &l_idle_timeout_id,
#endif
                                            NULL,
                                            userctx);
    if(protected)
    {
    	(void)SYSTEMUTIL_THR_MutexUnlock( &sched_hdl->fdlist_lock);
    }

    if(l_status != HTTP_API_E_OK)
    {
        /* SCHEDULER_DBG_PRINT_W(("added the fd node in the scheduler failed with %#x !",l_status)); */ /* This is not an error when the node was already in the list */
        goto error;
    }

    /* update the alarms/fds of the scheduler */
    (void)http_scheduler_update(sched_hdl);

    error:

    SCHEDULER_DBG_RETURN(("http_scheduler_add_fd_to_monitor"),l_status);
}

/*
 * API function to delete an fd_to_monitor node in the scheduler. after deleting the link, it sends an itc message
 * to update the scheduler
 */
SYSTEM_STATUS http_scheduler_del_fd_to_monitor(http_scheduler_handle_t *sched_hdl,
                                               int fd,
                                               bool protected)
{

    SYSTEM_STATUS l_status;

    SCHEDULER_DBG_ENTER(("http_scheduler_del_fd_to_monitor"));

#if defined (DEBUG)
    /* test the entry values */
    if((sched_hdl == NULL) || (fd <= 0))
    {
        SCHEDULER_DBG_PRINT_E(("bad parameters in file descriptor removing callback"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        SCHEDULER_DBG_PRINT_W(("scheduler not yet initialised!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    if(protected)
    {
       (void)SYSTEMUTIL_THR_MutexLock( &sched_hdl->fdlist_lock);
    }

    l_status = http_scheduler_del_fds_node(sched_hdl, &fd, 1U);

    if(protected)
    {
       (void)SYSTEMUTIL_THR_MutexUnlock( &sched_hdl->fdlist_lock);
    }

    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_W(("can't remove fd node! failed with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    /* update the alarms/fds of the scheduler */
    (void)http_scheduler_update(sched_hdl);

    error:

    SCHEDULER_DBG_RETURN(("http_scheduler_del_fd_to_monitor"),l_status);
}

SYSTEM_STATUS http_scheduler_stop(const http_scheduler_handle_t *sched_hdl)
{
    http_scheduler_itc_msg_t   l_msg;
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;

    SCHEDULER_DBG_ENTER(("http_scheduler_stop"));

    l_msg.type = (http_scheduler_itc_msg_type_t)ITC_CLOSE_SCHEDULER;

    l_status = http_scheduler_intern_itc_send(sched_hdl->itc, &l_msg);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_W(("failed to send itc message with %#x error status !",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
    }
    SCHEDULER_DBG_PRINT_I(("Stopping the sched_hdl %#x...", sched_hdl));

    SCHEDULER_DBG_RETURN(("http_scheduler_stop"),l_status);
}

SYSTEM_STATUS http_scheduler_start(http_scheduler_handle_t *sched_hdl)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;
    /*    struct timeval l_timeout; */
    int l_msec_timeout = -1, l_poll_result = 0;
    uint32_t l_poll_index = 0U, j = 0U;
    http_scheduler_fd_to_monitor_t *l_data = NULL;
    http_scheduler_fds_t l_group_fd;
    uint32_t checked_FDs = 0U;
    struct pollfd tmp_fd_list[(int)HTTP_SCHEDULER_MAX_FD_TO_MONITOR];

    SCHEDULER_DBG_ENTER(("http_scheduler_start"));

#if defined (DEBUG)
    if(sched_hdl->initialised == false)
    {
        SCHEDULER_DBG_PRINT_W(("scheduler not yet initialised!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    SCHEDULER_DBG_PRINT_I(("Starting the sched_hdl %#x...", sched_hdl));

    if(sched_hdl->running == false)
    {
        sched_hdl->running = true;
    }

    while(sched_hdl->running == true)
    {
        l_msec_timeout = -1;

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
        l_status = http_scheduler_compute_alarms(sched_hdl, &l_msec_timeout);
        if(l_status != HTTP_API_E_OK)
        {
            SCHEDULER_DBG_PRINT_W(("could not compute timeout, status = %#x",l_status));
        }
#endif

#ifdef HTTP_HANDLE_GROUP_OF_FD
        /* for the groups that were computed (CB called), reset the boolean for this new loop */
        l_status = http_scheduler_reset_groups_of_fd(sched_hdl->fd_to_monitor_list);
        if(l_status != HTTP_API_E_OK)
        {
            SCHEDULER_DBG_PRINT_W(("could not reset groups of fds, status = %#x",l_status));
        }
#endif

        /* sleep if nothing was programmed */
        if( (sched_hdl->nb_fd_to_check == 0U) && (l_msec_timeout == -1))
        {
            l_msec_timeout = HTTP_SCHEDULER_SLEEPING_TIME_IF_NOTHING_MS;
            SCHEDULER_DBG_PRINT_W(("Nothing programmed for the scheduler!"));
        }

        SCHEDULER_DBG_PRINT_I(("sched_hdl->nb_fd_to_check: %lu, l_msec_timeout: %li", sched_hdl->nb_fd_to_check, l_msec_timeout));

        (void)SYSTEMUTIL_THR_MutexLock( &sched_hdl->fdlist_lock);
        checked_FDs = sched_hdl->nb_fd_to_check;
        (void)memcpy(tmp_fd_list, sched_hdl->fd_to_check, sizeof(tmp_fd_list));
        (void)SYSTEMUTIL_THR_MutexUnlock( &sched_hdl->fdlist_lock);

        l_poll_result = poll(tmp_fd_list,
                             (int)checked_FDs,
                             l_msec_timeout);

        (void)SYSTEMUTIL_THR_MutexLock( &sched_hdl->fdlist_lock);

        if ((l_poll_result != HTTP_SCHEDULER_POSIX_ERROR) && (l_poll_result != HTTP_SCHEDULER_POLL_TIMED_OUT))
        {
            for( l_poll_index = 0U; l_poll_index < checked_FDs; l_poll_index++)
            {
                /* edge cases */
                if((unsigned short)tmp_fd_list[l_poll_index].revents & ((unsigned short)POLLHUP | (unsigned short)POLLERR | (unsigned short)POLLNVAL))
                {
                    /* Wrong events! */
                    if((unsigned short)tmp_fd_list[l_poll_index].revents & ((unsigned short)POLLHUP))
                    {
                        SCHEDULER_DBG_PRINT_I(("fd %lu revents %#x (disconnected) \n", tmp_fd_list[l_poll_index].fd , tmp_fd_list[l_poll_index].revents));
                    }
                    else
                    {
                        SCHEDULER_DBG_PRINT_W(("poll error, fd %lu revents %#x \n", tmp_fd_list[l_poll_index].fd , tmp_fd_list[l_poll_index].revents));
                    }

                    /* Remove fd from original list */
                    for(j = 0; j < sched_hdl->nb_fd_to_check; j++)
                    {
                    	if(sched_hdl->fd_to_check[j].fd == tmp_fd_list[l_poll_index].fd)
                    	{

                    		l_group_fd.fd_list = &(sched_hdl->fd_to_check[j].fd);
                    		l_group_fd.fd_list_length = 1U;
                    		l_data = http_scheduler_intern_get_data_node_from_fd(sched_hdl,&l_group_fd);
                    		if(l_data != NULL)
                    		{
                    			l_data->action_callback(sched_hdl, l_data->userctx, sched_hdl->fd_to_check[j].fd, (unsigned short)tmp_fd_list[l_poll_index].revents);

                    			/* clean the node for this fd */
                    			SCHEDULER_DBG_PRINT_I(("cleaning ctx for fd %lu\n",sched_hdl->fd_to_check[j].fd ));

#ifdef HTTP_HANDLE_GROUP_OF_FD
                    			if(l_data->group_id == NULL)
                    			{
                    				(void)http_scheduler_del_fd_to_monitor(sched_hdl, sched_hdl->fd_to_check[j].fd, false);
                    			}
                    			else
                    			{
                    				(void)http_scheduler_del_group_of_fd( sched_hdl,l_data->group_id);

                    			}
#else
                    			(void)http_scheduler_del_fd_to_monitor(sched_hdl, sched_hdl->fd_to_check[j].fd, false);
#endif
                    		}

                    	}
                    }

                }
                /* nominal case */
                else if (((unsigned short)(tmp_fd_list[l_poll_index].revents) & (unsigned short)POLLIN) ||
                        ((unsigned short)(tmp_fd_list[l_poll_index].revents) & (unsigned short)POLLPRI) ||
                        ((unsigned short)(tmp_fd_list[l_poll_index].revents) & (unsigned short)POLLOUT) )
                {
                    /* retrieve the link */

                    SCHEDULER_DBG_PRINT_I(("Receive event on at least one fd %lu", tmp_fd_list[l_poll_index].fd));
                    l_group_fd.fd_list = &(sched_hdl->fd_to_check[l_poll_index].fd);
                    l_group_fd.fd_list_length = 1U;


                    l_data = http_scheduler_intern_get_data_node_from_fd(sched_hdl,&l_group_fd);
                    if(l_data != NULL)
                    {
                        if(l_data->action_callback != NULL)
                        {
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
                            /* idle_timeout property needed, so reschedule the alarm */
                           if(l_data->idle_timeout_id != HTTP_SCHEDULER_INVALID_ALARM_ID)
                           {
                              l_status = http_scheduler_intern_alarm_reschedule_by_id(sched_hdl, http_scheduler_relative, HTTP_SCHEDULER_INVALID_TIMEOUT, l_data->idle_timeout_id);
                              if(l_status != HTTP_API_E_OK)
                              {
                                 SCHEDULER_DBG_PRINT_W(("failed to re-schedule the idle_timeout with %#x", l_status ));
                                 l_data->idle_timeout_id = HTTP_SCHEDULER_INVALID_ALARM_ID;
                              }
                           }
#endif

#ifdef HTTP_HANDLE_GROUP_OF_FD
                           if(l_data->cb_is_called == false)
                           {
#endif
                           /* Rearm events */
                           sched_hdl->fd_to_check[l_poll_index].events = (short)(l_data->subscription_events_bitmask);

                           /* call its callback */
                           l_data->action_callback(sched_hdl, l_data->userctx, tmp_fd_list[l_poll_index].fd, (unsigned short)tmp_fd_list[l_poll_index].revents);
                           /* From here on, l_data must not be used as it could have been freed from the CB */
                           /* Reset events in the tab */
                           sched_hdl->fd_to_check[l_poll_index].revents = 0;

#ifdef HTTP_HANDLE_GROUP_OF_FD
                              l_data->cb_is_called = true;
                           }
                           else
                           {
                              SCHEDULER_DBG_PRINT_I(("callback already called for this group %#x", l_data->group_id));
                           }
#endif

                        }
                        else
                        {
                            SCHEDULER_DBG_PRINT_W(("Action callback empty in data %#x for fd %lu.",
                                    l_data, sched_hdl->fd_to_check[l_poll_index].fd));
                        }
                    }
                    else
                    {
                        SCHEDULER_DBG_PRINT_W(("cannot retrieve properly data for fd %lu.",tmp_fd_list[l_poll_index].fd));
                    }

                }
                else
                {
                    /* This device has no events pending */
                }
            }
        }
        else if(l_poll_result == HTTP_SCHEDULER_POLL_TIMED_OUT)/* timeout */
        {
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
            l_status = http_scheduler_process_and_remove_alarm_nodes(sched_hdl);
            if(l_status != HTTP_API_E_OK)
            {
                SCHEDULER_DBG_PRINT_W(("problem while handling alarm nodes: %#x!", l_status));
            }
#endif
        }

        else /* HTTP_POSIX_ERROR */
        {
#ifndef DIAG_RELEASE
            char l_err_msg[HTTP_SCHEDULER_STRERROR_R_BUFFER_SIZE];

            memset(l_err_msg, 0, sizeof(l_err_msg));
            (void)strerror_r(errno, l_err_msg, sizeof(l_err_msg));
            SCHEDULER_DBG_PRINT_E(("Failed to poll (%#lx): %s.", errno, l_err_msg));
#endif
            l_status = HTTP_API_E_INTERNAL_ERROR;
            sched_hdl->running = false;
        }

        (void)SYSTEMUTIL_THR_MutexUnlock( &sched_hdl->fdlist_lock);

    }

#if defined (DEBUG)
    error:
#endif
    SCHEDULER_DBG_RETURN(("http_scheduler_start"),l_status);
}


#ifdef HTTP_HANDLE_GROUP_OF_FD

SYSTEM_STATUS http_scheduler_add_group_of_fd( http_scheduler_handle_t *sched_hdl,
                                              int *group_of_fd,
                                              size_t group_of_fd_length,
                                              unsigned short subscription_events_bitmask,
                                              http_scheduler_fd_to_monitor_cb action_callback,
                                              http_scheduler_alarm_cb idle_timeout_callback,
                                              int msec_idle_timeout,
                                              void * userctx,
                                              http_scheduler_group_of_fd_id * fd_group_id)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_alarm_id idle_timeout_id;
    SCHEDULER_DBG_ENTER(("http_scheduler_add_group_of_fd"));

#if defined (DEBUG)
    /* check for input parameters */
    if( (sched_hdl == NULL) || (group_of_fd == NULL) || (group_of_fd_length <= 1U ) || (action_callback == NULL) || (fd_group_id == NULL) || (subscription_events_bitmask == 0) )
    {
        SCHEDULER_DBG_PRINT_W(("invalid input parameters"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    if(sched_hdl->initialised == false)
    {
        SCHEDULER_DBG_PRINT_W(("scheduler not yet initialised ! "));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    /* idle_timeout property needed */
    if((msec_idle_timeout != -1) && (idle_timeout_callback != NULL))
    {
        l_status = http_scheduler_intern_insert_alarm( sched_hdl, msec_idle_timeout, idle_timeout_callback,
                                                       HTTP_SCHEDULER_ALARM_FLAG_IDLE_TIMEOUT, userctx, &idle_timeout_id);
        if(l_status != HTTP_API_E_OK)
        {
            SCHEDULER_DBG_PRINT_E(("couldn't insert idle timeout, failed with %#x !",l_status));
            goto error;
        }
    }

    /* create fd nodes for each fd of the array */
    l_status = http_scheduler_add_fds_node( sched_hdl, group_of_fd, group_of_fd_length, subscription_events_bitmask, action_callback, &idle_timeout_id, NULL, userctx);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't append fds in the scheduler list of FD to monitor, returned %#x", l_status));
        goto error;
    }

    (void)http_scheduler_update( sched_hdl);

    error:
    if(l_status != HTTP_API_E_OK)
    {
        /* destroy all the correctly constructed nodes */
        (void)http_scheduler_del_fds_node(sched_hdl, group_of_fd, group_of_fd_length);
    }

    SCHEDULER_DBG_RETURN(("http_scheduler_add_group_of_fd"),l_status);
}

SYSTEM_STATUS http_scheduler_del_group_of_fd( http_scheduler_handle_t *sched_hdl,
                                              http_scheduler_group_of_fd_id fd_group_id)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_group_node_to_remove = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    http_scheduler_fd_to_monitor_t *l_group_data = NULL;

    SCHEDULER_DBG_ENTER(("http_scheduler_del_group_of_fd"));

    (void)fd_group_id;

#if defined (DEBUG)
    /* check for input parameters */
    if( (sched_hdl == NULL) || (fd_group_id == NULL) )
    {
        /*SCHEDULER_DBG_PRINT_W(("invalid input parameters"));*/
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    /* check if group-of-fd node is in the list */
    l_group_node_to_remove = SYSTEMUTIL_DLIST_Find(sched_hdl->fd_to_monitor_list,(void *)&fd_group_id, http_scheduler_compare_with_given_group_of_fd_id_cb);
    if(l_group_node_to_remove == NULL)
    {
        SCHEDULER_DBG_PRINT_W(("group %#x not found in the list, can't delete!",l_group_node_to_remove ));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_group_data = (http_scheduler_fd_to_monitor_t *)SYSTEMUTIL_DLIST_NodeGet(l_group_node_to_remove);
    if(l_group_data == NULL)
    {
        SCHEDULER_DBG_PRINT_W(("cannot access data of group node %#x, failed with %#x",l_group_node_to_remove, l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = http_scheduler_del_fds_node(sched_hdl, l_group_data->fd_list, l_group_data->fd_list_length);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_W(("cannot access data of group node %#x, failed with %#x",l_group_node_to_remove, l_status));
    }

    error:
    SCHEDULER_DBG_RETURN(("http_scheduler_del_group_of_fd"),l_status);
}

#endif

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE

/*
 * API function to add an alarm node in the scheduler. after adding the link, it sends an itc message
 * to update the scheduler
 */
SYSTEM_STATUS http_scheduler_add_alarm(const http_scheduler_handle_t *sched_hdl,
                                       int msec_timeout,
                                       http_scheduler_alarm_cb alarm_callback,
                                       uint32_t option_flags,
                                       void * userctx,
                                       http_scheduler_alarm_id * id)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    SCHEDULER_DBG_ENTER(("http_scheduler_add_alarm"));

    /* test the entry values */
    if((sched_hdl == NULL) || (alarm_callback == NULL) || (msec_timeout < 0))
    {
        SCHEDULER_DBG_PRINT_E(("bad parameters when registering alarm"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        SCHEDULER_DBG_PRINT_W(("scheduler not yet initialised "));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = http_scheduler_intern_insert_alarm( sched_hdl, msec_timeout, alarm_callback,
                                                   option_flags, userctx, id);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_E(("failed when inserting alarm with %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    /* update the alarms/fds of the scheduler */
    (void)http_scheduler_update((http_scheduler_handle_t*)sched_hdl);

    SCHEDULER_DBG_PRINT_I(("The retrieved alarm Id is %d", *id));

    error:

    SCHEDULER_DBG_RETURN(("http_scheduler_add_alarm"),l_status);
}
#endif

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
static SYSTEM_STATUS http_scheduler_intern_find_alarm_node_and_data_by_id(SYSTEMUTIL_DLIST_List_t alarm_list,
                                                                          const http_scheduler_alarm_id id,
                                                                          SYSTEMUTIL_DLIST_ListNode_t * nodeToFind,
                                                                          http_scheduler_alarm_t **dataToFind)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_find_alarm_node_and_data_by_id");

    /* retrieve proper node following intern id*/
    *nodeToFind = SYSTEMUTIL_DLIST_Find(alarm_list,(void *)&id, http_scheduler_compare_with_given_alarm_id_cb );
    if( *nodeToFind == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        SCHEDULER_DBG_PRINT_E(("can't find node that needs to be deleted !!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    SCHEDULER_DBG_PRINT_I(("found node that needs to be deleted %#x", *nodeToFind));

    l_status = SYSTEMUTIL_DLIST_Remove(alarm_list, *nodeToFind);
    if(l_status != SYSTEMUTIL_STATUS_OK )
    {
        SCHEDULER_DBG_PRINT_E(("can't find alarm node %#x", *nodeToFind));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    /* destroy the containing data */
    *dataToFind = (http_scheduler_alarm_t *) SYSTEMUTIL_DLIST_NodeGet( *nodeToFind);
    if(*dataToFind == NULL)
    {
        SCHEDULER_DBG_PRINT_E(("can't access data of node %#x",*dataToFind));
        l_status = HTTP_API_E_INTERNAL_ERROR;
    }
    l_status = HTTP_API_E_OK;

    (void)id;
    error:
    return l_status;
}

static SYSTEM_STATUS http_scheduler_intern_insert_alarm(const http_scheduler_handle_t *sched_hdl,
                                                        int msec_timeout,
                                                        http_scheduler_alarm_cb alarm_callback,
                                                        uint32_t option_flags,
                                                        void * userctx,
                                                        http_scheduler_alarm_id * id)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    bool l_result = true;
    http_scheduler_alarm_t *l_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    struct timeval l_expiration_date, l_time_now;

    SCHEDULER_DBG_ENTER(("http_scheduler_intern_insert_alarm"));

    /* check if DLIST is full */
    l_status = SYSTEMUTIL_DLIST_IsFull(sched_hdl->sched_alarm_list, &l_result);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_W(("can't access alarm list info, failed with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(l_result == true)
    {
        SCHEDULER_DBG_PRINT_W(("can't add another timeout in the scheduler, list is full!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
    /* otherwise, add a timeout-sorted node */
    l_data = (http_scheduler_alarm_t *)prvHTTP_ASYNC_MEMMAN_Malloc(sizeof(http_scheduler_alarm_t));
    if(l_data == NULL)
    {
        SCHEDULER_DBG_PRINT_E(("can not allocate memory "));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
    memset(l_data, 0, sizeof(*l_data));


#ifdef SET_TIME_IN_KERNEL
    http_scheduler_get_timeval(&l_time_now);
#else
    /* transform the msec_timeout to have the first expiration date */
    (void)gettimeofday(&l_time_now, NULL);
#endif
    l_expiration_date = http_scheduler_milliseconds_to_timeval(msec_timeout);

    l_expiration_date.tv_usec += l_time_now.tv_usec;
    if(l_expiration_date.tv_usec > 1000000)
    {
        l_expiration_date.tv_usec -= 1000000;
        l_expiration_date.tv_sec += 1;
    }
    l_expiration_date.tv_sec += l_time_now.tv_sec;

    /* copy the parameters in the alarm link */
    (void)memcpy(&l_data->expiration_date, &l_expiration_date, sizeof(struct timeval));
    l_data->msec_timeout = msec_timeout;
    l_data->alarm_callback = alarm_callback;
    l_data->userctx = userctx;
    l_data->option_flags = option_flags;
    l_data->id = (http_scheduler_alarm_id)&l_data->id;
    l_data->isNew = true;

    l_status = SYSTEMUTIL_DLIST_NodeCreate( &l_newNode, sched_hdl->ctx, (void *)l_data);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't create a node! failed with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_InsertSorted(sched_hdl->sched_alarm_list, l_newNode, http_scheduler_compare_with_exp_date_cb);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't add a node within alarm chain! failed with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    SCHEDULER_DBG_PRINT_I(("added a new alarm node at %#x for sched_hdl %#x.",l_newNode, sched_hdl));


    if(id != NULL)
    {
        *id = l_data->id;
    }
    l_status = HTTP_API_E_OK;


    error:

    if(l_status != HTTP_API_E_OK)
    {
        if(NULL != sched_hdl)
        {
            (void)SYSTEMUTIL_DLIST_Contains(sched_hdl->sched_alarm_list,l_newNode,&l_result);
            if(l_result == true)
            {
                (void)SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list,l_newNode);
            }
            if(l_newNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                (void)SYSTEMUTIL_DLIST_NodeDestroy (l_newNode);
                l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            }
            if(l_data != NULL)
            {
                prvHTTP_ASYNC_MEMMAN_Free(l_data);
                l_data = NULL;
            }
        }
        if(id != NULL)
        {
            *id = HTTP_SCHEDULER_INVALID_ALARM_ID;
        }
    }

    SCHEDULER_DBG_RETURN(("http_scheduler_intern_insert_alarm"),l_status);
}


static SYSTEM_STATUS http_scheduler_intern_alarm_reschedule_by_id(const http_scheduler_handle_t *sched_hdl,
                                                                  http_scheduler_time_ref time_ref,
                                                                  int msec_timeout,
                                                                  const http_scheduler_alarm_id id)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_nodeToReSort = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    http_scheduler_alarm_t * l_data = NULL;
    int l_diff_timeout = 0;
    struct timeval l_diff_exp_date;
    bool l_result = false;

    SCHEDULER_DBG_ENTER(("http_scheduler_intern_alarm_reschedule_by_id"));

#if defined (DEBUG)

    if( id == HTTP_SCHEDULER_INVALID_ALARM_ID )
    {
        SCHEDULER_DBG_PRINT_E(("requested alarm not registered in the scheduler!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    l_status = http_scheduler_intern_find_alarm_node_and_data_by_id(sched_hdl->sched_alarm_list, id, &l_nodeToReSort, &l_data);
    if(l_status != HTTP_API_E_OK )
    {
        SCHEDULER_DBG_PRINT_E(("can't find node %#x and retrieve its data, returned %#x",l_nodeToReSort, l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    SCHEDULER_DBG_PRINT_I(("extracted alarm node %#x correctly from alarm list %#x",l_nodeToReSort,sched_hdl->sched_alarm_list));

    if(time_ref == http_scheduler_relative)
    {
#ifdef SET_TIME_IN_KERNEL
        http_scheduler_get_timeval(&l_data->expiration_date);
#else
        /* time origin is tnow */
        (void)gettimeofday(&l_data->expiration_date, NULL);
#endif
    }

    /* time origin corresponds to the time when the alarm was set */
    if(time_ref == http_scheduler_absolute)
    {
        l_diff_timeout = msec_timeout - l_data->msec_timeout;
        l_diff_exp_date = http_scheduler_milliseconds_to_timeval(abs(l_diff_timeout));
    }
    else
    {
        if(msec_timeout == HTTP_SCHEDULER_INVALID_TIMEOUT)
        {
            /* we just need to refresh the timeout following tnow */
            l_diff_exp_date = http_scheduler_milliseconds_to_timeval(abs(l_data->msec_timeout));
        }
        else
        {
            /* we just need to take tnow as the origin, and to add the new msec_timeout */
            l_diff_exp_date = http_scheduler_milliseconds_to_timeval(abs(msec_timeout));
        }
    }

    if(l_diff_timeout >= 0)
    {
        l_data->expiration_date.tv_sec += l_diff_exp_date.tv_sec;
        l_data->expiration_date.tv_usec += l_diff_exp_date.tv_usec;
        if(l_data->expiration_date.tv_usec > 1000000)
        {
            l_data->expiration_date.tv_sec += 1;
            l_data->expiration_date.tv_usec -= 1000000;
        }
    }
    else
    {
        l_data->expiration_date.tv_sec -= l_diff_exp_date.tv_sec;
        l_data->expiration_date.tv_usec -= l_diff_exp_date.tv_usec;
        if (l_data->expiration_date.tv_usec < 0)
        {
            l_data->expiration_date.tv_sec -= 1;
            l_data->expiration_date.tv_usec += 1000000;
        }
    }

    /* update the registered msec_timeout only if correct value passed */
    if(msec_timeout != HTTP_SCHEDULER_INVALID_TIMEOUT)
    {
        l_data->msec_timeout = msec_timeout;
    }


    /* before re-inserting, change isNew variable to true */
    l_data->isNew = true;

    l_status = SYSTEMUTIL_DLIST_InsertSorted(sched_hdl->sched_alarm_list, l_nodeToReSort, http_scheduler_compare_with_exp_date_cb);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't re-insert node %#x within alarm chain! failed with %#x",l_nodeToReSort,l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    SCHEDULER_DBG_PRINT_I(("re-inserted alarm node %#x for sched_hdl %#x.",l_nodeToReSort, sched_hdl));
    l_status = HTTP_API_E_OK;

    error:

    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_W(("can't reschedule -> destroy alarm node %#x !",l_nodeToReSort));

        if(NULL != sched_hdl)
        {
            if(l_nodeToReSort != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                (void)SYSTEMUTIL_DLIST_Contains(sched_hdl->sched_alarm_list,l_nodeToReSort,&l_result);
                if(l_result == true)
                {
                    (void)SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list,l_nodeToReSort);
                }
                (void)SYSTEMUTIL_DLIST_NodeDestroy(l_nodeToReSort);
                l_nodeToReSort = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            }
            if(l_data != NULL)
            {
                prvHTTP_ASYNC_MEMMAN_Free(l_data);
                l_data = NULL;
            }
        }
    }

    SCHEDULER_DBG_RETURN(("http_scheduler_intern_alarm_reschedule_by_id"),l_status);
}
#endif

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE

SYSTEM_STATUS http_scheduler_reschedule_alarm(const http_scheduler_handle_t *sched_hdl,
                                              int msec_timeout,
                                              http_scheduler_time_ref time_ref,
                                              const http_scheduler_alarm_id id)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    SCHEDULER_DBG_ENTER(("http_scheduler_reschedule_alarm"));

    (void)id;

    /* test the entry values */
    if((sched_hdl == NULL) || (id == HTTP_SCHEDULER_INVALID_ALARM_ID) || (msec_timeout < 0))
    {
        SCHEDULER_DBG_PRINT_E(("bad parameters when registering alarm !"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        SCHEDULER_DBG_PRINT_W(("scheduler not yet initialised!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = http_scheduler_intern_alarm_reschedule_by_id(sched_hdl, time_ref, msec_timeout, id);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_W(("reschedule of alarm failed with %#x!", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    /* update the alarms/fds of the scheduler */
    (void)http_scheduler_update((http_scheduler_handle_t*)sched_hdl);

    error:

    SCHEDULER_DBG_RETURN(("http_scheduler_reschedule_alarm"),l_status);
}

#endif


#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE

/*
 * API function to delete an alarm node in the scheduler. after deleting the link, it sends an itc message
 * to update the scheduler
 */
SYSTEM_STATUS http_scheduler_del_alarm(const http_scheduler_handle_t *sched_hdl,
                                       http_scheduler_alarm_id id)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    http_scheduler_alarm_t *l_data = NULL;

    SCHEDULER_DBG_ENTER(("http_scheduler_del_alarm"));

    (void)id;

    /* test the entry values */
    if((id == HTTP_SCHEDULER_INVALID_ALARM_ID) || (sched_hdl == NULL))
    {
        SCHEDULER_DBG_PRINT_E(("bad parameters in timeout deleting callback"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        SCHEDULER_DBG_PRINT_W(("scheduler not yet initialised!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(id == g_stored_alarm_id)
    {
        /* node might be called in the client callback (temporarily removed from the list)
         * so it will be deleted after calling the callback
         */
        SCHEDULER_DBG_PRINT_I(("will remove alarm id %#x after callback", id));
        g_stored_alarm_to_be_destroyed = true;
        goto error;
    }

    l_status = http_scheduler_intern_find_alarm_node_and_data_by_id(sched_hdl->sched_alarm_list, id, &l_nodeToDestroy, &l_data);
    if(l_status != HTTP_API_E_OK )
    {
        SCHEDULER_DBG_PRINT_E(("can't find node %#x and retrieve its data, returned %#x",l_nodeToDestroy, l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    prvHTTP_ASYNC_MEMMAN_Free(l_data);
    l_data = NULL;

    l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_nodeToDestroy);
    if( l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("destroyed alarm node failed with %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
    l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    (void)http_scheduler_update((http_scheduler_handle_t*)sched_hdl);

    l_status = HTTP_API_E_OK;

    error:

    SCHEDULER_DBG_RETURN(("http_scheduler_del_alarm"),l_status);
}

#endif

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
#ifdef HTTP_ALARMS_BCOV
SYSTEM_STATUS http_scheduler_set_windows_time(http_scheduler_handle_t *sched_hdl,
                                              int32_t windows_time_ms)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_INTERNAL_ERROR;

    SCHEDULER_DBG_ENTER(("http_scheduler_set_windows_time"));

    if (0 > windows_time_ms)
    {
        SCHEDULER_DBG_PRINT_E(("Negative windows time: %d!",windows_time_ms));
        l_status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
        sched_hdl->windows_time_ms = windows_time_ms;
        SCHEDULER_DBG_PRINT_I(("New windows time for sched_hdl %#x: %d.", sched_hdl, windows_time_ms));
        l_status = HTTP_API_E_OK;
    }

    SCHEDULER_DBG_RETURN(("http_scheduler_set_windows_time"),l_status);
}
#endif /* HTTP_ALARMS_BCOV */

#endif /* HTTP_SCHEDULER_ALARMS_DESACTIVATE */

/*******************************static functions implementations ************************/

SYSTEM_STATUS http_scheduler_intern_itc_create(http_itc_t **itc )
{
    SYSTEM_STATUS   l_st = HTTP_API_E_INTERNAL_ERROR;

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_itc_create");
#ifdef DEBUG
    SCHEDULER_DBG_PRINT_PARAMS((" - itc: %#x", itc));
#endif

    if (gHttpItcInitialised == 0)
    {
        l_st = SYSTEMITC_API_Init();
        if (l_st == SYSTEMITC_OK)
        {
            gHttpItcInitialised++;
            l_st = HTTP_API_E_OK;
        }
        else
        {
            l_st = HTTP_API_E_INTERNAL_ERROR;
        }
    }
    else
    {
        /* If not NULL, greater than 0U (no negative value) */
        gHttpItcInitialised++;
        l_st = HTTP_API_E_OK;
    }
    SCHEDULER_DBG_PRINT_I(("Create SYSTEMITC queue (%lu times).",
            gHttpItcInitialised));
    if (SYSTEM_STATUS_IS_OK(l_st))
    {
        *itc = (http_itc_t *)prvHTTP_ASYNC_MEMMAN_Malloc(sizeof(http_itc_t));
        if (!*itc)
        {
            SCHEDULER_DBG_PRINT_F(("ITC allocate pb"));
            l_st = HTTP_API_E_INTERNAL_ERROR;
        }
        else
        {
            l_st = SYSTEMITC_API_CreateEventQueue( &(*itc)->queue );
            if (l_st != SYSTEMITC_OK)
            {
                SCHEDULER_DBG_PRINT_F(("ITC event queue creation pb"));
#ifdef DEBUG
                memset(*itc, 0, sizeof(**itc));
#endif
                prvHTTP_ASYNC_MEMMAN_Free(*itc);
                *itc = NULL;
                l_st = HTTP_API_E_INTERNAL_ERROR;
            }
            else
            {
                SCHEDULER_DBG_PRINT_I(("Returned HTTP ITC handle: %#x", *itc));
                l_st = HTTP_API_E_OK;
            }
        }
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            /* gHttpItcInitialised can not be 0U */
            if (gHttpItcInitialised == 1)
            {
                l_st = SYSTEMITC_API_Term();
                if (l_st != SYSTEMITC_OK)
                {
                    l_st = HTTP_API_E_INTERNAL_ERROR;
                }
                else
                {
                    l_st = HTTP_API_E_INTERNAL_ERROR;
                }
                gHttpItcInitialised = 0;
            }
            else
            {
                gHttpItcInitialised--;
            }
        }
    }
#if 0
    else
    {
        /* Do nothing */
    }
#endif

    SCHEDULER_DBG_RETURN(("http_scheduler_intern_itc_create"),l_st);}

SYSTEM_STATUS http_scheduler_intern_itc_send(const http_itc_t * itc,
                                             const http_scheduler_itc_msg_t * msg )
{
    SYSTEM_STATUS l_st = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_itc_t * l_itc = NULL;

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_itc_send");

    (void)l_status;

    l_itc = (http_itc_t *)itc;

    l_status = SYSTEMITC_API_PostEvent(&l_itc->queue,
                                       1U,
                                       msg,
                                       sizeof(*msg));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        SCHEDULER_DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed: %#lx.",l_status));
        l_st = HTTP_API_E_INTERNAL_ERROR;
    }

    SCHEDULER_DBG_RETURN(("http_scheduler_intern_itc_send"),l_st);
}


SYSTEM_STATUS http_scheduler_intern_itc_receive(http_itc_t * itc,
                                                http_scheduler_itc_msg_t * msg,
                                                int32_t timeout )
{
    SYSTEM_STATUS   l_st;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t       l_evt;
    size_t          l_size;
#else
    uint32_t        l_evt;
    uint32_t        l_size;
#endif /*ENABLE_LP64_SUPPORT*/

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_itc_receive");

    l_st = SYSTEMITC_API_PendEvent(&itc->queue, timeout );

    if (l_st == SYSTEMITC_TIMEOUT)
    {
        msg->type = ITC_NO_MESSAGE_SCHED;
        l_st = HTTP_API_E_OK;
    }
    else if (l_st != SYSTEMITC_OK)
    {
        l_st = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
        l_size = sizeof(*msg);
        l_st = SYSTEMITC_API_ReadEvent(
                                       &itc->queue,
                                       &l_evt,
                                       (void *)msg,
                                       &l_size );
        if ( (l_st != SYSTEMITC_OK) || (l_size != sizeof(*msg)) )
        {
            SCHEDULER_DBG_PRINT_E(("not enough data received"));
            l_st = HTTP_API_E_INTERNAL_ERROR;
        }
        else
        {
            SCHEDULER_DBG_PRINT_EV(("Received Event 0x1 in itc_scheduler"));
            l_st = HTTP_API_E_OK;
        }
    }
    SCHEDULER_DBG_RETURN(("http_scheduler_intern_itc_receive"),l_st);
}

SYSTEM_STATUS http_scheduler_intern_itc_destroy(http_itc_t *itc )
{
    SYSTEM_STATUS   l_st;

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_itc_destroy");
    SCHEDULER_DBG_PRINT_PARAMS((" - itc: %#x", itc));

    l_st = SYSTEMITC_API_DeleteEventQueue( &itc->queue );
    if (l_st != SYSTEMITC_OK)
    {
        SCHEDULER_DBG_PRINT_E(("Failed to destroy the ITC event queue: %#lx.",
                l_st));
        l_st = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
#ifdef DEBUG
        memset(itc, 0, sizeof(*itc));
#endif
        prvHTTP_ASYNC_MEMMAN_Free(itc);
        if (gHttpItcInitialised == 1)
        {
            l_st = SYSTEMITC_API_Term();
            if (l_st == SYSTEMITC_OK)
            {
                l_st = HTTP_API_E_OK;
                gHttpItcInitialised = 0;
            }
            else
            {
                SCHEDULER_DBG_PRINT_E(("Failed to terminate the ITC API: %#lx.",
                        l_st));
                l_st = HTTP_API_E_INTERNAL_ERROR;
            }
        }
        else
        {
            gHttpItcInitialised--;
            l_st = HTTP_API_E_OK;
        }
        SCHEDULER_DBG_PRINT_I(("Destroy SYSTEMITC queue (%lu left).",
                gHttpItcInitialised));
    }
    SCHEDULER_DBG_RETURN(("http_scheduler_intern_itc_destroy"),l_st);
}

SYSTEM_STATUS http_scheduler_intern_itc_get_read_fd( const http_itc_t *itc,
                                                     int *fd )
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_itc_get_read_fd");

    assert((int)(itc != NULL));
    assert((int)(fd != NULL));

    l_status = SYSTEMITC_API_GetFileDescriptor(&itc->queue, fd);
    if(l_status != SYSTEMITC_OK)
    {
        SCHEDULER_DBG_PRINT_E(("SYSTEMITC_API_GetFileDescriptor fails and returns: %#x",
                l_status));
        *fd = -1;
        return HTTP_API_E_INTERNAL_ERROR;
    }

    return HTTP_API_E_OK;
}


static SYSTEM_STATUS http_scheduler_intern_delete_itc_node(SYSTEMUTIL_DLIST_List_t fd_to_monitor_list)
{
    SYSTEMUTIL_DLIST_ListNode_t l_intern_itc_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_fd_to_monitor_t *l_data = NULL;

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_delete_itc_node");

    /* destroy intern itc link */
    l_intern_itc_node = SYSTEMUTIL_DLIST_First(fd_to_monitor_list);
    if(l_intern_itc_node == NULL)
    {
        SCHEDULER_DBG_PRINT_W(("found intern itc node but can't access it !"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Remove(fd_to_monitor_list, l_intern_itc_node);
    if( l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("removing fd link failed with %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    /* also destroy the containing data */
    l_data = (http_scheduler_fd_to_monitor_t *) SYSTEMUTIL_DLIST_NodeGet(l_intern_itc_node);
    if(NULL != l_data)
    {
        if(NULL != l_data->fd_list)
        {
            prvHTTP_ASYNC_MEMMAN_Free(l_data->fd_list);
            l_data->fd_list = NULL;
        }
        prvHTTP_ASYNC_MEMMAN_Free(l_data);
        l_data = NULL;
    }

    l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_intern_itc_node);
    if( l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("removing fd link failed with %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
    l_intern_itc_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    l_status = HTTP_API_E_OK;

    error:
    SCHEDULER_DBG_RETURN(("http_scheduler_intern_delete_itc_node"),l_status);
}

/*
 * intern function to register the intern itc node when creating a scheduler's session
 */
static SYSTEM_STATUS http_scheduler_intern_add_itc_node(http_scheduler_handle_t *sched_hdl,
                                                        int fd,
                                                        http_scheduler_fd_to_monitor_cb action_callback,
                                                        void * userctx)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_fd_to_monitor_t *l_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_add_itc_node");

#if defined (DEBUG)
    /* test the entry values */
    if((sched_hdl == NULL) || (action_callback == NULL) || (fd < 0))
    {
        SCHEDULER_DBG_PRINT_E(("bad parameters in file descriptor adding callback"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }
#endif

    /* append a new node in the chain */
    l_data = (http_scheduler_fd_to_monitor_t *)prvHTTP_ASYNC_MEMMAN_Malloc(sizeof(http_scheduler_fd_to_monitor_t));
    if(l_data == NULL)
    {
        SCHEDULER_DBG_PRINT_F(("can not allocate memory "));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    memset(l_data, 0, sizeof(*l_data));
    l_data->fd_list = (int *)prvHTTP_ASYNC_MEMMAN_Malloc(sizeof(int));

    *l_data->fd_list = fd;
    l_data->fd_list_length = 1U;
    l_data->action_callback = action_callback;
    l_data->userctx = userctx;
    l_data->subscription_events_bitmask = (unsigned short)FD_SUBSCRIBE_LISTEN_AND_ERRORS;

    l_status = SYSTEMUTIL_DLIST_NodeCreate( &l_newNode, sched_hdl->ctx, (void *)l_data);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't allocate memory for fd node, returned %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Append(sched_hdl->fd_to_monitor_list, l_newNode);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't append a fd in the scheduler list of fd to monitor, returned %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    /* add the file descriptor in the list of fd_to_monitor */
    sched_hdl->fd_to_check[0U].fd = fd;
    sched_hdl->fd_to_check[0U].events = (short)(FD_SUBSCRIBE_LISTEN_AND_ERRORS);
    sched_hdl->nb_fd_to_check++;
    SCHEDULER_DBG_PRINT_I(("added the fd (%li) node in the scheduler %#x", sched_hdl->fd_to_check[0U].fd, l_newNode));

    l_status = HTTP_API_E_OK;

    error:
    if(l_status != HTTP_API_E_OK)
    {
        if(l_newNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy (l_newNode);
            l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }

        if(l_data != NULL)
        {
            if(l_data->fd_list != NULL)
            {
                prvHTTP_ASYNC_MEMMAN_Free(l_data->fd_list);
                l_data->fd_list = NULL;
            }

            prvHTTP_ASYNC_MEMMAN_Free(l_data);
            l_data = NULL;
        }
    }
    SCHEDULER_DBG_RETURN(("http_scheduler_intern_add_itc_node"),l_status);
}

static void http_scheduler_process_intern_itc_cb(http_scheduler_handle_t *sched_hdl,
                                                 void *user_ctx,
                                                 int fd,
                                                 unsigned short event)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_itc_msg_t l_msg;
    http_scheduler_itc_msg_t * l_sched_msg = (http_scheduler_itc_msg_t *)&l_msg;

    SCHEDULER_DBG_DECLARE("http_scheduler_process_intern_itc_cb");

#if defined (DEBUG)
    /* checking inbound parameters*/
    if( (sched_hdl == NULL) || (fd < 0))
    {
        SCHEDULER_DBG_PRINT_E(("invalid input parameters !"));
        return;
    }
#endif

    l_status = http_scheduler_intern_itc_receive(sched_hdl->itc, &l_msg, 0);
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        SCHEDULER_DBG_PRINT_I(("received intern ITC message type:%d", l_sched_msg->type ));
        switch(l_sched_msg->type)
        {
            case ITC_UPDATE_SCHEDULER:
            {

                /* reset the boolean value that allows to send internal ITC to update the fds and alarms */
                (void)SYSTEMUTIL_THR_MutexLock( &sched_hdl->update_lock);
                sched_hdl->update_needed = false;
                (void)SYSTEMUTIL_THR_MutexUnlock( &sched_hdl->update_lock);

                SCHEDULER_DBG_PRINT_I(("updating scheduler !"));
                break;
            }
            case ITC_CLOSE_SCHEDULER:
            {
                SCHEDULER_DBG_PRINT_I(("closing the scheduler !"));
                sched_hdl->running = false;
                break;
            }
            default:
            {
                SCHEDULER_DBG_PRINT_W(("unknown command !"));
                break;
            }
        }
    }
    else
    {
        SCHEDULER_DBG_PRINT_E(("failed to receive intern itc with %#x error code!",l_status));
    }

    (void)user_ctx; /* MISRA */

    SCHEDULER_DBG_VOID_RETURN(("<- http_scheduler_process_intern_itc_cb"));
}


static SYSTEM_STATUS http_scheduler_update(http_scheduler_handle_t *sched_hdl)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_itc_msg_t   l_sched_itc_msg;

    SCHEDULER_DBG_DECLARE("http_scheduler_update");

    (void)SYSTEMUTIL_THR_MutexLock( &sched_hdl->update_lock);

    /* check if refresh action already scheduled */
    if(sched_hdl->update_needed == false)
    {

        sched_hdl->update_needed = true;

        /* Not scheduled! then, fills in mew itc message to update the scheduler */
        memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
        l_sched_itc_msg.type = (http_scheduler_itc_msg_type_t)ITC_UPDATE_SCHEDULER;

        l_status = http_scheduler_intern_itc_send( sched_hdl->itc, &l_sched_itc_msg);
        if(l_status != HTTP_API_E_OK)
        {
            SCHEDULER_DBG_PRINT_W(("can't send itc message! failed with %#x",l_status));
            l_status = HTTP_API_E_INTERNAL_ERROR;
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock( &sched_hdl->update_lock);

    return l_status;
}


static SYSTEM_STATUS http_scheduler_add_fds_node(http_scheduler_handle_t *sched_hdl,
                                                 int *fd_list,
                                                 size_t fd_list_length,
                                                 unsigned short subscription_events_bitmask,
                                                 http_scheduler_fd_to_monitor_cb action_callback,
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
                                                 const http_scheduler_alarm_id *idle_timeout_id,
#endif
                                                 http_scheduler_group_of_fd_id  *group_id,
                                                 void * userctx)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_fds_t l_fds_node;
    int j = 0;
    uint32_t l_i = 0U;
    bool l_result = true;
    http_scheduler_fd_to_monitor_t *l_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t l_registeredNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    SCHEDULER_DBG_DECLARE("http_scheduler_add_fds_node");

    (void)group_id;

    /* check if DLIST is full */
    l_status = SYSTEMUTIL_DLIST_IsFull(sched_hdl->fd_to_monitor_list, &l_result);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_W(("can't access alarm list info, failed with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(l_result == true)
    {
        SCHEDULER_DBG_PRINT_W(("can't add another file descriptor in the scheduler, list is full!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_fds_node.fd_list = fd_list;
    l_fds_node.fd_list_length = fd_list_length;

    /* check if fd is not already used */
    l_registeredNode = SYSTEMUTIL_DLIST_Find(sched_hdl->fd_to_monitor_list,(void *)&l_fds_node, http_scheduler_compare_with_given_fds_cb);
    if(l_registeredNode != NULL)
    {
        l_data = SYSTEMUTIL_DLIST_NodeGet(l_registeredNode);
        if( (l_data->userctx == userctx)
                && (l_data->subscription_events_bitmask == subscription_events_bitmask)
                && (l_data->action_callback == action_callback)
                && (l_data->fd_list_length == fd_list_length))
        {
            SCHEDULER_DBG_PRINT_I(("a fd is already registered in another node %#x, can't register another time!", l_registeredNode));
            return HTTP_API_E_INTERNAL_ERROR; /* This is not actually an error so return here */
        }
        else
        {
            l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->fd_to_monitor_list, l_registeredNode);
            if( l_status != SYSTEMUTIL_STATUS_OK)
            {
                SCHEDULER_DBG_PRINT_E(("Removing fd node failed with %#x", l_status));
                l_status = HTTP_API_E_INTERNAL_ERROR;
                goto error;
            }
            l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_registeredNode);
            if( l_status != SYSTEMUTIL_STATUS_OK)
            {
                SCHEDULER_DBG_PRINT_E(("Destroying fd node failed with %#x", l_status));
                l_status = HTTP_API_E_INTERNAL_ERROR;
                goto error;
            }

            if(l_data->fd_list != NULL)
            {
                prvHTTP_ASYNC_MEMMAN_Free(l_data->fd_list);
            }
        }
    }
    else
    {
        /* append a new node in the chain */
        l_data = (http_scheduler_fd_to_monitor_t *)prvHTTP_ASYNC_MEMMAN_Malloc(sizeof(http_scheduler_fd_to_monitor_t));
        if(l_data == NULL)
        {
            SCHEDULER_DBG_PRINT_F(("can not allocate memory "));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            goto error;
        }
    }
    memset(l_data, 0, sizeof(*l_data));
    l_data->fd_list = (int*)prvHTTP_ASYNC_MEMMAN_Malloc((fd_list_length * sizeof(int)));
    if(l_data->fd_list == NULL)
    {
        SCHEDULER_DBG_PRINT_F(("Cannot allocate memory "));
        l_status = HTTP_API_E_INTERNAL_ERROR;

        prvHTTP_ASYNC_MEMMAN_Free(l_data);
        goto error;
    }
    memcpy(l_data->fd_list, fd_list, fd_list_length * sizeof(int));

    l_data->fd_list_length = fd_list_length;
    l_data->action_callback = action_callback;
    l_data->userctx = userctx;
    /* l_data->idle_timeout_id = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;*/
    l_data->subscription_events_bitmask = subscription_events_bitmask;

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
    /* if idle_timeout property was set */
    /* if( idle_timeout_id != NULL) -BCOV-
    {*/
    l_data->idle_timeout_id = *idle_timeout_id;
    /*}*/
#endif

#ifdef HTTP_HANDLE_GROUP_OF_FD
    if(NULL != group_id)
    {
        l_data->group_id = (http_scheduler_group_of_fd_id *) &l_data->group_id;
    }
#endif

    l_status = SYSTEMUTIL_DLIST_NodeCreate( &l_newNode, sched_hdl->ctx, (void *)l_data);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't allocate memory for fd node, returned %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Append(sched_hdl->fd_to_monitor_list, l_newNode);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        SCHEDULER_DBG_PRINT_E(("can't append a fd in the scheduler list of FD to monitor, returned %#x", l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if( (size_t)(sched_hdl->nb_fd_to_check + fd_list_length) == HTTP_SCHEDULER_MAX_FD_TO_MONITOR)
    {
        SCHEDULER_DBG_PRINT_E(("linked list not full but tab full, critic error !!"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    for (j = 0; j < (int)fd_list_length; j++)
    {
        l_i = 0U;

        /* add the file descriptor in the list of fd_to_monitor */
        while( (l_i < HTTP_SCHEDULER_MAX_FD_TO_MONITOR) )
        {
            if (sched_hdl->fd_to_check[l_i].fd == fd_list[j])
            {
                sched_hdl->fd_to_check[l_i].events = (short) subscription_events_bitmask; /* Update bitmask only */
                sched_hdl->fd_to_check[l_i].revents = 0;
                break;
            }
            else if ((sched_hdl->fd_to_check[l_i].fd == -1))
            {
                SCHEDULER_DBG_PRINT_I(("added the fd (%li) node %#x in the scheduler", fd_list[j], l_newNode));
                sched_hdl->fd_to_check[l_i].fd = fd_list[j];
                sched_hdl->fd_to_check[l_i].events = (short) subscription_events_bitmask;
                sched_hdl->fd_to_check[l_i].revents = 0;
                sched_hdl->nb_fd_to_check++;
                break;
            }
            else
            {
                l_i++;
            }
        }
        if (l_i == HTTP_SCHEDULER_MAX_FD_TO_MONITOR)
        {
            SCHEDULER_DBG_PRINT_E(("Reached HTTP_SCHEDULER_MAX_FD_TO_MONITOR "));
            goto error;
        }
    }

    l_status = HTTP_API_E_OK;

#ifdef HTTP_HANDLE_GROUP_OF_FD
    if(NULL != group_id)
    {
        *group_id = l_data->group_id;
    }
#endif


    error:
    if(l_status != HTTP_API_E_OK)
    {
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_newNode)
        {
            (void)SYSTEMUTIL_DLIST_Contains(sched_hdl->fd_to_monitor_list,l_newNode,&l_result);
            if(l_result == true)
            {
                (void)SYSTEMUTIL_DLIST_Remove(sched_hdl->fd_to_monitor_list,l_newNode);
            }
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_newNode);
            l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }

        if(l_data != NULL)
        {
            if(l_data->fd_list != NULL)
            {
                prvHTTP_ASYNC_MEMMAN_Free(l_data->fd_list);
                l_data->fd_list = NULL;
            }
            prvHTTP_ASYNC_MEMMAN_Free(l_data);
            l_data = NULL;
        }
    }
    SCHEDULER_DBG_RETURN(("http_scheduler_add_fds_node"),l_status);
}

static int32_t http_scheduler_compare_with_given_fds_cb(const void *list, const void *givenFds)
{
    int l_i = 0, l_j = 0;
    http_scheduler_fd_to_monitor_t *l_fd_hdl = (http_scheduler_fd_to_monitor_t *) list;
    http_scheduler_fds_t *l_fds_node = (http_scheduler_fds_t *) givenFds;

    SCHEDULER_DBG_DECLARE("http_scheduler_compare_with_given_fds_cb");


    if ((list != NULL) && (givenFds != NULL))
    {
        for(l_i = 0; l_i < (int)l_fd_hdl->fd_list_length; l_i++)
        {

            for(l_j = 0; l_j < (int)l_fds_node->fd_list_length; l_j++)
            {

                if(l_fd_hdl->fd_list[l_i] == l_fds_node->fd_list[l_j])
                {
                    SCHEDULER_DBG_PRINT_I(("searched fd = %d", l_fd_hdl->fd_list[l_i]));
                    return 0;
                }
            }
        }
    }

    return -1;

}


static SYSTEM_STATUS http_scheduler_del_fds_node(http_scheduler_handle_t *sched_hdl,
                                                 int *fd_list,
                                                 size_t fd_list_length)
{

    SYSTEMUTIL_DLIST_ListNode_t l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
    SYSTEMUTIL_DLIST_ListNode_t l_timeout_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
#endif
    http_scheduler_fd_to_monitor_t *l_data = NULL;
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
    http_scheduler_alarm_t *l_idle_timeout_data = NULL;
#endif
    uint32_t l_i = 0U;
    int l_j = 0;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    size_t size = 0U;

    http_scheduler_fds_t l_group_fds;

    SCHEDULER_DBG_DECLARE("http_scheduler_del_fds_node");

    (void)l_status;

    l_group_fds.fd_list = fd_list;
    l_group_fds.fd_list_length = fd_list_length;

    if(NULL != sched_hdl)
    {


        /* check if fd is in the linked chain */
        l_nodeToDestroy = SYSTEMUTIL_DLIST_Find( sched_hdl->fd_to_monitor_list,(void *)&l_group_fds, http_scheduler_compare_with_given_fds_cb);
        if(l_nodeToDestroy == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            SCHEDULER_DBG_PRINT_W(("fd to remove not found in the node list !"));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            goto error;
        }

        /* put the node out and destroy it */
        l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->fd_to_monitor_list, l_nodeToDestroy);
        if( l_status != SYSTEMUTIL_STATUS_OK)
        {
            SCHEDULER_DBG_PRINT_E(("removing fd link failed with %#x", l_status));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            goto error;
        }

        /* also destroy the containing data */
        l_data = (http_scheduler_fd_to_monitor_t *) SYSTEMUTIL_DLIST_NodeGet(l_nodeToDestroy);
        if(l_data == NULL)
        {
            SCHEDULER_DBG_PRINT_E(("can't access data of the fd_to_monitor node"));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            goto error;
        }

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
        /* if an idle_timeout was programmed, destroy it */
        if(l_data->idle_timeout_id != HTTP_SCHEDULER_INVALID_ALARM_ID)
        {
            /* if idle_timeout not running currently, delete the node otherwise it will be cleaned when computed */
            if(l_data->idle_timeout_id != g_stored_alarm_id)
            {
                l_status = http_scheduler_intern_find_alarm_node_and_data_by_id( sched_hdl->sched_alarm_list, l_data->idle_timeout_id,
                                                                                 &l_timeout_nodeToDestroy, &l_idle_timeout_data);
                if(l_status != HTTP_API_E_OK )
                {
                    SCHEDULER_DBG_PRINT_E(("can't find node %#x and retrieve its data, returned %#x",l_timeout_nodeToDestroy, l_status));
                    l_status = HTTP_API_E_INTERNAL_ERROR;
                    goto error;
                }

                SCHEDULER_DBG_PRINT_I(("found node that needs to be deleted %#x",l_timeout_nodeToDestroy));

                /* clean alarm data and node */
                l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_timeout_nodeToDestroy);
                if( l_status != SYSTEMUTIL_STATUS_OK)
                {
                    SCHEDULER_DBG_PRINT_E(("destroyed alarm node failed with %#x", l_status));
                    l_status = HTTP_API_E_INTERNAL_ERROR;
                    goto error;
                }

                SCHEDULER_DBG_PRINT_I(("found alarm data %#x",l_idle_timeout_data));
                prvHTTP_ASYNC_MEMMAN_Free(l_idle_timeout_data);

                l_data->idle_timeout_id = HTTP_SCHEDULER_INVALID_ALARM_ID;
            }
        }
#endif


        if(NULL != l_data)
        {
            if(NULL != l_data->fd_list)
            {
                prvHTTP_ASYNC_MEMMAN_Free(l_data->fd_list);
                l_data->fd_list = NULL;
            }
            prvHTTP_ASYNC_MEMMAN_Free(l_data);
            l_data = NULL;
        }

        l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_nodeToDestroy);
        if( l_status != SYSTEMUTIL_STATUS_OK)
        {
            SCHEDULER_DBG_PRINT_E(("removing fd link failed with %#x", l_status));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            goto error;
        }
        l_status = HTTP_API_E_OK;

        l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

        for(l_j = 0; l_j < (int)fd_list_length; l_j++)
        {
            l_i = 0U;
            if(NULL != fd_list)
            {
                /* del the file descriptor in the list of fd_to_monitor */
                while( (l_i < HTTP_SCHEDULER_MAX_FD_TO_MONITOR) && (sched_hdl->fd_to_check[l_i].fd != fd_list[l_j]) )
                {
                    l_i++;
                }
            }
            if(l_i == HTTP_SCHEDULER_MAX_FD_TO_MONITOR)
            {
                SCHEDULER_DBG_PRINT_E(("fd registered in a link but was not computed!!"));
                l_status = HTTP_API_E_INTERNAL_ERROR;
                goto error;
            }

            if (l_i < (HTTP_SCHEDULER_MAX_FD_TO_MONITOR - 1U))
            {
                size = (size_t)(HTTP_SCHEDULER_MAX_FD_TO_MONITOR - l_i);
                size--;
                size *= sizeof(struct pollfd);
                (void)memmove( (void*) &sched_hdl->fd_to_check[l_i],
                               (void *) &sched_hdl->fd_to_check[l_i+1U],
                               size);
            }
            sched_hdl->fd_to_check[HTTP_SCHEDULER_MAX_FD_TO_MONITOR - 1U].fd = -1;
            sched_hdl->fd_to_check[HTTP_SCHEDULER_MAX_FD_TO_MONITOR - 1U].events = 0;
            sched_hdl->fd_to_check[HTTP_SCHEDULER_MAX_FD_TO_MONITOR - 1U].revents = 0;
            sched_hdl->nb_fd_to_check--;
        }
    }

    error:
    return l_status;
}


static http_scheduler_fd_to_monitor_t * http_scheduler_intern_get_data_node_from_fd(http_scheduler_handle_t *sched_hdl,
                                                                                    http_scheduler_fds_t *fd_field)
                                                                                    {
    SYSTEMUTIL_DLIST_ListNode_t nodeToRetrieve = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    SCHEDULER_DBG_DECLARE("http_scheduler_intern_get_data_node_from_fd");

    (void)sched_hdl;
    (void)fd_field;

    nodeToRetrieve = SYSTEMUTIL_DLIST_Find(sched_hdl->fd_to_monitor_list,(void *)fd_field, http_scheduler_compare_with_given_fds_cb);

    if( nodeToRetrieve == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        SCHEDULER_DBG_PRINT_W(("the fd %#x matches no nodes", fd_field));
        return NULL;
    }

    return (http_scheduler_fd_to_monitor_t *)SYSTEMUTIL_DLIST_NodeGet(nodeToRetrieve);
                                                                                    }

#ifdef HTTP_HANDLE_GROUP_OF_FD
static SYSTEM_STATUS http_scheduler_reset_groups_of_fd(SYSTEMUTIL_DLIST_List_t fd_to_monitor_list)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_cursorNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    http_scheduler_fd_to_monitor_t *l_data = NULL;

    SCHEDULER_DBG_DECLARE("http_scheduler_reset_groups_of_fd");

    /* go threw the entire list of fd to reset the processed nodes */
    /* ade : the algorithm may be optimized by storing the nodes that were processed */
    l_cursorNode = SYSTEMUTIL_DLIST_First(fd_to_monitor_list);
    if(l_cursorNode == NULL)
    {
        SCHEDULER_DBG_PRINT_I(("fds nodes empty"));
        goto end;
    }
    while( l_cursorNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE )
    {
        /* also destroy the containing data */
        l_data = (http_scheduler_fd_to_monitor_t *) SYSTEMUTIL_DLIST_NodeGet(l_cursorNode);
        if(l_data == NULL)
        {
            SCHEDULER_DBG_PRINT_W(("can't access data of the fd_to_monitor node"));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            goto end;
        }

        if(l_data->cb_is_called == true)
        {
            l_data->cb_is_called = false;
        }
        l_cursorNode = SYSTEMUTIL_DLIST_Next(fd_to_monitor_list, l_cursorNode);
    }

    end:
    return l_status;

}

static int32_t http_scheduler_compare_with_given_group_of_fd_id_cb(const void *list,
                                                                   const void *givenId)
{
    int32_t l_ret = -1;
    http_scheduler_fd_to_monitor_t *l_fds_node = (http_scheduler_fd_to_monitor_t *) list;
    http_scheduler_group_of_fd_id *l_group_id = (http_scheduler_group_of_fd_id *)givenId;

    SCHEDULER_DBG_DECLARE("http_scheduler_compare_with_given_group_of_fd_id_cb");

    if ((list != NULL) && (l_group_id != NULL))
    {
        if(l_fds_node->group_id == *l_group_id)
        {
            SCHEDULER_DBG_PRINT_I(("found the group-of-fd node that have the id %#x!",givenId));
            l_ret = 0;
        }
    }
    return l_ret;
}

#endif

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
/*
 *  Computes the next timeout value to be passed to a poll() call according to the pending timeout dates
 *  if there is a
 *  returns -1 if no timeout programmed, 0 if first timeout expired and a struct timeval for expiration
 */
static SYSTEM_STATUS http_scheduler_compute_alarms(http_scheduler_handle_t *sched_hdl,
                                                   int *msec_timeout)
{

    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_alarm_t *l_data = NULL;
    http_scheduler_alarm_cb l_alarm_cb;
    SYSTEMUTIL_DLIST_ListNode_t l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t l_nextNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    struct timeval t_now;
    int32_t l_flag = 0;
    int32_t l_msec_timeout = -1, l_msec_tnow = 0;

    SCHEDULER_DBG_DECLARE("http_scheduler_compute_alarms");

    if((msec_timeout == NULL) ||
            (sched_hdl == NULL) ||
            (sched_hdl->sched_alarm_list == NULL))
    {
        SCHEDULER_DBG_PRINT_W(("link infos are empty ! "));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = http_scheduler_refresh_alarms(&sched_hdl->sched_alarm_list);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_W(("can't refresh alarm list, failed with %#x",l_status));
        goto error;
    }

    l_currentNode = SYSTEMUTIL_DLIST_First(sched_hdl->sched_alarm_list);
    if(l_currentNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        SCHEDULER_DBG_PRINT_I(("no alarm registered in the scheduler !"));
        l_status = HTTP_API_E_OK;
        goto error;
    }

#ifdef SET_TIME_IN_KERNEL
    http_scheduler_get_timeval(&t_now);
#else
    (void)gettimeofday(&t_now, NULL);
#endif
    l_msec_tnow = http_scheduler_timeval_to_milliseconds(t_now);

    do
    {
        l_nextNode = SYSTEMUTIL_DLIST_Next(sched_hdl->sched_alarm_list, l_currentNode);

        l_data = (http_scheduler_alarm_t *)SYSTEMUTIL_DLIST_NodeGet(l_currentNode);
        if(l_data == NULL)
        {
            SCHEDULER_DBG_PRINT_W(("Alarm %#x cannot be accessed.", l_currentNode));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            (void)SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list, l_currentNode);
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
            l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }
        else
            /*
             * check if alarm node is a newly added node (added in a client callback)
             * if it is, go to next node
             */
            if(l_data->isNew == false)
            {
                /*
                 * check if expiration date is expired ( < t_now) or in a window
                 * between t_now and t_now + HTTP_SCHEDULER_TIME_WINDOW_MS
                 */
                l_flag = http_scheduler_check_hot_alarms(l_msec_tnow, l_data, sched_hdl->windows_time_ms);
                if(l_flag == 0)
                {
                    if((l_data->option_flags & HTTP_SCHEDULER_ALARM_FLAG_PRECISE_TIME) == HTTP_SCHEDULER_ALARM_FLAG_PRECISE_TIME)
                    {
                        /* As it is a precise time alarm, we should launch it now. */

                        /* protect from alarm_cb that would del the current alarm */
                        l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list, l_currentNode);
                        if(l_status != SYSTEMUTIL_STATUS_OK)
                        {
                            SCHEDULER_DBG_PRINT_W(("can't remove alarm node %#x, failed with %#x", l_currentNode, l_status));
                        }

                        /* store locally the id of the alarm to call */
                        g_stored_alarm_id = l_data->id;

                        /* call the callback of precise time alarms */

                        l_alarm_cb  = l_data->alarm_callback;
                        SCHEDULER_DBG_PRINT_I(("calling alarm CB of precise time node %#x", l_currentNode));
                        l_alarm_cb(sched_hdl, l_data->userctx, l_data->id);

                        /* if persistent alarm, reschedule in the alarm list */
                        if( ((l_data->option_flags & HTTP_SCHEDULER_ALARM_FLAG_REPEATED) == HTTP_SCHEDULER_ALARM_FLAG_REPEATED) && (g_stored_alarm_to_be_destroyed == false))
                        {
                            struct timeval ll_timeout = http_scheduler_milliseconds_to_timeval(l_data->msec_timeout);

                            l_data->expiration_date.tv_sec = t_now.tv_sec + ll_timeout.tv_sec;
                            l_data->expiration_date.tv_usec = t_now.tv_usec + ll_timeout.tv_usec;
                            if(l_data->expiration_date.tv_usec > 1000000)
                            {
                                l_data->expiration_date.tv_sec += 1;
                                l_data->expiration_date.tv_usec -= 1000000;
                            }

                            /* before re-inserting, change isNew variable to true */
                            l_data->isNew = true;

                            l_status = SYSTEMUTIL_DLIST_InsertSorted(sched_hdl->sched_alarm_list, l_currentNode, http_scheduler_compare_with_exp_date_cb);
                            if (l_status != SYSTEMUTIL_STATUS_OK)
                            {
                                SCHEDULER_DBG_PRINT_E(("can't re-insert node %#x within alarm chain! failed with %#x", l_currentNode, l_status));
                                l_status = HTTP_API_E_INTERNAL_ERROR;
                                SCHEDULER_DBG_PRINT_W(("destroy alarm node %#x",l_currentNode));
                                prvHTTP_ASYNC_MEMMAN_Free(l_data);
                                l_data = NULL;
                                (void)SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
                                l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                            }
                            else
                            {
                                SCHEDULER_DBG_PRINT_I(("re-inserted repeated alarm node %#x", l_currentNode));
                                l_status = HTTP_API_E_OK;
                            }
                            /*
                             * As we have inserted the repeated precise time alarm, we shall reloop the entire list.
                             * Indeed, if this alarm inserted before the next pointed by l_nextNode,
                             * the l_nextNode is no more good.
                             */
                            l_nextNode = SYSTEMUTIL_DLIST_First(sched_hdl->sched_alarm_list);
                            /* For the same reason, we should erase the previous computed timeout. */
                            l_msec_timeout = -1;
                        }
                        /* if not persistent => destroy the node */
                        else
                        {
                            prvHTTP_ASYNC_MEMMAN_Free(l_data);
                            l_data = NULL;

                            SCHEDULER_DBG_PRINT_I(("Destroying alarm %#x", l_currentNode));
                            l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
                            if(l_status != SYSTEMUTIL_STATUS_OK)
                            {
                                SCHEDULER_DBG_PRINT_W(("Can't destroy alarm node %#x, failed with %#x", l_currentNode, l_status));
                                l_status = HTTP_API_E_INTERNAL_ERROR;
                            }
                            else
                            {
                                SCHEDULER_DBG_PRINT_I(("Correctly destroyed alarm"));
                                l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                                l_status = HTTP_API_E_OK;
                            }
                        }
                        /* reset the global value */
                        g_stored_alarm_to_be_destroyed = false;
                        g_stored_alarm_id = NULL;
                    }
                    /* if no precise time, alarm will be launched in the poll */
                    else
                    {
                        /* We have found an alarm which have to be launched but it is not precise time */
                        /*
                         * Timeout could be already calculated if
                         *  * a previous non precise time alarm needs to be launched and
                         *  * other alarms are after which can be precise time and need also to be leaunched.
                         */
                        if(l_msec_timeout == -1)
                        {
                            l_msec_timeout = 0;
                        }
                        SCHEDULER_DBG_PRINT_I(("timeout to be launched in %d milli sec!",l_msec_timeout));
                    }
                }
                /* first expiration date not in the time window, retrieve a timeout for the poll */
                else
                {
                    /*
                     * Timeout could be already calculated if
                     *  * a previous non precise time alarm needs to be launched and
                     *  * other alarms are after which can be precise time and need also to be leaunched.
                     */
                    if(l_msec_timeout == -1)
                    {
                        /* calculate the difference between t_now and expiration date */
                        l_msec_timeout = http_scheduler_timeval_to_milliseconds(l_data->expiration_date);
                        l_msec_timeout -= l_msec_tnow;
                    }
                    SCHEDULER_DBG_PRINT_I(("timeout to be launched in %d milli sec!",l_msec_timeout));
                }
            }
            else
            {
                /*
                 * Timeout could be already calculated if
                 *  * a previous non precise time alarm needs to be launched and
                 *  * other alarms are after which can be precise time and need also to be leaunched.
                 */
                if(l_msec_timeout == -1)
                {
                    /* calculate the difference between t_now and expiration date */
                    l_msec_timeout = http_scheduler_timeval_to_milliseconds(l_data->expiration_date);
                    l_msec_timeout -= l_msec_tnow;
                }
                SCHEDULER_DBG_PRINT_I(("timeout to be launched in %d milli sec!", l_msec_timeout));
            }

        l_currentNode = l_nextNode;
    }
    while( (l_currentNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (l_flag == 0));

    error:
    if(NULL != msec_timeout)
    {
        *msec_timeout = l_msec_timeout;
    }

    SCHEDULER_DBG_RETURN(("http_scheduler_compute_alarms"),l_status);
}
#endif
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
static SYSTEM_STATUS http_scheduler_refresh_alarms(const SYSTEMUTIL_DLIST_List_t *alarm_list)
{
    SYSTEMUTIL_DLIST_ListNode_t l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    http_scheduler_alarm_t *l_data = NULL;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    SCHEDULER_DBG_DECLARE("http_scheduler_refresh_alarms");

    l_currentNode = SYSTEMUTIL_DLIST_First(*alarm_list);
    if(l_currentNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        return HTTP_API_E_OK;
    }

    /* go threw the list and update the newly added alarms */
    while(l_currentNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        l_data = (http_scheduler_alarm_t *)SYSTEMUTIL_DLIST_NodeGet(l_currentNode);
        if(l_data == NULL)
        {
            SCHEDULER_DBG_PRINT_W(("alarm %#x cannot be access !",l_currentNode));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            break;
        }
        if(l_data->isNew == true)
        {
            l_data->isNew = false;
        }
        l_currentNode = SYSTEMUTIL_DLIST_Next(*alarm_list,l_currentNode);
    }

    return l_status;

}

/*SYSTEMUTIL_DLIST node data comparison function type.

Parameters:
    [in]     dataLeft     left argument.
    [in]     dataRight     right argument.
Return values:
        integer     less than 0 if dataLeft is less that dataRight.
        integer     equal to 0 if dataLeft is equal to dataRight.
        integer     greater than 0 if dataLeft is greater that dataRight. */
static int32_t http_scheduler_compare_with_exp_date_cb(const void *dataLeft,
                                                       const void *dataRight)
{
    int32_t l_ret = 1;
    struct timeval left_exp_date = ((http_scheduler_alarm_t *) dataLeft)->expiration_date;
    struct timeval right_exp_date = ((http_scheduler_alarm_t *) dataRight)->expiration_date;

    if ((left_exp_date.tv_sec == right_exp_date.tv_sec))
    {
        if (left_exp_date.tv_usec == right_exp_date.tv_usec) {
            l_ret = 0;
        }
        else if (left_exp_date.tv_usec < right_exp_date.tv_usec) {
            l_ret = -1;
        }
        else {
            l_ret = 1;
        }
    }
    else if (left_exp_date.tv_sec < right_exp_date.tv_sec) {
        l_ret = -1;
    }
    else {
        l_ret = 1;
    }
    return l_ret;
}

static int32_t http_scheduler_compare_with_given_alarm_id_cb(const void *list,
                                                             const void *givenId)
{
    int32_t l_ret = -1;
    http_scheduler_alarm_t *l_alarm_data = (http_scheduler_alarm_t *) list;
    http_scheduler_alarm_id *l_alarm_id = (http_scheduler_alarm_id *)givenId;

    SCHEDULER_DBG_DECLARE("http_scheduler_compare_with_given_alarm_id_cb");

    if ((list != NULL) && (l_alarm_id != NULL))
    {
        if(l_alarm_data->id == *l_alarm_id)
        {
            SCHEDULER_DBG_PRINT_I(("found the alarm node that will be deleted: %#x", *l_alarm_id));
            l_ret = 0;
        }
    }
    return l_ret;
}

static int32_t http_scheduler_timeval_to_milliseconds(struct timeval timer)
{
    /* be careful, value truncated but enough for a poll (4294967 secs) */

    if((timer.tv_sec == -1) && (timer.tv_usec == -1))
    {
        return -1;
    }

    return (int32_t)((timer.tv_sec * 1000) + (timer.tv_usec / 1000));

}

static struct timeval http_scheduler_milliseconds_to_timeval(int timer_in_msec)
{
        struct timeval timer;
        int difference = 0;
        int rest = (timer_in_msec / 1000);

        timer.tv_sec = (time_t)rest;

        difference = timer_in_msec - (1000 * rest);
        timer.tv_usec = (long) (difference * 1000);

        return timer;
}

static int32_t http_scheduler_check_hot_alarms(int32_t ref_msec_time,
                                               const http_scheduler_alarm_t * data_to_check,
                                               int32_t msec_time_window)
{
    int32_t msec_time_to_check = http_scheduler_timeval_to_milliseconds(data_to_check->expiration_date);

    if( (ref_msec_time >= msec_time_to_check) || ( (ref_msec_time + msec_time_window) >= msec_time_to_check) )
    {
        return 0;
    }
    return 1;
}
#endif
#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
static SYSTEM_STATUS http_scheduler_process_and_remove_alarm_nodes( http_scheduler_handle_t * sched_hdl)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_scheduler_alarm_t *l_data = NULL;
    http_scheduler_alarm_cb l_alarm_cb;
    SYSTEMUTIL_DLIST_ListNode_t l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t l_nextNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    struct timeval t_now;
    int32_t l_flag = 0;
    int32_t l_msec_tnow = 0;

    SCHEDULER_DBG_DECLARE("http_scheduler_process_and_remove_alarm_nodes");

    if( (sched_hdl == NULL) || (sched_hdl->sched_alarm_list == NULL))
    {
        SCHEDULER_DBG_PRINT_W(("link infos are empty ! "));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    l_status = http_scheduler_refresh_alarms(&sched_hdl->sched_alarm_list);
    if(l_status != HTTP_API_E_OK)
    {
        SCHEDULER_DBG_PRINT_W(("can't refresh alarm list, failed with %#x",l_status));
        goto error;
    }


    l_currentNode = SYSTEMUTIL_DLIST_First(sched_hdl->sched_alarm_list);
    if(l_currentNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        SCHEDULER_DBG_PRINT_I(("no alarm registered in the scheduler !"));
        l_status = HTTP_API_E_OK;
        goto error;
    }

#ifdef SET_TIME_IN_KERNEL
    http_scheduler_get_timeval(&t_now);
#else
    (void)gettimeofday(&t_now, NULL);
#endif
    l_msec_tnow = http_scheduler_timeval_to_milliseconds(t_now);

    do
    {
        l_nextNode = SYSTEMUTIL_DLIST_Next(sched_hdl->sched_alarm_list, l_currentNode);

        l_data = (http_scheduler_alarm_t *)SYSTEMUTIL_DLIST_NodeGet(l_currentNode);
        if(l_data == NULL)
        {
            SCHEDULER_DBG_PRINT_W(("Alarm %#x cannot be accessed",l_currentNode));
            l_status = HTTP_API_E_INTERNAL_ERROR;
            (void)SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list, l_currentNode);
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
            l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }
        else
            /*
             * check if alarm node is a newly added node (added in a client callback)
             * if it is, go to next node
             */
            if(l_data->isNew == false)
            {
                /*
                 * check if expiration date is expired ( < t_now)
                 */
                l_flag = http_scheduler_check_hot_alarms(l_msec_tnow,l_data, 0);
                if(l_flag == 0)
                {
                    /* protect from alarm_cb that would del the current alarm */
                    l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list, l_currentNode);
                    if(l_status != SYSTEMUTIL_STATUS_OK)
                    {
                        SCHEDULER_DBG_PRINT_W(("can't remove alarm node %#x, failed with %#x", l_currentNode, l_status));
                    }

                    /* store locally the id of the alarm to call */
                    g_stored_alarm_id = l_data->id;

                    /* call the callback of precise time alarms */

                    l_alarm_cb  = l_data->alarm_callback;
                    SCHEDULER_DBG_PRINT_I(("calling alarm CB of node %#x", l_currentNode));
                    l_alarm_cb(sched_hdl, l_data->userctx, l_data->id);

                    /* if persistent alarm, reschedule in the alarm list */
                    if( ((l_data->option_flags & HTTP_SCHEDULER_ALARM_FLAG_REPEATED) == HTTP_SCHEDULER_ALARM_FLAG_REPEATED) && (g_stored_alarm_to_be_destroyed == false))
                    {
                        struct timeval ll_timeout = http_scheduler_milliseconds_to_timeval(l_data->msec_timeout);

                        l_data->expiration_date.tv_sec = t_now.tv_sec + ll_timeout.tv_sec;
                        l_data->expiration_date.tv_usec = t_now.tv_usec + ll_timeout.tv_usec;
                        if(l_data->expiration_date.tv_usec > 1000000)
                        {
                            l_data->expiration_date.tv_sec += 1;
                            l_data->expiration_date.tv_usec -= 1000000;
                        }

                        /* before re-inserting, change isNew variable to true */
                        l_data->isNew = true;

                        l_status = SYSTEMUTIL_DLIST_InsertSorted(sched_hdl->sched_alarm_list, l_currentNode, http_scheduler_compare_with_exp_date_cb);
                        if (l_status != SYSTEMUTIL_STATUS_OK)
                        {
                            SCHEDULER_DBG_PRINT_E(("can't re-insert node %#x within alarm chain! failed with %#x", l_currentNode, l_status));
                            l_status = HTTP_API_E_INTERNAL_ERROR;
                            SCHEDULER_DBG_PRINT_W(("destroy alarm node %#x",l_currentNode));
                            prvHTTP_ASYNC_MEMMAN_Free(l_data);
                            l_data = NULL;
                            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
                            l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                        }
                        else
                        {
                            SCHEDULER_DBG_PRINT_I(("re-inserted alarm node %#x",l_currentNode));
                            l_status = HTTP_API_E_OK;
                        }
                        /*
                         * As we have inserted the repeated precise time alarm, we shall reloop the entire list.
                         * Indeed, if this alarm inserted before the next pointer by l_nextNode,
                         * the l_nextNode is not be good.
                         */
                        l_nextNode = SYSTEMUTIL_DLIST_First(sched_hdl->sched_alarm_list);
                    }
                    /* if not persistent => destroy the node */
                    else
                    {
                        prvHTTP_ASYNC_MEMMAN_Free(l_data);
                        l_data = NULL;

                        SCHEDULER_DBG_PRINT_I(("Destroying alarm %#x", l_currentNode));
                        l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
                        if(l_status != SYSTEMUTIL_STATUS_OK)
                        {
                            SCHEDULER_DBG_PRINT_W(("Can't destroy alarm node %#x, failed with %#x", l_currentNode, l_status));
                            l_status = HTTP_API_E_INTERNAL_ERROR;
                        }
                        else
                        {
                            SCHEDULER_DBG_PRINT_I(("Correctly destroyed alarm"));
                            l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                            l_status = HTTP_API_E_OK;
                        }
                    }
                    /* reset the global value */
                    g_stored_alarm_to_be_destroyed = false;
                    g_stored_alarm_id = NULL;
                }
            }
            else
            {
                /* MISRA */
            }
        l_currentNode = l_nextNode;
    }
    while( (l_currentNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (l_flag == 0));

    error:
    SCHEDULER_DBG_RETURN(("http_scheduler_process_and_remove_alarm_nodes"),l_status);
}

#ifdef SET_TIME_IN_KERNEL
static void http_scheduler_get_timeval (struct timeval *tvnow)
{
    struct timespec tsnow;
    if(0 == clock_gettime(CLOCK_MONOTONIC, &tsnow))
    {
        tvnow->tv_sec = tsnow.tv_sec;
        tvnow->tv_usec = tsnow.tv_nsec / 1000;
    }
    else
    {
        tvnow->tv_sec = (long)time(NULL);
        tvnow->tv_usec = 0;
    }
}
#endif
#endif


/**********************************************************************/
/************* Future APIs *******************************************/

/* extern API was developped to access commands (add/del) of the scheduler via itc messages */

#if 0
/*
 *  global method that creates an itc message to add a timeout in the scheduler
 */
SYSTEM_STATUS http_scheduler_extern_add_timeout(http_thread_t *my_thr,
                                                http_scheduler_timeout_cb timeout_callback,
                                                int32_t timeout_in_msec,
                                                void * userctx)
{
    struct timeval time_to_register, timeout;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    http_itc_msg_t l_msg;

    SCHEDULER_DBG_ENTER(("http_scheduler_extern_add_timeout"));

    /* check for input parameters */
    if((my_thr == NULL) || (timeout_callback == NULL) || (timeout_in_msec <= 0))
    {
        SCHEDULER_DBG_PRINT_E(("input parameter is NULL."));
        return HTTP_API_E_INTERNAL_ERROR;
    }

    timeout = http_scheduler_milliseconds_to_timeval(timeout_in_msec);

    gettimeofday(&time_to_register, NULL);
    time_to_register.tv_sec += timeout.tv_sec;
    time_to_register.tv_usec += timeout.tv_usec;

    /* configure the itc message */

    l_msg.type = ITC_TIMEOUT_ADD;
    memcpy(l_msg.data.timeout.expiration_date, time_to_register, sizeof(struct timeval));
    l_msg.data.timeout.timeout_callback = timeout_callback;
    l_msg.data.timeout.userctx = userctx;

    l_status = http_thread_send( my_thr, &l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        l_status = HTTP_API_E_OK;
        SCHEDULER_DBG_PRINT_I(("sent itc message correctly "));
    }
    else
    {
        SCHEDULER_DBG_PRINT_E(("failed to send itc message with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
    }
    SCHEDULER_DBG_RETURN(("http_scheduler_extern_add_timeout"),l_status);
    return l_status;
}
#endif

#if 0
/*
 *  creates an itc message to delete a timeout in the scheduler
 */
SYSTEM_STATUS http_scheduler_extern_del_timeout(http_thread_t *my_thr,
                                                http_scheduler_timeout_id id)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_itc_msg_t l_msg;

    DBG_ENTER("http_scheduler_extern_del_timeout");

    /* check for input parameters */
    if((my_thr == NULL) || (id == NULL))
    {
        DBG_PRINT_E(("input parameter is NULL."));
        return HTTP_API_E_INTERNAL_ERROR;
    }

    /* configure the itc message */

    l_msg.type = ITC_TIMEOUT_DEL;

    l_msg.data.timeout.id = id;


    l_status = http_thread_send( my_thr, &l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        l_status = HTTP_API_E_OK;
        SCHEDULER_DBG_PRINT_I(("sent itc message correctly "));
    }
    else
    {
        SCHEDULER_DBG_PRINT_E(("failed to send itc message with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
    }
    SCHEDULER_DBG_RETURN(("http_scheduler_extern_del_timeout"),l_status);
    return l_status;
}
#endif

#if 0
/*
 *  global method that creates an itc message to add a file descriptor in the scheduler
 */
SYSTEM_STATUS http_scheduler_extern_add_fd(http_thread_t *my_thr,
                                           http_scheduler_fd_to_monitor_cb action_callback,
                                           int32_t fd,
                                           void * userctx)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    http_itc_msg_t l_msg;

    SCHEDULER_DBG_ENTER(("http_scheduler_extern_add_fd"));

    /* check for input parameters */
    if((my_thr == NULL) || (action_callback == NULL) || (fd <= 0))
    {
        SCHEDULER_DBG_PRINT_E(("input parameter is NULL."));
        return HTTP_API_E_INTERNAL_ERROR;
    }

    /* configure the itc message */

    l_msg.type = ITC_FD_TO_MONITOR_ADD;
    l_msg.data.fd_to_monitor.fd = fd;
    l_msg.data.fd_to_monitor.action_callback = action_callback;
    l_msg.data.fd_to_monitor.userctx = userctx;


    l_status = http_thread_send( my_thr, &l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        l_status = HTTP_API_E_OK;
        SCHEDULER_DBG_PRINT_I(("sent itc message correctly "));
    }
    else
    {
        SCHEDULER_DBG_PRINT_E(("failed to send itc message with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
    }
    SCHEDULER_DBG_RETURN(("http_scheduler_extern_add_fd"),l_status);
    return l_status;
}
#endif

#if 0
/*
 *  global method that creates an itc message to remove a file descriptor in the scheduler
 */
SYSTEM_STATUS http_scheduler_extern_del_fd(http_thread_t *my_thr,
                                           int32_t fd)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    http_itc_msg_t l_msg;

    SCHEDULER_DBG_ENTER(("http_scheduler_extern_del_fd"));

    /* check for input parameters */
    if((my_thr == NULL) || (fd <= 0))
    {
        SCHEDULER_DBG_PRINT_E(("input parameter is NULL."));
        return HTTP_API_E_INTERNAL_ERROR;
    }

    /* configure the itc message */

    l_msg.type = ITC_FD_TO_MONITOR_DEL;
    l_msg.data.fd_to_monitor.fd = fd;
    l_msg.data.fd_to_monitor.action_callback = NULL;
    l_msg.data.fd_to_monitor.userctx = NULL;


    l_status = http_thread_send( my_thr, &l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        l_status = HTTP_API_E_OK;
        SCHEDULER_DBG_PRINT_I(("sent itc message correctly "));
    }
    else
    {
        SCHEDULER_DBG_PRINT_E(("failed to send itc message with %#x",l_status));
        l_status = HTTP_API_E_INTERNAL_ERROR;
    }
    SCHEDULER_DBG_RETURN(("http_scheduler_extern_del_fd"),l_status);
    return l_status;
}
#endif
