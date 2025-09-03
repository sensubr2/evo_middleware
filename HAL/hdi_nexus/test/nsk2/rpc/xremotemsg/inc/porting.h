/***************************************************************************
 *     Copyright (c) 2005, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: $
 * $brcm_Revision: $
 * $brcm_Date:$
 *
 * Module Description: This file was obtained from NDS.
 * 
 * Revision History:
 *
 * $brcm_Log: $
 *
 *
 ***************************************************************************/
#ifndef __PORTING_H__
#define __PORTING_H__


/*
 * System dependent definitions
 */
#define NDS_OS_STATUS_OK            0
#define NDS_OS_STATUS_FAIL          1

typedef void NDS_OS_MAIN_FUNCTION (void *);       /* typedef for declaration of task entry point */
/*#define QUEUE_ITEM_SIZE    sizeof(void *)*/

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
   NDS_OS_PRIORITY_25,
   NDS_OS_PRIORITY_26,
   NDS_OS_PRIORITY_27,
   NDS_OS_PRIORITY_28,
   NDS_OS_PRIORITY_29,
   NDS_OS_PRIORITY_30,
   NDS_OS_PRIORITY_31,
   NDS_OS_PRIORITY_32,
   NDS_OS_PRIORITY_33,
   NDS_OS_PRIORITY_34,
   NDS_OS_PRIORITY_35,
   NDS_OS_PRIORITY_36,
   NDS_OS_PRIORITY_37,
   NDS_OS_PRIORITY_38,
   NDS_OS_PRIORITY_39,
   NDS_OS_PRIORITY_40,
   NDS_OS_PRIORITY_41,
   NDS_OS_PRIORITY_42,
   NDS_OS_PRIORITY_43,
   NDS_OS_PRIORITY_44,
   NDS_OS_PRIORITY_45,
   NDS_OS_PRIORITY_46,
   NDS_OS_PRIORITY_47,
   NDS_OS_PRIORITY_48,
   NDS_OS_PRIORITY_49,
   NDS_OS_PRIORITY_50,
   NDS_OS_PRIORITY_51,
   NDS_OS_PRIORITY_52,
   NDS_OS_PRIORITY_53,
   NDS_OS_PRIORITY_54,
   NDS_OS_PRIORITY_55,
   NDS_OS_PRIORITY_56,
   NDS_OS_PRIORITY_57,
   NDS_OS_PRIORITY_58,
   NDS_OS_PRIORITY_59,
   NDS_OS_PRIORITY_60,
   NDS_OS_PRIORITY_61,
   NDS_OS_PRIORITY_62,
   NDS_OS_PRIORITY_63,
   NDS_OS_PRIORITY_64,
   NDS_OS_PRIORITY_65,
   NDS_OS_PRIORITY_66,
   NDS_OS_PRIORITY_67,
   NDS_OS_PRIORITY_68,
   NDS_OS_PRIORITY_69,
   NDS_OS_PRIORITY_70,
   NDS_OS_PRIORITY_71,
   NDS_OS_PRIORITY_72,
   NDS_OS_PRIORITY_73,
   NDS_OS_PRIORITY_74,
   NDS_OS_PRIORITY_75,
   NDS_OS_PRIORITY_76,
   NDS_OS_PRIORITY_77,
   NDS_OS_PRIORITY_78,
   NDS_OS_PRIORITY_79,
   NDS_OS_PRIORITY_80,
   NDS_OS_PRIORITY_81,
   NDS_OS_PRIORITY_82,
   NDS_OS_PRIORITY_83,
   NDS_OS_PRIORITY_84,
   NDS_OS_PRIORITY_85,
   NDS_OS_PRIORITY_86,
   NDS_OS_PRIORITY_87,
   NDS_OS_PRIORITY_88,
   NDS_OS_PRIORITY_89,
   NDS_OS_PRIORITY_90,
   NDS_OS_PRIORITY_91,
   NDS_OS_PRIORITY_92,
   NDS_OS_PRIORITY_93,
   NDS_OS_PRIORITY_94,
   NDS_OS_PRIORITY_95,
   NDS_OS_PRIORITY_96,
   NDS_OS_PRIORITY_97,
   NDS_OS_PRIORITY_98,
   NDS_OS_PRIORITY_99,
   NDS_OS_LASTPRIORITY = NDS_OS_PRIORITY_99
};


/*
 * System dependent functions
 */

/**************************************************
 *    NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * priority_index is an index in priority list so ECM task will have highest
 * priority.
 **************************************************
 * Parameters  process_abbrivation  - Identifier of process
 *             task_main_function   - Pointer to verifier task main function
 *                                     If in used OS task entry point has another
 *                                     format porting implementation has to create glue
 *                                     that calls this function.
 *             priority_index       - index of priority allows to avoid dependents of verifier
 *                                     from the priorities scale used by OS.
 *             stack_size           - stack_size in bytes
 *             queue_size           - queue size in number of items.
 *             queue_item_size      - length of each queue item.
 *             process_handle       - pointer memory to store process handle.
 *
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if task was successfully created
 *  NDS_OS_STATUS_FAIL  - if task was not created for any reason.
 */

int NDS_OS_CreateProcess (char                  *process_abbrivation,
                             NDS_OS_MAIN_FUNCTION  *task_main_function,
                             int                   priority_index,
                             unsigned long                 stack_size,
                             unsigned long                 queue_size,
                             int                   queue_item_size,
                             unsigned long                 *process_handle);

/**************************************************
 *   NDS_OS_Send_Message
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was successfully sent
 *  NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int NDS_OS_Send_Message (unsigned long process_handle, unsigned long message);

/**************************************************
 *   NDS_OS_Get_Message
 **************************************************
 * Receives message sent to the process defined by process_handle.
 * It is a blocking call, returns only when message is received.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was received
 *  NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int NDS_OS_Get_Message  (unsigned long process_handle, unsigned long *message);


/**************************************************
 *   NDS_OS_CreateSemaphore
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *             init_val   - value of semaphore ??counter?? in init time.
 *                            0 - create semaphore as locked.
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if semaphore was successfully created
 *  NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
int NDS_OS_CreateSemaphore (void **sem_handle,
                            int  init_val);
/**************************************************
 *   NDS_OS_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int NDS_OS_ReleaseSemaphore (void *sem_handle);

/**************************************************
 *   NDS_OS_RequestSemaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int NDS_OS_RequestSemaphore (void *sem_handle);

/**************************************************
 *   NDS_OS_Enter_Critical, NDS_OS_Exit_Critical
 **************************************************
 * Control entering to and exiting from critical section of program.
 **************************************************
 * Parameters: none
 **************************************************
 */
void   NDS_OS_Enter_Critical (void);
void   NDS_OS_Exit_Critical (void);

/**************************************************
 *   NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long  NDS_OS_Time_Tick_Per_Sec (void);

/**************************************************
 *   NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
void   NDS_OS_Time_Delay (unsigned long delay);

/**************************************************
 *   NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns current system time in ticks of system timer.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long  NDS_OS_Get_Time_In_Ticks (void);


/**************************************************/
/**************************************************/
/*     This functions are for future use only     */
/**************************************************/
/**************************************************/

/**************************************************
 *   NDS_OS_Send_MessageEx
 **************************************************
 * Sends variable length message to the process 
 * defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was successfully sent
 *  NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */
int NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size);

/**************************************************
 *   NDS_OS_Get_MessageEx
 **************************************************
 * Receives variable length message sent to the 
 * process defined by process_handle.
 * It is a blocking call.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was received
 *  NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len);



/* Extended portion for XSI engine timer service implementation */

#define NDS_OS_TIMER_WAIT_FOREVER		0xFFFFFFFF

/*void *NDS_OS_Create_Timer_Object(void);*/
int NDS_OS_Create_Timer_Object(void **);
unsigned long NDS_OS_Get_Time_In_Mseconds(void);
int NDS_OS_Wait_On_Timer_Object(void *tobj, unsigned long period);
int NDS_OS_Abort_Timer_Object(void *tobj);

#endif /* __PORTING_H__ */

