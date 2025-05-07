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
*  Task/Module Name    :  DBManager: Event Information Reference Table
*  File Name           :  eitrf_tb.c
*  Author              :  Chris Power
*  Originated          :  26/7/01
*
*  Description         :  EIT-REF table initialisation and internal methods.
*                         This table is acquired as a common table, i.e.
*                         in only one xconnection.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.20  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:54:44  $
*
******************************************************************************/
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
#include "hdifront.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apisienq.h"


/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "sienq.h"
#include "ca_core.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "eitrf_tb.h"
#include "eitpf_tb.h"
#include "allocwdg.h"



static void NewTransportStreamEITREF(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteEITREF(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableServiceEITREF(TABLE *self, SERVICE_REF *service_ref);
static STATUS DisableServiceEITREF(TABLE *self, SERVICE_REF *service_ref);
static STATUS DisableAllServicesEITREF(TABLE *self);
static void SetPreviousXconnTsRefValidEITREF(TABLE *self,BOOLEAN valid);
static BOOLEAN GetPreviousXconnTsRefValidEITREF(TABLE *self);
static TABLE *EitRefMatchTableId(USHORT table_id);

const TABLE_CLASS_EIT_REF class_eit_ref =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamEITREF,
    SubTableCompleteEITREF,
    GetFirstSubTable,
    GetEitTableId,
    GetEitTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,

#endif /* NORTH_AMERICAN_CABLE */
    EitRefMatchTableId,
    EnableServiceEITREF,
    DisableServiceEITREF,
    DisableAllServicesEITREF,
    SetPreviousXconnTsRefValidEITREF,
    GetPreviousXconnTsRefValidEITREF
};

/* event information reference table object instantiation */

TABLE_EIT_REF table_eit_ref =
{
  &class_eit_ref,
  EIT_REF,
  0,
  0,
  NULL,
  (ACQUISITION_CONTROLLER *)&scheduler,
  NULL,
  FALSE,          /* negative filtering */
  FALSE
};


/*******************************************************************************
 *
 *  Function Name : NewTransportStreamEITREF
 *  Description   : If changed TS is the one used to acquire EIT-REF, schedule
 *                  or not the acquisition of the EIT-REF subtables, depending
 *                  on the previous status and current status of the TS.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_eit_ref
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamEITREF(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;


    if((GetCommonXconnectionNumber() == xconnection) && (self->sub_table != NULL))
    {
        sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
        if(ActionStopSIAcquire(self,transport_ref) != OK)
        {
            while (sub_table != NULL)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextXlink)(sub_table);
            }
            return;
        }
        else
        {
            while (sub_table != NULL)
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextXlink)(sub_table);
            }
        }
    }


    /* Check if the xconnection with new TS is being used to keep this table */
    if (GetCommonXconnectionNumber() == xconnection)
    {
        if(transport_ref->valid)
        {
            /* schedule all eit ref sub-tables if the
            previous transport reference is FALSE */
            if(!(((TABLE_EIT_PF *)self)->class->GetPrevTsValidRef)(self, xconnection))
            {
                sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
                while(sub_table != NULL)
                {
                    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
                    sub_table = (*sub_table->class->GetNextXlink)(sub_table);
                }
            }
        }
        else if((((TABLE_EIT_PF *)self)->class->GetPrevTsValidRef)(self, xconnection))
        { /* if the previous transport refernce is TRUE */

            /* discard all eit ref sub-tables */

            LockTable(self, 0);
            sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
            while(sub_table != NULL)
            {
                /* free section memory */
                (*sub_table->class->FreeSections)(sub_table);
                sub_table = (*sub_table->class->GetNextXlink)(sub_table);
            }
            UnlockTable(self);
        }

        /* set the previous transport reference */
        (((TABLE_EIT_PF *)self)->class->SetPrevTsValidRef)(self, xconnection, transport_ref->valid);
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteEITREF
 *  Description   : Notify application if new version received.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteEITREF(TABLE *self, SUB_TABLE *sub_table)
{
  TID_EXTENSIONS eit_ref_extensions;

  if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
  {
    (*sub_table->class->GetExtensions)(sub_table, &eit_ref_extensions);

    /* notify app */
    NewEitRef(&eit_ref_extensions);
  }
  (*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
}


/*******************************************************************************
 *
 *  Function Name : EnableServiceEITREF
 *  Description   : Request the acquisition of EIT-REF of given service.
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref
 *  Changes       : table_eit_ref, scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceEITREF(TABLE *self, SERVICE_REF *service_ref)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;
  TRANSPORT_REF transport_ref;
  STATUS status = EIT_SERVICE_ENABLED;
  BOOLEAN transport_status;

  st_extensions.table_id_extension_1 = service_ref->service_id;
  st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
  st_extensions.table_id_extension_3 = service_ref->original_network_id;
  st_extensions.sub_table_id_mask = EXTENSIONS_123;

  if(GetSubTable(self, &st_extensions, GetCommonXconnectionNumber()) == NULL)
  {
    transport_status = CurrentTransportReference(&transport_ref, GetCommonXconnectionNumber());
    if((sub_table = (*free_eit_ref_sub_tables.Pop)(&free_eit_ref_sub_tables)) != NULL)
    {
      (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

      AddSubTable(self, sub_table);
      if(ActionStopSIAcquire(self,&transport_ref) != OK)
      {
        SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
      }
      /* schedule if valid transport stream */
      if(transport_status != FALSE)
      {
        (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
      }
    }
    else
    {
      status = EIT_MAX_SERVICES_ENABLED;
    }
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableServiceEITREF
 *  Description   : Disable the acquisition of the EIT-REF of given service.
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref
 *  Changes       : table_eit_ref, scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceEITREF(TABLE *self, SERVICE_REF *service_ref)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;
  TRANSPORT_REF transport_ref;
  STATUS status = EIT_SERVICE_DISABLED;

  st_extensions.table_id_extension_1 = service_ref->service_id;
  st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
  st_extensions.table_id_extension_3 = service_ref->original_network_id;
  st_extensions.sub_table_id_mask = EXTENSIONS_123;

  if((sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
  {
    /* deschedule if currently scheduled */
    if(CurrentTransportReference(&transport_ref, GetCommonXconnectionNumber()))
    {
      (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    }
    (*sub_table->class->FreeSections)(sub_table);
    (*free_eit_ref_sub_tables.Push)(&free_eit_ref_sub_tables, sub_table);
  }
  else
  {
    status = EIT_SERVICE_NOT_ENABLED;
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableAllServicesEITREF
 *  Description   : Disable EIT-REF of all services.
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_ref, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableAllServicesEITREF(TABLE *self)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
  TRANSPORT_REF transport_ref;
  BOOLEAN eit_scheduled;

  eit_scheduled = CurrentTransportReference(&transport_ref, GetCommonXconnectionNumber());

  while((sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
  {
    if(eit_scheduled == TRUE)
    {
      (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    }
    (*sub_table->class->FreeSections)(sub_table);
    (*free_eit_ref_sub_tables.Push)(&free_eit_ref_sub_tables, sub_table);
  }
  return(OK);
}


/*******************************************************************************
 *
 *  Function Name : GetPreviousXconnTsRefValidEITREF
 *  Description   : This function will return the validity of an X-Connection's
 *                : current transport stream
 *
 *  Parameters    : TABLE *self
 *  Changes       : None.
 *  Returns       : BOOLEAN (TS valid)
 *
 ******************************************************************************/
static BOOLEAN GetPreviousXconnTsRefValidEITREF(TABLE *self)
{
   return(((TABLE_EIT_REF *)self)->prev_ts_ref_valid);
}


/*******************************************************************************
 *
 *  Function Name : SetPreviousXconnTsRefValidEITREF
 *  Description   : This function will set the validity of an X-Connection's
 *                : current transport stream
 *
 *  Parameters    : TABLE *self, BOOLEAN valid
 *  Changes       : table_eit_ref
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetPreviousXconnTsRefValidEITREF(TABLE *self, BOOLEAN valid)
{
  ((TABLE_EIT_REF *)self)->prev_ts_ref_valid = valid;
}

/*******************************************************************************
 *
 *  Function Name : EitRefMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *EitRefMatchTableId(USHORT table_id)
{

    if((table_id == TID_EIT_REF_ACTUAL) ||
       (table_id == TID_EIT_REF_OTHER))
    {
        return((TABLE *)&table_eit_ref);
    }

    return(NULL);
}

