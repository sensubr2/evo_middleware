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
*  Task/Module Name    :  DBManager: Event Information Present/Following Table
*  File Name           :  eitpf_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  EIT-PF table initialisation and internal methods.
*                         EIT-PF can be extracted from several xconnection,
*                         so the field xconnection is in all the methods.
*                         XCONNECTION_INVALID will be given from the application
*                         because from its point of view it is like a common
*                         table. When an xconnection is destroyed, the tables
*                         associated are discarded.
*                         EIT-PFs, as well as PMTs and PDTs can be requested
*                         from CASM so they have extra functions to request
*                         the acquisition from that module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.32  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:53:00  $
*
******************************************************************************/

/*ANSI includes */
#include <stdio.h>
#include <string.h>

/*General  Include */
#include "type.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/*HDI Includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#include "hdifront.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/*API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apiinit.h"

/*Intermodule includes */
#include "xtvtypes.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "sienq.h"
#include "coretask.h"
#include "svmevent.h"

/*Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "eitpf_tb.h"
#include "allocwdg.h"
#include "eitpf_st.h"
#include "coredbg.h"
#include "core_cfg.h"
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#include "ts_db.h"
#include "svc_db.h"
#include "eitpfo_tb.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

static void ScheduleTableEITPF(TABLE *self, XCONNECTION xconnection);
static void InitialiseTableEITPF(TABLE *self);
static void XconnectionDestroyedEITPF(TABLE *self, XCONNECTION xconnection);
static void NewTransportStreamEITPF(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteEITPF(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableServiceEITPF(TABLE *self, SERVICE_REF *service_ref, XCONNECTION xconnection);
static STATUS DisableServiceEITPF(TABLE *self, SERVICE_REF *service_ref, XCONNECTION xconnection);
static STATUS DisableAllServicesEITPF(TABLE *self, XCONNECTION xconnection);
static void XconnectionCreatedEITPF(TABLE *self, XCONNECTION xconnection);
static void SetPreviousXconnTsRefValidEITPF(TABLE *self, XCONNECTION xconnection, BOOLEAN valid);
static BOOLEAN GetPreviousXconnTsRefValidEITPF(TABLE *self, XCONNECTION xconnection);
static void DisableSubTableHandles(TABLE *self, BOOLEAN eit_scheduled, XCONNECTION xconnection);
static UBYTE TableId(USHORT transport_stream_id, USHORT original_network_id, XCONNECTION xconnection);
static STATUS DisableEitPfSubTable(SUB_TABLE *prev_sub_table, SUB_TABLE *sub_table, BOOLEAN eit_scheduled);
static STATUS CheckEitPfSubTableForDependencies(SUB_TABLE *sub_table);

static TABLE *EitPfMatchTableId(USHORT table_id);

#if (defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))
static BOOLEAN PfSignaledInSDT(const SERVICE_REF *service_ref);
#endif

static BOOLEAN IsEITPfNeedToBeScheduled(const SERVICE_REF *service_ref,
                                        XCONNECTION xconnection);

/* Extern functions */
extern STATUS XCGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);
extern void AssocSubTableToHandle(SUB_TABLE *sub_table, SUB_TABLE_HANDLE *sub_table_handle, SUB_TABLE_HANDLE *handles[]);
extern STATUS ReleaseSubTableFromHandle(SUB_TABLE_HANDLE* ClbckFn[], SUB_TABLE_HANDLE* FnSTAvailable);

#if defined (STORE_EITPF_DURING_RECORD) || defined (ENABLE_MEDIA_GATEWAY)
static STATUS SendEITPFToSVM(TID_EXTENSIONS *extension, XCONNECTION xconnection );
#endif

const TABLE_CLASS_EIT_PF class_eit_pf =
{
    InitialiseTableEITPF,
    ScheduleTableEITPF,
    DescheduleTable,
    XconnectionCreatedEITPF,
    XconnectionDestroyedEITPF,
    NewTransportStreamEITPF,
    SubTableCompleteEITPF,
    GetFirstSubTable,
    GetEitTableId,
    GetEitTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,

#endif /* NORTH_AMERICAN_CABLE */
    EitPfMatchTableId,
    EnableServiceEITPF,
    DisableServiceEITPF,
    DisableAllServicesEITPF,
    SetPreviousXconnTsRefValidEITPF,
    GetPreviousXconnTsRefValidEITPF

};

/* event information present/following table object instantiation */

TABLE_EIT_PF table_eit_pf =
{
  &class_eit_pf,
  EIT_PF,
  0,
  0,
  NULL,
  (ACQUISITION_CONTROLLER*)&scheduler,
  NULL,
  TRUE,           /* negative filtering */
  {FALSE},
  {XCONNECTION_INVALID}
};


/*******************************************************************************
 *
 *  Function Name : NewTransportStreamEITPF
 *  Description   : Process a new status in TS being received in given xconn.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref,
 *                  XCONNECTION xconnection
 *  Changes       : table_eit_pf, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamEITPF(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
#ifndef ENABLE_EITPF_OTHERS_SUPPORT
    SERVICE_REF service_ref;
#endif/* !ENABLE_EITPF_OTHERS_SUPPORT */
    SUB_TABLE *sub_table;
    BOOLEAN previous_ts_ref_valid = (((TABLE_EIT_PF *)self)->class->GetPrevTsValidRef)(self, xconnection);

#ifndef EIT_ON_THIRD_PARTY
    if(self->sub_table != NULL)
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
#endif /* EIT_ON_THIRD_PARTY */

    if(transport_ref->valid)
    {
        /*  This code caused PSC's TRIGGER EITPF handles to be disabled when a background
        recording is needed after reboot, resulting in continous recordings
        when an event recording is resumed after reboot. */
#if 0
        if(previous_ts_ref_valid)
        {
#ifndef NORTH_AMERICAN_CABLE
            /* Disable core activated sub-table filtering */
            DisableSubTableHandles(self, TRUE /* previous_ts_ref_valid */, xconnection);
#endif  /*NORTH_AMERICAN_CABLE*/
        }
        else
#endif
        /* CQ 1477442: MiniGuide feature */
#ifndef ENABLE_EITPF_OTHERS_SUPPORT
        /* schedule all eit pf sub-tables */
        if(!previous_ts_ref_valid)
        {
            sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
            while(sub_table != NULL)
            {
                service_ref.service_id = sub_table->table_id_extension_1;
                service_ref.transport_stream_id = sub_table->table_id_extension_2;
                service_ref.original_network_id = sub_table->table_id_extension_3;

                if(IsEITPfNeedToBeScheduled((const SERVICE_REF*)&service_ref, xconnection) == TRUE)
                {
                   (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
                }
                sub_table = (*sub_table->class->GetNextXlink)(sub_table);
            }
        }
#endif /* !ENABLE_EITPF_OTHERS_SUPPORT */
    }
    else
    {
        /* Disable core activated sub-table filtering */
        DisableSubTableHandles(self, previous_ts_ref_valid, xconnection);

        if((((TABLE_EIT_PF *)self)->class->GetPrevTsValidRef)(self, xconnection))
        {
            /* discard all eit pf sub-tables */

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
    }

    (((TABLE_EIT_PF *)self)->class->SetPrevTsValidRef)(self, xconnection, transport_ref->valid);
}


/*******************************************************************************
 *
 *  Function Name : DisableSubTableHandles
 *  Description   : Free handlers and deschedule acquisition for the specified
 *                  table and given xconnection.
 *
 *  Parameters    : TABLE *self, BOOLEAN eit_scheduled
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void DisableSubTableHandles(TABLE *self, BOOLEAN eit_scheduled, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
    SUB_TABLE *prev_sub_table = NULL;
    SUB_TABLE *next_sub_table;
    int i;

    while (sub_table) /* cycle through each activated sub_table */
    {
        for (i = 0; i < MAX_NUM_ST_CLBCK_FNS; i++)
        {
            if (((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i])
            {
                /* Relinquish sub_table handle */
                FREE_HANDLE(((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i]);
                ((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i] = NULL;
            }
        }

        next_sub_table = (*sub_table->class->GetNextXlink)(sub_table);

        if (sub_table->type == EXTENSIONS_1) /* if NOT API activated */
        {
            /* safe to remove sub_table altogether */
            RemoveThisSubTable(prev_sub_table, sub_table);
            /* CQ 1477442: MiniGuide feature */
#ifndef ENABLE_EITPF_OTHERS_SUPPORT
            /* deschedule if currently scheduled */
            if (eit_scheduled)
            {
                (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
            }
#endif /* !ENABLE_EITPF_OTHERS_SUPPORT */
            (*sub_table->class->FreeSections)(sub_table);
            (*free_eit_pf_sub_tables.Push)(&free_eit_pf_sub_tables, sub_table);
        }
        prev_sub_table = sub_table;
        sub_table = next_sub_table;
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteEITPF
 *  Description   : If new EIT-PF, notifies Application, Triggers and CASM.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : scheduler
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteEITPF(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
     a common signature for the subTableComplete functions. */

    TID_EXTENSIONS eit_pf_extensions;
    SERVICE_REF service_ref;

    self = self; /*To supress pclint warning*/

    NEG_FILT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SubTableCompleteEITPF", "called"));

    service_ref.service_id = sub_table->table_id_extension_1;
    service_ref.transport_stream_id = sub_table->table_id_extension_2;
    service_ref.original_network_id = sub_table->table_id_extension_3;

    if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
        SubTableAvailable(((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle);

        (*sub_table->class->GetExtensions)(sub_table, &eit_pf_extensions);

#if defined (STORE_EITPF_DURING_RECORD) || defined (ENABLE_MEDIA_GATEWAY)
        SendEITPFToSVM( &eit_pf_extensions, (*sub_table->class->GetXconnection)(sub_table));
#endif
         /* notify app */
        NewEitPf(&eit_pf_extensions,(*sub_table->class->GetXconnection)(sub_table));

    }
    else if ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE))
    {
#ifdef PSEUDO_PF
        /* CQ794993 if EITPF is timed out generate pseudo pf from schedule */
        GeneratePseudoEITPf((*sub_table->class->GetXconnection)(sub_table),service_ref.service_id);

        /* CQ1291317 : CLONE of 1279317: OSD-4 is not displayed on Scrambled Mosaic service. */
        if (GetDbmEitpfAvailable((*sub_table->class->GetXconnection)(sub_table)) == TRUE)
        {
            /* If eit pf flag says TRUE but if that times out, we were not setting
               SUB TABLE ERROR earlier, now this is handled properly here */
            SubTableUnavailable(((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle);
        }
#else /* (!defined(PSEUDO_PF)) */
        SubTableUnavailable(((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle);
#endif /* PSEUDO_PF */
    }

/* CQ 1477442: MiniGuide feature */
#ifndef ENABLE_EITPF_OTHERS_SUPPORT
#if (defined (PSEUDO_PF) || defined (ENABLE_MEDIA_GATEWAY_CLIENT))
    /* CQ794993 Schedule for monitoring only for normal EITPF */
    if (!(*sub_table->class->Status)(sub_table, ST_UNAVAILABLE)
        && !((*sub_table->class->Status)(sub_table, ST_SUPPLEMENTARY)))
#endif /* PSEUDO_PF */
    {
        NEG_FILT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteEITPF", "scheduled"));
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
    }
#endif /* !ENABLE_EITPF_OTHERS_SUPPORT */
}


/*******************************************************************************
 *
 *  Function Name : EnableServiceEITPF
 *  Description   : Enable acquisition of EIT-PF of given service_ref. To be
 *                  used when request doesn't need callback function.
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref, XCONNECTION xconnection
 *  Changes       : table_eit_pf, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceEITPF(TABLE *self, SERVICE_REF *service_ref, XCONNECTION xconnection)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;
  TRANSPORT_REF transport_ref;
  STATUS status = EIT_SERVICE_ENABLED;
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
  UBYTE table_id = INVALID_TABLE_ID;
  SUB_TABLE *eitpfo_sub_table = NULL;
#endif

  st_extensions.table_id_extension_1 = service_ref->service_id;
  st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
  st_extensions.table_id_extension_3 = service_ref->original_network_id;
  st_extensions.sub_table_id_mask = EXTENSIONS_123;

  /* EIT-PF is xconnection dependent table. But application is not
   * aware of this. So at this stage if this call comes with xconn
   * value as INVALID we assume its an application call and change
   * the xconn value to the Live xconn value. */
    if (xconnection == XCONNECTION_INVALID)
    {
      XCGetXconnByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
    }

    sub_table = GetEitPfSubTable(self,
                                 TableId(service_ref->transport_stream_id,
                                         service_ref->original_network_id,
                                         xconnection),
                                 &st_extensions,
                                 xconnection);
  /* restore sub table id mask to all three extensions */

  if(sub_table == NULL)
  {
    if((sub_table = (*free_eit_pf_sub_tables.Pop)(&free_eit_pf_sub_tables)) != NULL)
    {
      (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
      (*sub_table->class->SetXconnection)(sub_table, xconnection);
/*CQ 897288*/
      ((SUB_TABLE_EIT_PF *)sub_table)->api_enabled = (UBYTE)TRUE;

      EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceEITPF", "EIT_PF_DEBUG ADD service %u, xconn %u, mask 123", service_ref->service_id, xconnection));
      AddSubTable(self, sub_table);
      /* schedule if valid transport stream */
      if(CurrentTransportReference(&transport_ref, xconnection))
      {
#ifndef EIT_ON_THIRD_PARTY
        if(ActionStopSIAcquire(self,&transport_ref) != OK)
        {
          SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
        else
        {
          RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
#endif /* EIT_ON_THIRD_PARTY */

        if (IsEITPfNeedToBeScheduled((const SERVICE_REF*)service_ref, xconnection) == TRUE)
        {
/* CQ 1477442: MiniGuide feature */
#ifndef ENABLE_EITPF_OTHERS_SUPPORT
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
#else
            eitpfo_sub_table = GetEitPfoSubTable((TABLE *)(void *)&table_eit_pfo, table_id, &st_extensions);
            if((eitpfo_sub_table != NULL) && (STATUS_SET(eitpfo_sub_table->status, ST_COMPLETE)))
            {
                CopyAndNotifyEitpfSubtable(sub_table, eitpfo_sub_table);
            }
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
        }
      }
    }
    else
    {
      status = EIT_MAX_SERVICES_ENABLED;
    }
  }
  else /* sub_table already allocated */
  {
       EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceEITPF", "EIT_PF_DEBUG EXISTS service %u, xconn %u, mask 123", service_ref->service_id, xconnection));
    /* add full service reference given if it has more info than the current one */
    (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
/*CQ 897288*/
    ((SUB_TABLE_EIT_PF *)sub_table)->api_enabled = (UBYTE)TRUE;

    /* if sub_table has been already acquired, notify app */
    if (SubTableComplete(sub_table))
    {
       NewEitPf(&st_extensions, xconnection);
    }
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetEitPfSubTable
 *  Description   : Return EIT-PF with given extenssions acquired in
 *                  given xconnection.
 *
 *  Parameters    : TABLE *self, UBYTE table_id, TID_EXTENSIONS *st_extensions
 *                    XCONNECTION xconnection
 *  Changes       :
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
SUB_TABLE *GetEitPfSubTable(TABLE *self, UBYTE table_id, TID_EXTENSIONS *st_extensions, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table = (*self->class->GetFirstSubTable)(self, xconnection);

    while (sub_table != NULL)
    {
        if (sub_table->type == EXTENSIONS_1)
        {
            if ((sub_table->table_id_extension_1 == st_extensions->table_id_extension_1) &&
                (((SUB_TABLE_EIT_PF *)sub_table)->table_id == table_id))
            {
                return sub_table;
            }
        }
        else
        {
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
            switch (st_extensions->sub_table_id_mask)
            {
                case EXTENSIONS_123:
                    if (st_extensions->table_id_extension_3 != sub_table->table_id_extension_3)
                        break;
                case EXTENSIONS_12:
                    if (st_extensions->table_id_extension_2 != sub_table->table_id_extension_2)
                        break;
                case EXTENSIONS_1:
                    if (st_extensions->table_id_extension_1 != sub_table->table_id_extension_1)
                        break;
                case EXTENSIONS_NONE:
                        if (table_id == TableId(sub_table->table_id_extension_2, sub_table->table_id_extension_3, xconnection))
                        {
                            return sub_table;
                        }
                default:
                    break;
            }
/*lint +e616*/
        }
        sub_table = (*sub_table->class->GetNextXlink)(sub_table);
    }

    return NULL;
}


/*******************************************************************************
 *
 *  Function Name : EnableEitPfSubTable
 *  Description   : Enable acquisition of EIT-PF of given service_ref. To be
 *                  used when request needs callback function.
 *
 *  Parameters    : TABLE *self, UBYTE table_id, USHORT table_id_extension,
 *                    SUB_TABLE_HANDLE *sub_table_handle, XCONNECTION xconnection
 *  Changes       : table_eit_pf, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EnableEitPfSubTable(TABLE *self, UBYTE table_id, TID_EXTENSIONS *st_extensions, SUB_TABLE_HANDLE *sub_table_handle, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    STATUS status = EIT_SERVICE_ENABLED;
    TRANSPORT_REF transport_ref;
    SERVICE_REF service_ref;
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    SUB_TABLE *eitpfo_sub_table = NULL;
#endif
    sub_table = GetEitPfSubTable(self, table_id, st_extensions, xconnection);
    if (sub_table == NULL)
    {
        sub_table = (*free_eit_pf_sub_tables.Pop)(&free_eit_pf_sub_tables);
        if (sub_table != NULL)
        {
            AssocSubTableToHandle(sub_table, sub_table_handle,
                ((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle);

            (*sub_table->class->SetExtensions)(sub_table, st_extensions);
            ((SUB_TABLE_EIT_PF *)sub_table)->table_id = table_id;
            (*sub_table->class->SetXconnection)(sub_table, xconnection);

            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableEitPfSubTable", "EIT_PF_DEBUG ADD service %u, xconn %u, mask %i", st_extensions->table_id_extension_1, xconnection, st_extensions->sub_table_id_mask));
            AddSubTable(self, sub_table);
            if (CurrentTransportReference(&transport_ref, xconnection))
            {
                service_ref.service_id = st_extensions->table_id_extension_1;
                service_ref.transport_stream_id = st_extensions->table_id_extension_2;
                service_ref.original_network_id = st_extensions->table_id_extension_3;
#ifndef EIT_ON_THIRD_PARTY
                if(ActionStopSIAcquire(self,&transport_ref) != OK)
                {
                    SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                }
                else
                {
                    RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                }
#endif /* EIT_ON_THIRD_PARTY */


                if (IsEITPfNeedToBeScheduled((const SERVICE_REF*)&service_ref, xconnection) == TRUE)
                {
/* CQ 1477442: MiniGuide feature */
#ifndef ENABLE_EITPF_OTHERS_SUPPORT
                   (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
#else
                    EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableEitPfSubTable", "Copying data from eitpfo subtable %d %d %d",st_extensions->table_id_extension_1,st_extensions->table_id_extension_2,st_extensions->table_id_extension_3,st_extensions->sub_table_id_mask));
                    eitpfo_sub_table = GetEitPfoSubTable((TABLE *)(void *)&table_eit_pfo, table_id, st_extensions);

                    if((eitpfo_sub_table != NULL) && (STATUS_SET(eitpfo_sub_table->status, ST_COMPLETE)))
                    {
                        CopyAndNotifyEitpfSubtable(sub_table, eitpfo_sub_table);
                    }
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
                }
            }
        }
        else
        {
            status = EIT_MAX_SERVICES_ENABLED;
        }
    }
    else
    {
        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableEitPfSubTable", "EIT_PF_DEBUG EXISTS service %u, xconn %u, mask %i", st_extensions->table_id_extension_1, xconnection, st_extensions->sub_table_id_mask));
        AssocSubTableToHandle(sub_table, sub_table_handle, ((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle);
        ((SUB_TABLE_EIT_PF *)sub_table)->table_id = table_id;

        /* add full service reference given if it has more info than the current one */
        (*sub_table->class->SetExtensions)(sub_table, st_extensions);

        if (SubTableComplete(sub_table))
        {
            sub_table_handle->id |= SUB_TABLE_AVAILABLE;
            if (sub_table_handle->FnSTAvailable)
            {
                sub_table_handle->FnSTAvailable((HANDLE)sub_table_handle->id);
            }
        }
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : DisableServiceEITPF
 *  Description   : Disable acquisition of EIT-PF of given service_ref.
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref, XCONNECTION xconnection
 *  Changes       : table_eit_pf, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceEITPF(TABLE *self, SERVICE_REF *service_ref, XCONNECTION xconnection)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;
  TRANSPORT_REF transport_ref;
  STATUS status = EIT_SERVICE_DISABLED;

  st_extensions.table_id_extension_1 = service_ref->service_id;
  st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
  st_extensions.table_id_extension_3 = service_ref->original_network_id;
  st_extensions.sub_table_id_mask = EXTENSIONS_123;

  /* EIT-PF is xconnection dependent table. But application is not
   * aware of this. So at this stage if this call comes with xconn
   * value as INVALID we assume its an application call and change
   * the xconn value to the Live xconn value. */
    if (xconnection == XCONNECTION_INVALID)
    {
      XCGetXconnByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
    }

    sub_table = GetEitPfSubTable(self,
                                 TableId(service_ref->transport_stream_id,
                                         service_ref->original_network_id,
                                         xconnection),
                                 &st_extensions,
                                 xconnection
  );

  if(sub_table != NULL)
  {
/*CQ 897288*/
     ((SUB_TABLE_EIT_PF *)sub_table)->api_enabled = (UBYTE)FALSE;

     DisableEitPfSubTable(NULL, sub_table, CurrentTransportReference(&transport_ref, xconnection));
  }
  else
  {
     status = EIT_SERVICE_NOT_ENABLED;
  }
  return (status);
}


/*******************************************************************************
 *
 *  Function Name : DisableEitPfSubTable
 *  Description   : Deschedule acquisition of given subtable.
 *
 *  Parameters    : SUB_TABLE *prev_sub_table, SUB_TABLE *sub_table,
 *                    BOOLEAN eit_scheduled, XCONNECTION xconnection
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableEitPfSubTable(SUB_TABLE *prev_sub_table, SUB_TABLE *sub_table, BOOLEAN eit_scheduled)
{
    STATUS status;

    if ((status = CheckEitPfSubTableForDependencies(sub_table)) == FREE_OF_DEPENDENCIES)
    {
        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableEitPfSubTable", "EIT_PF_DEBUG service %u, xconn %u", sub_table->table_id_extension_1, sub_table->xconnection));
        RemoveThisSubTable(prev_sub_table, sub_table);
        /* CQ 1477442: MiniGuide feature */
#ifndef ENABLE_EITPF_OTHERS_SUPPORT
        /* deschedule if currently scheduled */
        if (eit_scheduled)
        {
            (void)(*sub_table->parent->acquisition_control->class->DescheduleSubTable)(sub_table);
        }
#endif /* !ENABLE_EITPF_OTHERS_SUPPORT */
        RESET_STATUS(sub_table->status, ST_SUPPLEMENTARY);
        (*sub_table->class->FreeSections)(sub_table);
        (*free_eit_pf_sub_tables.Push)(&free_eit_pf_sub_tables, sub_table);
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : DisableEitPf
 *  Description   : Release handles and deschedule subtables.
 *
 *  Parameters    : TABLE *event_information_pf_table, SUB_TABLE_HANDLE *sub_table_handle
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DisableEitPf(TABLE *event_information_pf_table, SUB_TABLE_HANDLE *sub_table_handle)
{
    SUB_TABLE *sub_table = sub_table_handle->sub_table;
    TRANSPORT_REF transport_ref;
    STATUS status = OK;

    ReleaseSubTableFromHandle(((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle, sub_table_handle);

    /* Remove if it hasn't been enabled by EPG */
    if (!((SUB_TABLE_EIT_PF *)sub_table)->api_enabled)
    {
        status = DisableEitPfSubTable(NULL, sub_table, CurrentTransportReference(&transport_ref, (*sub_table->class->GetXconnection)(sub_table)));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CheckEitPfSubTableForDependencies
 *  Description   : Check if subtable has some handle (callback function).
 *
 *  Parameters    : SUB_TABLE *sub_table
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CheckEitPfSubTableForDependencies(SUB_TABLE *sub_table)
{
    int i;

    for (i = 0; i < MAX_NUM_ST_CLBCK_FNS; i++)
    {
        if (((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i])
        {
            return DEPENDENCY_ON_SUB_TABLE;
        }
    }

    return FREE_OF_DEPENDENCIES;
}


/*******************************************************************************
 *
 *  Function Name : DisableAllServicesEITPF
 *  Description   : Disable all EIT-PF of given xconnection
 *
 *  Parameters    : TABLE *self, XCONNECTION xconnection
 *  Changes       : table_eit_pf, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableAllServicesEITPF(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    SUB_TABLE *prev_sub_table = NULL;
    TRANSPORT_REF transport_ref;
    BOOLEAN eit_scheduled;

    /* EIT-PF is xconnection dependent table. But application is not
     * aware of this. So at this stage if this call comes with xconn
     * value as INVALID we assume its an application call and change
     * the xconn value to the Live xconn value. */
    if (xconnection == XCONNECTION_INVALID)
    {
        XCGetXconnByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
    }

    eit_scheduled = CurrentTransportReference(&transport_ref, xconnection);
    sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
    while (sub_table)
    {
/*CQ 897288*/
        ((SUB_TABLE_EIT_PF *)sub_table)->api_enabled = (int)FALSE;

        DisableEitPfSubTable(prev_sub_table, sub_table, eit_scheduled);

        prev_sub_table = sub_table;
        sub_table = (*sub_table->class->GetNextXlink)(sub_table);
    }
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : TableId
 *  Description   : Get table_id of EIT given ts_id, on_id and xconnection.
 *
 *  Parameters    : USHORT transport_stream_id, USHORT original_network_id, XCONNECTION xconnection
 *  Changes       : None.
 *  Returns       : UBYTE (table_id).
 *
 ******************************************************************************/
static UBYTE TableId(USHORT transport_stream_id, USHORT original_network_id, XCONNECTION xconnection)
{
    TRANSPORT_REF current_transport_ref;
    UBYTE table_id = TID_EIT_PF_ACTUAL;

    CurrentTransportReference(&current_transport_ref, xconnection);
    if (current_transport_ref.valid)
    {
        if (current_transport_ref.transport_stream_id != transport_stream_id)
        {
            table_id = TID_EIT_PF_OTHER;
        }
        else if (current_transport_ref.original_network_id != original_network_id)
        {
            table_id = TID_EIT_PF_OTHER;
        }
    }

    return table_id;
}


/*******************************************************************************
 *
 *  Function Name : TableId
 *  Description   : Check where tableID has to be taken from: real table_id or
 *                  based on table extensions.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : None.
 *  Returns       : UBYTE (table_id).
 *
 ******************************************************************************/
UBYTE GetEitTableId(TABLE *self, SUB_TABLE *sub_table)
{
    XCONNECTION xconnection = (*sub_table->class->GetXconnection)(sub_table);

    /* The parameter self is unused, but it is passed in to maintain
       a common signature for the GetTableId functions. */

    if (sub_table->type == EXTENSIONS_123)
    {
        return(TableId(sub_table->table_id_extension_2, sub_table->table_id_extension_3, xconnection));
    }
    else /* sub_table->type should contain EXTENSIONS_1 */
    {
        return(((SUB_TABLE_EIT_PF *)sub_table)->table_id);
    }
}



/*******************************************************************************
 *
 *  Function Name : GetEitTimeout
 *  Description   : Get timeout of given subtable, depending on table_id.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : None.
 *  Returns       : USHORT (timeout).
 *
 ******************************************************************************/
USHORT GetEitTimeout(TABLE *self, SUB_TABLE *sub_table)
{
  /* The parameter self is unused, but it is passed in to maintain
     a common signature for the GetTimeout functions. */

  USHORT timeout = AWD_EIT_PF_ACTUAL_TIMEOUT;
  TRANSPORT_REF transport_ref;
  TID_EXTENSIONS st_extensions;

    /* By Default Get EIF PF TIMEOUT VALUE */
    timeout = GetTimeout(self,sub_table);
  CurrentTransportReference(&transport_ref, (*sub_table->class->GetXconnection)(sub_table));

  if(transport_ref.valid)
  {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

        if((transport_ref.transport_stream_id != st_extensions.table_id_extension_2)
            || (transport_ref.original_network_id != st_extensions.table_id_extension_3))
        {
            /* subtable belongs to other TS so get EIT PF OTHER TIMEOUT VALUE */
            timeout = GetOtherTableTimeout(self, sub_table);
        }
  }
  return(timeout);
}


/*******************************************************************************
 *
 *  Function Name : InitialiseTableEITPF
 *  Description   : This function will initialise all X-Connection to
 *                : Transport stream relationships
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_pf
 *  Returns       : None.
 *
 ******************************************************************************/
static void InitialiseTableEITPF(TABLE *self)
{
  USHORT i;

  /* call the default initialiser */
  InitialiseTable(self);

  /* initialise the previous transport stream references */
  for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
  {
    ((TABLE_EIT_PF *)self)->prev_ts_ref_valid[i] = FALSE;
    ((TABLE_EIT_PF *)self)->xconnection[i] = XCONNECTION_INVALID;
  }
}


/*******************************************************************************
 *
 *  Function Name : GetPreviousXconnTsRefValidEITPF
 *  Description   : This function will return the validity of an X-Connection's
 *                : transport stream according to the info inside table_eit_pf.
 *
 *  Parameters    : TABLE *self, XCONNECTION xconnection
 *  Changes       : None
 *  Returns       : BOOLEAN (TS-valid)
 *
 ******************************************************************************/
static BOOLEAN GetPreviousXconnTsRefValidEITPF(TABLE *self, XCONNECTION xconnection)
{
  USHORT i;

  for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
  {
    if(((TABLE_EIT_PF *)self)->xconnection[i] == xconnection)
      return(((TABLE_EIT_PF *)self)->prev_ts_ref_valid[i]);
  }
  return(FALSE);
}


/*******************************************************************************
 *
 *  Function Name : SetPreviousXconnTsRefValidEITPF
 *  Description   : This function will set the validity of an X-Connection's
 *                : current transport stream.
 *
 *  Parameters    : TABLE *self, XCONNECTION xconnection, BOOLEAN valid
 *  Changes       : table_eit_pf
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetPreviousXconnTsRefValidEITPF(TABLE *self, XCONNECTION xconnection, BOOLEAN valid)
{
  USHORT i;

  for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
  {
    if(((TABLE_EIT_PF *)self)->xconnection[i] == xconnection)
    {
      ((TABLE_EIT_PF *)self)->prev_ts_ref_valid[i] = valid;
      break;
    }
  }
}


/*******************************************************************************
 *
 *  Function Name : XconnectionCreatedEITPF
 *  Description   : This function will create an Xconnection to Transport
 *                : Stream reference for the newly created X-Connection
 *
 *  Parameters    :    TABLE *self
 *                    XCONNECTION xconnection
 *  Changes       : table_eit_pf
 *  Returns       : None.
 *
 ******************************************************************************/
static void XconnectionCreatedEITPF(TABLE *self, XCONNECTION xconnection)
{
  USHORT i;

  for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
  {
    if(((TABLE_EIT_PF *)self)->xconnection[i] == XCONNECTION_INVALID)
    {
      ((TABLE_EIT_PF *)self)->xconnection[i] = xconnection;
      break;
    }
  }
}


/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedEITPF
 *  Description   : This function deschedule and free all EITPF subtables with
 *                    the xconnection given as parameter. The subtables being
 *                  requested by application are not going to be discarded ever
 *                  because they will be moved to a new xconnection before
 *                  this function is called.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler queues and table_eit_pf
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnectionDestroyedEITPF(TABLE *self, XCONNECTION xconnection)
{
  USHORT i;
  SUB_TABLE *sub_table;
  SUB_TABLE *next_sub_table;
  TID_EXTENSIONS tid_extensions;


  /* call the defaul destructor first */
  XconnectionDestroyed(self, xconnection);


  /* Deschedule and free all the sections with this xconnection */
  sub_table = self->sub_table;
  while(sub_table != NULL)
  {
    next_sub_table = (*sub_table->class->GetNextSubTable)(sub_table);

    if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
    {
      EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XconnectionDestroyedEITPF", "EIT_PF_DEBUG - remove service %u, xconn %u", sub_table->table_id_extension_1, sub_table->xconnection));
      sub_table->class->GetExtensions(sub_table, &tid_extensions);

      sub_table = RemoveSubTable(self, &tid_extensions, xconnection);

      /* The subtable was already descheduled in ProcessXconnectionDestroyed */

      /* Free handlers */
      for (i = 0; i < MAX_NUM_ST_CLBCK_FNS; i++)
      {
          if (((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i])
          {
              /* Relinquish sub_table handle */
              FREE_HANDLE(((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i]);
              ((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i]->sub_table = NULL;
              ((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i]->FnSTAvailable = NULL;
              ((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle[i] = NULL;
          }
      }

#if (defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))
      /* clear Pseudo EIT PF timer */
      InvalidateCurrentService(xconnection);
#endif  /*(defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))*/

      /* Clear all sub_table fields related to xconn, version numb, section numb */
      (*sub_table->class->FreeSections)(sub_table);
      sub_table->xconnection = XCONNECTION_INVALID;
      memset(((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle, 0,
          MAX_NUM_ST_CLBCK_FNS * sizeof(*((SUB_TABLE_EIT_PF *)sub_table)->sub_table_handle));
/*CQ 897288*/
      ((SUB_TABLE_EIT_PF *)sub_table)->api_enabled = (UBYTE)FALSE;


      /* push the sub_table back onto the correct table stack */
      (*free_eit_pf_sub_tables.Push)(&free_eit_pf_sub_tables, sub_table);
    }

    sub_table = next_sub_table;
  }


  /* Clear internal fields.
  We better check all of them, not just the first one we find */
  for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
  {
    if(((TABLE_EIT_PF *)self)->xconnection[i] == xconnection)
    {
      ((TABLE_EIT_PF *)self)->xconnection[i] = XCONNECTION_INVALID;
      ((TABLE_EIT_PF *)self)->prev_ts_ref_valid[i] = FALSE;
    }
  }
}

/*******************************************************************************
 *
 *  Function Name : EitPfMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *EitPfMatchTableId(USHORT table_id)
{
    if((table_id == TID_EIT_PF_ACTUAL) ||
       (table_id == TID_EIT_PF_OTHER))
    {
        return((TABLE *)&table_eit_pf);
    }

    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : CheckForAndInitPfSubTable
 *  Description   : This function checks to see if the subtable needs special
 *                  initialisation
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : UBYTE table_id
 *                : USHORT pid
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
void CheckForAndInitPfSubTable(SUB_TABLE *sub_table, UBYTE table_id, USHORT pid)
{
    ((SUB_TABLE_EIT_PF*)sub_table)->table_id = table_id;
}


/*******************************************************************************
 *
 *  Function Name : IsEITPfNeedToBeScheduled
 *  Description   : Checks EIT need to be sheduled either by chceking
 *                  PF flag in SDT or on xconnection
 *
 *  Parameters    : const SERVICE_REF *service_ref , XCONNECTION xconnection
 *  Changes       : Nothing
 *  Returns       : BOOLEAN TRUE if PF present
 *
 ******************************************************************************/
static BOOLEAN IsEITPfNeedToBeScheduled(const SERVICE_REF *service_ref,
                                        XCONNECTION xconnection)
{
    BOOLEAN pf_schedule = TRUE;
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    STATUS status = ERROR;
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;
#endif

    /* EIT-PF schedule is enable by default. it could be dissable depending
        Signalling through SDT or for Media gateway client (which gets EITPF
        over upnp AVT channel
     */

#if (defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))
    pf_schedule = PfSignaledInSDT(service_ref);
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    /*
    PF will not scheduled as it will received from MGW via UPNP AVT and
    added as supplementary section.
    */
    status = XCGetXconnType(xconnection, &xconn_type);
    if ((status == OK) && (xconn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE))
    {
        pf_schedule = FALSE;
    }
#endif

    EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsEITPfNeedToBeScheduled",
      "EIT_PF_DEBUG - pf_present  %u, xconn %u", pf_schedule, xconnection));

    return pf_schedule;
}

/*******************************************************************************
 *
 *  Function Name : PfSignaledInSDT
 *  Description   : Checks PF flag in SDT before scheduling - avoids using
 *                  dmx filter for absent PF table
 *
 *  Parameters    : const SERVICE_REF *service_ref
 *  Changes       : Nothing
 *  Returns       : BOOLEAN TRUE if PF present
 *
 ******************************************************************************/
#if (defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))
static BOOLEAN PfSignaledInSDT(const SERVICE_REF *service_ref)
{
    BOOLEAN pf_present = TRUE;
    SERV_INFO service_info;
    EITPF_SCHEDULING_MODE eitpf_scheduling;

    eitpf_scheduling = GetEitPFSchedulingMode();
    if(DISABLE_EITPF_SCHEDULING == eitpf_scheduling)
    {
       /* used for Astro IP MDU where PF wont be there at all */
        pf_present = FALSE;
    }
    else if(ENABLE_EITPF_SCHEDULING_ALWAYS == eitpf_scheduling)
    {
      /* Used for TC, where SDT information is not accurate.
       * So needs scheduling always. */
       pf_present = TRUE;
    }
    else if(ENABLE_EITPF_BASED_ON_SDT_FLAG == eitpf_scheduling)
    {
       if (APIServiceInfo(service_ref, &service_info) == OK)
       {
           if (service_info.eitpf_flag == 0)
           {
               pf_present = FALSE;
           }
       }
    }
    return pf_present;
}
#endif /*(defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))*/

/*******************************************************************************
 *
 *  Function Name : ScheduleTableEITPF
 *  Description   : Schedule the EITPF subtables
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleTableEITPF(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

#ifndef EIT_ON_THIRD_PARTY
    TRANSPORT_REF transport_ref;

    (void)CurrentTransportReference(&transport_ref, xconnection);
#endif /* EIT_ON_THIRD_PARTY */

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
#ifndef EIT_ON_THIRD_PARTY
        if(ActionStopSIAcquire(self,&transport_ref) != OK)
        {
            SET_STATUS(self->sub_table->status, ST_NO_SI_ACQUIRE);
        }
        else
        {
            RESET_STATUS(self->sub_table->status, ST_NO_SI_ACQUIRE);
        }
#endif /* EIT_ON_THIRD_PARTY */
        /* CQ 1477442: MiniGuide feature */
#ifndef ENABLE_EITPF_OTHERS_SUPPORT
        if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
           (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
        }
#endif /* !ENABLE_EITPF_OTHERS_SUPPORT */
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

#if defined (STORE_EITPF_DURING_RECORD) || defined (ENABLE_MEDIA_GATEWAY)
/*******************************************************************************
 *
 *  Function Name : SendEITPFToSVM
 *  Description   : This function will parse the EIT-PF for a given xconnection
 *                  and store a partial PF section only for recording xconnection.
 *
 *  Parameters    : extension
 *                  xconnection
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS SendEITPFToSVM( TID_EXTENSIONS *extension, XCONNECTION xconnection )
{
    XCONNTYPE xconn_type;
    STATUS status = OK;
    SERVICE_REF service_ref;
    SVM_PL_NEW_EITPF payload;

    STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendEITPFToSVM",
                      "Entry<%d %d %d> xconn:%d", extension->table_id_extension_1,
                      extension->table_id_extension_2, extension->table_id_extension_3, xconnection ));


    if ( ( XCGetXconnType(xconnection, &xconn_type) == OK ) &&
         (( xconn_type == XCONNTYPE_SCHEDULED_RECORD )
         ||( xconn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)))
    {
        service_ref.service_id          = extension->table_id_extension_1;
        service_ref.transport_stream_id = extension->table_id_extension_2;
        service_ref.original_network_id = extension->table_id_extension_3;

        payload.xconnection = xconnection;
        payload.service_ref = service_ref;

        status = OSQEasyPost( &payload, sizeof (SVM_PL_NEW_EITPF),
                              SVM_EV_QUEUE, DBM_TASK,
                              SVM_TASK, SVM_EV_NEW_EITPF );
    }

    STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendEITPFToSVM","Exit[%d]", status ));

    return ( status );
}
#endif

