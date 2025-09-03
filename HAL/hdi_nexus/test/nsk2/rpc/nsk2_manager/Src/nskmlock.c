/*============================================================================
=  Copyright (c) 1995 - 2010 : NDS Limited
=
=  P R O P R I E T A R Y & C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied.
==============================================================================
=
=  Project Name :       NSK2
=  Component Name:      NSK Manager
=  File Name:           nskmlock.c
=  Author:              Michael Burns
=  Creation Date:       2 November 2009
=
=  Description:         NSK access request management           
=
============================================================================*/

/*lint -esym(750, C_NSKMLOCK) suppress lint information message that macro was not used */
#define C_NSKMLOCK

#include "nskmtyps.h"
#include "nskmproj.h"
#include "nskmdbg.h"
#include "porting.h"
#include "gskdefs.h"
#include "nskmldi.h"
#include "nskmapi.h"
#include "nsk2hdi.h"
#include "nskmlock.h"

/**********************/
/* Static Definitions */
/**********************/

typedef struct NSKM_ACCESS_RQST_T
{
   unsigned long lock_handle;
   unsigned int priority;
} NSKM_ACCESS_RQST_T;

typedef struct NSKM_ACCESS_RQST_RECORD_T
{
   NSKM_ACCESS_RQST_T rqst;
   NSKM_BOOLEAN       is_in_use;
} NSKM_ACCESS_RQST_RECORD_T;

/* An array of NSK access request records */
static NSKM_ACCESS_RQST_RECORD_T nskm_nsk_access_rqsts [NSKM_NSK_ACCESS_RQSTS_MAX];

/* The current priority of the access */
static unsigned int nskm_current_access_priority;

/* Handle of semaphore used for mutual exclusive access to lock control mechanism */
static void *nskm_lock_control_sem;

/********************************/
/* Prototypes of local routines */
/********************************/

static void NSKMLOCK_AssignLockHandle (unsigned long *lock_handle);

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLOCK_Init (void)
{
   int os_status;
   int i;

   for (i = 0; i < NSKM_NSK_ACCESS_RQSTS_MAX; ++i)
   {
      nskm_nsk_access_rqsts[i].is_in_use = NSKM_FALSE;
   }
   
   os_status = X_NDS_OS_CreateSemaphore (&nskm_lock_control_sem, 1);
   if (os_status == NDS_OS_STATUS_OK)
   {
      return NSKM_STATUS_OK;
   }
   
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKMLOCK_Init: ERROR UNABLE TO CREATE SEMAPHORE");
   #endif
   
   return NSKM_STATUS_FAILED;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLOCK_AddRequest (NSK2HDI_HANDLE nsk_handle, 
                                  unsigned int priority,
                                  NSKM_BOOLEAN is_locked,
                                  unsigned long *lock_handle)
{
   int os_status;
   unsigned int status;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKMLOCK_AddRequest Entry: priority=%u, is locked=%d", priority, is_locked);
   #endif
   
   os_status = X_NDS_OS_RequestSemaphore (nskm_lock_control_sem);
   if (os_status == NDS_OS_STATUS_OK)
   {
      int i;
      NSKMLOCK_AssignLockHandle (lock_handle);

      status = NSKM_ACCESS_RQST_OVERFLOW;
      for (i = 0; i < NSKM_NSK_ACCESS_RQSTS_MAX; ++i)
      {
         if (!nskm_nsk_access_rqsts[i].is_in_use)
         {
            nskm_nsk_access_rqsts[i].rqst.lock_handle = *lock_handle;
            nskm_nsk_access_rqsts[i].rqst.priority = priority;
            nskm_nsk_access_rqsts[i].is_in_use = NSKM_TRUE;
            status = NSKM_STATUS_OK;
            break;
         }
      }
      /* Execute flush command if NSK2 access is locked and this request has precedence */
      if ((status == NSKM_STATUS_OK) && is_locked && (priority > nskm_current_access_priority))
      {
         NSKMLDI_ExecuteFlushCommand (nsk_handle);
      }
      (void) X_NDS_OS_ReleaseSemaphore (nskm_lock_control_sem);
   }
   else
   {
      #ifdef NSKM_DEBUG_OUTPUT_ON
      NSKM_DebugPrintf ("NSKMLOCK_AddRequest: SEMAPHORE ERROR");
      #endif
      status = NSKM_STATUS_FAILED;
   }
    
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKMLOCK_AddRequest Exit:  priority=%u, is locked=%d, handle=%lx, stat=%x",
                     priority, is_locked, (status == NSKM_STATUS_OK)? *lock_handle : 0, status);
   #endif
   
   return status;
}

/* ---------------------------------------------------------------------------------------------- */

NSKM_BOOLEAN NSKMLOCK_IsReleaseRequired (void)
{
   int os_status;
   NSKM_BOOLEAN is_release_required = NSKM_FALSE;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKMLOCK_IsReleaseRequired Entry: current priority=%u",
                     nskm_current_access_priority);
   #endif
   
   os_status = X_NDS_OS_RequestSemaphore (nskm_lock_control_sem);
   if (os_status == NDS_OS_STATUS_OK)
   {
      int i;
      for (i = 0; i < NSKM_NSK_ACCESS_RQSTS_MAX; ++i)
      {
         if ((nskm_nsk_access_rqsts[i].is_in_use) &&
             (nskm_nsk_access_rqsts[i].rqst.priority > nskm_current_access_priority))
         {
            is_release_required = NSKM_TRUE;
            break;
         }
      }
      (void) X_NDS_OS_ReleaseSemaphore (nskm_lock_control_sem);
   }   

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKMLOCK_IsReleaseRequired Exit:  current priority=%u, release requested=%s",
                     nskm_current_access_priority, (is_release_required == NSKM_TRUE) ? "TRUE" : "FALSE");
   #endif
   
   return is_release_required;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLOCK_GetAccessPriority (unsigned long lock_handle, unsigned int *priority)
{
   int os_status;
   unsigned int return_status = NSKM_STATUS_FAILED;

   os_status = X_NDS_OS_RequestSemaphore (nskm_lock_control_sem);
   if (os_status == NDS_OS_STATUS_OK)
   {
      int i;

      for (i = 0; i < NSKM_NSK_ACCESS_RQSTS_MAX; ++i)
      {
         if ((nskm_nsk_access_rqsts[i].is_in_use) &&
            (nskm_nsk_access_rqsts[i].rqst.lock_handle == lock_handle))
         {
            *priority = nskm_nsk_access_rqsts[i].rqst.priority;
            return_status = NSKM_STATUS_OK;
            break;
         }
      }
      (void) X_NDS_OS_ReleaseSemaphore (nskm_lock_control_sem);
   }

   return return_status;
}

/* ---------------------------------------------------------------------------------------------- */

void NSKMLOCK_SetCurrAccessPriority (unsigned int priority)
{
   nskm_current_access_priority = priority;
}

/* ---------------------------------------------------------------------------------------------- */

void NSKMLOCK_GetCurrAccessPriority (unsigned int *curr_access_priority)
{
   *curr_access_priority = nskm_current_access_priority;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLOCK_RemoveRequest (unsigned long lock_handle)
{
   int os_status;
   unsigned int return_status = NSKM_STATUS_FAILED;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKMLOCK_RemoveRequest Entry: handle=%lx", lock_handle);
   #endif

   os_status = X_NDS_OS_RequestSemaphore (nskm_lock_control_sem);
   if (os_status == NDS_OS_STATUS_OK)
   {
      int i;
      
      for (i = 0; i < NSKM_NSK_ACCESS_RQSTS_MAX; ++i)
      {
         if ((nskm_nsk_access_rqsts[i].is_in_use) &&
             (nskm_nsk_access_rqsts[i].rqst.lock_handle == lock_handle))
         {
            nskm_nsk_access_rqsts[i].is_in_use = NSKM_FALSE;
            return_status = NSKM_STATUS_OK;
            break;
         }
      }
      (void) X_NDS_OS_ReleaseSemaphore (nskm_lock_control_sem);
   }
   else
   {
      #ifdef NSKM_DEBUG_OUTPUT_ON
      NSKM_DebugPrintf ("NSKMLOCK_RemoveRequest: SEMAPHORE ERROR");
      #endif
   }
 
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKMLOCK_RemoveRequest Exit:  handle=%lx, stat=%x", lock_handle, return_status);
   #endif
  
   return return_status;
}

/* ---------------------------------------------------------------------------------------------- */

static void NSKMLOCK_AssignLockHandle (unsigned long *lock_handle)
{
   enum { NSKM_LOCK_HANDLE_MIN = 1UL };
   static unsigned long nskm_lock_handle = NSKM_LOCK_HANDLE_MIN;
   *lock_handle = nskm_lock_handle++;
   if (nskm_lock_handle == NSKM_LOCK_HANDLE_MIN) /* Highly unlikely so just for completeness */
   {
      nskm_lock_handle++;  
   }
}

/* ---------------------------------------------------------------------------------------------- */

