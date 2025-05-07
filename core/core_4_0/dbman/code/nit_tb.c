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
*  Task/Module Name    :  DBManager: Network Information Table
*  File Name           :  nit_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  NIT initialisation and methods.
*                         NIT is acquired in only one xconnection (normally
*                         live-viewing) because it has to be the same table
*                         in every transport streams of the network.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.20  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:24  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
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
#include "apievent.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "svmevent.h"
#include "coretask.h"
#include "ca_core.h"
#include "coredbg.h"
#include "sienq.h"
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
#include "freelist.h"
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
#include "bat_tb.h"
#endif
#include "nit_tb.h"
#include "nit_st.h"
#include "si_nq.h"
#include "null_cons_desc.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
#include "client_cfg.h"


#ifdef CORE_CONFIG_MAX_NUM_NETWORK_IDS
#define MAX_NUM_NETWORK_IDS CORE_CONFIG_MAX_NUM_NETWORK_IDS
#else
#define MAX_NUM_NETWORK_IDS (2)
#endif /* CORE_CONFIG_MAX_NUM_NETWORK_IDS */

#define SECTION_TABLE_ID_FIELD      (0)
#define SECTION_NETWORK_ID_FIELD    (3)
#define WAIT_TICKS  1
#define FOREVER     0
#define RESERVED_NETWORK_ID         (0x00)  /* According to ETSI TR 101 162 */

#if !defined(CORE_NIT_MONITORING_PRIORITY)
/* CQ1294680 : [StarTV] While Satellite migration, NIT and BAT processing should be given high priority
 *             to detect and reflect the changes in service line-up, hence take it from configuration file.
 *             If it is not defined, keep it as NORMAL_PRIORITY
 */
#define CORE_NIT_MONITORING_PRIORITY NORMAL_PRIORITY
#endif

extern STATUS GetNITLinkageDescriptor(USHORT network_id,
                               UBYTE        linkage_type,
                               UBYTE*       private_data_buffer,
                               USHORT*      private_data_len,
                               SERVICE_REF* linkage_service);

extern STATUS CLIENT_GetLinkageTypePerFeature(_in_ TABLE_TYPE_LINKAGE_DESC table_type,
                                                              _in_ LINKAGE_DESC_DATA linkage_data, 
                                                              _out_ UBYTE *linkage_type);

static USHORT f_api_set_network_id[MAX_NUM_NETWORK_IDS];   /* default value for reserved network_id */
static USHORT f_total_num_network_ids = 0;

#ifdef NORTH_AMERICAN_CABLE
static BOOLEAN f_nit_found = FALSE;
#endif /* NORTH_AMERICAN_CABLE */

static BOOLEAN f_notify_home_ts = FALSE;

#ifdef POWER_MGR_SUPPORT
BOOLEAN resend_nit_notification = FALSE;
#endif /* POWER_MGR_SUPPORT */

static void NewTransportStreamNIT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteNIT(TABLE *self, SUB_TABLE *sub_table);
static STATUS SetNetworkId(TABLE *self, USHORT network_id);
static STATUS IsNetworkIdSet(TABLE *self);

static TABLE *NitMatchTableId(USHORT table_id);
static void BumpUpNIT(TABLE *self);
static STATUS CheckNitSchedulingNeeded(TABLE *self, TRANSPORT_REF *transport_ref);


#ifdef HOME_NETWORK_SCAN
static SUB_TABLE* FindNitActualSubtable(TABLE *self);
#endif

void ScheduleTableNIT(TABLE *self, XCONNECTION xconnection);

/* network information table class object instantiation */
const TABLE_CLASS_NIT class_nit =
{
    InitialiseTable,
    ScheduleTableNIT,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamNIT,
    SubTableCompleteNIT,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    NitMatchTableId,
    SetNetworkId,
    IsNetworkIdSet,
    BumpUpNIT
};

/* network information table instantiation */
TABLE_NIT table_nit =
{
    &class_nit,
    NIT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL,
    FALSE,              /* negative filtering */
    0
};

/*******************************************************************************
 *
 *  Function Name   :   CheckNitSchedulingNeeded
 *  Description     :   If the change is in the NIT, reschedule the NIT.
 *
 *  Parameters      :   TABLE *self, TRANSPORT_REF *transport_ref
 *  Changes         :   table_nit.
 *  Returns         :   Status.
 *
 ******************************************************************************/
static STATUS CheckNitSchedulingNeeded(TABLE *self, TRANSPORT_REF *transport_ref)
{
    STATUS status = NOT_OK;
    TRANSPORT_REF def_hop = {0};
    USHORT network_id = 0;
    UBYTE         buffer[HOPPING_TRANSPONDER_NIT_LINKAGE_DESC_LENGTH] = {0};
    USHORT      length = HOPPING_TRANSPONDER_NIT_LINKAGE_DESC_LENGTH;
    UBYTE hopping_tansponder_linkage = 0;
    SERVICE_REF service_ref = {0, 0, 0};
    TABLE_TYPE_LINKAGE_DESC table_type = TABLE_TYPE_NIT;

    status = CLIENT_GetLinkageTypePerFeature(table_type, LINKAGE_DESC_DATA_HOPPING_TRANSPONDER, &hopping_tansponder_linkage);

    if (status == OK)
    {
        network_id = ExtractNetworkIdFromNitTable();
        
        status = GetNITLinkageDescriptor(network_id, hopping_tansponder_linkage, buffer, &length, &service_ref);
        if(status == OK)
        {
            def_hop.transport_stream_id = buffer[0];
            if (def_hop.transport_stream_id == transport_ref->transport_stream_id)
            {
                status = NOT_OK;
            }
            else
            {
                status = ActionStopSIAcquire(self, transport_ref);
            }
        }
        else
        {
            status = ActionStopSIAcquire(self, transport_ref);
        }
    }
    else
    {
        status = ActionStopSIAcquire(self, transport_ref);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ScheduleTableNIT
 *  Description   : Schedule the NIT subtables
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
void ScheduleTableNIT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TRANSPORT_REF transport_ref;

    (void)CurrentTransportReference(&transport_ref, xconnection);

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if(CheckNitSchedulingNeeded(self,&transport_ref) != OK)
        {
            SET_STATUS(self->sub_table->status, ST_NO_SI_ACQUIRE);

        }
        else
        {
            RESET_STATUS(self->sub_table->status, ST_NO_SI_ACQUIRE);
        }

        if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)

        {
        /* CQ891749: Don't schedule the NIT for monitoring in case of disaster recovery */
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
            if((!(STATUS_SET(sub_table->status,ST_COMPLETE))) || (STATUS_SET(sub_table->status,ST_COMPLETE) && (1 != ExtractNetworkIdFromNitTable())))
#endif
            {
                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
            }
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamNIT
 *  Description   : If the change is in the TS used to keep the NIT updated
 *                  and the network is unknown, reschedule the NIT.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_nit.
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamNIT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    PL_HOME_TS_MONITORING_STATUS payload;
#ifdef HOME_NETWORK_SCAN
    USHORT itr = 0;
    BOOLEAN network_id_match = FALSE;
#endif /*HOME_NETWORK_SCAN*/

    if((GetCommonXconnectionNumber() == xconnection) && (self->sub_table != NULL))
    {
        sub_table = self->sub_table;
        if(CheckNitSchedulingNeeded(self,transport_ref) != OK)
        {
            while (sub_table != NULL)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }

            payload.home_ts_tune_status = HOME_TS_MONITORING_STOPPED;

            (void)OSQEasyPost(&payload, sizeof(PL_HOME_TS_MONITORING_STATUS),
                          APP_EV_QUEUE,
                          OSGetTaskID(),
                          APP_TASK,
                          EV_HOME_TS_MONITORING_STATUS);

            f_notify_home_ts = FALSE;
            return;
        }
        else
        {
            while (sub_table != NULL)
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
            /*Next time when nit comes we would be notifying application of
                SI monitoring started or stopped
            */
            f_notify_home_ts = TRUE;
        }
    }

    /* Check if the xconnection with new TS is being used to keep this table */
    if (GetCommonXconnectionNumber() == xconnection)
    {
        /* If nit actual tid extension is unknown -> unknown network */
        if (!transport_ref->valid)
        {
#ifdef HOME_NETWORK_SCAN
            if(TRUE == DBMAN_IsStepScanSearching())
            {
                /*This function will skip the NIT supplimentary table*/

                sub_table = FindNitActualSubtable(self);

                /* Once the NIT acquired, Schedule the same for version monitoring,
                 * so when the scanning is completed, CORE will have vali NIT
                 */
                 /*CQ984251*/
                for(itr = 0; itr < f_total_num_network_ids; itr++)
                {
                    if(table_nit.actual_network_id == f_api_set_network_id[itr])
                    {
                        network_id_match = TRUE;
                        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
                        break;
                    }
                }

                if(network_id_match == FALSE)
                {
                    while((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
                    {
                        (*sub_table->class->FreeSections)(sub_table);
                        (*free_nit_sub_tables.Push)(&free_nit_sub_tables, sub_table);
                        /* we can now use this free sub_table */
                    }

                    /* there is no sub_table instance for this X-Connection
                     * so we must Pop one from the free list stack
                     */
                    sub_table = (*free_nit_sub_tables.Pop)(&free_nit_sub_tables);

                    if (sub_table != NULL)
                    {
                        (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                        AddSubTable(self, sub_table);
                        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
                    }
                }
            }
            else
#endif
            {
                while((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
                {
                    (*sub_table->class->FreeSections)(sub_table);
                    (*free_nit_sub_tables.Push)(&free_nit_sub_tables, sub_table);
                    /* we can now use this free sub_table */
                }

                /* there is no sub_table instance for this X-Connection
                so we must Pop one from the free list stack */
                sub_table = (*free_nit_sub_tables.Pop)(&free_nit_sub_tables);

                if (sub_table != NULL)
                {
                    (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                    AddSubTable(self, sub_table);
                    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
                }
            }
        }
    }
    f_notify_home_ts = TRUE;
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteNIT
 *  Description   : If new version of NIT, notifies application, service
 *                  monitor and SDT.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_nit
 *  Returns       :
 *
 ******************************************************************************/
static void SubTableCompleteNIT(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
       a common signature for the subTableComplete functions. */
    USHORT network_id = 0;
    SECTION *section = NULL;
    USHORT table_id = 0;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    BOOLEAN nit_present = FALSE;
    PL_HOME_TS_MONITORING_STATUS payload;
    PL_SUB_TABLE_INFO pl_nit_info = {0};
    BOOLEAN st_unavailable = FALSE;
#ifndef ENABLE_SARFT_SUPPORT
    UBYTE itr = 0;
#endif /* ENABLE_SARFT_SUPPORT */
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
    BOOLEAN     do_monitor_nit = TRUE;
#endif

    st_unavailable = (*sub_table->class->Status)(sub_table, ST_UNAVAILABLE);
   /*Below condition check is improved(similar to BAT) because in the previous case even if subtable
     is in ST_EMPTY/ST_UPDATING state then also it will pass the condition check to enter subtablecomplete
     which is not proper Instead it should pass the condition whenever all the NIT sections are acquired
     successfully and SUBTABLE STATE is set to ST_COMPLETE */
    if((((*sub_table->class->Status)(sub_table, ST_NEW_VERSION)) ||
    (DBMAN_IsStepScanSearching() == TRUE)) && (*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
        /* Notify service monitor and application */
        section = (*sub_table->class->GetFirstSection)(sub_table);

        if(section != NULL)
        {
            table_id = (*((UBYTE *)(section + 1) + SECTION_TABLE_ID_FIELD));
            network_id = (((*((UBYTE *)(section + 1) + SECTION_NETWORK_ID_FIELD + 1)) + ((*((UBYTE *)(section + 1) + (SECTION_NETWORK_ID_FIELD))) * 256)));
        }

        if (table_id == TID_NIT_ACTUAL)
        {
            st_extensions.table_id_extension_1 = network_id;
            st_extensions.sub_table_id_mask    = EXTENSIONS_1;
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

/* Incase of SARFT, EPGE will not register network id's. */
#ifdef ENABLE_SARFT_SUPPORT
            table_nit.actual_network_id = network_id;
            nit_present = TRUE;
            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteNIT","Don't store the Registered network_id in table_nit for SARFT.."));
#else
            /* if we are doing all that SetNetworkID stuff */
            /*CQ984251: Support for multiple network IDs set by engine*/
            if(f_total_num_network_ids > 0)
            {
                for(itr = 0; itr < f_total_num_network_ids; itr++)
                {
                    if(network_id == f_api_set_network_id[itr])
                    {
                        table_nit.actual_network_id = network_id;
/* Stop BAT & NIT monitoring for DishTV whose networkd is 1 in case of disaster recovery */
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
                        if (network_id == 1)
                        {
                            do_monitor_nit = FALSE;
                            (*table_bat.class->StopBATMonitoring)((TABLE *)&table_bat);
                        }
#endif
                        nit_present = TRUE;
                        break;
                    }
                }
            }
            else
            {
                /* Network ID not overriden */
                if (table_nit.actual_network_id == RESERVED_NETWORK_ID)
                {
                    table_nit.actual_network_id = network_id;
                }
                nit_present = TRUE;
            }
#endif /* ENABLE_SARFT_SUPPORT */
        }
        else
        {
            /* NIT other */
            nit_present = TRUE;
        }

        if (nit_present == TRUE)
        {
            if((((SUB_TABLE_NIT*)sub_table)->valid_nit_signature == TRUE) && (DBMAN_IsStepScanSearching() == FALSE))
            {
                /* Don't update SDT, if NIT signature fails */
                (*table_sdt.class->NewNit)((TABLE *)&table_sdt);
            }
            NewNit(network_id, table_id);
        }
        else
        {
            /*
             * NIT did not time out but was not of the
             * appropriate network id then lets pretend it timed out and pass
             * it to the service monitor.
             */
            st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
            OSQEasyPostDlyLoop(NULL, 0, SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_NEW_NIT_TIMEOUT, WAIT_TICKS, FOREVER);
        }
    }
    else if((DBMAN_IsStepScanSearching() == TRUE) || (st_unavailable == TRUE))
    {
        /* if NIT acquisition has timed out then inform Service Monitor */
        OSQEasyPostDlyLoop(NULL, 0, SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_NEW_NIT_TIMEOUT, WAIT_TICKS, FOREVER);
    }

    if(DBMAN_IsStepScanSearching() == FALSE)
    {
        /*CQ01254096 : Post NIT timeout to engine only on first acquisition and not on monitoring*/
        if((st_unavailable == TRUE) && !(STATUS_SET(sub_table->status,ST_COMPLETE)))
        {
            /* notify app, NIT is timed out */
            pl_nit_info.type = NIT;
			pl_nit_info.event_info.nit_timeout_info.frontend_delivery_tag = GetNULLConsumerDescriptorTag();
 		    pl_nit_info.event_info.nit_timeout_info.ip_delivery_stream_type = 0;

            (void)OSQEasyPost((void*)&pl_nit_info, sizeof(PL_SUB_TABLE_INFO), APP_EV_QUEUE, DBM_TASK, APP_TASK, EV_SUB_TABLE_TIMED_OUT);
        }

        /* Schedule with NORMAL_PRIORITY if the signature fails */
        if ((*sub_table->class->Status)(sub_table, ST_COMPLETE))
        {
            if(TRUE==f_notify_home_ts)
            {
                section = (*sub_table->class->GetFirstSection)(sub_table);

                if(section != NULL)
                {
                    table_id = (*((UBYTE *)(section + 1) + SECTION_TABLE_ID_FIELD));
                }

                if (table_id == TID_NIT_ACTUAL)
                {
                    payload.home_ts_tune_status = HOME_TS_MONITORING_STARTED;
                    f_notify_home_ts = FALSE;
                    (void)OSQEasyPost(&payload, sizeof(PL_HOME_TS_MONITORING_STATUS),
                              APP_EV_QUEUE,
                              OSGetTaskID(),
                              APP_TASK,
                              EV_HOME_TS_MONITORING_STATUS);
                }
            }
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
            if (do_monitor_nit == TRUE)
#endif
            {
                (*self->acquisition_control->class->ScheduleSubTable)(sub_table, CORE_NIT_MONITORING_PRIORITY);
            }

        }
        else
        {
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
            if (do_monitor_nit == TRUE)
#endif
            {
                (*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
            }

        }
#ifdef POWER_MGR_SUPPORT
        if (resend_nit_notification)
        {
            PWR_MGR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteNIT", "New NIT Notification Sent to XTV"));
        	X48_Notify_Record_Permitted();
        	resend_nit_notification = FALSE;
        }
#endif /* POWER_MGR_SUPPORT */
    }
}

/*******************************************************************************
 *
 *  Function Name : NitMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *NitMatchTableId(USHORT table_id)
{
    if((table_id == TID_NIT_ACTUAL) ||
       (table_id == TID_NIT_OTHER))
    {
        return((TABLE *)&table_nit);
    }

    return(NULL);
}

/****************************************************************************
 *
 *  Function Name : SetNetworkId
 *  Description   : This funciton will add the network id specified to the
 *                : possible network id's in the f_api_set_network_id array
 *                : if it is non-zero. It will then apply the network id to
 *                : the NIT sub-table when the table completes
 *
 *  Arguments In  : TABLE *self - self pointer to this table instance
 *                : USHORT network_id - braodcasters network-id
 *
 *  Modifies      : table_nit.actual_network_id
 *
 *  Returns       : OK.
 *
 ******************************************************************************/

static STATUS SetNetworkId(TABLE *self, USHORT network_id)
{
/*    TID_EXTENSIONS st_extensions;  */
/*    SUB_TABLE *sub_table;  */
    STATUS status = NOT_OK;

    if((f_total_num_network_ids < MAX_NUM_NETWORK_IDS) &&
       (network_id != 0))
    {
        /*
         * save the network id of this desired network
         */
        f_api_set_network_id[f_total_num_network_ids] = network_id;
        f_total_num_network_ids++;

        status = OK;
    }
#if 0
    /*
     * TODO!
     *
     * Due to time and sanity this function is being checked in. We must
     * optimise this further, much of the logic is shared between the
     * branches and can be improved.  Also we don't check for
     * network_id == 0, which means that we should set EXTENSIONS_NONE,
     * not EXTENSIONS_1 as its not a valid value.
     *
     */

    sub_table = (*self->class->GetFirstSubTable)(self);
    table_nit.actual_network_id = network_id;

    if(sub_table != NULL )
    {
        /*
         * we are already acquiring at least one nit, lets run
         * through them and see if we can find this network id.
         */
        while(sub_table != NULL)
        {
            (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

            if((st_extensions.sub_table_id_mask == EXTENSIONS_1) &&
               (st_extensions.table_id_extension_1 == network_id))
            {
                /* got it! */
                status = OK;
                break;
            }
            else if(st_extensions.sub_table_id_mask == EXTENSIONS_NONE)
            {
                /* if this is NONE we can't have set the network id yet */
                break;
            }


            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }

    if(status != OK)
    {
        /*
         * the sub-table does not exist in the table class,
         * lets get a new one and add it.
         */
        if(st_extensions.sub_table_id_mask != EXTENSIONS_NONE)
        {
            sub_table = GetFreeSubTable((TABLE*)&table_nit);

            if(sub_table != NULL)
            {
                st_extensions.sub_table_id_mask = EXTENSIONS_1;
                st_extensions.table_id_extension_1 = network_id;

                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

                AddSubTable(self, sub_table);
                (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);

                status = OK;
            }
        }
        else
        {
            /*
             * the extension mask of the last sub-table was none, so we have
             * not set a network id yet (or it would not be none), and so we
             * will set the id for the first sub-table which has no extensions,
             * which is the first sub-table of the nit table object.
             */
            sub_table = (*self->class->GetFirstSubTable)(self);

            st_extensions.sub_table_id_mask = EXTENSIONS_1;
            st_extensions.table_id_extension_1 = network_id;

            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

            (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);

            status = OK;
        }
    }

#endif /* 0 */

    return (status);
}




/****************************************************************************
 *
 *  Function Name : IsNetworkIdSet
 *  Description   : Determines if newtork id set
 *
 *  Arguments In  : None.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if set else ERROR.
 *
 ******************************************************************************/

static STATUS IsNetworkIdSet(TABLE *self)
{
    if(f_total_num_network_ids != 0)
    {
#ifdef NORTH_AMERICAN_CABLE
        if(f_nit_found != FALSE)
        {
            return(OK);
        }
#else
        return(OK);
#endif /* NORTH_AMERICAN_CABLE */
    }

    return(NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : ExtractNetworkIdFromNitTable
 *
 *  Description   : This function will return the current NIT-A network id
 *                : from the member variable of the NIT table class.
 *
 *  Parameters    : None
 *  Changes       : Nothing
 *  Returns       : USHORT - network_id
 *
 ******************************************************************************/
USHORT ExtractNetworkIdFromNitTable(void)
{
    USHORT network_id = 0;

    if(LockTable((TABLE*)&table_nit, 0) == TRUE)
    {
        network_id = table_nit.actual_network_id;

        UnlockTable((TABLE*)&table_nit);
    }

    return(network_id);
}


/*******************************************************************************
 *
 *  Function Name : RemoveNit
 *
 *  Description   : This function will free the NIT sections
 *
 *  Parameters    : USHORT network_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void RemoveNit(USHORT network_id)
{
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    XCONNECTION xconnection;
    SUB_TABLE *sub_table;

    /*Remove NIT only if valid network ID is passed as parameter*/
    if(network_id != RESERVED_NETWORK_ID)
    {
        xconnection = GetCommonXconnectionNumber();

        st_extensions.table_id_extension_1 = network_id;
        st_extensions.sub_table_id_mask = EXTENSIONS_1;
        if((sub_table = RemoveSubTable((TABLE *)&table_nit, &st_extensions, xconnection)) != NULL)
        {
            (*sub_table->class->FreeSections)(sub_table);
            (*free_nit_sub_tables.Push)(&free_nit_sub_tables, sub_table);
            if(table_nit.actual_network_id == network_id)
            {
               table_nit.actual_network_id = RESERVED_NETWORK_ID;
            }
        }
    }
}

#ifdef HOME_NETWORK_SCAN
/*******************************************************************************
 *
 *  Function Name : FindNitActualSubtable
 *
 *  Description   : This function will skip the NIT supplimentary table
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : sub_table pointer
 *
 ******************************************************************************/
static SUB_TABLE* FindNitActualSubtable(TABLE *self)
{
    SUB_TABLE *sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if(!STATUS_SET(sub_table->status,ST_SUPPLEMENTARY))
        {
            break;
        }
        sub_table = sub_table->next;
    }
    return sub_table;
}
#endif

/*******************************************************************************
 *
 *  Function Name : BringNITActualSubtableToHead
 *
 *  Description   : This function will bring the NIT-A sub-table to the head of
 *                  the sub-table linked list in NIT table.
 *
 *  Parameters    : TABLE *self
 *  Changes       : order of the sub-tables
 *  Returns       : sub_table pointer to NIT-A.
 *
 ******************************************************************************/
SUB_TABLE* BringNITActualSubtableToHead(TABLE* self)
{
    SUB_TABLE* prev_subtable;
    SUB_TABLE* curr_subtable;
    USHORT table_id;

    curr_subtable = self->sub_table;

    table_id = GetTableIdOfSubTable(curr_subtable);

    /*CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BringNITActualSubtableToHead", "Current First Sub-table id:0x%X", table_id ));*/

    if(TID_NIT_ACTUAL != table_id)
    {
        while(curr_subtable != NULL)
        {
            prev_subtable = curr_subtable;
            curr_subtable = curr_subtable->next;
            table_id = GetTableIdOfSubTable(curr_subtable);

            /*CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BringNITActualSubtableToHead", "Found NIT-A Sub-table. Moving to head." ));*/

            if(TID_NIT_ACTUAL == table_id)
            {
                prev_subtable->next = curr_subtable->next;
                curr_subtable->next = self->sub_table;
                self->sub_table = curr_subtable;
                break;
            }
        }
    }
    return self->sub_table;
}
/*******************************************************************************
 *  Function Name : IsHomeNetwork
 *
 *  Description   : This function will check if a network is home or 3rd party
 *                  by comparing against registered network ids or network id
 *                  of the NIT table.
 *
 *  Parameters    : (IN) : USHORT ts_network_id : network id to verify
 *  Changes       : -
 *  Returns       : BOOLEAN : TRUE - home network
 *                            FALSE - 3rd party network
 *
 ******************************************************************************/
BOOLEAN IsHomeNetwork(USHORT ts_network_id)
{
    BOOLEAN home_network = FALSE;
    USHORT api_network_id =0;
    UBYTE itr = 0;

    api_network_id = ExtractNetworkIdFromNitTable();

    /*CQ2345716 : Only if NIT is acquired (i.e api_network_id!=0)check in registered networks*/
    if (f_total_num_network_ids && api_network_id)
    {
        /* CQ01254096: home network(s) have been registered through APISetNetworkId().
         So look within the registered networks to determine if Home or 3rd party*/
        for(itr = 0; itr < f_total_num_network_ids; itr++)
        {
            if (f_api_set_network_id[itr] == ts_network_id)
            {
                home_network = TRUE;
                break;
            }
        }
    }
    else
    {
        /*Home network is not registered, so look if the Ts network id matches that
        of the collected NIT table to determine that it is a Home network,
        or if network ID is 0(ref. CQ 1106524)*/

        if ((api_network_id == 0)  || (api_network_id == ts_network_id))
        {
            home_network = TRUE;
        }
    }

    return (home_network);
}


/*******************************************************************************
*
*  Function Name :  BumpUpNIT
*  Description   :  This function Bumps Up NIT Priorities
*  Parameters    : None
*
*
*  Changes       :
*  Returns       :
*
******************************************************************************/
static void BumpUpNIT(TABLE *self)
{
    SUB_TABLE *sub_table;

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if (!STATUS_SET(sub_table->status,ST_SUPPLEMENTARY))
        {
            (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);
        }

        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

