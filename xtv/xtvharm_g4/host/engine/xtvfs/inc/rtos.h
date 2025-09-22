/*
 * rtos.h generated on Wed May  6 16:57:31 1998
 */
#ifndef _rtos_h_
#define _rtos_h_
/****************************************************************
*
* FILENAME 	
*           rtos.h
*
* PURPOSE 
*           Header file for the RTOS code.
*
* AUTHOR 
*
*
* DATE 
*           6/MAY/1998
*
*****************************************************************
*
* Copyright 1998 NEC Electronics (UK) Ltd. 
*
* This file is the property of NEC Electronics (UK) Ltd. The 
* unauthorised use, copy and transfer of all or any part of this 
* file is forbidden.
*
****************************************************************/

/****************************************************************/
/*                      EXPORTED TYPES                          */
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
	MMAC_RTOS_QUEUE_RESET
} 	MMAC_RTOS_RESULT_CODE; 

typedef void *MMAC_RTOS_SEMAPHORE; 

typedef void *MMAC_RTOS_MSG_QUEUE; 

#define MMAC_RTOS_NAME_LEN			8

//#define MMAC_RTOS_MAX_QUEUES		16

#define MMAC_RTOS_SUSPEND			0xFFFFFFFF

#define MMAC_RTOS_NO_SUSPEND		0x00

#define MMAC_RTOS_MAX_TIMEOUT		MMAC_RTOS_SUSPEND

typedef enum
{ 
	MMAC_RTOS_MSG_QUEUE_BLOCKING, 
	MMAC_RTOS_MSG_QUEUE_NON_BLOCKING 
} 	MMAC_RTOS_MSG_QUEUE_MODE; 

typedef void *MMAC_RTOS_MEMORY_POOL; 

//#define MMAC_RTOS_MEMORY_BLOCKING	MMAC_TRUE	
//#define MMAC_RTOS_SYSTEM_HEAP_SIZE	409600
#define MMAC_RTOS_VECTOR_DMA		(1 <<  1)
#define MMAC_RTOS_VECTOR_GPIO		(1 <<  2)
#define MMAC_RTOS_VECTOR_DEBUG	(1 <<  4)
#define MMAC_RTOS_VECTOR_TIMER0	(1 <<  6)
#define MMAC_RTOS_VECTOR_TIMER1	(1 <<  7)
#define MMAC_RTOS_VECTOR_UART0	(1 <<  9)
#define MMAC_RTOS_VECTOR_MPEG		(1 << 10)
#define MMAC_RTOS_VECTOR_BLIT		(1 << 11)
#define MMAC_RTOS_VECTOR_GRAPHICS	(1 << 12)
#define MMAC_RTOS_VECTOR_CSI		(1 << 13)
#define MMAC_RTOS_VECTOR_VIDENC	(1 << 14)
#define MMAC_RTOS_VECTOR_UART1	(1 << 16)
#define MMAC_RTOS_VECTOR_UART2	(1 << 17)
#define MMAC_RTOS_VECTOR_SCARD0	(1 << 18)
#define MMAC_RTOS_VECTOR_SCARD1	(1 << 19)
#define MMAC_RTOS_VECTOR_1284		(1 << 20)
#define MMAC_RTOS_VECTOR_IIC0		(1 << 21)
#define MMAC_RTOS_VECTOR_IIC1		(1 << 22)
#define MMAC_RTOS_VECTOR_DEMUX	(1 << 24)

/* Vectors for the NMI */
#define MMAC_RTOS_VECTOR_NMI_BUS_ERR	(1 << 29)
#define MMAC_RTOS_VECTOR_NMI_EXTERNAL	(1 << 30)
#define MMAC_RTOS_VECTOR_NMI_DEBUG		(1 << 31)

typedef void (*MMAC_RTOS_VECTOR_HANDLER)(void); 

/****************************************************************/
/*                      EXPORTED FUNCTIONS                      */
/****************************************************************/

extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Initialise( void );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Close(void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_CreateSemaphore( 
									I8 *name, 
									UI32 count, 
									MMAC_RTOS_SEMAPHORE *semaphoreId
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_DeleteSemaphore( 
									MMAC_RTOS_SEMAPHORE semaphoreId
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_AcquireSemaphore( 
									MMAC_RTOS_SEMAPHORE semaphoreId, 
									UI32 timeout 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_ReleaseSemaphore( 
									MMAC_RTOS_SEMAPHORE semaphoreId 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_InitSemaphore( MMAC_RTOS_SEMAPHORE semaphoreId, 
									UI32 count );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_Sleep(UI32 ticks);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_GetTick(UI32 *ticks);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SetTick(UI32 ticks);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_CreateMemoryPool( 
									I8 *name, 
									void* startAddress, 
									UI32 size, 
									UI32 minBlockSize, 
									MMAC_RTOS_MEMORY_POOL *pool 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_DeleteMemoryPool( 
									MMAC_RTOS_MEMORY_POOL pool 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_AllocMemory( 
									MMAC_RTOS_MEMORY_POOL pool, 
									UI32 size, 
									void **memoryBlock 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_FreeMemory ( void *memoryBlock );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_CreateMessageQueue ( 
									I8 *name, 
									UI16 maxElements, 
									UI16 elementSize, 
									MMAC_RTOS_MSG_QUEUE *msgQueueId 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_DeleteMessageQueue( 
									MMAC_RTOS_MSG_QUEUE msgQueueId
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SendMessageQueue( 
									MMAC_RTOS_MSG_QUEUE msgQueueId, 
									MMAC_RTOS_MSG_QUEUE_MODE mode, 
									void *msg 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SendMessageToFrontQueue( 	
								MMAC_RTOS_MSG_QUEUE msgQueueId, 
								MMAC_RTOS_MSG_QUEUE_MODE mode, 
								void *msg ) ;
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_ReceiveMessageQueue( 
									MMAC_RTOS_MSG_QUEUE msgQueueId, 
									MMAC_RTOS_MSG_QUEUE_MODE mode, 
									void *msg 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_ResetMessageQueue( 
									MMAC_RTOS_MSG_QUEUE msgQueueId
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_InstallInterruptHandler( 
									MMAC_RTOS_VECTOR_HANDLER handler, 
									UI32 vector 
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_GetInterruptMask(
									UI32 vector, 
									MMAC_BOOL *enabled
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SetInterruptMask(
									UI32 vector, 
									MMAC_BOOL enable
									);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_GetTaskId(I8 *name);

extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_DisableInterrupts(void);
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_EnableInterrupts(void);

extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_SemaphoreCount( MMAC_RTOS_SEMAPHORE semaphoreId, I32 *count );
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_AllocPartition(MMAC_RTOS_MEMORY_POOL pool, 
											   UI32 size, 
											   void **memoryBlock) ;
extern MMAC_RTOS_RESULT_CODE MMAC_RTOS_FreePartition( void *memoryBlock ) ;

extern void MMAC_RTOS_CreateFailed(char *str,I8 *name,MMAC_RTOS_RESULT_CODE code);
  
/****************************************************************/
/*			EXPORTED VARIABLES									*/
/****************************************************************/

extern MMAC_RTOS_MEMORY_POOL RTOS_systemHeap;
extern volatile MMAC_RTOS_MEMORY_POOL RTOS_nonCachedPool;
/****************************************************************/
/*                          END OF UNIT                         */
/****************************************************************/

#endif
