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
=  File Name:           nskmnlock.h
=  Author:              Michael Burns
=  Creation Date:       2 November 2009
=
=  Description:         Header file that exports routines for managing NSK 
=                       access requests   
=
============================================================================*/

#ifndef H_NSKMLOCK
#define H_NSKMLOCK

unsigned int NSKMLOCK_Init (void);
unsigned int NSKMLOCK_AddRequest (NSK2HDI_HANDLE nsk_handle, 
                                  unsigned int priority,
                                  NSKM_BOOLEAN is_locked,
                                  unsigned long *lock_handle);
unsigned int NSKMLOCK_RemoveRequest (unsigned long lock_handle);
NSKM_BOOLEAN NSKMLOCK_IsReleaseRequired (void);
unsigned int NSKMLOCK_GetAccessPriority (unsigned long lock_handle, unsigned int *priority);
void NSKMLOCK_SetCurrAccessPriority (unsigned int priority);
void NSKMLOCK_GetCurrAccessPriority (unsigned int *curr_access_priority);

#endif /* #ifndef H_NSKMLOCK */
