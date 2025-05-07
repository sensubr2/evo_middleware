/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dldtimer.c
*  Author              : Mike Ertl
*  Originated          :
*
*  Description         : Download timer functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   CoxD  $$Date:   Dec 18 1997 15:37:44  $
*
******************************************************************************/

#include <string.h>
#include <time.h>

#include "type.h"
#include "ucos.h"

#include "apitype.h"

#include "dldtype.h"
#include "dlderror.h"

#include "dldtimer.h"

#define SECONDS_IN_MINUTE       (60)
#define OS_TICKS_PER_SECOND     (100)

static TIMER_STRUCT dldtimer_timer_store;

/***************************************************************************
 Function Name  : DldTimerStart
 Description    : Starts off the download timer by setting the local
                  timedout_nds in dldtimer_timer_store
                  to the time and date when the timeout has been reached.
                  dld_timeout max value = 0xFFFF (65535) minutes
                                        = 45 days 12 hours 15 minutes

 Pre            : 
 Post           : 
 Parameters:    : The value of timeout in minutes required
 Global Effects : Sets dldtimer_timer_store to timedout time
 Returns:       : Returns DLD_TIMER_RUNNING
 ***************************************************************************/

STATUS DldTimerStart(USHORT minute_timeout)
{
  LONG add_seconds;

  add_seconds = (LONG)(minute_timeout) * SECONDS_IN_MINUTE;

  dldtimer_timer_store.start_ticks = OSTimeGet();
  dldtimer_timer_store.timeout_ticks = (ULONG)add_seconds * OS_TICKS_PER_SECOND;

  SetDiagnosticTimeout(minute_timeout);

  dldtimer_timer_store.timer_set = TRUE;

  return (DLD_TIMER_RUNNING);
}

/***************************************************************************
 Function Name  : DldTimerState
 Description    : Returns the state of the download timer ie running or
                  timedout.
 Pre            : 
 Post           : 
 Parameters:    :
 Global Effects :
 Returns:       : DLD_TIMEDOUT or DLD_TIMER_RUNNING or DLD_TIMER_NOT_SET
 ***************************************************************************/

STATUS DldTimerState(void)
{
  ULONG current_ticks;
  ULONG ticks_elapsed;
  STATUS status;

  if (dldtimer_timer_store.timer_set == TRUE) /* timer set */
  {
    current_ticks = OSTimeGet();

    if (current_ticks >= dldtimer_timer_store.start_ticks)
    {
      ticks_elapsed = current_ticks - dldtimer_timer_store.start_ticks;
    }
    else
    {
      ticks_elapsed = ((ULONG)(-1) - dldtimer_timer_store.start_ticks +
                       current_ticks);
    }

    if (ticks_elapsed < dldtimer_timer_store.timeout_ticks)
    {
      status = DLD_TIMER_RUNNING;
    }
    else
    {
      status = DLD_TIMEDOUT;
    }
  }
  else
  {
    status = DLD_TIMER_NOT_SET;
  }

  return (status);
}

/***************************************************************************
 Function Name  : DldTimerStop
 Description    : Set the stop time in download diagnostics.
 Pre            : 
 Post           : 
 Parameters:    :
 Global Effects :
 Returns:       : DLD_TIMER_STOPPED or DLD_TIMER_NOT_SET
 ***************************************************************************/

STATUS DldTimerStop(void)
{
  ULONG current_ticks;
  ULONG ticks_elapsed;
  STATUS status; 

  if (dldtimer_timer_store.timer_set == TRUE)
  {
    current_ticks = OSTimeGet();

    if (current_ticks >= dldtimer_timer_store.start_ticks)
    {
      ticks_elapsed = current_ticks - dldtimer_timer_store.start_ticks;
    }
    else
    {
      ticks_elapsed = ((ULONG)(-1) - dldtimer_timer_store.start_ticks +
                       current_ticks);
    }

    dldtimer_timer_store.timeout_ticks = ticks_elapsed;

    SetDiagnosticTimeCompleted();

    status = DLD_TIMER_STOPPED; 
  }
  else
  {
    status = DLD_TIMER_NOT_SET;
  }

  return (status);
}

/***************************************************************************
 Function Name  : DldTimerReset
 Description    : Reset the time (make it unavailable)
 Pre            : 
 Post           : 
 Parameters:    :
 Global Effects :
 Returns:       : None
 ***************************************************************************/

void DldTimerReset(void)
{
  dldtimer_timer_store.timer_set = FALSE;
}
