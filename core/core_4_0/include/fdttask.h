/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Fast Debug Traces
*  File Name           : fdttask.h
*  Author              	 : Harish Agrawal
*  Originated          : 11 Dec 2013
*
*  Description         :  Header file of FDT task 
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef FDT_DEBUG_H
#define FDT_DEBUG_H


#ifdef ENABLE_FAST_DEBUG_TRACES

#if !defined (FDT_MAX_FILL_BUF_SIZE)
#define FDT_MAX_FILL_BUF_SIZE 10*1024
#endif

#if !defined (FDT_MAX_DATA_BLOCK_COUNT)
#define FDT_MAX_DATA_BLOCK_COUNT 15
#endif

typedef struct fillbuff
{
    BOOLEAN buffer_full;
    USHORT  offset;
    BYTE fillBuf[FDT_MAX_FILL_BUF_SIZE];    
 }FILLBUFF;

BYTE LOGWriteFile (USHORT length, UBYTE *log_data_p);
BYTE InitUSBFile(void);

void InitIPDataBuffersEx(void);

extern FILLBUFF g_fdt_data [FDT_MAX_DATA_BLOCK_COUNT];

typedef struct
{
    ULONG prio;                     /*!< \brief priority range [0;255] */
    ULONG stacksize;                /*!< \brief stack size range [2K;32K] */
    ULONG *stackbase;               /*!< \brief stack base Value allocated in heap,
                                            not the real beginning of the stack */
}__SYSTEMUTIL_THR_FDT_Thread_t;

#define SYSTEMUTIL_THR_THREAD_FDT_TYPE __SYSTEMUTIL_THR_FDT_Thread_t

typedef SYSTEMUTIL_THR_THREAD_FDT_TYPE SYSTEMUTIL_THR_FDT_Thread_t;

#define SYSTEMUTIL_THR_FDT_INITIALIZER_VALUE    {FDT_PRIORITY, FDT_STACK_SIZE, NULL}

#endif /* ENABLE_FAST_DEBUG_TRACES */

#endif /*FDT_DEBUG_H*/

