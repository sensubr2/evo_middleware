/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 19
*/

/*
FOS header file for the processes and pids helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XPROC_H__
#define __NDS_OSI_XPROC_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/types.h>

/* Definitions and types. */
/* Process and Thread State Definitions definitions. */
#define XPROC_STATE_UNKNOWN     (0U)
#define XPROC_STATE_RUNNABLE    (1U)
#define XPROC_STATE_ZOMBIE      (2U)

int32_t xproc_get_pids(pid_t *buf,
                       uint32_t bufSize,
                       uint32_t *numProcs);

int32_t xproc_get_proc_info(pid_t pid,
                            uint8_t *nameBuf,
                            uint32_t nameBufLen,
                            uint32_t *tidBuf,
                            uint32_t tidBufLen,
                            uint32_t *procState,
                            uint32_t *nameLen,
                            uint32_t *numThreads);

/* Thread Scheduling Policy Definitions definitions. */
#define XPROC_SCHED_POLICY_UNKNOWN    (0U)
#define XPROC_SCHED_POLICY_RR         (1U)
#define XPROC_SCHED_POLICY_FIFO       (2U)
#define XPROC_SCHED_POLICY_OTHER      (3U)

int32_t xproc_get_thread_info(pid_t pid,
                              uint32_t tid,
                              uint32_t *threadState,
                              uint8_t *priorityKnown,
                              int *priority,
                              int *policy);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XPROC_H__ */
/* End of File. */
