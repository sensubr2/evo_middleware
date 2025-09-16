/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/


#ifndef WATCHDOG_H
#define WATCHDOG_H

/** @addtogroup watchdog watchdog
 * @{
 */

/**
 *
 * @file   watchdog.h
 * @author Ariel Zentner
 * @date   Mon Dec 31 13:55:51 2007
 *
 * @brief  The watchdog keeps track of how much time each operation takes,
 * and raises an error if it took too long.

 * In order to do this it holds an array with an entry for each worker
 * thread (server). A server that wants to keep track of the amount of time operations
 * take should register with the watchdog, specifying the maximum amount of
 * time an operation should take.
 * The server shall call a watchdog function at the beginning of each operation
 * and at the end of it. If too much time elapses since the beginning of
 * operation call (and the end of operation call has not been called)
 * an assert is raised.
 * Most of the watchdog functions are called from the different thread's
 * contexts (NOT from the event manager, like other filters). The registeration
 * function is not protected by a semaphore because we rely on the INITERM
 * module to create all threads sequentially. The other functions don't need
 * protection either as each thread accesses a different entry in the array.
 * The threads write data in the array, and the event manager reads data
 * from the array (we don't use a semaphore to protect the read/write,
 * instead we use the right-most bit of the time to make sure that atomic
 * operations are not interrupted).
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "ms_port.h"		/*!< @brief for MS_PORT_THREAD_TYPE */
#include "event_mgr.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define WATCHDOG_WARN_TIME_FOR_FS_SERVER_OP 	 (250) /*!< @brief warn time
							 for fs_server operation */
#define WATCHDOG_ASSERT_TIME_FOR_FS_SERVER_OP 	 (500) /*!< @brief assert time
							 for fs_server operation */
#define WATCHDOG_WARN_TIME_FOR_MDI_SERVER_OP 	 (500) /*!< @brief warn time for mdi
							 server operation */
#define WATCHDOG_ASSERT_TIME_FOR_MDI_SERVER_OP 	 (1000) /*!< @brief assert time for mdi
							  server operation */

#define WATCHDOG_WARN_TIME_FOR_RANGE_SERVER_OP   (1000) /*!< @brief warn time for range
							  manager server operation */
#define WATCHDOG_ASSERT_TIME_FOR_RANGE_SERVER_OP (9000) /*!< @brief assert time for range
							  manager server operation */
#define WATCHDOG_WARN_TIME_FOR_CDI_SERVER_OP 	 (100) /*!< @brief warn time for cdi
							 server operation */
#define WATCHDOG_ASSERT_TIME_FOR_CDI_SERVER_OP 	 (500) /*!< @brief assert time for cdi
							 server operation */
#define WATCHDOG_WARN_TIME_FOR_CLIENT_NFY_OP 	 (1000) /*!< @brief warn time for client
							  notify operation */
#define WATCHDOG_ASSERT_TIME_FOR_CLIENT_NFY_OP 	 (2000) /*!< @brief assert time for client
							  notify operation */
#define	WATCHDOG_WARN_TIME_FOR_NETWORK_OP        (-1)  /*!< @brief warn time for network
							  send and receiv operations
							  Note: no wtachdog is needed for this thread
							  as the same mechanism is achieved by either set opt on the socket or by poll with timeout */
#define	WATCHDOG_ASSERT_TIME_FOR_NETWORK_OP	 (-1)  /*!< @brief asert time for network
							  send and receiv operations
							  Note: no wtachdog is needed for this thread
							  as the same mechanism is achieved by either set opt on the socket or by poll with timeout */
#define	WATCHDOG_WARN_TIME_FOR_NETWORK_ERROR_OP  (3500)  /*!< @brief warn time for network-errors
							  send operation
							  Note: Unlike other network-operations, on the operation of error-sending there is no timeout, hence watchdog is needed */
#define	WATCHDOG_ASSERT_TIME_FOR_NETWORK_ERROR_OP (4000) /*!< @brief asert time for network-errors
							  send operation
							  Note: Unlike other network-operations, on the operation of error-sending there is no timeout, hence watchdog is needed */
#define	WATCHDOG_WARN_TIME_FOR_ABR_OP	         (1000) /*!< @brief warn time for ABR-lib
							 interface operations */
#define	WATCHDOG_ASSERT_TIME_FOR_ABR_OP	         (2000) /*!< @brief assert time for ABR-lib
							 interface operations */
#define	WATCHDOG_WARN_TIME_FOR_DLI_OP	         (1000) /*!< @brief warn time for DLI
							 interface operations */
#define	WATCHDOG_ASSERT_TIME_FOR_DLI_OP	         (2000) /*!< @brief assert time for DLI
							 interface operations */
#define	WATCHDOG_WARN_TIME_FOR_DRM_OP	         (1000) /*!< @brief warn time for DRM-lib
							 interface operations */
#define	WATCHDOG_ASSERT_TIME_FOR_DRM_OP	         (2000) /*!< @brief assert time for DRM-lib
							 interface operations */
#define WATCHDOG_WARN_TIME_FOR_FLM_CALLBACK_OP 	 (3000) /*!< @brief warn time for FLM
						         callback to arrive */
#define WATCHDOG_ASSERT_TIME_FOR_FLM_CALLBACK_OP (120000) /*!< @brief assert time for FLM
							    callback to arrive
							    (2 minutes) */
#define WATCHDOG_WARN_TIME_FOR_DECODER_WRITER_OP (10000) /*!< @brief warn time for decoder writer op */

#define WATCHDOG_ASSERT_TIME_FOR_DECODER_WRITER_OP (50000) /*!< @brief assert time for decoder writer op */

#define WATCHDOG_WARN_TIME_FOR_GENERAL_OP 	 (500) /*!< @brief warn time for FLM
						         callback to arrive */
#define WATCHDOG_ASSERT_TIME_FOR_GENERAL_OP (1000) /*!< @brief assert time for FLM
							    callback to arrive
							    (2 minutes) */
#define WATCHDOG_WARN_TIME_FOR_SWESP_OP        (1000) /*!< @brief warn time for esp server  op */
#define WATCHDOG_ASSERT_TIME_FOR_SWESP_OP      (10000) /*!< @brief assert time for esp server op */


#ifdef __cplusplus

namespace MSCPP
{

class WATCHDOG
{

public:
/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/**
 * @brief Initialize the Watchdog.
 * This function is called from the Event Manager thread.
 *
 *
 * @return MS_STATUS_OK, MS_STATUS_ERROR
 */
static MS_STATUS Init(void);


/**
 * @brief Terminate the watchdog.
 *
 */
static void Term(void);


/**
 * @brief Register a thread with the watchdog.
 *
 * @param[in] thread_type Thread type for debug purpose.
 * @param[in] op_timeout_warning maximum time that an operation from this thread
 * should take, any longer and a warning will be printed.
 * @param[in] op_timeout_assert maximum time that an operation from this thread
 * should take, any longer will be considered a fatal error, and an Assert
 * will be raised.
 *
 * @return Watchdog handle, to be used by this server for all other watchdog
 * API functions. If this function fails, it will return -1.
 *
 * @note Although this function
 * is called from different threads, there is no semaphore protecting the array.
 * The reason for this is that we rely on the INITERM module to synchronize
 * all thread creations. For this to be true, each thread MUST call
 * WATCHDOG_RegisterThread BEFORE calling INITERM_ThreadIsUp.
 */
static int RegisterThread(
    _in_ MS_PORT_THREAD_TYPE 	thread_type,
    _in_ int                    op_timeout_warning,
    _in_ int                    op_timeout_assert);

/**
 * @brief Unregister watchdog events register already with watchdog
 * Unregister will remove thread name from the entry.
 * Any operation of BeginOp call will be cleared
 *
 * @param[in] handle handle returned from #WATCHDOG_RegisterThread
 * @return void
 */
static void UnRegisterThread(_in_ int handle );

/**
 * @brief Tells the watchdog to start watching. From this point the event
 * manager thread will periodically poll on the watchdog array to check that
 * operations are not exceeding their run time.
 *
 */
static void Run(void);

/**
 * @brief Tells the watchdog to stop watching. From this point the event
 * manager will no longer poll on the watchdog array.
 *
 */
static void Stop(void);

/**
 * @brief Tell watchdog that an operation is beginning. The watchdog will
 * record the start time of the operation, and periodically check to see
 * if it has completed in time.
 *
 * @param[in] handle handle returned from #WATCHDOG_RegisterThread.
 * @param[in] p_op_name pointer to static string of name of operation, used
 * for debug purpose.
 */
static void BeginOp(_in_ int   	 handle,
		    _in_ const char  	*p_op_name);

/**
 * @brief Tell watchdog that operation has ended.
 *
 * @param[in] handle handle returned from #WATCHDOG_RegisterThread.
 */
static void EndOp(_in_ int   handle);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

private:

/**
 * @brief Maximum number of threads supported by watchdog, this value needs to
 * enlarged  if more threads are added
 */
#define MAX_WATCHDOG_ENTRIES (120)

/**
 * @brief  Minimum time in milli seconds between eventmagr polls on the array.
 * This is too make sure that we don't wake up the event manager too often.
 */
#define MIN_TIME_BETWEEN_POLLS (100)

/**
 * @brief Time between Event Manager printouts. The event manager itself is not
 * watched over by the watchdog (it is used to watch the other threads). So we
 * periodically print an "I'm alive" message so that we can see in the log that
 * the event manager itself is still alive.
 */
#define TIME_BETWEEN_EVENT_MGR_PRINTS (30000)

#define MAX_OP_NAME (50)

/**
 * @brief A single entry in the watchdog module's array. An entry such as this
 * will be held for each thread registering with the watchdog.
 */
typedef struct _WATCHDOG_ENTRY
{
    const char  *p_thread_name; /*!< @brief name of thread, for debug prints */
    uint32_t     thread_id;     /*!< @brief id of thread, for debug prints */

    char         op_name[MAX_OP_NAME]; /*!< @brief name of operation, for debug prints */
    uint32_t     op_start_time; /*!< @brief start time of current operation,
                                  is valid only if rigtmost bit is 1*/
    int          op_timeout_warning; /*!< @brief max time for operation to end,
                                    if operation is running for longet than
                                    this time, a warning will be printed. */
    int          op_timeout_assert; /*!< @brief max time for operation to end,
                                    if operation is running for longet than
                                    this time, an Assert will be raised. */
    uint32_t     op_current_timeout_factor;  /*!< @brief multiply the min time to elapse
					       before next print by the current factor.
				               Grows exponentially for errors */
} WATCHDOG_ENTRY;

    static int PollingInterval; /*!< @brief holds the time period that the
				       event manager uses between polls */

    static XULONG WatchdogEventMgrHandle; /*!< @brief handle of event manager
					    registration */

    static XBOOL  WatchdogAssertsActive; /*!< @brief loaded from MS.CFG, if equals
					   false watchdog will warn instead of assert */

    static WATCHDOG_ENTRY Entries[MAX_WATCHDOG_ENTRIES]; /*!< @brief  array of all
							   thread entries  */

    static uint32_t LastEventMgrPrintTime; /*!< @brief records last printout
					     of event_mgr "I'm alive" message */


    static void WatchdogEventMgrCb(EVENTMGR_NFY_DATA data);


/** @} end addtogroup watchdog
 */
};
};
#endif

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
PUBFUNC int WATCHDOG_RegisterThread(
    _in_ MS_PORT_THREAD_TYPE    thread_type,
    _in_ int                    op_timeout_warning,
    _in_ int                    op_timeout_assert);

PUBFUNC void WATCHDOG_UnRegisterThread(_in_ int      handle);

PUBFUNC void WATCHDOG_BeginOp(_in_ int           handle,
                              _in_ const char   *p_op_name);

PUBFUNC void WATCHDOG_EndOp(_in_ int   handle);
#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* WATCHDOG_H */

