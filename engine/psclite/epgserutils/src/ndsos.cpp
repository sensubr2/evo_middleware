/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  NdsOS.cpp
*  Author              :  ibriskma
*  Originated          :  2005/04/04 14:21:26 GMT
*
******************************************************************************/

#include <string.h>

extern "C" {
#include <ucos.h>
#include "debuglog.h"
}

#include "ndsos.hpp"

const unsigned long X_NDS_OS_TICKS_PER_SECOND = 43;

//!!!!!!!!!!!!!!!!  for OpenTV implementation see: XTV\XTVSer\XTVFS\Os20\src\P_os20.c

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: Instance
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tNdsOS* tNdsOS::Instance()
{
  static tNdsOS imp;

  return &imp;
}//Instance


//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: tNdsOS
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tNdsOS::tNdsOS()
{
  for (int i=0; i<MAX_TASKS; i++)
  {
    tasks_[i].in_use_ = false;
    tasks_[i].queue_size_ = 0;
    tasks_[i].stack_size_ = 0;
    tasks_[i].priority_ = 0;
    tasks_[i].tag_ = 0;
  }
  memset(timerActions_,0, MAX_TIMER_ACTIONS);
}//tNdsOS

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: SetTimerAction
// Purpose:
// Arguments:
//---------------------------------------------------------------------------

int SetTimerAction(TimerAvailableNotificationAction act)
{
  return tNdsOS::Instance()->SetTimerAction(act);
}

int tNdsOS::SetTimerAction(TimerAvailableNotificationAction act)
{
  int i;
  for(i=0;i<MAX_TIMER_ACTIONS;i++)
  {
    if (!timerActions_[i])
    {
      timerActions_[i] = act;
      return XSTATUS_OK;
    }
  }
  
  return XSTATUS_ERROR;
}//SetTimerAction

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: CreateProcess
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::CreateProcess(tTaskName name
                         ,void (*task)(void *pd)
                         ,unsigned char priority
                         ,int& process_handle)
{
//  PSC_DEBUGLOGF(("CreateProcess %d\n", name));

  //no free task slot
  if (tasks_[name].in_use_)
  {
//    PSC_DEBUGLOGF(("CreateProcess %d failed: no free task slot\n", name));
    return XSTATUS_ERROR;
  }

  //create task queue
  tasks_[name].event_queue_ = OSQCreate(tasks_[name].queue_,MAX_QUEUE_SIZE);
  
  //task queue creation failed
  if (!tasks_[name].event_queue_)
  {
//    PSC_DEBUGLOGF(("CreateProcess %d failed: task queue creation failed\n", name));
    return XSTATUS_ERROR;
  }

  //initialize real queue size
  tasks_[name].queue_size_ = MAX_QUEUE_SIZE;

  //create new task
  if (OSAddTask(task, priority, tasks_[name].stack_, MAX_STACK_SIZE) != OS_NO_ERR)
  {
//    PSC_DEBUGLOGF(("CreateProcess %d failed: create new task failed\n", name));
    tasks_[name].queue_size_ = 0;
    return XSTATUS_ERROR;
  }

  //initilize rest of OS_TASK fields
  tasks_[name].in_use_ = true;
  tasks_[name].name_ = name;
  tasks_[name].stack_size_ = MAX_STACK_SIZE;
  tasks_[name].priority_ = priority;
  tasks_[name].tag_ = (name + 1) * 2;//in SUE1 it was equal 0x19.
  
  //initialize output parameter
  process_handle = (int)name;

  return XSTATUS_OK;
}

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: CreateSemaphore 
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::CreateSemaphore (void **sem_handle, int  init_val)
{
	*sem_handle = (void*) OSSemCreate ((unsigned short)init_val);

	if (*sem_handle == (OS_EVENT *)0)
  {
//    PSC_DEBUGLOGF(("CreateSemaphore failed: bad semaphore handle. \n"));
		return XSTATUS_ERROR;
  }
  return XSTATUS_OK;
}//CreateSemaphore 

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: RequestSemaphore 
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::RequestSemaphore (void *sem_handle)
{
	unsigned char stat;

	OSSemPend((OS_EVENT*)sem_handle, 0, &stat);

	return ( stat );
}//RequestSemaphore 

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: ReleaseSemaphore 
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::ReleaseSemaphore (void *sem_handle)
{
	return (OSSemPost((OS_EVENT*)sem_handle));
}//ReleaseSemaphore 

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: EnterCriticalSection
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
void tNdsOS::EnterCriticalSection()
{
	OSEnterCritical();
}//EnterCriticalSection

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: ExitCriticalSection
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
void tNdsOS::ExitCriticalSection()
{
	OSExitCritical();
}//ExitCriticalSection

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: TickPerSec
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
unsigned long tNdsOS::TickPerSec()
{
  return X_NDS_OS_TICKS_PER_SECOND;
}//TickPerSec

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: Delay
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
void tNdsOS::Delay(unsigned long delay)
{
  OSTimeDly((unsigned short)delay);
}//Delay

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: GetTimeInTicks
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
unsigned long tNdsOS::GetTimeInTicks()
{
  return (OSTimeGet());
}//GetTimeInTicks

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: GetTaskHandle
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
unsigned long tNdsOS::GetTaskHandle()
{
	unsigned long UL_TaskHandle = 0;
	unsigned char UC_TaskHandle = 0;

	UC_TaskHandle = OSGetTaskID();
	UL_TaskHandle = (unsigned long)UC_TaskHandle;

	return UL_TaskHandle;
}//GetTaskHandle

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: SendMessage 
// Purpose: Sends message to the process defined by process_handle
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::SendMessage (int process_handle, unsigned long message)
{
	int           sig_stat;
	unsigned char msg_stat;
	OSMsg*        msg_p;
  
//  PSC_DEBUGLOGF(("SendMessage call"));

  if ((process_handle > MAX_TASKS - 1) || (!tasks_[process_handle].in_use_))
  {
//    PSC_DEBUGLOGF(("SendMessage failed: invalid process handle."));
    return XSTATUS_ERROR;
  }

  msg_p = (OSMsg *) OSGetMsgBuffer(0, &msg_stat);

	if (msg_stat != OS_NO_ERR)
  {
//    PSC_DEBUGLOGF(("SendMessage failed: OSGetMsgBuffer bad status. \n"));
    return XSTATUS_ERROR;
  }

  sig_stat = OSQPost (tasks_[process_handle].event_queue_
                     ,msg_p
			               ,OSGetTaskID() //TaskId sourceId
                     ,tasks_[process_handle].tag_ //destId in SUE1 was defiend as 0x19
                     ,message);

	if (sig_stat != OS_NO_ERR)
	{
		OSFreeMsgBuffer(msg_p);
		//PSC_DEBUGLOGF(("Message posting failed."));
		return XSTATUS_ERROR;
	}
			 
  return XSTATUS_OK;
}//SendMessage 

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: GetMessage 
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::GetMessage (int process_handle, unsigned long *message)
{
	unsigned char sig_stat;
	OSMsg*        msg_p ;

  if ((process_handle > MAX_TASKS - 1) || (!tasks_[process_handle].in_use_))
  {
    //PSC_DEBUGLOGF(("SendMessage failed: invalid process handle."));
    return XSTATUS_ERROR;
  }

	msg_p = (OSMsg*)OSQPend (tasks_[process_handle].event_queue_, OS_NO_TIMEOUT, &sig_stat);
  
  if (sig_stat != OS_NO_ERR)
  {
    *message = 0xffffffff;
    return XSTATUS_ERROR;
  }

  *message = (XULONG)msg_p->msg_ev;
	OSFreeMsgBuffer(msg_p);
  
  return XSTATUS_OK;
}//GetMessage 

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: SendMessageEx
// Purpose: Sends message to the process defined by process_handle
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::SendMessageEx(int process_handle, unsigned long message, void *payload, unsigned char payload_size)
{
  int           sig_stat;
  
  if ((process_handle > MAX_TASKS - 1) || (!tasks_[process_handle].in_use_))
  {
    return XSTATUS_ERROR;
  }
    
  sig_stat = OSQEasyPost(payload, payload_size, tasks_[process_handle].event_queue_, 
    OSGetTaskID(), 
    tasks_[process_handle].tag_, 
    message);
  
  if (sig_stat != OS_NO_ERR)
  {
    return XSTATUS_ERROR;
  }
  
  return XSTATUS_OK;
}//SendMessageEx

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: GetMessageEx
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::GetMessageEx(int process_handle, void *payload, unsigned char payload_size)
{
	unsigned char sig_stat;
	OSMsg *msg_p ;

  if ((process_handle > MAX_TASKS - 1) || (!tasks_[process_handle].in_use_))
  {
    //PSC_DEBUGLOGF(("SendMessage failed: invalid process handle."));
    return XSTATUS_ERROR;
  }

	msg_p = (OSMsg*)OSQPend (tasks_[process_handle].event_queue_, OS_NO_TIMEOUT, &sig_stat);

  if (sig_stat != OS_NO_ERR )
  {
    //PSC_DEBUGLOGF(("SendMessage failed: OSQPend returns error status."));
    return XSTATUS_ERROR;
  }

	if (msg_p->msg_len > payload_size)
	{
    //PSC_DEBUGLOGF(("SendMessage failed: invalid max payload length."));
    return XSTATUS_ERROR;
	}

  memcpy(payload,msg_p->msg_pl,msg_p->msg_len);
	OSFreeMsgBuffer(msg_p);
  return XSTATUS_OK;
}//GetMessageEx


//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: GetMessageWithoutFree
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::GetMessageWithoutFree(int process_handle, OSMsg **msg_p)
{
	unsigned char sig_stat;

  if ((process_handle > MAX_TASKS - 1) || (!tasks_[process_handle].in_use_))
  {
    //PSC_DEBUGLOGF(("SendMessage failed: invalid process handle."));
    return XSTATUS_ERROR;
  }

	*msg_p = (OSMsg*)OSQPend (tasks_[process_handle].event_queue_, OS_NO_TIMEOUT, &sig_stat);

  if (sig_stat != OS_NO_ERR )
  {
    //PSC_DEBUGLOGF(("SendMessage failed: OSQPend returns error status."));
    return XSTATUS_ERROR;
  }

  return XSTATUS_OK;
}//GetMessageEx

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: SendMessageSync 
// Purpose: Sends message to the process defined by process_handle
// Arguments:
//---------------------------------------------------------------------------
int tNdsOS::SendMessageSync(int process_handle, unsigned long message, void *payload, 
                                unsigned char payload_size,
                                void* return_payload,
                                unsigned char ret_payload_size)
{
  int           sig_stat;
  unsigned long int  ret_ev;
  if ((process_handle > MAX_TASKS - 1) || (!tasks_[process_handle].in_use_) || (!return_payload))
  {
    return XSTATUS_ERROR;
  }
   
  sig_stat = OSQEasyPostSync(payload, payload_size, tasks_[process_handle].event_queue_, 
                                    OSGetTaskID(), 
                                    tasks_[process_handle].tag_,
                                    message, 
                                    &ret_ev,
                                    return_payload,
                                    ret_payload_size
                                    );
  
  if (sig_stat != OS_NO_ERR)
  {
    return XSTATUS_ERROR;
  }
  
  return XSTATUS_OK;
}//SendMessageSync

//---------------------------------------------------------------------------
// Class: tNdsOS
// Method: GetTaskId
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
unsigned long tNdsOS::GetTaskId()
{
	unsigned long UL_TaskHandle = 0;
	unsigned char UC_TaskHandle = 0;

	UC_TaskHandle = OSGetTaskID();
	UL_TaskHandle = (unsigned long)UC_TaskHandle;

	return UL_TaskHandle;
}//GetTaskId


//---------------------------------------------------------------------------
// Class: tNdsRecursiveSemaphore
// Method: tNdsRecursiveSemaphore
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tNdsRecursiveSemaphore::tNdsRecursiveSemaphore()
:semHandle_(0)
,result_(XSTATUS_OK)
{
}//tNdsRecursiveSemaphore

//---------------------------------------------------------------------------
// Class: tNdsRecursiveSemaphore
// Method: Init
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
void tNdsRecursiveSemaphore::Init()
{
  int result = tNdsOS::Instance()->CreateSemaphore(&semHandle_,1);
  if (result != XSTATUS_OK)
  {
    PSC_DEBUGLOGF(("tNdsRecursiveSemaphore: CreateSemaphore failed"));
    semHandle_ = 0;
    result_ = result;
    return;
  }
}//Init

//---------------------------------------------------------------------------
// Class: tNdsRecursiveSemaphore
// Method: Lock
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsRecursiveSemaphore::Lock()
{  
  //PSC_DEBUGLOGF(("ENTER LOCK: thread id %d lock counter %d", tNdsOS::Instance()->GetTaskId(), lock_counter));
  int result = XSTATUS_OK;

  if ((!semHandle_) || (result_ != XSTATUS_OK))
  {
    //PSC_DEBUGLOGF(("EXIT LOCK ERROR: thread id %d lock counter %d", tNdsOS::Instance()->GetTaskId(), lock_counter));
    return XSTATUS_ERROR;
  }

  if ( (taskId_ == tNdsOS::Instance()->GetTaskId()) && (lock_counter>0) )
  {
    lock_counter++;
    //PSC_DEBUGLOGF(("EXIT LOCK1: thread id %d lock counter %d", tNdsOS::Instance()->GetTaskId(), lock_counter));
    return XSTATUS_OK;
  }

  result = tNdsOS::Instance()->RequestSemaphore(semHandle_);
  if (result == XSTATUS_OK)
  {
    taskId_ = tNdsOS::Instance()->GetTaskId();
    lock_counter++;
  }
  else
    PSC_DEBUGLOGF(("tNdsRecursiveSemaphore: RequestSemaphore failed."));


  //PSC_DEBUGLOGF(("EXIT LOCK: thread id %d lock counter %d", tNdsOS::Instance()->GetTaskId(), lock_counter));
  return result;
}//Lock

//---------------------------------------------------------------------------
// Class: tNdsRecursiveSemaphore
// Method: Unlock
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tNdsRecursiveSemaphore::Unlock()
{
  //PSC_DEBUGLOGF(("ENTER UNLOCK: thread id %d lock counter %d", tNdsOS::Instance()->GetTaskId(), lock_counter));
  int result = XSTATUS_OK;

  if ((!semHandle_) || (result_ != XSTATUS_OK))
  {
    //PSC_DEBUGLOGF(("EXIT UNLOCK ERROR: thread id %d lock counter %d", tNdsOS::Instance()->GetTaskId(), lock_counter));
    return XSTATUS_ERROR;
  }

  if ( (taskId_ == tNdsOS::Instance()->GetTaskId()) && (lock_counter>0) )
  {
    lock_counter--;

    if (lock_counter == 0)
    {
      taskId_ = 0;
      result = tNdsOS::Instance()->ReleaseSemaphore(semHandle_);
      if (result != XSTATUS_OK)
        PSC_DEBUGLOGF(("tNdsRecursiveSemaphore: ReleaseSemaphore failed."));
    }
    //PSC_DEBUGLOGF(("EXIT UNLOCK: thread id %d lock counter %d", tNdsOS::Instance()->GetTaskId(), lock_counter));
    return XSTATUS_OK;
  }

  //PSC_DEBUGLOGF(("EXIT UNLOCK END: thread id %d lock counter %d", tNdsOS::Instance()->GetTaskId(), lock_counter));
  return result;
}//Unlock

//---------------------------------------------------------------------------
// Class: tNdsRecursiveSemaphore
// Method: GetSemaphore
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tNdsRecursiveSemaphore::operator void*()
{
  return semHandle_;
}//GetSemaphore
