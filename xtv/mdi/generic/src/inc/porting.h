#ifndef PORTING_H
#define PORTING_H

#include "xporting.h"
/*
 * System dependent definitions
 */
#define NDS_OS_STATUS_OK            0
#define NDS_OS_STATUS_FAIL          1
#define NDS_OS_UNKNOWN_PROCESS		2

#define NDS_OS_INVALID_PROCESS_HANDLE 0xFFFFFFFF
#define TASK_EXIT_CODE 8

typedef void NDS_OS_MAIN_FUNCTION (void *);       /* typedef for declaration of task entry point */

enum
{
   NDS_OS_PRIORITY_00 = 0,               /* must be */
   NDS_OS_PRIORITY_01,
   NDS_OS_PRIORITY_02,
   NDS_OS_PRIORITY_03,
   NDS_OS_PRIORITY_04,
   NDS_OS_PRIORITY_05,
   NDS_OS_PRIORITY_06,
   NDS_OS_PRIORITY_07,
   NDS_OS_PRIORITY_08,
   NDS_OS_PRIORITY_09,
   NDS_OS_PRIORITY_10,
   NDS_OS_PRIORITY_11,
   NDS_OS_PRIORITY_12,
   NDS_OS_PRIORITY_13,
   NDS_OS_PRIORITY_14,
   NDS_OS_PRIORITY_15,
   NDS_OS_PRIORITY_16,
   NDS_OS_PRIORITY_17,
   NDS_OS_PRIORITY_18,
   NDS_OS_PRIORITY_19,
   NDS_OS_PRIORITY_20,
   NDS_OS_PRIORITY_21,
   NDS_OS_PRIORITY_22,
   NDS_OS_PRIORITY_23,
   NDS_OS_PRIORITY_24,
   NDS_OS_NUM_PRIORITIES      /* number of priorities defined */
};

/**
* NOTE : Currently, MDI task got created using the API "NDS_OS_CreateProcess" that is
* defined in the verifier, If the verifier moves to posix call for task operation by
* bypassing the uCos wrapper. Box crash is obserbed during recording because the task
* entry is not present in the uCos lookup table, and validation of the task-id
* is going wrong because of the priority change in the XTVFS.
*
* To overcome the above issue, NDS OS fn call are kept in a header file porting.h,
* so preprocessor will replace all the fn names in preprocess level and OS function
* will directly call middleware call rather than going throught verifier call.
*/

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

/**************************************************/
/**************************************************/
/*     This functions are for future use only     */
/**************************************************/
/**************************************************/



/* Extended portion for XSI engine timer service implementation */

#define NDS_OS_TIMER_WAIT_FOREVER		0xFFFFFFFF

int NDS_OS_Create_Timer_Object(void **timer_object);
unsigned long NDS_OS_Get_Time_In_Mseconds(void);
int NDS_OS_Wait_On_Timer_Object(void *tobj, unsigned long period);
int NDS_OS_Abort_Timer_Object(void *tobj);
int NDS_OS_Destroy_Timer_Object(void *tobj);


void *NDS_OS_X_Malloc(unsigned long size);
void NDS_OS_X_Free(void* item);
void NDS_OS_X_DebugPrintLine(char *module_string, char *buffer);

#endif /* PORTING_H */

