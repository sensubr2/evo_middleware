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
*  Task/Module Name    :  DBManager: DSM-CC Table
*  File Name           :  dsmcc_tb.c
*  Author              :  Chris Power
*  Originated          :  27/06/01
*
*  Description         :  Initialisation of table_dsmcc and internal methods.
*                         DSMCC is considered a common table so it is
*                         acquired only in the common xconnection (normally
*                         live viewing) and their subtables are not discarded
*                         when an xconnection is destroyed.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:52:26  $
*
******************************************************************************/

#ifdef DSMCC_USED

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiinit.h"

/* Intermodule includes */
#include "dsmccdbm.h"
#include "coredbg.h"
#include "ca_core.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "core_cfg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"

#include "dsmcc_tb.h"
#include "dsmcc_st.h"

static void NewTransportStreamDSMCC(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteDSMCC(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableServiceDSMCC (TABLE *self, USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity, USHORT timeout, BOOLEAN update);
static STATUS DisableServiceDSMCC (TABLE *self, USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity);
static SUB_TABLE * GetDsmccSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, USHORT es_pid, UBYTE dsmcc_msg_type);
static SUB_TABLE * RemoveDsmccSubTable(TABLE *self, DSMCC_EXTENSIONS *dsmcc_extensions);
static void ScheduleTableDSMCC(TABLE *self, XCONNECTION xconnection);
static SUB_TABLE *GetFirstSubTableDSMCC(TABLE *self, XCONNECTION xconnection);
#ifdef NORTH_AMERICAN_CABLE
static TABLE *DsmccMatchTableId(USHORT table_id);
#endif /* NORTH_AMERICAN_CABLE */
/* CQ 897288*/
#ifdef THIRD_PARTY_SERVICES
extern BOOLEAN GetThirdPartyInteractiveState(void);
#endif /* THIRD_PARTY_SERVICES */

const TABLE_CLASS_DSMCC class_dsmcc =
{
    InitialiseTable,
    ScheduleTableDSMCC,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamDSMCC,
    SubTableCompleteDSMCC,
  GetFirstSubTableDSMCC,
    GetTableId,
    NULL,
    NULL,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
    DsmccMatchTableId,
#endif /* NORTH_AMERICAN_CABLE */
    EnableServiceDSMCC,
    DisableServiceDSMCC,
};

/* Dsmcc table object instantiation */

TABLE_DSMCC table_dsmcc =
{
  &class_dsmcc,
  DSMCC,
  0,
  0,
  NULL,
  (ACQUISITION_CONTROLLER *)&scheduler,
  NULL,
  FALSE           /* negative filtering */
};


/*******************************************************************************
 *
 *  Function Name :  NewTransportStreamDSMCC
 *  Description   :  Method invoked when a new transport stream is selected.
 *                   It deletes all the DSMCC subtables only if the new TS is
 *                   in the xconnection used to get the global tables and
 *                   if the new network is unknown.
 *
 *  Parameters    :  TABLE *self, TRANSPORT_REF *transport_ref,
 *                   XCONNECTION xconnection
 *  Changes       :  table_dsmcc
 *  Returns       :  None
 *
 ******************************************************************************/
static void NewTransportStreamDSMCC(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

  /* Check if the xconnection with new TS is being used to keep this table */
  if (GetCommonXconnectionNumber() == xconnection)
  {
    if(self->sub_table != NULL)
    {
        sub_table = self->sub_table;
#ifdef THIRD_PARTY_SERVICES
        if((ActionStopSIAcquire(self,transport_ref) != OK)
            &&(GetThirdPartyInteractiveState() == (BOOLEAN)FALSE)
            &&(GetThirdPartyPurchaseStatus() == (BOOLEAN)FALSE))
#else
        if(ActionStopSIAcquire(self,transport_ref) != OK)
#endif /*THIRD_PARTY_SERVICES*/
        {
            while (sub_table != NULL)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
            return;
        }
        else
        {
            while (sub_table != NULL)
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
        }
    }

    if(!transport_ref->valid) /* unknown network */
    {
      while((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
      {
        (*sub_table->class->FreeSections)(sub_table);
        (*free_dsmcc_sub_tables.Push)(&free_dsmcc_sub_tables, sub_table);
      }
    }
  }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteDSMCC
 *  Description   : Callback invoked when dsmcc subtable acquisition is complete
 *                : or times out. Notifies DSMCC engine if the subtable has
 *                  arrived or if the time-out has expired.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_dsmcc, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteDSMCC (TABLE *self, SUB_TABLE *sub_table)
{
  /* The parameter self is unused, but it is passed in to maintain
     a common signature for the subTableComplete functions. */

  TID_EXTENSIONS tid_extensions;
  USHORT es_pid;
  UBYTE dsmcc_msg_type;
  USHORT identity;
  BOOLEAN update;

  update = ((SUB_TABLE_DSMCC *)sub_table)->update;
  /*Send message to DSMCC Engine ONLY if complete sub_table acquired.
  DSMCC Engine cannot procees incomplete sub_table!*/

  if((*sub_table->class->Status)(sub_table, ST_COMPLETE))
  {
    /*If new version of the table then notify DSMCC*/
    if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
      (*sub_table->class->GetExtensions)(sub_table, &tid_extensions);
      es_pid = ((SUB_TABLE_DSMCC *)sub_table)->pid;
      dsmcc_msg_type = ((SUB_TABLE_DSMCC *)sub_table)->table_id;
      identity = (USHORT)tid_extensions.table_id_extension_1;
      DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteDSMCC", "DSMCC Complete for es_pid: %lu, dsmcc_msg_type: %lu, identity: %lu, update: %lu",
                es_pid,dsmcc_msg_type,identity,update));

      /* notify dsmcc task */
      NewDsmcc(es_pid, dsmcc_msg_type, identity);
    }

    /* Reschedule the acquisition if update monitoring enabled */
    if(update != FALSE)
    {
      (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
    }
  }
  else
  {
    /* Reschedule the acquisition*/
    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);

    /* Acquisition has timed out - tell DSMCC Engine. */
    (*sub_table->class->GetExtensions)(sub_table, &tid_extensions);
    es_pid = ((SUB_TABLE_DSMCC *)sub_table)->pid;
    dsmcc_msg_type = ((SUB_TABLE_DSMCC *)sub_table)->table_id;
    identity = (USHORT)tid_extensions.table_id_extension_1;
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteDSMCC", "Warning: DSMCC timeout for es_pid: %lu, dsmcc_msg_type: %lu, identity: %lu, update: %lu",
            es_pid,dsmcc_msg_type,identity,update));

    DsmccTimeout(es_pid, dsmcc_msg_type, identity);
  }
}


/*******************************************************************************
 *
 *  Function Name : EnableServiceDSMCC
 *  Description   : Enables acquisition of the specified dsmcc subtable.
 *
 *  Parameters    : *self Pointer to the TABLE class (table_dsmcc)
 *                : es_pid
 *                : dsmcc_msg_type
 *                : identity
 *                : timeout
 *                : update
 *  Changes       : Could change *self
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS EnableServiceDSMCC(TABLE *self,
                                 USHORT es_pid,
                                 UBYTE dsmcc_msg_type,
                                 USHORT identity,
                                 USHORT timeout,
                                 BOOLEAN update)
{
  TID_EXTENSIONS st_extensions;
  STATUS status = DSMCC_TABLE_ENABLED;
  SUB_TABLE *sub_table;
  XCONNECTION xconnection;

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceDSMCC", "entered with es_pid: %lu, dsmcc_msg_type: %lu, identity: %lu, timeout: %lu, update: %lu",
                     es_pid,dsmcc_msg_type,identity,timeout,update));

  st_extensions.table_id_extension_1 = identity;
  st_extensions.sub_table_id_mask = EXTENSIONS_1;
  xconnection = XCGetDecXconnection();

  if(GetDsmccSubTable(self, &st_extensions, es_pid, dsmcc_msg_type) == NULL)
  {
    if((sub_table = (*free_dsmcc_sub_tables.Pop)(&free_dsmcc_sub_tables)) != NULL)
    {
      (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
      /* update pid */
      (*((SUB_TABLE_DSMCC *)sub_table)->class->SetPid)(sub_table, es_pid);
      (*((SUB_TABLE_DSMCC *)sub_table)->class->SetTableId)(sub_table, dsmcc_msg_type);
      (*((SUB_TABLE_DSMCC *)sub_table)->class->SetTimeout)(sub_table, timeout);
      (*((SUB_TABLE_DSMCC *)sub_table)->class->SetUpdate)(sub_table, update);
      (*((SUB_TABLE_DSMCC *)sub_table)->class->SetXconnection)(sub_table, xconnection);

      AddSubTable(self, sub_table);

      /* schedule if no other currently scheduled */
      (*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY); /* FOR TESTING */
    }
    else
    {
      status = MAX_DSMCC_ENABLED;
    }
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceDSMCC", "exit with status: 0x%X for es_pid: %lu, dsmcc_msg_type: %lu, identity: %lu, timeout: %lu, update: %lu",
                     status, es_pid,dsmcc_msg_type,identity,timeout,update));

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableServiceDSMCC
 *  Description   : Disables acquisition of the specified DSMCC table.
 *
 *  Parameters    : TABLE *self, USHORT es_pid,
 *                  UBYTE dsmcc_msg_type, USHORT identity
 *  Changes       : Could change *self, scheduler...
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS DisableServiceDSMCC(TABLE *self,
                                  USHORT es_pid,
                                  UBYTE dsmcc_msg_type,
                                  USHORT identity)
{
  SUB_TABLE *sub_table;
  DSMCC_EXTENSIONS st_extensions;
  STATUS status = DSMCC_TABLE_DISABLED;

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableServiceDSMCC", "entered with es_pid: %lu, dsmcc_msg_type: %lu, identity: %lu",
                     es_pid,dsmcc_msg_type,identity));

  st_extensions.pid = es_pid;
  st_extensions.table_id = (UBYTE) dsmcc_msg_type;
  st_extensions.table_id_extension_1 = identity;
  st_extensions.sub_table_id_mask = EXTENSIONS_1;

  if((sub_table = RemoveDsmccSubTable(self, &st_extensions)) != NULL)
  {
    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    if (STATUS_SET(sub_table->status,ST_NO_SI_ACQUIRE))
    {
        RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
    }
    (*sub_table->class->FreeSections)(sub_table);
    (*free_dsmcc_sub_tables.Push)(&free_dsmcc_sub_tables, sub_table);
  }
  else
  {
    status = DSMCC_TABLE_NOT_ENABLED;
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableServiceDSMCC", "exit with status: 0x%X for es_pid: %lu, dsmcc_msg_type: %lu, identity: %lu",
                     status, es_pid,dsmcc_msg_type,identity));

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetDsmccSubTable
 *  Description   : Returns subtable that matches with table extensions, pid and
 *                  table_id given as parameters.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions,
 *                  USHORT es_pid, UBYTE dsmcc_msg_type
 *  Changes       : None
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * GetDsmccSubTable(TABLE *self,
                                    TID_EXTENSIONS *tid_extensions,
                                    USHORT es_pid,
                                    UBYTE dsmcc_msg_type)
{
  BOOLEAN sub_table_found = FALSE;
  TID_EXTENSIONS st_extensions;
  SUB_TABLE *sub_table;

  sub_table = self->sub_table;

  while(sub_table != NULL)
  {
      (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

      /* The follow through in the switch statement below is intentional;
         the usage of any particular table id extension necessarily entails
         the usage of those which follow in the switch. */
/* CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
        switch (tid_extensions->sub_table_id_mask)
        {
            case EXTENSIONS_123:
                if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
                  break;
            case EXTENSIONS_12:
              if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
                break;
            case EXTENSIONS_1:
              if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
                break;
            case EXTENSIONS_NONE:
              if((((SUB_TABLE_DSMCC *)sub_table)->pid == es_pid) && (((SUB_TABLE_DSMCC *)sub_table)->table_id == dsmcc_msg_type))
              {
                sub_table_found = TRUE;
              }
              else
                break;
            default:
                break;
        }
/*lint +e616*/

    if(!sub_table_found)
    {
      sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
    else
    {
      break;
    }
  }
  return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : RemoveSubTable
 *  Description   : Remove the subtable that matches with table extensions
 *                  given. A pointer to that subtable is returned.
 *
 *  Parameters    : TABLE *self, DSMCC_EXTENSIONS *dsmcc_extensions
 *  Changes       : table_dsmcc
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * RemoveDsmccSubTable(TABLE *self, DSMCC_EXTENSIONS *dsmcc_extensions)
{
  SUB_TABLE *sub_table;
  SUB_TABLE *prev_sub_table = NULL;
  TID_EXTENSIONS st_extensions;
  BOOLEAN sub_table_found = FALSE;

  sub_table = self->sub_table;

  while((sub_table != NULL) && (sub_table_found == FALSE))
  {
      (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

      /* The follow through in the switch statement below is intentional;
         the usage of any particular table id extension necessarily entails
         the usage of those which follow in the switch. */
/* CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
        switch (dsmcc_extensions->sub_table_id_mask)
        {
            case EXTENSIONS_123:
              if(st_extensions.table_id_extension_3 != dsmcc_extensions->table_id_extension_3)
                break;
            case EXTENSIONS_12:
              if(st_extensions.table_id_extension_2 != dsmcc_extensions->table_id_extension_2)
                break;
            case EXTENSIONS_1:
              if(st_extensions.table_id_extension_1 != dsmcc_extensions->table_id_extension_1)
                break;
            case EXTENSIONS_NONE:
              if((((SUB_TABLE_DSMCC*)sub_table)->pid == dsmcc_extensions->pid) &&
                 (((SUB_TABLE_DSMCC*)sub_table)->table_id == dsmcc_extensions->table_id))
              {
                sub_table_found = TRUE;
              }
              else
                break;
            default:
              break;
        }
/*lint +e616*/

    if(!sub_table_found)
    {
      prev_sub_table = sub_table;
      sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
  }

  if(sub_table_found)    /* remove from sub-table list */
  {
    LockTable(self, 0);

    if(prev_sub_table == NULL)
    {
      self->sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
    else
    {
      (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, (*sub_table->class->GetNextSubTable)(sub_table));
    }
    UnlockTable(self);
  }
  return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : ScheduleTableDSMCC
 *  Description   : Don't schedule complete DSMCC table
 *                  Individual Subtable scheduling is handled by DSMCC engine
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ScheduleTableDSMCC(TABLE *self, XCONNECTION xconnection)
{

}


#ifdef NORTH_AMERICAN_CABLE
/*******************************************************************************
 *
 *  Function Name : DsmccMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *DsmccMatchTableId(USHORT table_id)
{
    SUB_TABLE *sub_table = (*table_dsmcc.class->GetFirstSubTable)((TABLE *)&table_dsmcc, XCONNECTION_INVALID);

    while(sub_table)
    {
        if((*table_dsmcc.class->GetTableId)((TABLE *)&table_dsmcc, sub_table) == table_id)
            return((TABLE *)&table_dsmcc);

        /* can use GetNextSubTable() because DSMCC only uses common xconnection */
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    return(NULL);
}
#endif /* NORTH_AMERICAN_CABLE */
SUB_TABLE *GetFirstSubTableDSMCC(TABLE *self, XCONNECTION xconnection)
{
  SUB_TABLE *sub_table = NULL;

  /* locate the same x-connection */
  sub_table = self->sub_table;

  if (xconnection == XCONNECTION_INVALID)
  {
      /* Access to a common table, common xconnection number to be used */
      xconnection = XCGetDecXconnection();
  }

  while(sub_table != NULL)
  {
    if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
    {
      return(sub_table);
    }

    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
  }

  return(NULL);
}
#else
static char DummyVar; /* ST20 compiler doesn't like empty files */
#endif

