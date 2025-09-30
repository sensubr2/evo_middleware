
#ifndef _NCM_SERVER_SCHEDULER_H_
#define _NCM_SERVER_SCHEDULER_H_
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
#include <poll.h>
#include <ncm.h>
#include <ncm_itc.h>
#include <ncm_server_thread.h>
#include <ncm_server_util.h>
#include <string.h>

/*!
 * @defgroup NCM_SERVER_SCHEDULER_CONFIG NCM server scheduler config
 * @brief config of the scheduler's API.
 * @addtogroup NCM_SERVER_SCHEDULER_CONFIG
 * @{
 */


#if 0
#define NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE			/*!< @brief activate the API that handles ALARMS in the scheduler */
#define NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD			/*!< @brief activate the API that handles GROUPS OF FD in the scheduler */
#endif



#define NCM_SCHEDULER_MAX_ALARM         20U     /*!< @brief max alarms that can be registered in scheduler */
#define NCM_SCHEDULER_MAX_FD_TO_MONITOR 20U		/*!< @brief max fd to monitor that can be registered in scheduler */


#define NCM_SCHEDULER_POLL_TIMED_OUT    (0)		/*!< @brief value returned by poll() when timeouted */
#define NCM_SCHEDULER_POSIX_ERROR       (-1)	/*!< @brief value returned by poll() when error */

#define NCM_SCHEDULER_ALARM_FLAG_NONE           (0x00000000U)   /*!< @brief no option being passed for alarm */
#define NCM_SCHEDULER_ALARM_FLAG_REPEATED       (0x00000001U)   /*!< @brief persistent alarm */
#define NCM_SCHEDULER_ALARM_FLAG_PRECISE_TIME   (0x00000002U)	/*!< @brief priority given to alarm on file descriptor */

/*! @} */ /* NCM_SERVER_SCHEDULER_CONFIG */

/*!
 * @defgroup NCM_SERVER_SCHEDULER_STRUCTURES NCM server scheduler structures
 * @brief public structures for the scheduler.
 * @addtogroup NCM_SERVER_SCHEDULER_STRUCTURES
 * @{
 */

/*!< @brief identifier of registered alarm */
typedef void * ncm_server_scheduler_alarm_id;

/*!< @brief identifier of a group of fd */
typedef void * ncm_server_scheduler_group_of_fd_id;

#define NCM_SERVER_SCHEDULER_INVALID_ALARM_ID   (ncm_server_scheduler_alarm_id)NULL

/*!
 * @brief handle of the scheduler
 */
typedef struct ncm_scheduler_handle
{

	/* TODO ADE: maybe add a mutex to protect the instance of being written */
#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE
	SYSTEMUTIL_DLIST_List_t sched_alarm_list;
#endif

	SYSTEMUTIL_DLIST_List_t fd_to_monitor_list;

	SYSTEMUTIL_CTX_Context ctx;											/*!< @brief memory context */
	struct pollfd fd_to_check[NCM_SCHEDULER_MAX_FD_TO_MONITOR];			/*!< @brief file descriptors to be checked */
	ncm_itc_t *itc;
	bool running;
	bool initialised;

#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE
    int32_t windows_time_ms;                                            /*!< @brief windows time in millisecond */
#endif

}ncm_scheduler_handle_t;


/*!< @brief function pointer used by scheduler when timeout is retrieved */
typedef void ( *ncm_scheduler_alarm_cb)(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, ncm_server_scheduler_alarm_id intern_id);

/*!< @brief function pointer used when scheduler finds activity in a file descriptor */
typedef void ( *ncm_scheduler_fd_to_monitor_cb)(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd);


#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

/*!< @brief structure containing alarm data */
typedef struct ncm_scheduler_alarm
{
	ncm_server_scheduler_alarm_id id;				/*!< @brief id of the alarm link */
	bool isNew;										/*!< @brief marker that indicates newly registered alarms */
	int msec_timeout;								/*!< @brief time interval in msec between triggering 2 alarms */
	struct timeval expiration_date;					/*!< @brief absolute date when triggering the alarm */
	ncm_scheduler_alarm_cb alarm_callback;			/*!< @brief callback to call when triggering alarm */
	uint32_t option_flags;							/*!< @brief alarm options */
	void * userctx;
}ncm_scheduler_alarm_t;

#endif

/*!< @brief structure containing fd-to-monitor data */
typedef struct ncm_scheduler_fd_to_monitor
{
	int *fd_list;											/*!< @brief fd to monitor */
	size_t fd_list_length;
	ncm_scheduler_fd_to_monitor_cb action_callback;		/*!< @brief callback to call when action done on fd */
#ifdef NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD
	ncm_server_scheduler_group_of_fd_id group_id;		/*!< @brief id of the group to which this fd belongs to */
	bool cb_is_called;
#endif /* NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD */
	void * userctx;
}ncm_scheduler_fd_to_monitor_t;


typedef struct ncm_server_scheduler_itc_info{
	char *info;
}ncm_server_scheduler_itc_info_t;

/*!< @brief enum containing all the intern itc messages */
typedef enum ncm_server_scheduler_itc_msg_type_e
{
	ITC_NO_MESSAGE_SCHED = 0,
	ITC_UPDATE_SCHEDULER,							/*!< @brief intern message to update scheduler's session */
	ITC_CLOSE_SCHEDULER								/*!< @brief intern message to close the scheduler's session */
}ncm_server_scheduler_itc_msg_type_t;

/*!< @brief structure for the intern itc messages */
typedef struct ncm_scheduler_itc_msg
{
	ncm_server_scheduler_itc_msg_type_t type;
	union {
		ncm_server_scheduler_itc_info_t info;
	}data;

}ncm_server_scheduler_itc_msg_t;

/*! @} */ /* NCM_SERVER_SCHEDULER_STRUCTURES */


/*!
 * @defgroup NCM_SERVER NCM server scheduler API
 * @brief API of the NCM server.
 * @addtogroup NCM_SERVER_API
 * @{
 */



/*!
 * @brief create a scheduler session
 *
 *
 * @param[in] ctx			memory context
 * @param[out] sched_hdl    handle of the created scheduler's session
 *
 * @retval #NCM_STATUS_OK                    The scheduler's session was successfully created
 * @retval #NCM_STATUS_FAILURE     			 internal error
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 */
SYSTEM_STATUS ncm_server_scheduler_create( const SYSTEMUTIL_CTX_Context *ctx, ncm_scheduler_handle_t **sched_hdl);

#if 0
/* ADE : implementation of this method in a second time, not needed yet for initialisation reasons */
SYSTEM_STATUS ncm_server_scheduler_create_and_start_from_cfg_file(const SYSTEMUTIL_CTX_Context *ctx,
																  const char *cfg_file,
																  const char * thread_name,
																  ncm_scheduler_handle_t **sched_hdl );
#endif


/*!
 * @brief launch the scheduler, be aware that it is a blocking method !
 * Until you have not called ncm_server_scheduler_destroy(), it will consume the
 * calling thread.
 *
 * @param[in] sched_hdl				scheduler's handle
 *
 * @retval #NCM_STATUS_OK       The configuration has been closed with success.
 */
SYSTEM_STATUS ncm_server_scheduler_start(ncm_scheduler_handle_t *sched_hdl);

/*!
 * @brief stops the scheduler
 *
 * @param[in] sched_hdl				scheduler's handle
 *
 * @retval #NCM_STATUS_OK       	        The intern itc message was sent successfully
 * @retval #NCM_STATUS_FAILURE     	        internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_stop(const ncm_scheduler_handle_t *sched_hdl);


#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE

/*!
 * @brief stops the scheduler
 *
 * @param[in] sched_hdl				scheduler's handle
 * @param[in] windows_time_ms		windows time in millisecond
 *
 * @retval #NCM_STATUS_OK       	        The intern itc message was sent successfully
 * @retval #NCM_STATUS_INVALID_PARAMETER    invalid inbound parameter
 *
 */
SYSTEM_STATUS ncm_server_scheduler_set_windows_time(ncm_scheduler_handle_t *sched_hdl, int32_t windows_time_ms);

#endif

/*!
 * @brief destroy a scheduler's session
 * User need to delete all the alarms and file descriptors in the scheduler
 * before calling this method.
 *
 * @param[in] sched_hdl			handle of the scheduler
 *
 * @retval #NCM_STATUS_OK                    The session has been closed with success.
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 * @retval #NCM_STATUS_SESSION_BUSY			 file descriptor or alarm still registered in the scheduler
 * @retval #NCM_STATUS_FAILURE     			 internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_destroy(ncm_scheduler_handle_t *sched_hdl);


#ifndef NCM_SERVER_SCHEDULER_ALARMS_DESACTIVATE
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
 * @retval #NCM_STATUS_OK                    alarm correctly added
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 * @retval #NCM_STATUS_OVERFLOW              alarm queue is full
 * @retval #NCM_STATUS_FAILURE            	 internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_add_alarm(const ncm_scheduler_handle_t *sched_hdl,
											 int msec_timeout,
											 ncm_scheduler_alarm_cb alarm_callback,
											 uint32_t option_flags,
											 void * userctx,
											 ncm_server_scheduler_alarm_id * id);

/*!
 * @brief delete an alarm in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] id			  alarm link's id
 *
 * @retval #NCM_STATUS_OK                    alarm correctly deleted
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 * @retval #NCM_STATUS_FAILURE            	 internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_del_alarm(const ncm_scheduler_handle_t *sched_hdl,
											 ncm_server_scheduler_alarm_id id);


/*!
 * @brief reschedule an alarm in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] msec_timeout 	  timeout of the alarm
 * @param[in] id			  alarm link's id
 *
 * @retval #NCM_STATUS_OK                    alarm correctly deleted
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 * @retval #NCM_STATUS_NO_EXIST				 requested alarm not in the scheduler
 * @retval #NCM_STATUS_FAILURE            	 internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_reschedule_alarm(const ncm_scheduler_handle_t *sched_hdl,
													int msec_timeout,
													const ncm_server_scheduler_alarm_id id);

#endif

/*!
 * @brief add an fd_to_monitor in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] fd    		  file descriptor to monitor
 * @param[in] action_callback callback to be called when data available on fd
 * @param[in] userctx		  client's user context
 *
 * @retval #NCM_STATUS_OK                    fd correctly added
 * @retval #NCM_STATUS_ALREADY_DEFINED		 fd is already in the queue
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 * @retval #NCM_STATUS_OVERFLOW              fd_to_monitor queue is full
 * @retval #NCM_STATUS_FAILURE            	 internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_add_fd_to_monitor(ncm_scheduler_handle_t *sched_hdl,
													 int fd,
													 ncm_scheduler_fd_to_monitor_cb action_callback,
													 void * userctx);

/*!
 * @brief delete an fd_to_monitor in the scheduler
 *
 * @param[in] sched_hdl 	  handle of the scheduler
 * @param[in] fd    		  file descriptor of the node to delete
 *
 * @retval #NCM_STATUS_OK                    fd correctly deleted
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 * @retval #NCM_STATUS_FAILURE            	 internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_del_fd_to_monitor(ncm_scheduler_handle_t *sched_hdl,
													 int fd);

#ifdef NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD

/*!
 * @brief add a group of file descriptors in the scheduler
 * The main property of a group-of-fd is that if one (or more) fd is activated,
 * the registered callback will ONLY be called ONCE !
 *
 * @param[in] sched_hdl 	  				 handle of the scheduler
 * @param[in] group_of_fd 	  				 pointer to the file descriptors array
 * @param[in] group_of_fd_length 	  		 size of the array of fd
 * @param[in] action_callback 	  		     callback to be called when data available on one of the fd belonging to the group
 * @param[in] userctx		  				 client's user context
 * @param[out] fd_group_id 	  				 returned id of the group of file descriptor
 *
 * @retval #NCM_STATUS_OK                    group of fd correctly deleted
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 * @retval #NCM_STATUS_FAILURE            	 internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_add_group_of_fd( ncm_scheduler_handle_t *sched_hdl,
													int *group_of_fd,
													size_t group_of_fd_length,
													ncm_scheduler_fd_to_monitor_cb action_callback,
													void * userctx,
													ncm_server_scheduler_group_of_fd_id * fd_group_id);


/*!
 * @brief delete an group of file descriptors in the scheduler
 * no one of the fd contained by the identified group will remain after this call
 *
 * @param[in] sched_hdl 	  				 handle of the scheduler
 * @param[in] fd_group_id 	  				 id of the group of file descriptor
 *
 * @retval #NCM_STATUS_OK                    group of fd correctly deleted
 * @retval #NCM_STATUS_INVALID_PARAMETER     invalid inbound parameter
 * @retval #NCM_STATUS_FAILURE            	 internal error
 *
 */
SYSTEM_STATUS ncm_server_scheduler_del_group_of_fd( ncm_scheduler_handle_t *sched_hdl,
													ncm_server_scheduler_group_of_fd_id fd_group_id);



#endif /* NCM_SERVER_SCHEDULER_HANDLE_GROUP_OF_FD */

/*! @} */ /* NCM_SERVER */

#endif
