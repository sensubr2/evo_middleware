/**
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * 
 */

#ifndef SYSTEMUTIL_CMN_PRIVATE_H_
#define SYSTEMUTIL_CMN_PRIVATE_H_

#include <systemutil_thread.h>

/* Mutex lock Macros */

/* the LOCKED variable is a bool or an int, which can be tested upon function
   exit in order to call unlock if necessary */

#define SYSTEMUTIL_CMN_P_LockAndSet(MUTEX, LOCKED) { LOCKED = (SYSTEMUTIL_THR_MutexLock(MUTEX) == SYSTEMUTIL_STATUS_OK); }
#define SYSTEMUTIL_CMN_P_UnlockAndSet(MUTEX, LOCKED) { LOCKED = !(SYSTEMUTIL_THR_MutexUnlock(MUTEX) == SYSTEMUTIL_STATUS_OK); }
#define SYSTEMUTIL_CMN_P_UnlockIfSet(MUTEX, LOCKED) { if (LOCKED) { (void) SYSTEMUTIL_THR_MutexUnlock(MUTEX); } }

/* Miscellaneous macros */

#define SYSTEMUTIL_CMN_P_MIN(a, b) ((a < b) ? (a) : (b))

#endif         /* SYSTEMUTIL_CMN_PRIVATE_H_ */
