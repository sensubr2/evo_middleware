/*****************************************************************************
*  Copyright (c) 2006-2007  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  OIG Client
*  Task/Module Name    :  OQTP Engine
*  File Name           :  NdsOs.hpp
*  Author              :  ibriskma
*  Originated          :  2006/09/26 00:00:00 GMT
*
******************************************************************************/

#ifndef OIG_NDSOS_HPP
#define OIG_NDSOS_HPP

#ifdef WIN32
#include <winsock2.h>
#endif

#define MAX_TASKNAME_SIZE 7
#define MAX_TIMER_ACTIONS 10

typedef void (* TimerAvailableNotificationAction) (void);

//enum tTaskId {OIG_TASK_NAME=0, OIG_MAX_TASKS};
enum tTaskId {OQTP_TASK, OIG_MAX_TASKS};
// -----------------------------------------------------------------------
// Class name:  tNdsOS
// Description: collection if MW/OS utility wrappers
// Base class:  no
// -----------------------------------------------------------------------
class tNdsOS
{
public:
  static tNdsOS* Instance();
  int CreateTask(tTaskId taskId
                ,char* name
                ,void (*task)(void *pd)
                ,unsigned char priority);
  int           CreateSemaphore (void **sem_handle, int  init_val);
  int           RequestSemaphore (void *sem_handle);
  int           ReleaseSemaphore (void *sem_handle);

  void          EnterCriticalSection();
  void          ExitCriticalSection();

  //unsigned long TickPerSec();
  //void          Delay(unsigned long delay);
  //unsigned long GetTimeInTicks();

  int           SendMessage (tTaskId name, unsigned long message);
  int           GetMessage (tTaskId name, unsigned long *message);
  int           SendMessageEx(tTaskId name, unsigned long message, void *payload, unsigned char payload_size);
  int           GetMessageEx(tTaskId name, void *payload, unsigned char payload_size);
  unsigned long GetTaskHandle();
  int          SetTimerAction(TimerAvailableNotificationAction act);
  TimerAvailableNotificationAction GetTimerAction(int i){return timerActions_[i];};
  unsigned long GetTaskId();
private:
  tNdsOS();

  struct OS_TASK
  {
     bool          inUse_;
     char          name_[MAX_TASKNAME_SIZE];
     unsigned long queueSize_;
     unsigned long stackSize_;
     int           priority_;
     int           queueItemSize_;
     unsigned long processHandle_;
  };

  OS_TASK tasks_[OIG_MAX_TASKS];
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
  int result_;
//#ifdef WIN32
  //CRITICAL_SECTION semHandle_;
//#else
  void* semHandle_;
//#endif
};//tNdsRecursiveSemaphore

inline tNdsRecursiveSemaphore::tNdsRecursiveSemaphore()
:result_(0/*TODO: OQTP_STATUS_OK*/)
#ifndef WIN32
,semHandle_(0)
#endif
{
}//tNdsRecursiveSemaphore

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

#endif //OIG_NDSOS_HPP
