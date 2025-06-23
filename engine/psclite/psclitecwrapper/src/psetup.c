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
*  Project Name        :  PSCLite
*  Task/Module Name    :  PSETUP
*  File Name           :  psetup.c
*  Author              :  Pranay Jain
*  Originated          :  22/09/2009 15:47:00 GMT
*
******************************************************************************/

#include "xtv1_037.h"
#include "p37_setup.h"

/* Static variable for keeping time before reminder value */
static XDURATION g_TimeBeforeReminder = 120000;

/* Static variable for keeping conflict interval value in Seconds*/
static XDURATION f_conflict_interval_time = 0;

PUBFUNC XSTATUS PSETUP_SetTimeBeforeReminder(_in_ XDURATION duration)
{
  if (duration < 0)
    return XSTATUS_PARAM_ERROR;

  g_TimeBeforeReminder = duration;
  return XSTATUS_OK;
}

PUBFUNC XSTATUS PSETUP_GetTimeBeforeReminder(_out_ XDURATION *pDuration)
{
  *pDuration = g_TimeBeforeReminder;
  return XSTATUS_OK;
}

PUBFUNC XSTATUS PUTIL_GetFatalErrorStatus(_in_out_ XDATA* pFatal_error_status)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS PINIT_XTVShutdown(void)
{
    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS PSETUP_SetConflictIntervalTime(_in_ XDURATION duration)
{
  f_conflict_interval_time = duration;
  return XSTATUS_OK;
}

PUBFUNC XSTATUS PSETUP_GetConflictIntervalTime(_out_ XDURATION *pDuration)
{
  *pDuration = f_conflict_interval_time;
  return XSTATUS_OK;
}

