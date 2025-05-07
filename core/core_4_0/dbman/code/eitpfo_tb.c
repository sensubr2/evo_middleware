/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager: Event Information present/following others Table
*  File Name           :  eitpfo_tb.c
*  Author              :  Goutham J
*  Originated          :  10/02/2009
*
*  Description         :  Initialisation and internal methods of EITPF Others.
*                         This is a common table, acquired only in one
*                         xconnection (normally live_viewing).
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/*General  Include */
#include "type.h"
#include "ucos.h"

/*HDI Includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#include "hdifront.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif
#include "hdievent.h"

/*API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apisienq.h"
/*Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "ca_core.h"
#include "cmi_cmm.h"
#include "coredbg.h"
#include "sienq.h"
#include "si_nq.h"
#include "xconn.h"
#include "dbconfig.h"
#include "ts_db.h"
#include "svc_db.h"
#include "enqutils.h"


/*Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "eitpfo_tb.h"
#include "eitpfo_st.h"
#include "schduler.h"
#include "freelist.h"
#include "allocwdg.h"
#include "eitsc_tb.h"
#include "eitpf_tb.h"
#include "eit_db.h"


/*Global subtable state variable*/
static EITPF_GLOBAL_SUBTABLE_STATE f_eitpf_global_subtable_state =  EITPF_GLOBAL_SUBTABLE_STATE_NOT_RUNNING;

/* table class functions */
static void ScheduleTableEITPFO(TABLE *self, XCONNECTION xconnection);
static void DescheduleTableEITPFO(TABLE *self, XCONNECTION commn_xconn);
static void NewTransportStreamEITPFO(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteEITPFO(TABLE *self, SUB_TABLE *sub_table);
static UBYTE GetEitPfoTableId(TABLE *self, SUB_TABLE *sub_table);
static USHORT GetEITPFOTimeout(TABLE *self, SUB_TABLE *sub_table);
static TABLE *EitPfoMatchTableId(USHORT table_id);
static STATUS EnableServiceEITPFO(TABLE *self, SERVICE_REF *service_ref);
static STATUS DisableServiceEITPFO(TABLE *self, SERVICE_REF *service_ref);
static STATUS DisableAllServicesEITPFO(TABLE *self);

/*Generic EITPFO function declaration*/
static UBYTE EitPfoTableId(USHORT transport_stream_id, USHORT original_network_id, XCONNECTION xconnection);
static void AddSubTableEITPFO(TABLE *self, SUB_TABLE *sub_table);
static SUB_TABLE * RemoveEitPfoSubTable(TABLE *self, UBYTE table_id, TID_EXTENSIONS *tid_extensions);
static void RemoveAllEitPfoSubTable(TABLE *self);
static void StartEitpfoScheduleTable(TABLE *self, XCONNECTION commn_xconn);
static void EitpfoScheduleSubtables(TABLE_EIT_PFO *self, TRANSPORT_REF *current_ts_ref);
static SUB_TABLE * IdentifyEitpfSubtable(SUB_TABLE *sub_table_eipfo);

/*Functions for open filter subtable*/
static void EITPFOSetGlobalSubtableState(EITPF_GLOBAL_SUBTABLE_STATE state);
static void EitpfoScheduleOpenFilter(TABLE *self);
static void EitpfoDescheduleOpenFilter(TABLE *self);
static void DisableGlobalSubtableEitpfo(TABLE *self);
static void GlobalSubtableAllocationComplete(TABLE *self);
static void SubTableCompleteEITPFOGlobal(TABLE *self, SUB_TABLE *sub_table);

/*Functions related to EITPFO database*/
static void FlushSvcDataEitpfo(void);
static SVC_DATA_EITPFO* PopSvcDataEitpfo(void);
static void PushSvcDataEitpfo(SVC_DATA_EITPFO *svc_data_eitpfo);
static void EitpfoDbAddServiceSubtable(SUB_TABLE_EIT_PFO *sub_table);
static void EitpfoDbRemoveServiceSubtable(SUB_TABLE_EIT_PFO *sub_table);
static void EitpfoDbRemoveAllServiceSubtable(void);

#ifdef EITPFO_TEST_ROUTINE
void dump_eitpfo_data();
#endif

/* Initialise EITPFO Class */
const TABLE_CLASS_EIT_PFO class_eit_pfo =
{
    InitialiseTable,
    ScheduleTableEITPFO,
    DescheduleTableEITPFO,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamEITPFO,
    SubTableCompleteEITPFO,
    GetFirstSubTable,
    GetEitPfoTableId,
    GetEITPFOTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    EitPfoMatchTableId,
    EnableServiceEITPFO,
    DisableServiceEITPFO,
    DisableAllServicesEITPFO
};

const UBYTE eitpfo_global_tid[] =
{
    TID_EIT_PF_ACTUAL,
#ifndef CORE_CONFIG_EITPFO_IN_ACTUAL_TID
    TID_EIT_PF_OTHER,
#endif
    INVALID_TABLE_ID
};

SVC_DATA_EITPFO         f_eitpfo_svc_data_list[MAX_EIT_PFO_SUB_TABLES];
SVC_DATA_EITPFO_P       f_eitpfo_svc_data_p_list[NUM_OF_SDT_SUB_TABLES*2];
SVC_DATA_EITPFO         *f_svc_data_eitpfo_free_list_head = NULL;
SVC_DATA_EITPFO         *f_svc_data_eitpfo_free_list_tail = NULL;
USHORT                  f_svc_data_eitpfo_list_used_cnt = 0;

SVC_DB f_eitpfo_svc_db =
{
    &f_eit_ts_db,
    (SVC_DATA_P *)(void *)f_eitpfo_svc_data_p_list,
    (NUM_OF_SDT_SUB_TABLES * 2),

    SvcDbInit,
    SvcDbAddItem,
    SvcDbCheckAndAddItem,
    SvcDbRemoveItem,
    SvcDbLocateItem
};

/* event information table others object instantiation */

TABLE_EIT_PFO table_eit_pfo =
{
    &class_eit_pfo,
    EIT_PFO,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)(void *)&scheduler,
    NULL,
    FALSE,            /* negative filtering */
#ifdef EITPFO_OPEN_FILTER_MONITORING
    {0},          /*mask is reset*/
#endif /* EITPFO_OPEN_FILTER_MONITORING */
    XCONNECTION_INVALID,
    &f_eitpfo_svc_db
};

/*******************************************************************************
 *
 *  Function Name : EitPfoTableId
 *  Description   : Get table_id of EIT given ts_id, on_id and xconnection.
 *
 *  Parameters    : USHORT transport_stream_id, USHORT original_network_id, XCONNECTION xconnection
 *  Changes       : None.
 *  Returns       : UBYTE (table_id).
 *
 ******************************************************************************/
static UBYTE EitPfoTableId(USHORT transport_stream_id, USHORT original_network_id, XCONNECTION xconnection)
{
    TRANSPORT_REF current_transport_ref = {0, 0, FALSE};
    UBYTE table_id = TID_EIT_PF_OTHER;

    if(IsEITPFOConfiguredInActualTID() == FALSE)
    {
        (void)CurrentTransportReference(&current_transport_ref, xconnection);
        if (current_transport_ref.valid)
        {
            if ((current_transport_ref.transport_stream_id == transport_stream_id) &&
                (current_transport_ref.original_network_id == original_network_id))
            {
                table_id = TID_EIT_PF_ACTUAL;
            }
        }
    }
    else
    {
        /*EITPF actual and others are transmitted with actual table id*/
        table_id = TID_EIT_PF_ACTUAL;
    }
    return table_id;
}


/*******************************************************************************
 *
 *  Function Name : GetEitPfoTableId
 *  Description   : Check where tableID has to be taken from: real table_id or
 *                  based on table extensions.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : None.
 *  Returns       : UBYTE (table_id).
 *
 ******************************************************************************/
static UBYTE GetEitPfoTableId(TABLE *self, SUB_TABLE *sub_table)
{
    XCONNECTION xconnection = (*sub_table->class->GetXconnection)(sub_table);
    UBYTE table_id;

    self = self;
    /* The parameter self is unused, but it is passed in to maintain
       a common signature for the GetTableId functions. */
    if (sub_table->type == EXTENSIONS_123)
    {
        table_id = EitPfoTableId(sub_table->table_id_extension_2, sub_table->table_id_extension_3, xconnection);
    }
    else /* sub_table->type should contain EXTENSIONS_NONE */
    {
        table_id = ((SUB_TABLE_EIT_PFO *)(void *)sub_table)->table_id;
    }
#ifdef EITPFO_TEST_ROUTINE
    {
        TRANSPORT_REF current_transport_ref;
        CurrentTransportReference(&current_transport_ref, xconnection);
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEitPfoTableId","Table ID[%02X] Subtable[%d, %d, %d] Current[%d, %d] Xconn[%d]", table_id, sub_table->table_id_extension_1, sub_table->table_id_extension_2, 
            sub_table->table_id_extension_3, current_transport_ref.transport_stream_id, current_transport_ref.original_network_id, xconnection));
    }
#endif
    return (table_id);
}


/*******************************************************************************
 *
 *  Function Name : NewTransportStreamEITPFO
 *  Description   : Schedule the acquisition of EITPFO if it is necessary depending
 *                  on the new TS status.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref,
 *                  XCONNECTION xconnection
 *  Changes       : table_eit_pfo, scheduler...
 *  Returns       : none.
 *
 ******************************************************************************/
static void NewTransportStreamEITPFO(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    static BOOLEAN previous_ts_ref_valid = FALSE;
    SUB_TABLE *sub_table = NULL;
    XCONNECTION common_xconnection_number = GetCommonXconnectionNumber();

    if((common_xconnection_number == xconnection) && (self->sub_table != NULL))
    {   
        table_eit_pfo.eitpfo_xconn = XCONNECTION_INVALID;
        if(ActionStopSIAcquire(self,transport_ref) != OK)
        {
            sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
            while (sub_table != NULL)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
            return;
        }
        else
        {
            sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
            while (sub_table != NULL)
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
        }
    }
    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)(void *)&scheduler)
    {
        /* Check if the xconnection with new TS is being used to keep this table */
        if (GetCommonXconnectionNumber() == xconnection)
        {
            if(transport_ref->valid)
            {   
                if(previous_ts_ref_valid)
                {
                /*Descheduling is already handled in process new transport stream*/
                    (*self->class->DescheduleTable)(self, xconnection);
                }
                EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamEITPFO","ScheduleTableEITPFO\n"));
                StartEitpfoScheduleTable(self,common_xconnection_number);
            }
            else if(previous_ts_ref_valid)
            {
                EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamEITPFO","Discard All Eitpfo sub Tables"));
                LockTable(self, 0);
                sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
                while(sub_table != NULL)
                {
                    (*sub_table->class->FreeSections)(sub_table);   /* free section memory */
                    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
                UnlockTable(self);
            }
            previous_ts_ref_valid = transport_ref->valid;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteEITPFO
 *  Description   :
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_eit_pfo, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteEITPFO(TABLE *self, SUB_TABLE *sub_table)
{
    SUB_TABLE *eitpfo_sub_table = NULL;
    SUB_TABLE *eitpf_sub_table = NULL;

    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITPFO","SubTableCompleteEITPFO [%d, %d, %d]", sub_table->table_id_extension_1,
            sub_table->table_id_extension_2, sub_table->table_id_extension_3));
    
    if(sub_table->type == EXTENSIONS_NONE)
    {
        SubTableCompleteEITPFOGlobal(self, sub_table);
        return;
    }
    /*Monitor the PF updates. Copy the eitpfo sub table to eitpf sub table if required*/
    if((eitpf_sub_table = IdentifyEitpfSubtable(sub_table)) != NULL)
    {
        CopyAndNotifyEitpfSubtable(eitpf_sub_table, sub_table);
    }
    if(EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION == EITPFOGetGlobalSubtableState())
    {
        /* Check if sections for all the EITPF-Other Subtables are acquired */
        eitpfo_sub_table = (*self->class->GetFirstSubTable)(self, GetCommonXconnectionNumber());
        while (eitpfo_sub_table != NULL)
        {
            if(!(STATUS_SET(eitpfo_sub_table->status, ST_COMPLETE)))
            {
                /* Ignore the Global extension */
                if(eitpfo_sub_table->table_id_extension_1 != 0)
                {
                    break;
                }
            }
            eitpfo_sub_table = (*sub_table->class->GetNextSubTable)(eitpfo_sub_table);
        }
        /* All EITPF-Other Subtables are completed set allocation complete for global sub tables*/
        if(eitpfo_sub_table == NULL) 
        {
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITPFO","ALL SUBTABLE INITIAL ACQUISITION COMPLETED"));
            GlobalSubtableAllocationComplete(self);
        }
    } 
    if(IsEITPFOOpenFilterMonitoringEnabled() == FALSE)
    {
        /* No need to do anything in this function except to reduce the priority to NORMAL */
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteEITPFO",
                                                "Schedule Subtable <%d %d %d> with %d Priority",
                                                sub_table->table_id_extension_1,
                                                sub_table->table_id_extension_2,
                                                sub_table->table_id_extension_2,
                                                (*sub_table->class->GetPriority)(sub_table)));
    }
#ifdef EITPFO_TEST_ROUTINE
    if (STATUS_SET(sub_table->status, ST_UNAVAILABLE))
    {
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITPFO","SubTableCompleteEITPFO ST_UNAVAILABLE[%d, %d, %d]", sub_table->table_id_extension_1,
            sub_table->table_id_extension_2, sub_table->table_id_extension_3));
    }
#endif
}


/*******************************************************************************
 *
 *  Function Name : IdentifyEitpfSubtable
 *  Description   : Identifies the eitpf subtable with the eitpfo sub table 
 *                  service reference and returns it
 *  Parameters    : SUB_TABLE *sub_table_eipfo
 *  Changes       : nothing
 *  Returns       : SUB_TABLE * eitpf_sub_table
 *
 ******************************************************************************/
static SUB_TABLE * IdentifyEitpfSubtable(SUB_TABLE *sub_table_eipfo)
{
    SUB_TABLE *eitpf_sub_table = NULL;
    
    eitpf_sub_table = table_eit_pf.sub_table;
    while (eitpf_sub_table != NULL)
    {
        if((eitpf_sub_table->table_id_extension_1 == sub_table_eipfo->table_id_extension_1) &&
           (eitpf_sub_table->table_id_extension_2 == sub_table_eipfo->table_id_extension_2) &&
           (eitpf_sub_table->table_id_extension_3 == sub_table_eipfo->table_id_extension_3))
        {
            break;
        }
        eitpf_sub_table = (*eitpf_sub_table->class->GetNextSubTable)(eitpf_sub_table);
    }
    return eitpf_sub_table;
}


/*******************************************************************************
 *
 *  Function Name : CopyAndNotifyEitpfSubtable
 *  Description   : Copies the eitpfo subtable to the eitpf subtable
 *
 *  Parameters    : SUB_TABLE *sub_table_eipf, SUB_TABLE *sub_table_eipfo
 *  Changes       : table_eit_pf
 *  Returns       : none
 *
 ******************************************************************************/
void CopyAndNotifyEitpfSubtable(SUB_TABLE *sub_table_eipf, SUB_TABLE *sub_table_eipfo)
{
    USHORT   section_length = 0;
    UBYTE   *buffer_data_p = NULL;
    TAG      buffer_id = NULL;
    UBYTE   *sec_data = NULL;
    SECTION *section = NULL;
    
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyAndNotifyEitpfSubtable","[%d, %d, %d]", 
                                                                sub_table_eipf->table_id_extension_1,
                                                                sub_table_eipf->table_id_extension_2, 
                                                                sub_table_eipf->table_id_extension_3));
    if((sub_table_eipf != NULL) && (sub_table_eipfo != NULL))
    {
        /*Free the exsisting sections of the EITPF subtable if any*/
        if(sub_table_eipf->section != NULL)
        {
            (*sub_table_eipf->class->FreeSections)(sub_table_eipf);
        }
        /*Copy the eitpfo sections to eitpf subtable*/
        section = GetFirstSection(sub_table_eipfo);
        while(section != NULL)
        {
            sec_data = (*section->class->GetSectionData)(section);
            section_length = GET_SECTION_LENGTH(sec_data);
             /* to account for table-id & the section length bytes & reserved bytes*/
            section_length += ((BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3 + BITS_SECTION_LENGTH) >> BITS_TO_BYTES);
            if(COREGetSectionBuffer(section_length, &buffer_data_p, &buffer_id) == OK)
            {
                memcpy(buffer_data_p, sec_data, section_length);
                AddSection(sub_table_eipf, buffer_id);
            }
            section = ((*section->class->GetNextSection)(section));
        }    
        if(STATUS_SET(sub_table_eipf->status, ST_COMPLETE))
        {
            (*table_eit_pf.class->SubTableComplete)((TABLE *)(void *)&table_eit_pf, sub_table_eipf);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : GlobalSubtableAllocationComplete
 *  Description   : Allocation complete for global sub tables
 *
 *  Parameters    : TABLE *self
 *  Changes       : Nothing
 *  Returns       : None
 *
 ******************************************************************************/
static void GlobalSubtableAllocationComplete(TABLE *self)
{
    UBYTE global_subtable_count = 0;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    SUB_TABLE *global_sub_table = NULL;
   
    while(eitpfo_global_tid[global_subtable_count] != INVALID_TABLE_ID)
    {
        global_sub_table = GetEitPfoSubTable(self, eitpfo_global_tid[global_subtable_count], &st_extensions);
        if(global_sub_table != NULL)
        {
           (*global_sub_table->parent->acquisition_control->class->AllocationComplete)(global_sub_table, global_sub_table->priority, global_sub_table->parent);
        }
        global_subtable_count++;
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteEITPFOGlobal
 *  Description   : Disables the global eitpfo sub tables, Schedules an open filter
 *                  for eitpfo monitoring and schedules the eitsc table after 
 *                  the initial acquisition.
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_eit_pfo, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteEITPFOGlobal(TABLE *self, SUB_TABLE *sub_table)
{ 
    UBYTE prev_global_eitpfo_state = (UBYTE)EITPF_GLOBAL_SUBTABLE_STATE_NOT_RUNNING;
    XCONNECTION common_xconnection_number = GetCommonXconnectionNumber();

#ifndef CORE_CONFIG_EITPFO_IN_ACTUAL_TID
/*Start monitoring only after both the global sub tables complete*/
    static UBYTE global_mask = 0;

    if(((SUB_TABLE_EIT_PFO*)(void *)sub_table)->table_id == TID_EIT_PF_ACTUAL)
    {
        global_mask |= GLOBAL_EITPF_COMPLETE_MASK;
    }
    else if(((SUB_TABLE_EIT_PFO*)(void *)sub_table)->table_id == TID_EIT_PF_OTHER)
    {
        global_mask |= GLOBAL_EITPFO_COMPLETE_MASK;
    }
    if(global_mask == (GLOBAL_EITPF_COMPLETE_MASK|GLOBAL_EITPFO_COMPLETE_MASK))
#endif
    {
        prev_global_eitpfo_state = (UBYTE)EITPFOGetGlobalSubtableState();
        EITPFOSetGlobalSubtableState(EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING);
        if(IsEITPFOOpenFilterMonitoringEnabled() == TRUE)
        {
            /* Schedule the Global sub tables in monitoring mode*/
            EitpfoScheduleOpenFilter(self);
        }
        else
        {
            /* Remove the Global sub tables as service based monitoring*/
            DisableGlobalSubtableEitpfo(self);
        }
#ifndef CORE_CONFIG_EITPFO_IN_ACTUAL_TID
        /*Reset the global subtable mask*/
        global_mask = 0;
#endif
        /*schedule eitsc once on global subtable complete or timout only during initial acquisition*/
        if(prev_global_eitpfo_state == (UBYTE)EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION)
        {
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITPFOGlobal","Scheduling EITSC table"));
            ((*table_eit_sc.class->ScheduleTable)((TABLE *)(void *)&table_eit_sc, common_xconnection_number));
#ifdef EITPFO_TEST_ROUTINE
            dump_eitpfo_data();
#endif /* EITPFO_TEST_ROUTINE */
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : EitPfoMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *EitPfoMatchTableId(USHORT table_id)
{
    TABLE *matching_table = NULL;
    if (table_id == TID_EIT_PF_OTHER)
    {
        matching_table = (TABLE *)(void *)&table_eit_pfo;
    }
    return(matching_table);
}


/*******************************************************************************
 *
 *  Function Name : GetEitPfoSubTable
 *  Description   : Get subtable of EIT-PFO that matches table extensions and table id
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions
 *  Changes       : None.
 *  Returns       : SUB_TABLE*
 *
 ******************************************************************************/
SUB_TABLE * GetEitPfoSubTable(TABLE *self, UBYTE table_id, TID_EXTENSIONS *tid_extensions)
{
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    SUB_TABLE *sub_table = NULL;
    BOOLEAN sub_table_found = FALSE;

    sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
    while(sub_table != NULL)
    {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);
        /*For the global sub table check for the table id */
        if(tid_extensions->sub_table_id_mask == EXTENSIONS_NONE)
        {
            if((table_id == ((SUB_TABLE_EIT_PFO*)(void *)sub_table)->table_id)
                && (((SUB_TABLE_EIT_PFO*)(void *)sub_table)->table_id_extension_1 == 0))
            {
                sub_table_found = TRUE;
                break;
            }
        }
        else
        {
            switch (tid_extensions->sub_table_id_mask)
            {
                case EXTENSIONS_123:
                  if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
                    break;
                  //lint -fallthrough
                case EXTENSIONS_12:
                  if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
                    break;
                  //lint -fallthrough
                case EXTENSIONS_1:
                  if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
                    break;
                  //lint -fallthrough
                case EXTENSIONS_NONE:
                    sub_table_found = TRUE;
                  break;
            }
        }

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
 *  Function Name : AddSubTableEITPFO
 *  Description   : Add subtable to EIT-PFO
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_eit_pfo
 *  Returns       : void
 *
 ******************************************************************************/
static void AddSubTableEITPFO(TABLE *self, SUB_TABLE *sub_table)
{
    /*Insert the subtable*/
    InsertSubTableEITPFO(self, sub_table);
    /*Initilaise sub table */
    sub_table->status = ST_EMPTY;
    sub_table->section = NULL;
    sub_table->section_count = 0;
    /*mark initial version as invalid*/
    sub_table->version_number = INVALID_SEC_VERSION;
    /*Add only service sub tables to the svc DB*/ 
    if((((SUB_TABLE_EIT_PFO*)(void *)sub_table)->type) != EXTENSIONS_NONE)
    {
        EitpfoDbAddServiceSubtable((SUB_TABLE_EIT_PFO *)(void *)sub_table);
    }
}


/*******************************************************************************
 *
 *  Function Name : InsertSubTableEITPFO
 *  Description   : Inserts sub-table's to table and adds the global sub tables at the start
 *                  and service subtables afer global
 *
 *  Parameters    : TABLE *self
 *                : SUB_TABLE *sub_table
 *  Changes       : eitpfo table
 *  Returns       : None
 *
 ******************************************************************************/
void InsertSubTableEITPFO(TABLE *self, SUB_TABLE *sub_table)
{
    SUB_TABLE *eitpfo_sub_table = NULL;
    SUB_TABLE *prev_sub_table = NULL;
    
    eitpfo_sub_table = self->sub_table;
    /*Fist subtable*/
    if(eitpfo_sub_table == NULL)
    {
        /*Add the first sub table*/
        AddSubTable(self, sub_table);
    }
    else
    {
        /* Add to the front of list if global sub table*/
        if(sub_table->type == EXTENSIONS_NONE)
        {
            AddSubTable(self, sub_table);
        }
        /*Check and Insert the service subtable after global sub tables. If global sub table do
        not exsist add to the front of the list*/
        else
        {
            (*sub_table->class->Lock)(sub_table, 0);
            if(eitpfo_sub_table->type == EXTENSIONS_NONE)
            {
                while(eitpfo_sub_table->type == EXTENSIONS_NONE)
                {
                    prev_sub_table = eitpfo_sub_table;
                    eitpfo_sub_table = (*sub_table->class->GetNextSubTable)(eitpfo_sub_table);
                }
                (*sub_table->class->SetNextSubTable)(sub_table, eitpfo_sub_table);
                (*sub_table->class->SetNextSubTable)(prev_sub_table, sub_table);
            }
            else
            {
                /*Add to the front if no global sub tables*/
                AddSubTable(self, sub_table);
            }
            (*sub_table->class->Unlock)(sub_table);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : EnableServiceEITPFO
 *  Description   : Request the acquisition of the EIT-PFO of given service
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref
 *  Changes       : table_eit_pfo
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceEITPFO(TABLE *self, SERVICE_REF *service_ref)
{
    SUB_TABLE *sub_table = NULL;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    TRANSPORT_REF transport_ref = {0, 0, FALSE};
    BOOLEAN schedule_eit_pfo = FALSE;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    UBYTE table_id = INVALID_TABLE_ID;
    STATUS status = EIT_SERVICE_ENABLED;
  
    st_extensions.table_id_extension_1 = service_ref->service_id;
    st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
    st_extensions.table_id_extension_3 = service_ref->original_network_id;
    st_extensions.sub_table_id_mask = EXTENSIONS_123;
    xconnection = GetCommonXconnectionNumber(); 
    schedule_eit_pfo = CurrentTransportReference(&transport_ref, xconnection);
    table_id = EitPfoTableId(service_ref->transport_stream_id, service_ref->original_network_id, xconnection);

    if(GetEitPfoSubTable(self, table_id, &st_extensions) == NULL)
    {
        if((sub_table = (*free_eit_pfo_sub_tables.Pop)(&free_eit_pfo_sub_tables)) != NULL)
        {
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
            AddSubTableEITPFO(self, sub_table);
            /* Schedule if TS is valid */
            if (schedule_eit_pfo == TRUE)
            {
                if((FALSE == IsEITPFOOpenFilterMonitoringEnabled()) &&
                   (EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING == EITPFOGetGlobalSubtableState()))
                {
                    /*Schedule service based sub tables during monitoring if open filter monitoring is disabled*/
                    (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
                }
            }
        }
        else
        {
           status = EIT_MAX_SERVICES_ENABLED;
        }
    }
#ifdef EITPFO_TEST_ROUTINE
    if (status == EIT_SERVICE_ENABLED)
    {
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableServiceEITPFO","EnableService for [%d,%d,%d]", service_ref->service_id,
        service_ref->transport_stream_id, service_ref->original_network_id));
    }
#endif
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : EITPFOEnableOpenFilter
 *  Description   : Adds global eitpfo sub tables and schedules them
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_pfo
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EITPFOEnableOpenFilter(TABLE *self)
{
    STATUS status = EIT_SERVICE_ENABLED;
    UBYTE global_subtable_count = 0;
    SUB_TABLE *sub_table = NULL;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

    EITPFOSetGlobalSubtableState(EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION);

    while(eitpfo_global_tid[global_subtable_count] != INVALID_TABLE_ID)
    {
        if((sub_table = GetEitPfoSubTable(self, eitpfo_global_tid[global_subtable_count], &st_extensions)) == NULL)
        {
            if((sub_table = (*free_eit_pfo_sub_tables.Pop)(&free_eit_pfo_sub_tables)) != NULL)
            {
                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                
                EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EITPFOEnableOpenFilter","Add Global Sub Table with table ID %x", eitpfo_global_tid[global_subtable_count]));
                ((SUB_TABLE_EIT_PFO *)(void *)sub_table)->table_id = eitpfo_global_tid[global_subtable_count];
                AddSubTableEITPFO(self, sub_table);
                EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EITPFOEnableOpenFilter","Scheduling global subtable %x on SYSTEM_PRIORITY",eitpfo_global_tid[global_subtable_count]));
                (*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
            }
            else
            {
                status = EIT_MAX_SERVICES_ENABLED;
            }
        }
        global_subtable_count++;
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : EitpfoScheduleOpenFilter
 *  Description   : Schedules global eitpfo sub tables
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_pfo
 *  Returns       : None
 *
 ******************************************************************************/
static void EitpfoScheduleOpenFilter(TABLE *self)
{
    UBYTE global_subtable_count = 0;
    SUB_TABLE *global_sub_table = NULL;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    
    while(eitpfo_global_tid[global_subtable_count] != INVALID_TABLE_ID)
    {
        global_sub_table = GetEitPfoSubTable(self, eitpfo_global_tid[global_subtable_count], &st_extensions);
        if(global_sub_table != NULL)
        {
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitpfoScheduleOpenFilter","Scheduling global subtable %x on SYSTEM_PRIORITY", eitpfo_global_tid[global_subtable_count]));
           (*self->acquisition_control->class->ScheduleSubTable)(global_sub_table, SYSTEM_PRIORITY);
        }
        else
        {
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitpfoScheduleOpenFilter","global subtable not found!!!!"));
        }
        global_subtable_count++;
    }
}


/*******************************************************************************
 *
 *  Function Name : EitpfoDescheduleOpenFilter
 *  Description   : Deschedules global eitpfo sub tables
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_pfo
 *  Returns       : None
 *
 ******************************************************************************/
static void EitpfoDescheduleOpenFilter(TABLE *self)
{
    UBYTE global_subtable_count = 0;
    SUB_TABLE *global_sub_table = NULL;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

    table_eit_pfo.eitpfo_xconn = XCONNECTION_INVALID;
    
    while(eitpfo_global_tid[global_subtable_count] != INVALID_TABLE_ID)
    {
        global_sub_table = GetEitPfoSubTable(self, eitpfo_global_tid[global_subtable_count], &st_extensions);
        if(global_sub_table != NULL)
        {
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitpfoDescheduleOpenFilter","DeScheduling global subtable %x",eitpfo_global_tid[global_subtable_count]));
           (*global_sub_table->parent->acquisition_control->class->DescheduleSubTable)(global_sub_table);
        }
        else
        {
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitpfoDescheduleOpenFilter","global subtable not found!!!!"));
        }
        global_subtable_count++;
    }
}


/*******************************************************************************
 *
 *  Function Name : DisableGlobalSubtableEitpfo
 *  Description   : Removes and deschedules the global eitpfo sub tables
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_pfo
 *  Returns       : None
 *
 ******************************************************************************/
static void DisableGlobalSubtableEitpfo(TABLE *self)
{
    UBYTE global_subtable_count = 0;
    SUB_TABLE *global_sub_table = NULL;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

    while(eitpfo_global_tid[global_subtable_count] != INVALID_TABLE_ID)
    {
        if((global_sub_table = RemoveEitPfoSubTable(self, eitpfo_global_tid[global_subtable_count], &st_extensions)) != NULL)
        {       
            (void)(*self->acquisition_control->class->DescheduleSubTable)(global_sub_table);
            
            (*free_eit_pfo_sub_tables.Push)(&free_eit_pfo_sub_tables, global_sub_table);
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableGlobalSubtableEitpfo","table id %x", eitpfo_global_tid[global_subtable_count]));
        }
        global_subtable_count++;
    }
}


/*******************************************************************************
 *
 *  Function Name : EITPFOSetGlobalSubtableState
 *  Description   : Sets the global subtable state
 *
 *  Parameters    : EITPF_GLOBAL_SUBTABLE_STATE state
 *  Changes       : Global sub table state
 *  Returns       : None
 *
 ******************************************************************************/
static void EITPFOSetGlobalSubtableState(EITPF_GLOBAL_SUBTABLE_STATE state)
{
    f_eitpf_global_subtable_state = state;

    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EITPFOSetGlobalSubtableState","subtable state %x",state));
}


/*******************************************************************************
 *
 *  Function Name : EITPFOGetGlobalSubtableState
 *  Description   : Returns the global subtable state
 *
 *  Parameters    : None
 *  Changes       : Nothing
 *  Returns       : EITPF_GLOBAL_SUBTABLE_STATE
 *
 ******************************************************************************/
EITPF_GLOBAL_SUBTABLE_STATE EITPFOGetGlobalSubtableState(void)
{
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EITPFOGetGlobalSubtableState","subtable state %x",f_eitpf_global_subtable_state));
    return(f_eitpf_global_subtable_state);
}


/*******************************************************************************
 *
 *  Function Name : GetEITPFOTimeout
 *  Description   : Table timeout value to be used for EIT PFO is defined here.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : timeout
 *  Returns       : USHORT (timeout)
 *
 ******************************************************************************/
static USHORT GetEITPFOTimeout(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter sub_table is unused, but it is passed in to maintain
       a common signature for the GetTimeout functions. */
    TABLE_TYPE  table_type;
    USHORT timeout = AWD_INVALID_TIMEOUT;

    sub_table = sub_table;
    table_type = self->type;
    if((table_type < (TABLE_TYPE)0) || (table_type >= TOTAL_NUMBER_OF_TABLE_TYPES))
    {
        timeout = AWD_INVALID_TIMEOUT;
    }
    else
    {
        if(EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION == EITPFOGetGlobalSubtableState())
        {
           /*In case of EITPF fast load the global subtable is scheduled first
             with twice the time out value. After this the version monitoring
             happens normally*/
           timeout = ((2 * AWD_EIT_PF_OTHER_TIMEOUT) + AWD_MED_OVERRUN);
        }
        else
        {
            timeout = (AWD_EIT_PF_OTHER_TIMEOUT + AWD_MED_OVERRUN);
        }
    }
    return(timeout);
}


/*******************************************************************************
 *
 *  Function Name : EnableEitPfoAcquisition
 *  Description   : Request the acquisition of the EIT-PFO of given service
 *
 *  Parameters    : const SERVICE_REF* eitpfo_service_ref
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EnableEitPfoAcquisition(const SERVICE_REF* eitpfo_service_ref)
{
    return ((*table_eit_pfo.class->EnableService)((TABLE *)(void *)&table_eit_pfo, (SERVICE_REF *)eitpfo_service_ref));
}


/*******************************************************************************
 *
 *  Function Name : FreeSectionsEITPFO
 *  Description   : Free the existing sections of given EITPFO subtable. This is called
 *                : when a given service has to be disabled when EITSC is available for
 *                : that service OR when a new update is available for the current service
 *                : in which case the old data has to be discarded.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       :
 *  Returns       : Nothing
 *
 ******************************************************************************/
void FreeSectionsEITPFO(SUB_TABLE *self)
{
    /* To be implemented */
    SECTION *free_section;
    SECTION *next_section;

    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FreeSectionsEITPFO","FreeSectionsEITPFO Called for [%d,%d,%d]", self->table_id_extension_1, self->table_id_extension_2,
        self->table_id_extension_3));
    /* free current sections */
    free_section = self->section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        PseudoFree(free_section);
        free_section = next_section;
    }
    self->section_count = 0;
    self->section = NULL;

    SET_STATUS(self->status, ST_EMPTY);
    RESET_STATUS(self->status, ST_COMPLETE);
    RESET_STATUS(self->status, ST_NEW_VERSION);
}


/*******************************************************************************
 *
 *  Function Name : RemoveAllEitPfoSubTable
 *  Description   : Removes all the EIT-PFO subtable 
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_pfo
 *  Returns       : None
 *
 ******************************************************************************/
static void RemoveAllEitPfoSubTable(TABLE *self)
{
    SUB_TABLE *sub_table = NULL;
 
    sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
    while(sub_table != NULL)
    {
        /*During initial acqusition/open filter monitoring only global sub tables 
        are scheduled so deschedule only global sub tables*/
        if((EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION == EITPFOGetGlobalSubtableState()) ||
           ((TRUE == IsEITPFOOpenFilterMonitoringEnabled()) &&
           (EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING == EITPFOGetGlobalSubtableState())))
        {
            if((((SUB_TABLE_EIT_PFO*)(void *)sub_table)->type == EXTENSIONS_NONE))
            {
                (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
            }
        }
        else if(EITPFOGetGlobalSubtableState() == EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING)
        {
            /*Deschedule service based sub tables during monitoring if normal mode*/
            (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        }
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveAllEitPfoSubTable","Subtable[%d, %d, %d]",
        sub_table->table_id_extension_1, sub_table->table_id_extension_2, sub_table->table_id_extension_3));

        LockTable(self, 0);
        FreeSectionsEITPFO(sub_table);
        ((TABLE_EIT_PFO*)(void *)self)->sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        UnlockTable(self);

        (*free_eit_pfo_sub_tables.Push)(&free_eit_pfo_sub_tables, sub_table);
        sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
    }
}


/*******************************************************************************
 *
 *  Function Name : RemoveEitPfoSubTable
 *  Description   : Remove EIT-PFO subtable that matches with table extensions
 *                  and days provided. The pointer to the subtable is returned.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions
 *  Changes       : table_eit_pfo,
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * RemoveEitPfoSubTable(TABLE *self, UBYTE table_id, TID_EXTENSIONS *tid_extensions)
{
    SUB_TABLE *sub_table;
    SUB_TABLE *prev_sub_table = NULL;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    BOOLEAN sub_table_found = FALSE;

    sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
    while((sub_table != NULL) && (sub_table_found == FALSE))
    {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);
        /*For global sub table check the table id match*/
        if(tid_extensions->sub_table_id_mask == EXTENSIONS_NONE)
        {
            if((table_id == ((SUB_TABLE_EIT_PFO*)(void *)sub_table)->table_id)
                && (((SUB_TABLE_EIT_PFO*)(void *)sub_table)->table_id_extension_1 == 0))
            {
                sub_table_found = TRUE;
                break;
            }
        }
        else
        {
            switch (tid_extensions->sub_table_id_mask)
            {
                case EXTENSIONS_123:
                if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
                  break;
                //lint -fallthrough
                case EXTENSIONS_12:
                if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
                  break;
                //lint -fallthrough
                case EXTENSIONS_1:
                if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
                  break;
                //lint -fallthrough
                case EXTENSIONS_NONE:
                sub_table_found = TRUE;
                break;
            }
        }

        if(!sub_table_found)
        {
          prev_sub_table = sub_table;
          sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
    /*Added null chk to supress pclint warning*/
    if((sub_table_found == TRUE) && (sub_table != NULL))    /* remove from sub-table list */
    {
        LockTable(self, 0);
        FreeSectionsEITPFO(sub_table);
        if(prev_sub_table == NULL)
        {
          ((TABLE_EIT_PFO*)(void *)self)->sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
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
 *  Function Name : DisableServiceEITPFO
 *  Description   : Disable acquisition of EIT-PFO of given service.
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref
 *  Changes       : table_eit_pfo, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceEITPFO(TABLE *self, SERVICE_REF *service_ref)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    TRANSPORT_REF transport_ref = {0, 0, FALSE};
    STATUS status = EIT_SERVICE_NOT_ENABLED;
    BOOLEAN eit_pfo_scheduled;
    UBYTE table_id = INVALID_TABLE_ID;

    st_extensions.table_id_extension_1 = service_ref->service_id;
    st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
    st_extensions.table_id_extension_3 = service_ref->original_network_id;
    st_extensions.sub_table_id_mask = EXTENSIONS_123;
    eit_pfo_scheduled = CurrentTransportReference(&transport_ref,GetCommonXconnectionNumber());

    if((sub_table = RemoveEitPfoSubTable(self, table_id, &st_extensions)) != NULL)
    {
        status = EIT_SERVICE_DISABLED;
        /* deschedule if currently scheduled */
        if(eit_pfo_scheduled == TRUE)
        {
            if((FALSE == IsEITPFOOpenFilterMonitoringEnabled()) &&
               (EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING == EITPFOGetGlobalSubtableState()))
            {
                /*Deschedule service based sub tables during if open filter monitoring is disabled*/
                (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
            }
        }
        EitpfoDbRemoveServiceSubtable((SUB_TABLE_EIT_PFO *)(void *)sub_table);
        (*free_eit_pfo_sub_tables.Push)(&free_eit_pfo_sub_tables, sub_table);
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableServiceEITPFO","[%d,%d,%d]", st_extensions.table_id_extension_1, st_extensions.table_id_extension_2,
         st_extensions.table_id_extension_3));
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableEitPfoAcquisition
 *  Description   : Disable acquisition of EIT-PFO of given service.
 *
 *  Parameters    : const SERVICE_REF* eitpfo_service_ref
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DisableEitPfoAcquisition(const SERVICE_REF* eitpfo_service_ref)
{
    return ((*table_eit_pfo.class->DisableService)((TABLE *)(void *)&table_eit_pfo, (SERVICE_REF *)eitpfo_service_ref));
}


/*******************************************************************************
 *
 *  Function Name : DisableAllServicesEITPFO
 *  Description   : Disable the acquisition of all EIT-PFO subtables.
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_pfo, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableAllServicesEITPFO(TABLE *self)
{
    RemoveAllEitPfoSubTable(self);
    EitpfoDbRemoveAllServiceSubtable();
    EITPFOSetGlobalSubtableState(EITPF_GLOBAL_SUBTABLE_STATE_NOT_RUNNING);
    /*Reset the monitoring masks*/
#ifdef EITPFO_OPEN_FILTER_MONITORING
        table_eit_pfo.monitor_mask[0] = 0x00;/*ReSet the mask for actual sub table monitoring*/
        if(IsEITPFOConfiguredInActualTID() == FALSE)
        {
            table_eit_pfo.monitor_mask[1] = 0x00;/*ReSet the mask for others sub table monitoring*/
        }
#endif
  return(OK);
}


#ifdef EITPFO_TEST_ROUTINE
/*******************************************************************************
 *
 *  Function Name : dump_eitpfo_data
 *  Description   : EITPFO Test Routine. Dumps eitpfo subtable informaiton.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void dump_eitpfo_data()
{
    SUB_TABLE *eitpfo_subtable;
    USHORT complete_count = 0;
    eitpfo_subtable = table_eit_pfo.sub_table;
    SERVICE_REF service_ref;
    USHORT ch_no;

    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","----------------------START"));
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","----------------------COMPLETE"));
    while((eitpfo_subtable != NULL))
    {
        if(STATUS_SET(eitpfo_subtable->status, ST_COMPLETE))
        {
            service_ref.service_id = eitpfo_subtable->table_id_extension_1;
            service_ref.transport_stream_id = eitpfo_subtable->table_id_extension_2;
            service_ref.original_network_id = eitpfo_subtable->table_id_extension_3;
            APIServiceRefToPseudoCh(&service_ref, &ch_no, BAT);
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","Service[%d, %d, %d][%d] Version[%d] Number of Sections[%d] Xconn[%d]", eitpfo_subtable->table_id_extension_1, eitpfo_subtable->table_id_extension_2,
                eitpfo_subtable->table_id_extension_3, ch_no, eitpfo_subtable->version_number, eitpfo_subtable->section_count, (*eitpfo_subtable->class->GetXconnection)(eitpfo_subtable)));
            complete_count++;
        }
        eitpfo_subtable = eitpfo_subtable->next;
    }
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","----------------------UNAVAILABLE"));
    eitpfo_subtable = table_eit_pfo.sub_table;
    while((eitpfo_subtable != NULL))
    {
        if(STATUS_SET(eitpfo_subtable->status, ST_UNAVAILABLE))
        {
            service_ref.service_id = eitpfo_subtable->table_id_extension_1;
            service_ref.transport_stream_id = eitpfo_subtable->table_id_extension_2;
            service_ref.original_network_id = eitpfo_subtable->table_id_extension_3;
            APIServiceRefToPseudoCh(&service_ref, &ch_no, BAT);
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","Service[%d, %d, %d][%d] Version[%d] Number of Sections[%d] Xconn[%d]", eitpfo_subtable->table_id_extension_1, eitpfo_subtable->table_id_extension_2,
                eitpfo_subtable->table_id_extension_3, ch_no, eitpfo_subtable->version_number, eitpfo_subtable->section_count, (*eitpfo_subtable->class->GetXconnection)(eitpfo_subtable)));
        }
        eitpfo_subtable = eitpfo_subtable->next;
    }
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","----------------------UPDATING"));
    eitpfo_subtable = table_eit_pfo.sub_table;
    while((eitpfo_subtable != NULL))
    {
        if(STATUS_SET(eitpfo_subtable->status, ST_UPDATING))
        {
            service_ref.service_id = eitpfo_subtable->table_id_extension_1;
            service_ref.transport_stream_id = eitpfo_subtable->table_id_extension_2;
            service_ref.original_network_id = eitpfo_subtable->table_id_extension_3;
            APIServiceRefToPseudoCh(&service_ref, &ch_no, BAT);
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","Service[%d, %d, %d][%d] Version[%d] Number of Sections[%d] Xconn[%d]", eitpfo_subtable->table_id_extension_1, eitpfo_subtable->table_id_extension_2,
                eitpfo_subtable->table_id_extension_3, ch_no, eitpfo_subtable->version_number, eitpfo_subtable->section_count, (*eitpfo_subtable->class->GetXconnection)(eitpfo_subtable)));
            eitpfo_subtable = eitpfo_subtable->next;
        }
        eitpfo_subtable = eitpfo_subtable->next;
    }
    /*supress pclint warning*/
    complete_count = complete_count;
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","EITPFO Data. Completed[%d]", complete_count));
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitpfo_data","----------------------END"));
}
#endif /* EITPFO_TEST_ROUTINE */


/*******************************************************************************
 *
 *  Function Name : FlushSvcDataEitpfo
 *  Description   : Reset the Svc data in SVC Db.
 *
 *  Parameters    : none
 *  Changes       : svc db
 *  Returns       : none
 *
 ******************************************************************************/
static void FlushSvcDataEitpfo(void)
{
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FlushSvcDataEitpfo",
        "Flushing SvcDataEitpfo"));
    f_svc_data_eitpfo_list_used_cnt = 0;
    f_svc_data_eitpfo_free_list_head = NULL;
    f_svc_data_eitpfo_free_list_tail = NULL;
    memset (f_eitpfo_svc_data_list, 0x00, (sizeof(f_eitpfo_svc_data_list[0]) * (MAX_EIT_PFO_SUB_TABLES)));
    memset (f_eitpfo_svc_data_p_list, 0x00, (sizeof(f_eitpfo_svc_data_p_list[0]) * (NUM_OF_SDT_SUB_TABLES * 2)));
    f_eitpfo_svc_db.Init(&f_eitpfo_svc_db);
}


/*******************************************************************************
 *
 *  Function Name : PopSvcDataEitpfo
 *  Description   : Pop Svc data node from svc data link list.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : pointer to svc data node.
 *
 ******************************************************************************/
static SVC_DATA_EITPFO* PopSvcDataEitpfo(void)
{
    SVC_DATA_EITPFO *svc_data_eitpfo = NULL;

    if (f_svc_data_eitpfo_list_used_cnt == MAX_EIT_PFO_SUB_TABLES)
    {
        if(f_svc_data_eitpfo_free_list_head)
        {
            svc_data_eitpfo = f_svc_data_eitpfo_free_list_head;
            f_svc_data_eitpfo_free_list_head = svc_data_eitpfo->next;
            /* While popping the last node from free list, tail pointer have to be
            updated to null, so that again upon adding very first node to free
            list both tail & head pointer points to it*/
            if(!f_svc_data_eitpfo_free_list_head)
            {
                f_svc_data_eitpfo_free_list_tail = NULL;
            }
            svc_data_eitpfo->next = NULL;
        }
    }
    else
    {
        svc_data_eitpfo = &f_eitpfo_svc_data_list[f_svc_data_eitpfo_list_used_cnt++];
    }

    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PopSvcDataEitpfo",
        "Popped SvcDataEitpfo node addr 0x%x, max cnt %d, used cnt %d ",
        svc_data_eitpfo, (MAX_EIT_PFO_SUB_TABLES + 1),
        f_svc_data_eitpfo_list_used_cnt));
    return svc_data_eitpfo;
}


/*******************************************************************************
 *
 *  Function Name : PushSvcDataEitpfo
 *  Description   : Push the svc data node to free list.
 *
 *  Parameters    : pointer to svc data node
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void PushSvcDataEitpfo(SVC_DATA_EITPFO *svc_data_eitpfo)
{
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PushSvcDataEitpfo",
        "Pushed SvcDataEitpfo node addr 0x%x",
        svc_data_eitpfo));
    memset (svc_data_eitpfo, 0x00, sizeof (SVC_DATA_EITPFO));
    if (NULL != f_svc_data_eitpfo_free_list_tail)
    {
        f_svc_data_eitpfo_free_list_tail->next = svc_data_eitpfo;
        f_svc_data_eitpfo_free_list_tail = svc_data_eitpfo;
    }
    else
    {
        f_svc_data_eitpfo_free_list_head = f_svc_data_eitpfo_free_list_tail = svc_data_eitpfo;
    }
}


/*******************************************************************************
 *
 *  Function Name : EitpfoDbAddServiceSubtable
 *  Description   : Add the service subtable entry to database.
 *
 *  Parameters    : SUB_TABLE_EIT_PFO *sub_table
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void EitpfoDbAddServiceSubtable(SUB_TABLE_EIT_PFO *sub_table)
{
    STATUS              status = NOT_OK;
    SVC_DATA_EITPFO     *svc_data_eitpfo = NULL;
    SERVICE_REF         service_ref;

    service_ref.service_id = sub_table->table_id_extension_1;
    service_ref.transport_stream_id = sub_table->table_id_extension_2;
    service_ref.original_network_id = sub_table->table_id_extension_3;

    svc_data_eitpfo = PopSvcDataEitpfo();
    svc_data_eitpfo->sub_table = sub_table;
    svc_data_eitpfo->service_id = service_ref.service_id;
    svc_data_eitpfo->next = NULL;

    status = (*(table_eit_pfo.svc_db->AddItem))(table_eit_pfo.svc_db,
                                                (const SERVICE_REF *)&service_ref,
                                                (SVC_DATA *)(void *)svc_data_eitpfo);
    if (SVC_DB_STATUS_OK == status)
    {
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitpfoDbAddSvcSubtable",
            "Service subtable is newly added to svc <%d %d %d>",
            service_ref.service_id, service_ref.transport_stream_id,
            service_ref.original_network_id));
    }
}


/*******************************************************************************
 *
 *  Function Name : EitpfoDbRemoveServiceSubtable
 *  Description   : Remove service subtable entry from database.
 *
 *  Parameters    : SUB_TABLE_EIT_PFO *sub_table
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void EitpfoDbRemoveServiceSubtable(SUB_TABLE_EIT_PFO *sub_table)
{
    STATUS              status = NOT_OK;
    SVC_DATA_EITPFO     *svc_data_eitpfo = NULL;
    SERVICE_REF         service_ref;

    service_ref.service_id = sub_table->table_id_extension_1;
    service_ref.transport_stream_id = sub_table->table_id_extension_2;
    service_ref.original_network_id = sub_table->table_id_extension_3;
    status = (*(table_eit_pfo.svc_db->LocateItem))(table_eit_pfo.svc_db,
                                                (const SERVICE_REF *)&service_ref,
                                                (SVC_DATA **)(void **)&svc_data_eitpfo);
    if (SVC_DB_STATUS_OK == status)
    {
        
            status = (*(table_eit_pfo.svc_db->RemoveItem))(table_eit_pfo.svc_db,
                                                        (const SERVICE_REF *)&service_ref,
                                                        (SVC_DATA **)(void **)&svc_data_eitpfo);
            PushSvcDataEitpfo(svc_data_eitpfo);
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitpfoDbRemoveServiceSubtable",
            "Service subtable is removed from svc <%d %d %d>",
            service_ref.service_id, service_ref.transport_stream_id,
            service_ref.original_network_id));
    }
    else
    {
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitpfoDbRemoveSvcSubtable",
            "SUSPICIOUS !!! Service entry not found svc <%d %d %d> ",
            service_ref.service_id, service_ref.transport_stream_id,
            service_ref.original_network_id));
    }
}


/*******************************************************************************
 *
 *  Function Name : EitpfoDbRemoveAllServiceSubtable
 *  Description   : Remove All service subtable entries from database.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void EitpfoDbRemoveAllServiceSubtable(void)
{
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitpfoDbRemoveAllServiceSubtable", "Entered"));
    FlushSvcDataEitpfo();
}


/*******************************************************************************
 *
 *  Function Name : ScheduleTableEITPFO
 *  Description   : Schedule the subtables of given table which have as
 *                  xconnection the provided value.
 *                  
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleTableEITPFO(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table = NULL;
    TRANSPORT_REF transport_ref = {0, 0, FALSE};
    XCONNECTION common_xconnection_number = GetCommonXconnectionNumber();

    (void)CurrentTransportReference(&transport_ref, xconnection);
    if(ActionStopSIAcquire(self, &transport_ref) != OK)
    {
        sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
        while (sub_table != NULL)
        {
            SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
        return;
    }
    else
    {
        sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
        while (sub_table != NULL)
        {
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScheduleTableEITPFO", "xconnection %d, common_xconnection_number %d",
        xconnection, common_xconnection_number));
    /* Do not schedule again if the common xconn is same as the eitpfo xconn */
    if((xconnection != XCONNECTION_INVALID)&&(common_xconnection_number != table_eit_pfo.eitpfo_xconn))
    {
        StartEitpfoScheduleTable(self, common_xconnection_number);
    }
}


/*******************************************************************************
 *
 *  Function Name : StartEitpfoScheduleTable
 *  Description   : Schedule the subtables of given table which have as
 *                  xconnection the provided value.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void StartEitpfoScheduleTable(TABLE *self, XCONNECTION commn_xconn)
{
    TRANSPORT_REF current_ts_ref = {0, 0, FALSE};

    XCGetCurrentTransportRef(commn_xconn, &current_ts_ref);
    table_eit_pfo.eitpfo_xconn = commn_xconn;

    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StartEitpfoScheduleTable","Schedule eitpfo "));
    /*During initial acquisition schedule open filter*/
    if((EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION == EITPFOGetGlobalSubtableState()) ||
       ((TRUE == IsEITPFOOpenFilterMonitoringEnabled()) &&
       (EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING == EITPFOGetGlobalSubtableState())))
    {
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StartEitpfoScheduleTable",
                    "Scheduling open filter during initial acqusition/open filter monitoring"));
        EitpfoScheduleOpenFilter(self);
    }
    /*During monitoring schedule service subtables in normal mode*/
    else if(EITPF_GLOBAL_SUBTABLE_STATE_NOT_RUNNING != EITPFOGetGlobalSubtableState())
    {
        EitpfoScheduleSubtables((TABLE_EIT_PFO *)(void *)self, &current_ts_ref);
    }
}


/*******************************************************************************
 *
 *  Function Name : EitpfoScheduleSubtables
 *  Description   : Schedule EIT PFO sub tables
 *
 *  Parameters    : TABLE *self
 *                : TRANSPORT_REF *current_ts_ref
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void EitpfoScheduleSubtables(TABLE_EIT_PFO *self, TRANSPORT_REF *current_ts_ref)
{
    SUB_TABLE *sub_table = NULL;
    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if((current_ts_ref->original_network_id == sub_table->table_id_extension_3)
                && (current_ts_ref->transport_stream_id == sub_table->table_id_extension_2))
        {
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitpfoScheduleSubtables",
                        "schedule sub table <%d %d %d>",sub_table->table_id_extension_1,sub_table->table_id_extension_2,sub_table->table_id_extension_3));
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}


/*******************************************************************************
 *
 *  Function Name : DescheduleTableEITPFO
 *  Description   : Deschedule EIT PFO sub tables
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION commn_xconn
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void DescheduleTableEITPFO(TABLE *self, XCONNECTION commn_xconn)
{
    SUB_TABLE *sub_table = NULL;
    TRANSPORT_REF current_ts_ref = {0, 0, FALSE};

    XCGetCurrentTransportRef(commn_xconn, &current_ts_ref);
    table_eit_pfo.eitpfo_xconn = XCONNECTION_INVALID;

    /*During initial acquisition and open filter monitoring deschedule open filter*/
    if((EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION == EITPFOGetGlobalSubtableState()) ||
       ((TRUE == IsEITPFOOpenFilterMonitoringEnabled()) &&
       (EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING == EITPFOGetGlobalSubtableState())))
    {
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DescheduleTableEITPFO",
                    "Descheduling open filter during initial acqusition/open filter monitoring"));
        EitpfoDescheduleOpenFilter(self);
    }
    /*During monitoring deschedule service subtables in normal mode*/
    else if(EITPF_GLOBAL_SUBTABLE_STATE_NOT_RUNNING != EITPFOGetGlobalSubtableState())
    {
        sub_table = ((TABLE_EIT_PFO*)(void *)self)->sub_table;
        while(sub_table != NULL)
        {
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DescheduleTableEITPFO",
            "Deschedule sub table < %d %d %d >",sub_table->table_id_extension_1, sub_table->table_id_extension_2,sub_table->table_id_extension_3 ));
            (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : IsEITPFOOpenFilterMonitoringEnabled
 *  Description   : Checks if the open filter is enabled
 *
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : BOOLEAN enabled
 *
 ******************************************************************************/
BOOLEAN IsEITPFOOpenFilterMonitoringEnabled(void)
{
    BOOLEAN enabled = FALSE;

#ifdef EITPFO_OPEN_FILTER_MONITORING
    enabled = TRUE;
#endif /* EITPFO_OPEN_FILTER_MONITORING */
    return enabled;
}


/*******************************************************************************
 *
 *  Function Name : IsEITPFOConfiguredInActualTID
 *  Description   : Checks if the eitpfo is configured with eitpf table id
 *
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : BOOLEAN enabled
 *
 ******************************************************************************/
BOOLEAN IsEITPFOConfiguredInActualTID(void)
{
    BOOLEAN configured = FALSE;

#ifdef CORE_CONFIG_EITPFO_IN_ACTUAL_TID
    configured = TRUE;
#endif
    return configured;
}


