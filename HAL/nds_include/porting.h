#ifndef PORTING_H
#define PORTING_H

#include "xporting.h"
/*
 * System dependent definitions
 */
#define NDS_OS_MAX_TASK 16
#define NDS_MAX_TASK 16

typedef void NDS_OS_MAIN_FUNCTION (void *);       /* typedef for declaration of task entry point */
/*#define QUEUE_ITEM_SIZE    sizeof(void *)*/

enum
{
/* Priorities Indexes Reserved for Use in Verifier Tasks */
   NDS_OS_PRIORITY_00 = 0,               /* must be */
   NDS_OS_PRIORITY_01,
   NDS_OS_PRIORITY_02,
   NDS_OS_PRIORITY_03,
   NDS_OS_PRIORITY_04,
   NDS_OS_PRIORITY_05,
   NDS_OS_PRIORITY_06,
   NDS_OS_PRIORITY_07,
/* End Indexes Reserved for Use in Verifier Tasks */

/* Priorities Indexes Reserved for Use in Metadata Tasks */
   NDS_OS_PRIORITY_08,
   NDS_OS_PRIORITY_09,
   NDS_OS_PRIORITY_10,
   NDS_OS_PRIORITY_11,
/* End Indexes Reserved for Use in Metadata Tasks */

/* Priorities Indexes Reserved for Use in Other NDS Tasks */
   NDS_OS_PRIORITY_12,
   NDS_OS_PRIORITY_13,
   NDS_OS_PRIORITY_14,
   NDS_OS_PRIORITY_15
};

int NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len);

#define NDS_OS_CreateProcess    X_NDS_OS_CreateProcess 

#define NDS_OS_Send_Message     X_NDS_OS_Send_Message

#define NDS_OS_Get_Message      X_NDS_OS_Get_Message

#define NDS_OS_Send_MessageEx   X_NDS_OS_Send_MessageEx

#define NDS_OS_Get_MessageEx    X_NDS_OS_Get_MessageEx

#define NDS_OS_CreateSemaphore  X_NDS_OS_CreateSemaphore

#define NDS_OS_DestroySemaphore X_NDS_OS_DestroySemaphore

#define NDS_OS_ReleaseSemaphore X_NDS_OS_ReleaseSemaphore

#define NDS_OS_RequestSemaphore X_NDS_OS_RequestSemaphore

#define NDS_OS_Enter_Critical   X_NDS_OS_Enter_Critical

#define NDS_OS_Exit_Critical    X_NDS_OS_Exit_Critical

#define NDS_OS_Time_Tick_Per_Sec X_NDS_OS_Time_Tick_Per_Sec

#define NDS_OS_Time_Delay        X_NDS_OS_Time_Delay

#define NDS_OS_Get_Time_In_Ticks X_NDS_OS_Get_Time_In_Ticks


/* Extended portion for XSI engine timer service implementation */

#define NDS_OS_TIMER_WAIT_FOREVER		0xFFFFFFFF

void *NDS_OS_Create_Timer_Object(void);
unsigned long NDS_OS_Get_Time_In_Mseconds(void);
int NDS_OS_Wait_On_Timer_Object(void *tobj, unsigned long period);
int NDS_OS_Abort_Timer_Object(void *tobj);

#endif
