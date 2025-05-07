/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV-Core
*  Task/Module Name    : pscstubs.c
*  File Name           :
*  Author              : Anxo Cerqueiro
*  Originated          : 20/02/2002
*
*  Description         : Stubs of 048 interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:04:58  $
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


XSTATUS X48_TRIGGER_Notify_Start(XCONNECTION connection)
{
  return(OK);
}

XSTATUS X48_TRIGGER_Notify_Info(      XCONNECTION    connection,
                                const XTRIGGER_INFO* info)
{
  return(OK);
}

XSTATUS X48_TRIGGER_Notify_LinkedInfo(      XCONNECTION     connection,
                                      const XLOCATOR_EVENT* linked_event,
                                      const XTRIGGER_INFO*  event_info)
{
  return(OK);
}

XSTATUS X48_TRIGGER_Notify_Stop (XCONNECTION connection)
{
  return(OK);
}

XSTATUS X48_TRIGGER_NoPfInfo (XCONNECTION connection)
{
  return(OK);
}

XSTATUS X48_TIME_Notify_Available(const XTIME *time)
{
	return XSTATUS_OK;
}

XSTATUS X48_CONN_Notify_Connected(XCONNECTION connection, XCONN_CONNECT_RESULT reason)
{
    if (reason == XCONN_CONNECT_RESULT_OKAY)
	{
		XMW_CONN_Run(connection);
	}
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
