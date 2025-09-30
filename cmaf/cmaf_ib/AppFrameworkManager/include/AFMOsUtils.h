/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


#ifndef __AFMOSUTILS_H__
#define __AFMOSUTILS_H__

/*
 *==============
 * AFMOsUtils.h
 *==============
 * This module provides common OS utility functionality such as Message Queue
 * across Application Framework Manager Interfaces / Modules.
 */


#include <mqueue.h>
#include <QObject>
#include "AFMDefs.h"

namespace cmaf_appframeworkmgr
{
/**
 * @brief AFMOsUtils, provides common OS utility functionality such as Message Queue
 *        across Application Framework Manager Interfaces / Modules.
 */

class AFMOsUtils : public QObject {
    Q_OBJECT

public:
    AFMOsUtils();
    ~AFMOsUtils();

    /**
     * @brief initIPCUtil() - Initializes IPC Init for AppFrameworkManager Process
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    static eAFM_Status initIPCUtil(void);

    /**
    * @brief getIPCInitStatus() - returns IPCUtil Initiazation status
    * @param None
    * @return - True On IPCUtil_init is already Initilaized
    */
    static bool getIPCInitStatus() { return m_isIpcInitialized; }

    /**
     * @brief threadCreate, creates thread.
     * @param threadPrio - Priority of the Thread to be created.
     * @param threadName - name of the Thread to be created.
     * @param startRoutine - start Routine of the Thread to be created.
     * @param threadArg - Arguments passed to the Thread to be created.
     * @param threadId - Output Param - Thread Id on Success.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status threadCreate (int threadPrio, const char *threadName,
                                    void *(*startRoutine) (void *arg),
                                    void *threadArg, pthread_t *threadId);

    /**
     * @brief threadDestroy, destroys the specified Thread.
     * @param threadId - Thread Id which needs to be destroyed.
     * @param threadName - name of the Thread to be destroyed.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status threadDestroy (pthread_t *threadId,
                                    const char *threadName);

    /**
     * @brief msgQueueCreate, creates Message Queue that is used across App Framework Mgr.
     * @param msgQSvrIdx - Server Index for which Message Queue will be created.
     * @return Returns Message Queue Descriptor on Success & (mqd_t)-1 on failure.
     */
    mqd_t msgQueueCreate (eAFM_MsgQServerIndex msgQSvrIdx);

    /**
     * @brief msgQueueDestroy, destroys Message Queue that is used across App Framework Mgr.
     * @param msgQSvrIdx - Server Index for which Message Queue will be destroyed.
     * @param msgQDes - Pointer to Message Queue Descriptor to be destroyed.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status msgQueueDestroy (eAFM_MsgQServerIndex msgQSvrIdx,
                                        mqd_t *msgQDes);

    /**
     * @brief msgQueueOpen, Open Message Queue that is used across App Framework Mgr.
     * @param msgQSvrIdx - Server Index for which Message Queue will be opened.
     * @return Returns Message Queue Descriptor on Success & (mqd_t)-1 on failure.
     */
    mqd_t msgQueueOpen (eAFM_MsgQServerIndex msgQSvrIdx);

    /**
     * @brief msgQueueClose, closes Message Queue that is used across App Framework Mgr.
     * @param msgQDes - Pointer to Message Queue Descriptor to be closed.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status msgQueueClose (mqd_t *msgQDes);

    /**
     * @brief msgQueueSend, sends Message of Default Priority to App Framework Mgr Message Queue.
     * @param msgQDes - Message Queue Descriptor for which Message will be sent.
     * @param event - Event Data that needs to be sent
     * @param eventSize - Size of the Event
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status msgQueueSend (mqd_t msgQDes,
                                    tAFM_EventInfo *event,
                                    uint32_t eventSize);

    /**
     * @brief msgQueueSend, sends Message of Requested Priority to App Framework Mgr Message Queue.
     * @param msgQDes - Message Queue Descriptor for which Message will be sent.
     * @param event - Event Data that needs to be sent
     * @param eventSize - Size of the Event
     * @param eventPrio - Priority of the Event.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status msgQueueSend (mqd_t msgQDes,
                                    tAFM_EventInfo *event,
                                    uint32_t eventSize,
                                    uint32_t eventPrio);

    /**
     * @brief msgQueueReceive, receives Message of Default Priority from App Framework Mgr Message Queue.
     * @param msgQDes - Message Queue Descriptor for which Message will be received.
     * @param event - Event received
     * @param eventSize - Size of the Event to be received.
     * @return Returns Size of Message on Success & -1 on failure.
     */
    ssize_t msgQueueReceive (mqd_t msgQDes,
                                    char *event,
                                    uint32_t eventSize);

    /**
     * @brief msgQueueReceive, receives Message of requested Priority from App Framework Mgr Message Queue.
     * @param msgQDes - Message Queue Descriptor for which Message will be received.
     * @param event - Event received
     * @param eventSize - Size of the Event to be received.
     * @param eventPrio - Priority of the Event received.
     * @return Returns Size of Message on Success & -1 on failure.
     */
    ssize_t msgQueueReceive (mqd_t msgQDes,
                                    char *event,
                                    uint32_t eventSize,
                                    uint32_t *eventPrio);

private:
    int             m_schedPolicy; // Sched Policy of threads Created
    static bool     m_isIpcInitialized; // Variable holding IPCUtil Init Initialization status
};

}

#endif /* __AFMOSUTILS_H__ */
