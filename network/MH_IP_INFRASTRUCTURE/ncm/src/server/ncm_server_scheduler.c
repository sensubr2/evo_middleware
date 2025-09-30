/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */
#include <stdlib.h>

#include <errno.h>

#include <systemitc_api.h>

#include <ncm_server_scheduler.h>
#include <ncm_log.h>
#include <ncm_server_itc.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_SERVER_SCHEDULER_TIME_WINDOW_MS                 50
#define NCM_SERVER_SCHEDULER_SLEEPING_TIME_IF_NOTHING_MS    1000
#define NCM_SERVER_SCHEDULER_STRERROR_R_BUFFER_SIZE         64U


/***************************************************************************
 *          Macros
 ***************************************************************************/

#ifdef NCM_DEBUG
#define NCM_SCHEDULER_LOG_INFO( log )   NCM_LOG_INFO( log )
#else
#define NCM_SCHEDULER_LOG_INFO( log )
#endif


/***************************************************************************
 *          Static variables
 ***************************************************************************/

/* alarm id that will be called inside the client callback */
ncm_server_scheduler_alarm_id g_stored_alarm_id = NULL;

/* flag to mark if recursive alarm needs to be destroyed */
bool g_stored_alarm_to_be_destroyed = false;

typedef struct ncm_server_scheduler_fds
{
    int *fd_list;
    size_t fd_list_length;
}ncm_server_scheduler_fds_t;


/***************************************************************************
 *          Internal functions to handle ALARMS
 ***************************************************************************/

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

static struct timeval ncm_server_scheduler_milliseconds_to_timeval(int timer_in_msec);

static int32_t ncm_server_scheduler_timeval_to_milliseconds(struct timeval timer);

static int32_t ncm_server_scheduler_check_hot_alarms(int32_t ref_msec_time, const ncm_scheduler_alarm_t * data_to_check, int32_t msec_time_window);

/* static function to sort alarm links by expiration date */
static int32_t ncm_server_scheduler_compare_with_exp_date_cb(const void *dataLeft, const void *dataRight);

static int32_t ncm_server_scheduler_compare_with_given_alarm_id_cb(const void *list, const void *givenId);

/* Computes the next timeout value to be passed to a poll() call according to the pending timeout dates */
static SYSTEM_STATUS ncm_server_scheduler_compute_alarms(ncm_scheduler_handle_t *sched_hdl, int *msec_timeout);

/* intern function to integrate newly added alarms */
static SYSTEM_STATUS ncm_server_scheduler_refresh_alarms(const SYSTEMUTIL_DLIST_List_t *alarm_list);

/* intern function to process timeouts */
static SYSTEM_STATUS ncm_server_scheduler_process_and_remove_alarm_nodes( ncm_scheduler_handle_t * sched_hdl);

#ifndef DIAG_RELEASE
/* intern function to display all alarms node in the list */
static SYSTEM_STATUS ncm_server_scheduler_display_alarm(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * alarm_to_display,
        void                  * user_ctx);
#endif /* !DIAG_RELEASE */
#endif

/***************************************************************************
 *          Internal functions to handle FILE DESCRIPTORS
 ***************************************************************************/


static void ncm_scheduler_free_fd_to_monitor(ncm_scheduler_fd_to_monitor_t **elem_to_remove);


/* internal functions to add/delete a fd or group of fd in the DLIST */
static SYSTEM_STATUS ncm_scheduler_add_fds_node(ncm_scheduler_handle_t *sched_hdl, int *fd_list, size_t fd_list_length,
                                               ncm_scheduler_fd_to_monitor_cb action_callback, ncm_server_scheduler_group_of_fd_id  *group_id, void * userctx);

static SYSTEM_STATUS ncm_scheduler_del_fds_node(ncm_scheduler_handle_t *sched_hdl, int *fd_list, size_t fd_list_length);

#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD
/* internal callback to retrieve a node in the DLIST following the given group ID */
static int32_t ncm_server_scheduler_compare_with_given_group_of_fd_id_cb(const void *list, const void *givenId);

/* static function to point on the groups that were processed in order to reset them */
static SYSTEM_STATUS ncm_server_scheduler_reset_groups_of_fd(SYSTEMUTIL_DLIST_List_t fd_to_monitor_list);

#endif

/* internal callback to retrieve a node in the DLIST following the given file descriptor(s) */
static int32_t ncm_server_scheduler_compare_with_given_fds_cb(const void *list, const void *givenFds);


static uint32_t ncm_retrieve_nb_fd_to_check(const struct pollfd *ptFD);


/* internal functions to add/delete te internal itc */
static SYSTEM_STATUS ncm_server_scheduler_intern_add_itc_node(ncm_scheduler_handle_t *sched_hdl,
                                                             int fd,
                                                             ncm_scheduler_fd_to_monitor_cb action_callback,
                                                             void * userctx);

static SYSTEM_STATUS ncm_server_scheduler_intern_delete_itc_node(SYSTEMUTIL_DLIST_List_t fd_to_monitor_list);



/* callback to process intern itc messages */
static void ncm_server_scheduler_process_intern_itc_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd);

/* internal tool function to retrieve the data from the fd */
static ncm_scheduler_fd_to_monitor_t * ncm_server_scheduler_intern_get_data_node_from_fd(ncm_scheduler_handle_t *sched_hdl, ncm_server_scheduler_fds_t *fd_field);

/* global counter of fds to check */
int gNbActiveFdInPoll = 0;


#ifndef DIAG_RELEASE
static SYSTEM_STATUS ncm_server_scheduler_display_fd(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * fd_to_display,
        void                  * user_ctx)
{
    ncm_scheduler_fd_to_monitor_t *l_fd_to_display = (ncm_scheduler_fd_to_monitor_t *)fd_to_display;
    uint32_t    l_i = 0U;

    DIAG_DECLARE_FUNCTION("ncm_server_scheduler_display_fd");
    NCM_SCHEDULER_LOG_INFO(("FD fd_list_length: %d", l_fd_to_display->fd_list_length));
    for(l_i = 0U; l_i < l_fd_to_display->fd_list_length; l_i++)
    {
        NCM_SCHEDULER_LOG_INFO(("FD fd: %i", l_fd_to_display->fd_list[l_i]));
    }
    NCM_SCHEDULER_LOG_INFO(("FD action_callback: %#x", l_fd_to_display->action_callback));
#ifdef NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD
    NCM_SCHEDULER_LOG_INFO(("FD group_id: %#x", l_fd_to_display->group_id));
    NCM_SCHEDULER_LOG_INFO(("FD cb_is_called: %d", l_fd_to_display->cb_is_called));
#endif /* NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD */
    NCM_SCHEDULER_LOG_INFO(("FD userctx: %#x", l_fd_to_display->userctx));

    NCM_COMMON_UNUSED_PARAM(user_ctx); /* MISRA */

    return NCM_STATUS_OK;
}
#endif /* !DIAG_RELEASE */

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

/*
 *  Computes the next timeout value to be passed to a poll() call according to the pending timeout dates
 *  if there is a
 *  returns -1 if no timeout programmed, 0 if first timeout expired and a struct timeval for expiration
 */
static SYSTEM_STATUS ncm_server_scheduler_compute_alarms(ncm_scheduler_handle_t *sched_hdl, int *msec_timeout)
{

    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_alarm_t *l_data = NULL;
    ncm_scheduler_alarm_cb l_alarm_cb;
    SYSTEMUTIL_DLIST_ListNode_t l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t l_nextNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    struct timeval t_now;
    int32_t l_flag = 0;
    int32_t l_msec_timeout = -1, l_msec_tnow = 0;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_compute_alarms");

    if( (msec_timeout == NULL) || (sched_hdl == NULL) || (sched_hdl->sched_alarm_list == NULL))
    {
        NCM_LOG_WARN(("Link infos are empty ! "));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }


    l_status = ncm_server_scheduler_refresh_alarms(&sched_hdl->sched_alarm_list);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't refresh alarm list, failed with %#x",l_status));
        goto error;
    }

    l_currentNode = SYSTEMUTIL_DLIST_First(sched_hdl->sched_alarm_list);
    if(l_currentNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_SCHEDULER_LOG_INFO(("No alarm registered in the scheduler !"));
        l_status = NCM_STATUS_OK;
        goto error;
    }

    (void)gettimeofday(&t_now, NULL);
    l_msec_tnow = ncm_server_scheduler_timeval_to_milliseconds(t_now);

    do
    {
        l_nextNode = SYSTEMUTIL_DLIST_Next(sched_hdl->sched_alarm_list, l_currentNode);

        l_data = (ncm_scheduler_alarm_t *)SYSTEMUTIL_DLIST_NodeGet(l_currentNode);
        if(l_data == NULL)
        {
            NCM_LOG_WARN(("Alarm %#x cannot be accessed.", l_currentNode));
            l_status = NCM_STATUS_FAILURE;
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
             * between t_now and t_now + NCM_SERVER_SCHEDULER_TIME_WINDOW_MS
             */
            l_flag = ncm_server_scheduler_check_hot_alarms(l_msec_tnow, l_data, sched_hdl->windows_time_ms);
            if(l_flag == 0)
            {
                if((l_data->option_flags & NCM_SCHEDULER_ALARM_FLAG_PRECISE_TIME) == NCM_SCHEDULER_ALARM_FLAG_PRECISE_TIME)
                {
                    /* As it is a precise time alarm, we should launch it now. */

                    /* protect from alarm_cb that would del the current alarm */
                    l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list, l_currentNode);
                    if(l_status != SYSTEMUTIL_STATUS_OK)
                    {
                        NCM_LOG_WARN(("can't remove alarm node %#x, failed with %#x", l_currentNode, l_status));
                        /* ADE :voir ce que l'on fait dans ce cas ! */
                    }

                    /* store locally the id of the alarm to call */
                    g_stored_alarm_id = l_data->id;

                    /* call the callback of precise time alarms */

                    l_alarm_cb  = l_data->alarm_callback;
                    NCM_SCHEDULER_LOG_INFO(("calling alarm CB of precise time node %#x", l_currentNode));
                    l_alarm_cb(sched_hdl, l_data->userctx, l_data->id);

                    /* if persistent alarm that does not need to be deleted, reschedule in the alarm list */
                    if( ((l_data->option_flags & NCM_SCHEDULER_ALARM_FLAG_REPEATED) == NCM_SCHEDULER_ALARM_FLAG_REPEATED) && (g_stored_alarm_to_be_destroyed == false) )
                    {
                        struct timeval ll_timeout = ncm_server_scheduler_milliseconds_to_timeval(l_data->msec_timeout);

                        l_data->expiration_date.tv_sec = t_now.tv_sec + ll_timeout.tv_sec;
                        l_data->expiration_date.tv_usec = t_now.tv_usec + ll_timeout.tv_usec;
                        if(l_data->expiration_date.tv_usec > 1000000)
                        {
                            l_data->expiration_date.tv_sec += 1;
                            l_data->expiration_date.tv_usec -= 1000000;
                        }

                        /* before re-inserting, change isNew variable to true */
                        l_data->isNew = true;

                        l_status = SYSTEMUTIL_DLIST_InsertSorted(sched_hdl->sched_alarm_list, l_currentNode, ncm_server_scheduler_compare_with_exp_date_cb);
                        if (SYSTEMUTIL_STATUS_OK != l_status)
                        {
                            NCM_LOG_ERROR(("can't re-insert node %#x within alarm chain! failed with %#x", l_currentNode, l_status));
                            l_status = NCM_STATUS_FAILURE;
                            NCM_LOG_WARN(("destroy alarm node %#x",l_currentNode));
                            ncm_server_free(&l_data,"ncm_scheduler_alarm_t");
                            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
                            l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                        }
                        else
                        {
                            NCM_SCHEDULER_LOG_INFO(("re-inserted repeated alarm node %#x", l_currentNode));
                            l_status = NCM_STATUS_OK;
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
                    /* if not persistent OR needs to be deleted => destroy the node */
                    else
                    {  
		        ncm_server_free(&l_data,"ncm_scheduler_alarm_t");

                        NCM_SCHEDULER_LOG_INFO(("Destroying alarm %#x", l_currentNode));
                        l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
                        if(SYSTEMUTIL_STATUS_OK != l_status)
                        {
                            NCM_LOG_WARN(("Can't destroy alarm node %#x, failed with %#x", l_currentNode, l_status));
                            l_status = NCM_STATUS_FAILURE;
                        }
                        else
                        {
                            NCM_SCHEDULER_LOG_INFO(("Correctly destroyed alarm"));
                            l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                            l_status = NCM_STATUS_OK;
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
                    NCM_SCHEDULER_LOG_INFO(("Timeout to be launched in %d milli sec!",l_msec_timeout));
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
                    l_msec_timeout = ncm_server_scheduler_timeval_to_milliseconds(l_data->expiration_date);
                    l_msec_timeout -= l_msec_tnow;
                }
                NCM_SCHEDULER_LOG_INFO(("Timeout to be launched in %d milli sec!",l_msec_timeout));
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
                l_msec_timeout = ncm_server_scheduler_timeval_to_milliseconds(l_data->expiration_date);
                l_msec_timeout -= l_msec_tnow;
            }
            NCM_SCHEDULER_LOG_INFO(("Timeout to be launched in %d milli sec!", l_msec_timeout));
        }

        l_currentNode = l_nextNode;
    }
    while( (l_currentNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (l_flag == 0));

error:
    *msec_timeout = l_msec_timeout;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_scheduler_refresh_alarms(const SYSTEMUTIL_DLIST_List_t *alarm_list)
{
    SYSTEMUTIL_DLIST_ListNode_t l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    ncm_scheduler_alarm_t *l_data = NULL;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ncm_server_scheduler_refresh_alarms");

    l_currentNode = SYSTEMUTIL_DLIST_First(*alarm_list);
    if(l_currentNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        return NCM_STATUS_OK;
    }

    /* go threw the list and update the newly added alarms */
    while(l_currentNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        l_data = (ncm_scheduler_alarm_t *)SYSTEMUTIL_DLIST_NodeGet(l_currentNode);
        if(l_data == NULL)
        {
            NCM_LOG_WARN(("Alarm node %#x cannot be access !", l_currentNode));
            l_status = NCM_STATUS_FAILURE;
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

#ifndef DIAG_RELEASE
/* intern function to display all alarms node in the list */
static SYSTEM_STATUS ncm_server_scheduler_display_alarm(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * alarm_to_display,
        void                  * user_ctx)
{
    ncm_scheduler_alarm_t *l_alarm_to_display = (ncm_scheduler_alarm_t *)alarm_to_display;

    DIAG_DECLARE_FUNCTION("ncm_server_scheduler_display_alarm");
    NCM_SCHEDULER_LOG_INFO(("Alarm id: %#x", l_alarm_to_display->id));
    NCM_SCHEDULER_LOG_INFO(("Alarm isNew: %#x", l_alarm_to_display->isNew));
    NCM_SCHEDULER_LOG_INFO(("Alarm msec_timeout: %d", l_alarm_to_display->msec_timeout));
    NCM_SCHEDULER_LOG_INFO(("Alarm expiration_date.tv_sec: %u sec", l_alarm_to_display->expiration_date.tv_sec));
    NCM_SCHEDULER_LOG_INFO(("Alarm expiration_date.tv_usec: %u microsec", l_alarm_to_display->expiration_date.tv_usec));
    NCM_SCHEDULER_LOG_INFO(("Alarm alarm_callback: %#x", l_alarm_to_display->alarm_callback));
    NCM_SCHEDULER_LOG_INFO(("Alarm option_flags: %#x", l_alarm_to_display->option_flags));
    NCM_SCHEDULER_LOG_INFO(("Alarm userctx: %#x", l_alarm_to_display->userctx));

    NCM_COMMON_UNUSED_PARAM(user_ctx); /* MISRA */

    return NCM_STATUS_OK;
}
#endif /* !DIAG_RELEASE */

#endif

SYSTEM_STATUS ncm_server_scheduler_create( const SYSTEMUTIL_CTX_Context *ctx, ncm_scheduler_handle_t **sched_hdl)
{
    ncm_scheduler_handle_t *l_handle = NULL;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_i = 0U;
    bool l_result = true;
    int l_intern_itc_fd = 0;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_create");

    /* check for input parameters */
    if((ctx == NULL) || (sched_hdl == NULL))
    {
        NCM_LOG_ERROR(("An input parameter is NULL."));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }
    l_status = ncm_server_alloc(&l_handle,
                                sizeof(ncm_scheduler_handle_t),
                                "ncm_scheduler_handle_t");
    if(l_status != NCM_STATUS_OK)
    {
        goto error;
    }

    /* fills in with arguments and insert it in the list*/
    l_handle->ctx = *ctx;
    NCM_SCHEDULER_LOG_INFO(("Registered ctx in the scheduler %#x",l_handle->ctx));

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE
    l_handle->windows_time_ms = NCM_SERVER_SCHEDULER_TIME_WINDOW_MS;
#endif

    /* unactive fd */
    for( l_i = 0; l_i < NCM_SCHEDULER_MAX_FD_TO_MONITOR ; l_i++ )
    {
        l_handle->fd_to_check[l_i].fd = -1;
        /* ADE : set the bitmask ? */
    }

    l_status =  ncm_itc_create(&l_handle->itc,NCM_SERVER_MAIN_MemoryPool);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_FATAL(("ncm_itc_create failed with %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Create(&l_handle->fd_to_monitor_list, l_handle->ctx, NCM_SCHEDULER_MAX_FD_TO_MONITOR);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_FATAL(("scheduler DLIST create failed with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    NCM_SCHEDULER_LOG_INFO(("scheduler created fd_to_monitor DList %#x",l_handle->fd_to_monitor_list));

    /* register a node containing intern itc data */
    l_status = ncm_itc_get_read_fd(l_handle->itc, &l_intern_itc_fd);
    if (NCM_STATUS_OK != l_status)
    {
        NCM_LOG_ERROR(("can't retrieve intern itc fd, failed with %#x",l_status));
        goto error;
    }

    l_status = ncm_server_scheduler_intern_add_itc_node(l_handle,l_intern_itc_fd,
                                                        ncm_server_scheduler_process_intern_itc_cb, NULL);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_ERROR(("can't create intern itc handle, failed with %#x",l_status));
        goto error;
    }

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

    l_status = SYSTEMUTIL_DLIST_Create(&l_handle->sched_alarm_list, l_handle->ctx, NCM_SCHEDULER_MAX_ALARM);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_FATAL(("scheduler DLIST create failed with %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }
    NCM_SCHEDULER_LOG_INFO(("scheduler created alarm DList %#x",l_handle->sched_alarm_list));

#endif

    l_handle->initialised = true;
    *sched_hdl = l_handle;
    NCM_SCHEDULER_LOG_INFO(("The sched_hdl %#x has been created.", *sched_hdl));
    l_status = NCM_STATUS_OK;

error:
    if(l_status != NCM_STATUS_OK)
    {
        if(l_handle != NULL)
        {
            if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != l_handle->fd_to_monitor_list)
            {
            (void)SYSTEMUTIL_DLIST_IsEmpty(l_handle->fd_to_monitor_list,&l_result);
            if(l_result == false)
            {
                (void)ncm_server_scheduler_intern_delete_itc_node(l_handle->fd_to_monitor_list);
            }

                (void)SYSTEMUTIL_DLIST_Destroy(l_handle->fd_to_monitor_list);
                l_handle->fd_to_monitor_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE
            if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != l_handle->sched_alarm_list)
            {
                (void)SYSTEMUTIL_DLIST_Destroy(l_handle->sched_alarm_list);
                l_handle->sched_alarm_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
#endif
            if(l_handle->itc != NULL)
            {
	      (void)ncm_itc_destroy( l_handle->itc,NCM_SERVER_MAIN_MemoryPool );
            }
            ncm_server_free(&l_handle,"ncm_scheduler_handle_t");
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_scheduler_intern_delete_itc_node(SYSTEMUTIL_DLIST_List_t fd_to_monitor_list)
{
    SYSTEMUTIL_DLIST_ListNode_t l_intern_itc_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_fd_to_monitor_t *l_data;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_intern_delete_itc_node");

    /* destroy intern itc link */
    l_intern_itc_node = SYSTEMUTIL_DLIST_First(fd_to_monitor_list);
    if(l_intern_itc_node == NULL)
    {
        NCM_LOG_WARN(("Found intern itc node but can't access it !"));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Remove(fd_to_monitor_list, l_intern_itc_node);
    if( l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Removing fd link failed with %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    /* also destroy the containing data */
    l_data = (ncm_scheduler_fd_to_monitor_t *) SYSTEMUTIL_DLIST_NodeGet(l_intern_itc_node);
    ncm_scheduler_free_fd_to_monitor(&l_data);

    l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_intern_itc_node);
    if( l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Removing fd link failed with %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }
    l_intern_itc_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    l_status = NCM_STATUS_OK;

    gNbActiveFdInPoll--;

error:

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_scheduler_destroy(ncm_scheduler_handle_t *sched_hdl)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_scheduler_itc_msg_t   l_sched_itc_msg;
    bool l_is_empty = true;
    SYSTEMUTIL_DLIST_Count_t l_count;
    SYSTEMUTIL_DLIST_ListNode_t l_intern_itc_node;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_destroy");

    if(sched_hdl == NULL)
    {
        NCM_LOG_ERROR(("Invalid input parameter"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    NCM_SCHEDULER_LOG_INFO(("Destroying sched_hdl %#x...", sched_hdl));

    if(sched_hdl->initialised == false)
    {
        NCM_LOG_ERROR(("Session not initialised, can't destroy"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Count(sched_hdl->fd_to_monitor_list, &l_count);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't count fd_to_monitor list,failed with %#x",l_status));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    if(l_count != 1U)
    {
        NCM_LOG_WARN(("Can not destroy scheduler, fd still registered !"));
#ifndef DIAG_RELEASE
        l_status = ncm_server_util_list_process(sched_hdl->fd_to_monitor_list, ncm_server_scheduler_display_fd, NULL);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to display all fd_group nodes: %#x.", l_status));
        }
#endif /* !DIAG_RELEASE */
        l_status = NCM_STATUS_SESSION_BUSY;
        goto error;
    }

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

    l_status = SYSTEMUTIL_DLIST_IsEmpty(sched_hdl->sched_alarm_list, &l_is_empty);
    NCM_COMMON_ASSERT( l_status == SYSTEMUTIL_STATUS_OK );
    if(l_is_empty == false)
    {
        NCM_LOG_WARN(("Can not destroy scheduler, alarm still registered !"));
#ifndef DIAG_RELEASE
        l_status = ncm_server_util_list_process(sched_hdl->sched_alarm_list, ncm_server_scheduler_display_alarm, NULL);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to display all alarm nodes: %#x.", l_status));
        }
#endif /* !DIAG_RELEASE */
        l_status = NCM_STATUS_SESSION_BUSY;
        goto error;
    }
#endif

    memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
    l_sched_itc_msg.type = /*(ncm_itc_msg_type_t)*/ITC_CLOSE_SCHEDULER;

    l_status = ncm_itc_send_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg));
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Failed to send itc message with %#x error status !",l_status));
        goto error;
    }

    /* destroy the scheduler handle*/

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

    l_status = SYSTEMUTIL_DLIST_Destroy(sched_hdl->sched_alarm_list);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_WARN(("Failed to destroy alarm list %#x !",&sched_hdl->sched_alarm_list));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }
    sched_hdl->sched_alarm_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

#endif

    /* destroy intern itc link */
    l_intern_itc_node = SYSTEMUTIL_DLIST_First(sched_hdl->fd_to_monitor_list);
    if(l_intern_itc_node == NULL)
    {
        NCM_LOG_WARN(("Found intern itc node but can't access it !"));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = ncm_server_scheduler_intern_delete_itc_node(sched_hdl->fd_to_monitor_list);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to destroy intern itc node with %#x !", l_status));
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Destroy(sched_hdl->fd_to_monitor_list);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_WARN(("Failed to destroy fd_to_monitor list %#x !",&sched_hdl->fd_to_monitor_list));
    }
    sched_hdl->fd_to_monitor_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    l_status = ncm_itc_destroy(sched_hdl->itc,NCM_SERVER_MAIN_MemoryPool);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to destroy intern itc %#x !",&sched_hdl->itc));
        goto error;
    }
    ncm_server_free(&sched_hdl,"ncm_scheduler_handle_t");

error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*
 * intern function to register the intern itc node when creating a scheduler's session
 */
static SYSTEM_STATUS ncm_server_scheduler_intern_add_itc_node(ncm_scheduler_handle_t *sched_hdl,
                                                             int fd,
                                                             ncm_scheduler_fd_to_monitor_cb action_callback,
                                                             void * userctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_fd_to_monitor_t *l_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_intern_add_itc_node");

    /* test the entry values */
    if((sched_hdl == NULL) || (action_callback == NULL) || (fd < 0))
    {
        NCM_LOG_ERROR(("Bad parameters in file descriptor adding callback"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    /* append a new node in the chain */
    l_status = ncm_server_alloc(&l_data,
                                sizeof(ncm_scheduler_fd_to_monitor_t),
                                "scheduler fd to monitor");    
    if (l_status != NCM_STATUS_OK)
    {
        goto error;
    }

    memset(l_data, 0, sizeof(*l_data));
    l_status = ncm_server_alloc(&l_data->fd_list,
				sizeof(int),
                                "fd list entry");
    if (l_status != NCM_STATUS_OK)
    {
        goto error;
    }

    *l_data->fd_list = fd;
    l_data->fd_list_length = 1U;
    l_data->action_callback = action_callback;
    l_data->userctx = userctx;

    l_status = SYSTEMUTIL_DLIST_NodeCreate( &l_newNode, sched_hdl->ctx, (void *)l_data);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't allocate memory for fd node, returned %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Append(sched_hdl->fd_to_monitor_list, l_newNode);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't append a fd in the scheduler list of fd to monitor, returned %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    /* add the file descriptor in the list of fd_to_monitor */
    sched_hdl->fd_to_check[0U].fd = fd;
    sched_hdl->fd_to_check[0U].events = POLLPRI|POLLIN|POLLNVAL|POLLERR|POLLHUP;
    NCM_SCHEDULER_LOG_INFO(("Added the fd (%i) node in the scheduler %#x", sched_hdl->fd_to_check[0U].fd, l_newNode));

    l_status = NCM_STATUS_OK;

    gNbActiveFdInPoll++;

error:
    if(l_status != NCM_STATUS_OK)
    {
        if(l_newNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy (l_newNode);
            l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }

	ncm_scheduler_free_fd_to_monitor(&l_data);

    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

/*
 * API function to add an alarm node in the scheduler. after adding the link, it sends an itc message
 * to update the scheduler
 */
SYSTEM_STATUS ncm_server_scheduler_add_alarm(const ncm_scheduler_handle_t *sched_hdl,
                                             int msec_timeout,
                                             ncm_scheduler_alarm_cb alarm_callback,
                                             uint32_t option_flags,
                                             void * userctx,
                                             ncm_server_scheduler_alarm_id * id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_result = true;
    ncm_scheduler_alarm_t *l_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    struct timeval l_expiration_date, l_time_now;
    ncm_server_scheduler_itc_msg_t   l_sched_itc_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_add_alarm");

    /* test the entry values */
    if((sched_hdl == NULL) || (alarm_callback == NULL) || (msec_timeout < 0))
    {
        NCM_LOG_ERROR(("Bad parameters when registering alarm"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        NCM_LOG_WARN(("Scheduler not yet initialised "));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    /* check if DLIST is full */
    l_status = SYSTEMUTIL_DLIST_IsFull(sched_hdl->sched_alarm_list, &l_result);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't access alarm list info, failed with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    if(l_result == true)
    {
        NCM_LOG_WARN(("Can't add another timeout in the scheduler, list is full!"));
        l_status = NCM_STATUS_OVERFLOW;
        goto error;
    }

    /* otherwise, add a timeout-sorted node */
    l_status = ncm_server_alloc(&l_data,
                                sizeof(ncm_scheduler_alarm_t),
                                "ncm_scheduler_alarm_t");
    if(l_status != NCM_STATUS_OK)
    {
        goto error;
    }

    memset(l_data, 0, sizeof(*l_data));

    /* transform the msec_timeout to have the first expiration date */
    (void)gettimeofday(&l_time_now, NULL);
    l_expiration_date = ncm_server_scheduler_milliseconds_to_timeval(msec_timeout);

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
    l_data->id = (ncm_server_scheduler_alarm_id)&l_data->id;
              l_data->isNew = true;

    l_status = SYSTEMUTIL_DLIST_NodeCreate( &l_newNode, sched_hdl->ctx, (void *)l_data);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't create a node! failed with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_InsertSorted(sched_hdl->sched_alarm_list, l_newNode, ncm_server_scheduler_compare_with_exp_date_cb);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't add a node within alarm chain! Failed with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    NCM_SCHEDULER_LOG_INFO(("Added a new alarm node at %#x for sched_hdl %#x:",l_newNode, sched_hdl));
#ifndef DIAG_RELEASE
    ncm_server_scheduler_display_alarm(sched_hdl->sched_alarm_list, (void *)l_data, NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to display the added alarm (node: %#x alarm Id: %#x): %#x", l_newNode, l_data->id, l_status));
    }
#endif /* !DIAG_RELEASE */

    /* fills in mew itc message to update the scheduler */
    memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
    l_sched_itc_msg.type = /*(ncm_itc_msg_type_t)*/ITC_UPDATE_SCHEDULER;

    l_status = ncm_itc_send_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg));
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't send itc message. failed with %#x",l_status));
        goto error;
    }

    *id = l_data->id;
    NCM_SCHEDULER_LOG_INFO(("The retrieved alarm Id is %#x", *id));

error:
    if(l_status != NCM_STATUS_OK)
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
	    ncm_server_free(&l_data," ncm_scheduler_alarm_t");
        }
        *id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#endif

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

/*SYSTEMUTIL_DLIST node data comparison function type.

Parameters:
    [in]     dataLeft     left argument.
    [in]     dataRight     right argument.
Return values:
        integer     less than 0 if dataLeft is less that dataRight.
        integer     equal to 0 if dataLeft is equal to dataRight.
        integer     greater than 0 if dataLeft is greater that dataRight. */
static int32_t ncm_server_scheduler_compare_with_exp_date_cb(const void *dataLeft, const void *dataRight)
{
    int32_t l_ret = 1;
    struct timeval left_exp_date = ((ncm_scheduler_alarm_t *) dataLeft)->expiration_date;
    struct timeval right_exp_date = ((ncm_scheduler_alarm_t *) dataRight)->expiration_date;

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
#endif


#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

SYSTEM_STATUS ncm_server_scheduler_reschedule_alarm(const ncm_scheduler_handle_t *sched_hdl,
                                                    int msec_timeout,
                                                    const ncm_server_scheduler_alarm_id id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_scheduler_itc_msg_t l_sched_itc_msg;
    SYSTEMUTIL_DLIST_ListNode_t l_nodeToReSort = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    ncm_scheduler_alarm_t *l_data = NULL;
    struct timeval l_expiration_date, l_time_now;
    bool l_result = true;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_reschedule_alarm");

    /* test the entry values */
    if((sched_hdl == NULL) || (id == NCM_SERVER_SCHEDULER_INVALID_ALARM_ID) || (msec_timeout < 0))
    {
        NCM_LOG_ERROR(("Bad parameters when registering alarm !"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        NCM_LOG_WARN(("Scheduler not yet initialised!"));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_nodeToReSort = SYSTEMUTIL_DLIST_Find(sched_hdl->sched_alarm_list,(void *)&id, ncm_server_scheduler_compare_with_given_alarm_id_cb );
    if(l_nodeToReSort == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("Requested alarm not registered in the scheduler!"));
        l_status = NCM_STATUS_NO_EXIST;
        goto error;
    }

    /* retrieve containing l_data */
    l_data = (ncm_scheduler_alarm_t *) SYSTEMUTIL_DLIST_NodeGet(l_nodeToReSort);
    if(l_data == NULL)
    {
        NCM_LOG_ERROR(("Can't get data from alarm node %#x",l_nodeToReSort));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list,l_nodeToReSort);
    if(l_status != SYSTEMUTIL_STATUS_OK )
    {
        NCM_LOG_ERROR(("Can't remove alarm node %#x from alarm list %#x",l_nodeToReSort,sched_hdl->sched_alarm_list));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }
    NCM_SCHEDULER_LOG_INFO(("Extracted alarm node %#x correctly from alarm list %#x",l_nodeToReSort,sched_hdl->sched_alarm_list));

    /* transform the msec_timeout to have the first expiration date */
    (void)gettimeofday(&l_time_now, NULL);
    l_expiration_date = ncm_server_scheduler_milliseconds_to_timeval(msec_timeout);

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

    /* before re-inserting, change isNew variable to true */
    l_data->isNew = true;

    l_status = SYSTEMUTIL_DLIST_InsertSorted(sched_hdl->sched_alarm_list, l_nodeToReSort, ncm_server_scheduler_compare_with_exp_date_cb);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't re-insert node %#x within alarm chain! failed with %#x",l_nodeToReSort,l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    NCM_LOG_INFO(("Re-inserted alarm node %#x for sched_hdl %#x.",l_nodeToReSort, sched_hdl));

    /* fills in mew itc message to update the scheduler */
    memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
    l_sched_itc_msg.type = /*(ncm_itc_msg_type_t)*/ITC_UPDATE_SCHEDULER;

    l_status = ncm_itc_send_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg));
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't send itc message! failed with %#x",l_status));
        goto error;
    }

error:
    if (NCM_STATUS_OK != l_status)
    {
        NCM_LOG_WARN(("Can't reschedule -> destroy alarm node %#x !",l_nodeToReSort));

        (void)SYSTEMUTIL_DLIST_Contains(sched_hdl->sched_alarm_list,l_nodeToReSort,&l_result);
        if (l_result == true)
        {
            (void)SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list,l_nodeToReSort);
        }
        if (l_nodeToReSort != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_nodeToReSort);
            l_nodeToReSort = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }
        if (NULL != l_data)
        {
	    ncm_server_free(&l_data,"ncm_scheduler_alarm_t");
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#endif


#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

/*
 * API function to delete an alarm node in the scheduler. after deleting the link, it sends an itc message
 * to update the scheduler
 */
SYSTEM_STATUS ncm_server_scheduler_del_alarm(const ncm_scheduler_handle_t *sched_hdl,
                                             ncm_server_scheduler_alarm_id id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    ncm_scheduler_alarm_t *l_data = NULL;
    ncm_server_scheduler_itc_msg_t   l_sched_itc_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_del_alarm");

    /* test the entry values */
    if((id == NCM_SERVER_SCHEDULER_INVALID_ALARM_ID) || (sched_hdl == NULL))
    {
        NCM_LOG_ERROR(("Bad parameters in timeout deleting callback"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        NCM_LOG_WARN(("Scheduler not yet initialised!"));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    if(id == g_stored_alarm_id)
    {
        /* node might be called in the client callback (temporarily removed from the list)
         * so it will be deleted after calling the callback
         */
        NCM_SCHEDULER_LOG_INFO(("Will remove alarm Id %#x after callback", id));
        g_stored_alarm_to_be_destroyed = true;
        goto error;
    }

    /* retrieve proper node following intern id*/
    l_nodeToDestroy = SYSTEMUTIL_DLIST_Find(sched_hdl->sched_alarm_list,(void *)&id, ncm_server_scheduler_compare_with_given_alarm_id_cb );
    if(l_nodeToDestroy == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("Can't find node that needs to be deleted !!"));
        l_status = NCM_STATUS_NO_EXIST;
        goto error;
    }
    NCM_SCHEDULER_LOG_INFO(("Start deleting the alarm (node: %#x Alarm Id: %#x)", l_nodeToDestroy, id));
    l_data = (ncm_scheduler_alarm_t *) SYSTEMUTIL_DLIST_NodeGet(l_nodeToDestroy);
    if(l_data == NULL)
    {
        NCM_LOG_ERROR(("Can't access data of node to destroy %#x",l_nodeToDestroy));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

#ifndef DIAG_RELEASE
    ncm_server_scheduler_display_alarm(sched_hdl->sched_alarm_list, (void *)l_data, NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to display the added alarm (node: %#x alarm Id: %#x): %#x", l_nodeToDestroy, id, l_status));
    }
#endif /* !DIAG_RELEASE */

    l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list,l_nodeToDestroy);
    if(l_status != SYSTEMUTIL_STATUS_OK )
    {
        NCM_LOG_ERROR(("Can't remove alarm node %#x",l_nodeToDestroy));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }
    NCM_SCHEDULER_LOG_INFO(("Removed alarm node %#x",l_nodeToDestroy));

    /* destroy the containing data */
    ncm_server_free(&l_data,"ncm_scheduler_alarm_t");

    l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_nodeToDestroy);
    if( l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Destroyed alarm node failed with %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }
    l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    /* fills in mew itc message to update the scheduler */
    memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
    l_sched_itc_msg.type = /*(ncm_itc_msg_type_t)*/ITC_UPDATE_SCHEDULER;

    l_status = ncm_itc_send_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg));
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't send itc message! failed with %#x", l_status));
        goto error;
    }

error:

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#endif

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

static int32_t ncm_server_scheduler_compare_with_given_alarm_id_cb(const void *node, const void *givenId)
{
    int32_t l_ret = -1;
    ncm_scheduler_alarm_t *l_alarm_data = (ncm_scheduler_alarm_t *) node;
    ncm_server_scheduler_alarm_id *l_alarm_id = (ncm_server_scheduler_alarm_id *)givenId;

    DIAG_DECLARE_FUNCTION("ncm_server_scheduler_compare_with_given_alarm_id_cb");

    if ((l_alarm_data != NULL) && (l_alarm_id != NULL))
    {
        if(l_alarm_data->id == *l_alarm_id)
        {
            NCM_SCHEDULER_LOG_INFO(("Found the alarm node that will be deleted!"));
            l_ret = 0;
        }
    }
    return l_ret;
}

#endif

/*!
 * @brief freeing and zero of data associated to fd list to monitor  
 *
 *
 * @param[in]  elem_to_remove     reference to pointer to the element to free 
 *                                and set to zero 
 *
 * @retval NONE
 *
 */

static void ncm_scheduler_free_fd_to_monitor(ncm_scheduler_fd_to_monitor_t **elem_to_remove)
{
    NCM_LOG_FN_ENTRY("ncm_scheduler_free_fd_to_monitor");

    /*NCM_COMMON_ASSERT( elem_to_remove == NULL);*/
    
    if (*elem_to_remove != NULL)
    {
      if (NULL != (*elem_to_remove)->fd_list)
        {
            ncm_server_free(&(*elem_to_remove)->fd_list, 
                            "fd list entry");
        }
        else
        {
            NCM_LOG_WARN(("Risk of memory leak on fd list entry"));
  
        }

        ncm_server_free(elem_to_remove,
                        "fd to monitor");
    }
    else
    {
        NCM_LOG_WARN(("Risk of memory leak on fd to monitor"));
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}


static SYSTEM_STATUS ncm_scheduler_add_fds_node(ncm_scheduler_handle_t *sched_hdl,
        int *fd_list,
        size_t fd_list_length,
        ncm_scheduler_fd_to_monitor_cb action_callback,
        ncm_server_scheduler_group_of_fd_id  *group_id,
        void * userctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_scheduler_fds_t l_fds_node;
    uint32_t l_i = 0U, l_j = 0U;
    bool l_result = true;
    ncm_scheduler_fd_to_monitor_t *l_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t l_registeredNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_scheduler_add_fds_node");

    /* check if DLIST is full */
    l_status = SYSTEMUTIL_DLIST_IsFull(sched_hdl->fd_to_monitor_list, &l_result);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't access alarm list info, failed with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    if(l_result == true)
    {
        NCM_LOG_WARN(("Can't add another file descriptor in the scheduler, list is full!"));
        l_status = NCM_STATUS_OVERFLOW;
        goto error;
    }

    l_fds_node.fd_list = fd_list;
    l_fds_node.fd_list_length = fd_list_length;

    /* check if fd is not already used */
    l_registeredNode = SYSTEMUTIL_DLIST_Find(sched_hdl->fd_to_monitor_list,(void *)&l_fds_node, ncm_server_scheduler_compare_with_given_fds_cb);
    if(l_registeredNode != NULL)
    {
        NCM_LOG_WARN(("A fd is already registered in another node %#x, can't register another time!", l_registeredNode));
        l_status = NCM_STATUS_ALREADY_DEFINED;
        goto error;
    }

    /* append a new node in the chain */
    l_status = ncm_server_alloc(&l_data,
                                sizeof(ncm_scheduler_fd_to_monitor_t),
                                "scheduler fd to monitor");

    if(l_status != NCM_STATUS_OK)
    {
        goto error;
    }


    l_status = ncm_server_alloc(&l_data->fd_list,
				sizeof(int) * fd_list_length,
                                "fd list entry");

    if (l_status != NCM_STATUS_OK)
    {
        goto error;
    }

    memcpy(l_data->fd_list, fd_list, fd_list_length * sizeof(int));

    l_data->fd_list_length = fd_list_length;
    l_data->action_callback = action_callback;
    l_data->userctx = userctx;


#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD
    if(NULL != group_id)
    {
        l_data->group_id = (ncm_server_scheduler_group_of_fd_id *) &l_data->group_id;
    }
#endif

    l_status = SYSTEMUTIL_DLIST_NodeCreate( &l_newNode, sched_hdl->ctx, (void *)l_data);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't allocate memory for fd node, returned %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }
    NCM_SCHEDULER_LOG_INFO(("The following fds group node %#x has been created:", l_newNode));
#ifndef DIAG_RELEASE
    l_status = ncm_server_scheduler_display_fd(sched_hdl->fd_to_monitor_list, l_newNode, (void *)l_data);
    if (NCM_STATUS_OK != l_status)
    {
        NCM_LOG_ERROR(("Failed to display the fds group node: %#x", l_status));
    }
#endif

    l_status = SYSTEMUTIL_DLIST_Append(sched_hdl->fd_to_monitor_list, l_newNode);
    if (l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't append a fd in the scheduler list of fd to monitor, returned %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    if( (gNbActiveFdInPoll + fd_list_length) == NCM_SCHEDULER_MAX_FD_TO_MONITOR)
    {
        NCM_LOG_ERROR(("Linked list not full but tab full, critic error !!"));
        l_status = NCM_STATUS_OVERFLOW;
        goto error;
    }

    for (l_j = 0U; l_j < fd_list_length; l_j++)
    {
        l_i = 0U;

        /* add the file descriptor in the list of fd_to_monitor */
        while( (l_i < NCM_SCHEDULER_MAX_FD_TO_MONITOR) && (sched_hdl->fd_to_check[l_i].fd > 0) )
        {
            l_i++;
        }

        if(l_i < NCM_SCHEDULER_MAX_FD_TO_MONITOR)
        {
            sched_hdl->fd_to_check[l_i].fd = fd_list[l_j];
            sched_hdl->fd_to_check[l_i].events = POLLPRI|POLLIN|POLLNVAL|POLLERR|POLLHUP;
            sched_hdl->fd_to_check[l_i].revents = 0;

            NCM_SCHEDULER_LOG_INFO(("Added the fd (%i) node %#x in the scheduler", sched_hdl->fd_to_check[l_i].fd, l_newNode));
        }
        gNbActiveFdInPoll++;
    }

    l_status = NCM_STATUS_OK;

#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD
   if(NULL != group_id)
   {
      *group_id = l_data->group_id;
   }
#endif

error:
    if(l_status != NCM_STATUS_OK)
    {
        (void)SYSTEMUTIL_DLIST_Contains(sched_hdl->fd_to_monitor_list,l_newNode,&l_result);
        if(l_result == true)
        {
            (void)SYSTEMUTIL_DLIST_Remove(sched_hdl->fd_to_monitor_list,l_newNode);
        }
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_newNode)
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_newNode);
            l_newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }


        ncm_scheduler_free_fd_to_monitor(&l_data);

    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*
 * API function to add an fd_to_monitor node in the scheduler. after adding the link, it sends an itc message
 * to update the scheduler
 */
SYSTEM_STATUS ncm_server_scheduler_add_fd_to_monitor(ncm_scheduler_handle_t *sched_hdl,
         int fd,
         ncm_scheduler_fd_to_monitor_cb action_callback,
         void * userctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_scheduler_itc_msg_t   l_sched_itc_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_add_fd_to_monitor");

    /* test the entry values */
    if((sched_hdl == NULL) || (action_callback == NULL) || (fd < 0))
    {
        NCM_LOG_ERROR(("Bad parameters in file descriptor adding callback"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        NCM_LOG_WARN(("Scheduler not yet initialised ! "));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = ncm_scheduler_add_fds_node( sched_hdl, &fd, 1U, action_callback, NULL, userctx);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Added the fd node in the scheduler failed with %#x !",l_status));
        goto error;
    }

    /* fills in mew itc message to update the scheduler */
    memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
    l_sched_itc_msg.type = /*(ncm_itc_msg_type_t)*/ITC_UPDATE_SCHEDULER;

    l_status = ncm_itc_send_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg));
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't send itc message! failed with %#x",l_status));
        goto error;
    }

error:

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static int32_t ncm_server_scheduler_compare_with_given_fds_cb(const void *list, const void *givenFds)
{
    int l_i = 0, l_j = 0;
    int32_t l_ret = -1;
    ncm_scheduler_fd_to_monitor_t *l_fd_hdl = (ncm_scheduler_fd_to_monitor_t *) list;
    ncm_server_scheduler_fds_t *l_fds_node = (ncm_server_scheduler_fds_t *) givenFds;

    DIAG_DECLARE_FUNCTION("ncm_server_scheduler_compare_with_given_fds_cb");


    if ((list != NULL) && (givenFds != NULL))
    {
        for(l_i = 0; l_i < l_fd_hdl->fd_list_length; l_i++)
        {
            for(l_j = 0; l_j < l_fds_node->fd_list_length; l_j++)
            {
                if(l_fd_hdl->fd_list[l_i] == l_fds_node->fd_list[l_j])
                {
                    NCM_SCHEDULER_LOG_INFO(("Found fd = %i", l_fd_hdl->fd_list[l_i]));
                    l_ret = 0;
                }
            }
        }
    }

    return l_ret;

}


static SYSTEM_STATUS ncm_scheduler_del_fds_node(ncm_scheduler_handle_t *sched_hdl, int *fd_list, size_t fd_list_length)
{

    SYSTEMUTIL_DLIST_ListNode_t l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    ncm_scheduler_fd_to_monitor_t *l_data = NULL;
    uint32_t l_i = 0U;
    int l_j = 0;
    SYSTEM_STATUS l_status;
    size_t size = 0U;

    ncm_server_scheduler_fds_t l_group_fds;

    NCM_LOG_FN_ENTRY("ncm_scheduler_del_fds_node");

    l_group_fds.fd_list = fd_list;
    l_group_fds.fd_list_length = fd_list_length;

    /* check if fd is in the linked chain */
    l_nodeToDestroy = SYSTEMUTIL_DLIST_Find( sched_hdl->fd_to_monitor_list,(void *)&l_group_fds, ncm_server_scheduler_compare_with_given_fds_cb);
    if(l_nodeToDestroy == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("Fd to remove not found in the node list !"));
        l_status = NCM_STATUS_NO_EXIST;
        goto error;
    }

    /* put the node out and destroy it */
    l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->fd_to_monitor_list, l_nodeToDestroy);
    if( l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Removing fd link failed with %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    /* also destroy the containing data */
    l_data = (ncm_scheduler_fd_to_monitor_t *) SYSTEMUTIL_DLIST_NodeGet(l_nodeToDestroy);
    if(l_data == NULL)
    {
        NCM_LOG_ERROR(("Can't access data of the fd_to_monitor node"));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    /* remove associated to data CQ 1093549 */
    ncm_scheduler_free_fd_to_monitor(&l_data);


    l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_nodeToDestroy);
    if( l_status != SYSTEMUTIL_STATUS_OK)
    {
        NCM_LOG_ERROR(("Removing fd link failed with %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }
    l_status = NCM_STATUS_OK;

    l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    for(l_j = 0; l_j < (int)fd_list_length; l_j++)
    {
        l_i = 0U;
        /* del the file descriptor in the list of fd_to_monitor */
        while( (l_i < NCM_SCHEDULER_MAX_FD_TO_MONITOR) && (sched_hdl->fd_to_check[l_i].fd != fd_list[l_j]) )
        {
            l_i++;
        }
        if(l_i == NCM_SCHEDULER_MAX_FD_TO_MONITOR)
        {
             NCM_LOG_ERROR(("Fd registered in a link but was not computed!!"));
             l_status = NCM_STATUS_FAILURE;
             goto error;
        }

        if (l_i < (NCM_SCHEDULER_MAX_FD_TO_MONITOR - 1))
        {
                         size = (size_t)(NCM_SCHEDULER_MAX_FD_TO_MONITOR - l_i);
                         size--;
                         size *= sizeof(struct pollfd);
             (void)memmove( (void*) &sched_hdl->fd_to_check[l_i],
                            (void *) &sched_hdl->fd_to_check[l_i+1],
                            size);
        }
        sched_hdl->fd_to_check[NCM_SCHEDULER_MAX_FD_TO_MONITOR - 1U].fd = -1;
        sched_hdl->fd_to_check[NCM_SCHEDULER_MAX_FD_TO_MONITOR - 1U].events = 0;
        sched_hdl->fd_to_check[NCM_SCHEDULER_MAX_FD_TO_MONITOR - 1U].revents = 0;

        gNbActiveFdInPoll--;
    }

error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*
 * API function to delete an fd_to_monitor node in the scheduler. after deleting the link, it sends an itc message
 * to update the scheduler
 */
SYSTEM_STATUS ncm_server_scheduler_del_fd_to_monitor(ncm_scheduler_handle_t *sched_hdl,
                                                            int fd)
{

    SYSTEM_STATUS l_status;
    ncm_server_scheduler_itc_msg_t   l_sched_itc_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_del_fd_to_monitor");

    /* test the entry values */
    if((sched_hdl == NULL) || (fd <= 0))
    {
        NCM_LOG_ERROR(("Bad parameters in file descriptor removing callback"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        NCM_LOG_WARN(("Scheduler not yet initialised!"));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = ncm_scheduler_del_fds_node(sched_hdl, &fd, 1U);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't remove fd node! failed with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    /* fills in mew itc message to update the scheduler */
    memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
    l_sched_itc_msg.type = ITC_UPDATE_SCHEDULER;

    l_status = ncm_itc_send_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg));
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't send itc message! failed with %#x",l_status));
        goto error;
    }

error:

    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}

static uint32_t ncm_retrieve_nb_fd_to_check(const struct pollfd *ptFD)
{
    uint32_t l_nb_fd_to_check = 0U;
    DIAG_DECLARE_FUNCTION("ncm_retrieve_nb_fd_to_check");

    while( (l_nb_fd_to_check < NCM_SCHEDULER_MAX_FD_TO_MONITOR) && (ptFD[l_nb_fd_to_check].fd >= 0) )
    {
        NCM_SCHEDULER_LOG_INFO(("Fd to monitor: %i, events: %#x", ptFD[l_nb_fd_to_check].fd, ptFD[l_nb_fd_to_check].events));
        l_nb_fd_to_check++;
    }

    NCM_SCHEDULER_LOG_INFO(("Number of fd to check: %u", l_nb_fd_to_check));

    /* store this in the global value */
    if(l_nb_fd_to_check != gNbActiveFdInPoll)
    {
        NCM_LOG_WARN(("N# of fd in array: %u but global value = %i", l_nb_fd_to_check, gNbActiveFdInPoll));
        gNbActiveFdInPoll = l_nb_fd_to_check;
    }

    return l_nb_fd_to_check;
}

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

static int32_t ncm_server_scheduler_timeval_to_milliseconds(struct timeval timer)
{
    /* be careful, value truncated but enough for a poll (4294967 secs) */

    if((timer.tv_sec == -1) && (timer.tv_usec == -1))
    {
        return -1;
    }

    return (int32_t)((timer.tv_sec * 1000) + (timer.tv_usec / 1000));

}
#endif


#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

static struct timeval ncm_server_scheduler_milliseconds_to_timeval(int timer_in_msec)
{
    struct timeval timer;
    int difference = 0;
    int rest = (timer_in_msec / 1000);

    timer.tv_sec = (time_t)rest;

    difference = timer_in_msec - (1000 * rest);
    timer.tv_usec = (suseconds_t) (difference * 1000);

    return timer;
}
#endif

SYSTEM_STATUS ncm_server_scheduler_stop(const ncm_scheduler_handle_t *sched_hdl)
{
    ncm_server_scheduler_itc_msg_t   l_sched_itc_msg;
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_stop");

    l_sched_itc_msg.type = /*(ncm_ipc_msg_type_t)*/ITC_CLOSE_SCHEDULER;

    l_status = ncm_itc_send_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg));
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Failed to send itc message with %#x error status !",l_status));
    }
    NCM_SCHEDULER_LOG_INFO(("Stopping the sched_hdl %#x...", sched_hdl));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

SYSTEM_STATUS ncm_server_scheduler_set_windows_time(ncm_scheduler_handle_t *sched_hdl, int32_t windows_time_ms)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_set_windows_time");

    if (0 > windows_time_ms)
    {
        NCM_LOG_ERROR(("Negative windows time: %d!", windows_time_ms));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        sched_hdl->windows_time_ms = windows_time_ms;
        NCM_SCHEDULER_LOG_INFO(("New windows time for sched_hdl %#x: %d.", sched_hdl, windows_time_ms));
        l_status = NCM_STATUS_OK;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#endif

#ifdef NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD

static SYSTEM_STATUS ncm_server_scheduler_reset_groups_of_fd(SYSTEMUTIL_DLIST_List_t fd_to_monitor_list)
{
   SYSTEM_STATUS l_status = NCM_STATUS_OK;
   SYSTEMUTIL_DLIST_ListNode_t l_cursorNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
   ncm_scheduler_fd_to_monitor_t *l_data = NULL;

   DIAG_DECLARE_FUNCTION("ncm_server_scheduler_reset_groups_of_fd");

   /* go threw the entire list of fd to reset the processed nodes */
   /* ade : the algorithm may be optimized by storing the nodes that were processed */
   l_cursorNode = SYSTEMUTIL_DLIST_First(fd_to_monitor_list);
   if(l_cursorNode == NULL)
   {
      NCM_SCHEDULER_LOG_INFO(("Fds nodes empty"));
      goto end;
   }
   while( l_cursorNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE )
   {
        /* also destroy the containing data */
        l_data = (ncm_scheduler_fd_to_monitor_t *) SYSTEMUTIL_DLIST_NodeGet(l_cursorNode);
        if(l_data == NULL)
        {
            NCM_LOG_WARN(("Can't access data of the fd_to_monitor node"));
            l_status = NCM_STATUS_FAILURE;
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
#endif

static ncm_scheduler_fd_to_monitor_t * ncm_server_scheduler_intern_get_data_node_from_fd(ncm_scheduler_handle_t *sched_hdl, ncm_server_scheduler_fds_t *fd_field)
{
    SYSTEMUTIL_DLIST_ListNode_t nodeToRetrieve = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    DIAG_DECLARE_FUNCTION("ncm_server_scheduler_intern_get_data_node_from_fd");

    (void)sched_hdl;

    nodeToRetrieve = SYSTEMUTIL_DLIST_Find(sched_hdl->fd_to_monitor_list,(void *)fd_field, ncm_server_scheduler_compare_with_given_fds_cb);

    if( nodeToRetrieve == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_LOG_WARN(("The fd %i matches no nodes", *(fd_field->fd_list)));
        return NULL;
    }

    return (ncm_scheduler_fd_to_monitor_t *)SYSTEMUTIL_DLIST_NodeGet(nodeToRetrieve);
}


SYSTEM_STATUS ncm_server_scheduler_start(ncm_scheduler_handle_t *sched_hdl)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    /*    struct timeval l_timeout; */
    int l_msec_timeout = -1, l_poll_result = 0;
    uint32_t l_poll_index = 0U, l_nb_fd_to_check = 0U;
    ncm_scheduler_fd_to_monitor_t *l_data = NULL;
    ncm_scheduler_fd_to_monitor_cb l_action_cb;
    ncm_server_scheduler_fds_t l_group_fd;


    NCM_LOG_FN_ENTRY("ncm_server_scheduler_start");

    if(sched_hdl->initialised == false)
    {
        NCM_LOG_WARN(("Scheduler not yet initialised!"));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    NCM_SCHEDULER_LOG_INFO(("Starting the sched_hdl %#x...", sched_hdl));

    if(sched_hdl->running == false)
    {
        sched_hdl->running = true;
    }

    while(sched_hdl->running == true)
    {
#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE
        l_status = ncm_server_scheduler_compute_alarms(sched_hdl, &l_msec_timeout);
        if(l_status != NCM_STATUS_OK)
        {
            NCM_LOG_WARN(("Could not compute timeout, status = %#x",l_status));
            /* break; ADE : fonctionnement en mode degrade ! */
        }
#endif

#ifdef NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD
        /* for the groups that were computed (CB called), reset the boolean for this new loop */
        l_status = ncm_server_scheduler_reset_groups_of_fd(sched_hdl->fd_to_monitor_list);
        if(l_status != NCM_STATUS_OK)
        {
            NCM_LOG_WARN(("Could not reset groups of fds, status = %#x",l_status));
        }
#endif

        l_nb_fd_to_check = ncm_retrieve_nb_fd_to_check(sched_hdl->fd_to_check);

        /* sleep if nothing was programmed */
        if( (l_nb_fd_to_check == 0U) && (l_msec_timeout == -1))
        {
            l_msec_timeout = NCM_SERVER_SCHEDULER_SLEEPING_TIME_IF_NOTHING_MS;
            NCM_LOG_WARN(("Nothing programmed for the scheduler!"));
        }

        NCM_SCHEDULER_LOG_INFO(("l_nb_fd_to_check: %u, l_msec_timeout: %i", l_nb_fd_to_check, l_msec_timeout));
        l_poll_result = poll(sched_hdl->fd_to_check, l_nb_fd_to_check, l_msec_timeout);

        if ((l_poll_result != NCM_SCHEDULER_POSIX_ERROR) && (l_poll_result != NCM_SCHEDULER_POLL_TIMED_OUT))
        {

            for( l_poll_index = 0U; l_poll_index < l_nb_fd_to_check; l_poll_index++)
            {
                /* edge cases */
                if((unsigned short)sched_hdl->fd_to_check[l_poll_index].revents & ((unsigned short)POLLHUP | (unsigned short)POLLERR | (unsigned short)POLLNVAL))
                {
                    /* Wrong events! */
                    if((unsigned short)sched_hdl->fd_to_check[l_poll_index].revents & ((unsigned short)POLLHUP))
                    {
                        NCM_LOG_ERROR(("Poll error, fd %i revents %#x (disconnected) \n", sched_hdl->fd_to_check[l_poll_index].fd, sched_hdl->fd_to_check[l_poll_index].revents));
                    }
                    else
                    {
                        NCM_LOG_WARN(("Poll error, fd %i revents %#x \n", sched_hdl->fd_to_check[l_poll_index].fd, sched_hdl->fd_to_check[l_poll_index].revents));
                    }

                    l_group_fd.fd_list = &(sched_hdl->fd_to_check[l_poll_index].fd);
                    l_group_fd.fd_list_length = 1U;

                    l_data = ncm_server_scheduler_intern_get_data_node_from_fd(sched_hdl,&l_group_fd);
                    if( l_data != NULL)
                    {
                        l_action_cb  = l_data->action_callback;
                        NCM_LOG_WARN(("Edge case: calling client CB with invalid parameters \n"));
                        l_action_cb(NULL, l_data->userctx, -1);
                    }

                    /* clean the node for this fd */
                    NCM_LOG_WARN(("Edge case: cleaning ctx for fd %i\n",sched_hdl->fd_to_check[l_poll_index].fd ));
#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD
                    if(l_data->group_id == NULL)
                    {
                        (void)ncm_server_scheduler_del_fd_to_monitor(sched_hdl, sched_hdl->fd_to_check[l_poll_index].fd);
                    }
                    else
                    {
                        (void)ncm_server_scheduler_del_group_of_fd( sched_hdl,l_data->group_id);
                    }
#else
                    (void)ncm_server_scheduler_del_fd_to_monitor(sched_hdl, sched_hdl->fd_to_check[l_poll_index].fd);
#endif

                }
                /* nominal case */
                else if (((unsigned short)(sched_hdl->fd_to_check[l_poll_index].revents) & (unsigned short)POLLIN) ||
                         ((unsigned short)(sched_hdl->fd_to_check[l_poll_index].revents) & (unsigned short)POLLPRI))
                {
                    /* retrieve the link */
                    NCM_SCHEDULER_LOG_INFO(("Receive event on at least one fd %i", sched_hdl->fd_to_check[l_poll_index].fd));
                    l_group_fd.fd_list = &(sched_hdl->fd_to_check[l_poll_index].fd);
                    l_group_fd.fd_list_length = 1U;


                    l_data = ncm_server_scheduler_intern_get_data_node_from_fd(sched_hdl,&l_group_fd);
                    if(l_data != NULL)
                    {
                        l_action_cb  = l_data->action_callback;
                        if(l_action_cb != NULL)
                        {
#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD
                            if(l_data->cb_is_called == false)
                            {
#endif
                                /* call its callback */
                                l_action_cb(sched_hdl, l_data->userctx, sched_hdl->fd_to_check[l_poll_index].fd);

                                /* reset events in the tab */
                                sched_hdl->fd_to_check[l_poll_index].events = (short)((unsigned short)POLLPRI|(unsigned short)POLLIN|(unsigned short)POLLNVAL|(unsigned short)POLLERR|(unsigned short)POLLHUP);
                                sched_hdl->fd_to_check[l_poll_index].revents = 0;

#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD
                                l_data->cb_is_called = true;
                            }
                            else
                            {
                                NCM_SCHEDULER_LOG_INFO(("Callback already called for this group %#x", l_data->group_id));
                            }
#endif
                        }
                        else
                        {
                            NCM_LOG_WARN(("Action callback empty in data %#x for fd %i.",
                                        l_data, sched_hdl->fd_to_check[l_poll_index].fd));
                        }
                    }
                    else
                    {
                        NCM_LOG_WARN(("Cannot retrieve properly data for fd %i.",sched_hdl->fd_to_check[l_poll_index].fd));
                    }
                }
                else
                {
                    /* This device has no events pending */
                    NCM_SCHEDULER_LOG_INFO(("No pending events on the fd: %i.", sched_hdl->fd_to_check[l_poll_index].fd));
                }
            }
        }
#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE
        else if(l_poll_result == NCM_SCHEDULER_POLL_TIMED_OUT)/* timeout */
        {
            l_status = ncm_server_scheduler_process_and_remove_alarm_nodes(sched_hdl);
            if(l_status != NCM_STATUS_OK)
            {
                NCM_LOG_WARN(("Problem while handling alarm nodes: %#x!", l_status));
            }
        }
#endif
        else /* NCM_POSIX_ERROR */
        {
#ifndef DIAG_RELEASE
            char l_err_msg[NCM_SERVER_SCHEDULER_STRERROR_R_BUFFER_SIZE];

            memset(l_err_msg, 0, sizeof(l_err_msg));
            (void)strerror_r(errno, l_err_msg, sizeof(l_err_msg));
            NCM_LOG_ERROR(("Failed to poll (%#x): %s.", errno, l_err_msg));
#endif
            l_status = NCM_STATUS_FAILURE;
            sched_hdl->running = false;
        }
    }

error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

static int32_t ncm_server_scheduler_check_hot_alarms(int32_t ref_msec_time, const ncm_scheduler_alarm_t * data_to_check, int32_t msec_time_window)
{
    int32_t msec_time_to_check = ncm_server_scheduler_timeval_to_milliseconds(data_to_check->expiration_date);

    if( (ref_msec_time >= msec_time_to_check) || ( (ref_msec_time + msec_time_window) >= msec_time_to_check) )
    {
        return 0;
    }
    return 1;
}

#endif

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

static SYSTEM_STATUS ncm_server_scheduler_process_and_remove_alarm_nodes( ncm_scheduler_handle_t * sched_hdl)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_alarm_t *l_data = NULL;
    ncm_scheduler_alarm_cb l_alarm_cb;
    SYSTEMUTIL_DLIST_ListNode_t l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t l_nextNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    struct timeval t_now;
    int32_t l_flag = 0;
    int32_t l_msec_tnow = 0;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_process_and_remove_alarm_nodes");

    if( (sched_hdl == NULL) || (sched_hdl->sched_alarm_list == NULL))
    {
        NCM_LOG_WARN(("Link infos are empty ! "));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }
    l_status = ncm_server_scheduler_refresh_alarms(&sched_hdl->sched_alarm_list);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't refresh alarm list, failed with %#x",l_status));
        goto error;
    }

    l_currentNode = SYSTEMUTIL_DLIST_First(sched_hdl->sched_alarm_list);
    if(l_currentNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_SCHEDULER_LOG_INFO(("No alarm registered in the scheduler !"));
        l_status = NCM_STATUS_OK;
        goto error;
    }
    (void)gettimeofday(&t_now, NULL);
    l_msec_tnow = ncm_server_scheduler_timeval_to_milliseconds(t_now);

    do
    {
        l_nextNode = SYSTEMUTIL_DLIST_Next(sched_hdl->sched_alarm_list, l_currentNode);

        l_data = (ncm_scheduler_alarm_t *)SYSTEMUTIL_DLIST_NodeGet(l_currentNode);
        if(l_data == NULL)
        {
            NCM_LOG_WARN(("Alarm %#x cannot be accessed",l_currentNode));
            l_status = NCM_STATUS_FAILURE;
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
            l_flag = ncm_server_scheduler_check_hot_alarms(l_msec_tnow,l_data, 0);
            if(l_flag == 0)
            {
                /* protect from alarm_cb that would del the current alarm */
                l_status = SYSTEMUTIL_DLIST_Remove(sched_hdl->sched_alarm_list, l_currentNode);
                if(l_status != SYSTEMUTIL_STATUS_OK)
                {
                    NCM_LOG_WARN(("Can't remove alarm node %#x, failed with %#x", l_currentNode, l_status));
                    /* ADE :voir ce que l'on fait dans ce cas ! */
                }

                /* store locally the id of the alarm to call */
                g_stored_alarm_id = l_data->id;

                /* call the callback of precise time alarms */

                l_alarm_cb  = l_data->alarm_callback;
                NCM_SCHEDULER_LOG_INFO(("Calling alarm CB of node %#x (alarm: %#x)", l_currentNode, l_data->id));
                NCM_SCHEDULER_LOG_INFO(("adresse alarm callback: %p",l_alarm_cb ));
                l_alarm_cb(sched_hdl, l_data->userctx, l_data->id);

                /* if persistent alarm that does not need to be deleted, reschedule in the alarm list */
                if( ((l_data->option_flags & NCM_SCHEDULER_ALARM_FLAG_REPEATED) == NCM_SCHEDULER_ALARM_FLAG_REPEATED) && (g_stored_alarm_to_be_destroyed == false))
                {
                    struct timeval ll_timeout = ncm_server_scheduler_milliseconds_to_timeval(l_data->msec_timeout);

                    l_data->expiration_date.tv_sec = t_now.tv_sec + ll_timeout.tv_sec;
                    l_data->expiration_date.tv_usec = t_now.tv_usec + ll_timeout.tv_usec;
                    if(l_data->expiration_date.tv_usec > 1000000)
                    {
                        l_data->expiration_date.tv_sec += 1;
                        l_data->expiration_date.tv_usec -= 1000000;
                    }

                    /* before re-inserting, change isNew variable to true */
                    l_data->isNew = true;

                    l_status = SYSTEMUTIL_DLIST_InsertSorted(sched_hdl->sched_alarm_list, l_currentNode, ncm_server_scheduler_compare_with_exp_date_cb);
                    if (l_status != SYSTEMUTIL_STATUS_OK)
                    {
                        NCM_LOG_ERROR(("Can't re-insert node %#x (alarm Id %#x) within alarm chain! failed with %#x", l_currentNode, l_data->id, l_status));
                        NCM_LOG_WARN(("Destroy alarm node %#x (alarm Id %#x)", l_currentNode, l_data->id));
                        l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
                        if (!SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to delete the node %#x (Alarm Id %#x): %#x", l_currentNode, l_data->id, l_status)); 
                        }
                        l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                        ncm_server_free(&l_data,"ncm_scheduler_alarm_t");

                        l_status = NCM_STATUS_FAILURE;
                    }
                    else
                    {
                        NCM_SCHEDULER_LOG_INFO(("Re-inserted alarm node %#x (Alarm Id %#x)", l_currentNode, l_data->id));
                        l_status = NCM_STATUS_OK;
                    }
                    /*
                     * As we have inserted the repeated precise time alarm, we shall reloop the entire list.
                     * Indeed, if this alarm inserted before the next pointer by l_nextNode,
                     * the l_nextNode is not be good.
                     */
                    l_nextNode = SYSTEMUTIL_DLIST_First(sched_hdl->sched_alarm_list);
                }
                /* if not persistent OR needs to be deleted => destroy the node */
                else
                {
                    ncm_server_free(&l_data,"ncm_scheduler_alarm_t");

                    NCM_SCHEDULER_LOG_INFO(("Destroying alarm %#x", l_currentNode));
                    l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_currentNode);
                    if(l_status != SYSTEMUTIL_STATUS_OK)
                    {
                        NCM_LOG_WARN(("Can't destroy alarm node %#x, failed with %#x", l_currentNode, l_status));
                        l_status = NCM_STATUS_FAILURE;
                    }
                    else
                    {
                        NCM_SCHEDULER_LOG_INFO(("Correctly destroyed alarm"));
                        l_currentNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                        l_status = NCM_STATUS_OK;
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
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}

#endif

#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD

SYSTEM_STATUS ncm_server_scheduler_add_group_of_fd( ncm_scheduler_handle_t *sched_hdl,
                                                    int *group_of_fd,
                                                    size_t group_of_fd_length,
                                                    ncm_scheduler_fd_to_monitor_cb action_callback,
                                                    void * userctx,
                                                    ncm_server_scheduler_group_of_fd_id * fd_group_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_scheduler_itc_msg_t  l_sched_itc_msg;


    NCM_LOG_FN_ENTRY("ncm_server_scheduler_add_group_of_fd");

    /* check for input parameters */
    if( (sched_hdl == NULL) || (group_of_fd == NULL) || (group_of_fd_length <= 1 ) || (action_callback == NULL) || (fd_group_id == NULL) )
    {
        NCM_LOG_WARN(("Invalid input parameters"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    if(sched_hdl->initialised == false)
    {
        NCM_LOG_WARN(("Scheduler not yet initialised ! "));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    /* create fd nodes for each fd of the array */

    l_status = ncm_scheduler_add_fds_node(sched_hdl, group_of_fd, group_of_fd_length, action_callback, fd_group_id, userctx);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't append fds in the scheduler list of FD to monitor, returned %#x", l_status));
        goto error;
    }

    /* fills in mew itc message to reloop the scheduler */
    memset(&l_sched_itc_msg, 0, sizeof(l_sched_itc_msg));
    l_sched_itc_msg.type = ITC_UPDATE_SCHEDULER;

    l_status = ncm_itc_send_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg));
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Can't send itc message! failed with %#x",l_status));
        goto error;
    }

error:

    if(l_status != NCM_STATUS_OK)
    {
        /* destroy all the correctly constructed nodes */
        (void)ncm_scheduler_del_fds_node(sched_hdl, group_of_fd, group_of_fd_length);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD

static int32_t ncm_server_scheduler_compare_with_given_group_of_fd_id_cb(const void *list, const void *givenId)
{
    int32_t l_ret = -1;
    ncm_scheduler_fd_to_monitor_t *l_fds_node = (ncm_scheduler_fd_to_monitor_t *) list;
    ncm_server_scheduler_group_of_fd_id *l_group_id = (ncm_server_scheduler_group_of_fd_id *)givenId;

    DIAG_DECLARE_FUNCTION("ncm_server_scheduler_compare_with_given_group_of_fd_id_cb");

    if ((l_fds_node != NULL) && (l_group_id != NULL))
    {
        if(l_fds_node->group_id == *l_group_id)
        {
            NCM_SCHEDULER_LOG_INFO(("Found the group-of-fd node that have the id %#x!", *l_group_id));
            l_ret = 0;
        }
    }
    return l_ret;
}

#endif


#ifdef NCM_SERVER_HANDLE_GROUP_OF_FD

SYSTEM_STATUS ncm_server_scheduler_del_group_of_fd( ncm_scheduler_handle_t *sched_hdl,
                                                    ncm_server_scheduler_group_of_fd_id fd_group_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_group_node_to_remove = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    ncm_scheduler_fd_to_monitor_t *l_group_data = NULL;


    NCM_LOG_FN_ENTRY("ncm_server_scheduler_del_group_of_fd");

   (void)fd_group_id;

    /* check for input parameters */
    if( (sched_hdl == NULL) || (fd_group_id == NULL) )
    {
        NCM_LOG_WARN(("Invalid input parameters"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }

    /* check if group-of-fd node is in the list */
    l_group_node_to_remove = SYSTEMUTIL_DLIST_Find(sched_hdl->fd_to_monitor_list,(void *)&fd_group_id, ncm_server_scheduler_compare_with_given_group_of_fd_id_cb);
    if(l_group_node_to_remove == NULL)
    {
        NCM_LOG_WARN(("Group %#x not found in the list, can't delete!",l_group_node_to_remove ));
        l_status = NCM_STATUS_NO_EXIST;
        goto error;
    }

    l_group_data = (ncm_scheduler_fd_to_monitor_t *)SYSTEMUTIL_DLIST_NodeGet(l_group_node_to_remove);
    if(l_group_data == NULL)
    {
        NCM_LOG_WARN(("Cannot access data of group node %#x, failed with %#x",l_group_node_to_remove, l_status));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

    l_status = ncm_scheduler_del_fds_node(sched_hdl, l_group_data->fd_list, l_group_data->fd_list_length);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_LOG_WARN(("Cannot access data of group node %#x, failed with %#x",l_group_node_to_remove, l_status));
    }

error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}
#endif


static void ncm_server_scheduler_process_intern_itc_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_scheduler_itc_msg_t l_sched_itc_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_process_intern_itc_cb");

    /* checking inbound parameters*/
    if( (sched_hdl == NULL) || (fd < 0))
    {
        NCM_LOG_ERROR(("Invalid input parameters !"));
        return;
    }

    l_status = ncm_itc_receive_size(sched_hdl->itc, (ncm_itc_msg_t *)&l_sched_itc_msg, sizeof(l_sched_itc_msg), 0);
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_SCHEDULER_LOG_INFO(("Received intern ITC message type:%d", l_sched_itc_msg.type ));
        switch(l_sched_itc_msg.type)
        {
            case ITC_UPDATE_SCHEDULER:
            {
                NCM_SCHEDULER_LOG_INFO(("Updating scheduler !"));
                break;
            }
            case ITC_CLOSE_SCHEDULER:
            {
                NCM_SCHEDULER_LOG_INFO(("Closing the scheduler !"));
                sched_hdl->running = false;
                break;
            }
            default:
            {
                NCM_LOG_WARN(("Unknown command (%#x) !", l_sched_itc_msg.type));
                break;
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("Failed to receive intern itc with %#x error code!",l_status));
    }

    NCM_COMMON_UNUSED_PARAM(user_ctx); /* MISRA */

    NCM_LOG_FN_EXIT(l_status);
    return;
}

/* extern API was developped to access commands (add/del) of the scheduler via itc messages */

#if 0
/*
 *  global method that creates an itc message to add a timeout in the scheduler
 */
SYSTEM_STATUS ncm_server_scheduler_extern_add_timeout(ncm_server_thread_t *my_thr, ncm_scheduler_timeout_cb timeout_callback, int32_t timeout_in_msec, void * userctx)
{
    struct timeval time_to_register, timeout;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_scheduler_itc_msg_t l_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_extern_add_timeout");

    /* check for input parameters */
    if((my_thr == NULL) || (timeout_callback == NULL) || (timeout_in_msec <= 0))
    {
        NCM_LOG_ERROR(("Input parameter is NULL."));
        return NCM_STATUS_INVALID_PARAMETER;
    }

    timeout = ncm_server_scheduler_milliseconds_to_timeval(timeout_in_msec);

    gettimeofday(&time_to_register, NULL);
    time_to_register.tv_sec += timeout.tv_sec;
    time_to_register.tv_usec += timeout.tv_usec;

    /* configure the itc message */

    l_msg.type = ITC_TIMEOUT_ADD;
    memcpy(l_msg.data.timeout.expiration_date, time_to_register, sizeof(struct timeval));
    l_msg.data.timeout.timeout_callback = timeout_callback;
    l_msg.data.timeout.userctx = userctx;

    l_status = ncm_server_thread_send( my_thr, &l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        l_status = NCM_STATUS_OK;
        NCM_SCHEDULER_LOG_INFO(("Sent itc message correctly "));
    }
    else
    {
        NCM_LOG_ERROR(("Failed to send itc message with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

#if 0
/*
 *  creates an itc message to delete a timeout in the scheduler
 */
SYSTEM_STATUS ncm_server_scheduler_extern_del_timeout(ncm_server_thread_t *my_thr,
                                                      ncm_server_scheduler_timeout_id id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_scheduler_itc_msg_t l_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_extern_del_timeout");

    /* check for input parameters */
    if((my_thr == NULL) || (id == NULL))
    {
        NCM_LOG_ERROR(("Input parameter is NULL."));
        return NCM_STATUS_INVALID_PARAMETER;
    }

    /* configure the itc message */

    l_msg.type = ITC_TIMEOUT_DEL;

    l_msg.data.timeout.id = id;


    l_status = ncm_server_thread_send( my_thr, (ncm_itc_msg_t *)&l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        l_status = NCM_STATUS_OK;
        NCM_SCHEDULER_LOG_INFO(("Sent itc message correctly "));
    }
    else
    {
        NCM_LOG_ERROR(("Failed to send itc message with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

#if 0
/*
 *  global method that creates an itc message to add a file descriptor in the scheduler
 */
SYSTEM_STATUS ncm_server_scheduler_extern_add_fd(ncm_server_thread_t *my_thr, ncm_scheduler_fd_to_monitor_cb action_callback, int fd, void * userctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_scheduler_itc_msg_t l_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_extern_add_fd");

    /* check for input parameters */
    if((my_thr == NULL) || (action_callback == NULL) || (fd <= 0))
    {
        NCM_LOG_ERROR(("Input parameter is NULL."));
        return NCM_STATUS_INVALID_PARAMETER;
    }

    /* configure the itc message */

    l_msg.type = ITC_FD_TO_MONITOR_ADD;
    l_msg.data.fd_to_monitor.fd = fd;
    l_msg.data.fd_to_monitor.action_callback = action_callback;
    l_msg.data.fd_to_monitor.userctx = userctx;


    l_status = ncm_server_thread_send( my_thr, (ncm_itc_msg_t *)&l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        l_status = NCM_STATUS_OK;
        NCM_SCHEDULER_LOG_INFO(("Sent itc message correctly "));
    }
    else
    {
        NCM_LOG_ERROR(("Failed to send itc message with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

#if 0
/*
 *  global method that creates an itc message to remove a file descriptor in the scheduler
 */
SYSTEM_STATUS ncm_server_scheduler_extern_del_fd(ncm_server_thread_t *my_thr, int fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_scheduler_itc_msg_t l_msg;

    NCM_LOG_FN_ENTRY("ncm_server_scheduler_extern_del_fd");

    /* check for input parameters */
    if((my_thr == NULL) || (fd <= 0))
    {
        NCM_LOG_ERROR(("Input parameter is NULL."));
        return NCM_STATUS_INVALID_PARAMETER;
    }

    /* configure the itc message */

    l_msg.type = ITC_FD_TO_MONITOR_DEL;
    l_msg.data.fd_to_monitor.fd = fd;
    l_msg.data.fd_to_monitor.action_callback = NULL;
    l_msg.data.fd_to_monitor.userctx = NULL;


    l_status = ncm_server_thread_send( my_thr, (ncm_itc_msg_t *)&l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        l_status = NCM_STATUS_OK;
        NCM_SCHEDULER_LOG_INFO(("Sent itc message correctly "));
    }
    else
    {
        NCM_LOG_ERROR(("Failed to send itc message with %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

