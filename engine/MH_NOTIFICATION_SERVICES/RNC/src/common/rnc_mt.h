/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef RNC_MT_H_
#define RNC_MT_H_

#include <time.h>
#include "rnc_main.h"
#include "rnc_msg.h"
#include "systemutil_ctx.h"

/*
define USE_NATIVE_ALLOCATES_MEMORY for check memory leak with valgrind 
DEBUGGER="valgrind -v --leak-check=full --track-origins=yes" run.sh
*/
/* #define USE_NATIVE_ALLOCATES_MEMORY */
/** @cond PRIVATE_API */


/** Delayed call handle */
typedef uint32_t RNC_MT_DELAYED_CALL_H;
#define RNC_MT_DELAYED_CALL_NULL ((RNC_MT_DELAYED_CALL_H)0U)

#define RNC_MT_MAX_DELAY_MS	0x7FFFFFFF

/** @brief A function that will be called from TMC's thread
	@param[in] data - user data
	@param[in] dataLen - len of data buffer if CallByVal or sizeof(void*) if CallByRef
*/
typedef void (*RNC_MT_CB)(void *data, size_t dataLen);

/** @brief Prototype for user function that is called when poll() exits
	@param[in] fd - file descriptor on which poll exits
	@param[in] revents - the 'revents' as returned from poll() will not be passed for now. temp changed to macth Jungo sugnature
	@param[in] data - user data
*/
typedef void (*RNC_MT_POLL_CB)(int fd, const void *data);

typedef SYSTEM_STATUS (*RNC_MT_ASYNC_CB)(void *data);
/*===========================================================================*/
/**  @brief Initialize the RNC main task module.

  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MT_Init(SYSTEMUTIL_CTX_Context* context);

/*===========================================================================*/
/**  @brief Terminate the TMC main task module.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MT_Term(void);

#if NEED_THIS
/*===========================================================================*/
/** @brief Returns time stamp of current main loop
  *	@retval read only timespec object
  */
/*===========================================================================*/
const struct timespec* RNS_MT_GetLoopTime(void);
#endif

/*===========================================================================*/
/** @brief Call user function from MainThread 
	@param[in] cb - func to be called
	@param[in] data - pointer to be passed as the argument for 'func'
	@retval RNC_STAT_OK on success
	@retval other on error

	@note allowed to be called from any thread
*/
SYSTEM_STATUS RNC_MT_CallByRef(RNC_MT_CB cb, const void *data);
/*===========================================================================*/
/** @brief Call user function from MainThread this variant copies the given data and calls the user
		function providing the user data from within MainThread memory.
		The User must take into account alignment issues.
	@param[in] cb - func to be called
	@param[in] data - data to be copied
	@param[in] dataLen - size in bytes to copy
	@retval RNC_STAT_OK on success
	@retval other on error

	@note allowed to be called from any thread
*/
SYSTEM_STATUS RNC_MT_CallByVal(RNC_MT_CB cb, const void *data, size_t dataLen);

SYSTEM_STATUS RNC_MT_SetTerminateCallback(RNC_MT_CB cb, const void *data, size_t dataLen);

/*===========================================================================*/
/** @brief Call user function from MT. This is a variant of RNC_MT_CallByRef() that calls 
		the user func only after given delay.
	@param[in] cb - func to be called
	@param[in] data - pointer to be passed as the argument for 'func'
	@param[in] delayMs - delay in milliseconds
	@param[out] pDelayH - handle. If delayMs equals zero this parameter is ignored.
	@retval RNC_STAT_OK on success
	@retval other on error

	@note allowed to be called only within RNC thread unless delayMs equals zero
*/
SYSTEM_STATUS RNC_MT_DelayedCallByRef(RNC_MT_CB cb, const void *data, uint32_t delayMs, RNC_MT_DELAYED_CALL_H *pDelayH);

#if NEED_THIS
/** @brief Calls user function from MT. In this variant the user function will be called only
		after specified delay.
	@param[in] cb - user func
	@param[in] data - data to copy
	@param[in] dataLen - data length in bytes
	@param[in] delayMs - delay in milliseconds
	@param[in] pDelayH - handle that can be used in order to cancel the call before it executed
		If delayMs equals zero this parameter is ignored.
	@retval RNC_STAT_OK on success
	@retval other on error

	@note allowed to be called only within RNC thread unless delayMs equals zero
*/
SYSTEM_STATUS RNC_MT_DelayedCallByVal(RNC_MT_CB cb, const void *data, size_t dataLen, uint32_t delayMs, /* out */ RNC_MT_DELAYED_CALL_H *pDelayH);
#endif

/** @brief Cancels a delayed call
	@param[in] delayH - pointer to handle of delayed call
	@retval RNC_STAT_OK on success
	@retval other on error
*/
void RNC_MT_DelayedCallCancel(RNC_MT_DELAYED_CALL_H *delayH, bool isTerm);
/** @brief Adds fd to be polled by MainThread if fd exists, adds the events to the entry
		and overrides the CB and data
	@param[in] fd - file descriptor
	@param[in] events - event mask to be used. System errors events should be added explicitly to mask, otherwise there are discarded.
				POLLIN - There is data to read.
				POLLPRI - There is urgent data to read (e.g., out-of-band data on TCP socket; pseudo-terminal master in packet mode has seen state change in slave).
				POLLOUT - Writing now will not block.
				POLLRDHUP (since Linux 2.6.17) - Stream socket peer closed connection, or shut down writing half of connection. The _GNU_SOURCE feature test macro must be defined in order to obtain this definition.
				POLLERR - Error condition (output only).
				POLLHUP - Hang up (output only).
				POLLNVAL - Invalid request: fd not open (output only).
	@param[in] pollCb - CB to be called when poll() exits and revents is not zero
	@param[in] data - pointer to user data
	@retval RNC_STAT_OK on success
	@retval other on error
*/
SYSTEM_STATUS RNC_MT_PollAdd(int fd, short events, RNC_MT_POLL_CB pollCb, void *data);

/*===========================================================================*/
/** @brief Removes events on FD, from MT polling list
	@param[in] fd - file descriptor
	@param[in] events - event masks to be removed from polling, -1 indicates remove the poll entry entirely
	@retval RNC_STAT_OK on success
*/
void RNC_MT_PollRemove(int fd, short events);
/*===========================================================================*/
int RNC_MT_IsFirstInit(void);
/*===========================================================================*/
SYSTEM_STATUS RNC_MT_Deasnychronize_debug(RNC_MT_ASYNC_CB cb, void *data, const char * funcName);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) && !(defined(DIAG_LOG_NDEBUG) || defined(__DIAG_LOG_NDEBUG))
#define RNC_MT_Deasnychronize(cb, data) RNC_MT_Deasnychronize_debug(cb, data, #cb)
#else
#define RNC_MT_Deasnychronize(cb, data) RNC_MT_Deasnychronize_debug((cb), (data), "unknown")
#endif
#endif /*RNC_MT_H_*/
