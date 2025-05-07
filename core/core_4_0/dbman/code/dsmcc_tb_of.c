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

#if defined(DSMCC_USED) && defined(CORE_DSMCC_OPEN_FILTER)

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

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
#include "apiofs.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "enqutils.h"
#include "dsmccdbm_of.h"
#include "coredbg.h"
#include "ca_core.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "core_cfg.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "dsmcc_tb_of.h"
#include "dsmcc_st_of.h"

static void NewTransportStreamDSMCC(TABLE *self, 
                                    TRANSPORT_REF *transport_ref, 
                                    XCONNECTION xconnection);
                                             
static void SubTableCompleteDSMCC(TABLE *self, SUB_TABLE *sub_table);

static STATUS EnableServiceDSMCC (TABLE *self, 
                                  USHORT es_pid, 
                                  UBYTE dsmcc_msg_type, 
                                  USHORT identity, 
                                  USHORT timeout, 
                                  BOOLEAN update, 
                                  ULONG mod_size, 
                                  USHORT block_size, 
                                  UBYTE dsmcc_request_type);
                                        
static STATUS DisableServiceDSMCC (TABLE *self, 
                                   USHORT es_pid, 
                                   UBYTE dsmcc_msg_type, 
                                   USHORT identity,  
                                   UBYTE dsmcc_request_type);
                                        
static SUB_TABLE * RemoveDsmccSubTable(TABLE *self, DSMCC_EXTENSIONS *dsmcc_extensions);

static void ScheduleTableDSMCC(TABLE *self, XCONNECTION xconnection);

static SUB_TABLE *GetFirstSubTableDSMCC(TABLE *self, XCONNECTION xconnection);

static void AddSectionMaskForSubtable(SUB_TABLE *sub_table, ULONG mod_size, USHORT block_size);

static void InitialiseSubtableDSMCC(SUB_TABLE *sub_table, 
                                    USHORT es_pid, 
                                    UBYTE dsmcc_msg_type, 
                                    USHORT timeout, 
                                    BOOLEAN update);
                                        
static SUB_TABLE *AddSubtableDSMCC(TABLE *self, 
                                   USHORT es_pid, 
                                   UBYTE dsmcc_msg_type, 
                                   USHORT identity, 
                                   USHORT timeout, 
                                   BOOLEAN update, 
                                   ULONG mod_size, 
                                   USHORT block_size, 
                                   BOOLEAN *b_subtable_already_avail);
                                         
static STATUS RemoveSubtableDSMCC(TABLE *self, 
                                   USHORT es_pid, 
                                   UBYTE dsmcc_msg_type, 
                                   USHORT identity, 
                                   UBYTE dsmcc_request_type);
                                            
static STATUS DescheduleSubtableDSMCC(TABLE *self,
                                       USHORT es_pid,
                                       UBYTE dsmcc_msg_type,
                                       USHORT identity);
                                            
static SUB_TABLE *AddOpenFilterSubtableDSMCC(TABLE *self, 
                                             USHORT es_pid, 
                                             USHORT timeout, 
                                             UBYTE dsmcc_msg_type, 
                                             BOOLEAN update, 
                                             BOOLEAN *b_subtable_already_avail);
                                                     
static STATUS RemoveOpenFilterSubtableDSMCC(TABLE *self, USHORT es_pid, UBYTE table_id);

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
    DisableServiceDSMCC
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
  FALSE,          /* negative filtering */ 
  NULL 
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
static void NewTransportStreamDSMCC(TABLE *self, 
                                    TRANSPORT_REF *transport_ref, 
                                    XCONNECTION xconnection)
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
                                 BOOLEAN update, 
                                 ULONG mod_size,
                                 USHORT block_size,
                                 UBYTE dsmcc_request_type)
{
    STATUS status = DSMCC_TABLE_ENABLED;
    SUB_TABLE *sub_table = NULL;
    BOOLEAN b_subtable_already_avail = FALSE;
    DSM_TABLE_REQ_TYPE dsmcc_req_type = (DSM_TABLE_REQ_TYPE)dsmcc_request_type;
    TID_EXTENSIONS st_extensions = { 0 };

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceDSMCC", "dsmcc_req_type %lu entered with es_pid: %lu, dsmcc_msg_type: 0x%X, identity: 0x%X, timeout: %lu, update: %lu mod_size: %lu block_size: %lu",
                dsmcc_req_type,es_pid,dsmcc_msg_type,identity,timeout,update,mod_size,block_size));

    switch(dsmcc_req_type)
    {
        case DSM_OPEN_FILTER_REQUEST:
        {
            sub_table = AddOpenFilterSubtableDSMCC(self, 
                                                   es_pid, 
                                                   timeout, 
                                                   dsmcc_msg_type, 
                                                   update, 
                                                   &b_subtable_already_avail);
        }
            break;

        case DSM_INDIVIDUAL_SUBTABLE_REQUEST:
        case DSM_SUBTABLE_ASSOCIATION_REQUEST:
        {
            sub_table = AddSubtableDSMCC(self, 
                                         es_pid, 
                                         dsmcc_msg_type, 
                                         identity, 
                                         timeout, 
                                         update, 
                                         mod_size, 
                                         block_size, 
                                         &b_subtable_already_avail);
        }
            break;

        case DSM_SUBTABLE_SCHEDULE_REQUEST:
        {
            st_extensions.table_id_extension_1 = identity;
            st_extensions.sub_table_id_mask = EXTENSIONS_1;
            
            sub_table = GetDsmccSubTable(self, &st_extensions, es_pid, dsmcc_msg_type);
        }
            break;

        default:
            status = NOT_OK;
            break;
    }

    if(NULL != sub_table)
    {
        if(b_subtable_already_avail == FALSE)
        {
            if(dsmcc_req_type != DSM_SUBTABLE_ASSOCIATION_REQUEST)
            {
                /* schedule if no other currently scheduled */
                (*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY); /* FOR TESTING */
            }
        }
    }
    else
    {
        status = MAX_DSMCC_ENABLED;
    }
        
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceDSMCC", "exit with status: 0x%X for dsmcc_req_type %lu of es_pid: %lu, dsmcc_msg_type: 0x%X, identity: 0x%X, timeout: %lu, update: %lu mod_size: %lu block_size: %lu",
                status,dsmcc_req_type,es_pid,dsmcc_msg_type,identity,timeout,update,mod_size,block_size));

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
                                  USHORT identity,
                                  UBYTE dsmcc_request_type)
{
    STATUS status = DSMCC_TABLE_DISABLED;
    DSM_TABLE_REQ_TYPE dsmcc_req_type = (DSM_TABLE_REQ_TYPE)dsmcc_request_type;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableServiceDSMCC", "dsmcc_req_type %lu entered with es_pid: %lu, dsmcc_msg_type: 0x%X, identity: %lu",
                dsmcc_req_type,es_pid,dsmcc_msg_type,identity));

    switch(dsmcc_req_type)
    {
        case DSM_OPEN_FILTER_REQUEST:
        {
            status = RemoveOpenFilterSubtableDSMCC(self, es_pid, dsmcc_msg_type);
        }
            break;

        case DSM_INDIVIDUAL_SUBTABLE_REQUEST:
        {
            status = RemoveSubtableDSMCC(self, es_pid, dsmcc_msg_type, identity, dsmcc_request_type);
        }
            break;

        case DSM_SUBTABLE_DISASSOCIATION_REQUEST:
        {
            status = RemoveSubtableDSMCC(self, es_pid, dsmcc_msg_type, identity, dsmcc_request_type);
        }
            break;

        case DSM_SUBTABLE_DESCHEDULE_REQUEST:
        {
            status = DescheduleSubtableDSMCC(self, es_pid, dsmcc_msg_type, identity);
        }
            break;

        default:
            status = NOT_OK;
            break;
    }
    
    
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableServiceDSMCC", "exit with status: 0x%X for dsmcc_req_type %lu of es_pid: %lu, dsmcc_msg_type: %X, identity: %lu",
                status,dsmcc_req_type,es_pid,dsmcc_msg_type,identity));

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
SUB_TABLE * GetDsmccSubTable(TABLE *self,
                             TID_EXTENSIONS *tid_extensions,
                             USHORT es_pid,
                             UBYTE dsmcc_msg_type)
{
    BOOLEAN sub_table_found = FALSE;
    TID_EXTENSIONS st_extensions;
    SUB_TABLE *sub_table = NULL;

    if(NULL != self)
    {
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
                    if((((SUB_TABLE_DSMCC *)sub_table)->pid == es_pid) && 
                       (((SUB_TABLE_DSMCC *)sub_table)->table_id == dsmcc_msg_type))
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
    SUB_TABLE *sub_table = NULL;
    SUB_TABLE *prev_sub_table = NULL;
    TID_EXTENSIONS st_extensions;
    BOOLEAN sub_table_found = FALSE;

    if(NULL != self)
    {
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
                if(sub_table != NULL)
                {
                    self->sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
            }
            else
            {
                if(sub_table != NULL)
                {
                    (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, (*sub_table->class->GetNextSubTable)(sub_table));
                }
            }
            UnlockTable(self);
        }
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


/*******************************************************************************
 *
 *  Function Name : AddSectionMaskForSubtable
 *  Description   : This function is used to set the mask bit for greater than 1 MB 
 *                  module arrival. Because, AddSection function logic will be helpful 
 *                  for less than 1MB a it was work with section no(UBYTE), but DSMCC 
 *                : should be work with Block number(USHORT)
 *
 *  Parameters    : SUB_TABLE *sub_table, ULONG mod_size, USHORT block_size
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AddSectionMaskForSubtable(SUB_TABLE *sub_table, ULONG mod_size, USHORT block_size)
{
    USHORT mod_total_block_count = 0;
    
    mod_total_block_count      = (mod_size / block_size) + ((mod_size % block_size)?(UBYTE)1:(UBYTE)0);

    if(mod_total_block_count > MAX_SECTION_COUNT)
    {
        ((SUB_TABLE_DSMCC *)sub_table)->p_mod_block_count_info = (UBYTE*)PseudoMalloc(DSMCC_MOD_TOTAL_BLOCK_CNT + DSMCC_MOD_ARRIVED_BLOCK_CNT);

        if(NULL != ((SUB_TABLE_DSMCC *)sub_table)->p_mod_block_count_info)
        {
            (void)memset((void*)(((SUB_TABLE_DSMCC *)sub_table)->p_mod_block_count_info),
                         0,
                         (DSMCC_MOD_TOTAL_BLOCK_CNT + DSMCC_MOD_ARRIVED_BLOCK_CNT));
                    
            ((SUB_TABLE_DSMCC *)sub_table)->p_mod_block_count_info[0] = (UBYTE)(mod_total_block_count >> BITS_IN_BYTE);
            ((SUB_TABLE_DSMCC *)sub_table)->p_mod_block_count_info[1] = (UBYTE)mod_total_block_count;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : InitialiseSubtableDSMCC
 *  Description   : Initialise the subtable(s)
 *
 *  Parameters    : TABLE *self, USHORT es_pid, USHORT timeout, UBYTE table_id
 *  Changes       : None
 *  Returns       : SUB_TABLE*
 *
 ******************************************************************************/
static void InitialiseSubtableDSMCC(SUB_TABLE *sub_table,
                                    USHORT es_pid,
                                    UBYTE dsmcc_msg_type,
                                    USHORT timeout,
                                    BOOLEAN update)
{
    /* Initilaise sub table */
    sub_table->status = ST_EMPTY;
    sub_table->section = NULL;
    sub_table->section_count = 0;
    sub_table->version_number = 0;
    (*((SUB_TABLE_DSMCC *)sub_table)->class->SetPid)(sub_table, es_pid);
    (*((SUB_TABLE_DSMCC *)sub_table)->class->SetTableId)(sub_table, dsmcc_msg_type);
    (*((SUB_TABLE_DSMCC *)sub_table)->class->SetTimeout)(sub_table, timeout);
    (*((SUB_TABLE_DSMCC *)sub_table)->class->SetUpdate)(sub_table, update);
    (*((SUB_TABLE_DSMCC *)sub_table)->class->SetXconnection)(sub_table, XCGetDecXconnection());
}


/*******************************************************************************
 *
 *  Function Name : AddSubtableDSMCC
 *  Description   : Add DSMCC subtable(s)
 *
 *  Parameters    : *self Pointer to the TABLE class (table_dsmcc)
 *                : es_pid
 *                : dsmcc_msg_type
 *                : identity
 *                : timeout
 *                : update
 *  Changes       : None
 *  Returns       : SUB_TABLE*
 *
 ******************************************************************************/
static SUB_TABLE *AddSubtableDSMCC(TABLE *self,
                                   USHORT es_pid,
                                   UBYTE dsmcc_msg_type,
                                   USHORT identity,
                                   USHORT timeout,
                                   BOOLEAN update, 
                                   ULONG mod_size,
                                   USHORT block_size,
                                   BOOLEAN *b_subtable_already_avail)
{
    TID_EXTENSIONS st_extensions = { 0 };
    SUB_TABLE *sub_table = NULL;

    st_extensions.table_id_extension_1 = identity;
    st_extensions.sub_table_id_mask = EXTENSIONS_1;

    if((sub_table = GetDsmccSubTable(self, &st_extensions, es_pid, dsmcc_msg_type)) == NULL)
    {
        if((sub_table = (*free_dsmcc_sub_tables.Pop)(&free_dsmcc_sub_tables)) != NULL)
        {
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

            /* Initilaise sub table */
            InitialiseSubtableDSMCC(sub_table, es_pid, dsmcc_msg_type, timeout, update);

            if((dsmcc_msg_type == DOWNLOAD_DATA_BLOCK_MSG) &&
               (block_size != 0))
            {
                AddSectionMaskForSubtable(sub_table, mod_size, block_size);
            }
            
            AddSubTable(self, sub_table);
        }
    }
    else
    {
        *b_subtable_already_avail = TRUE;
    }

    return sub_table;
}


/*******************************************************************************
 *
 *  Function Name : AddOpenFilterSubtableDSMCC
 *  Description   : Add open filter subtable(s)
 *
 *  Parameters    : TABLE *self, USHORT es_pid, USHORT timeout, UBYTE dsmcc_msg_type
 *  Changes       : None
 *  Returns       : SUB_TABLE*
 *
 ******************************************************************************/
static SUB_TABLE *AddOpenFilterSubtableDSMCC(TABLE *self,
                                             USHORT es_pid, 
                                             USHORT timeout, 
                                             UBYTE dsmcc_msg_type, 
                                             BOOLEAN update, 
                                             BOOLEAN *b_subtable_already_avail)
{
    SUB_TABLE *sub_table = NULL;
#ifdef CORE_DSMCC_OPEN_FILTER
    SUB_TABLE *this_sub_table;
    SUB_TABLE *prev_sub_table = NULL;
    TID_EXTENSIONS st_extensions;

    if((dsmcc_msg_type == DOWNLOAD_CONTROL_MSG) || (dsmcc_msg_type == DOWNLOAD_DATA_BLOCK_MSG))
    {
        sub_table = ((TABLE_DSMCC*)self)->sub_table_global;

        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddOpenFilterSubtableDSMCC",
                    "open filter sub_table_global 0x%X for dsmcc_msg_type 0x%X", sub_table, dsmcc_msg_type));

        while((NULL != sub_table) && (((SUB_TABLE_DSMCC *)sub_table)->table_id != dsmcc_msg_type))
        {
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }

        if (NULL != sub_table)
        {
            *b_subtable_already_avail = TRUE;
                        
            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddOpenFilterSubtableDSMCC",
                "open filter subtable already existing 0x%X for dsmcc_msg_type 0x%X", sub_table, dsmcc_msg_type));
        }
        else if(NULL != (sub_table = (*free_dsmcc_global_sub_tables.Pop)(&free_dsmcc_global_sub_tables)))
        {
            (*sub_table->class->SetNextSubTable)(sub_table, NULL);
            this_sub_table = ((TABLE_DSMCC*)self)->sub_table_global;
            while(this_sub_table != NULL)
            {
                prev_sub_table = this_sub_table;
                this_sub_table = (*this_sub_table->class->GetNextSubTable)(this_sub_table);
            }

            /* Initilaise sub table */
            InitialiseSubtableDSMCC(sub_table, es_pid, dsmcc_msg_type, timeout, update);
            
            st_extensions.table_id_extension_1 = 0;
            st_extensions.table_id_extension_2 = 0;
            st_extensions.table_id_extension_3 = 0;
            st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

            (*sub_table->class->SetPriority)(sub_table, SYSTEM_PRIORITY);

            (*sub_table->class->Lock)(sub_table, 0);
            if(prev_sub_table == NULL)
            {
                ((TABLE_DSMCC*)self)->sub_table_global = sub_table;
            }
            else
            {
                (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, sub_table);
            }
            (*sub_table->class->Unlock)(sub_table);

            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddOpenFilterSubtableDSMCC",
                "open filter subtable added 0x%X for dsmcc_msg_type 0x%X", sub_table, dsmcc_msg_type));
        }
        else
        {
            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddOpenFilterSubtableDSMCC",
                "Open filter subtable pop failed"));
        }
    }
#endif /* CORE_DSMCC_OPEN_FILTER */

    return sub_table;
}


/*******************************************************************************
 *
 *  Function Name : RemoveSubtableDSMCC
 *  Description   : Remove DSMCC individual subtable(s)
 *
 *  Parameters    : TABLE *self, 
 *                  USHORT es_pid, 
 *                  UBYTE dsmcc_msg_type,
 *                  USHORT identity,
 *                  UBYTE dsmcc_request_type,
 *                  BOOLEAN b_deschedule_subtable
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS RemoveSubtableDSMCC(TABLE *self,
                                   USHORT es_pid,
                                   UBYTE dsmcc_msg_type,
                                   USHORT identity,
                                   UBYTE dsmcc_request_type)
{
    SUB_TABLE *sub_table = NULL;
    DSMCC_EXTENSIONS st_extensions;
    STATUS status = DSMCC_TABLE_DISABLED;

    st_extensions.pid       = es_pid;
    st_extensions.table_id  = dsmcc_msg_type;
    st_extensions.table_id_extension_1 = identity;
    st_extensions.sub_table_id_mask = EXTENSIONS_1;

    if((sub_table = RemoveDsmccSubTable(self, &st_extensions)) != NULL)
    {
        if(NULL != ((SUB_TABLE_DSMCC *)sub_table)->p_mod_block_count_info)
        {
            PseudoFree(((SUB_TABLE_DSMCC *)sub_table)->p_mod_block_count_info);
            ((SUB_TABLE_DSMCC *)sub_table)->p_mod_block_count_info = NULL;
        }
        
        if(dsmcc_request_type == DSM_INDIVIDUAL_SUBTABLE_REQUEST)
        {
            (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        }
        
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

    return status;
}


/*******************************************************************************
 *
 *  Function Name : DescheduleSubtableDSMCC
 *  Description   : Deschedule the DSMCC individual subtable(s)
 *
 *  Parameters    : TABLE *self, 
 *                  USHORT es_pid, 
 *                  UBYTE dsmcc_msg_type,
 *                  USHORT identity,
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS DescheduleSubtableDSMCC(TABLE *self,
                                       USHORT es_pid,
                                       UBYTE dsmcc_msg_type,
                                       USHORT identity)
{
    SUB_TABLE *sub_table = NULL;
    TID_EXTENSIONS st_extensions = { 0 };
    STATUS status = DSMCC_TABLE_DISABLED;

    st_extensions.table_id_extension_1 = identity;
    st_extensions.sub_table_id_mask = EXTENSIONS_1;

    if((sub_table = GetDsmccSubTable(self, &st_extensions, es_pid, dsmcc_msg_type)) != NULL)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    }
    else
    {
        status = DSMCC_TABLE_NOT_ENABLED;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RemoveOpenFilterSubtableDSMCC
 *  Description   : Remove DSMCC open filter subtable(s)
 *
 *  Parameters    : TABLE *self, USHORT es_pid, UBYTE table_id
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS RemoveOpenFilterSubtableDSMCC(TABLE *self, USHORT es_pid, UBYTE table_id)
{
    STATUS status = DSMCC_TABLE_DISABLED;
    
#ifdef CORE_DSMCC_OPEN_FILTER
    SUB_TABLE *this_sub_table = NULL;
    SUB_TABLE *prev_sub_table = NULL;

    this_sub_table = ((TABLE_DSMCC*)self)->sub_table_global;
    while((NULL != this_sub_table) && 
          ((((SUB_TABLE_DSMCC *)this_sub_table)->table_id != table_id) || 
           (((SUB_TABLE_DSMCC *)this_sub_table)->pid != es_pid)))
    {
        prev_sub_table = this_sub_table;
        this_sub_table = (*this_sub_table->class->GetNextSubTable)(this_sub_table);
    }

    if (NULL != this_sub_table)
    {
        /*Deschedule the open filter Subtable*/
        (void)(*self->acquisition_control->class->DescheduleSubTable)(this_sub_table);
        
        LockTable(self, 0);
        if(NULL == prev_sub_table)
        {
            table_dsmcc.sub_table_global = (*this_sub_table->class->GetNextSubTable)(this_sub_table);
        }
        else
        {
            (*prev_sub_table->class->SetNextSubTable)(prev_sub_table,
                        (*this_sub_table->class->GetNextSubTable)(this_sub_table));
        }

        (*free_dsmcc_global_sub_tables.Push)(&free_dsmcc_global_sub_tables, this_sub_table);        
        UnlockTable(self);
    }
    else
    {
        status = DSMCC_TABLE_NOT_ENABLED;
    }

#endif /* CORE_DSMCC_OPEN_FILTER */
    return status;
}


#else
static char DummyVar; /* ST20 compiler doesn't like empty files */
#endif

