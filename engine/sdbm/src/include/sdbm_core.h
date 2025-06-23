/*******************************************************************************
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************/

/*! \file sdbm_core.h
 *  \brief Service Database Manager core module.
 *
 *  This module is responsible for creating and managing the SDBM task and
 *  semaphore as well
 *
 *  \author RavichandranR
 */


#ifndef _SDBMCORE_H_
#define _SDBMCORE_H_


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define SDBMQ_SIZE              (20)
#define SDBMSTACK_SIZE          (8000)
#define SDBMTASK_PRIORITY       (224)
#define SDBM_EV_SYNC_RETURN     (0x12345678)


/*******************************************************************************
 *                            Typedef structures                               *
 ******************************************************************************/

/* semaphore's event control block */
typedef OS_EVENT* SDBM_MUTEX_HANDLE;

typedef struct _SE_EVENTHDL_
{
    ULONG event;
    ULONG event_mask;
    STATUS (*Handler) (ULONG event, void *payload);
} SDBMEVENTHDL;


/*******************************************************************************
 *                   Public Function Prototypes (Intra Module)                 *
 ******************************************************************************/

/*! \brief This funtion will create a task for SDBManager
 *  \param[in] void none
 *  \retval void
 */
void SDBMCORE_CreateOSTask (void);

/*! \brief This funtion resposible for selfposting
 *  \param[in] event Pointer to Client specific parameters.
 *  \param[in] payload Pointer to payload
 *  \param[in] payload_length Length of payload.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMCORE_SendSelfEvent (ULONG event, void *payload, USHORT payload_length);

/*! \brief Creates the semaphore
 *  \param[out] mutex_lock Handle to the mutex.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMCORE_CreateMutexLock (SDBM_MUTEX_HANDLE *mutex_lock);

/*! \brief Acquires the semaphore
 *  \param[in] mutex_lock Handle to the mutex.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMCORE_LockMutex (SDBM_MUTEX_HANDLE mutex_lock);

/*! \brief Releases the semaphore
 *  \param[in] mutex_lock Handle to the mutex.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMCORE_UnLockMutex (SDBM_MUTEX_HANDLE mutex_lock);

#endif /* _SDBM_TASK_H_ */

