/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :
*  File Name           :  xtv_supt.c
*  Author              :  Chris Power
*  Originated          :
*
*  Description         :  XTV support functions
*
******************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "database.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "xt_t048.h"
#include "device.h"
#include "apisvm.h"
#include "database.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "xconn.h"
#include "sienq.h"
#include "ca_core.h"


/* STUB */
XSTATUS X48_TRIGGER_Notify_Start(XCONNECTION connection)
{
  return(OK);
}

/* STUB */
XSTATUS X48_TRIGGER_Notify_Info(      XCONNECTION    connection,
                                const XTRIGGER_INFO* info)
{
  return(OK);
}

/* STUB */
XSTATUS X48_TRIGGER_Notify_LinkedInfo(      XCONNECTION     connection,
                                      const XLOCATOR_EVENT* linked_event,
                                      const XTRIGGER_INFO*  event_info)
{
  return(OK);
}

/* STUB */
XSTATUS X48_TRIGGER_Notify_Stop (XCONNECTION connection)
{
  return(OK);
}

/* STUB */
XSTATUS X48_TRIGGER_NoPfInfo (XCONNECTION connection)
{
  return(OK);
}

/*********************************************************************/
/* Function: X48_TIME_Notify_Available                               */
/*                                                                   */
/* Description: the current system time.                             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XTIME          IN      The current time.                        */
/*********************************************************************/
XSTATUS X48_TIME_Notify_Available(const XTIME *time)
{
	return XSTATUS_OK;
}
/*********************************************************************************
		PSC notification functions stubs
**********************************************************************************/
XSTATUS X48_CONN_Notify_Connected(XCONNECTION connection, XCONN_CONNECT_RESULT reason)
{
    return XSTATUS_OK;
}
XSTATUS X48_CONN_Notify_Speed(XCONNECTION connection, XLONG speed)
{
    return XSTATUS_OK;
}
XSTATUS X48_CONN_Notify_Position(XCONNECTION  connection, XLONG position_milli)
{
    return XSTATUS_OK;
}
XSTATUS X48_CONN_Notify_Duration(XCONNECTION  connection, XULONG duration)
{
    return XSTATUS_OK;
}
XSTATUS X48_CONN_Notify_Running(XCONNECTION connection, XCONN_RUN_RESULT reason)
{
    return XSTATUS_OK;
}

XSTATUS X48_CONN_Notify_Stopped(XCONNECTION connection, XCONN_STOP_RESULT reason)
{
    return XSTATUS_OK;
}
XSTATUS X48_CONN_Notify_Eof(XCONNECTION connection, XEOF_POSITION begin_or_end)
{
    return XSTATUS_OK;
}
XSTATUS X48_SEMS_Notify_Changed(void)
{
    return XSTATUS_OK;
}
XSTATUS X48_TRIGGER_Notify_Status(XCONNECTION connection, XTRIGGER_STATUS event_status)
{
    return XSTATUS_OK;
}

void X48_XTVServicesMWInit(void)
{
}


/*********************************************************************************
		CASM notification functions stubs
**********************************************************************************/
int CA_Initialise(ULONG core_version, ULONG *ca_version)
{
	return OK;
}
void   CA_RunVerifier(void)
{
}
void   CA_SetOperatingMode(OPERATING_MODES operating_mode)
{
}
int CA_EnableService(TAG connection, USHORT pmt_program_number,
    USHORT elementary_pids[])
{
    int i;
    for (i = 0; elementary_pids[i]; i++)
    {
        CORE_CaStartDecoding(connection, elementary_pids[i]);
    }
    return OK;
}
int CA_EnableLiveService(TAG connection, USHORT pmt_program_number,
    USHORT elementary_pids[])
{
    int i;
    for (i = 0; elementary_pids[i]; i++)
    {
        CORE_CaStartDecoding(connection, elementary_pids[i]);
    }
    return OK;
}
int CA_EnableServicePlayback(TAG connection, USHORT pmt_program_number,
    USHORT elementary_pids[])
{
    int i;
    for (i = 0; elementary_pids[i]; i++)
    {
        CORE_CaStartDecoding(connection, elementary_pids[i]);
    }
    return OK;
}
int CA_EnableServiceRecord(TAG connection, USHORT pmt_program_number,
    USHORT elementary_pids[])
{
    int i;
    for (i = 0; elementary_pids[i]; i++)
    {
        CORE_CaStartDecoding(connection, elementary_pids[i]);
    }
    return OK;
}
int CA_DisableService(TAG connection)
{
	return OK;
}
void CA_BitmapRemoved(TAG connection)
{
}

