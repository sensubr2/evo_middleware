/*
* Copyright (c) Synamedia Limited 2019
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * xAppHelperThread.h
  * ============================
  */
#ifndef XAPPHELPERTHREAD_H
#define XAPPHELPERTHREAD_H

#include "xAppHelperApi.h"

  /**
    * @brief xapp_helperThreadCreate      creates thread.
    * @param threadPrio                 Priority of the Thread to be created.
    * @param threadName                 name of the Thread to be created.
    * @param startRoutine               start Routine of the Thread to be created.
    * @param threadArg                  Arguments passed to the Thread to be created.
    * @param threadId[out]              Output Param - Thread Id on Success.
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
   */
    XAPP_HELPER_API_STATUS xapp_helperThreadCreate (int threadPrio,
                                                              const char *threadName,
                                                              void *(*startRoutine) (void *arg),
                                                              void *threadArg, pthread_t *threadId);
  /**
    * @brief threadDestroy, destroys the specified Thread.
    * @param threadId - Thread Id which needs to be destroyed.
    * @return Returns XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
    */
XAPP_HELPER_API_STATUS xapp_helperThreadDestroy (pthread_t *threadId,
                                                           const char *threadName);

  /**
    * @brief getAbsTimeFromTimeout()   Convert ticks into absolute time.
    * @param timeoutTicks              Time out value in ticks.
    * @param pAbsTime[out]              return absolute time.
    * @return None.
    */
    void getAbsTimeFromTimeout(int timeoutTicks, struct timespec *pAbsTime);

#endif // XAPPHELPERTHREAD_H
