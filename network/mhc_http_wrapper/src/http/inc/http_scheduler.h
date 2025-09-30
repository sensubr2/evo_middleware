
#ifndef _HTTP_SCHEDULER_H_
#define _HTTP_SCHEDULER_H_
/*
Copyright (c) NDS Limited 2010-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#include <sys/time.h>
#include <systemutil_dlist.h>
#include <systemutil_thread.h>
#include <systemitc_api.h>
#include <poll.h>
#include <string.h>
#include "stdbool.h"

/*!
 * @defgroup HTTP_SCHEDULER_CONFIG HTTP scheduler config
 * @brief config of the scheduler's API.
 * @addtogroup HTTP_SCHEDULER_CONFIG
 * @{
 */


#define HTTP_SCHEDULER_MAX_ALARM         10U     /*!< @brief max alarms that can be registered in scheduler */
#define HTTP_SCHEDULER_MAX_FD_TO_MONITOR 90U		/*!< @brief max fd to monitor that can be registered in scheduler */


#define HTTP_SCHEDULER_POLL_TIMED_OUT    (0)		/*!< @brief value returned by poll() when timeouted */
#define HTTP_SCHEDULER_POSIX_ERROR       (-1)	/*!< @brief value returned by poll() when error */

#define HTTP_SCHEDULER_ALARM_FLAG_NONE           (0x00000000U)   /*!< @brief no option being passed for alarm */
#define HTTP_SCHEDULER_ALARM_FLAG_REPEATED       (0x00000001U)   /*!< @brief persistent alarm */
#define HTTP_SCHEDULER_ALARM_FLAG_PRECISE_TIME   (0x00000002U)	/*!< @brief priority given to alarm on file descriptor */
#define HTTP_SCHEDULER_ALARM_FLAG_IDLE_TIMEOUT   (0x00000004U)	/*!< @brief internal need to identify idle_timeout from basic timeout */

/*!< @brief poll() will subscribe to all error events */
#define FD_SUBSCRIBE_ERRORS ((unsigned short)POLLHUP | (unsigned short)POLLERR | (unsigned short)POLLNVAL )

/*!< @brief poll() will subscribe and expect fd/group of fds to receive data or errors */
#define FD_SUBSCRIBE_LISTEN_AND_ERRORS ( (unsigned short)POLLIN | (unsigned short)POLLPRI | FD_SUBSCRIBE_ERRORS )

/*!< @brief poll() will subscribe and expect fd/group of fds to be ready to use for writing purpose or receive errors */
#define FD_SUBSCRIBE_WRITING_AND_ERRORS ( (unsigned short)POLLOUT | FD_SUBSCRIBE_ERRORS )

/*!< @brief poll() will subscribe to all the events */
#define FD_SUBSCRIBE_ALL_EVENTS ( (unsigned short)POLLIN | (unsigned short)POLLPRI | (unsigned short)POLLOUT | FD_SUBSCRIBE_ERRORS)

/*! @} */ /* HTTP_SCHEDULER_CONFIG */

/*!
 * @defgroup HTTP_SCHEDULER_STRUCTURES HTTP scheduler structures
 * @brief public structures for the scheduler.
 * @addtogroup HTTP_SCHEDULER_STRUCTURES
 * @{
 */

/*!< @brief identifier of registered alarm */
typedef void * http_scheduler_alarm_id;

/*!< @brief identifier of a group of fd */
typedef void * http_scheduler_group_of_fd_id;

#define HTTP_SCHEDULER_INVALID_ALARM_ID   (http_scheduler_alarm_id)NULL

/*!
 * @brief handle of the internal itc
 */
typedef struct http_itc{
        SYSTEMITC_API_QUEUE     queue;
}http_itc_t;

struct http_scheduler_handle;

/*!
 * @brief handle of the scheduler
 */
typedef struct http_scheduler_handle
{
        uint32_t i;
        /* TODO ADE: maybe add a mutex to protect the instance of being written */

        SYSTEMUTIL_DLIST_List_t sched_alarm_list;
        SYSTEMUTIL_DLIST_List_t fd_to_monitor_list;

        SYSTEMUTIL_CTX_Context ctx;											/*!< @brief memory context */
        struct pollfd fd_to_check[(int)HTTP_SCHEDULER_MAX_FD_TO_MONITOR];	/*!< @brief file descriptors to be checked */
        uint32_t nb_fd_to_check;

        SYSTEMUTIL_THR_Mutex_t update_lock;									/*!< @brief mutex to protect update_needed */
        bool update_needed; 												/*!< @brief value to prevent from sending too many internal ITC */
        http_itc_t *itc;
        bool running;
        bool initialised;

        int32_t windows_time_ms;                                            /*!< @brief windows time in millisecond */
        SYSTEMUTIL_THR_Mutex_t fdlist_lock;
        SYSTEMUTIL_THR_Mutex_t alarmlist_lock;

}http_scheduler_handle_t;


/*!< @brief function pointer used by scheduler when timeout is retrieved */
typedef void ( *http_scheduler_alarm_cb)(http_scheduler_handle_t *sched_hdl, void *user_ctx, http_scheduler_alarm_id intern_id);

/*!< @brief function pointer used when scheduler finds activity in a file descriptor */
typedef void ( *http_scheduler_fd_to_monitor_cb)(http_scheduler_handle_t *sched_hdl, void *user_ctx, int fd, unsigned short event);


/*!< @brief structure containing alarm data */
typedef struct http_scheduler_alarm
{
        http_scheduler_alarm_id id;						/*!< @brief id of the alarm link */
        bool isNew;										/*!< @brief marker that indicates newly registered alarms */
        int msec_timeout;								/*!< @brief time interval in msec between triggering 2 alarms */
        struct timeval expiration_date;					/*!< @brief absolute date when triggering the alarm */
        http_scheduler_alarm_cb alarm_callback;			/*!< @brief callback to call when triggering alarm */
        uint32_t option_flags;							/*!< @brief alarm options */
        void * userctx;
}http_scheduler_alarm_t;


/*!< @brief structure containing fd-to-monitor data */
typedef struct http_scheduler_fd_to_monitor
{
        int *fd_list;											/*!< @brief fd to monitor */
        size_t fd_list_length;											/*!< @brief fd to monitor */
        http_scheduler_fd_to_monitor_cb action_callback;		/*!< @brief callback to call when data ready on fd */

#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
        http_scheduler_alarm_id idle_timeout_id;						/*!< @brief this ID is a link to an http_scheduler_alarm_t item to implement an idle-timeout mechanism for fds */
#endif

#ifdef HTTP_HANDLE_GROUP_OF_FD
        http_scheduler_group_of_fd_id group_id;		/*!< @brief id of the group to which this fd belongs to */
        bool cb_is_called;
#endif
        unsigned short subscription_events_bitmask;			/*!< @brief events that will be subscribed in the poll() */
        void * userctx;
}http_scheduler_fd_to_monitor_t;


typedef struct http_scheduler_itc_info{
        char *info;
}http_scheduler_itc_info_t;

/*!< @brief enum containing all the intern itc messages */
typedef enum http_scheduler_itc_msg_type_e
{
        ITC_NO_MESSAGE_SCHED = 0,
                ITC_UPDATE_SCHEDULER,							/*!< @brief intern message to update scheduler's session */
                ITC_CLOSE_SCHEDULER								/*!< @brief intern message to close the scheduler's session */
}http_scheduler_itc_msg_type_t;

/*!< @brief structure for the intern itc messages */
typedef struct http_scheduler_itc_msg
{
        http_scheduler_itc_msg_type_t type;
        union {
                http_scheduler_itc_info_t info;
        }data;

}http_scheduler_itc_msg_t;

typedef enum http_scheduler_time_ref
{
        http_scheduler_relative = 0,
        http_scheduler_absolute,
}http_scheduler_time_ref;

/*! @} */ /* HTTP_SCHEDULER_STRUCTURES */


/*!
 * @defgroup HTTP scheduler API
 * @brief API of HTTP.
 * @addtogroup HTTP_API
 * @{
 */



/*!
 * @brief create a scheduler session
 *
 *
 * @param[in] ctx			memory context
 * @param[out] sched_hdl    handle of the created scheduler's session
 *
 * @retval #HTTP_API_E_OK                    The scheduler's session was successfully created
 * @retval #HTTP_API_E_INTERNAL_ERROR     	 internal error OR invalid inbound parameter
 */
SYSTEM_STATUS http_scheduler_create( const SYSTEMUTIL_CTX_Context *ctx, http_scheduler_handle_t **sched_hdl);

#if 0
/* ADE : implementation of this method in a second time, not needed yet for initialisation reasons */
SYSTEM_STATUS http_scheduler_create_and_start_from_cfg_file(const SYSTEMUTIL_CTX_Context *ctx,
                                                            const char *cfg_file,
                                                            const char * thread_name,
                                                            http_scheduler_handle_t **sched_hdl );
#endif


/*!
 * @brief launch the scheduler, be aware that it is a blocking method !
 * Until you have not called http_scheduler_destroy(), it will consume the
 * calling thread.
 *
 * @param[in] sched_hdl				scheduler's handle
 *
 * @retval #HTTP_API_E_OK       The configuration has been closed with success.
 * @retval #HTTP_API_E_INTERNAL_ERROR     	 internal error OR invalid inbound parameter
 */
SYSTEM_STATUS http_scheduler_start(http_scheduler_handle_t *sched_hdl);

/*!
 * @brief stops the scheduler
 *
 * @param[in] sched_hdl				scheduler's handle
 *
 * @retval #HTTP_API_E_OK       	        The intern itc message was sent successfully
 * @retval #HTTP_API_E_INTERNAL_ERROR     	        internal error
 *
 */
SYSTEM_STATUS http_scheduler_stop(const http_scheduler_handle_t *sched_hdl);


#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
#ifdef HTTP_ALARMS_BCOV
/*!
 * @brief stops the scheduler
 *
 * @param[in] sched_hdl				scheduler's handle
 * @param[in] windows_time_ms		windows time in millisecond
 *
 * @retval #HTTP_API_E_OK       	        The intern itc message was sent successfully
 * @retval #HTTP_API_E_INTERNAL_ERROR    	invalid inbound parameter
 *
 */
SYSTEM_STATUS http_scheduler_set_windows_time(http_scheduler_handle_t *sched_hdl, int32_t windows_time_ms);
#endif /* HTTP_ALARMS_BCOV */

#endif /* HTTP_SCHEDULER_ALARMS_DESACTIVATE */

/*!
 * @brief destroy a scheduler's session
 * User need to delete all the alarms and file descriptors in the scheduler
 * before calling this method.
 *
 * @param[in] sched_hdl			handle of the scheduler
 *
 * @retval #HTTP_API_E_OK                    The session has been closed with success.
 * @retval #HTTP_API_E_INTERNAL_ERROR     invalid inbound parameter OR file descriptor or alarm still registered in the scheduler OR internal error
 *
 */
SYSTEM_STATUS http_scheduler_destroy(http_scheduler_handle_t *sched_hdl);


#ifndef HTTP_SCHEDULER_ALARMS_DESACTIVATE
/*!
 * @brief add an alarm in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] msec_timeout    time interval between triggering 2 alarms
 * @param[in] alarm_callback  callback to be called when alarm is triggered
 * @param[in] option_flags	  alarm options
 * @param[in] userctx		  client's user context
 * @param[out] id			  alarm link's id
 *
 * @retval #HTTP_API_E_OK                    alarm correctly added
 * @retval #HTTP_API_E_INTERNAL_ERROR     invalid inbound parameter OR alarm queue is full OR internal error
 *
 *
 */
SYSTEM_STATUS http_scheduler_add_alarm(const http_scheduler_handle_t *sched_hdl,
                                       int msec_timeout,
                                       http_scheduler_alarm_cb alarm_callback,
                                       uint32_t option_flags,
                                       void * userctx,
                                       http_scheduler_alarm_id * id);

/*!
 * @brief delete an alarm in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] id			  alarm link's id
 *
 * @retval #HTTP_API_E_OK                    alarm correctly deleted
 * @retval #HTTP_API_E_INTERNAL_ERROR     invalid inbound parameter OR internal error
 *
 *
 */
SYSTEM_STATUS http_scheduler_del_alarm(const http_scheduler_handle_t *sched_hdl,
                                       http_scheduler_alarm_id id);


/*!
 * @brief reschedule an alarm in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] msec_timeout 	  timeout of the alarm
 * @param[in] id			  alarm link's id
 *
 * @retval #HTTP_API_E_OK                    alarm correctly deleted
 * @retval #HTTP_API_E_INTERNAL_ERROR     invalid inbound parameter OR requested alarm not in the scheduler OR internal error
 *
 */
SYSTEM_STATUS http_scheduler_reschedule_alarm(const http_scheduler_handle_t *sched_hdl,
                                              int msec_timeout,
                                              http_scheduler_time_ref time_ref,
                                              const http_scheduler_alarm_id id);

#endif

/*!
 * @brief add an fd_to_monitor in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] fd    		  file descriptor to monitor
 * @param[in] subscription_events_bitmask event bitmask (made of POLLIN, POLLPRI ...) that will be used for subscriptions
 * @param[in] action_callback callback to be called when data available on fd
 * @param[in] idle_timeout_callback callback to be called when no action done on fd and msec_idle_timeout elapsed. NULL to unset the idle_timeout property
 * @param[in] msec_idle_timeout  value of the countdown in milliseconds. -1 to unset the idle_timeout property
 * @param[in] userctx		  client's user context
 *
 * @retval #HTTP_API_E_OK                    fd correctly added
 * @retval #HTTP_API_E_INTERNAL_ERROR        invalid inbound parameter OR fd is already in the queue OR fd_to_monitor queue is full OR internal error
 *
 * @see
 *
 *  idle timeout mechanism description:
 *
 * When no action is done on the fd or group of fd during the #msec_idle_timeout defined by the client, the #idle_timeout_callback will be called ONCE.
 * After this call, the timeout structure will definitely be deleted. Client will then need to choose of the benefit to keep those fd/group of fd registered
 * or NOT.
 *
 * If an action happened on the fd or an fd belonging to a group, the timeout structure will then be rescheduled to (tnow + #msec_idle_timeout).
 *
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
                                               bool protected);



/*!
 * @brief delete an fd_to_monitor in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] fd    		  file descriptor of the node to delete
 *
 * @retval #HTTP_API_E_OK                    fd correctly deleted
 * @retval #HTTP_API_E_INTERNAL_ERROR     invalid inbound parameter or internal error
 *
 */
SYSTEM_STATUS http_scheduler_del_fd_to_monitor(http_scheduler_handle_t *sched_hdl,
                                               int fd,
                                               bool protected);


#ifdef HTTP_HANDLE_GROUP_OF_FD


/*!
 * @brief add a group of file descriptors in the scheduler
 * The main property of a group-of-fd is that if one (or more) fd is activated,
 * the registered callback will ONLY be called ONCE !
 *
 * @param[in] sched_hdl 	  				 handle of the scheduler
 * @param[in] group_of_fd 	  				 pointer to the file descriptors array
 * @param[in] group_of_fd_length 	  		 size of the array of fd
 * @param[in] subscription_events_bitmask event bitmask (made of POLLIN, POLLPRI ...) that will be used for subscriptions
 * @param[in] action_callback 	  		     callback to be called when data available on one of the fd belonging to the group
 * @param[in] idle_timeout_callback callback to be called when no action done on fd and msec_idle_timeout elapsed. NULL to unset the idle_timeout property
 * @param[in] msec_idle_timeout  value of the countdown in milliseconds. -1 to unset the idle_timeout property
 * @param[in] userctx		  				 client's user context
 * @param[out] fd_group_id 	  				 returned id of the group of file descriptor
 *
 * @retval #HTTP_API_E_OK                    group of fd correctly deleted
 * @retval #HTTP_API_E_INTERNAL_ERROR        invalid inbound parameter or internal error
 *
 * @see
 *
 *  idle timeout mechanism description:
 *
 * When no action is done on the fd or group of fd during the #msec_idle_timeout defined by the client, the #idle_timeout_callback will be called ONCE.
 * After this call, the timeout structure will definitely be deleted. Client will then need to choose of the benefit to keep those fd/group of fd registered
 * or NOT.
 *
 * If an action happened on the fd or an fd belonging to a group, the timeout structure will then be rescheduled to (tnow + #msec_idle_timeout).
 *
 */
SYSTEM_STATUS http_scheduler_add_group_of_fd( http_scheduler_handle_t *sched_hdl,
                                              int *group_of_fd,
                                              size_t group_of_fd_length,
                                              unsigned short subscription_events_bitmask,
                                              http_scheduler_fd_to_monitor_cb action_callback,
                                              http_scheduler_alarm_cb idle_timeout_callback,
                                              int msec_idle_timeout,
                                              void * userctx,
                                              http_scheduler_group_of_fd_id * fd_group_id);


/*!
 * @brief delete an group of file descriptors in the scheduler
 * no one of the fd contained by the identified group will remain after this call
 *
 * @param[in] sched_hdl 	  				 handle of the scheduler
 * @param[in] fd_group_id 	  				 id of the group of file descriptor
 *
 * @retval #HTTP_API_E_OK                    group of fd correctly deleted
 * @retval #HTTP_API_E_INTERNAL_ERROR        invalid inbound parameter or internal error
 *
 */
SYSTEM_STATUS http_scheduler_del_group_of_fd( http_scheduler_handle_t *sched_hdl,
                                              http_scheduler_group_of_fd_id fd_group_id);

#endif

/*! @} */ /* HTTP_SCHEDULER */

#endif
