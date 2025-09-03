/****************************************************************************
 *  Copyright (c) 2006-2008, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: ntimer.h $
 *  $brcm_Revision: cnovak_NDS_HDI4_M3/1 $
 *  $brcm_Date: 8/28/08 10:11a $
 *
 *  Module Description:
 *  Definition of a Nexus timer scheduler
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/base/ntimer.h $
 * 
 * cnovak_NDS_HDI4_M3/1   8/28/08 10:11a cnovak
 * CSP179514: Initial Revision.
 * 
 ***************************************************************************/

#ifndef _NTIMER_H_
#define _NTIMER_H_

typedef struct NTIMER_P_TimerObject *NTIMER_TimerHandle;

/****************************************************************************
    Timer callback prototype
****************************************************************************/
typedef void (*NTIMER_Callback)(void *context, int param); 

/****************************************************************************
    Initialize the timer module
****************************************************************************/
HDI_STATUS
NTIMER_Init(void);

/****************************************************************************
    Schedule a timer callback
****************************************************************************/
NTIMER_TimerHandle
NTIMER_ScheduleTimer(unsigned msDelay, NTIMER_Callback callback, void *context, int param);

/****************************************************************************
    Cancel a timer
****************************************************************************/
void
NTIMER_CancelTimer(NTIMER_TimerHandle hTimer);


#endif


