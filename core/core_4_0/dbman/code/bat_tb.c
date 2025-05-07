/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: BA Table acquisition control.
*  File Name           :  bat_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  BAT is acquired as a common table, only in one
*                         xconnection but it can be used to extract information
*                         from every xconnection because the NIT is the
*                         same in all the Transport Streams of one network.
*                         Almost all the methods inherited from TABLE are
*                         used in their generic version.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:49:30  $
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
#include "apixdbg.h"
#include "apievent.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apirtc.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "coretask.h"
#include "rtc.h"
#include "svmevent.h"
#include "dbconfig.h"
#include "sienq.h"
#include "si_nq.h"
#include "dvb.h"
#include "core_cfg.h"

#include "oob.h"
#include "cal_sienq.h"
#include "enqutils.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "svc_db.h"
#include "ts_clnt_db.h"
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
#include "sdt_tb.h"
#include "schduler.h"
#include "bat_tb.h"
#include "bat_st.h"
#include "freelist.h"
#include "coredbg.h"

#if !defined(CORE_BAT_MONITORING_PRIORITY)
/* CQ1294680 : [StarTV] While Satellite migration, NIT and BAT processing should be given high priority
 *             to detect and reflect the changes in service line-up, hence take it from configuration file.
 *             If it is not defined, keep it as NORMAL_PRIORITY
 */
#define CORE_BAT_MONITORING_PRIORITY NORMAL_PRIORITY
#endif

/* Function declarations */
static void NewTransportStreamBAT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteBAT(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableServiceBAT(TABLE *self, USHORT bouquet_id, FRONTEND_TYPE source);
static void SchedulingBAT(TABLE *self, SUB_TABLE *sub_table);
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
static void DescheduleBATOpenFilterSubTable(TABLE *self);
#endif
static void DescheduleTableBAT(TABLE *self, XCONNECTION xconnection);
static STATUS DisableServiceBAT(TABLE *self, USHORT bouquet_id);
static TABLE *BatMatchTableId(USHORT table_id);
void ScheduleTableBAT(TABLE *self, XCONNECTION xconnection);
static UBYTE GetNumBouquetEnabled(void);

static void BumpUpBat(TABLE *self);

#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
void StopBATMonitoring (TABLE *self);
#endif

static void DeschAndSchBATSubTable(TABLE *self, SUB_TABLE *sub_table);

#define WAIT_TICKS  (1)
#define FOREVER     (0)

const BAT_TABLE_CLASS class_bat =
{
    InitialiseTable,
    ScheduleTableBAT,
    DescheduleTableBAT,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamBAT,
    SubTableCompleteBAT,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    BatMatchTableId,
    EnableServiceBAT,
    DisableServiceBAT
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
    ,StopBATMonitoring
#endif
    ,BumpUpBat
};

/* bouquet association table object instantiation */
TABLE_BAT table_bat =
{
    &class_bat,
    BAT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL,
    FALSE /* negative filtering */
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
    ,TRUE, /* bat monitoring */
    FALSE /* bat notified */
#endif
#ifdef ENABLE_NIT_BAT_CACHING
    ,0xFF,
    0x00
#endif
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
    ,0,
    0,
    SUBTABLE_IN_ACQUISITION
#endif
};


static void BAT_StoreInFlash(SUB_TABLE* sub_table, USHORT bouquet_id );
static void BAT_ReadFromFlash( SUB_TABLE* sub_table, USHORT bouquet_id );
static void BAT_DeleteCacheFromFlash( USHORT bouquet_id );
#ifdef ENABLE_NIT_BAT_CACHING
static ULONG CalculateTotalSubTableLength( SUB_TABLE* sub_table);
#endif

static BOUQUET_INFO f_bouquets[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {{0}};

/*******************************************************************************
 *
 *  Function Name : DescheduleTableBAT
 *  Description   : Deschedule the BAT sub table.
 *
 *  Parameters    : TABLE *self
                    XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/

static void DescheduleTableBAT(TABLE *self, XCONNECTION xconnection)
{
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
    if (table_bat.state == SUBTABLE_IN_MONITORING)
#endif
    {
        DescheduleTable(self, xconnection);
    }
}

#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
/*******************************************************************************
 *
 *  Function Name : DescheduleBATOpenFilterSubTable
 *  Description   : Remove open filter subtable and deschedule it and add the subtable into free list
 *
 *  Parameters    : TABLE *self
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void DescheduleBATOpenFilterSubTable(TABLE *self)
{
    SUB_TABLE *global_sub_table = NULL;
    TID_EXTENSIONS tid_extensions = {0};

    /* Remove the open filter subtable and deschedule it */
    tid_extensions.table_id_extension_1 = 0;
    tid_extensions.sub_table_id_mask = EXTENSIONS_1;
    if ((global_sub_table = RemoveSubTable(self, &tid_extensions, GetCommonXconnectionNumber())) != NULL)
    {
        SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DescheduleBATOpenFilterSubTable","Deschedule BAT Open Filter"));

        (void)(*self->acquisition_control->class->DescheduleSubTable)(global_sub_table);
        (*free_bat_sub_tables.Push)(&free_bat_sub_tables, global_sub_table);
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : SchedulingBAT
 *  Description   : Based on the subtable status, schedule the BAT subtables with Normal/High priority
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void SchedulingBAT(TABLE *self, SUB_TABLE *sub_table)
{
    if((*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, CORE_BAT_MONITORING_PRIORITY);
    }
    else
    {
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
    }
}

/*******************************************************************************
 *
 *  Function Name : ScheduleTableBAT
 *  Description   : Schedule the BAT subtables
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
void ScheduleTableBAT(TABLE *self, XCONNECTION xconnection)
{
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
    if (table_bat.state == SUBTABLE_IN_MONITORING)
#endif
    {
        SUB_TABLE *sub_table;
        TRANSPORT_REF transport_ref;

        (void)CurrentTransportReference(&transport_ref, xconnection);

        sub_table = self->sub_table;
        while(sub_table != NULL)
        {
            if(ActionStopSIAcquire(self,&transport_ref) != OK)
            {
                SET_STATUS(self->sub_table->status, ST_NO_SI_ACQUIRE);
            }
            else
            {
                RESET_STATUS(self->sub_table->status, ST_NO_SI_ACQUIRE);
            }

            if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)

            {
            /* CQ891749: Schedule the BAT only if do_bat_monitoring = TRUE.
                do_bat_monitoring will be false once we collected DISH TV's BAT for disaster recovery case */
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
            if(((TABLE_BAT *)self)->do_bat_monitoring == TRUE)
#endif
            {
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
                        SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScheduleTableBAT","ST_type(%x) BouqID(%u) bat_state(%x)",
                            sub_table->type,
                            sub_table->table_id_extension_1,
                            ((TABLE_BAT *)self)->state));

                        if ((((TABLE_BAT *)self)->state == SUBTABLE_IN_MONITORING) && (sub_table->type != EXTENSIONS_NONE))
                        {
                            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
                        }
#else
                        SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScheduleTableBAT","Scheduling BAT: BouqID(%u)", sub_table->table_id_extension_1));
                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
#endif
            }
            }
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamBAT
 *  Description   : Check if the xconnection which has changed is the one used
 *                  to acquire the BAT. In that case, and only if the new
 *                  transport stream is not valid (unknow network), we
 *                  initialise totally the acquisition of the BAT.
 *
 *  Parameters    : TABLE *self
 *                  TRANSPORT_REF *transport_ref
 *                  XCONNECTION xconnection
 *  Changes       : table_bat and scheduler structures
 *  Returns       : void
 *
 ******************************************************************************/
static void NewTransportStreamBAT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
#ifdef HOME_NETWORK_SCAN
    USHORT current_bouquet_id;
#endif /* HOME_NETWORK_SCAN */
    if((GetCommonXconnectionNumber() == xconnection) && (self->sub_table != NULL))
    {
        sub_table = self->sub_table;
        if(ActionStopSIAcquire(self,transport_ref) != OK)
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

    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
        /* Check if the xconnection with new TS is being used to keep this table */
        if (GetCommonXconnectionNumber() == xconnection)
        {
            if(!transport_ref->valid) /* unknown network */
            {
#ifdef HOME_NETWORK_SCAN
                if(TRUE == DBMAN_IsStepScanSearching())
                {
                    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamBAT","StepScan"));

                    sub_table = self->sub_table;
                    while(sub_table != NULL)
                    {
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamBAT","Scheduling BAT.. BouqID(%u) DBMBouqId(%u) bat_state(%x)",
                                sub_table->table_id_extension_1,
                                DBM_GetBouquetId(),
                                ((TABLE_BAT *)self)->state));
#endif
                        if((sub_table->table_id_extension_1 == DBM_GetBouquetId()) || (sub_table->type == EXTENSIONS_NONE))
                        {
                            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
                            break;
                        }
                        sub_table = sub_table->next;
                    }
                    if(sub_table == NULL)
                    {
                        current_bouquet_id = DBM_GetBouquetId();
                        if(current_bouquet_id != 0)
                        {
                            BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamBAT", "Scheduling BAT: 0x%x", current_bouquet_id));
                            (*table_bat.class->EnableService)((TABLE *)(void*)&table_bat, current_bouquet_id, INVALID_FRONTEND);
                        }
                    }
                }
                else
#endif /* HOME_NETWORK_SCAN */
                {
                    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamBAT","APIManualTune"));
                    sub_table = self->sub_table;
                    LockTable(self, 0);
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
                    ((TABLE_BAT *)self)->do_bat_monitoring = TRUE;
                    ((TABLE_BAT *)self)->bat_notified = FALSE;
#endif
                    while(sub_table != NULL)
                    {
                        (*sub_table->class->FreeSections)(sub_table);

#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
                        if (sub_table->type != EXTENSIONS_NONE)/*Don't schedule Open filter BAT for monitoring*/
                        {
                            /* Initialize the no_of_bat_acquired vble during APIManualTune */
                            ((TABLE_BAT *)self)->no_of_bat_acquired = 0;
                            SET_STATUS(((TABLE_BAT *)self)->state, SUBTABLE_IN_ACQUISITION);
                            BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamBAT"," Scheduling BAT for monitoring...BouqID(%u) DBMBouqId(%u) bat_state(%x)",sub_table->table_id_extension_1,DBM_GetBouquetId(), ((TABLE_BAT *)self)->state));
                            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
                        }
#else
                        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
#endif
                        sub_table = sub_table->next;
                    }
                    UnlockTable(self);
                }
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteBAT
 *  Description   : Notify the application and the SDT object that a new BAT
 *                  subtable has been received. Schedule again the table with
 *                  normal priority.
 *
 *  Parameters    : TABLE *self (no used in this table)
 *                    SUB_TABLE *sub_table
 *  Changes       : scheduler structures.
 *  Returns       : void
 *
 ******************************************************************************/
static void SubTableCompleteBAT(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
     a common signature for the subTableComplete functions. */

    TID_EXTENSIONS bat_extensions = {0};
    PL_SUB_TABLE_INFO pl_bat_info = {0};
    BOOLEAN st_unavailable = FALSE;
    USHORT bouquet_id = 0;
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
    TID_EXTENSIONS st_extensions = {0};
#endif

    /*If SubTableCompleteBAT is notified with only ST_NEW_VERSION and if ST_COMPLETE
    is not set, during home network scan STB hangs, so here we check for both the flags.*/

    st_unavailable = ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE));

    if(((*sub_table->class->Status)(sub_table, ST_NEW_VERSION) ||
       (DBMAN_IsStepScanSearching() == TRUE)) && ((*sub_table->class->Status)(sub_table, ST_COMPLETE)))
    {
        (*sub_table->class->GetExtensions)(sub_table, &bat_extensions);
        bouquet_id = GetBatNitIdFromSubtable(sub_table);

        BAT_StoreInFlash(sub_table, bouquet_id);

        /* ULive01261668: For Open BAT filtering extension mask is set to NONE */
        if(bat_extensions.sub_table_id_mask == EXTENSIONS_NONE)
        {
                    DBM_SetBouquetId(bouquet_id);
                    bat_extensions.table_id_extension_1 = bouquet_id;
                    bat_extensions.sub_table_id_mask = EXTENSIONS_1;
                    (*sub_table->class->SetExtensions)(sub_table, &bat_extensions);
                }

        /*CQ102630: [CORE] STB takes 30 seconds to diaplay a\v on first time bootup.
        Order of calling NewBat method and NewBat notify app are changed.If pmt is scheduled at
        higher priority than sdt priority, service names will show null, so this order of calling
        will introduce some delay, in mean time sdt collection will be completed*/
        if((DBMAN_IsStepScanSearching() == FALSE) && (((SUB_TABLE_BAT*)sub_table)->valid_bat_signature == TRUE) )
        {
            (*table_sdt.class->NewBat)((TABLE *)&table_sdt);
        }

        /* notify app */
        if (((SUB_TABLE_BAT*)sub_table)->valid_bat_signature == TRUE)
        {
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
        ((TABLE_BAT *)self)->bat_notified = TRUE;
#endif
            NewBat(bat_extensions.table_id_extension_1, sub_table->version_number);
        }
        else
        {
            NotifyBATSignatureFailuretoAPP(bat_extensions.table_id_extension_1);
        }
    }
    else if((DBMAN_IsStepScanSearching() == TRUE) || (st_unavailable == TRUE))
    {
        (void)OSQEasyPostDlyLoop(NULL, 0, SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_NEW_BAT_TIMEOUT, WAIT_TICKS, FOREVER);
    }

#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
    SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteBAT","SubTableCompleteBAT Called.. BouqID(%u) IsAllBATAcquired(%d) num_bat_acquired(%u) subtable_type(%x)",
        (((*((UBYTE *)(sub_table->section + 1) + TABLE_ID_EXTENSION_1_OFFSET + 1)) + ((*((UBYTE *)(sub_table->section + 1) + (TABLE_ID_EXTENSION_1_OFFSET))) * 256))),
        IsAllBATAcquired(self),
        ((TABLE_BAT *)self)->no_of_bat_acquired,
        sub_table->type));

    if ((DBMAN_IsStepScanSearching() == TRUE)
        && ((EXTENSIONS_NONE == sub_table->type) || (TRUE == IsAllBATAcquired(self))))
    {
        /* Notify to SVM task about BAT finished event */
        SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteBAT","Notify SVM about BAT finish event <SVM_EV_NEW_BAT_FINISH>"));
        (void)OSQEasyPostDlyLoop(NULL, 0, SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_NEW_BAT_FINISH, WAIT_TICKS, FOREVER);
    }
#endif

    if(DBMAN_IsStepScanSearching() == FALSE)
    {
        /*CQ01254096 : Post BAT timeout to engine only on first acquisition and not on monitoring*/
        if((st_unavailable == TRUE) && !(STATUS_SET(sub_table->status,ST_COMPLETE)))
        {
            /* notify app, BAT is timed out for this bouquet id */
            pl_bat_info.type = BAT;
            pl_bat_info.event_info.bouquet_id = sub_table->table_id_extension_1;

            (void)OSQEasyPost((void*)&pl_bat_info, sizeof(PL_SUB_TABLE_INFO), APP_EV_QUEUE, DBM_TASK, APP_TASK, EV_SUB_TABLE_TIMED_OUT);
        }
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
        if(((TABLE_BAT *)self)->do_bat_monitoring == TRUE)
#endif
        {
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
            /* Don not schedule BAT service subtable unless the open filter BAT subtable is descheduled */
            if (((TABLE_BAT *)self)->state == SUBTABLE_IN_MONITORING)
#endif
            {
                /* Schedule BAT service subtable for monitoring */
                SchedulingBAT(self, sub_table);
            }
        }

#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
        /* BAT open filter subtable timedout */
        if ((EXTENSIONS_NONE == sub_table->type))
        {
            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteBAT","BAT Open filter subtable timedout..."));
            /* Remove open filter subtable and deschedule it and add the subtable into free list */
            DescheduleBATOpenFilterSubTable(self);

            // Added for testing. After descheduling the open filter subtable, schedule for it again in case of BAT timed out.
            if((sub_table = (*free_bat_sub_tables.Pop)(&free_bat_sub_tables)) != NULL)
            {
                st_extensions.table_id_extension_1 = 0;
                st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteBAT","Open filter BAT Acquisition. Pop new subtable for open filter"));

                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                AddSubTable(self, sub_table);

                SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteBAT","<SYSTEM_PRIORITY> Scheduling Open filter BAT: BouqID(%u) bat_state(%x)",
                          sub_table->table_id_extension_1,
                        ((TABLE_BAT *)self)->state));

                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
            }
        }
#endif
    }

    DeschAndSchBATSubTable(self, sub_table);
}


/*******************************************************************************
 *
 *  Function Name : EnableServiceBAT
 *  Description   : Get a node in the list of free BAT subtables and
 *                  request to the scheduler the acquisition of the BAT with
 *                  the bouquet_id given as parameter.
 *
 *  Parameters    : TABLE *self
 *                    USHORT bouquet_id
 *  Changes       : table_bat and scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceBAT(TABLE *self, USHORT bouquet_id, FRONTEND_TYPE source)
{
    TID_EXTENSIONS st_extensions={0};
    STATUS status = BAT_BOUQUET_ENABLED;
    SUB_TABLE *sub_table;
    BOOLEAN subtable_exists = FALSE;
    ULONG tables_to_schedule = HOME_NETWORK_SCAN_NO_TABLES;


#ifdef CAL_CONFIG_DOC_SUPPORT
    Cal_HandleNewBoquetIDForConfigDoc(bouquet_id);
#endif
#ifdef IP_CMDC_SI_CLIENT
    if(source == IP_FRONTEND)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "EnableServiceBAT",
                 "Bouquet_id %u registered", bouquet_id));

        /* Get Servicelist from CMDC */
        Cal_HandleNewBoquetID();
    }
    else
#endif /* IP_CMDC_SI_CLIENT */
    {
#ifdef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
        Cal_HandleNewBoquetID();
#endif
        source = source;

        sub_table = self->sub_table;
        while(sub_table != NULL)
        {
            if(sub_table->table_id_extension_1 == bouquet_id)
            {
                subtable_exists = TRUE;
                break;
            }
            sub_table = sub_table->next;
        }

        if(TRUE != subtable_exists)
        {
            if((sub_table = (*free_bat_sub_tables.Pop)(&free_bat_sub_tables)) != NULL)
            {
                /* ULive01261668 */
                /* If App sets the reserved bouquet_id(0x0000), core will do open filtering for BAT */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceBAT","bouquet_id=%d", bouquet_id));
                if(bouquet_id == RESERVED_BOUQUET_ID)
                {
                    st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceBAT","Open filter BAT Acquisition"));
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceBAT","Extn based BAT Acquisition. Bouquet(%u)", bouquet_id));
                    st_extensions.table_id_extension_1 = bouquet_id;
                    st_extensions.sub_table_id_mask = EXTENSIONS_1;
                }

                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

                AddSubTable(self, sub_table);
                /* Schedule BAT only if:  1. Sepscan is not in progress OR
                 * 2. BAT is configured to be scheduled for scan.
                 *    Previously acquiring BAT when not actually intended during
                 *    scanning resulted in unnecessary move to next entry. */
                tables_to_schedule = DBMAN_TablestoScheduleforStepScan();
                if((FALSE == DBMAN_IsStepScanSearching()) ||
                        ((TRUE == DBMAN_IsStepScanSearching()) && (tables_to_schedule & HOME_NETWORK_SCAN_BAT)))
                {
                    BAT_ReadFromFlash(sub_table, bouquet_id );
                    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceBAT","Stepscan is running. BAT not scheduled."));
                }
            }
            else
            {
                status = BAT_MAX_BOUQUETS_ENABLED;
            }
        }
        else
        {
            status = BAT_SUBTABLE_EXISTS;
        }
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableServiceBAT
 *  Description   : Disable the acquisition of the BAT with the given bouquet_id.
 *
 *  Parameters    : TABLE *self
 *                    USHORT bouquet_id
 *
 *  Changes       : table_bat and scheduler.
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceBAT(TABLE *self, USHORT bouquet_id)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions;
    STATUS status = BAT_BOUQUET_DISABLED;

    st_extensions.table_id_extension_1 = bouquet_id;
    st_extensions.sub_table_id_mask = EXTENSIONS_1;
    if((sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
    {
#ifdef ENABLE_SARFT_SUPPORT
        DeleteBouquetTable(bouquet_id);
#endif
        BAT_DeleteCacheFromFlash(bouquet_id);
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        (*sub_table->class->FreeSections)(sub_table);
        (*free_bat_sub_tables.Push)(&free_bat_sub_tables, sub_table);
    }
    else
    {
        status = BAT_BOUQUET_NOT_ENABLED;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : BatMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *BatMatchTableId(USHORT table_id)
{
    if(table_id == TID_BAT)
        return((TABLE *)&table_bat);

    return(NULL);
}

#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
/*******************************************************************************
 *
 *  Function Name : StopBATMonitoring
 *  Description   : This function will stop the monitoring for BAT
 *
 *  Parameters    : TABLE *self
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void StopBATMonitoring (TABLE *self)
{
    SUB_TABLE *sub_table;
    TABLE_BAT   *bat_table;

    LockTable(self, 0);

    bat_table =(TABLE_BAT*) self;

    bat_table->do_bat_monitoring = FALSE;
    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if (((TABLE_BAT *)self)->bat_notified == TRUE)
        {
            (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        }

        sub_table = sub_table->next;
    }

    UnlockTable(self);
}
#endif

/*******************************************************************************
 *
 *  Function Name : InitBouquetInfo
 *  Description   : Init function to be called during box boot up
 *                  which initializes bouquet information table
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void InitBouquetInfo(void)
{
    USHORT indx = 0;

    for(indx = 0; indx < MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED; indx++)
    {
        f_bouquets[indx].used = FALSE;
        f_bouquets[indx].bouquet.bouquet_id = 0;
        f_bouquets[indx].bouquet.source = INVALID_FRONTEND;
        f_bouquets[indx].bouquet.action = FREE_BOUQUET;
    }

    return;
}


/*******************************************************************************
 *
 *  Function Name : GetBouquetInfo
 *  Description   : Returns bouquet information for the requested bouquet id
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : BOUQUET_INFO*: Pointer to bouquet info structure
 *
 ******************************************************************************/
BOUQUET_INFO* GetBouquetInfo(USHORT bouquet_id)
{
    USHORT indx = 0;
    BOUQUET_INFO* ret_bouquet_info = NULL;

    for(indx = 0; indx < MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED; indx++)
    {
        if((bouquet_id ==  f_bouquets[indx].bouquet.bouquet_id) && (TRUE == f_bouquets[indx].used))
        {
            ret_bouquet_info = &f_bouquets[indx];
            break;
        }
    }

    return ret_bouquet_info;
}


/*******************************************************************************
 *
 *  Function Name : SetBouquetInfo
 *  Description   : Sets bouquet information in bouquet information table
 *                  for the requested bouquet id
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : status OK: success
 *                         Error: Unsuccess
 *
 ******************************************************************************/
STATUS SetBouquetInfo(const ADDITIONAL_BOUQUET_INFO* bouquet_info)
{
    STATUS status = ERROR;
    USHORT indx = 0;

    for(indx = 0; indx < MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED; indx++)
    {
        if(FALSE == f_bouquets[indx].used)
        {
            f_bouquets[indx].used = TRUE;
            f_bouquets[indx].bouquet.bouquet_id = bouquet_info->bouquet_id;
            f_bouquets[indx].bouquet.source = bouquet_info->source;
            f_bouquets[indx].bouquet.action = bouquet_info->action;

            status = OK;
            break;
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : ResetBouquetInfo
 *  Description   : Resets bouquet information in bouquet information table
 *                  for the requested bouquet id
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : status OK: success
 *                         Error: Unsuccess
 *
 ******************************************************************************/
STATUS ResetBouquetInfo(const ADDITIONAL_BOUQUET_INFO* bouquet_info)
{
    STATUS status = ERROR;
    USHORT indx = 0;

    for(indx = 0; indx < MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED; indx++)
    {
        if((TRUE == f_bouquets[indx].used) &&
           (bouquet_info->bouquet_id == f_bouquets[indx].bouquet.bouquet_id))
        {
            f_bouquets[indx].used = FALSE;
            f_bouquets[indx].bouquet.bouquet_id = 0;
            f_bouquets[indx].bouquet.source = INVALID_FRONTEND;
            f_bouquets[indx].bouquet.action = FREE_BOUQUET;

            status= OK;
            break;
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CheckModeByFEType
 *  Description   : Checkes if the FE passed is the only FE registered
 *
 *  Parameters    : FRONTEND_TYPE frontend
 *  Changes       :
 *  Returns       : status OK: SUCCESS
 *                         Error: Unsuccess
 *
 ******************************************************************************/
/*ULive01493155*/
STATUS CheckModeByFEType(FRONTEND_TYPE frontend )
{
    STATUS status = NOT_OK;

    if (( 1 == GetNumBouquetEnabled()) && (frontend == f_bouquets[0].bouquet.source))
    {
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetNumBouquetEnabled
 *  Description   : GEts the number of bouquet registered by Engine
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       :count
 *
 ******************************************************************************/
/*ULive01493155*/
static UBYTE GetNumBouquetEnabled(void)
{
    UBYTE index = 0;
    UBYTE count = 0;

    for (index = 0; index <  MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED; index++)
    {
        if (TRUE == f_bouquets[index].used)
        {
            count++;
        }
    }
    return count;
}
/*******************************************************************************
 *
 *  Function Name : GetBouquetIdBySourceType
 *  Description   : Gets the bouquet_id for the input source type if available
 *
 *  Parameters    : [IN]  FRONTEND_TYPE source
 *                  [OUT] USHORT *bouquet_id
 *  Changes       :
 *  Returns       : status OK: success
 *                         Error: Unsuccess
 *
 ******************************************************************************/
STATUS GetBouquetIdBySourceType(FRONTEND_TYPE source, USHORT *bouquet_id)
{
    STATUS ret_status = NOT_OK;
    USHORT indx = 0;

    for(indx = 0; indx < MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED; indx++)
    {
        if((TRUE == f_bouquets[indx].used) &&
           (f_bouquets[indx].bouquet.source == source))
        {
            *bouquet_id = f_bouquets[indx].bouquet.bouquet_id;

            ret_status = OK;
            break;
        }
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_CAUTION,
                              INS_FILE_LINE,
                              "GetBouquetIdBySourceType",
                              "bouquet id not found"));
    }

    return ret_status;
}

static void DeschAndSchBATSubTable(TABLE *self, SUB_TABLE *sub_table)
{
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION

    /* Once all BATs are acquired in open filter, then deschedule the filter and schedule for all BAT service subtables */
    if ((((TABLE_BAT *)self)->state == SUBTABLE_IN_ACQUISITION) &&
            (EXTENSIONS_NONE != sub_table->type) && (TRUE == IsAllBATAcquired(self)))
    {
        /* Remove open filter subtable and deschedule it and add the subtable into free list */
        DescheduleBATOpenFilterSubTable(self);

        /* Schedule all BAT service subtables */
        if(DBMAN_IsStepScanSearching() == FALSE)
        {
            ((TABLE_BAT *)self)->no_of_bat_acquired = 0;
            SET_STATUS(((TABLE_BAT *)self)->state, SUBTABLE_IN_MONITORING);

            /* Schedule all BAT service subtables for monitoring */
            sub_table = self->sub_table;
            while(sub_table != NULL)
            {
                BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteBAT","Scheduling BAT subtable BouqID(%u) bat_state(%x)",
                        sub_table->table_id_extension_1,
                        ((TABLE_BAT *)self)->state));

                SchedulingBAT(self, sub_table);
                sub_table = sub_table->next;
            }
        }
    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : BAT_StoreInFlash
 *  Description   : This fuction will read the sections in the sub-table & store
 *                  in the flash.
 *
 *  Parameters    : [IN] SUB_TABLE*
 *                  [IN] bouquet_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void BAT_StoreInFlash(SUB_TABLE* sub_table, USHORT bouquet_id )
{
#ifdef ENABLE_NIT_BAT_CACHING

    SECTION* section_ptr = NULL;
    UBYTE* section_data = NULL;
    UBYTE sec_ver_num = 0XFF;
    UBYTE last_sec_num;
    ULONG total_mem_required = 0;
    USHORT section_length = 0;

    if ( ( bouquet_id != SSU_BAT_ID ) &&
         ( bouquet_id != CoreConfig_Get_VolumeBouquet() ) )
    {
        do
        {
            section_ptr = (*sub_table->class->GetFirstSection)(sub_table);

            if ( section_ptr == NULL )
            {
                break;
            }

            section_data = (*section_ptr->class->GetSectionData)(section_ptr);

            if ( section_data == NULL )
            {
                break;
            }

            sec_ver_num = GET_VERSION_NUMBER( section_data );

            /* +3 to compensate for table_id & the section_length fields */
            section_length      = GET_SECTION_LENGTH(section_data) + 3;
            last_sec_num        = GET_LAST_SECTION_NUMBER(section_data);
            total_mem_required  = CalculateTotalSubTableLength( sub_table);

            if ( sec_ver_num != table_bat.ffs_cache_bat_version )
            {   /* Delete the old file */
                ULONG time_taken = OSTimeGet();
                Table_DeleteFromFlash(BAT);
                time_taken = OSTimeGet() - time_taken;

                NIT_BAT_CACHING_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BAT_StoreInFlash",
                                      "Time to delete flash:%d", time_taken ));
                table_bat.ffs_cache_bouquet_id = 0;
                table_bat.ffs_cache_bat_version = 0xFF;

                time_taken = OSTimeGet();

                if ( Table_WriteToFlash(sub_table, BAT,total_mem_required) == OK )
                {
                    time_taken = OSTimeGet() - time_taken;
                    NIT_BAT_CACHING_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                          "BAT_StoreInFlash",
                          "Time taken to write into flash:%d,size:%d",
                          time_taken,total_mem_required ));
                    table_bat.ffs_cache_bouquet_id = bouquet_id;
                    table_bat.ffs_cache_bat_version = sec_ver_num;
                }
                else
                {
                    Table_DeleteFromFlash(BAT);
                }
            }
        } while ( 0 );
    }
#else
    /* to keep the PC Lint a happy man */
    sub_table   = sub_table;
    bouquet_id  = bouquet_id;
#endif
}

/*******************************************************************************
 *
 *  Function Name : BAT_ReadFromFlash
 *  Description   : This fuction will read the sections in the flash & store
 *                  in the sub-table.
 *
 *  Parameters    : [IN] SUB_TABLE*
 *                  [IN] bouquet_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void BAT_ReadFromFlash( SUB_TABLE* sub_table, USHORT bouquet_id )
{
#ifdef ENABLE_NIT_BAT_CACHING

    UBYTE ver_num;

    if ( ( bouquet_id != SSU_BAT_ID ) &&
         ( bouquet_id != CoreConfig_Get_VolumeBouquet() ) )
    {
        ULONG time_taken = OSTimeGet();
        if ( Table_ReadFromFlash( sub_table, BAT, &bouquet_id, &ver_num ) == OK )
        {
            time_taken = OSTimeGet() - time_taken;
            NIT_BAT_CACHING_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "EnableServiceBAT",
            "Time taken to read from flash:%d", time_taken ));

            table_bat.ffs_cache_bouquet_id = bouquet_id;
            /* Fill only bouquet id, do not fill the version number.
             * Reason:  If box is switched off for month; & version number after
             * a month matches with the flash, we will not update flash.
             */

             /* The below is done to keep the flow just as though the sections are
              * collected from the stream. SubTableSectionAcquiredBAT to know more. */
            sub_table->section       = ((SUB_TABLE_BAT *)sub_table)->incoming_section;
            sub_table->section_count = ((SUB_TABLE_BAT *)sub_table)->incoming_section_count;
            ((SUB_TABLE_BAT *)sub_table)->incoming_section = NULL;
            ((SUB_TABLE_BAT *)sub_table)->incoming_section_count = 0;
            /* We need to set this since APIGetTableVersion() accesses this; application should be given right version */
            sub_table->version_number = ver_num;
            /* We need to reset this so that acquisition params is fooled to collect the sub-table again.*/
            RESET_STATUS(sub_table->status, ST_COMPLETE);

            NewBat(bouquet_id, sub_table->version_number);
        }
    }
#else
    /* to keep the PC Lint a happy man */
    sub_table   = sub_table;
    bouquet_id  = bouquet_id;
#endif
}

/*******************************************************************************
 *
 *  Function Name : BAT_DeleteCacheFromFlash
 *  Description   : This fuction will delete the sections in the flash for the
 *                  bouquet id.
 *
 *  Parameters    : [IN] bouquet_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void BAT_DeleteCacheFromFlash( USHORT bouquet_id )
{
#ifdef ENABLE_NIT_BAT_CACHING
            if ( bouquet_id == table_bat.ffs_cache_bouquet_id )
            {
                Table_DeleteFromFlash(BAT);
                table_bat.ffs_cache_bouquet_id = 0;
                table_bat.ffs_cache_bat_version = 0xFF;
            }
#else
    /* to keep the PC Lint a happy man */
    bouquet_id = bouquet_id;
#endif
}

#ifdef ENABLE_NIT_BAT_CACHING
/*******************************************************************************
 *
 *  Function Name : CalculateTotalSubTableLength
 *  Description   : This fuction will calculate the section length for a given
 *                  sub-table.
 *
 *  Parameters    : [IN] SUB_TABLE*
 *  Changes       : None
 *  Returns       : ULONG
 *
 ******************************************************************************/
static ULONG CalculateTotalSubTableLength( SUB_TABLE* sub_table)
{
    UBYTE *section_data = NULL;
    SECTION* section    = NULL;
    ULONG total_length  = 0;

    section = sub_table->section;

    do
    {
        section_data    = (*section->class->GetSectionData)(section);
        total_length   += GET_SECTION_LENGTH(section_data) + 3;
        section = (*section->class->GetNextSection)(section);

    } while ( section != NULL );

    return ( total_length );
}
#endif

/*******************************************************************************
 *
 *  Function Name : BumpUpBat
 *  Description   : This function Bumps up the scheduling priority of BATs
 *
 *  Parameters    : [IN] TABLE*
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static void BumpUpBat(TABLE *self)
{
    SUB_TABLE *sub_table;

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if (!STATUS_SET(sub_table->status,ST_SUPPLEMENTARY))
        {
            (*sub_table->class->SetPriority)(sub_table, SYSTEM_PRIORITY);
        }

        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

