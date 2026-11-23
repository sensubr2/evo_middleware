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
*  Task/Module Name    :  DB Manager: Service Description Table
*  File Name           :  sdt_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  SDT-Others initialisation and internal methods.
*                         SDT-Others is acquired as a common table.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.25  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:26  $
*
******************************************************************************/

/*ANSI includes */
#include <stdio.h>

/*General  Include */
#include "type.h"
#include "xtvtypes.h"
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
#include "apievent.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apisienq.h"

/*Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "si_nq.h"
#include "dbconfig.h"
#include "svmevent.h"

/*Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"

#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "svc_db.h"
#include "ts_clnt_db.h"
#endif /* EITSC_OPEN_FILTER_MONITORING */

#include "sdt_tb.h"
#include "sdta_tb.h"
#include "eitpf_tb.h"
#include "sdt_st.h"
#include "eitsc_tb.h"
#include "schduler.h"
#include "freelist.h"
#include "allocwdg.h"
#include "coredbg.h"

#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#include "eitscfl.h"
#endif

/* Check to ensure that "EITSC_OPEN_FILTER_MONITORING" is enabled for CDI platform */
#ifdef EITSC_OPEN_FILTER_MONITORING
#ifndef CDI
#error "[COMPILATION ERROR]:EITSC_OPEN_FILTER_MONITORING feature has to be enabled only for CDI Projects"
#endif
#endif

/* Q: Why SDT Global ST priority should be SYSTEM when BAT caching is enabled?
 * A: When BAT Caching is enabled, we inform NewBAT() almost immediately when
 *    APIEnableBouquet() is called.
 *    Then, AppEngine will start the EIT schedule based on this notification.
 *    So, by the time we schedule SDT-global, the filter queue is long.
 *    To overcome this problem, it must be SYSTEM.
 */
#ifdef ENABLE_NIT_BAT_CACHING
#define SDT_GLOBAL_SUB_TABLE_PRIORITY SYSTEM_PRIORITY
#define DEBUG_SDT_GLOBAL_ST_PRIORITY "SYSTEM_PRIORITY"
#else
#define SDT_GLOBAL_SUB_TABLE_PRIORITY HIGH_PRIORITY
#define DEBUG_SDT_GLOBAL_ST_PRIORITY "HIGH_PRIORITY"

#endif


#ifdef ENABLE_SDT_FAST_LOAD

static BOOLEAN f_notify_all_sdt_complete_flag = FALSE; /* Flag to keep track of ALL SDT Notofication sent to App */

static SDTFL_ACQUISITION_STATE f_fast_sdt_acqsition_state = SDTFL_ACQ_NOT_STARTED;         /* Enabled when SDT fast load is started and disabled on Complete */

extern OS_EVENT* GetDestinationAppQueue(void);

static void SubTableCompleteSDTGlobal(TABLE *self, SUB_TABLE *sub_table);
static void AddGlobalSubTablesSdt(TABLE *self);
static void ScheduleSDTSubTables(TABLE *self,XCONNECTION xconnection);
static void PostAllSdtCollectionStatusEvToApp(SDT_COLLECTION_STATUS sdt_collection_status);

void SDTFL_SetAcquisitionState(SDTFL_ACQUISITION_STATE state);
void SDTFL_HandleBasedOnStepScanState(BOOLEAN step_scan_state);
#endif

#if defined (SDT_OPEN_FILTER_MONITORING) || defined (ENABLE_SDT_FAST_LOAD)

/*! \brief ST Collection Check Type */
typedef enum{
    ST_COLLECTION_CHECK_TYPE_NONE = 0xFF,
    ST_COLLECTION_CHECK_TYPE_COMPLETE = 0x00,
    ST_COLLECTION_CHECK_TYPE_COMPLETE_OR_TIMEDOUT
}ST_COLLECTION_CHECK_TYPE;

static BOOLEAN CheckForAllSubTableComplete(TABLE *self, ST_COLLECTION_CHECK_TYPE collection_check_type);

#endif /* #if defined (SDT_OPEN_FILTER_MONITORING) || defined (ENABLE_SDT_FAST_LOAD) */


static BOOLEAN CheckIfSDTIsToBeScheduled(TABLE *self, SUB_TABLE *sub_table);
static void ScheduleTableSDT(TABLE *self, XCONNECTION xconnection);
static void SDTScheduleTable(TABLE *self, XCONNECTION xconnection);
static void DescheduleTableSDT(TABLE *self, XCONNECTION xconnection);

#ifdef SDT_OPEN_FILTER_MONITORING
SDTOFM_ACQUISITION_STATE g_sdt_ofm_acquisition_state = SDTOFM_FTA_NOT_STARTED;
void SDTOFM_SetAcquisitionState(SDTOFM_ACQUISITION_STATE state);
static void SDTScheduleOpenFilterMonitoring(TABLE *self, XCONNECTION xconnection);
static void FreeSubTableSDT(SUB_TABLE *sub_table);
static void CheckAndCreateOpenFilter(TABLE *self);
static void SDTDbAddSubtable(SUB_TABLE *sub_table);
static STATUS CreateAndScheduleOpenFilterForMonitoring(TABLE *self, UBYTE priority);
#endif /* SDT_OPEN_FILTER_MONITORING */

static void NewTransportStreamSDT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteSDT(TABLE *self, SUB_TABLE *sub_table);
static USHORT GetSdtTimeout(TABLE *self, SUB_TABLE *sub_table);
static void PassSDTSections(TABLE *self, SUB_TABLE *sdta_sub_table);
static void NewNitSubTable(TABLE *self);
static void NewBatSubTable(TABLE *self);
static void NITBATUpdateAction(TABLE *self);

static void EnableSdtOthers(TABLE *self);
static void ValidateSdtSubTables(TABLE *self);
static void AddSubTableSDTs(TABLE *self);
static void SetTsRefStatus(TABLE *self, BOOLEAN new_ts_status);
static BOOLEAN GetTsRefStatus(TABLE *self);
static TABLE *SdtOMatchTableId(USHORT table_id);
static void BumpUpSDT(TABLE *self);


const TABLE_CLASS_SDT class_sdt =
{
    InitialiseTable,
    ScheduleTableSDT,
    DescheduleTableSDT,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamSDT,
    SubTableCompleteSDT,
    GetFirstSubTable,
    GetTableId,
    GetSdtTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    SdtOMatchTableId,
    PassSDTSections,
    NewNitSubTable,
    NewBatSubTable,
    EnableSdtOthers,
    SetTsRefStatus,
    GetTsRefStatus,
    BumpUpSDT
};

/* Intialise DataBase required for locating the subtable quickly */
#ifdef SDT_OPEN_FILTER_MONITORING

TS_DB_FREE_SLOT         f_sdt_ts_db_free_slot_list[NUM_OF_SDT_SUB_TABLES * 2];
TS_DATA                 f_sdt_ts_db_ts_data[NUM_OF_SDT_SUB_TABLES];
TS_CLNT_DATA            f_sdt_svc_data_p_list[NUM_OF_SDT_SUB_TABLES * 2];

TS_DB f_sdt_ts_db =
{
    f_sdt_ts_db_ts_data,
    NULL,
    f_sdt_ts_db_free_slot_list,
    NULL,
    NULL,
    (NUM_OF_SDT_SUB_TABLES * 2),
    0,
    NUM_OF_SDT_SUB_TABLES,
    0,
    0,

    TsDbInit,
    TsDbAddItem,
    TsDbRemoveItem,
    TsDbLocateItem,
    TsDbRegisterCallback
};

TS_CLNT_DB f_sdt_ts_clnt_db =
{
    &f_sdt_ts_db,
    (TS_CLNT_DATA *)f_sdt_svc_data_p_list,
    (NUM_OF_SDT_SUB_TABLES * 2),

    TsClntDbInit,
    TsClntDbAddItem,
    TsClntDbRemoveItem,
    TsClntDbLocateItem
};

#endif /* SDT_OPEN_FILTER_MONITORING */


/* service description table object instantiation */

TABLE_SDT table_sdt =
{
    &class_sdt,
    SDT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL,
    FALSE,              /* negative filtering */
    NIT,
    FALSE,
#ifdef SDT_OPEN_FILTER_MONITORING
    &f_sdt_ts_clnt_db
#endif
};


/*******************************************************************************
 *
 *  Function Name : InitSdtMode
 *  Description   : Initialise the SDT-Others acquisition based on the service list
 *                  provided by the NIT or by the BAT.
 *
 *  Parameters    : TABLE_TYPE mode
 *  Changes       : table_sdt
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS InitSdtMode(TABLE_TYPE mode)
{
    STATUS status = ERROR;

    if((mode == BAT) || (mode == NIT))
    {
        table_sdt.mode = mode;
        status = OK;
    }

#ifdef SDT_OPEN_FILTER_MONITORING
    /* initialise both ts db and ts db client data */
    (*table_sdt.sdt_ts_clnt_db->Init)(table_sdt.sdt_ts_clnt_db);
    (*table_sdt.sdt_ts_clnt_db->ts_db->Init)(table_sdt.sdt_ts_clnt_db->ts_db);
#endif /* SDT_OPEN_FILTER_MONITORING */

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : FreeSubTableSDT
 *  Description   : This will remove the sdt st entry in database in case
 *                  SDT Open Filter Monitoring enabled, rest will free
 *                  sections & push the subtable to free list.
 *  Parameters    : SUB_TABLE *sub_table
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void FreeSubTableSDT(SUB_TABLE *sub_table)
{
#ifdef SDT_OPEN_FILTER_MONITORING
    TS_REF          ts_ref;
    TID_EXTENSIONS tid_extensions;

    GetExtensions(sub_table, &tid_extensions);

    /* Remove sub table from ts database */
    ts_ref.ts_id = tid_extensions.table_id_extension_1;
    ts_ref.nw_id = tid_extensions.table_id_extension_2;

    (*(table_sdt.sdt_ts_clnt_db)->RemoveItem)(table_sdt.sdt_ts_clnt_db,(const TS_REF *)&ts_ref, (void *)&sub_table);

#endif

#ifdef ENABLE_SARFT_SUPPORT
        DeleteServiceTable(sub_table->table_id_extension_1,sub_table->table_id_extension_2);
#endif

    (*sub_table->class->FreeSections)(sub_table);
    (*free_sdt_sub_tables.Push)(&free_sdt_sub_tables, sub_table);

}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamSDT
 *  Description   : Schedule the acquisition of SDTs if it is necessary depending
 *                  on the new TS status.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref,
 *                  XCONNECTION xconnection
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none.
 *
 ******************************************************************************/
static void NewTransportStreamSDT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    SUB_TABLE *sub_table;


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

    /* Check if the xconnection with new TS is being used to keep this table */
    if (GetCommonXconnectionNumber() == xconnection)
    {
        if(transport_ref->valid)
        {
            if(!(((TABLE_SDT *)self)->class->GetTsRefStatus)(self))
            {
				/* If SDT_FAST_LOAD is enabled, we must add Global Sub-table also;
				 * so we should call NITBATUpdateAction() & not just AddSubTableSDTs() */
                NITBATUpdateAction(self);
            }
        }
        else
        {
            while((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
            {
                FreeSubTableSDT(sub_table);
            }
        }

        (((TABLE_SDT *)self)->class->SetTsRefStatus)(self, transport_ref->valid);
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteSDT
 *  Description   : Notifies application and service monitor of the arrival
 *                  of a new SDT.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteSDT(TABLE *self, SUB_TABLE *sub_table)
{
     TID_EXTENSIONS sdt_extensions;
     SVM_PL_NEW_SDT svm_pl_new_sdt;
     XCONNECTION   xconn_by_index = XCONNECTION_INVALID;
     int l_index = 0;


#ifdef ENABLE_SDT_FAST_LOAD
    SUB_TABLE *global_sub_table;
    TID_EXTENSIONS st_extensions;
    BOOLEAN check_status = FALSE;

    if((sub_table->table_id_extension_1 == 0)
            && (f_fast_sdt_acqsition_state == SDTFL_ACQ_STARTED))
    {
        SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteSDT","SubTableCompleteSDTGlobal"));
        SubTableCompleteSDTGlobal(self, sub_table);
        return;
    }
#endif /* ENABLE_SDT_FAST_LOAD */

    if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
        (*sub_table->class->GetExtensions)(sub_table, &sdt_extensions);
        updateSDTtable(&sdt_extensions);

        if((((TABLE_SDT *)self)->class->GetTsRefStatus)(self))
        {
            SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteSDT","sub_table <%d %d>",sub_table->table_id_extension_1,sub_table->table_id_extension_2));

            NewSdt(&sdt_extensions);    /* notify application */
        }
        else
        {
            (*sub_table->class->GetExtensions)(sub_table, &sdt_extensions);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SubTableCompleteSDT","sub_table <%d %d> : notify EMD",
                sub_table->table_id_extension_1,sub_table->table_id_extension_2));


#ifdef ENABLE_HDCP2_2
            for (l_index = 0; l_index < MAX_OPEN_XCONNECTIONS; l_index++)
            {
                 xconn_by_index = GetXconnectionByIndex(l_index);
                 if (TRUE == CurrentTransportReference(&svm_pl_new_sdt.transport, xconn_by_index))
                 {
                        /* Check is it current tuned service if YES then post message from DBMAN context to Service Monitor */
                        if((svm_pl_new_sdt.transport.transport_stream_id == sdt_extensions.table_id_extension_1)
                                             && (svm_pl_new_sdt.transport.original_network_id == sdt_extensions.table_id_extension_2))
                     {
                                svm_pl_new_sdt.xconn = xconn_by_index;

                                 /* Put comment here for justification */
                                 (void)OSQEasyPostDlyLoop(&svm_pl_new_sdt,
                                                                          sizeof(SVM_PL_NEW_SDT),
                                                                          SVM_EV_QUEUE,
                                                                          DBM_TASK,
                                                                          SVM_TASK,
                                                                          SVM_EV_NEW_SDT,
                                                                          DBM_WAIT_TICKS,
                                                                          DBM_FOREVER);
                                 break;
                        }
                   }
            }
#endif


#ifdef ENABLE_EMD_SUPPORT
            PostNewSdtEvToEMD(&sdt_extensions);
#endif
        }

        /* Earlier, this was done at the end of this function. But if SDT_FAST_LOAD is completed,
         * we disable the global sub-table; which will in turn schedule
         * the individual sub-tables. So, at that point this value must already be updated.
         * Hence moved it above. */
        (*sub_table->class->SetPriority)(sub_table, NORMAL_PRIORITY);

/* CQ:868826 */
#ifdef TRUST_EITSC_FLAG_FROM_SDT

        /* Update the Service list maintained for EITSC_FAST_LOAD, for removing
         * the services from the list which do not have EITSC_FLAG set in SDT
         */

        UpdateSvcListAndEitscFlag(sub_table, SDT);
#endif

#ifdef ENABLE_SDT_FAST_LOAD

        if(SDTFL_ACQ_STARTED == f_fast_sdt_acqsition_state)
        {
            check_status = CheckForAllSubTableComplete(self, ST_COLLECTION_CHECK_TYPE_COMPLETE);

            if(check_status == TRUE) /* All SDT-Other Subtables are complete */
            {
                PostAllSdtCollectionStatusEvToApp(SDT_COLLECTION_STATUS_FULL);

                /* Get the SDT Global SubTable and update the status as COMPLETE*/
                st_extensions.table_id_extension_1 = 0;
                st_extensions.table_id_extension_2 = 0;
                st_extensions.sub_table_id_mask = EXTENSIONS_12;
                global_sub_table = GetSubTable(self, &st_extensions, GetCommonXconnectionNumber());
                if(global_sub_table != NULL)
                {
                    SET_STATUS(global_sub_table->status, ST_COMPLETE);
                    RESET_STATUS(global_sub_table->status, ST_UPDATING);

                    (*global_sub_table->parent->acquisition_control->class->AllocationComplete)(global_sub_table, global_sub_table->priority, global_sub_table->parent);
                }
            }
        }
        else if (f_notify_all_sdt_complete_flag == FALSE)
        {
            check_status = CheckForAllSubTableComplete(self, ST_COLLECTION_CHECK_TYPE_COMPLETE);

            if(check_status == TRUE) /* All SDT-Other Subtables are complete */
            {
                PostAllSdtCollectionStatusEvToApp(SDT_COLLECTION_STATUS_FULL);
            }
        }
#endif /* ENABLE_SDT_FAST_LOAD */
    }

    if(TRUE == CheckIfSDTIsToBeScheduled(self, sub_table))
    {
             if(STATUS_SET(sub_table->status,ST_UNAVAILABLE))
             {
                   SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteSDT"
                                                                   "Schedule Subtable with High priority <%d %d> ",
                                                                    sub_table->table_id_extension_1,
                                                                    sub_table->table_id_extension_2));
                   (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
             }
             else
             {
        SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteSDT",
                                                "Schedule Subtable <%d %d> with %d Priority",
                                                sub_table->table_id_extension_1,
                                                sub_table->table_id_extension_2,
                                                (*sub_table->class->GetPriority)(sub_table)));

        /* schedule for monitoring updates  */
        (void)(*self->acquisition_control->class->ScheduleSubTable)(
                                                        sub_table,
                                                        (*sub_table->class->GetPriority)(sub_table));
             }
#ifdef SDT_OPEN_FILTER_MONITORING
        SET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
#endif
    }

#ifdef SDT_OPEN_FILTER_MONITORING
    CheckAndCreateOpenFilter(self);
#endif
}

/*******************************************************************************
 *
 *  Function Name : CheckIfSDTIsToBeScheduled
 *  Description   : Will decided whether to schedule subtable or not based on
 *                  flags & acquisition states
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_sdt, scheduler...
 *  Returns       : Boolean
 *
 ******************************************************************************/
static BOOLEAN CheckIfSDTIsToBeScheduled(TABLE *self, SUB_TABLE *sub_table)
{
    BOOLEAN schedule_sdt = TRUE;

#ifdef ENABLE_SDT_FAST_LOAD
    /* Schedule the Subtables once the Fast SDT Acquisition is complete */
    if(f_fast_sdt_acqsition_state == SDTFL_ACQ_COMPLETED)
    {
        schedule_sdt = TRUE;
    }
    else
    {
        schedule_sdt = FALSE;
    }
#endif /* ENABLE_SDT_FAST_LOAD */

#ifdef SDT_OPEN_FILTER_MONITORING
    if(g_sdt_ofm_acquisition_state == SDTOFM_FTA_STARTED)
    {
#ifdef ENABLE_SDT_FAST_LOAD
        if(f_fast_sdt_acqsition_state != SDTFL_ACQ_COMPLETED)
        {
            schedule_sdt = FALSE;
        }
        else
#endif /* ENABLE_SDT_FAST_LOAD */
        {
            /*Subtable once scheduled has either timedout or is complete*/
            if((STATUS_SET(sub_table->status, ST_COMPLETE))
                || (STATUS_SET(sub_table->status, ST_UNAVAILABLE)))
            {
                /*Open filter will take care for updates*/
                schedule_sdt = FALSE;
            }
            else
            {
                schedule_sdt = TRUE;
            }
        }
    }
    else if(g_sdt_ofm_acquisition_state == SDTOFM_MONITORING_STARTED)
    {
        if(STATUS_SET(sub_table->status, ST_UNAVAILABLE))
        {
            schedule_sdt = TRUE;

            /* ReTry Mechanism in case subtable collection timeout happens while
            collecting updates */
            SDT_OFM_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "CheckIfSDTIsToBeScheduled",
                        " SDT collection timeout happen re-sheduling sub table with  Normal Priority"));
        }
        else if(STATUS_SET(sub_table->status, ST_SCHEDULED_FOR_ACQ))
        {
            schedule_sdt = TRUE;
        }
        else
        {
            schedule_sdt = FALSE;
        }
    }
    else
    {
        schedule_sdt = FALSE;
    }
#endif /* SDT_OPEN_FILTER_MONITORING */

    /*Just debug purpose*/
    if((schedule_sdt == TRUE) && (sub_table->type == EXTENSIONS_NONE))
    {
        SDT_OFM_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "CheckIfSDTIsToBeScheduled",
                    "Going to schedule Open filter / Global Subtable schedule at priority[%d]: sub_table: %u",
                    sub_table->priority,
                    sub_table));
    }

    return schedule_sdt;
}


#ifdef EITSC_FAST_LOAD
/*******************************************************************************
 *
 *  Function Name : UpdateSvcListOnSDTComplete
 *  Description   : Update the Service list maintained for EITSC_FAST_LOAD, for remoing
 *                  the services from the list which do not have EITSC_FLAG set in SDT
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
STATUS UpdateSvcListOnSDTComplete(SUB_TABLE *sub_table)
{
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    SERVICE_HEADER service_head;
    SDT_HEADER sdthead;
    SERVICE_REF serv_ref;
    SECTION *current_section;
    UBYTE *sec_data;

    current_section = (*sub_table->class->GetFirstSection)(sub_table);

    while((current_section != NULL) && (g_svc_count > 0))
    {
        sec_data = (*current_section->class->GetSectionData)(current_section);
        /*reinitialized bits_processed for every section*/
        bits_processed = 0;
        status = ExtractSdtHeader(sec_data, &bits_processed, &sdthead);

        if(status == OK)
        {
            status = NOT_AVAILABLE;
            while((bits_processed < sdthead.end_of_section) && (g_svc_count > 0))
            {
                ExtractServiceHeader(sec_data, &bits_processed, &service_head);

                if(service_head.eit_schedule_flag == FALSE)
                {
                    serv_ref.service_id = service_head.service_id;
                    serv_ref.transport_stream_id = sdthead.transport_stream_id;
                    serv_ref.original_network_id = sdthead.original_network_id;

                    SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateSvcListOnSDTComplete",
                                                "service removed from EITSC List <%d %d %d>",
                                                                        serv_ref.service_id,
                                                                serv_ref.transport_stream_id,
                                                                serv_ref.original_network_id));

                    status = RemoveFromSvcListHead(&serv_ref);
                }
                bits_processed = service_head.end_of_service;
            }
        }
        current_section = (*current_section->class->GetNextSection)(current_section);
    }

    return(status);

}
#endif /* EITSC_FAST_LOAD */

/*******************************************************************************
 *
 *  Function Name : PassSDTSections
 *  Description   : If we don't have the given SDT, we get the sections (coming
 *                  from SDT-actual).
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sdta_sub_table
 *  Changes       : table_sdt,
 *  Returns       : none.
 *
 ******************************************************************************/
static void PassSDTSections(TABLE *self, SUB_TABLE *sdta_sub_table)
{
    SUB_TABLE *sub_table = NULL;
    TID_EXTENSIONS st_extensions;

    if (STATUS_SET(sdta_sub_table->status, ST_COMPLETE))
    {
        /*CQ 993996*/
        LockTable(self, 0);
        (*sdta_sub_table->class->GetExtensions)(sdta_sub_table, &st_extensions);
        sub_table = GetSubTable(self, &st_extensions, GetCommonXconnectionNumber());


#ifdef HOME_NETWORK_SCAN
        /*if subtable with given ext doesnot exit, get free subtable and addsubtable to the list*/
        if(sub_table == NULL)
        {
            if((sub_table = (*free_sdt_sub_tables.Pop)(&free_sdt_sub_tables)) != NULL)
            {
                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                AddSubTable(self, sub_table);

#ifdef SDT_OPEN_FILTER_MONITORING
                SDTDbAddSubtable(sub_table);
#endif
            }
        }
#endif

        if (sub_table != NULL)
        {
            /*ULive00981427*/
            if(STATUS_SET(sub_table->status, ST_CONVERT_ACTUAL_TO_OTHERS) ||
                (!STATUS_SET(sub_table->status, ST_CONVERT_ACTUAL_TO_OTHERS) && (!STATUS_SET(sub_table->status, ST_COMPLETE))))
            {
                SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PassSDTSections","Copy SDTA to SDT Other"));

                /* free the previous sections from sdt-others */
                (*sub_table->class->FreeSections)(sub_table);

                /* reassign sections to this table */
                sub_table->section = sdta_sub_table->section;
                sub_table->version_number = sdta_sub_table->version_number;
                sub_table->section_count = sdta_sub_table->section_count;

                SET_STATUS(sub_table->status, ST_CONVERT_ACTUAL_TO_OTHERS);

                /* Clear list of sections in given table */
                sdta_sub_table->section = NULL;
            }
        }
        UnlockTable(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : NewNitSubTable
 *  Description   : Function called when a new NIT arrives. It check if the
 *                  acquisition of SDTs needs to be updated (NIT mode)
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void NewNitSubTable(TABLE *self)
{
    if(((TABLE_SDT *)self)->mode == NIT)
    {
        NITBATUpdateAction(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : NewBatSubTable
 *  Description   : Function called when a new BAT arrives. It check if the
 *                  acquisition of SDTs needs to be updated (BAT mode)
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void NewBatSubTable(TABLE *self)
{
    if(((TABLE_SDT *)self)->mode == BAT)
    {
        NITBATUpdateAction(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : NITBATUpdateAction
 *  Description   :
 *
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void NITBATUpdateAction(TABLE *self)
{
        ValidateSdtSubTables(self);

#ifdef ENABLE_SDT_FAST_LOAD

    f_notify_all_sdt_complete_flag = FALSE; /* Resetting the All SDT Complete Notification flag */

    SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NITBATUpdateAction","AddGlobalSubTablesSdt"));
        AddGlobalSubTablesSdt(self);
#endif

        AddSubTableSDTs(self);
    }

/*******************************************************************************
 *
 *  Function Name : ValidateSdtSubTables
 *  Description   : To be called on arrival of a NIT or BAT (deppending on the
 *                  SDT mode). It checks if the SDT table list has to be
 *                  updated.
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void ValidateSdtSubTables(TABLE *self)
{
    TRANSPORT_REF transport_ref;
    TID_EXTENSIONS st_extensions;
    SUB_TABLE *sub_table;
    SUB_TABLE *next_sub_table = NULL;
    XCONNECTION xconnection = GetCommonXconnectionNumber();

    sub_table = self->sub_table;

    while(sub_table != NULL)   /* validate sub-table list */
    {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

        transport_ref.transport_stream_id = st_extensions.table_id_extension_1;
        transport_ref.original_network_id = st_extensions.table_id_extension_2;

        if(ValidTransportRef(&transport_ref, ((TABLE_SDT *)self)->mode) == OK)
        {
            /* The safety of this functions depends critically on ValidTransportRef
               returning TRUE the first time that it is called; otherwise
               next_sub_table would remain uninitialised. */

            next_sub_table = (*sub_table->class->GetNextSubTable)(sub_table);

            /*Handle the scenario when new NIT received;
            Open filter subtable would not be found in NIT / BAT
            and eventually would be removed*/
            if((sub_table->type != EXTENSIONS_NONE) && (!transport_ref.valid))
            {
                /* remove from sub-table list */
                if((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
                {
                    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
                    FreeSubTableSDT(sub_table);

#ifdef SDT_OPEN_FILTER_MONITORING

                    /*Handle the scenario when Open filter is not yet craeted because one
                    subtable is still not complete. Now NIT update has arrived. This NIT
                    update has removed the subtable which was still not complete*/
                    CheckAndCreateOpenFilter(self);
#endif
                }
            }
        }
        sub_table = next_sub_table;
    }
}

/*******************************************************************************
 *
 *  Function Name : AddSubTableSDTs
 *  Description   : Request the acquisition of the SDT others. If the number
 *                  of TS references is still not available, it sends a message
 *                  to itself (DBM task) to try later.
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_sdt
 *  Returns       : none
 *
 ******************************************************************************/
static void AddSubTableSDTs(TABLE *self)
{
    STATUS status;
    TRANSPORT_REF transport_ref;
    TID_EXTENSIONS st_extensions;
    SUB_TABLE *sub_table;
    USHORT transport_cnt, cnt;
    XCONNECTION xconnection = GetCommonXconnectionNumber();

    status = NumberOfTransportReferences(&transport_cnt, ((TABLE_SDT *)self)->mode);
    if(status == OK)
    {
        for (cnt = 0; cnt < transport_cnt; cnt++)
        {
            if(GetTransportReference(cnt, &transport_ref, ((TABLE_SDT *)self)->mode) == OK)
            {
                st_extensions.table_id_extension_1 = transport_ref.transport_stream_id;
                st_extensions.table_id_extension_2 = transport_ref.original_network_id;
                st_extensions.sub_table_id_mask = EXTENSIONS_12;

                if(GetSubTable(self, &st_extensions, xconnection) == NULL)  /* sub-table does not exist */
                {
                    if((sub_table = (*free_sdt_sub_tables.Pop)(&free_sdt_sub_tables)) != NULL)
                    {
                        SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                        "AddSubTableSDTs", "<%d %d> sub_table %u",
                                        st_extensions.table_id_extension_1,
                                        st_extensions.table_id_extension_2,
                                        sub_table));

                        (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

                        AddSubTable(self, sub_table);

                        (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);

#ifdef  SDT_OPEN_FILTER_MONITORING

                        /* Setting the sub table version as INVALID; This can be irrespective of table state*/
                        (*((SUB_TABLE_SDT *)sub_table)->class->SetVersion)(sub_table,INVALID_SDT_VERSION);

                        SDTDbAddSubtable(sub_table);

                        if(g_sdt_ofm_acquisition_state == SDTOFM_FTA_NOT_STARTED)
                        {
                            SDTOFM_SetAcquisitionState(SDTOFM_FTA_STARTED);
                        }

#endif /* SDT_OPEN_FILTER_MONITORING */

                        if(TRUE ==CheckIfSDTIsToBeScheduled(self, sub_table))
                        {
                            /* CQ102630: [CORE] STB takes 30 seconds to diaplay a\v on first time bootup.
                            In earlier implementation sdt is scheduled at system priority and pmt is scheduled at high priority,
                            If there are more no.of ts references,until all sdts are collected pmt table is not scheduled,
                            so it is taking more time to display a/v.so sdt subtable priority is changed from system to high priority*/
                            (void)(*self->acquisition_control->class->ScheduleSubTable)(
                                                                        sub_table,
                                                                        (*sub_table->class->GetPriority)(sub_table));
                        }
                    }
                    else
                    {
                        SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                            "AddSubTableSDTs", "No free sdt subtable"));
                        break;  /* no free sdt sub-tables */
                    }
                }
            }
            else
            {
                break;  /* no more transport references */
            }
        }
    }
    else if(status == DB_TABLE_TIMEOUT)
    {
        SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "AddSubTableSDTs", "TABLE TIMEOUT"));

      InitialiseSdtOthers();
    }
}

#if 0
/*******************************************************************************
 *
 *  Function Name : GetSdtTableId
 *  Description   : Get table_id of given subtable. It is based on the current
 *                  transport stream id and the one in the subtable, not in
 *                  the proper table_id value inside the section. (SDT sections
 *                  could have been acquired in other transport stream).
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : None
 *  Returns       : UBYTE (table_id = SDT actual or others)
 *
 ******************************************************************************/
static UBYTE GetSdtTableId(TABLE *self, SUB_TABLE *sub_table)
{
  /* The parameter self is unused, but it is passed in to maintain
     a common signature for the GetTableId functions. */

    UBYTE table_id = TID_SDT_ACTUAL;
    TRANSPORT_REF transport_ref;
    TID_EXTENSIONS st_extensions;

    CurrentTransportReference(&transport_ref, (*sub_table->class->GetXconnection)(sub_table));

    if(transport_ref.valid)
    {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);
        if(transport_ref.transport_stream_id != st_extensions.table_id_extension_1)
        {
            table_id = TID_SDT_OTHER;
        }
        else if(transport_ref.original_network_id != st_extensions.table_id_extension_2)
        {
            table_id = TID_SDT_OTHER;
        }
    }
    return (table_id);
}

/*******************************************************************************
 *
 *  Function Name : GetSdtTimeout
 *  Description   : Get time out to be used to acquire the table, depending
 *                  on table_id (actual, others).
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : none.
 *  Returns       : USHORT (timeout)
 *
 ******************************************************************************/
static USHORT GetSdtTimeout(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
       a common signature for the GetTimeout functions. */

    USHORT timeout = AWD_SDT_ACTUAL_TIMEOUT;
    TRANSPORT_REF transport_ref;
    TID_EXTENSIONS st_extensions;

      timeout = GetTimeout(self,sub_table);
    CurrentTransportReference(&transport_ref, (*sub_table->class->GetXconnection)(sub_table));
    if(transport_ref.valid)
    {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);
        if(transport_ref.transport_stream_id != st_extensions.table_id_extension_1)
        {
           timeout = GetOtherTableTimeout(self,sub_table);
        }
        else if(transport_ref.original_network_id != st_extensions.table_id_extension_2)
        {
           timeout = GetOtherTableTimeout(self,sub_table);
        }
    }
    return (timeout);
}
#endif

/*******************************************************************************
 *
 *  Function Name : EnableSdtOthers
 *  Description   : Enable acquisition of SDT others
 *
 *  Parameters    : TABLE *self
 *  Changes       : self, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void EnableSdtOthers(TABLE *self)
{
    AddSubTableSDTs(self);  /* add sdt other sub-tables */
}

/*******************************************************************************
 *
 *  Function Name : GetTsRefStatus
 *  Description   : Check if TS reference is valid
 *  Parameters    : TABLE *self
 *
 *  Changes       : none
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN GetTsRefStatus(TABLE *self)
{
  return(((TABLE_SDT *)self)->current_ts_ref_valid);
}

/*******************************************************************************
 *
 *  Function Name : SetTsRefStatus
 *  Description   : Validate Transport reference.
 *  Parameters    : TABLE *self
 *                : BOOLEAN new_ts_status
 *
 *  Changes       : table_sdt
 *  Returns       : none
 *
 ******************************************************************************/
static void SetTsRefStatus(TABLE *self, BOOLEAN new_ts_status)
{
  ((TABLE_SDT *)self)->current_ts_ref_valid = new_ts_status;
}

/*******************************************************************************
 *
 *  Function Name : SdtMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *SdtOMatchTableId(USHORT table_id)
{
    if (table_id == TID_SDT_OTHER)
    {
        return((TABLE *)&table_sdt);
    }

    return(NULL);
}

#ifdef ENABLE_SDT_FAST_LOAD
/*******************************************************************************
 *
 *  Function Name : AddGlobalSubTablesSdt
 *  Description   : Request the acquisition of the SDT Others for all the Transport
 *                  References in BAT/NIT
 *  Parameters    : TABLE *self
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
static void AddGlobalSubTablesSdt(TABLE *self)
{
    TID_EXTENSIONS st_extensions;
    SUB_TABLE *sub_table;
    XCONNECTION xconnection = GetCommonXconnectionNumber();

    /* Add the Global Subtable and Schedule with HIGH Priority only on:
     * 1. On box-boot up
     * 2. On every Manual Tune
     */
    if(SDTFL_ACQ_NOT_STARTED == f_fast_sdt_acqsition_state )
    {
        st_extensions.table_id_extension_1 = 0;
        st_extensions.table_id_extension_2 = 0;
        st_extensions.sub_table_id_mask = EXTENSIONS_NONE;

        SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddGlobalSubTablesSdt ", "<%d %d> xconn %d",st_extensions.table_id_extension_1,st_extensions.table_id_extension_2,xconnection));

        if(GetSubTable(self, &st_extensions, xconnection) == NULL)  /* sub-table does not exist */
        {
            if((sub_table = (*free_sdt_sub_tables.Pop)(&free_sdt_sub_tables)) != NULL)
            {
                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

                /* Add the Global subtable and Schedule the same with High Priority */
                AddSubTable(self, sub_table);

                SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddGlobalSubTablesSdt","Schedule Global Sub Table at %s", DEBUG_SDT_GLOBAL_ST_PRIORITY ));

                /* When UpdateCommonTableXconnection is called, DBM deschedules &
                 * reschedules the table using the priority set in sub-table structure.
                 * So, along with scheduling the priority also must be set */
                (*sub_table->class->SetPriority)(sub_table,SDT_GLOBAL_SUB_TABLE_PRIORITY);
                (*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));

                SDTFL_SetAcquisitionState(SDTFL_ACQ_STARTED);
            }
         }
         else
         {
            SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddGlobalSubTablesSdt","Global Table Already Added?"));
         }

     }
     else
     {
         SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddGlobalSubTablesSdt","Global Subtable already Started "));
     }
}

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteSDTGlobal
 *  Description   : On Global subtable complete, deschedule and remove the
 *                  Global Subtable and schedule the SDT with normal priority
 *                  the entire SDT-Others has been acquired.
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : None
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteSDTGlobal(TABLE *self, SUB_TABLE *sub_table)
{
    TID_EXTENSIONS st_extensions = {0};
    XCONNECTION xconnection = GetCommonXconnectionNumber();

    SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteSDTGlobal","ext <%d %d> self->status %d time %ld",sub_table->table_id_extension_1,sub_table->table_id_extension_2,self->sub_table->status,OSTimeGet()));

    SDTFL_SetAcquisitionState(SDTFL_ACQ_COMPLETED);

    /* To remove the Global Table, the extension set is EXTENSIONS_123 and not NONE
     * as it may remove the last subtable acquired
     */
    st_extensions.table_id_extension_1 = 0;
    st_extensions.table_id_extension_2 = 0;
    st_extensions.sub_table_id_mask = EXTENSIONS_12;

    if((sub_table = RemoveSubTable(self, &st_extensions, xconnection))!= NULL)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        (*sub_table->class->FreeSections)(sub_table);
        (*free_sdt_sub_tables.Push)(&free_sdt_sub_tables, sub_table);
    }

    /* Below code notify ALL SDT COLLECTION status as PARTIAL in case time out occur
    *  prior to ALL SDT collection.
    */
    if(f_notify_all_sdt_complete_flag == FALSE)
    {
        PostAllSdtCollectionStatusEvToApp(SDT_COLLECTION_STATUS_PARTIAL);
    }

#ifdef SDT_OPEN_FILTER_MONITORING
    if(OK == CreateAndScheduleOpenFilterForMonitoring(self, SYSTEM_PRIORITY))
    {
        SDT_OFM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SubTableCompleteSDTGlobal"," Open Filter Created for Monitoring"));
    }
#else
    /* Schedule the SDT subtables (TS based) with Normal Priority */
    ScheduleSDTSubTables(self,xconnection);
#endif /* SDT_OPEN_FILTER_MONITORING */
}


/*******************************************************************************
 *
 *  Function Name : SDTFL_SetAcquisitionState
 *  Description   : Set the Fast SDT acuisition state to global variable
 *  Parameters    : SDTFL_ACQUISITION_STATE state
 *  Returns       : None
 *
 ******************************************************************************/
void SDTFL_SetAcquisitionState(SDTFL_ACQUISITION_STATE state)
{
    f_fast_sdt_acqsition_state = state;

    SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SDTFL_SetAcquisitionState","acquisition state %d",state));

}

/*******************************************************************************
 *
 *  Function Name : SDTFL_HandleBasedOnStepScanState
 *  Description   : Enabling/Disabling the Step Scan based on SDT Fast Load State
 *  Parameters    : BOOLEAN step_scan_state
 *  Returns       : None
 *
 ******************************************************************************/
void SDTFL_HandleBasedOnStepScanState(BOOLEAN step_scan_state)
{
    if((TRUE == step_scan_state ) && (SDTFL_ACQ_STARTED == f_fast_sdt_acqsition_state ))
    {
        SDTFL_SetAcquisitionState(SDTFL_ACQ_STOPPED);
    }

    /* Start SDT Loading if previously stopped due to StepScan */
    if((FALSE == step_scan_state) && ( SDTFL_ACQ_STOPPED == f_fast_sdt_acqsition_state))
    {
        SDTFL_SetAcquisitionState(SDTFL_ACQ_STARTED);
    }
}

/*******************************************************************************
 *
 *  Function Name : ScheduleSDTSubTables
 *  Description   : Schedules the SDT subtables in Normal Mode
 *  Parameters    : TABLE and xconnection
 *  Changes       : None
 *  Returns       : None.
 *
 ******************************************************************************/
static void ScheduleSDTSubTables(TABLE *self,XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

    if((GetCommonXconnectionNumber() == xconnection) && (self->sub_table != NULL))
    {
        sub_table = (*self->class->GetFirstSubTable)(self, xconnection);

        /* Schedule SDT Subtables with NORMAL Priority */
        while (sub_table != NULL)
        {
            SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ScheduleSDTSubTables",
                                        "Schedule SDT Subtable <%d %d> with Priority %d",
                                        sub_table->table_id_extension_1,
                                        sub_table->table_id_extension_2,
                                        (*sub_table->class->GetPriority)(sub_table)));

            (void)(*table_sdt.acquisition_control->class->ScheduleSubTable)(sub_table,
                                            (*sub_table->class->GetPriority)(sub_table));

            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
}

 /*******************************************************************************
*
*  Function Name :  PostAllSdtCollectionStatusEvToApp
*  Description   :  It posts All SDT Collection status to application.
*
*  Parameters    :  SDT_COLLECTION_STATUS
*  Returns       :  None.
*
******************************************************************************/
void PostAllSdtCollectionStatusEvToApp(SDT_COLLECTION_STATUS sdt_collection_status)
{
    PL_ALL_SDT_COLLECTION_STATUS all_sdt;

    all_sdt.status = sdt_collection_status;

    if(sdt_collection_status == SDT_COLLECTION_STATUS_FULL)
    {
        f_notify_all_sdt_complete_flag = TRUE;

        SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "PostAllSdtCollectionStatusEvToApp",
                "Notify App with All SDT collection status: FULL"));
    }
    else
    {
        SDT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "PostAllSdtCollectionStatusEvToApp",
                "Notify App with All SDT collection status: PARTIAL"));
    }

    (void)OSQEasyPostDlyLoop(&all_sdt,
                     sizeof(PL_ALL_SDT_COLLECTION_STATUS),
                     GetDestinationAppQueue(),
                     DBM_TASK,
                     DESTINATION_TASK,
                     EV_ALL_SDT_COLLECTION_STATUS,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);
}

#endif /* ENABLE_SDT_FAST_LOAD */

/* CQ:868826 */

#ifdef TRUST_EITSC_FLAG_FROM_SDT
/*******************************************************************************
 *
 *  Function Name : UpdateSvcListAndEitscFlag
 *  Description   : Updates ServiceList or EITSCFalags based on the Macro selected
 *  Parameters    : Sub table and Table type
 *  Changes       : None
 *  Returns       : None.
 *
 ******************************************************************************/
void UpdateSvcListAndEitscFlag(SUB_TABLE *sub_table, TABLE_TYPE table_type)
{
#ifndef ENABLE_MHSI_SUPPORT
    TRANSPORT_REF transport_ref = {0};
#endif

#ifdef EITSC_FAST_LOAD
    UpdateSvcListOnSDTComplete(sub_table);
#endif /* EITSC_FAST_LOAD */
#ifndef ENABLE_MHSI_SUPPORT
    if (DBMAN_IsStepScanSearching() == FALSE)
    {
        transport_ref.transport_stream_id = sub_table->table_id_extension_1;
        transport_ref.original_network_id = sub_table->table_id_extension_2;

        EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateSvcListAndEitscFlag", "svc <%d %d> and Table type is %d",
                transport_ref.transport_stream_id, transport_ref.original_network_id, table_type));
        UpdateEitSCFlagOnSDTComplete(&transport_ref, table_type);
    }
#endif /* ENABLE_MHSI_SUPPORT */
}
#endif


/*******************************************************************************
 *
 *  Function Name : DescheduleTable
 *  Description   : Dechedule the subtables of given table which have
 *                  been acquired in "xconnection"if acquisition state
 *                  is first time acquisition.if acquisition state is
 *                  monitoring then it will deschedule subtable(s) which
 *                  is/are already scheduled.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void DescheduleTableSDT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

    sub_table = self->sub_table;

#ifdef SDT_OPEN_FILTER_MONITORING
    if(g_sdt_ofm_acquisition_state == SDTOFM_MONITORING_STARTED)
    {
        while(sub_table != NULL)
        {
            if(STATUS_SET(sub_table->status, ST_SCHEDULED_FOR_ACQ))
            {
                if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
                {
                    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
                    /*We are not resetting this flag because we intend to schedule the same subtables
                    again when ScheduleTableSDT is called*/
                }
            }
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
    else
#endif /* SDT_OPEN_FILTER_MONITORING */
    {
#ifdef ENABLE_SDT_FAST_LOAD
        if(f_fast_sdt_acqsition_state == SDTFL_ACQ_STARTED)
        {
            while(sub_table != NULL)
            {
                if (((*sub_table->class->GetXconnection)(sub_table) == xconnection)
                     && (sub_table->type == EXTENSIONS_NONE))
                {
                    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
                    break;
                }
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
        }
        else
#endif /* EITSC_FAST_LOAD */
        {
            DescheduleTable(self, xconnection);
        }

    }
}

/*******************************************************************************
 *
 *  Function Name : SDTScheduleTable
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
void SDTScheduleTable(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TRANSPORT_REF transport_ref;

    (void)CurrentTransportReference(&transport_ref, xconnection);

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if(ActionStopSIAcquire(self,&transport_ref) != OK)
        {
            SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
        else
        {
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }

#ifdef ENABLE_SDT_FAST_LOAD

        if ((SDTFL_ACQ_STARTED == f_fast_sdt_acqsition_state)
            && (EXTENSIONS_NONE == sub_table->type)
            && ((*sub_table->class->GetXconnection)(sub_table) == xconnection))
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(
                                                            sub_table,
                            (*sub_table->class->GetPriority)(sub_table));
        }
        else if ((SDTFL_ACQ_COMPLETED == f_fast_sdt_acqsition_state) && (((*sub_table->class->GetXconnection)(sub_table) == xconnection)))
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(
                                                                sub_table,
                    (*sub_table->class->GetPriority)(sub_table));

        }
#else
        if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(
                                                                sub_table,
                    (*sub_table->class->GetPriority)(sub_table));
        }

#endif

        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : ScheduleTableSDT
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
void ScheduleTableSDT(TABLE *self, XCONNECTION xconnection)
{
#ifdef SDT_OPEN_FILTER_MONITORING
    if(SDTOFM_MONITORING_STARTED == g_sdt_ofm_acquisition_state)
    {
        SDTScheduleOpenFilterMonitoring(self, xconnection);
    }
    else
#endif /* #ifdef SDT_OPEN_FILTER_MONITORING */
    {
        SDTScheduleTable(self, xconnection);
    }
}

/*******************************************************************************
 *
 *  Function Name : GetSdtTimeout
 *  Description   : Table timeout value to be used for SDT is defined here.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : none
 *  Returns       : USHORT (timeout)
 *
 ******************************************************************************/
static USHORT GetSdtTimeout(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter sub_table is unused, but it is passed in to maintain
       a common signature for the GetTimeout functions. */
    TABLE_TYPE  table_type;
    USHORT timeout;

    table_type = self->type;
    if((table_type < (TABLE_TYPE)0) || (table_type >= TOTAL_NUMBER_OF_TABLE_TYPES))
    {
        timeout = AWD_INVALID_TIMEOUT;
    }
    else
    {
#ifdef SDT_OPEN_FILTER_MONITORING
        if ((EXTENSIONS_NONE == sub_table->type)
            && (SDTOFM_MONITORING_STARTED == g_sdt_ofm_acquisition_state))
        {
            timeout = 0;
        }
        else
#endif /* SDT_OPEN_FILTER_MONITORING */
        {
            timeout = GetTimeout(self,sub_table);
        }
    }

    return(timeout);
}

/*******************************************************************************
 *
 *  Function Name : BumpUpSDT
 *  Description   : This function Bumps up the SDT-O subtable scheduling priorities.
 *
 *  Parameters    : TABLE *self
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void BumpUpSDT(TABLE *self)
{
    SUB_TABLE *sub_table;

    sub_table = self->sub_table;

#ifdef ENABLE_SDT_FAST_LOAD
    if(f_fast_sdt_acqsition_state == SDTFL_ACQ_COMPLETED)
#endif /* EITSC_FAST_LOAD */
    {
        while(sub_table != NULL)
        {
            (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
}



#if defined (SDT_OPEN_FILTER_MONITORING) || defined (ENABLE_SDT_FAST_LOAD)
/*******************************************************************************
 *
 *  Function Name : CheckForAllSubTableComplete
 *  Description   : This function will check whether ST_COMPLETE/ST_UNAVAILBALE
 *                  come for all the sub tables of SDT.
 *
 *
 *  Parameters    : TABLE *self, ST_COLLECTION_CHECK_TYPE collection_check_type
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN CheckForAllSubTableComplete(TABLE *self, ST_COLLECTION_CHECK_TYPE collection_check_type)
{
    SUB_TABLE *sdt_sub_table = NULL, *sdta_subtable = NULL;
    BOOLEAN    status = FALSE;
    XCONNECTION xconn = GetCommonXconnectionNumber();

    /* Check if sections for all the SDT-Other Subtables are  acquired */
    sdt_sub_table = (*self->class->GetFirstSubTable)(self,xconn);
    sdta_subtable = table_sdta.class->GetFirstSubTable((TABLE *)&table_sdta, GetCommonXconnectionNumber());

    while (sdt_sub_table != NULL)
    {
        if(collection_check_type == ST_COLLECTION_CHECK_TYPE_COMPLETE_OR_TIMEDOUT)
        {
            if(!((STATUS_SET(sdt_sub_table->status, ST_COMPLETE))
                || (STATUS_SET(sdt_sub_table->status, ST_UNAVAILABLE))))
            {
                /* Ignore the Global extension and the SDTA TS Ref */
                if((sdt_sub_table->table_id_extension_1 != 0)
                    && ((sdta_subtable != NULL)
                    && ((sdta_subtable->table_id_extension_1 != sdt_sub_table->table_id_extension_1)
                    || (sdta_subtable->table_id_extension_2 != sdt_sub_table->table_id_extension_2))))
                {
                    break;
                }
            }
        }
        else
        {
            if(!(STATUS_SET(sdt_sub_table->status, ST_COMPLETE)))
            {
                /* Ignore the Global extension and the SDTA TS Ref */
                if((sdt_sub_table->table_id_extension_1 != 0)
                    && ((sdta_subtable != NULL)
                    && ((sdta_subtable->table_id_extension_1 != sdt_sub_table->table_id_extension_1)
                    || (sdta_subtable->table_id_extension_2 != sdt_sub_table->table_id_extension_2))))
                {
                    break;
                }
            }
        }
        sdt_sub_table = (*sdt_sub_table->class->GetNextSubTable)(sdt_sub_table);
    }

    /* All SDT-Other Subtables are complete */
    if(sdt_sub_table == NULL)
    {
        status = TRUE;
    }
    else
    {
        status = FALSE;
    }
    return status;
 }
#endif /* #if defined (SDT_OPEN_FILTER_MONITORING) || defined (ENABLE_SDT_FAST_LOAD) */

#ifdef SDT_OPEN_FILTER_MONITORING
/*******************************************************************************
 *
 *  Function Name : SDTScheduleOpenFilterMonitoring
 *  Description   : Schedule the open filter for monitoring.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void SDTScheduleOpenFilterMonitoring(TABLE *self, XCONNECTION xconnection)
{

    SUB_TABLE *sub_table = NULL;
    TRANSPORT_REF transport_ref;

    (void)CurrentTransportReference(&transport_ref, xconnection);

    sub_table = self->sub_table;

    /* Schedule the subtables with ST_SCHEDULED_FOR_ACQ flag set which were under collection mode previously*/
    while(sub_table != NULL)
    {
        if(ActionStopSIAcquire(self,&transport_ref) != OK)
        {
            SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
        else
        {
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }

        if((TRUE == CheckIfSDTIsToBeScheduled(self, sub_table))
            &&((*sub_table->class->GetXconnection)(sub_table) == xconnection))
        {
            (*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));

        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}
/*******************************************************************************
 *
 *  Function Name : CheckAndCreateOpenFilter
 *  Description   : This function will check for the ST_COMPLETE over for all the
 *                  sdt subtables ignoring sdta & open filter subtable and after
 *                  checking will create open filter.
 *
 *  Parameters    : TABLE *self
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void CheckAndCreateOpenFilter(TABLE *self)
{
    if(g_sdt_ofm_acquisition_state == SDTOFM_FTA_STARTED)
    {
        if(TRUE == CheckForAllSubTableComplete(self, ST_COLLECTION_CHECK_TYPE_COMPLETE_OR_TIMEDOUT))
        {
            if(OK == CreateAndScheduleOpenFilterForMonitoring(self, SYSTEM_PRIORITY))
            {
               SDT_OFM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CheckAndCreateOpenFilter"," Open Filter Created"));
            }
            else
            {
               SDT_OFM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CheckAndCreateOpenFilter"," Unable to create open filter"));
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : SDTDbAddSubtable
 *  Description   : This function adds the sub table entry in database.
 *  Parameters    : sub_table
 *  Returns       : None
 *
 ******************************************************************************/
static void SDTDbAddSubtable(SUB_TABLE *sub_table)
{
    /*Note! The fucntion should be called only after setting the subtable extension*/
    TS_REF          ts_ref;
    TID_EXTENSIONS tid_extensions;

    GetExtensions(sub_table, &tid_extensions);

    /* Remove sub table from ts database */
    ts_ref.ts_id = tid_extensions.table_id_extension_1;
    ts_ref.nw_id = tid_extensions.table_id_extension_2;

    (*(table_sdt.sdt_ts_clnt_db)->AddItem)(table_sdt.sdt_ts_clnt_db, (const TS_REF *)&ts_ref, sub_table);
}

/*DONE*/
/*******************************************************************************
 *
 *  Function Name : SDTOFM_SetAcquisitionState
 *  Description   : Set the SDT Open Filter moniotoring acquisition state
 *  Parameters    : SDT_TABLE_ACQUISITION_STATE state
 *  Returns       : None
 *
 ******************************************************************************/
void SDTOFM_SetAcquisitionState(SDTOFM_ACQUISITION_STATE state)
{
    g_sdt_ofm_acquisition_state = state;

    SDT_OFM_DBG((
            CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "SDTOFM_SetAcquisitionState",
            "acquisition state %d",
            g_sdt_ofm_acquisition_state));

}

/*******************************************************************************
 *
 *  Function Name : CreateAndScheduleOpenFilterForMonitoring
 *  Description   : Create an open filter for monitoring SubTable updates.
 *  Parameters    : Table, priority and Xconnection
 *  Changes       : None
 *  Returns       : STATUS.
 *
 ******************************************************************************/
static STATUS CreateAndScheduleOpenFilterForMonitoring(TABLE *self, UBYTE priority)
{
    TID_EXTENSIONS st_extensions = {0};
    SUB_TABLE *sub_table = NULL;
    STATUS status = NOT_OK;

    /* Create an open filter for collecting updates */
    st_extensions.table_id_extension_1 = 0;
    st_extensions.table_id_extension_2 = 0;
    st_extensions.sub_table_id_mask = EXTENSIONS_NONE;

    sub_table = GetFreeSubTable(self);

    if(sub_table != NULL)
    {
        (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

        AddSubTable(self, sub_table);

        SDTOFM_SetAcquisitionState(SDTOFM_MONITORING_STARTED);
        SET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);

        (*self->acquisition_control->class->ScheduleSubTable)(sub_table, priority);

        status = OK;
    }

    return (status);
}

#endif /* SDT_OPEN_FILTER_MONITORING */

