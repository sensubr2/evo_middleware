/*****************************************************************************
*  Copyright (c) 2019  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: SKEVTB Information Schedule Table
*  File Name           :  skevtb_tb.c
*  Author              :  Surya Bhagavan Surampudi
*  Originated          :  23/12/2019
*
*  Description         :  Initialisation and internal methods of SKEVTB-SCH.
*                         This is a common table, acquired only in one
*                         xconnection (normally live_viewing).
*
******************************************************************************/
/* Standard includes */
#include <string.h>

/* General includes */
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "ca_core.h"
#include "cmi_cmm.h"
#include "si_nq.h"

#include "xconn.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"

#include "skevtb_tb.h"
#include "skevtb_st.h"

static void NewTransportStreamSKEVTBSC(TABLE *self,
                      TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteSKEVTBSC(TABLE *self,
                      SUB_TABLE *sub_table);
static BOOLEAN AddSubTableSKEVTBSC(TABLE *self, SUB_TABLE *sub_table);
static SUB_TABLE * RemoveSKEVTBScSubTable(TABLE *self,
                                                   TID_EXTENSIONS *tid_extensions);
static STATUS DisableServiceSKEVTBSC(TABLE *self);
static void ScheduleTableSKEVTBSC(TABLE *self, XCONNECTION xconnection);
static void DescheduleTableSKEVTBSC(TABLE *self, XCONNECTION xconnection);
static STATUS SKEVTBScAddServiceSubtable(TABLE *self);
static TABLE *SKEVTBScMatchTableId(USHORT table_id);
static STATUS EnableServiceSKEVTBSC(TABLE *self);
static void SKEVTBScScheduleTable(TABLE *self, XCONNECTION commn_xconn);

static void BumpUpSKEVTBSC(TABLE *self);

const TABLE_CLASS_SKEVTB_SC class_skevtb_sc =
{
    InitialiseTable,
    ScheduleTableSKEVTBSC,
    DescheduleTableSKEVTBSC,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamSKEVTBSC,
    SubTableCompleteSKEVTBSC,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
    SKEVTBScMatchTableId,
    EnableServiceSKEVTBSC,
    DisableServiceSKEVTBSC,
    BumpUpSKEVTBSC
};

TABLE_SKEVTB_SC table_skevtb_sc =
{
    &class_skevtb_sc
    ,SKEVT_B
    ,0
    ,0
    ,NULL
    ,(ACQUISITION_CONTROLLER *)&scheduler
    ,NULL
    ,XCONNECTION_INVALID
};

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamSKEVTBSC
 *  Description   : The SKEVTB_SC (schedule) is shared between all services and
 *                : so is not relative to any X-Connection. The data must
 *                : however be retrieved from an X-Connection. Each time and
 *                : X-Connection is destroyed the service monitor passes an
 *                : skevtbsc_xconnection paramter in the payload. This is the
 *                : X-Connection which is to be used to gather SKEVTB-SC data.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_skevtb_sc, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamSKEVTBSC(TABLE *self,
                       TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    XCONNECTION common_xconnection_number = GetCommonXconnectionNumber();
    if((common_xconnection_number == xconnection) && (self->sub_table != NULL))
    {
        table_skevtb_sc.skevtbsc_xconn = XCONNECTION_INVALID;

        if(ActionStopSIAcquire(self,transport_ref) != OK)
        {
            sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;
            while (sub_table != NULL)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
            DescheduleTableSKEVTBSC(self, xconnection);
            return;
        }
        else
        {
            sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;
            while (sub_table != NULL)
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
        }
    }

    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
        if (common_xconnection_number == xconnection)
        {
            DescheduleTableSKEVTBSC(self, xconnection);

            if (transport_ref->valid == FALSE)
            {
                LockTable(self, 0);
                sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;
                while(sub_table != NULL)
                {
                    (*sub_table->class->FreeSections)(sub_table);
                    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
                UnlockTable(self);
            }
            SKEVTBScScheduleTable(self, xconnection);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteSKEVTBSC
 *  Description   : Notify application if new version and update SKEVTBSC
 *                  structures.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_skevtb_sc
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteSKEVTBSC(TABLE *self, SUB_TABLE *sub_table)
{
    /* Even collected or timed out, next try is with NORMAL_PRIORITY only(Even
       initial priority for SKEVTB is NORMAL_PRIORITY.) */
       SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteSKEVTBSC",
                                                     "Completed"));
    (void)SKEVTBScScheduleSubTable((SUB_TABLE_SKEVTB_SC *)sub_table);
}

/*******************************************************************************
 *
 *  Function Name : SKEVTBScAddServiceSubtable
 *  Description   : Adding SKEVTBSC service subtable
 *
 *  Parameters    : TABLE *self
 *  Changes       : None.
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SKEVTBScAddServiceSubtable(TABLE *self)
{
    STATUS status = OK;
    SUB_TABLE *sub_table = NULL;
    TID_EXTENSIONS st_extensions = {0};
    TRANSPORT_REF transport_ref;
    BOOLEAN schedule_skevtb = FALSE;

    schedule_skevtb = CurrentTransportReference(&transport_ref,
                                                GetCommonXconnectionNumber());
    if((sub_table = (*free_skevtb_sub_tables.Pop)
                                    (&free_skevtb_sub_tables)) != NULL)
    {
        (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
        if(AddSubTableSKEVTBSC(self, sub_table) != FALSE)
        {
            if(ActionStopSIAcquire(self,&transport_ref) != OK)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            }
            if(schedule_skevtb != FALSE)
            {
                (void)SKEVTBScScheduleSubTable((SUB_TABLE_SKEVTB_SC *)sub_table);
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EnableServiceSKEVTBSC
 *  Description   : Request the acquisition of the SKEVTB-SCH of given service
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_skevtb_sc, scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceSKEVTBSC(TABLE *self)
{
    STATUS status = OK;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceSKEVTBSC",
                              "Enter"));
    status = SKEVTBScAddServiceSubtable(self);

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : DisableServiceSKEVTBSC
 *  Description   : Disable acquisition of SKEVTB-SCH of given service.
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref
 *  Changes       : table_skevtb_sc, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceSKEVTBSC(TABLE *self)
{
    TID_EXTENSIONS st_extensions = {0};
    TRANSPORT_REF transport_ref;
    BOOLEAN skevtb_scheduled = TRUE;
    SUB_TABLE *sub_table = NULL;

    skevtb_scheduled = CurrentTransportReference(&transport_ref,
                                             GetCommonXconnectionNumber());

    if((sub_table = RemoveSKEVTBScSubTable(self, &st_extensions)) != NULL)
    {
        if(skevtb_scheduled == TRUE)
        {
            (void)SKEVTBScDescheduleSubTable(
                                    (SUB_TABLE_SKEVTB_SC *)sub_table);
            RESET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
        }

        (*sub_table->class->FreeSections)(sub_table);
        (*free_skevtb_sub_tables.Push)(&free_skevtb_sub_tables, sub_table);
        self->sub_table = NULL;
    }
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : RemoveSKEVTBScSubTable
 *  Description   : Remove SKEVTB-SCH subtable that matches with table extensions
 *                  and days provided. The pointer to the subtable is returned.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions,
 *  Changes       : table_skevtb_sc,
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * RemoveSKEVTBScSubTable(TABLE *self,
                                               TID_EXTENSIONS *tid_extensions)
{
    SUB_TABLE *sub_table;
    SUB_TABLE *prev_sub_table = NULL;
    TID_EXTENSIONS st_extensions;
    BOOLEAN sub_table_found = FALSE;

    sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;
    while((sub_table != NULL) && (sub_table_found == FALSE))
    {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

        switch (tid_extensions->sub_table_id_mask)
        {
            case EXTENSIONS_NONE:
               sub_table_found = TRUE;
               break;
            default:
               break;
        }
        if(!sub_table_found)
        {
            prev_sub_table = sub_table;
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }

    if(sub_table_found)
    {
        LockTable(self, 0);

        if(sub_table != NULL)
        {
            if(prev_sub_table == NULL)
            {
                ((TABLE_SKEVTB_SC*)self)->sub_table
                             = (*sub_table->class->GetNextSubTable)(sub_table);
            }
            else
            {
                (*prev_sub_table->class->SetNextSubTable)(prev_sub_table,
                             (*sub_table->class->GetNextSubTable)(sub_table));
            }
        }

        UnlockTable(self);
    }

    return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : AddSubTableSKEVTBSC
 *  Description   : Add subtable to SKEVTB-SCH.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table.
 *  Changes       : table_skevtb_sc
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN AddSubTableSKEVTBSC(TABLE *self, SUB_TABLE *sub_table)
{
    SUB_TABLE *this_sub_table;
    SUB_TABLE *prev_sub_table = NULL;

    (*sub_table->class->SetNextSubTable)(sub_table, NULL);
    this_sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;
    while(this_sub_table != NULL)  /* locate end of list */
    {
        prev_sub_table = this_sub_table;
        this_sub_table = (*this_sub_table->class->GetNextSubTable)(this_sub_table);
    }

    LockTable(self, 0);
    if(prev_sub_table == NULL)
    {
        ((TABLE_SKEVTB_SC*)self)->sub_table = sub_table;
    }
    else
    {
        (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, sub_table);
    }

    /* Initilaise sub table */
    sub_table->status = ST_EMPTY;
    sub_table->section = NULL;
    sub_table->section_count = 0;
    sub_table->version_number = INVALID_SEC_VERSION;

    (*sub_table->class->SetPriority)(sub_table, NORMAL_PRIORITY);
    UnlockTable(self);

    return(TRUE);
}

/*******************************************************************************
 *
 *  Function Name : SKEVTBScScheduleTable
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
static void SKEVTBScScheduleTable(TABLE *self, XCONNECTION commn_xconn)
{
    SUB_TABLE *sub_table = NULL;
    TRANSPORT_REF current_ts_ref;
    XCGetCurrentTransportRef(commn_xconn, &current_ts_ref);

    sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;
    if(NULL != sub_table)
    {
        table_skevtb_sc.skevtbsc_xconn = GetCommonXconnectionNumber();
    }

    while(sub_table != NULL)
    {
        SKEVTBScScheduleSubTable((SUB_TABLE_SKEVTB_SC *)sub_table);
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : ScheduleTableSKEVTBSC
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
static void ScheduleTableSKEVTBSC(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TRANSPORT_REF transport_ref;
    STATUS status = OK;
    XCONNECTION common_xconnection_number;

    (void)CurrentTransportReference(&transport_ref, xconnection);
    status = ActionStopSIAcquire(self,&transport_ref);

    sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;
    while (sub_table != NULL)
    {
        if(status != OK)
        {
            SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
        else
        {
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    common_xconnection_number = GetCommonXconnectionNumber();

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ScheduleTableSKEVTBSC",
                "xconnection %d, common_xconnection_number %d,"
                "table_skevtb_sc.skevtbsc_xconn %d",
                xconnection, common_xconnection_number,
                table_skevtb_sc.skevtbsc_xconn));
    if((xconnection != XCONNECTION_INVALID)
        && (common_xconnection_number != table_skevtb_sc.skevtbsc_xconn))
    {
        SKEVTBScScheduleTable(self, common_xconnection_number);
    }
}

/*******************************************************************************
 *
 *  Function Name : DescheduleTableSKEVTBSC
 *  Description   : Dechedule the subtables of given table which have
 *                  been acquired in "xconnection".
 *                  To be used when the xconnection to acquire global tables
 *                  changes. The subtable structures remain in TABLE.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void DescheduleTableSKEVTBSC(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

    sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;
    while (sub_table != NULL)
    {
        if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
            /*Update xconn as Invalid for Deschedule()*/
            table_skevtb_sc.skevtbsc_xconn = XCONNECTION_INVALID;
            (void)SKEVTBScDescheduleSubTable((SUB_TABLE_SKEVTB_SC *)sub_table);
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : SKEVTBScMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *SKEVTBScMatchTableId(USHORT table_id)
{
    TABLE *table = NULL;
    if (table_id == TID_SKEVTB)
    {
        table = ((TABLE *)&table_skevtb_sc);
    }
    return table;
}

/*******************************************************************************
*
*  Function Name :  BumpUpSKEVTBSC
*  Description   :  This function Bumps Up the SKEVTBSC Subtables scheduling
*                   priority
*
*  Parameters    : None
*
*
*  Changes       :
*  Returns       :
*
******************************************************************************/
static void BumpUpSKEVTBSC(TABLE *self)
{
    SUB_TABLE *sub_table;

    sub_table = self->sub_table;
    sub_table = ((TABLE_SKEVTB_SC*)self)->sub_table;

    while(sub_table != NULL)
    {
        (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}
