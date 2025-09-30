/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/*	PAN works in a 'single-threaded' environment. It implies that all meaningful 
	actions should be done within a single thread. This H file exposes the 
	capabilities of the module responsible for the management of PAN's thread.

	MT - throughout this file MT stands for Main Thread and relates to PAN's thread
*/

#ifndef PAN_MT_H
#define PAN_MT_H


/*****************************************************************************\
  Include files
\*****************************************************************************/

#include "pan_common.h"
#include <stdbool.h>

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/** Delayed call handle */
typedef uint32_t PAN_MT_DELAYED_CALL_H;
#define PAN_MT_DELAYED_CALL_NULL ((PAN_MT_DELAYED_CALL_H)0U)

/** @brief A function that will be called from PAN's thread
	@param[in] data - user data
*/
typedef void (*PAN_MT_CB)(void *data);

typedef SYSTEM_STATUS (*PAN_MT_ASYNC_CB)(void *data);

/** @brief Prototype for user function that is called when poll() exits
	@param[in] fd - file descriptor on which poll exits
	@param[in] data - user data

	@note Current implementation does not report 'events' only because lack of 
	such a requirement.
*/
typedef void (*PAN_MT_POLL_CB)(int fd, const void *data);

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

/** @brief Initialize module
	@retval PAN_STATUS_OK on success
	@retval PAN_MT_STATUS_ALREADY_INITIALIZED if module has been already initialized.
	In such a case the caller should not call PAN_MT_Term.

	May be called several times
	thread UNSAFE
*/
SYSTEM_STATUS PAN_MT_Init(void);

/** @brief Calls PAN-MT to start processing on current thread
	@param fdata - object that will be signaled to indicate the loop started 
	@retval PAN_STATUS_OK on success - exists when PAN-MT exits

	May be called only once in a process
	thread UNSAFE
*/
SYSTEM_STATUS PAN_MT_InitOnCurrentThread(void);

/** @brief Terminate module

	@note must not be called from Panorama's thread
	@note block until MT is closed (join)
*/
void PAN_MT_Term(void);

/** @brief Stop MT, as part of termination

	@note must be called from Panorama's thread, only after panorama is down
*/
void PAN_MT_StopForTerm(void);

/** @brief Call user function from MT 
	@param[in] cb - func to be called
	@param[in] data - pointer to be passed as the argument for 'func'
	@retval PAN_STAT_OK on success
	@retval other on error

	@note allowed to be called from any thread
*/
SYSTEM_STATUS PAN_MT_CallByRef_debug(PAN_MT_CB cb, const void *data, const char * func_name);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) && !(defined(DIAG_LOG_NDEBUG) || defined(__DIAG_LOG_NDEBUG))
#define PAN_MT_CallByRef(cb, data) PAN_MT_CallByRef_debug((cb), (data), #cb)
#else
#define PAN_MT_CallByRef(cb, data) PAN_MT_CallByRef_debug((cb), (data), "unknown")
#endif
/** @brief Call user function from MT this variant copies the given data and calls the user
		function providing the user data from within MT memory. The User must take into 
		account alignment issues.
	@param[in] cb - func to be called
	@param[in] data - data to be copied
	@param[in] dataLen - size in bytes to copy
	@retval PAN_STAT_OK on success
	@retval other on error

	@note allowed to be called from any thread
*/
SYSTEM_STATUS PAN_MT_CallByVal_debug(PAN_MT_CB cb, const void *data, size_t dataLen, const char * func_name);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) && !(defined(DIAG_LOG_NDEBUG) || defined(__DIAG_LOG_NDEBUG))
#define PAN_MT_CallByVal(cb, data, dataLen) PAN_MT_CallByVal_debug((cb), (data), (dataLen), #cb)
#else
#define PAN_MT_CallByVal(cb, data, dataLen) PAN_MT_CallByVal_debug((cb), (data), (dataLen), "unknown")
#endif


/** @brief Call user function from MT. This is a variant of PAN_MT_CallByRef() that calls 
		the user func only after given delay.
	@param[in] cb - func to be called
	@param[in] data - pointer to be passed as the argument for 'func'
	@param[in] delayMs - delay in milliseconds
	@param[out] pDelayH - handle. If delayMs equals zero this parameter is ignored.
	@retval PAN_STAT_OK on success
	@retval other on error

	@note allowed to be called only within PAN thread unless delayMs equals zero
*/
SYSTEM_STATUS PAN_MT_DelayedCallByRef_debug(PAN_MT_CB cb, const void *data, uint32_t delayMs, PAN_MT_DELAYED_CALL_H *pDelayH, const char * func_name);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) && !(defined(DIAG_LOG_NDEBUG) || defined(__DIAG_LOG_NDEBUG))
#define PAN_MT_DelayedCallByRef(cb, data, delayMs, pDelayH) PAN_MT_DelayedCallByRef_debug((cb), (data), (delayMs), (pDelayH), #cb)
#else
#define PAN_MT_DelayedCallByRef(cb, data, delayMs, pDelayH) PAN_MT_DelayedCallByRef_debug((cb), (data), (delayMs), (pDelayH), "unknown")
#endif

/** @brief Calls user function from MT. In this variant the user function will be called only
		after specified delay.
	@param[in] cb - user func
	@param[in] data - data to copy
	@param[in] dataLen - data length in bytes
	@param[in] delayMs - delay in milliseconds
	@param[in] pDelayH - handle that can be used in order to cancel the call before it executed
		If delayMs equals zero this parameter is ignored.
	@retval PAN_STAT_OK on success
	@retval other on error

	@note allowed to be called only within PAN thread unless delayMs equals zero
*/
SYSTEM_STATUS PAN_MT_DelayedCallByVal_debug(PAN_MT_CB cb, const void *data, size_t dataLen, uint32_t delayMs, /* out */ PAN_MT_DELAYED_CALL_H *pDelayH, const char * func_name);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) && !(defined(DIAG_LOG_NDEBUG) || defined(__DIAG_LOG_NDEBUG))
#define PAN_MT_DelayedCallByVal(cb, data, dataLen, delayMs, pDelayH) PAN_MT_DelayedCallByVal_debug((cb), (data), (dataLen), (delayMs), (pDelayH), #cb)
#else
#define PAN_MT_DelayedCallByVal(cb, data, dataLen, delayMs, pDelayH) PAN_MT_DelayedCallByVal_debug((cb), (data), (dataLen), (delayMs), (pDelayH), "unknown")
#endif

/** @brief Cancels a delayed call
	@param[in] delayH - handle of delayed call
	@retval PAN_STAT_OK on success
	@retval other on error
*/
void PAN_MT_DelayedCallCancel(PAN_MT_DELAYED_CALL_H delayH);

/** @brief Adds fd to be polled by MT if fd exists, adds the events to the entry and overrides the CB and data
	@param[in] fd - file descriptor
	@param[in] events - event mask to be used. System errors events should be added explicitly to mask, otherwise there are discarded.
	@param[in] pollCb - CB to be called when poll() exits and events is not zero
	@param[in] data - pointer to user data
	@retval PAN_STAT_OK on success
	@retval other on error
*/
SYSTEM_STATUS PAN_MT_PollAdd(int fd, short events, PAN_MT_POLL_CB pollCb, void *data);

#ifdef PAN_CFG_USE_LIBCURL
/** @brief Removes events on FD, from MT polling list
	@param[in] fd - file descriptor
	@param[in] events - event masks to be removed from polling, -1 indicates remove the poll entry entirely
	@retval PAN_STAT_OK on success
*/
void PAN_MT_PollRemove(int fd, short events);

/** @brief Removes all poll registrations refer to given CB and data
	@param[in] cb - callback 
	@param[in] data - user data
	@retval PAN_STAT_OK on success
*/
void PAN_MT_PollRemoveByCbData(PAN_MT_POLL_CB cb, const void *data);
#endif
/** @brief Returns a delayed call that uses the specified CB and data
	@param[in] fd - file descriptor
	@retval PAN_MT_DELAYED_CALL_NULL if call not found
	@retval the handle
*/
PAN_MT_DELAYED_CALL_H PAN_MT_FindDelayedCallH(PAN_MT_CB cb, const void *data);

/** @brief Returns time stamp of current MT loop
	@retval read only timespec object
*/
const struct timespec* PAN_MT_GetLoopTime(void);

/** @brief Returns whether current context is MT
	
	There should be a very good reason to use this function
*/
int PAN_MT_InMT(void);

SYSTEM_STATUS PAN_MT_Deasnychronize_debug(PAN_MT_ASYNC_CB cb, void *data, const char * funcName);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) && !(defined(DIAG_LOG_NDEBUG) || defined(__DIAG_LOG_NDEBUG))
#define PAN_MT_Deasnychronize(cb, data) PAN_MT_Deasnychronize_debug((cb), (data), #cb)
#else 
#define PAN_MT_Deasnychronize(cb, data) PAN_MT_Deasnychronize_debug((cb), (data), "unknown")
#endif
/** @brief De-activates MT and locks all M2P calls, processing only if called within MT */
void PAN_MT_Deactivate(void);
#endif /* #ifndef PAN_MT_H */

