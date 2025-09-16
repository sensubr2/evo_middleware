/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
     Implementing XT-064 part deals with DMA actions.
  ===========================================================================
  
\*****************************************************************************/
#include <limits.h>

#include "xtvtypes.h"
#include "xtvhd.h"

#ifndef _DEBUG_DMA_CONTEXT

#define SECTOR_SIZE  512UL
static const XULONG s_max_buffer_offset = USHRT_MAX * SECTOR_SIZE;

XSTATUS XHddLowDmaRead(int driveno, XULONG lba, void *buffer, XULONG count, 
		       XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag)
{
  XSTATUS	stat = X_OK;
  XULONG	current_count = count;
  char*		cbuffer = (char*)buffer;

  for(current_count = count; (stat == X_OK) && (current_count > USHRT_MAX); current_count -= USHRT_MAX){
	stat = XHddLowRead(driveno, lba, cbuffer, USHRT_MAX);
	cbuffer += s_max_buffer_offset;
 }
  if((stat == X_OK) && (current_count > 0)){
	stat = XHddLowRead(driveno, lba, cbuffer, (unsigned short)current_count);
  }
  callback(driveno,stat, count);	/* a little wired : the call back happens before finishing the call... */
  return stat;
}


XSTATUS XHddLowDmaWrite(int driveno, XULONG lba, void *buffer, XULONG count, 
			XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag)
{
  XSTATUS	stat = X_OK;
  XULONG	current_count = count;
  char*		cbuffer = (char*)buffer;

  for(current_count = count; (stat == X_OK) && (current_count > USHRT_MAX); current_count -= USHRT_MAX){
	stat = XHddLowWrite(driveno, lba, cbuffer, USHRT_MAX);
	cbuffer += s_max_buffer_offset;
  }
  if((stat == X_OK) && (current_count > 0)){
	stat = XHddLowWrite(driveno, lba, cbuffer, (unsigned short)current_count);
  }
  callback(driveno,stat, count);	/* a little wired : the call back happens before finishing the call... */
  return X_OK;
}



#else  /* define _DEBUG_DMA_CONTEXT */

/* implementation for debugging the XHddLowDma context */


#include "xporting.h"

#define DMA_INVALID_HANDLE (XULONG)(-1)

/** In order to simulate the callback in different contex, a process will be created **/
static unsigned long s_DmaQueue = DMA_INVALID_HANDLE;

typedef struct _dma_task_queue_lm {
  XHDD_LOW_DMA_FINISHED callback;
  XULONG                count;
  XDMASTATUS            status;
  int                   driveno;
} DMA_TASK_Q_ELEMENT;

static void XHddLowDmaTask(void* param)
{
	XDEBUG_DEFINE_FUNC(XHddLowDmaTask) /* automatically added */ 
  DMA_TASK_Q_ELEMENT message;
  int                ret;

  while ( s_DmaQueue == DMA_INVALID_HANDLE ) {
    
    X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 5);
  
  }
  
  while ( 1 ) {
    /* blocking wait for message */
    ret = X_NDS_OS_Get_MessageEx(s_DmaQueue, &message, sizeof(message));
    if ( X_NDS_OS_STATUS_FAIL == ret ) {
      XDEBUG_ERROR_0(0u,"XHddLowDmaTask: Failed to get message!!!!!");
    }
    /* call the callback */
    message.callback( message.driveno,message.status, message.count);

    X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() / 5 ); /* wait just a little bit... */

  }
  return;
}

static int XHddLowDmaInitTask()
{
  X_NDS_OS_CreateProcess("XTVFS_DMA", XHddLowDmaTask, X_NDS_OS_PRIORITY_35,
			 4096, 128, sizeof(DMA_TASK_Q_ELEMENT), &s_DmaQueue);
  return ( s_DmaQueue != DMA_INVALID_HANDLE );
}

/** done defining the task ***/


XSTATUS XHddLowDmaRead(int driveno, XULONG lba, void *buffer, XULONG count, 
		       XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag)
/*
  \Description: Implementing DMA-like call
  \Returns:     Returns X_OK.
\*---------------------------------------------------------------------------*/
{
  XSTATUS stat;
  DMA_TASK_Q_ELEMENT message;

  /* if task not created - create it now */
  if ( s_DmaQueue == DMA_INVALID_HANDLE ) {
    if ( ! XHddLowDmaInitTask() )
      return (! X_OK);
  }

  stat = XHddLowRead(driveno, lba, buffer, count);

  /* the callback will be run in the dma task context */
  message.callback = callback;
  message.status   = stat;
  message.count    = count;
  message.driveno  = driveno;

  stat = X_NDS_OS_Send_MessageEx(s_DmaQueue, &message, sizeof(message));
  if ( stat == X_NDS_OS_STATUS_FAIL ) {
    return ( ! X_OK );
  }
    
  return X_OK;
}

XSTATUS XHddLowDmaWrite(int driveno, XULONG lba, void *buffer, XULONG count, 
			XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag)
/*
  \Description: Implementing DMA-like call
  \Returns:     Returns X_OK.
\*---------------------------------------------------------------------------*/
{
  XSTATUS stat;
  DMA_TASK_Q_ELEMENT message;

  /* if task not created - create it now */
  if ( s_DmaQueue == DMA_INVALID_HANDLE ) {
    if ( ! XHddLowDmaInitTask() )
      return (! X_OK);
  }
  stat = XHddLowWrite(driveno, lba, buffer, count);

  /* the callback will be run in the dma task context */
  message.callback = callback;
  message.status   = stat;
  message.count    = count;
  message.driveno  = driveno;

  stat = X_NDS_OS_Send_MessageEx(s_DmaQueue, &message, sizeof(message));
  if ( stat == X_NDS_OS_STATUS_FAIL ) {
    return ( ! X_OK );
  }
    
  return X_OK;
}

#endif	/* _DEBUG_DMA_CONTEXT */
