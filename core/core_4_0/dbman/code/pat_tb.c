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
*  Task/Module Name    :  DBManager: Program Association Table
*  File Name           :  pat_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  PAT initialisation and methods. PAT is acquired
*                         in every xconnection because it is different.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.24  $$Author:   prakashk  $$Date:   Jul 25 2007 12:49:40  $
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
#include "apievent.h"
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apisienq.h"


/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "coredbg.h"
#include "sienq.h"
#include "svmevent.h"
#ifdef SERVICE_GRP_DISCOVERY
#include "servgrp.h"
#endif /* SERVICE_GRP_DISCOVERY */
#include "ca_core.h"
/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "pmt_tb.h"
#include "schduler.h"
#include "freelist.h"
#include "coretask.h"
#include "pmt_st.h"
#include "dbman.h"

#ifdef ENABLE_SATCR_SUPPORT
#define MAX_PAT_TIMEOUT_COUNT (5)       /*since the PAT cycle time is 1 sec and SDTA cycle time is
                                          4.4 sec so we need to wait for 5(>4.4 sec) PAT time out in order to
                                          be in sync with SDTA */
#endif /* #ifdef ENABLE_SATCR_SUPPORT */

extern BOOLEAN IsTerrestrialService(XCONNECTION xconnection);
extern STATUS XCGetCurrentServiceRef(XCONNECTION xconnection, SERVICE_REF *service_ref);

static void ScheduleTablePAT(TABLE *self, XCONNECTION xconnection);
static void XconnectionDestroyedPAT(TABLE *self, XCONNECTION xconnection);
static void NewTransportStreamPAT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompletePAT(TABLE *self, SUB_TABLE *sub_table);
static TABLE *PatMatchTableId(USHORT table_id);
static void HandleServiceGroupDiscoveryPat(SUB_TABLE *sub_table,XCONNTYPE xconn_type);
#ifdef MFN_SCAN
static void HandleMFNPat(SUB_TABLE *sub_table,XCONNTYPE xconn_type,BOOLEAN *sch_pmt);
#endif /* #ifdef MFN_SCAN */

const TABLE_CLASS class_pat =
{
    InitialiseTable,
    ScheduleTablePAT,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyedPAT,
    NewTransportStreamPAT,
    SubTableCompletePAT,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    PatMatchTableId
};

/* program association table object instantiation */

TABLE table_pat =
{
    &class_pat,
    PAT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL,
    TRUE    /* negative filtering */
};


/*******************************************************************************
 *
 *  Function Name : NewTransportStreamPAT
 *  Description   : If new status in the Transport Stream, remove all the
 *                  PAT sections and re-schedule them again.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_pat
 *  Returns       : void
 *
 ******************************************************************************/
static void NewTransportStreamPAT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

#if  (!defined(CORE_CONFIG_OPEN_FILTER_PAT)  &&  !defined(MFN_SCAN))
    STATUS srvgrp_status = NOT_OK;
    XCONNTYPE xconn_type;
#endif  /* (!defined(CORE_CONFIG_OPEN_FILTER_PAT)  &&  !defined(MFN_SCAN)) */

#ifdef SERVICE_GRP_DISCOVERY
    SERVICE_REF  service_ref = {0};
    BOOLEAN vod_serive_reference = FALSE;

    service_ref = service_ref;      /* To resolve PCLint 715 */
    vod_serive_reference = vod_serive_reference;
#endif /*SERVICE_GRP_DISCOVERY*/


    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
        if((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
        {
            (*sub_table->class->FreeSections)(sub_table);

            if(transport_ref->valid)
            {
                (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
            }
            /* we can now use this free sub_table */
        }
        else
        {
            /* there is no sub_table instance for this X-Connection
            so we mmust Pop one from the free list stack */
            sub_table = (*free_pat_sub_tables.Pop)(&free_pat_sub_tables);
        }

        if (sub_table != NULL)
        {
           /*CQ:1281612 */
           /* Define OPEN_FILTER_PAT in core_libraries.mk if NORTH_AMERICAN_CABLE or DOGAN_FEATURES are defined in project */

#if defined(CORE_CONFIG_OPEN_FILTER_PAT) || defined(MFN_SCAN)

            st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
#else
            if((ExtractNetworkIdFromNitTable() != transport_ref->original_network_id) &&
                (transport_ref->valid == TRUE))
            {
                st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
            }
            else
            {
                srvgrp_status = XCGetXconnType(xconnection, &xconn_type);

                /* If this is for Service Group Discovery, we need to filter PAT without any extensions*/
                if(OK == srvgrp_status && XCONNTYPE_SERVICE_GROUP_DISCOVERY == xconn_type)
                {
                    st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                }
                else
                {
#ifdef SERVICE_GRP_DISCOVERY
/* If this is for Service Group Discovery, we need to filter PAT without any extensions
In this case we are using live xconnection to do service group discovery hence we need
to filter using extension none. */

                    if((OK == XCGetCurrentServiceRef(xconnection,&service_ref)) &&
                       (OK == CheckIfSerRefereciIsVODRef(&service_ref,&vod_serive_reference))&&
                       (XCONNTYPE_LIVE_VIEWING == xconn_type)&&
                       (TRUE==vod_serive_reference))
                    {
                        st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                    }
                    else
#endif/*SERVICE_GRP_DISCOVERY*/
                    {
                        st_extensions.table_id_extension_1 = transport_ref->transport_stream_id;
                        if(DBMAN_IsStepScanSearching() == TRUE)
                        {
                            st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                        }
/* BEGIN_IRIS_DATA */
/* PURPOSE: Enable PAT request without extensions for NULL consumer.
 * When enable PAT for NULL connection ts_id is not known so avoiding setting extensions
 * to avoid unnecessary PAT timedout*/
#ifdef IRIS_DATA
                        else if(XCONNTYPE_NULL_CONSUMER == xconn_type)
                        {
                            st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                        }
#endif
/*END_IRIS_DATA*/
                        else
                        {
                            st_extensions.sub_table_id_mask = EXTENSIONS_1;
                        }
                    }
                }
            }
#endif /* CORE_CONFIG_OPEN_FILTER_PAT */
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
            (*sub_table->class->SetXconnection)(sub_table, xconnection);

            AddSubTable(self, sub_table);

            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "NewTransportStreamPAT",
                              "XCONN_DBG - at[%u] NewTransportStreamPAT xconn %d mask %d ts id %d", OSTimeGet(),
                        xconnection,
                        st_extensions.sub_table_id_mask,
                        st_extensions.table_id_extension_1));
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompletePAT
 *  Description   : If new version, notify PMT. Reschedule the table.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_pat
 *  Returns       : void
 *
 ******************************************************************************/
static void SubTableCompletePAT(TABLE *self, SUB_TABLE *sub_table)
{
  /* The parameter self is unused, but it is passed in to maintain
     a common signature for the subTableComplete functions. */

    STATUS status = NOT_OK;
    XCONNTYPE xconn_type = XCONNTYPE_LIVE_VIEWING;
    SVM_PL_PAT_STATUS payload = {0};
    BOOLEAN sch_pmt = TRUE;/*By default we always schedule PMT*/
    BOOLEAN pmt_pid_found = TRUE;    /* Service Group Discovery */
    TRANSPORT_REF current_ts_ref = {0};
    PL_NEW_PAT_SUB_TABLE new_pat = {0};

#ifdef ENABLE_SATCR_SUPPORT
    TRANSPORT_REF actual_transport_ref = {0};
    static USHORT pat_timeout_count=0;
    BOOLEAN is_satcr_mode = FALSE;
#endif /* #ifdef ENABLE_SATCR_SUPPORT */


    status = XCGetXconnType(sub_table->xconnection, &xconn_type);

    if(OK == status && XCONNTYPE_SERVICE_GROUP_DISCOVERY == xconn_type)
    {
        if((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE))
        {
            payload.pat_status = PAT_TIMED_OUT;
        }
        else
        {
            payload.pat_status = PAT_ACQUIRED;
        }
        payload.xconnection = sub_table->xconnection;
        OSQEasyPost(&payload,sizeof(SVM_PL_PAT_STATUS), SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_PAT_STATUS);
    }
    else
    {

        HandleServiceGroupDiscoveryPat(sub_table,xconn_type);

#ifdef MFN_SCAN
        if(TRUE == IsTerrestrialService(sub_table->xconnection))
        {
            HandleMFNPat(sub_table,xconn_type,&sch_pmt);
        }
#endif /* MFN_SCAN */

        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "SubTableCompletePAT",
                          "CCA schedult_pmt %s", sch_pmt==TRUE?"TRUE":"FALSE"));

        if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
        {
            XCGetCurrentTransportRef((sub_table->xconnection), &current_ts_ref);
            new_pat.transport_stream_id = current_ts_ref.transport_stream_id;
            new_pat.version             = sub_table->version_number;
            if(DBMAN_IsStepScanSearching() == TRUE)
            {
                OSQEasyPostDlyLoop(NULL, 0, SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_NEW_PAT, DBM_API_WAIT_TICKS, DBM_API_TRY_TIMES);
                return;
            }
            OSQEasyPostDlyLoop(&new_pat,
                               sizeof(PL_NEW_PAT_SUB_TABLE),
                               APP_EV_QUEUE,
                               DBM_TASK,
                               APP_TASK,
                               EV_NEW_PAT_SUB_TABLE,
                               DBM_API_WAIT_TICKS,
                               DBM_API_TRY_TIMES);
            XCONN_LEVEL2_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompletePAT",
                               "xconn:%d; version:%d",
                               sub_table->xconnection, sub_table->version_number ));
#ifdef BOOTUP_PROFILING_ENABLED
        BOOTUP_DBG((INS_FILE_LINE, "SubTableCompletePAT","PAT update for Xconn:%d\n",sub_table->xconnection));
#endif

#ifdef ENABLE_SATCR_SUPPORT
            pat_timeout_count = 0;
#endif /* #ifdef ENABLE_SATCR_SUPPORT */

            /* notify PMT */
            if(TRUE == sch_pmt)
            {
                (*table_pmt.class->NewPat)((TABLE *)&table_pmt, (*sub_table->class->GetXconnection)(sub_table), &pmt_pid_found);
            }
            else
            {
                /*CQ894170*/
                (*table_pmt.class->PatInvalid)((TABLE *)&table_pmt, (*sub_table->class->GetXconnection)(sub_table));
            }

#ifdef RESCHEDULE_PAT_WHEN_SERVICE_PMT_NOT_FOUND
            if(FALSE == pmt_pid_found)
            {
                sub_table->priority = SYSTEM_PRIORITY;
            }
            else
            {
                sub_table->priority = HIGH_PRIORITY;
            }
#endif /*RESCHEDULE_PAT_WHEN_SERVICE_PMT_NOT_FOUND*/
        }

/*

   Please NOTE :- RESCHEDULE_PAT_WHEN_SERVICE_PMT_NOT_FOUND

In case of VOD we would be always getting PAT as soon as we tune to Edge Quam
 ____________           _________
|            |LAN CABLE|         |
|VOD PUMP    |-------> |Edge Quam|---> STB
|____________|         |_________|


VOD Pump :- Pumps the Transport stream which we have just purchased
Edge quam :- Device which converts IP data to Quam signal, generates PAT PMT Etc for Us

If there is a delay in transmitting data from VOD pump to EDGE quam (which is over IP and
we dont have any control over it :( )During this time EQUAM would be transmitting PAT
without a valid PMT for our service.

Hence we need to re-schedule PAT with System Priority to get PAT with valid PMT ASAP

*/
        if ((!(*sub_table->class->Status)(sub_table, ST_COMPLETE) &&
            ((*sub_table->class->GetFirstSection)(sub_table) == NULL)))
        {
            sub_table->priority = SYSTEM_PRIORITY;
            if(DBMAN_IsStepScanSearching() == TRUE)
            {
                OSQEasyPostDlyLoop(NULL, 0, SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_NEW_PAT_TIMEOUT, DBM_API_WAIT_TICKS, DBM_API_TRY_TIMES);
                return;
            }
#ifdef ENABLE_SATCR_SUPPORT
            is_satcr_mode = IsSwitchModeSATCR();

            if(is_satcr_mode)
            {
                XCGetCurrentTransportRef((sub_table->xconnection), &current_ts_ref);
                GetActualTransportRef((sub_table->xconnection), &actual_transport_ref);

                if((pat_timeout_count > MAX_PAT_TIMEOUT_COUNT) || ((current_ts_ref.original_network_id == actual_transport_ref.original_network_id) &&
                   (current_ts_ref.transport_stream_id == actual_transport_ref.transport_stream_id)))
                {
                    pat_timeout_count = 0;
                    NotifyPATTimedOut(sub_table->xconnection);
                }
                else
                {
                    pat_timeout_count++;
                }
            }
            else
#endif /* #ifdef ENABLE_SATCR_SUPPORT */
            {
                NotifyPATTimedOut(sub_table->xconnection);
            }
        }
#ifndef RESCHEDULE_PAT_WHEN_SERVICE_PMT_NOT_FOUND
        else if((*sub_table->class->Status)(sub_table, ST_COMPLETE))
        {
            sub_table->priority = HIGH_PRIORITY;
        }
#endif /*RESCHEDULE_PAT_WHEN_SERVICE_PMT_NOT_FOUND*/

    }
    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, sub_table->priority);
}

/*******************************************************************************
 *
 *  Function Name : HandleMFNPat
 *  Description   : This function gets the TSID from PAT and checks if this
 *                  Match with the TSID for current channel, if it doesnt
 *                  match notifies application of same
 *
 *  Parameters    : IN TABLE *self
 *                : IN XCONNTYPE xconn_type
 *                : OUT BOOLEAN *sch_pmt
 *
 *  Changes       : Scheduler queues and table_pat
 *  Returns       : None
 *
 ******************************************************************************/
#ifdef MFN_SCAN
static void HandleMFNPat(SUB_TABLE *sub_table,XCONNTYPE xconn_type,BOOLEAN *sch_pmt)
{
    SERVICE_REF  service_ref;
    STATUS status = NOT_OK;

    if(XCIsXconnPendingorMore(sub_table->xconnection) == TRUE)
    {
        status = XCGetServiceRef(sub_table->xconnection, &service_ref);

        if(OK == status)
        {
            /* Check for Live & Rec Xconn - as of now */
            if((XCONNTYPE_LIVE_VIEWING == xconn_type)
               || (XCONNTYPE_SCHEDULED_RECORD == xconn_type))
            {
                /*CQ894170*/
                if(CheckTSIDMismatch(sub_table->xconnection, &service_ref) == TRUE)
                {
                    /*Dont schedule the PMT further and show some other channel :(*/
                    *sch_pmt = FALSE;
                }
            }
        }
    }
}
#endif /* MFN_SCAN */

/*******************************************************************************
 *
 *  Function Name : HandleServiceGroupDiscoveryPat
 *  Description   : This function checks if we have tuned to First EQAM for doing
 *                  SGD for vod, if we are tuned it retrieves TS_ID from pat and
 *                  Notifies the same to application
 *
 *  Parameters    : IN TABLE *self
 *                : IN XCONNTYPE xconn_type
 *
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void HandleServiceGroupDiscoveryPat(SUB_TABLE *sub_table,XCONNTYPE xconn_type)
{
#ifdef SERVICE_GRP_DISCOVERY

    SERVICE_REF  service_ref;
    BOOLEAN vod_serive_reference = FALSE;
    SVM_PL_PAT_STATUS payload = {0};

    if((OK == XCGetCurrentServiceRef(sub_table->xconnection,&service_ref)) &&
       (OK == CheckIfSerRefereciIsVODRef(&service_ref,&vod_serive_reference))&&
       (XCONNTYPE_LIVE_VIEWING == xconn_type) &&
       (TRUE == vod_serive_reference))
    {
        payload.xconnection = sub_table->xconnection;

        if((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE))
        {
            payload.pat_status = PAT_TIMED_OUT;
            OSQEasyPost(&payload,sizeof(SVM_PL_PAT_STATUS), SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_PAT_STATUS);

        }
        else if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
        {

            if(OK == GetTsIdFromXconnection(sub_table->xconnection,&payload.vod_barker_ts_id))
            {
                payload.pat_status = PAT_ACQUIRED;
            }
            else
            {
                payload.pat_status = PAT_TIMED_OUT;
            }
            OSQEasyPost(&payload,sizeof(SVM_PL_PAT_STATUS), SVM_EV_QUEUE, DBM_TASK, SVM_TASK, SVM_EV_PAT_STATUS);

        }

    }
#endif /* SERVICE_GRP_DISCOVERY */
}
/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedPAT
 *  Description   : This function deschedule and free all PAT subtables with
 *                  the xconnection given as parameter.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler queues and table_pat
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnectionDestroyedPAT(TABLE *self, XCONNECTION xconnection)
{
  SUB_TABLE *sub_table;
  SUB_TABLE *next_sub_table;
  TID_EXTENSIONS tid_extensions;

  /* call the defaul destructor first */
  XconnectionDestroyed(self, xconnection);

  sub_table = self->sub_table;

  while(sub_table != NULL)
  {
    next_sub_table = (*sub_table->class->GetNextSubTable)(sub_table);

    if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
    {
      sub_table->class->GetExtensions(sub_table, &tid_extensions);

      sub_table = RemoveSubTable(self, &tid_extensions, xconnection);

      /* The subtable was already descheduled in ProcessXconnectionDestroyed */

      /* Clear all sub_table fields related to xconn, version numb, section numb */
      (*sub_table->class->FreeSections)(sub_table);
      sub_table->xconnection = XCONNECTION_INVALID;


      /* push the sub_table back onto the correct table stack */
      (*free_pat_sub_tables.Push)(&free_pat_sub_tables, sub_table);
    }

    sub_table = next_sub_table;
  }
}

/*******************************************************************************
 *
 *  Function Name : PatMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *PatMatchTableId(USHORT table_id)
{
    if(table_id == TID_PAT)
    {
        return(&table_pat);
    }

    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : ScheduleTablePAT
 *  Description   : Schedule the PAT subtables
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleTablePAT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}


