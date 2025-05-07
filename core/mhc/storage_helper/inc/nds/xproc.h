/**
 ******************************************************************
 *
 * @file xproc.h
 *
 *
 *  P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with NDS Limited.
 *  Use of this material without an express licence from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 *
 ******************************************************************
 */
#ifndef _X_PROC_H_
#define _X_PROC_H_

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************\
  Include dependencies
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>
#include <sys/types.h>

/**************************/
/* Definitions and types. */
/**************************/

/**@name PROCESS STATES
* Definitions of Process States
*/
/*@{*/
#define XPROC_STATE_UNKNOWN (0)
#define XPROC_STATE_RUNNABLE (1)
#define XPROC_STATE_ZOMBIE (2)
/*@}*/

/**@name SCHEDULING MECHANISM
* Definitions of Scheduling Mechanism
*/
/*@{*/
#define XPROC_SCHED_POLICY_UNKNOWN   (0)
#define XPROC_SCHED_POLICY_RR    (1)
#define XPROC_SCHED_POLICY_FIFO  (2)
#define XPROC_SCHED_POLICY_OTHER (3)
/*@}*/

/**************************/
/*       Functions        */
/**************************/

int32_t xproc_get_pids (pid_t * buf, uint32_t bufSize, uint32_t * numProcs);

int32_t xproc_get_proc_info (pid_t pid,
			     uint8_t * nameBuf, uint32_t nameBufLen,
			     uint32_t * tidBuf, uint32_t tidBufLen,
			     uint32_t * procState, uint32_t * nameLen,
			     uint32_t * numThreads);

int32_t xproc_get_thread_info (pid_t pid, uint32_t tid,
			       uint32_t * threadstate,
			       uint8_t * priorityknown, int *priority,
			       int *policy);
#ifdef __cplusplus
};
#endif

#endif
