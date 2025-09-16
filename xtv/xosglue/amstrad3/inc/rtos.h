/*
 * rtos.h generated on Tue Nov 14 10:11:03 2000
 */
#ifndef _rtos_h_
#define _rtos_h_
/****************************************************************
*
* FILENAME 	
*
*
* PURPOSE 
*
*
* AUTHOR 
*
*
* DATE 
*
*
* HISTORY 
*
* $Log: rtos.h $
*  \main\23 1/17/2003 10:43 AM townsndr
* Making RTOS and compiler independent.
* 
*  \main\22 9/13/2002 11:02 AM dowdellj
* Change #define MMAC_RTOS_NAME_LEN   (8)   to #define MMAC_RTOS_NAME_LEN   (16)  
* 
*  \main\21 6/24/2002 9:52 AM dowdellj
* CHANGES AFTER COMPILING WITH MISRA
* 
*  \main\20 4/12/2002 10:01 AM mawsong
* include INTENT VP function prototypes by redirection if MMAC_RTOS_INTENT selected
* 
*  \main\19  mcfarlac
* Added PCI interrupt vector to rtos
* 
*  \main\18 6/27/01 3:05 PM dowdellj
*
*****************************************************************
*
* Copyright 1998-2001 NEC Electronics (UK) Ltd. 
*
* This file is the property of NEC Electronics (UK) Ltd. The 
* unauthorised use, copy and transfer of all or any part of this file
* is forbidden.
*
****************************************************************/

/****************************************************************/
/*			EXPORTED TYPES				*/
/****************************************************************/

typedef enum
{ 
	MMAC_RTOS_OK, 
	MMAC_RTOS_FAIL, 
	MMAC_RTOS_ALREADY_INITIALISED, 
	MMAC_RTOS_ALREADY_CLOSED, 
	MMAC_RTOS_NOT_INITIALISED, 
	MMAC_RTOS_UNKNOWN_VECTOR, 
	MMAC_RTOS_UNKNOWN_ID, 
	MMAC_RTOS_MEMORY_EXHAUSTED, 
	MMAC_RTOS_QUEUE_RESET, 
	MMAC_RTOS_INVALID_PARAM 
} 	MMAC_RTOS_RESULT_CODE; 

typedef void *MMAC_RTOS_SEMAPHORE; 

typedef void *MMAC_RTOS_MSG_QUEUE; 

#define MMAC_RTOS_NAME_LEN		 (16)

#define MMAC_RTOS_SUSPEND		(0xFFFFFFFF)

#define MMAC_RTOS_NO_SUSPEND		(0x00)

#define MMAC_RTOS_MAX_TIMEOUT		(MMAC_RTOS_SUSPEND)

/* For backward compatibility define these */
#define MMAC_RTOS_MSG_QUEUE_BLOCKING 		(MMAC_RTOS_SUSPEND)
#define	MMAC_RTOS_MSG_QUEUE_NON_BLOCKING	(MMAC_RTOS_NO_SUSPEND)

typedef void *MMAC_RTOS_MEMORY_POOL; 

typedef void *MMAC_RTOS_TASK_ENTRY; 

typedef void* MMAC_RTOS_TASK_ARG; 

typedef void* MMAC_RTOS_TASK_STACK; 

typedef void* MMAC_RTOS_TASK_ID; 

typedef void(*MMAC_RTOS_TICK_FUNCTION)(void); 

typedef void* MMAC_RTOS_TASK_MEMORY; 

typedef void* MMAC_RTOS_TIMER_ID; 

typedef void* MMAC_RTOS_EVENT; 

typedef void(*MMAC_RTOS_TIMER_FUNCTION)(UI32); 

typedef enum
{ 
	MMAC_RTOS_TIMER_SINGLE_SHOT, 
	MMAC_RTOS_TIMER_CONTINUOUS 
} 	MMAC_RTOS_TIMER_MODE; 

typedef enum
{ 
	MMAC_RTOS_TIMER_SET, 
	MMAC_RTOS_TIMER_GET 
} 	MMAC_RTOS_TIMER_OPERATION; 

typedef enum
{ 
	MMAC_RTOS_TIMER_DISABLE 	= 	0, 
	MMAC_RTOS_TIMER_ENABLE 
} 	MMAC_RTOS_TIMER_STATE; 

typedef struct
{ 
	MMAC_RTOS_TIMER_OPERATION 	operation; 
	MMAC_RTOS_TIMER_STATE 	state; 
} 	MMAC_RTOS_TIMER_CNTRL; 

typedef enum
{ 
	MMAC_RTOS_VECTOR_WMIF, 
	MMAC_RTOS_VECTOR_XDMA, 
	MMAC_RTOS_VECTOR_OGIO, 
	MMAC_RTOS_VECTOR_MPEG, 
	MMAC_RTOS_VECTOR_AUDIO, 
	MMAC_RTOS_VECTOR_ITOP 	, 
	MMAC_RTOS_VECTOR_DISP, 
	MMAC_RTOS_VECTOR_BITBLT, 
	MMAC_RTOS_VECTOR_GDVI, 
	MMAC_RTOS_VECTOR_JTAG, 
	MMAC_RTOS_VECTOR_PCI,
	MMAC_RTOS_VECTOR_TS_PACKET, 
	MMAC_RTOS_VECTOR_TS_PID, 
	MMAC_RTOS_VECTOR_TS_SEC_DET, 
	MMAC_RTOS_VECTOR_TS_NR_FULL, 
	MMAC_RTOS_VECTOR_TS_OTHER, 
	MMAC_RTOS_VECTOR_TS_ELEM, 
	MMAC_RTOS_VECTOR_TS_DSCRAM, 
	MMAC_RTOS_VECTOR_TS_CA 	, 
	MMAC_RTOS_VECTOR_TS_CAM, 
	MMAC_RTOS_VECTOR_TS_RECORD, 
	MMAC_RTOS_VECTOR_TS_EVENT_LOG, 
	MMAC_RTOS_VECTOR_TS_PLAY_BACK, 
	MMAC_RTOS_VECTOR_ZCCT0, 
	MMAC_RTOS_VECTOR_ZCCT1, 
	MMAC_RTOS_VECTOR_ZCCT2, 
	MMAC_RTOS_VECTOR_ZCCT3, 
	MMAC_RTOS_VECTOR_ZTMR0, 
	MMAC_RTOS_VECTOR_ZTMR1, 
	MMAC_RTOS_VECTOR_ZRTC, 
	MMAC_RTOS_VECTOR_ZPIO0, 
	MMAC_RTOS_VECTOR_ZPIO1, 
	MMAC_RTOS_VECTOR_PFUR0, 
	MMAC_RTOS_VECTOR_PFUR1, 
	MMAC_RTOS_VECTOR_PURT0, 
	MMAC_RTOS_VECTOR_PURT1, 
	MMAC_RTOS_VECTOR_PSCI0, 
	MMAC_RTOS_VECTOR_PSCI1, 
	MMAC_RTOS_VECTOR_PIIC0, 
	MMAC_RTOS_VECTOR_PIIC1, 
	MMAC_RTOS_VECTOR_PCIF, 
	MMAC_RTOS_VECTOR_PCSI, 
	MMAC_RTOS_VECTOR_PBRD, 
	MMAC_RTOS_VECTOR_NMI_BUS_ERR, 
	MMAC_RTOS_VECTOR_NMI_EXTERNAL, 
	MMAC_RTOS_VECTOR_NMI_ZWDG, 
	MMAC_RTOS_VECTOR_NMI_JTAG 
}MMAC_RTOS_VECTORS; 

typedef void (*MMAC_RTOS_VECTOR_HANDLER)(void); 

typedef enum
{
	MMAC_RTOS_EVENT_OP_AND,
	MMAC_RTOS_EVENT_OP_OR
}MMAC_RTOS_EVENT_OPERATION;

/****************************************************************/
/*			EXPORTED FUNCTIONS			*/
/****************************************************************/
#if MMAC_RTOS_INTENT
#include "mmac_vp.h"
#else
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Initialise( void );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Close(void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_CreateSemaphore( I8 *name, UI32 count, MMAC_RTOS_SEMAPHORE *semaphoreId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_InitSemaphore( MMAC_RTOS_SEMAPHORE semaphoreId, UI32 count );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_DeleteSemaphore( MMAC_RTOS_SEMAPHORE semaphoreId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_AcquireSemaphore( MMAC_RTOS_SEMAPHORE semaphoreId, UI32 acquireTimeout );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_ReleaseSemaphore( MMAC_RTOS_SEMAPHORE semaphoreId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SemaphoreCount( MMAC_RTOS_SEMAPHORE semaphoreId, I32 *count);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Sleep(UI32 ticks);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_GetTickPeriod(UI32 *period);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_GetTick(UI32 *ticks);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SetTick(UI32 ticks);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_CreateMemoryPool( I8 *name, void* startAddress, UI32 size, UI32 minBlockSize, MMAC_RTOS_MEMORY_POOL pool );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_DeleteMemoryPool( MMAC_RTOS_MEMORY_POOL pool );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_AllocMemory( MMAC_RTOS_MEMORY_POOL pool, UI32 size, void **memoryBlock );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_FreeMemory ( void *memoryBlock );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_AllocMemorySection ( UI32 size, MMAC_BOOL cached, UI8 **address, UI32 alignment );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_FreeMemorySection ( UI8 *address );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_CreateMessageQueue ( I8 *name, UI16 maxElements, UI16 elementSize, MMAC_RTOS_MSG_QUEUE *msgQueueId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_ResetMessageQueue( MMAC_RTOS_MSG_QUEUE msgQueueId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_DeleteMessageQueue( MMAC_RTOS_MSG_QUEUE msgQueueId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SendMessageQueue( MMAC_RTOS_MSG_QUEUE msgQueueId, UI32 sendTimeout, void *msg , MMAC_BOOL priority );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_ReceiveMessageQueue( MMAC_RTOS_MSG_QUEUE msgQueueId, UI32 recvTimeout, void *msg );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_InstallInterruptHandler( MMAC_RTOS_VECTOR_HANDLER newHandler, MMAC_RTOS_VECTORS vector,  MMAC_RTOS_VECTOR_HANDLER *oldHandler);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_GetInterruptMask( MMAC_RTOS_VECTORS vector, MMAC_BOOL *enabled );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SetInterruptMask( MMAC_RTOS_VECTORS vector, MMAC_BOOL enable );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_DisableInterrupts(void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_EnableInterrupts(void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_TaskCreate ( MMAC_RTOS_TASK_ENTRY entryPoint, MMAC_RTOS_TASK_ARG arg, MMAC_RTOS_TASK_STACK stack, UI32 stackSize, UI8 priority, MMAC_RTOS_TASK_ID *taskId, MMAC_BOOL start );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_TaskStart ( MMAC_RTOS_TASK_ID taskId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_TaskStop ( MMAC_RTOS_TASK_ID taskId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_GetTaskId(I8 *name);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_TaskDestroy ( MMAC_RTOS_TASK_ID taskId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_CurrentTaskId ( MMAC_RTOS_TASK_ID *taskId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SetTaskPriority ( I16 delta, UI8 *newPriority );
#ifdef AMSTRAD_X180
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_ChangeTaskPriority( MMAC_RTOS_TASK_ID rtos_task_id, UI8 RequestedPriority , UI8 *newPriority);
#endif
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Reboot (void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Wait (void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_WakeUp ( MMAC_RTOS_TASK_ID taskId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_ProcessMask( MMAC_BOOL processState );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_IsWakeUpPending (void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_AttachTaskMemory ( MMAC_RTOS_TASK_MEMORY taskMemory );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_RetrieveTaskMemory( MMAC_RTOS_TASK_MEMORY *taskMemory, MMAC_RTOS_TASK_ID taskId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_EnableTaskPreemption( MMAC_BOOL preemptionState );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_TimerCreate ( I8 *name, MMAC_RTOS_TIMER_FUNCTION timerCallback, UI32 arg, UI32 expirationTime, MMAC_RTOS_TIMER_MODE operatingMode, MMAC_RTOS_TIMER_ID *timerId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_TimerDelete ( MMAC_RTOS_TIMER_ID timerId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_TimerCntrl ( MMAC_RTOS_TIMER_ID timerId, MMAC_RTOS_TIMER_CNTRL *iopb );

extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_EventCreate ( MMAC_RTOS_EVENT *eventId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_EventDelete ( MMAC_RTOS_EVENT eventId );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_EventRetrieve ( MMAC_RTOS_EVENT eventId, UI32 retrieveTimeout, UI32 targetEvents, UI32 *retrievedEvents, MMAC_RTOS_EVENT_OPERATION eventOp );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SetEvent ( MMAC_RTOS_EVENT eventId, UI32 bitMask, MMAC_RTOS_EVENT_OPERATION eventOp );
#endif /* end MMAC_RTOS_INTENT */

/****************************************************************/
/*			NEW EXPORTED FUNCTIONS TO SUPPORT RTOS INDEPENDENCE */
/****************************************************************/
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Start ( void );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Prepare ( void );
extern void MMAC_RTOS_GeneralInterruptHandler(int vector);
extern void MMAC_RTOS_TimerInterruptHandler(void);
extern void MMAC_RTOS_ContextRestore(void);
extern void MMAC_RTOS_ContextSave(int vector);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_initialiseSemaphores (void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_GetHeapExtents(UI32 * beginHeap, UI32 * endHeap);
extern UI32 Application_Prepare (void);


/****************************************************************/
/*			EXPORTED VARIABLES			*/
/****************************************************************/

extern MMAC_RTOS_MEMORY_POOL RTOS_systemHeap;
/****************************************************************/
/*			END OF UNIT				*/
/****************************************************************/

#endif
