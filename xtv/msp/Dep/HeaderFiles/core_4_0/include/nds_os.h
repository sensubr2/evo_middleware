/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core - VOD Client Interface
*  Task/Module Name    :  Operating System interface
*  File Name           :  nds_os.h
*  Author              :  J Harish Prabhu
*  Originated          :  June 22,2005
*
*  Description         :  OS interface to VOD Client provided
*                         by MediaHighway Core
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   natarajanb  $$Date:   Apr 24 2007 11:41:34  $
*
******************************************************************************/
/* Newly Added  from CORE 3.1 */

#ifndef NDS_OS_H
#define NDS_OS_H

/*******************************************************
 *    Data structure/type definitions                       *
 *******************************************************/

/* Semaphore handle */
typedef void * SEM_HANDLE;

/* Function pointer type */
typedef void (* VODCALLBACK ) (void *);


/* Status/error values */
typedef enum
{
    NDS_OS_ERR = -1,
    NDS_OS_NO_ERR = 0,
    NDS_NULL_PARAM,
    NDS_VOD_TASK_ALREADY_CREATED,
    NDS_OS_SEM_OVF,
    NDS_OS_TIMEOUT
}NDS_OS_STATUS;


/*******************************************************
 *    NDS Task API                                       *
 *******************************************************/

/* Create the VOD Streaming task */
SHORT NDSCreateVODStreamingTask (VODCALLBACK func);

/* Create the VOD Control Task */
SHORT NDSCreateVODControlTask (VODCALLBACK func);

/* Synchronize task */
void NDSTaskSynchronize(void);

/*******************************************************
 *    Semaphore API                                       *
 *******************************************************/

/* Create a semaphore */
SEM_HANDLE NDSSemCreate (USHORT value);

/* Pend(wait) on a semaphore */
void NDSSemPend (SEM_HANDLE sem, USHORT timeout, UBYTE *err);

/* Post(signal) to a semaphore */
NDS_OS_STATUS NDSSemPost (SEM_HANDLE  sem);

/* Puts the task to sleep for specified number of ticks 
   1 tick = 10 millisecond */
void NDSTimeDly(USHORT ticks);

/* Returns the current time in OS ticks */
ULONG NDSTimeGet(void);

/*******************************************************
 *    NDS Buffer API                                       *
 *******************************************************/

/* Get data buffer */
void* NDSGetDataBuffer (ULONG buflen);

/* Free data buffer */
SHORT NDSFreeDataBuffer (void *pBuffer);

/*******************************************************
 *    NDS Debug API                                       *
 *******************************************************/
/* Print to serial port */
void NDSPrintf (const BYTE *fmt, ...);
#endif /* #ifndef NDS_OS_H */

