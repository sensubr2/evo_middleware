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
*  File Name           :  PscMain.cpp
*  Author              :  ibriskma
*  Originated          :  2005/04/04 14:31:45 GMT
*
******************************************************************************/
extern "C"
{
#include <stdio.h>
#include <string.h>
#include <time.h>


#include <type.h>
#include <apitype.h>
#include <ucos.h>
#include <xt_t048.h>
#include <xtvtypes.h>
#include <xtv1_037.h>

#include "debuglog.h"
}

#include "ndsos.hpp"
/*
#include "NvramDB.hpp"
#include "FlashDB.hpp"*/
#include "client.hpp"

#include "pvr.hpp"
/*
#include "CatalogEngine.hpp"
#include "SEMSMonitor.hpp"
*/
#include "debugtrace.hpp"


const unsigned char  PSC_TASK_PRIORITY = 222;   //same as real PSC in uCOS-256tasks

typedef struct
{
    XSTATUS                 xstatus;
    // Other types can be added to be returned when synchronous event is posted
} PSC_PL_SYNC_RETURN;


// Event handler structure
typedef struct sys_event_handler
{
    ULONG event;
    XSTATUS (*Handler)(void *payload);
}EVENT_HANDLER;

// Event handler structure for events that return data as well as STATUS
typedef struct sys_data_ret_event_handler
{
    ULONG event;
    XSTATUS (*Handler)(void *payload, PSC_PL_SYNC_RETURN *ret_data);
}DATA_RETURN_EVENT_HANDLER;

// HANDLERS
static EVENT_HANDLER psc_handler[] =
{
  //{PSC_EV_REQUEST_LIVE,               ActionRequestLiveConnection},
  //{PSC_EV_STOP_LIVE,                  ActionStopLiveConnection},
  {PSC_EV_NOTIFY_CONNECTED,           Action048NotifyConnected},
  {PSC_EV_NOTIFY_RUNNING,             Action048NotifyRunning},
  {PSC_EV_NOTIFY_STOPPED,             Action048NotifyStopped},
  {PSC_EV_NOTIFY_DISCONNECTED,        Action048NotifyDisconnected},
  {PSC_EV_DISABLE_PVR,                Action048DisablePvr},
//  {PSC_EV_TIMER,                      InternalTimeoutCallback},
//  {PSC_EV_SEMS_CHANGE,                Action048NotifySemsChanged},
//  {PSC_EV_SEMS_AVAILABLE,             Action048NotifyRecordPermitted},
//  {PSC_EV_NOTIFY_CHAN_OBJ_CHANGE,     ActionNotifyCOIDChange},
  {PSC_EV_NOTIFY_INFO,                Action048NotifyInfo},
//  {PSC_EV_APG_AVAILABLE,              Action048NotifyAPGAvailable},
  {PSC_EV_CONFIG_LIVE_CONN,           ActionConfigureLiveConnection},
  {PSC_EV_STOP_ALL_LIVE_CONN,         ActionStopAllLiveConnections},
  {PSC_EV_NONE,                       0} // terminate list
};

static DATA_RETURN_EVENT_HANDLER psc_data_return_handler[] =
{
    {PSC_EV_NONE,           0} // terminate list
};


extern "C" OS_EVENT *task_sync_sem;

//extern "C" static void PscLiteTask (void *pdata);
extern "C" void PscLiteTask (void *pdata);
#if defined(PSCLITE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
extern "C" void XTVServicesMWDebugInit();

extern "C" void XDEBUG_Start();
#endif



#ifdef XTV_6_0_SUPPORTED

XSTATUS XINIT_MWXTVServicesEnterRunStage(XINIT_RUN_STAGE run_stage, void *reserved)
{
	if(run_stage == E_XINIT_RUN_STAGE_MW_READY)
	 X48_XTVServicesMWInit();

	return XSTATUS_OK;
}

#endif

XSTATUS X48_XTVServicesMWInit(void)
{
  int process_handle = 0;

  #if defined(PSCLITE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
  XTVServicesMWDebugInit();
  XDEBUG_Start();
  #endif

  return tNdsOS::Instance()->CreateProcess(PSC_TASK_NAME
                              ,PscLiteTask
                              ,PSC_TASK_PRIORITY
                              ,process_handle);
}


#if 0
static unsigned char *fillBuffer;

void CleanNvram()
{
  int stat = 0;
  fillBuffer = (unsigned char *)APIMalloc(32 *1024);

  memset(fillBuffer, 0xff, 32*1024);

  stat = HDIWriteNvram(0, 32*1024, fillBuffer);

  stat = HDIReadNvram(0,  32*1024, fillBuffer);
  APIFree((void *)fillBuffer);

  return;
}
#endif
extern XSTATUS SignupEngineInit(void);
extern "C" const char *GetPSCLiteRcsId();

extern "C"
void PscLiteTask (void *pdata)
{
  UNUSED_ARG(pdata)

    EVENT_HANDLER *h;
    DATA_RETURN_EVENT_HANDLER *drh;
    PSC_PL_SYNC_RETURN return_payload;
    OSMsg *msg = (OSMsg *)NULL;
    ULONG event;
    void *payload;
    XSTATUS handler_status;
    int result = 0;

    // This is just to keep reference to the RcsId string
    const char *ver = GetPSCLiteRcsId();
    if (ver) {};

    // Wait for the task synchronization semaphore
    tNdsOS::Instance()->RequestSemaphore(task_sync_sem);//OSSemPend (task_sync_sem, 0,  &err);
    #if 0
#ifdef PSC_SERIAL_DEBUG
#ifdef EPGS_TEST
    tTraceDebug::SetTraceLevel((tTraceComponent)(TRACE_ALL & ~TRACE_PVR), TRACE_FULL);
#else
    tTraceDebug::SetTraceLevel((tTraceComponent)(TRACE_ALL & ~TRACE_PVR), (tTraceLevel)(TRACE_FULL & ~TRACE_INFO));
#endif
#endif

    int doCleanup = 0;
    int doFormat = 0;
    if (doCleanup)
      CleanNvram();

    tNvramDb::Init();
    tFlashDB::Init();
    #endif

    tClientDBTable::Instance()->Init();
    tPvrEngine::Instance()->Init();
#if 0
    PSC_DEBUGLOGF(("!!! PVR Module IS Initalitsed**********. !!! "));

    tCatalogEngine::Instance()->Init();

    SignupEngineInit();

    tSEMSMonitor::Instance()->Init();
#endif
    // Now return the semaphore back to the system
    tNdsOS::Instance()->ReleaseSemaphore(task_sync_sem);//OSSemPost(task_sync_sem);

    // Enter an endless loop
    while (1)
    {
        // wait to extract an event from the SVM queue
        // wait indefinitely if required
      result = tNdsOS::Instance()->GetMessageWithoutFree(PSC_TASK_NAME, &msg);
      //msg = OSQPend(PSC_EV_QUEUE, NO_TIMEOUT, &err);
      if (result != XSTATUS_OK)
      {
        PSC_DEBUGLOGF(("!!! Fatal Error: PSC thread failed. !!! "));
      }

      event = msg->msg_ev;
      payload = msg->msg_pl;

      // set handler location and find the event handler if possible
      h = psc_handler;
      handler_status = NOT_OK;
      while(h->Handler)
      {
      /*  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);*/
        if (event == h->event)  // found handler
        {
            handler_status = (*h->Handler)(payload);
            break; // from while loop
        }
        else
        {
            h++; // try next handler
        }
      }

      if (!h->Handler)
      {
          // none of the above "normal" handlers matched, see if it is one of
          //    the data return hanlders
          drh = psc_data_return_handler;
          while(drh->Handler)
          {
              if (event == drh->event)  // found handler
              {
                  handler_status = (*drh->Handler)(payload, &return_payload);
                  break; // from while loop
              }
              else
              {
                  drh++; // try next handler
              }
          }
      }

      // If using a pending mailbox then get the function status and
      // return it to the APPLICATION
      if (msg->mailbox)
      {
          return_payload.xstatus = handler_status;
          OSSyncResponse(&return_payload, sizeof(return_payload), msg->mailbox,
                          PSC_TASK_NAME, 0, PSC_EV_SYNC_RETURN, msg->mb_count);
      }
      // Free the message buffer if there is a message
      if (msg)
      {
          OSFreeMsgBuffer(msg);
      }
    }
}


XSTATUS X48_TIME_Notify_Available(const XTIME *time)
{
  UNUSED_ARG(time)
  //tCatalogEngine::Instance()->TimerAvailable();
  TimerAvailableNotificationAction act;
  for(int i=0;i<MAX_TIMER_ACTIONS;i++)
  {
    act = tNdsOS::Instance()->GetTimerAction(i);
    if (act) act();
  }

  return XSTATUS_OK;
}


/*********************************************************************/
/* Function: X48_Notify_Record_Permitted                             */
/*                                                                   */
/* Description: Notify the PSC that SEMS module is available         */
/*                                                                   */
/* Returns: void                                                     */
/*                                                                   */
/* Parameters:                                                       */
/*   none                                                            */
/*********************************************************************/
void X48_Notify_Record_Permitted (void)
{
  PSC_DEBUGLOGF(("X48_Notify_Record_Permitted: sending message to the queue"));

  tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_SEMS_AVAILABLE, 0, 0);
  tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_APG_AVAILABLE, 0, 0);
}

/*********************************************************************/
/* Function: X48_SEMS_Notify_Changed                                 */
/*                                                                   */
/* Description: Notify the PSC that one of events that are being     */
/*              monitored has changed its scheduled time.            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    not applicable in this realisation.      */
/*   XSTATUS_ERROR          not applicable in this realisation.      */
/*                                                                   */
/* Parameters:                                                       */
/*   none                                                            */
/*********************************************************************/
XSTATUS X48_SEMS_Notify_Changed(void)
{
    PSC_DEBUGLOGF(("X48_SEMS_Notify_Changed: sending message to the queue"));

    tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_SEMS_CHANGE, 0, 0);

    return (XSTATUS_OK);
}

void X48_Notify_Application_Starting (const MW_APPLICATION_DESC *pMW_appl_desc)
{
  UNUSED_ARG(pMW_appl_desc)
}

void X48_Notify_CA_Message (XULONG event_id,XULONG event_payload_handle)
{
  UNUSED_ARG(event_id)
  UNUSED_ARG(event_payload_handle)
}

void X48_Notify_CA_Request (_in_ XMW_CA_REQUEST_RESPONSE *pResponse,
              _in_ XULONG request_tag)
{
  UNUSED_ARG(pResponse)
  UNUSED_ARG(request_tag)
}
