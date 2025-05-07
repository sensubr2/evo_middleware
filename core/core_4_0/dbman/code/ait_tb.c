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
*  Task/Module Name    :  DBManager: AIT
*  File Name           :  ait_tb.c
*  Author              :  Tuttu Sunny
*  Originated          :  02/03/11
*
*  Description         :  AIT initialisation and table methods.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.01  $$Author:   tuttus  $$Date:   Mar 02 2011 14:59:24  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#include "hdifront.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "api_ait.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "coretask.h"
#include "ait_nq.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "ait_st.h"
#include "ait_tb.h"

/* Local Functions */
static void InitialiseTableAIT(TABLE *self);

static void NewTransportStreamAIT(TABLE *self,
                                        TRANSPORT_REF *transport_ref,
                                        XCONNECTION xconnection);

static void XconnectionDestroyedAIT(TABLE *self, XCONNECTION xconnection);

static void SubTableCompleteAIT(TABLE *self, SUB_TABLE *sub_table);

static void NewPmt(TABLE *self,
                        USHORT service_id,
                        BOOLEAN pmt_pid_found,
                        XCONNECTION xconnection);

static STATUS EnableServiceAIT(TABLE *self,
                                    AIT_APPLICATION_TYPE application_type,
                                    XCONNECTION xconnection);

static STATUS DisableServiceAIT(TABLE *self,
                                    AIT_APPLICATION_TYPE application_type,
                                    XCONNECTION xconnection);

static SUB_TABLE * GetFirstSubTableAIT(TABLE *self, XCONNECTION xconnection);

static TABLE *AitMatchTableId(USHORT table_id);

static void SetXconnectionAIT(TABLE *self, XCONNECTION xconnection);

static XCONNECTION GetXconnectionAIT(TABLE *self);

static USHORT GetServiceIdAIT(TABLE *self, XCONNECTION xconnection);

static STATUS SetServiceIdAIT(TABLE *self, USHORT service_id, XCONNECTION xconnection);

static SUB_TABLE * GetSubTableAIT(TABLE *self, TID_EXTENSIONS *tid_extensions);

const TABLE_CLASS_AIT class_ait =
{
    InitialiseTableAIT,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyedAIT,
    NewTransportStreamAIT,
    SubTableCompleteAIT,
    GetFirstSubTableAIT,
    GetTableId,
    GetTimeout,
    NULL,               /* pid private to ait sub-table */
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    AitMatchTableId,
    NewPmt,
    EnableServiceAIT,
    DisableServiceAIT,
    GetXconnectionAIT,
    SetXconnectionAIT,
    GetServiceIdAIT,
    SetServiceIdAIT
};

/* application information table object instantiation */
TABLE_AIT table_ait =
{
    &class_ait,
    AIT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)(void *)&scheduler,
    NULL,
    TRUE,               /* negative filtering */
    FALSE,
    0,
    XCONNECTION_INVALID
};

/* Internal Cache data structure*/
static PMT_AIT_INFO f_ait_info_cache[AIT_MAX_APP_TYPES];
static USHORT f_no_of_app_types_cache;

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamAIT
 *  Description   : Sets/Resets the ST_NO_SI_ACQUIRE Flag for the sub_table's,
 *                  based on whether the ts is third party or home service.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_ait
 *  Returns       : None
 *
 ******************************************************************************/
static void NewTransportStreamAIT(TABLE *self, TRANSPORT_REF *transport_ref,
                                        XCONNECTION xconnection)
{
    SUB_TABLE *sub_table = NULL;
    UBYTE ait_cache_index =0;
    BOOLEAN third_party_service = FALSE;

    CORE_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "NewTransportStreamAIT",
                "NewTransportStreamAIT xconn = %d", xconnection));

    /*
     * Check if the Service is a third party service or home service
     * AIT subtable should be collected only for Home Service.
     */
    if(ActionStopSIAcquire(self,transport_ref) != OK)
    {
         /* Third Party Service */
            CORE_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "NewTransportStreamAIT",
                        "Third Party Service conn %d ",
                        xconnection));
            third_party_service = TRUE;
    }
    else
    {
        /* Home Service */
        CORE_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "NewTransportStreamAIT",
                    "Home Service conn %d ",
                    xconnection));
    }

    LockTable(self, 0);
    /* Get the First sub_table */
    sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
    while(sub_table != NULL)
    {
        if(third_party_service)
        {
            /* No need to collect AIT sub_table  Set the ST_NO_SI_ACQUIRE Flag and reset the PID */
            SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            (*((SUB_TABLE_AIT *)(void *)sub_table)->class->ResetPid)(sub_table);
        }
        else
        {
            /*
             * Reset the ST_NO_SI_ACQUIRE Flag , so that
             * AIT sub_table will be collected, if present
             */
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE); /* Normal Service */
        }
        /* Get next sub_table */
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    /* For Third Party service , set the AIT Info cache with default values for pid and version */
    if(third_party_service)
    {
        for(ait_cache_index = 0; ait_cache_index < f_no_of_app_types_cache;ait_cache_index++)
        {
            f_ait_info_cache[ait_cache_index].app_version = AIT_INVALID_APP_VERSION;
            f_ait_info_cache[ait_cache_index].pid = AIT_INVALID_APP_PID;
        }
    }

    /* PMT not yet recieved and parsed */
    ((TABLE_AIT *)(void *)self)->pmt_acquired = FALSE;
    ((TABLE_AIT *)(void *)self)->service_id = 0;

    /*
     * Reset the xconnection number
     * xconnection number will be set only with
     * "DBM_EV_ENABLE_AIT_SERVICE" event from ServMon
     */

    ((TABLE_AIT *)(void *)self)->xconnection = XCONNECTION_INVALID;
    UnlockTable(self);
}

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteAIT
 *  Description   : CP This function is called when a sub_table has
 *                : completed
 *                  It notifies the Application if requested AIT sub_table
 *                  has arrived or it is not available.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_ait
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteAIT (TABLE * self, SUB_TABLE * sub_table)
{
    PL_NEW_AIT_SUB_TABLE new_ait;
    PL_AIT_ACQUISITION_ERROR ait_acq_err;
    TRANSPORT_REF transport_ref;
    UBYTE ait_cache_index = 0;

    CORE_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "SubTableCompleteAIT",
                "SubTableCompleteAIT"));

    /* Locate the sub_table index in AIT info cache */
    for(ait_cache_index =0; ait_cache_index < f_no_of_app_types_cache; ait_cache_index++)
    {
        if(sub_table->table_id_extension_1 == ((USHORT)f_ait_info_cache[ait_cache_index].app_type))
        {
            break;
        }
    }
    /*
     * Collect the current transport reference, which is required
     * to fill in as payload for the Application Notification Event's
     */
    if(!CurrentTransportReference(&transport_ref, ((TABLE_AIT *)(void *)self)->xconnection))
    {
        /*
         * Current Transport reference is invalid,
         * so the transport reference parameter in the Application Notification payload
         * will be an invalid one.
         */
        CORE_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "SubTableCompleteAIT",
                    "CurrentTransportReference is invalid original_network_id = %d, transport_stream_id = %d",
                    transport_ref.original_network_id,
                    transport_ref.transport_stream_id));
    }
    if ((*sub_table->class->Status) (sub_table, ST_NEW_VERSION))
    {
        /* Sub_table version collected Successfully */
        new_ait.application_type = (AIT_APPLICATION_TYPE)sub_table->table_id_extension_1;
        new_ait.ait_version_number = sub_table->version_number;
        new_ait.serv_ref.service_id = ((TABLE_AIT *)(void *)self)->service_id;
        new_ait.serv_ref.transport_stream_id = transport_ref.transport_stream_id;
        new_ait.serv_ref.original_network_id = transport_ref.original_network_id;

        /* Notify the application */
        OSQEasyPostDlyLoop(&new_ait,
                          sizeof(PL_NEW_AIT_SUB_TABLE),
                          APP_EV_QUEUE,
                          DBM_TASK,
                          APP_TASK,
                          EV_NEW_AIT_SUB_TABLE,
                          DBM_API_WAIT_TICKS,
                          DBM_API_TRY_TIMES);

        /* check whether the version got is same as that requested */
        if(sub_table->version_number != f_ait_info_cache[ait_cache_index].app_version)
        {
            /*
             * The sub_table version collected is different from that requested
             * we should not get this
             */
            CORE_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "SubTableCompleteAIT",
                        "version collected [%d] is different from version requested(%d)",
                        sub_table->version_number,
                        f_ait_info_cache[ait_cache_index].app_version));

            /* Update the collected version number in the Ait info cache */
            f_ait_info_cache[ait_cache_index].app_version = sub_table->version_number;

            /* Do we need to go for freeing of collected sections, and scheduling again ? */
        }
    }
    else if ((*sub_table->class->Status) (sub_table, ST_UNAVAILABLE))
    {
        /* Sub_table collection failed since timeout reached */
        ait_acq_err.application_type = f_ait_info_cache[ait_cache_index].app_type;
        ait_acq_err.ait_version_number = f_ait_info_cache[ait_cache_index].app_version;
        ait_acq_err.ait_table_error = AIT_SUB_TABLE_TIMED_OUT;
        ait_acq_err.serv_ref.service_id = ((TABLE_AIT *)(void *)self)->service_id;
        ait_acq_err.serv_ref.transport_stream_id = transport_ref.transport_stream_id;
        ait_acq_err.serv_ref.original_network_id = transport_ref.original_network_id;
        /* Notify the application */
        OSQEasyPostDlyLoop(&ait_acq_err,
                          sizeof(PL_AIT_ACQUISITION_ERROR),
                          APP_EV_QUEUE,
                          DBM_TASK,
                          APP_TASK,
                          EV_AIT_ACQUISITION_ERROR,
                          DBM_API_WAIT_TICKS,
                          DBM_API_TRY_TIMES);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteAIT", "AIT_TIMEDOUT <EV_AIT_ACQUISITION_ERROR> posted  to APP"));

        /* Free the partially collected sub_table sections */
        (*sub_table->class->FreeSections)(sub_table);

        /* Reset the AIT info Cache */
        f_ait_info_cache[ait_cache_index].app_version = AIT_INVALID_APP_VERSION;
        f_ait_info_cache[ait_cache_index].pid = AIT_INVALID_APP_PID;
    }
}

/*******************************************************************************
 *
 *  Function Name : NewPmt
 *  Description   : This function is called when a new version of the PMT
 *                  arrives. Checks if the AIT sub_tables which are being
 *                  acquired have a reference in the new PMT, any version change,
 *                  ST_SI_NO_ACQUIRE Flag status etc.. and decides on
 *                  droping sections,scheduling for collection,
 *                  and sending events to Applications.
 *
 *  Parameters    : TABLE *self, XCONNECTION xconnection, BOOLEAN *pmt_pid_found
 *  Changes       : table_ait, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewPmt(TABLE *self,
                        USHORT service_id,
                        BOOLEAN pmt_timed_out,
                        XCONNECTION xconnection)
{
    PL_AIT_STATUS ait_status;
    PL_AIT_ACQUISITION_ERROR ait_acq_err;
    PMT_AIT_INFO ait_info= {0};
    TRANSPORT_REF transport_ref = {0};
    USHORT    orig_ait_pid = 0;
    USHORT num_of_app_types = 0;
    STATUS    status = NOT_OK;
    SUB_TABLE *sub_table = NULL;
    UBYTE     orig_ait_version = 0;
    UBYTE     ait_cache_index = 0;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "NewPmt",
                        "XCONN_LEVEL1_DBG - at[%u] NewPmt xconn %d",
                        OSTimeGet(),
                        xconnection ));

    CORE_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "NewPMT",
                "NewPMT conn %d ",
                xconnection));

    /*
     * Process NewPmt only if
     * table xconn matches with the xconnection( only for Home service ),
     * no of instances in f_ait_info_cache is greater than 0
     * and CurrentTransportReference is valid.
     * The transport reference is also passed to Application as payload on various
     * Application Notifications.
     */
    if((((TABLE_AIT *)(void *)self)->xconnection == xconnection) &&
            (xconnection != XCONNECTION_INVALID) &&
            (f_no_of_app_types_cache > 0) &&
            (CurrentTransportReference(&transport_ref, ((TABLE_AIT *)(void *)self)->xconnection)))
    {
        /* Initial validation Passed */
        if(!pmt_timed_out)
        {
            /*PMT collection is success */
            LockTable(self, 0);

            /* start of AIT sub_table list */
            sub_table = (*self->class->GetFirstSubTable)(self, xconnection);

            if(sub_table == NULL)
            {
                CORE_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "NewPMT",
                            "sub_table is NULL"));
            }
            while(sub_table != NULL)
            {
                /* Check for ST_NO_SI_ACQUIRE Flag */
                if(!STATUS_SET(sub_table->status,ST_NO_SI_ACQUIRE))
                {
                    num_of_app_types = 1;
                    /*
                     * Check for the presence of application_type in PMT,
                     * Application Signalling Descriptor
                     */
                    if((status = ExtractAitInfo(service_id,
                                    xconnection,
                                    &ait_info,
                                    &num_of_app_types,
                                    (AIT_APPLICATION_TYPE)sub_table->table_id_extension_1)) == OK)
                    {
                        /* Get the current sub_table section pid and version */
                    for(ait_cache_index = 0; ait_cache_index < f_no_of_app_types_cache;ait_cache_index++)
                    {
                        if(f_ait_info_cache[ait_cache_index].app_type == ait_info.app_type)
                        {
                            orig_ait_version    = f_ait_info_cache[ait_cache_index].app_version;
                            orig_ait_pid        = f_ait_info_cache[ait_cache_index].pid;
                            break;
                        }
                    }
                    CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NewPMT","num_of_app_types(%u) ait_cache_index(%d) f_no_of_app_types_cache(%u)",
                            num_of_app_types,
                            ait_cache_index,
                            f_no_of_app_types_cache));

                    if((num_of_app_types != 0) &&
                        (ait_cache_index < f_no_of_app_types_cache))
                    {
                        /* Application type present in PMT */
                        if(!STATUS_SET(sub_table->status,ST_EMPTY))
                        {
                            if((ait_info.app_version != orig_ait_version) ||
                                (ait_info.pid != orig_ait_pid))
                            {
                                /* AIT version changed or ait pid changed */
                                CORE_DBG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "NewPMT",
                                            "AIT version changed or ait pid changed"));
                                ait_status.application_type = (AIT_APPLICATION_TYPE)sub_table->table_id_extension_1;
                                ait_status.status = AIT_SUB_TABLE_UPDATING;
                                    ait_status.serv_ref.service_id = ((TABLE_AIT *)(void *)self)->service_id;
                                ait_status.serv_ref.transport_stream_id = transport_ref.transport_stream_id;
                                ait_status.serv_ref.original_network_id = transport_ref.original_network_id;
                                /* Notify the application */

                                OSQEasyPostDlyLoop(&ait_status,
                                                  sizeof(PL_AIT_STATUS),
                                                  APP_EV_QUEUE,
                                                  DBM_TASK,
                                                  APP_TASK,
                                                  EV_AIT_STATUS,
                                                  DBM_API_WAIT_TICKS,
                                                  DBM_API_TRY_TIMES);

                                /* Deschedule the AIT sub_table */
                                if((*self->acquisition_control->class->DescheduleSubTable)(sub_table) != SCH_SUCCESSFULL)
                                {
                                    CORE_DBG((CORE_SEVERITY_NONE,
                                                INS_FILE_LINE,
                                                "NewPMT",
                                                "NewPMT conn %d - subtable deschedule failed",
                                                xconnection));
                                }

                                /* Free the Collected Sections */
                                (*sub_table->class->FreeSections)(sub_table);

                                /* Set pid for the AIT sub_table */
                                    (*((SUB_TABLE_AIT *)(void *)sub_table)->class->SetPid)(sub_table, ait_info.pid);

                                    CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NewPMT","<Ver_change> ScheduleSubTable called for AIT. Pid(%u)",ait_info.pid));

                                /* Schedule AIT sub-table for Collection */
                                if((*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY) != SCH_SUCCESSFULL)
                                {
                                    CORE_DBG((CORE_SEVERITY_NONE,
                                                INS_FILE_LINE,
                                                "NewPMT",
                                                "NewPMT conn %d - subtable schedule failed",
                                                xconnection));
                                }

                                /* If scheduling sub_table is success update the cache info */
                                f_ait_info_cache[ait_cache_index].pid = ait_info.pid;
                                f_ait_info_cache[ait_cache_index].app_version = ait_info.app_version;

                            }
                            else
                            {
                                /* AIT version as well as Pid not changed */
                                CORE_DBG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "NewPMT",
                                            "Neither AIT version nor Pid changed"));

                                /* Go to next sub_table */
                                sub_table = (*sub_table->class->GetNextXlink)(sub_table);
                                continue;
                            }
                        }
                        else
                        {
                            /* Fresh Table */
                            CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NewPMT","Fresh collection. Apptype(%x) ServRef(%u,%u,%u)",
                                    (AIT_APPLICATION_TYPE)sub_table->table_id_extension_1,
                                    ((TABLE_AIT *)(void *)self)->service_id,
                                    transport_ref.transport_stream_id,
                                    transport_ref.original_network_id));

                            ait_status.application_type = (AIT_APPLICATION_TYPE)sub_table->table_id_extension_1;
                            ait_status.status = AIT_SUB_TABLE_PRESENT;
                                ait_status.serv_ref.service_id = ((TABLE_AIT *)(void *)self)->service_id;
                            ait_status.serv_ref.transport_stream_id = transport_ref.transport_stream_id;
                            ait_status.serv_ref.original_network_id = transport_ref.original_network_id;
                            /* Notify the application */

                            OSQEasyPostDlyLoop(&ait_status,
                                              sizeof(PL_AIT_STATUS),
                                              APP_EV_QUEUE,
                                              DBM_TASK,
                                              APP_TASK,
                                              EV_AIT_STATUS,
                                              DBM_API_WAIT_TICKS,
                                              DBM_API_TRY_TIMES);

                            /*
                             * It is possible that , we are getting morethan one pmt update
                             * before acquiring any ait section, in that case, it is required to
                             * reset the timer in the scheduler, for this purpose
                             * we are descheduling  the AIT sub-table
                             */
                            if((*self->acquisition_control->class->DescheduleSubTable)(sub_table) != SCH_SUCCESSFULL)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "NewPMT",
                                            "NewPMT conn %d - subtable deschedule failed",
                                            xconnection));
                            }

#ifdef ENABLE_SARFT_SUPPORT
                            SARFT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NewPMT","<Fresh_Collection> ScheduleSubTable called for AIT. Pid(%u)",ait_info.pid));
                            /* Set pid for the AIT sub_table */
                            (*((SUB_TABLE_AIT *)(void *)sub_table)->class->SetPid)(sub_table, ait_info.pid);
#endif /* ENABLE_SARFT_SUPPORT */

                            /* Schedule AIT sub-table for Collection */
                            if((*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY) != SCH_SUCCESSFULL)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "NewPMT",
                                            "NewPMT conn %d - subtable schedule failed",
                                            xconnection));
                            }

                            /* If scheduling sub_table is success update the cache info */
                            f_ait_info_cache[ait_cache_index].pid = ait_info.pid;
                            f_ait_info_cache[ait_cache_index].app_version = ait_info.app_version;
                        }
                    }
                    else
                    {
                        /* Application Type not present in AIT */
                        CORE_DBG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "NewPMT",
                                    "Application Type not present"));
                        ait_status.application_type = (AIT_APPLICATION_TYPE)sub_table->table_id_extension_1;
                        ait_status.status = AIT_SUB_TABLE_NOT_PRESENT;
                            ait_status.serv_ref.service_id = ((TABLE_AIT *)(void *)self)->service_id;
                        ait_status.serv_ref.transport_stream_id = transport_ref.transport_stream_id;
                        ait_status.serv_ref.original_network_id = transport_ref.original_network_id;
                        /* Notify the application */

                        OSQEasyPostDlyLoop(&ait_status,
                                          sizeof(PL_AIT_STATUS),
                                          APP_EV_QUEUE,
                                          DBM_TASK,
                                          APP_TASK,
                                          EV_AIT_STATUS,
                                          DBM_API_WAIT_TICKS,
                                          DBM_API_TRY_TIMES);

                        /* Deschedule the AIT sub-table */
                        if((*self->acquisition_control->class->DescheduleSubTable)(sub_table) != SCH_SUCCESSFULL)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "NewPMT",
                                        "NewPMT conn %d - subtable deschedule failed",
                                        xconnection));
                        }

                        /* Free the Collected Sections */
                        (*sub_table->class->FreeSections)(sub_table);

                        /* If descheduling and free sections is success update the cache info */
                        f_ait_info_cache[ait_cache_index].pid = AIT_INVALID_APP_PID;
                        f_ait_info_cache[ait_cache_index].app_version = AIT_INVALID_APP_VERSION;
                        /* Reset the sub_table pid also */
                            (*((SUB_TABLE_AIT *)(void *)sub_table)->class->ResetPid)(sub_table);
                        }
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "NewPMT",
                                    "ExtractAitInfo failed with status = %d",
                                    status));
                    }
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "NewPMT",
                                "ST_NO_SI_ACQUIRE is set for the sub_table."));
                }
                /* Go to next sub_table */
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }

            ((TABLE_AIT *)(void *)self)->service_id = service_id;
            ((TABLE_AIT *)(void *)self)->pmt_acquired = TRUE;
            UnlockTable(self);

        }
        else
        {
            /* PMT timedout is TRUE */
            CORE_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "NewPMT",
                        "PMT timedout"));
            ait_acq_err.application_type = DVB_INVALID_APPLICATION;
            ait_acq_err.ait_version_number = AIT_INVALID_APP_VERSION;
            ait_acq_err.ait_table_error = AIT_PMT_TIMED_OUT;
            ait_acq_err.serv_ref.service_id = ((TABLE_AIT *)(void *)self)->service_id;
            ait_acq_err.serv_ref.transport_stream_id = transport_ref.transport_stream_id;
            ait_acq_err.serv_ref.original_network_id = transport_ref.original_network_id;
            /* Notify the application */

            OSQEasyPostDlyLoop(&ait_acq_err,
                              sizeof(PL_AIT_ACQUISITION_ERROR),
                              APP_EV_QUEUE,
                              DBM_TASK,
                              APP_TASK,
                              EV_AIT_ACQUISITION_ERROR,
                              DBM_API_WAIT_TICKS,
                              DBM_API_TRY_TIMES);
            /* Do we need to do anything ? */
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "NewPMT",
                    "No Operation for AIT sub_tables..."));
    }
}

/*******************************************************************************
 *
 *  Function Name : EnableServiceAIT
 *  Description   : Request the acquisition of the AIT of the given service_id
 *
 *  Parameters    : TABLE *self, USHORT service_id, XCONNECTION xconnection
 *  Changes       : table_ait
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceAIT(TABLE *self,
                                    AIT_APPLICATION_TYPE application_type,
                                    XCONNECTION xconnection)
{
    PL_AIT_STATUS ait_status;
    TRANSPORT_REF transport_ref = {0};
    PMT_AIT_INFO ait_info = {0};
    TID_EXTENSIONS st_extensions = {0};
    USHORT service_id = 0;
    USHORT num_of_app_types = 0;
    STATUS status = AIT_SERVICE_NOT_ENABLED;
    SUB_TABLE *sub_table = NULL;
    UBYTE      ait_cache_index = 0;

    st_extensions.table_id_extension_1 = (USHORT)application_type;
    st_extensions.sub_table_id_mask = EXTENSIONS_1;
    CORE_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "EnableServiceAIT",
                "EnableService conn %d ",
                xconnection));

    /* Get the AIT sub_table */
    sub_table = GetSubTableAIT(self, &st_extensions);
    if(sub_table == NULL) /* sub_table not present, create it */
    {
        CORE_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "EnableServiceAIT",
                    "EnableService conn %d - subtable not present",
                    xconnection));
        if((sub_table = (*free_ait_sub_tables.Pop)(&free_ait_sub_tables)) != NULL)
        {
            /* set the sub_table extensions with extension_1 as application_type */
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

            /* Add sub_table to the Table */
            AddSubTable(self, sub_table);

            /* Update the addition of new sub_table to the cache */
            f_ait_info_cache[f_no_of_app_types_cache].app_type = application_type;
            f_ait_info_cache[f_no_of_app_types_cache].app_version = AIT_INVALID_APP_VERSION;
            f_ait_info_cache[f_no_of_app_types_cache].pid = AIT_INVALID_APP_PID;
            f_no_of_app_types_cache++;

            status = AIT_SERVICE_ENABLED;

            /* Get the current transport reference corresponding to live xconnection */
            if((((TABLE_AIT *)(void *)self)->xconnection != XCONNECTION_INVALID) &&
                (CurrentTransportReference(&transport_ref, ((TABLE_AIT *)(void *)self)->xconnection)))
            {
                if(ActionStopSIAcquire(self,&transport_ref) != OK)
                {
                     /* Third Party Service, do not collect AIT */
                    SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                }
                else
                {
                    /* Home Service */
                    RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);

                    /* schedule the sub-table, if pmt acquired and xconnection matches*/
                    if(((TABLE_AIT *)(void *)self)->pmt_acquired == TRUE)
                    {
                        /*
                         * Query PMT Application Signalling Descriptor,
                         * for the presence of application_type
                         */
                        service_id = ((TABLE_AIT *)(void *)self)->service_id;
                        num_of_app_types = 1;
                        if((status = ExtractAitInfo(service_id,
                                        xconnection,
                                        &ait_info,
                                        &num_of_app_types,
                                        application_type)) == OK)
                        {
                        if(num_of_app_types)
                        {
                            /* AIT sub-table with Application Type is present */

                            ait_status.application_type = application_type;
                            ait_status.status = AIT_SUB_TABLE_PRESENT;
                                ait_status.serv_ref.service_id = ((TABLE_AIT *)(void *)self)->service_id;
                            ait_status.serv_ref.transport_stream_id = transport_ref.transport_stream_id;
                            ait_status.serv_ref.original_network_id = transport_ref.original_network_id;
                            /* Notify the application */

                            OSQEasyPostDlyLoop(&ait_status,
                                              sizeof(PL_AIT_STATUS),
                                              APP_EV_QUEUE,
                                              DBM_TASK,
                                              APP_TASK,
                                              EV_AIT_STATUS,
                                              DBM_API_WAIT_TICKS,
                                              DBM_API_TRY_TIMES);

                            /* Set pid for the AIT sub_table */
                                (*((SUB_TABLE_AIT *)(void *)sub_table)->class->SetPid)(sub_table, ait_info.pid);

                            /* Schedule the sub_table */
                            if((*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY) != SCH_SUCCESSFULL)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceAIT", "EnableService conn %d - subtable schedule failed", xconnection));
                            }

                            /* If the schedule subtable is sucess, Update the info in cache */
                            for(ait_cache_index = 0; ait_cache_index < f_no_of_app_types_cache; ait_cache_index++)
                            {
                                if(f_ait_info_cache[ait_cache_index].app_type == ait_info.app_type)
                                {
                                    f_ait_info_cache[ait_cache_index].app_version = ait_info.app_version;
                                    f_ait_info_cache[ait_cache_index].pid = ait_info.pid;
                                    break;
                                }
                            }
                        }
                        else
                        {
                            /* AIT sub_table not present */

                            ait_status.application_type = application_type;
                            ait_status.status = AIT_SUB_TABLE_NOT_PRESENT;
                                ait_status.serv_ref.service_id = ((TABLE_AIT *)(void *)self)->service_id;
                            ait_status.serv_ref.transport_stream_id = transport_ref.transport_stream_id;
                            ait_status.serv_ref.original_network_id = transport_ref.original_network_id;
                            /* Notify the application */

                            OSQEasyPostDlyLoop(&ait_status,
                                              sizeof(PL_AIT_STATUS),
                                              APP_EV_QUEUE,
                                              DBM_TASK,
                                              APP_TASK,
                                              EV_AIT_STATUS,
                                              DBM_API_WAIT_TICKS,
                                              DBM_API_TRY_TIMES);


                            }
                        }
                        else
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                        "EnableServiceAIT",
                                        "ExtractAitInfo failed with status = %d",
                                        status));
                        }
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "EnableServiceAIT",
                                    "pmt_acquired = FALSE"));
                    }
                }
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "EnableServiceAIT",
                            "Invalid xconnection or CurrentTransportReference() failed"));
            }
        }
        else
        {
            /* There is no free sub_tables available for creating AIT sub_table */
            CORE_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "EnableServiceAIT",
                        "EnableService conn %d - no free subtables available",
                        xconnection));
            status = AIT_MAX_SERVICES_ENABLED;
        }
    }
    else
    {
        /* AIT Sub-Table already added */
        CORE_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "EnableServiceAIT",
                    "EnableService conn %d - subtable already enabled",
                    xconnection));
        status = AIT_SERVICE_ENABLED;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DisableServiceAIT
 *  Description   : Disable the acquisition of the AIT sub_table of the given
 *                  application_type
 *
 *  Parameters    : TABLE *self, APPLICATION_TYPE application_type,
 *                  USHORT service_id, XCONNECTION xconnection
 *  Changes       : table_ait
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceAIT(TABLE *self,
                                    AIT_APPLICATION_TYPE application_type,
                                    XCONNECTION xconnection)
{
    SUB_TABLE *sub_table = NULL;
    STATUS status = AIT_SERVICE_NOT_DISABLED;
    UBYTE ait_cache_index = 0;
	UBYTE index = 0;

    LockTable(self, 0);
    /* start of sub_table list */
    sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
    while(sub_table != NULL)
    {
        if (sub_table->table_id_extension_1 == (USHORT)application_type)
        {
            /* Deschedule the AIT sub_table */
            if((*self->acquisition_control->class->DescheduleSubTable)(sub_table) != SCH_SUCCESSFULL)
            {
                CORE_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "DisableServiceAIT",
                            "DisableServiceAIT conn %d - subtable deschedule failed",
                            xconnection));
            }
            /* Remove the sub_table */
            RemoveThisSubTable(NULL, sub_table);
            /* Free the sections */
            (*sub_table->class->FreeSections)(sub_table);
            (*free_ait_sub_tables.Push)(&free_ait_sub_tables, sub_table);

            /* If the remove subtable is sucess, Update the AIT info in cache */
            for(ait_cache_index = 0; ait_cache_index < f_no_of_app_types_cache;ait_cache_index++)
            {
                if(f_ait_info_cache[ait_cache_index].app_type == application_type) /* find the cached position */
                {
                    /* Arrange the cache so that there is no free node in between */
                    for(index = ait_cache_index; index < f_no_of_app_types_cache - 1; index++)
                    {
                        f_ait_info_cache[index].app_type = f_ait_info_cache[index + 1].app_type;
                        f_ait_info_cache[index].app_version = f_ait_info_cache[index + 1].app_version;
                        f_ait_info_cache[index].pid = f_ait_info_cache[index + 1].pid;
                    }
                    f_ait_info_cache[index].app_type = DVB_INVALID_APPLICATION;
                    f_ait_info_cache[index].app_version = AIT_INVALID_APP_VERSION;
                    f_ait_info_cache[index].pid = AIT_INVALID_APP_PID;
                    f_no_of_app_types_cache--;
                    break;
                }
            }
            status = AIT_SERVICE_DISABLED;
            break;
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
    UnlockTable(self);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedAIT
 *  Description   : This function free sections of all AIT subtables with
 *                    the xconnection given as parameter.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : table_ait
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnectionDestroyedAIT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table = NULL;
    SUB_TABLE *next_sub_table = NULL;
    UBYTE   ait_cache_index = 0;

    LockTable(self, 0);
    if(xconnection == ((TABLE_AIT *)(void *)self)->xconnection)
    {
        /* Reset the pmt_acquired flag and xconnection */
            ((TABLE_AIT *)(void *)self)->pmt_acquired = FALSE;
            ((TABLE_AIT *)(void *)self)->xconnection = XCONNECTION_INVALID;
            ((TABLE_AIT *)(void *)self)->service_id = 0;

        CORE_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "XconnectionDestroyedAIT",
                    "XconnectionDestroyedAIT xconn = %d", xconnection));

        /* Scan through all the sub_tables */
        sub_table = self->sub_table;
        while(sub_table != NULL)
        {
            next_sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            /* Free sub_table sections */
            (*sub_table->class->FreeSections)(sub_table);
            /* Reset the sub_table pid */
                (*((SUB_TABLE_AIT *)(void *)sub_table)->class->ResetPid)(sub_table);
            sub_table = next_sub_table;
        }

        /* Set the AIT Info cache with default values for pid and version */
        for(ait_cache_index = 0; ait_cache_index < f_no_of_app_types_cache;ait_cache_index++)
        {
            f_ait_info_cache[ait_cache_index].app_version = AIT_INVALID_APP_VERSION;
            f_ait_info_cache[ait_cache_index].pid = AIT_INVALID_APP_PID;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "XconnectionDestroyedAIT",
                    "xconn[%d] is different from that present in the AIT Table xconn[%d]",
                    xconnection,
                    ((TABLE_AIT *)(void *)self)->xconnection));
    }
    UnlockTable(self);
}

/*******************************************************************************
 *
 *  Function Name : InitialiseTableAIT
 *  Description   : This function will initialise the AIT table and its
 *                : table specific data.
 *
 *  Parameters    : TABLE *self
 *
 *  Changes       : table_ait
 *  Returns       : none
 *
 ******************************************************************************/
static void InitialiseTableAIT(TABLE *self)
{
    UBYTE ait_cache_index = 0;

    /* Call the generic table initialization function */
    InitialiseTable(self);

    /* Initialise the AIT table specific data */
    ((TABLE_AIT *)(void *)self)->pmt_acquired = FALSE;
    ((TABLE_AIT *)(void *)self)->xconnection = XCONNECTION_INVALID;
    ((TABLE_AIT *)(void *)self)->service_id = 0;

    /* Initialize the AIT Info cache, with default values  */
    f_no_of_app_types_cache = 0;
    for(ait_cache_index = 0; ait_cache_index < AIT_MAX_APP_TYPES; ait_cache_index++)
    {
        f_ait_info_cache[ait_cache_index].app_type = DVB_INVALID_APPLICATION;
        f_ait_info_cache[ait_cache_index].app_version = AIT_INVALID_APP_VERSION;
        f_ait_info_cache[ait_cache_index].pid = AIT_INVALID_APP_PID;
    }
}

/*******************************************************************************
 *
 *  Function Name : AitMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       : none
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE * AitMatchTableId(USHORT table_id)
{
    TABLE *table = NULL;

    if(TID_AIT == table_id)
    {
        table = (TABLE*)(void *)&table_ait;
    }
    return(table);
}

/*******************************************************************************
 *
 *  Function Name : GetXconnectionAIT
 *  Description   : Gets the X-Connection of this table
 *
 *  Parameters    : TABLE *self
 *  Changes       : none
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
static XCONNECTION GetXconnectionAIT(TABLE *self)
{
  return(((TABLE_AIT *)(void *)self)->xconnection);
}

/*******************************************************************************
 *
 *  Function Name : SetXconnection
 *  Description   : Sets the X-Connection of this table
 *
 *  Parameters    : SUB_TABLE *self
 *                : XCONNECTION xconnection
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
static void SetXconnectionAIT(TABLE *self, XCONNECTION xconnection)
{
  ((TABLE_AIT *)(void *)self)->xconnection = xconnection;
}

/*******************************************************************************
 *
 *  Function Name : GetFirstSubTableAIT
 *  Description   : Locates the first sub table of the AIT Table.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : None
 *  Returns       : SUB_TABLE
 *
 ******************************************************************************/
static SUB_TABLE * GetFirstSubTableAIT(TABLE *self, XCONNECTION xconnection)
{
    xconnection = xconnection;  /* pc lint 715 */
    return(self->sub_table);
}

/*******************************************************************************
 *
 *  Function Name : SetServiceIdAIT
 *  Description   : Sets the serviceid in the AIT Table.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : None
 *  Returns       : SUB_TABLE
 *
 ******************************************************************************/
static STATUS SetServiceIdAIT(TABLE *self, USHORT service_id, XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    if(xconnection == ((TABLE_AIT *)(void *)self)->xconnection)
    {
        ((TABLE_AIT *)(void *)self)->service_id = service_id;
        status = OK;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetFirstSubTableAIT
 *  Description   : Locates the first sub table of the AIT Table.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : None
 *  Returns       : SUB_TABLE
 *
 ******************************************************************************/
static USHORT GetServiceIdAIT(TABLE *self, XCONNECTION xconnection)
{
    USHORT service_id = 0;

    if(xconnection == ((TABLE_AIT *)(void *)self)->xconnection)
    {
        service_id = ((TABLE_AIT *)(void *)self)->service_id;
    }
    return(service_id);
}

/*******************************************************************************
 *
 *  Function Name : GetSubTableAIT
 *  Description   : Get AIT subtable that matches table extensions.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions,
 *  Changes       : None
 *  Returns       : SUB_TABLE*
 *
 ******************************************************************************/
static SUB_TABLE * GetSubTableAIT(TABLE *self, TID_EXTENSIONS *tid_extensions)
{
    TID_EXTENSIONS st_extensions;
    SUB_TABLE *sub_table;
    BOOLEAN sub_table_found = FALSE;

    sub_table = self->sub_table;
    while(sub_table != NULL)
    {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

        /* The follow through in the switch statement below is intentional;
        the usage of any particular table id extension necessarily entails
        the usage of those which follow in the switch. */
        switch(tid_extensions->sub_table_id_mask)
        {
            case EXTENSIONS_123:
                if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
                break;
                /*lint -fallthrough */
            case EXTENSIONS_12:
                if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
                break;
                /*lint -fallthrough */
            case EXTENSIONS_1:
                if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
                break;
                /*lint -fallthrough */
            case EXTENSIONS_NONE:
                sub_table_found = TRUE;
                break;
            default:
                break;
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
 *  Function Name : EnableAit
 *  Description   : This function will send an event to the Dbmanager to Enable
 *                  the AIT service. This event triggers the DBMAN to set the
 *                  service id and the xconnection number in the AIT table.
 *
 *  Parameters    : service_id [IN] ,XCONNECTION [IN]
 *  Changes       : None
 *  Returns       : status
 *
 ******************************************************************************/
STATUS EnableAit(USHORT service_id, XCONNECTION xconnection)
{
    DBM_PL_ENABLE_AIT_SERVICE ait_payload;
    DBM_PL_SYNC_RETURN return_payload;
    ULONG return_event;
    STATUS status = NOT_OK;

    /* Fill in the Payload with application_type and xconnection */
    ait_payload.service_id = service_id;
    ait_payload.ait_xconnection = xconnection;
    /* Sent Message to DBM Task to enable  AIT Services */
    status = OSQEasyPostSyncTimeout(&ait_payload,
                                    sizeof(ait_payload),
                                    DBM_EV_QUEUE,
                                    OSGetTaskID(),
                                    DBM_TASK,
                                    DBM_EV_ENABLE_AIT_SERVICE,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    OS_NO_TIMEOUT);
    if(status == OK)
    {
        status = return_payload.status;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : DisableAit
 *  Description   : This function will send an event to the Dbmanager to Disable
 *                  the AIT service. This event triggers the DBMAN to call the
 *                  XconnectionDestroyed call to the AIT table. This will drop all
 *                  the collected ait sub_table sections.
 *
 *  Parameters    : XCONNECTION [IN]
 *  Changes       : None
 *  Returns       : status
 *
 ******************************************************************************/
STATUS DisableAit(XCONNECTION xconnection)
{
    DBM_PL_DISABLE_AIT_SERVICE ait_payload;
    DBM_PL_SYNC_RETURN return_payload;
    ULONG return_event;
    STATUS status = NOT_OK;

    /* Fill in the Payload with application_type and xconnection */
    ait_payload.ait_xconnection = xconnection;
    /* Sent Message to DBM Task to disable  AIT Services */
    status = OSQEasyPostSyncTimeout(&ait_payload,
                                    sizeof(ait_payload),
                                    DBM_EV_QUEUE,
                                    OSGetTaskID(),
                                    DBM_TASK,
                                    DBM_EV_DISABLE_AIT_SERVICE,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    OS_NO_TIMEOUT);
    if(status == OK)
    {
        status = return_payload.status;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AitEnableApplicationType
 *  Description   : This will post an event to the DBM task to enable the
 *                  sub_table with the requested application_type.
 *
 *  Parameters    : application_type [IN], xconnection[IN]
 *  Changes       : table_ait
 *  Returns       : status
 *
 ******************************************************************************/
STATUS AitEnableApplicationType(AIT_APPLICATION_TYPE application_type,
                                                XCONNECTION xconnection)
{
    DBM_PL_ENABLE_AIT_SUB_TABLE ait_payload;
    DBM_PL_SYNC_RETURN return_payload;
    ULONG return_event ;
    STATUS status = NOT_OK;

    /* Fill in the Payload with application_type and xconnection */
    ait_payload.ait_xconnection = xconnection;
    ait_payload.app_type = application_type;
    status = OSQEasyPostSyncTimeout(&ait_payload,
                                    sizeof(ait_payload),
                                    DBM_EV_QUEUE,
                                    OSGetTaskID(),
                                    DBM_TASK,
                                    DBM_EV_ENABLE_AIT_SUB_TABLE,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    OS_NO_TIMEOUT);
    if(status == OK)
    {
        status = return_payload.status;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AitEnableApplicationType",
                "Failed with status = %d ", status));
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AitDisableApplicationType
 *  Description   : This will post an event to the DBM task to enable the
 *                  sub_table with the requested application_type.
 *
 *  Parameters    : application_type [IN], xconnection[IN]
 *  Changes       : table_ait
 *  Returns       : status
 *
 ******************************************************************************/
STATUS AitDisableApplicationType(AIT_APPLICATION_TYPE application_type,
                                                XCONNECTION xconnection)
{
    DBM_PL_DISABLE_AIT_SUB_TABLE ait_payload;
    DBM_PL_SYNC_RETURN return_payload;
    ULONG return_event;
    STATUS status;

    /* Fill in the Payload with application_type and xconnection */
    ait_payload.ait_xconnection = xconnection;
    ait_payload.app_type = application_type;
    status = OSQEasyPostSyncTimeout(&ait_payload,
                                sizeof(ait_payload),
                                DBM_EV_QUEUE,
                                OSGetTaskID(),
                                DBM_TASK,
                                DBM_EV_DISABLE_AIT_SUB_TABLE,
                                &return_event,
                                &return_payload,
                                sizeof(return_payload),
                                OS_NO_TIMEOUT);
    if(status == OK)
    {
        status = return_payload.status;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AitDisableApplicationType",
                "Failed with status = %d ", status));
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AitGetNumberofAppTypes
 *  Description   : Gets the number of application types listed in the PMT,
 *                  Application Signalling Descriptor.
 *
 *  Parameters    : no_of_app_types[OUT], xconnection [IN]
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
STATUS AitGetNumberofAppTypes(USHORT *no_of_app_types, XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    USHORT service_id = 0;

    *no_of_app_types = 0;
    service_id = (*table_ait.class->GetServiceId)((TABLE *)(void *)&table_ait, xconnection);
    status = ExtractAitInfo(service_id,
                            xconnection,
                            NULL,
                            no_of_app_types,
                            DVB_ALL_APPLICATIONS);

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AitGetAppTypeList
 *  Description   : Gets the list of application types described in the PMT,
 *                  Application Signalling Descriptor, along with their version number.
 *
 *  Parameters    : no_of_app_types [IN,OUT] , ait_info[OUT], xconnection[IN]
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
STATUS AitGetAppTypeList(USHORT *no_of_app_types,
                                    PMT_AIT_INFO *ait_info,
                                    XCONNECTION xconnection)
{
    STATUS status;
    USHORT service_id = 0;

    service_id = (*table_ait.class->GetServiceId)((TABLE *)(void *)&table_ait, xconnection);
    if(service_id)
    {
        /* Valid Service ID */
    status = ExtractAitInfo(service_id,
                            xconnection,
                            ait_info,
                            no_of_app_types,
                            DVB_ALL_APPLICATIONS);
    }
    else
    {
        /* Invalid Serice ID */
        status = NOT_OK;
    }
    return(status);
}

