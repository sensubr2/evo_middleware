/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: DSM-CC DB Manager Interface
*  File Name           :  dsmccdbm.c
*  Author              :  Chris Power
*  Originated          :  27/06/01
*
*  Description         :  Interface to be used by DSMCC task to enable and
*                         disable the acquisition of DSMCC tables in DBM.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:52:46  $
*
******************************************************************************/

#ifdef DSMCC_USED

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"

/* Intermodule includes */
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coretask.h"
#include "dsmccdbm.h"

/*******************************************************************************
 *
 *  Function Name : DSMCCEnableMsg
 *  Description   : Send a message to DBM task (from DSM task) to enable
 *                  DSMCC tables.
 *
 *  Parameters    : USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity,
 *                  USHORT timeout, BOOLEAN update
 *  Changes       : None.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DSMCCEnableMsg(USHORT es_pid,
                      UBYTE dsmcc_msg_type,
                      USHORT identity,
                      USHORT timeout,
                      BOOLEAN update)
{
  STATUS status;
  STATUS dsmcc_status = ERROR;
  DBM_PL_ENABLE_DSMCC ev_pl;
  ULONG ret_ev;
  DBM_PL_SYNC_RETURN ret_pl;

  ev_pl.es_pid = es_pid;
  ev_pl.dsmcc_msg_type = dsmcc_msg_type;
  ev_pl.identity = identity;
  ev_pl.timeout = timeout;
  ev_pl.update = update;

  status = OSQEasyPostSync(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           DSM_TASK,
                           DBM_TASK,
                           DBM_EV_ENABLE_DSMCC,
                           &ret_ev,
                           &ret_pl,
                           sizeof(ret_pl));

  if(status == OK)
  {
    dsmcc_status = ret_pl.status;
  }
  return(dsmcc_status);
}


/*******************************************************************************
 *
 *  Function Name : DSMCCDisableMsg
 *  Description   : Send a message to DBM task (from DSM task) to disable
 *                  DSMCC tables.
 *
 *  Parameters    : USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity
 *  Changes       : None.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DSMCCDisableMsg(USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity)
{
  STATUS status;
  STATUS dsmcc_status = ERROR; /* Was DBMERROR */
  DBM_PL_DISABLE_DSMCC ev_pl;
  ULONG ret_ev;
  DBM_PL_SYNC_RETURN ret_pl;

  ev_pl.es_pid = es_pid;
  ev_pl.dsmcc_msg_type = dsmcc_msg_type;
  ev_pl.identity = identity;

  status = OSQEasyPostSync(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           DSM_TASK,
                           DBM_TASK,
                           DBM_EV_DISABLE_DSMCC,
                           &ret_ev,
                           &ret_pl,
                           sizeof(ret_pl));

  if(status == OK)
  {
    dsmcc_status = ret_pl.status;
  }
  return(dsmcc_status);
}


#else
static char DummyVar; /* ST20 compiler doesn't like empty files */
#endif

