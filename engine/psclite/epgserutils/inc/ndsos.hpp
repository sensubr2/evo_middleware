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
*  File Name           :  NdsOS.h
*  Author              :  ibriskma
*  Originated          :  2005/04/04 14:22:36 GMT
*
******************************************************************************/

#ifndef EPGSERUTILS_NDSOS_H
#define EPGSERUTILS_NDSOS_H

extern "C"
{
  #include <ucos.h>
  #include <xtvtypes.h>
}

#define PSC_INT_OFFSET 				   		        0xA0000000UL
#define PSC_EV_NONE							            (PSC_INT_OFFSET + 0x00)
#define PSC_EV_SYNC_RETURN                  (PSC_INT_OFFSET + 0x02)
#define PSC_EV_REQUEST_LIVE                 (PSC_INT_OFFSET + 0x03)
#define PSC_EV_STOP_LIVE                    (PSC_INT_OFFSET + 0x04)
#define PSC_EV_NOTIFY_CONNECTED             (PSC_INT_OFFSET + 0x05)
#define PSC_EV_NOTIFY_RUNNING               (PSC_INT_OFFSET + 0x06)
#define PSC_EV_NOTIFY_STOPPED               (PSC_INT_OFFSET + 0x07)
#define PSC_EV_NOTIFY_DISCONNECTED          (PSC_INT_OFFSET + 0x08)
#define PSC_EV_TIMER                        (PSC_INT_OFFSET + 0x09)
#define PSC_EV_BOOK_EPISODE                 (PSC_INT_OFFSET + 0x0A)
#define PSC_EV_DELETE_EPISODE               (PSC_INT_OFFSET + 0x0B)
#define PSC_EV_SEMS_CHANGE                  (PSC_INT_OFFSET + 0x0C)
#define PSC_EV_SEMS_AVAILABLE               (PSC_INT_OFFSET + 0x0D)
#define PSC_EV_TIME_AVAILABLE               (PSC_INT_OFFSET + 0x0F)
#define PSC_EV_DISABLE_PVR                  (PSC_INT_OFFSET + 0x10)
#define PSC_EV_NOTIFY_CHAN_OBJ_CHANGE       (PSC_INT_OFFSET + 0x11)
#define PSC_EV_NOTIFY_INFO                  (PSC_INT_OFFSET + 0x12)
#define PSC_EV_APG_AVAILABLE                (PSC_INT_OFFSET + 0x13)
#define PSC_EV_CONFIG_LIVE_CONN             (PSC_INT_OFFSET + 0x14)
#define PSC_EV_STOP_ALL_LIVE_CONN           (PSC_INT_OFFSET + 0x15)

const short MAX_QUEUE_SIZE = 40;
const short MAX_STACK_SIZE = 4096;

const unsigned char MAX_TIMER_ACTIONS = 10;

enum tTaskName{PSC_TASK_NAME = 0, SIGNUP_TASK_NAME = 1, MAX_TASKS = 2};

typedef void (* TimerAvailableNotificationAction) (void);

// -----------------------------------------------------------------------
// Class name:  tNdsOS
// Description: collection if MW/OS utility wrappers
// Base class:  no
// -----------------------------------------------------------------------
class tNdsOS
{
public:
  static tNdsOS* Instance();

  int          CreateProcess(tTaskName name
                            ,void (*task)(void *pd)
                            ,unsigned char priority
                            ,int &process_handle);

  int           CreateSemaphore (void **sem_handle, int  init_val);
  int           RequestSemaphore (void *sem_handle);
  int           ReleaseSemaphore (void *sem_handle);

  void          EnterCriticalSection();
  void          ExitCriticalSection();

  unsigned long TickPerSec();
  void          Delay(unsigned long delay);
  unsigned long GetTimeInTicks();

  int           SendMessage (int process_handle, unsigned long message);
  int           GetMessage (int process_handle, unsigned long *message);
  int           SendMessageEx(int process_handle, unsigned long message, void *payload, unsigned char payload_size);
  int           GetMessageEx(int process_handle, void *payload, unsigned char payload_size);
  int           GetMessageWithoutFree(int process_handle, OSMsg **msg_p);
  int           SendMessageSync(int process_handle, unsigned long message, void *payload, unsigned char payload_size, void* return_payload, unsigned char ret_payload_size);
  unsigned long GetTaskHandle();
  int          SetTimerAction(TimerAvailableNotificationAction act);
  TimerAvailableNotificationAction GetTimerAction(int i){return timerActions_[i];};
  unsigned long GetTaskId();
private:
  tNdsOS();

  struct OS_TASK
  {
     bool in_use_;
     tTaskName name_;
     OS_EVENT* event_queue_;
     unsigned char tag_; //destId for Post\Pend
     unsigned short queue_size_;
     unsigned short stack_size_;
     unsigned short priority_;
     unsigned long stack_[MAX_STACK_SIZE/4];
     void* queue_[MAX_QUEUE_SIZE];
  };

  OS_TASK tasks_[MAX_TASKS];
  TimerAvailableNotificationAction timerActions_[MAX_TIMER_ACTIONS];
};


//C wrapper for SetTimerAction method
extern "C"
{
  int SetTimerAction(TimerAvailableNotificationAction act);
}


// -----------------------------------------------------------------------
// Class name:  tNdsRecursiveSemaphore// Description: implementation of recursive functionality of semaphore
// Base class:  no
// -----------------------------------------------------------------------
class tNdsRecursiveSemaphore
{
public:
  tNdsRecursiveSemaphore();
  
  void  Init();
  int   Lock();
  int   Unlock();
  operator void*();
private:
  unsigned long taskId_;
  long lock_counter;
  void* semHandle_;
  int result_;
};//tNdsRecursiveSemaphore


// -----------------------------------------------------------------------
// Class name:  tSemaphoreGuard
// Description: implementation guard
// Base class:  no
// -----------------------------------------------------------------------
class tSemaphoreGuard
{
public:
  tSemaphoreGuard(tNdsRecursiveSemaphore& rec_sem)
    :recursiveSemaphore_(rec_sem)
  {
    recursiveSemaphore_.Lock();
  }
  ~tSemaphoreGuard()
  {
    recursiveSemaphore_.Unlock();
  }

private:
  tNdsRecursiveSemaphore& recursiveSemaphore_;
};

#endif //EPGSERUTILS_NDSOS_H
