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
*  Task/Module Name    :  DBManager: PMT
*  File Name           :  pmt_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  PMT initialisation and table methods. PMT is acquired
*                         for every xconnections if the service monitor requests
*                         it selecting a service.
*                         PMTs, as well as PDTs and EIT-PFs can be requested
*                         from CASM so they have an special processing.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.29  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:24  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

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
#include "apixdbg.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "pmt_st.h"
#include "pmt_tb.h"


#ifdef HBBTV_AIT_SUPPORT
#include "ait_tb.h"
#endif /* HBBTV_AIT_SUPPORT */
#ifdef ENABLE_PMT_CACHING_SUPPORT
#include "dbconfig.h"
#endif /* ENABLE_PMT_CACHING_SUPPORT */

#define UNUSED_EXTENSION        0

static void ScheduleTablePMT(TABLE *self, XCONNECTION xconnection);
static void InitialiseTablePMT(TABLE *self);
static void NewTransportStreamPMT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void XconnectionCreatedPMT(TABLE *self, XCONNECTION xconnection);
static void XconnectionDestroyedPMT(TABLE *self, XCONNECTION xconnection);
static void SubTableCompletePMT(TABLE *self, SUB_TABLE *sub_table);
static void NewPat(TABLE *self, XCONNECTION xconnection, BOOLEAN *pmt_pid_found);
static STATUS EnableServicePMT(TABLE *self, USHORT service_id, SUB_TABLE_HANDLE *sub_table_handle, XCONNECTION xconnection);
static STATUS DisableServicePMT(TABLE *self, SUB_TABLE_HANDLE *sub_table_handle);
static void PatInvalid(TABLE *self, XCONNECTION xconnection);
static USHORT FindXconnectionSlot(TABLE *pmt, XCONNECTION xconnection);

void AssocSubTableToHandle(SUB_TABLE *sub_table, SUB_TABLE_HANDLE *sub_table_handle,
    SUB_TABLE_HANDLE *handles[]);
STATUS ReleaseSubTableFromHandle(SUB_TABLE_HANDLE* ClbckFn[], SUB_TABLE_HANDLE* FnSTAvailable);

static TABLE *PmtMatchTableId(USHORT table_id);

#ifdef ENABLE_PMT_CACHING_SUPPORT
static void AddCachedPMTSectionsInSubtableAndNotify(SUB_TABLE *sub_table, USHORT cache_index);
static void FreeCachedPMTSlot(USHORT cache_index, SUB_TABLE *sub_table);
static void CachePMTSections(SUB_TABLE *sub_table, USHORT cache_index, ULONG hash_key);
static void FreePMTSectionsIfNotInCache(XCONNECTION xconnection, SUB_TABLE *sub_table);
static void CachePMT(SUB_TABLE *sub_table);
static STATUS IsIPService(SUB_TABLE *sub_table, TRANSPORT_REF *current_transport_ref);

extern USHORT ExtractPmtSectionSize(UBYTE *p_section);
extern STATUS GetNwfDeliveryParams(SERVICE_REF *this_service_ref, IP_DELIVERY_DESC_EX *this_delivery_params);

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
static void NotifySubTableCompletePMT(SUB_TABLE * sub_table);

static CACHED_PMT_INFO f_Cached_PMT_Info = {0};
/* END_IRIS_LIVE_PMT_CACHE */

ULONG g_no_of_pmt_cached = 0;
static ULONG f_free_mem_available_for_pmt_cache = MEMORY_FOR_MAX_NUM_OF_PMT_TO_CACHE_IN_BYTES;
static PMT_CACHE_DATA f_pmt_cache_data[CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE];
#endif /* ENABLE_PMT_CACHING_SUPPORT */

const TABLE_CLASS_PMT class_pmt =
{
    InitialiseTablePMT,
    ScheduleTablePMT,
    DescheduleTable,
    XconnectionCreatedPMT,
    XconnectionDestroyedPMT,
    NewTransportStreamPMT,
    SubTableCompletePMT,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    NULL,               /* pid private to pmt sub-table */
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    PmtMatchTableId,
    NewPat,
    EnableServicePMT,
    DisableServicePMT,
    FindXconnectionSlot,
    PatInvalid
};

/* program map table object instantiation */

TABLE_PMT table_pmt =
{
    &class_pmt,
    PMT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL,
    TRUE,               /* negative filtering */
    {{NULL}},
    {FALSE},
    {XCONNECTION_INVALID}
};

static NotifySIAvailableCallback f_notifyNewPMTAvailableCallback;

/*******************************************************************************
 *
 *  Function Name : InitAllScheduledSubTable
 *  Description   : Initialise scheduled_sub_table entry of a xconn
 *                  the structures.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void InitAllScheduledSubTable(TABLE *self, USHORT xconn_index)
{
    UBYTE indx = 0;
    for(indx = 0; indx < MAX_PMT_SUBTABLE_PER_XCONN; indx++)
    {
        ((TABLE_PMT *)self)->scheduled_sub_table[xconn_index][indx] = NULL;
    }
}

/*******************************************************************************
 *
 *  Function Name : DescheduleAllScheduledSubTable
 *  Description   : Deschedule all subtables stored in scheduled_sub_table xconn index
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref
 *                  USHORT xconn_index : scheduled_sub_table index
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void DescheduleAllScheduledSubTable(TABLE *self, USHORT xconn_index)
{
    UBYTE indx = 0;

    PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DescheduleAllScheduledSubTable", "xconn_index = %d", xconn_index));

    for(indx = 0; indx < MAX_PMT_SUBTABLE_PER_XCONN; indx++)
    {
        if(((TABLE_PMT *)self)->scheduled_sub_table[xconn_index][indx] != NULL)
        {
            (void)(*self->acquisition_control->class->DescheduleSubTable)(((TABLE_PMT *)self)->scheduled_sub_table[xconn_index][indx]);
            ((TABLE_PMT *)self)->scheduled_sub_table[xconn_index][indx] = NULL;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : DescheduleScheduledSubTable
 *  Description   : Deschedule a given subtable stored in scheduled_sub_table xconn index
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref
 *                  USHORT xconn_index : scheduled_sub_table index
 *                  SUB_TABLE *sub_table : subtable to be descheduled
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void DescheduleScheduledSubTable(TABLE *self, USHORT xconn_index, SUB_TABLE *sub_table)
{
    UBYTE indx = 0;

    PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DescheduleScheduledSubTable", "xconn_index = %d", xconn_index));

    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    for(indx = 0; indx < MAX_PMT_SUBTABLE_PER_XCONN; indx++)
    {
        if(((TABLE_PMT *)self)->scheduled_sub_table[xconn_index][indx] == sub_table)
        {
            ((TABLE_PMT *)self)->scheduled_sub_table[xconn_index][indx] = NULL;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ScheduleSubTable
 *  Description   : Schedule a given subtable and store it in scheduled_sub_table xconn index
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref
 *                  USHORT xconn_index : scheduled_sub_table index
 *                  SUB_TABLE *sub_table : subtable to be scheduled
 *                  UBYTE priority : priority
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleSubTable(TABLE *self, USHORT xconn_index, SUB_TABLE *sub_table, UBYTE priority)
{
    UBYTE indx = 0;

    PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ScheduleSubTable", "xconn_index = %d", xconn_index));

    if((*self->acquisition_control->class->ScheduleSubTable)(sub_table, priority) == SCH_SUCCESSFULL)
    {
        for(indx = 0; indx < MAX_PMT_SUBTABLE_PER_XCONN; indx++)
        {
            if(((TABLE_PMT *)self)->scheduled_sub_table[xconn_index][indx] == NULL)
            {
                ((TABLE_PMT *)self)->scheduled_sub_table[xconn_index][indx] = sub_table;
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : MonitorSubTable
 *  Description   : Schedule a given subtable for monitoring
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref
 *                  USHORT xconn_index : scheduled_sub_table index
 *                  SUB_TABLE *sub_table : subtable to be scheduled
 *                  UBYTE priority : priority
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void MonitorSubTable(TABLE *self, USHORT xconn_index, SUB_TABLE *sub_table, UBYTE priority)
{
    PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ScheduleSubTable", "xconn_index = %d", xconn_index));

    /* Since this request for monitor, it is assumed that scheduled_sub_table is already having sub_table stored */
    (*self->acquisition_control->class->ScheduleSubTable)(sub_table, priority);
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamPMT
 *  Description   : Deschedule all PMT subtables of given xconnection, and free
 *                  the structures.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_pmt, scheduler...
 *  Returns       : None
 *
 ******************************************************************************/
static void NewTransportStreamPMT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    USHORT sub_table_index;

    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
        /* destruction of last TS stuff */
        LockTable(self, 0);
        sub_table = (*self->class->GetFirstSubTable)(self, xconnection);

        while(sub_table != NULL)
        {
#ifdef ENABLE_PMT_CACHING_SUPPORT
            FreePMTSectionsIfNotInCache(xconnection, sub_table);
#else
            (*sub_table->class->FreeSections)(sub_table);
#endif /* ENABLE_PMT_CACHING_SUPPORT */

            (*((SUB_TABLE_PMT *)sub_table)->class->ResetPid)(sub_table);
            sub_table = (*sub_table->class->GetNextXlink)(sub_table);
        }
        UnlockTable(self);

        /* deschedule currently allocated sub-table */
        if((sub_table_index = (((TABLE_PMT *)self)->class->FindSlot)(self, xconnection)) < MAX_OPEN_XCONNECTIONS)
        {
            if(transport_ref->valid)
            {
#ifdef ENABLE_DATA_SERVICE
                (void)DeScheduleAllDataServiceTables(xconnection);
#endif /* ENABLE_DATA_SERVICE */
                /* All subtables corresponds to this xconn needs to be descheduled */
                DescheduleAllScheduledSubTable(self,sub_table_index);
            }
            ((TABLE_PMT *)self)->pat_acquired[sub_table_index] = FALSE;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompletePMT
 *  Description   : CP This function is called when a sub_table has
 *                : completed, and it will schedule the next subtable
 *                : with a valid PID.
 *                  It notifies the service monitor if requested PMT
 *                  has arrived or it is not available.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_pmt
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompletePMT (TABLE * self, SUB_TABLE * sub_table)
{
    SUB_TABLE *sched_sub_table;
    XCONNECTION xconnection;
    USHORT sub_table_index;
#ifdef HBBTV_AIT_SUPPORT
    TID_EXTENSIONS pmt_tid_extensions;
#endif /* HBBTV_AIT_SUPPORT */

    TID_EXTENSIONS service_tid_extensions = {0, 0, 0, EXTENSIONS_NONE};

    UBYTE st_index = 0;
    UBYTE priority = SYSTEM_PRIORITY;
    UBYTE version_number = 0;

    NEG_FILT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompletePMT", "called"));

    if ((*sub_table->class->Status) (sub_table, ST_NEW_VERSION))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubTableCompletePMT"," @@PMON@@,trace,PMT Received, CCA conn,%d ver,%d", sub_table->xconnection, sub_table->version_number ));

#ifdef BOOTUP_PROFILING_ENABLED
    BOOTUP_DBG((INS_FILE_LINE, "SubTableCompletePMT","PMT update for Xconn:%d\n",sub_table->xconnection));
#endif
        MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 12", "PMT Received for xconn %u", sub_table->xconnection));
#ifdef ENABLE_PMT_CACHING_SUPPORT
        CachePMT(sub_table);
#endif /* ENABLE_PMT_CACHING_SUPPORT */

        /* CQ 884558 - Reset SUB_TABLE_PMT_PID_NOT_FOUND error here */
        for (st_index = 0; st_index < MAX_NUM_ST_CLBCK_FNS; st_index++)
        {
            if (((SUB_TABLE_PMT *)sub_table)->sub_table_handle[st_index])
            {
                ((SUB_TABLE_PMT *)sub_table)->sub_table_handle[st_index]->id &= ~SUB_TABLE_PMT_PID_NOT_FOUND;
            } /* end if */
        } /* end for loop */

        /* notify modules which have requested this table */
/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
#ifdef ENABLE_PMT_CACHING_SUPPORT
        NotifySubTableCompletePMT(sub_table);
#else
        SubTableAvailable (((SUB_TABLE_PMT *) sub_table)->sub_table_handle);
#endif
/* END_IRIS_LIVE_PMT_CACHE */

#ifdef HBBTV_AIT_SUPPORT
        /* Check for the presence of AIT information in the PMT */
        (*sub_table->class->GetExtensions)(sub_table, &pmt_tid_extensions);
        (*table_ait.class->NewPmt)((TABLE *)(void *)&table_ait,
                                    pmt_tid_extensions.table_id_extension_1,
                                    FALSE,
                                    (*sub_table->class->GetXconnection)(sub_table));
#endif /* HBBTV_AIT_SUPPORT */
    }
    else if ((*sub_table->class->Status) (sub_table, ST_UNAVAILABLE))
    {
        /* notify modules which have requested this table */
        SET_STATUS (sub_table->status, ST_MISSING);
        SubTableUnavailable (((SUB_TABLE_PMT *) sub_table)->sub_table_handle);

#ifdef HBBTV_AIT_SUPPORT
        /* Notify the Application Regarding PMT Collection failure */
        (*sub_table->class->GetExtensions)(sub_table, &pmt_tid_extensions);
        (*table_ait.class->NewPmt)((TABLE *)(void *)&table_ait,
                                    pmt_tid_extensions.table_id_extension_1,
                                    TRUE,
                                    (*sub_table->class->GetXconnection)(sub_table));
#endif /* HBBTV_AIT_SUPPORT */
    }

    sched_sub_table = sub_table;
    xconnection = (*sched_sub_table->class->GetXconnection) (sched_sub_table);

    if ((sub_table_index = (((TABLE_PMT *) self)->class->FindSlot) (self, xconnection)) < MAX_OPEN_XCONNECTIONS)
    {
#ifdef ENABLE_DATA_SERVICE
        if(TRUE == IsThisDataServiceId(sched_sub_table->table_id_extension_1) &&
          (STATUS_SET (sub_table->status, ST_NEW_VERSION))) /* PMT is recieved */
        {
            /* System priority is not required for data service pmt monitoring */
            priority = HIGH_PRIORITY;
        }
#endif /* ENABLE_DATA_SERVICE */

        MonitorSubTable(self, sub_table_index, sched_sub_table, priority);

        NEG_FILT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SubTableCompletePMT", "scheduled"));
    }

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
    (*sub_table->class->GetExtensions)(sub_table, &service_tid_extensions);
    if (f_notifyNewPMTAvailableCallback != NULL)
    {
        (*f_notifyNewPMTAvailableCallback)(PMT, xconnection);
    }
/*END_IRIS_DATA_SER_DISCOVERY */
}

/*CQ894170*/
/*******************************************************************************
 *
 *  Function Name : PatInvalid
 *  Description   : This function is called when a new version of the PAT
 *                  arrives and the TSID in PAT doesnot match with the TSID for the tuned service
 *                  or the service there is a request tune to.
 *  Parameters    : TABLE *self, XCONNECTION xconnection
 *  Changes       : table_pmt
 *  Returns       : None.
 *
 ******************************************************************************/
static void PatInvalid(TABLE *self, XCONNECTION xconnection)
{
    USHORT sub_table_index;
    if((sub_table_index = (((TABLE_PMT *)self)->class->FindSlot)(self, xconnection)) < MAX_OPEN_XCONNECTIONS)
    {
      ((TABLE_PMT *)self)->pat_acquired[sub_table_index] = FALSE;
    }
}

/*******************************************************************************
 *
 *  Function Name : NewPat
 *  Description   : This function is called when a new version of the PAT
 *                  arrives. Check if the PMTs which are being acquired have
 *                  a reference in the new PAT. Deschedule the PMT currently
 *                  being acquired and re-schedule again the first valid PMT.
 *
 *  Parameters    : TABLE *self, XCONNECTION xconnection, BOOLEAN *pmt_pid_found
 *  Changes       : table_pmt, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewPat(TABLE *self, XCONNECTION xconnection, BOOLEAN *pmt_pid_found)
{
    SUB_TABLE *sub_table;
    USHORT sub_table_index;
    USHORT st_index = 0;
#ifdef ENABLE_PMT_CACHING_SUPPORT
    UBYTE key[20] = {0};
    STATUS pmtcache_status = NOT_OK;
    USHORT cache_index = 0;
    ULONG hash_key = 0;
    TRANSPORT_REF current_transport_ref = {0};
    XCONNTYPE xconn_type = (XCONNTYPE)0xFF;
#endif /* ENABLE_PMT_CACHING_SUPPORT */

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewPat","XCONN_LEVEL1_DBG - at[%u] NewPat xconn %d", OSTimeGet(), xconnection ));

    if(pmt_pid_found != NULL)
    {
        *pmt_pid_found = TRUE;
    }
    if((sub_table_index = (((TABLE_PMT *)self)->class->FindSlot)(self, xconnection)) < MAX_OPEN_XCONNECTIONS)
    {
        /* deschedule currently allocated sub-table */
        /* All subtables corresponds to this xconn needs to be descheduled */
        DescheduleAllScheduledSubTable(self,sub_table_index);

        LockTable(self, 0);

        /* start of linked list */
        /* traverse the linked list and clear all of the PMT sections */
        sub_table = (*self->class->GetFirstSubTable)(self, xconnection);

        while(sub_table != NULL)       /* update each sub-tables pid */
        {
#ifdef ENABLE_PMT_CACHING_SUPPORT
            if (XCGetXconnType(xconnection, &xconn_type) == OK)
            {
                if (xconn_type == XCONNTYPE_LIVE_VIEWING)
                {
                    if(CurrentTransportReference(&current_transport_ref, xconnection))
                    {
                        /* Don't cache PMT for CABLE VOD,IP vod services & HTTP TS streaming(CQ 981580) */
                        if(NOT_OK == IsIPService(sub_table, &current_transport_ref))
                        {
                            sprintf((char *)key, "%u,%u,%u", sub_table->table_id_extension_1, current_transport_ref.transport_stream_id,current_transport_ref.original_network_id);
                            hash_key = GenerateHashKey(key, strlen((char *)key));

                            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewPat", "Search Serv in Cache (%u,%u,%u) hashkey(%lu) ST_Status(%x)",
                                sub_table->table_id_extension_1,
                                current_transport_ref.transport_stream_id,
                                current_transport_ref.original_network_id,
                                hash_key,
                                sub_table->status));
                            pmtcache_status = CheckPMTSectionAvailableInCache(f_pmt_cache_data, hash_key, &cache_index);
                        }
                    }
                }
            }
#endif /* ENABLE_PMT_CACHING_SUPPORT */

            (*((SUB_TABLE_PMT *)sub_table)->class->SetPid)(sub_table);
            if(!(*sub_table->class->Status)(sub_table, ST_VALID_PID))
            {
                if(pmt_pid_found != NULL)
                {
                    *pmt_pid_found = FALSE;
                }
#ifdef ENABLE_PMT_CACHING_SUPPORT
                if (pmtcache_status == OK)
                {
                    /* Current service reference found in PMT cache, But not in PAT. Free the PMT cache slot */
                    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewPat", "Serv Ref found in cache and NOT in PAT, Free the cache slot!!!!!"));
                    FreeCachedPMTSlot(cache_index, sub_table);
                    RESET_STATUS(sub_table->status, ST_CACHE);

                    sub_table->section_count = 0;
                    sub_table->section = NULL;
                    sub_table->version_number = 0;

                    SET_STATUS(sub_table->status, ST_EMPTY);
                    RESET_STATUS(sub_table->status, ST_COMPLETE);
                    RESET_STATUS(sub_table->status, ST_NEW_VERSION);
                }
                else
                {
                    (*sub_table->class->FreeSections)(sub_table);
                }
#else
                PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewPat", "PMT conn %d not in PAT", xconnection));
                (*sub_table->class->FreeSections)(sub_table);
#endif /* ENABLE_PMT_CACHING_SUPPORT */

                /* CQ 884558 - If PMT PID is not found in PAT,
                    Update the PMT handle as PMT PID NOT FOUND */
                for (st_index = 0; st_index < MAX_NUM_ST_CLBCK_FNS; st_index++)
                {
                    if (((SUB_TABLE_PMT *)sub_table)->sub_table_handle[st_index])
                    {
                        ((SUB_TABLE_PMT *)sub_table)->sub_table_handle[st_index]->id |= SUB_TABLE_PMT_PID_NOT_FOUND;
                    } /* end if */
                } /* end for loop */

                SubTableUnavailable(((SUB_TABLE_PMT *)sub_table)->sub_table_handle);
            }
            sub_table = (*sub_table->class->GetNextXlink)(sub_table);
        }
        UnlockTable(self);

        sub_table = (*self->class->GetFirstSubTable)(self, xconnection);

        /* locate pmt with valid pid */
        while(sub_table != NULL)
        {
            if((*sub_table->class->Status)(sub_table, ST_VALID_PID))
            {
#ifdef ENABLE_PMT_CACHING_SUPPORT
                if ((pmtcache_status == OK) && (!STATUS_SET(sub_table->status, ST_COMPLETE)))
                {
                    /* Add cached PMT sections in SUB_TABLE_PMT and notify respective modules which requested PMT section */
                    AddCachedPMTSectionsInSubtableAndNotify(sub_table, cache_index);
                }
                else
                {
                    RESET_STATUS(sub_table->status, ST_CACHE);
                }
#endif /* ENABLE_PMT_CACHING_SUPPORT */

                ScheduleSubTable(self, sub_table_index, sub_table, SYSTEM_PRIORITY);
            }
            sub_table = (*sub_table->class->GetNextXlink)(sub_table);
        }
        ((TABLE_PMT *)self)->pat_acquired[sub_table_index] = TRUE;
    }
}

/*******************************************************************************
 *
 *  Function Name : EnableServicePMT
 *  Description   : Request the acquisition of the PMT of the given service_id
 *
 *  Parameters    : TABLE *self, USHORT service_id, XCONNECTION xconnection
 *  Changes       : table_pmt, scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServicePMT(TABLE *self, USHORT service_id, SUB_TABLE_HANDLE *sub_table_handle, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions;
    STATUS status = PMT_SERVICE_ENABLED;
    USHORT sub_table_index;
#ifdef ENABLE_PMT_CACHING_SUPPORT
    UBYTE key[20] = {0};
    STATUS pmtcache_status = NOT_OK;
    USHORT cache_index = 0;
    ULONG hash_key = 0;
    TRANSPORT_REF current_transport_ref = {0};
    XCONNTYPE xconn_type      = (XCONNTYPE)0xFF;

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
    UBYTE    pmt_section_ver  = 0xFF;
    UBYTE   *pui8section      = NULL;
/* END_IRIS_LIVE_PMT_CACHE */

#endif /* ENABLE_PMT_CACHING_SUPPORT */

    st_extensions.table_id_extension_1 = service_id;
    st_extensions.sub_table_id_mask = EXTENSIONS_1;

    sub_table = GetSubTable(self, &st_extensions, xconnection);

    if(sub_table == NULL)
    {
        PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServicePMT", "EnableService conn %d - subtable NULL", xconnection));
        if((sub_table = (*free_pmt_sub_tables.Pop)(&free_pmt_sub_tables)) != NULL)
        {
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
            (*sub_table->class->SetXconnection)(sub_table, xconnection);

            AssocSubTableToHandle(sub_table, sub_table_handle, ((SUB_TABLE_PMT *)sub_table)->sub_table_handle);
            AddSubTable(self, sub_table);
            /* update pid */
            (*((SUB_TABLE_PMT *)sub_table)->class->SetPid)(sub_table);

            if((sub_table_index = (((TABLE_PMT *)self)->class->FindSlot)(self, xconnection)) < MAX_OPEN_XCONNECTIONS)
            {
#ifdef ENABLE_PMT_CACHING_SUPPORT
                if (XCGetXconnType(xconnection, &xconn_type) == OK)
                {
                    if (xconn_type == XCONNTYPE_LIVE_VIEWING)
                    {
                        if(CurrentTransportReference(&current_transport_ref, xconnection))
                        {
                            /* Don't cache PMT for CABLE VOD,IP vod services & HTTP TS streaming(CQ 981580) */
                            if(NOT_OK == IsIPService(sub_table, &current_transport_ref))
                            {
                                sprintf((char *)key, "%u,%u,%u", sub_table->table_id_extension_1, current_transport_ref.transport_stream_id,current_transport_ref.original_network_id);
                                hash_key = GenerateHashKey(key, strlen((char *)key));
                                PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableServicePMT", "Search Serv in Cache (%u,%u,%u) hashkey(%lu)",
                                    sub_table->table_id_extension_1,
                                    current_transport_ref.transport_stream_id,
                                    current_transport_ref.original_network_id,
                                    hash_key));

                                pmtcache_status = CheckPMTSectionAvailableInCache(f_pmt_cache_data, hash_key, &cache_index);

                                if (pmtcache_status == OK)
                                {
                                    /* Add cached PMT sections in SUB_TABLE_PMT and notify respective modules which requested PMT section */
                                    AddCachedPMTSectionsInSubtableAndNotify(sub_table, cache_index);

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
                                    f_Cached_PMT_Info.isNotified  = TRUE;

                                    if ( sub_table->section != NULL )
                                    {
                                        pui8section = (*sub_table->section->class->GetSectionData)(sub_table->section);
                                        pmt_section_ver = ExtractPmtVersion(pui8section);
                                    }

                                    f_Cached_PMT_Info.pmt_version = pmt_section_ver;
/* END_IRIS_LIVE_PMT_CACHE */

                                }
                                else
                                {

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
                                    f_Cached_PMT_Info.isNotified  = FALSE;
                                    f_Cached_PMT_Info.pmt_version = 0XFF;
/* END_IRIS_LIVE_PMT_CACHE */

                                    RESET_STATUS(sub_table->status, ST_CACHE);
                                }
                            }
                        }
                    }
                }
#endif /* ENABLE_PMT_CACHING_SUPPORT */

                /* schedule if no other currently scheduled */
                if(((TABLE_PMT *)self)->pat_acquired[sub_table_index] == TRUE)
                {
                    if((*sub_table->class->Status)(sub_table, ST_VALID_PID))
                    {
                        ScheduleSubTable(self, sub_table_index, sub_table, SYSTEM_PRIORITY);
                    }
                    else
                    {
#ifdef ENABLE_PMT_CACHING_SUPPORT
                        if (pmtcache_status == OK) /* Free the service(not in PAT) from cache, only if that service is available in cache */
                        {
                            /* Current service reference found in PMT cache, But not in PAT. Free the PMT cache slot */
                            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableServicePMT", "Serv Ref found in cache and NOT in PAT, Free the cache slot!!!!!"));
                            FreeCachedPMTSlot(cache_index, sub_table);
                            RESET_STATUS(sub_table->status, ST_CACHE);
                        }
#endif /* ENABLE_PMT_CACHING_SUPPORT */
                        sub_table_handle->id |= SUB_TABLE_ERROR;
                        if (sub_table_handle->FnSTAvailable)
                        {
                            sub_table_handle->FnSTAvailable((HANDLE)sub_table_handle->id);
                        }
                    }
                }
            }
        }
        else
        {
            status = PMT_MAX_SERVICES_ENABLED;
        }
    }
    else
    {
        PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServicePMT", "EnableService conn %d - %d, %d, %d", xconnection, sub_table->table_id_extension_1, sub_table->table_id_extension_2, sub_table->table_id_extension_3));
        AssocSubTableToHandle(sub_table, sub_table_handle, ((SUB_TABLE_PMT *)sub_table)->sub_table_handle);
        if ((sub_table->section != NULL) &&
            (sub_table->section_count ==
            (*sub_table->section->class->GetLastSectionNumber)(sub_table->section) + 1))
        {
            sub_table_handle->id |= SUB_TABLE_AVAILABLE;
            if (sub_table_handle->FnSTAvailable)
            {
                sub_table_handle->FnSTAvailable((HANDLE)sub_table_handle->id);
            }
        }
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : DisableServicePMT
 *  Description   : Disable the acquisition of the PMT of the given service_id
 *
 *  Parameters    : TABLE *self, USHORT service_id, XCONNECTION xconnection
 *  Changes       : table_pmt, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServicePMT(TABLE *self, SUB_TABLE_HANDLE *sub_table_handle)
{
    SUB_TABLE *sub_table;
    STATUS status = PMT_SERVICE_DISABLED;
    USHORT sub_table_index;
    XCONNECTION xconnection = XCONNECTION_INVALID;

    if ((sub_table = sub_table_handle->sub_table) != NULL)
    {
        PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableServicePMT", "%d, %d, %d", sub_table->table_id_extension_1, sub_table->table_id_extension_2, sub_table->table_id_extension_3));
        if (ReleaseSubTableFromHandle(((SUB_TABLE_PMT *)sub_table)->sub_table_handle, sub_table_handle) ==
            FREE_OF_DEPENDENCIES)
        {
            /* Get the xconnection before pushing the subtable */
            xconnection = (*sub_table->class->GetXconnection)(sub_table);
            sub_table_index= (((TABLE_PMT *)self)->class->FindSlot)(self, xconnection);

            RemoveThisSubTable(NULL, sub_table);

            /* deschedule if currently scheduled */
            DescheduleScheduledSubTable(self, sub_table_index, sub_table);

#ifdef ENABLE_PMT_CACHING_SUPPORT
            FreePMTSectionsIfNotInCache(xconnection, sub_table);
#else
            (*sub_table->class->FreeSections)(sub_table);
#endif /* ENABLE_PMT_CACHING_SUPPORT */
            (*free_pmt_sub_tables.Push)(&free_pmt_sub_tables, sub_table);

            /* Since disable is required for a subtable, descheduling that subtable is enough */
        }
    }
    else
    {
        PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableServicePMT", "sub_table NULL"));
        status = PMT_SERVICE_NOT_ENABLED;
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : FindXconnectionSlot
 *  Description   : This function will find the xconnection to slot
 *                : which has already been allocated.
 *
 *  Parameters    : TABLE_PMT *self
 *                : XCONNECTION xconnection
 *  Changes       : None.
 *  Returns       : USHORT (slot)
 *
 ******************************************************************************/
static USHORT FindXconnectionSlot(TABLE *self, XCONNECTION xconnection)
{
    USHORT i;

    for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
    {
        if(((TABLE_PMT *)self)->xconnection[i] == xconnection)
            break;
    }
    return(i);
}


/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedPMT
 *  Description   : This function deschedule and free all PMT subtables with
 *                    the xconnection given as parameter.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler queues and table_pmt
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnectionDestroyedPMT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    SUB_TABLE *next_sub_table;
    TID_EXTENSIONS tid_extensions;
    USHORT i = 0;

    /* Destroy the table specific data */
    if((i = (((TABLE_PMT *)self)->class->FindSlot)(self, xconnection)) < MAX_OPEN_XCONNECTIONS)
    {
#ifdef ENABLE_DATA_SERVICE
        (void)DeScheduleAllDataServiceTables(xconnection);
#endif /* ENABLE_DATA_SERVICE */
        /* All scheduled_subtables corresponds to this xconn needs to be initialised */
        InitAllScheduledSubTable(self,i);

        ((TABLE_PMT *)self)->pat_acquired[i] = FALSE;
        ((TABLE_PMT *)self)->xconnection[i] = XCONNECTION_INVALID;
    }

    /* Deschedule and free subtables */
    sub_table = self->sub_table;
    while(sub_table != NULL)
    {
        next_sub_table = (*sub_table->class->GetNextSubTable)(sub_table);

        if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
            sub_table->class->GetExtensions(sub_table, &tid_extensions);

            sub_table = RemoveSubTable(self, &tid_extensions, xconnection);

            /* The subtable was already descheduled in ProcessXconnectionDestroyed */

            /* Free handlers */
            for (i = 0; i < MAX_NUM_ST_CLBCK_FNS; i++)
            {
                if (((SUB_TABLE_PMT *)sub_table)->sub_table_handle[i])
                {
                    /* Relinquish sub_table handle */
                    FREE_HANDLE(((SUB_TABLE_PMT *)sub_table)->sub_table_handle[i]);
                    ((SUB_TABLE_PMT *)sub_table)->sub_table_handle[i]->sub_table = NULL;
                    ((SUB_TABLE_PMT *)sub_table)->sub_table_handle[i]->FnSTAvailable = NULL;
                    ((SUB_TABLE_PMT *)sub_table)->sub_table_handle[i] = NULL;
                }
            }

#ifdef ENABLE_PMT_CACHING_SUPPORT
            FreePMTSectionsIfNotInCache(xconnection, sub_table);
#else
            /* Clear all sub_table fields related to xconn, version numb, section numb */
            (*sub_table->class->FreeSections)(sub_table);
#endif /* ENABLE_PMT_CACHING_SUPPORT */
            sub_table->xconnection = XCONNECTION_INVALID;
            memset(((SUB_TABLE_PMT *)sub_table)->sub_table_handle, 0,
                MAX_NUM_ST_CLBCK_FNS * sizeof(*((SUB_TABLE_PMT *)sub_table)->sub_table_handle));

            /* push the sub_table back onto the correct table stack */
            (*free_pmt_sub_tables.Push)(&free_pmt_sub_tables, sub_table);
        }

        sub_table = next_sub_table;
    }
}


/*******************************************************************************
 *
 *  Function Name : XconnectionCreatedPMT
 *  Description   : This function will create a reference for the X-Connections
 *                : PAT reception status.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : table_pmt
 *  Returns       : none
 *
 ******************************************************************************/
static void XconnectionCreatedPMT(TABLE *self, XCONNECTION xconnection)
{
    USHORT i = 0;

    XconnectionCreated(self, xconnection);    /* call generic method */

    for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
    {
        if(((TABLE_PMT *)self)->xconnection[i] == XCONNECTION_INVALID)
        {
            ((TABLE_PMT *)self)->xconnection[i] = xconnection;
            break;
        }
    }
}



/*******************************************************************************
 *
 *  Function Name : InitialiseTablePMT
 *  Description   : This function will initialise the PMT table and its
 *                : table specific data.
 *
 *  Parameters    : TABLE *self
 *
 *  Changes       : table_pmt
 *  Returns       : none
 *
 ******************************************************************************/
static void InitialiseTablePMT(TABLE *self)
{
    USHORT i = 0;

    InitialiseTable(self);

    for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
    {

        InitAllScheduledSubTable(self, i);
        ((TABLE_PMT *)self)->pat_acquired[i] = FALSE;
        ((TABLE_PMT *)self)->xconnection[i] = XCONNECTION_INVALID;
    }
}


/*******************************************************************************
 *
 *  Function Name : AssocSubTableToHandle
 *  Description   : Locate an empty handle in given array and assign given
 *                  subtable to that handle.
 *  Parameters    : SUB_TABLE *sub_table, SUB_TABLE_HANDLE *sub_table_handle,
 *                    SUB_TABLE_HANDLE *handles[]
 *
 *  Changes       : given handle array
 *  Returns       : none
 *
 ******************************************************************************/
void AssocSubTableToHandle(SUB_TABLE *sub_table, SUB_TABLE_HANDLE *sub_table_handle,
    SUB_TABLE_HANDLE *handles[])
{
    int i;

    for (i = 0; i < MAX_NUM_ST_CLBCK_FNS; i++)
    {
        if (handles[i] == NULL)
        {
            handles[i] = sub_table_handle; /* assign function at earliest empty slot */
            break;
        }
    }
    sub_table_handle->sub_table = sub_table;
}


/*******************************************************************************
 *
 *  Function Name : ReleaseSubTableFromHandle
 *  Description   : Free given handle in given handle-array.
 *  Parameters    : SUB_TABLE_HANDLE* handles[],
 *                    SUB_TABLE_HANDLE* sub_table_handle
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ReleaseSubTableFromHandle(SUB_TABLE_HANDLE* handles[],
    SUB_TABLE_HANDLE* sub_table_handle)
{
    int i;
    STATUS status = FREE_OF_DEPENDENCIES;

    for (i = 0; i < MAX_NUM_ST_CLBCK_FNS; i++)
    {
        if (handles[i])
        {
            if (handles[i] == sub_table_handle)
            {
                sub_table_handle->id = 0; /* relinquish sub-table handle */
                handles[i] = NULL;
                /* NO BREAK in case multiple instances of FnSTAvailable */
            }
            else
            {
                status = DEPENDENCY_ON_SUB_TABLE;
            }
        }

    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : PmtMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *PmtMatchTableId(USHORT table_id)
{
    if(table_id == TID_PMT)
    {
        return((TABLE*)&table_pmt);
    }

    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : ScheduleTablePMT
 *  Description   : Schedule the PMT subtables
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleTablePMT(TABLE *self, XCONNECTION xconnection)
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


#ifdef ENABLE_PMT_CACHING_SUPPORT
/*******************************************************************************
 *
 *  Function Name : AllocateSlotToCachePMT
 *  Description   : Search in PMT_CACHE_DATA for the requested hash_key(SERVICE_REF) and allocate new PMT cache slot to store the
 *                  PMT sections.
 *  Parameters    : PMT_CACHE_DATA *pmt_cache, ULONG hash_key, USHORT *cache_index
 *  Changes       : PMT_CACHE_DATA
 *  Returns       : USHORT (cache_index)
 *
 ******************************************************************************/
STATUS AllocateSlotToCachePMT(PMT_CACHE_DATA *pmt_cache, ULONG hash_key, USHORT *cache_index)
{
    ULONG mid = 0;
    ULONG low = 0;
    ULONG high = 0;
    STATUS status = NOT_OK;
    PMT_CACHE_DATA pmt_cache_temp[CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE];

    memset((void*)pmt_cache_temp, 0, sizeof(PMT_CACHE_DATA) * CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE);

    if(g_no_of_pmt_cached < CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE)
    {
        if(g_no_of_pmt_cached == 0)
        {
            g_no_of_pmt_cached++;
            *cache_index = 0;
            status = OK;
            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AllocateSlotToCachePMT", "PMT cache slot is available... C_Index(%u) No_Of_pmt_cached(%lu)",
                *cache_index,
                g_no_of_pmt_cached));
            return status;
        }
        else if(g_no_of_pmt_cached == 1)
        {
            if(hash_key > pmt_cache[0].hash_key)
            {
                g_no_of_pmt_cached++;
                *cache_index = 1;
                status = OK;
            }
            else
            {
                memcpy(&pmt_cache[1], &pmt_cache[0], sizeof(pmt_cache[0]));
                g_no_of_pmt_cached++;
                *cache_index = 0;
                status = OK;
            }

            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AllocateSlotToCachePMT", "PMT cache slot is available... C_Index(%u) No_Of_pmt_cached(%lu)",
                *cache_index,
                g_no_of_pmt_cached));
            return status;
        }

        high = g_no_of_pmt_cached - 1;
        while(TRUE)
        {
            mid = (low + high)/2;

            if(mid == high)
            {
                if(hash_key > pmt_cache[high].hash_key)
                {
                    if(high == (g_no_of_pmt_cached -1))
                    {
                        g_no_of_pmt_cached++;
                        *cache_index = high + 1;
                        status = OK;
                        break;
                    }
                    else
                    {
                        /* Sort the PMT_CACHE_DATA structure in ascending order of Hash Key */
                        memmove(pmt_cache_temp, &pmt_cache[high + 1], ((g_no_of_pmt_cached - (high + 1)) * sizeof(pmt_cache[0])));
                        memmove(&pmt_cache[high + 2], pmt_cache_temp, ((g_no_of_pmt_cached - (high + 1)) * sizeof(pmt_cache[0])));
                        memset(pmt_cache_temp, 0, ((g_no_of_pmt_cached - (high + 1)) * sizeof(pmt_cache[0])));
                        g_no_of_pmt_cached++;
                        *cache_index = high + 1;
                        status = OK;
                        break;
                    }
                }

                if(hash_key < pmt_cache[high].hash_key)
                {
                    /* Sort the PMT_CACHE_DATA structure in ascending order of Hash Key */
                    memmove(pmt_cache_temp, &pmt_cache[high], ((g_no_of_pmt_cached - high) * sizeof(pmt_cache[0])));
                    memmove(&pmt_cache[high + 1], pmt_cache_temp, ((g_no_of_pmt_cached - high) * sizeof(pmt_cache[0])));
                    memset(pmt_cache_temp, 0, ((g_no_of_pmt_cached - high) * sizeof(pmt_cache[0])));
                    g_no_of_pmt_cached++;
                    *cache_index = high;
                    status = OK;
                    break;
                }
            }

            if(mid == low)
            {
                if((hash_key > pmt_cache[low].hash_key) && (hash_key < pmt_cache[high].hash_key))
                {
                    /* Sort the PMT_CACHE_DATA structure in ascending order of Hash Key */
                    memmove(pmt_cache_temp, &pmt_cache[low + 1], ((g_no_of_pmt_cached - (low + 1)) * sizeof(pmt_cache[0])));
                    memmove(&pmt_cache[low + 2], pmt_cache_temp, ((g_no_of_pmt_cached - (low + 1)) * sizeof(pmt_cache[0])));
                    memset(pmt_cache_temp, 0, ((g_no_of_pmt_cached - (low + 1)) * sizeof(pmt_cache[0])));
                    g_no_of_pmt_cached++;
                    *cache_index = low + 1;
                    status = OK;
                    break;
                }

                /*
                 * If low equal to mid and i/p hashkey is greater than low and high hashkey and we need to sort it
                 * if we need to insert it inbetween.
                 */
                if((hash_key > pmt_cache[low].hash_key) && (hash_key > pmt_cache[high].hash_key) && (g_no_of_pmt_cached != (high+1)))
                {
                    /* Sort the PMT_CACHE_DATA structure in ascending order of Hash Key */
                    memmove(pmt_cache_temp, &pmt_cache[high + 1], ((g_no_of_pmt_cached - (high + 1)) * sizeof(pmt_cache[0])));
                    memmove(&pmt_cache[high + 2], pmt_cache_temp, ((g_no_of_pmt_cached - (high + 1)) * sizeof(pmt_cache[0])));
                    memset(pmt_cache_temp, 0, ((g_no_of_pmt_cached - (high + 1)) * sizeof(pmt_cache[0])));
                    g_no_of_pmt_cached++;
                    *cache_index = high + 1;
                    status = OK;
                    break;
                }

                if((hash_key > pmt_cache[low].hash_key) && (hash_key > pmt_cache[high].hash_key))
                {
                    g_no_of_pmt_cached++;
                    *cache_index = high + 1;
                    status = OK;
                    break;
                }

                if(hash_key < pmt_cache[low].hash_key)
                {
                    /* Sort the PMT_CACHE_DATA structure in ascending order of Hash Key */
                    memmove(pmt_cache_temp, &pmt_cache[low], ((g_no_of_pmt_cached - low) * sizeof(pmt_cache[0])));
                    memmove(&pmt_cache[low + 1], pmt_cache_temp, ((g_no_of_pmt_cached - low) * sizeof(pmt_cache[0])));
                    memset(pmt_cache_temp, 0, ((g_no_of_pmt_cached - low) * sizeof(pmt_cache[0])));
                    g_no_of_pmt_cached++;
                    *cache_index = low;
                    status = OK;
                    break;
                }
            }

            if (hash_key < pmt_cache[mid].hash_key)
            {
                high = mid - 1;
            }
            else if(hash_key > pmt_cache[mid].hash_key)
            {
                low = mid + 1;
            }
        }
    }
    else if(g_no_of_pmt_cached == CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE)
    {
        /*
         * As of now, assign the first cache slot to store the PMT section, if no.of pmt cached reaches to MAX number of PMT to be cached.
         * Later, if all pmt cache slot is full, the slot to be assigned should be LRU(Least recently Used) slot.
         */
        *cache_index = 0;
        status = NOT_OK;
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AllocateSlotToCachePMT", "PMT cache slots are full!!!!!!! C_Index(%u) No_Of_pmt_cached(%lu)",
            *cache_index,
            g_no_of_pmt_cached));
    }
    else
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AllocateSlotToCachePMT", "PMT cache slot Errorrrrrrr!!!!!!!No_Of_pmt_cached(%lu) MaxPmtToCache[%d] MemAllocforCache[%d]",
            g_no_of_pmt_cached,
            CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE,
            MEMORY_FOR_MAX_NUM_OF_PMT_TO_CACHE_IN_BYTES));
    }

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AllocateSlotToCachePMT", "PMT cache slot is available... C_Index(%u) No_Of_pmt_cached(%lu) (l=%lu,h=%lu,m=%lu) I/PHash(%lu) hash(l=%lu,h=%lu,m=%lu)",
        *cache_index,
        g_no_of_pmt_cached,
        low,
        high,
        mid,
        hash_key,
        pmt_cache[low].hash_key,
        pmt_cache[high].hash_key,
        pmt_cache[mid].hash_key));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CheckPMTSectionAvailableInCache
 *  Description   : To search f_pmt_data for the requested hash_key (SERVICE_REF)
 *  Parameters    : PMT_CACHE_DATA* pmt_cache, ULONG hash_key, USHORT *cache_index
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CheckPMTSectionAvailableInCache(PMT_CACHE_DATA* pmt_cache, ULONG hash_key, USHORT *cache_index)
{
    ULONG low = 0;
    ULONG high = 0;
    ULONG mid = 0;
    STATUS status = NOT_OK;

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckPMTSectionAvailableInCache", "I/PHash[%lu] TotPmtCached[%lu] MaxPmtToCache[%d] MemAllocforCache[%d]",
        hash_key,
        g_no_of_pmt_cached,
        CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE,
        MEMORY_FOR_MAX_NUM_OF_PMT_TO_CACHE_IN_BYTES));

    if(g_no_of_pmt_cached >= 1)
    {
        high = g_no_of_pmt_cached - 1;

        while(TRUE)
        {
            mid = (low + high)/2;

            if(hash_key == pmt_cache[low].hash_key)
            {
                status = OK;
                *cache_index = low;
                break;
            }

            if(hash_key == pmt_cache[high].hash_key)
            {
                status = OK;
                *cache_index = high;
                break;
            }

            if(hash_key == pmt_cache[mid].hash_key)
            {
                status = OK;
                *cache_index = mid;
                break;
            }
            else if((mid == high) || (mid == low))
            {
                if(hash_key == pmt_cache[high].hash_key)
                {
                    status = OK;
                    *cache_index = high;
                    break;
                }
                else if(hash_key == pmt_cache[low].hash_key)
                {
                    status = OK;
                    *cache_index = low;
                    break;
                }
                else
                {
                    status = NOT_OK;
                    break;
                }
            }
            else if(hash_key < pmt_cache[mid].hash_key)
            {
                high = mid - 1;
            }
            else if(hash_key > pmt_cache[mid].hash_key)
            {
                low = mid + 1;
            }
        }
    }

    if (status != OK)
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckPMTSectionAvailableInCache", "Service not found in cache.(l=%lu,h=%lu,m=%lu) I/PHash(%lu) hashkey(l=%lu,h=%lu,m=%lu)",
            low,
            high,
            mid,
            hash_key,
            pmt_cache[low].hash_key,
            pmt_cache[high].hash_key,
            pmt_cache[mid].hash_key));
    }
    else
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckPMTSectionAvailableInCache", "Service found in cache. C_Index[%u] I/PHash[%lu]", *cache_index, hash_key));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : AddCachedPMTSectionsInSubtableAndNotify
 *  Description   : Add cached PMT sections in SUB_TABLE_PMT and SET subtable status ST_CACHE and notify respective modules
 *                  which requested PMT section
 *  Parameters    : SUB_TABLE *sub_table, USHORT cache_index
 *  Changes       : PMT_CACHE_DATA
 *  Returns       : none
 *
 ******************************************************************************/
static void AddCachedPMTSectionsInSubtableAndNotify(SUB_TABLE *sub_table, USHORT cache_index)
{
    SECTION *curr_section = NULL;
    SECTION *next_section = NULL;

    (*sub_table->class->Lock)(sub_table, 0);
    curr_section = f_pmt_cache_data[cache_index].pmtsection;
    while (curr_section != NULL)
    {
        /* Add cached PMT sections in SUB_TABLE_PMT section pointer */
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddCachedPMTSectionsInSubtableAndNotify", "Serv Ref found in Cache, Add Cached sections in SUB_TABLE_PMT. Addr[0x%x]",curr_section));
        next_section = (*curr_section->class->GetNextSection)(curr_section);
        AddSection(sub_table, curr_section);
        curr_section = next_section;
    }

    /* SET subtable status as ST_CACHE and notify PMT sections after processing all PMT sections from cache */
    if (sub_table->section != NULL)
    {
        SET_STATUS(sub_table->status, ST_CACHE);

        /* Notify modules which have requested PMT */
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddCachedPMTSectionsInSubtableAndNotify", "Notify PMT Sections..."));
        SubTableAvailable (((SUB_TABLE_PMT *) sub_table)->sub_table_handle);
    }
    (*sub_table->class->Unlock)(sub_table);
}

/*******************************************************************************
 *
 *  Function Name : FreeCachedPMTSlot
 *  Description   : Free the cached PMT slot and RESET the subtable status ST_CACHE
 *  Parameters    : USHORT cache_index, SUB_TABLE *sub_table
 *  Changes       : PMT_CACHE_DATA
 *  Returns       : none
 *
 ******************************************************************************/
static void FreeCachedPMTSlot(USHORT cache_index, SUB_TABLE *sub_table)
{
    SECTION *free_section = NULL;
    SECTION *next_section = NULL;
    USHORT pmt_section_size = 0;

    (*sub_table->class->Lock)(sub_table, 0);
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FreeCachedPMTSlot", "Free PMT cache sections for hashkey(%lu) Index(%u) Addr[0x%x] freeMem[%lu]",
        f_pmt_cache_data[cache_index].hash_key,
        cache_index,
        f_pmt_cache_data[cache_index].pmtsection,
        f_free_mem_available_for_pmt_cache));

    /* Free the PMT cache slot */
    free_section = f_pmt_cache_data[cache_index].pmtsection;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);

        /* Extract PMT section size */
        pmt_section_size = ExtractPmtSectionSize((UBYTE *)(free_section + 1));

        f_free_mem_available_for_pmt_cache += (sizeof(SECTION) + pmt_section_size);

        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FreeCachedPMTSlot", "freeMem[%lu]",f_free_mem_available_for_pmt_cache));

        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }

    g_no_of_pmt_cached--;

    /* Rearrange the list to sorted order */
    memmove(&f_pmt_cache_data[cache_index],
            &f_pmt_cache_data[cache_index + 1],
            ((g_no_of_pmt_cached - cache_index) * sizeof(f_pmt_cache_data[0])));

    f_pmt_cache_data[g_no_of_pmt_cached].pmtsection = NULL;
    f_pmt_cache_data[g_no_of_pmt_cached].hash_key = 0;

    (*sub_table->class->Unlock)(sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CachePMTSections
 *  Description   : Add PMT section & hashkey in cache and RESET the subtable status ST_CACHE
 *  Parameters    : SUB_TABLE * sub_table, USHORT cache_index, ULONG hash_key
 *  Changes       : PMT_CACHE_DATA
 *  Returns       : none
 *
 ******************************************************************************/
static void CachePMTSections(SUB_TABLE *sub_table, USHORT cache_index, ULONG hash_key)
{
    USHORT pmt_section_size = 0;
    ULONG pmt_sections_size_temp = 0;
    SECTION *curr_section = NULL;
    SECTION *next_section = NULL;

    curr_section = sub_table->section;
    while (curr_section != NULL)
    {
        /* Extract PMT section size */
        pmt_section_size = ExtractPmtSectionSize((UBYTE *)(curr_section + 1));

        /* Calculate pmt sections size */
        pmt_sections_size_temp += (sizeof(SECTION) + pmt_section_size);

        next_section = (*curr_section->class->GetNextSection)(curr_section);
        curr_section = next_section;
    }

    /* Validate section memory allocated for PMT caching is available for caching all PMT sections, if not don' cache pmt sections */
    if ((sub_table->section != NULL) &&\
        (pmt_sections_size_temp > 0) &&\
        (f_free_mem_available_for_pmt_cache >= pmt_sections_size_temp))
    {
        f_pmt_cache_data[cache_index].pmtsection = sub_table->section;
        f_pmt_cache_data[cache_index].hash_key = hash_key;
        RESET_STATUS(sub_table->status, ST_CACHE);

        /* Maintain free memory available in section memory for storing PMT sections in cache */
        f_free_mem_available_for_pmt_cache -= pmt_sections_size_temp;

        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CachePMTSections", "Cache PMT sections from Subtable. PMTSectsize[%u - %u] Addr[0x%x] freeMem[%lu]",
            (sizeof(SECTION) + pmt_section_size),
            pmt_sections_size_temp,
            f_pmt_cache_data[cache_index].pmtsection,
            f_free_mem_available_for_pmt_cache));
    }
    else
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CachePMTSections", "Failed to Cache PMT section from Subtable!!! PMTSectsize[%lu] freeMem[%lu]",
            pmt_sections_size_temp,
            f_free_mem_available_for_pmt_cache));
    }
}


/*******************************************************************************
 *
 *  Function Name : ResetCachedPMTSectionsForCurrTSRef
 *  Description   : Reset cached pmt sections for current TS reference
 *  Parameters    : XCONNECTION xconnection, SUB_TABLE *self
 *  Changes       : PMT_CACHE_DATA
 *  Returns       : none
 *
  ******************************************************************************/
void ResetCachedPMTSectionsForCurrTSRef (XCONNECTION xconnection, SUB_TABLE *self)
{
    UBYTE key[20] = {0};
    ULONG hash_key = 0;
    USHORT cache_index = 0;
    STATUS pmtcache_status = NOT_OK;
    TRANSPORT_REF current_transport_ref = {0};
    SECTION *curr_section = NULL;
    SECTION *next_section = NULL;
    USHORT pmt_section_size = 0;
    XCONNTYPE xconn_type = (XCONNTYPE)0xFF;

    (*self->class->Lock)(self, 0);
    if (XCGetXconnType(xconnection, &xconn_type) == OK)
    {
        if (xconn_type == XCONNTYPE_LIVE_VIEWING)
        {
            if(CurrentTransportReference(&current_transport_ref, xconnection))
            {
                /* Don't cache PMT for CABLE VOD,IP vod services & HTTP TS streaming(CQ 981580) */
                if(NOT_OK == IsIPService(self, &current_transport_ref))
                {
                    sprintf((char *)key, "%u,%u,%u", self->table_id_extension_1,current_transport_ref.transport_stream_id,current_transport_ref.original_network_id);
                    hash_key = GenerateHashKey(key, strlen((char *)key));

                    /* Search Curr service ref. availability in Cache */
                    pmtcache_status = CheckPMTSectionAvailableInCache(f_pmt_cache_data, hash_key, &cache_index);

                    if (pmtcache_status == OK)
                    {
                        curr_section = f_pmt_cache_data[cache_index].pmtsection;
                        while (curr_section != NULL)
                        {
                            /* Extract PMT section size */
                            pmt_section_size = ExtractPmtSectionSize((UBYTE *)(curr_section + 1));

                            /* Maintain free memory available in section memory for storing PMT sections in cache */
                            f_free_mem_available_for_pmt_cache += (sizeof(SECTION) + pmt_section_size);

                            next_section = (*curr_section->class->GetNextSection)(curr_section);
                            curr_section = next_section;
                        }

                        f_pmt_cache_data[cache_index].pmtsection = NULL;
                        RESET_STATUS(self->status, ST_CACHE);
                        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ResetCachedPMTSectionsForCurrTSRef", " TS_Ref{%u,%u,%u} Hashkey{%lu} CacheIndex{%u} freeMem[%lu]",
                            self->table_id_extension_1,
                            current_transport_ref.transport_stream_id,
                            current_transport_ref.original_network_id,
                            hash_key,
                            cache_index,
                            f_free_mem_available_for_pmt_cache));
                    }
                }
            }
        }
    }
    (*self->class->Unlock)(self);
}


/*******************************************************************************
 *
 *  Function Name : FreePMTSectionsIfNotInCache
 *  Description   : PMT sections should not be freed since pmt section ptr in cache uses SubTable pmt section ptr.
 *                  Free pmt sections if not in Cache.
 *  Parameters    : XCONNECTION xconnection, SUB_TABLE *sub_table
 *  Changes       : PMT_CACHE_DATA and SubTable
 *  Returns       : none
 *
  ******************************************************************************/
static void FreePMTSectionsIfNotInCache (XCONNECTION xconnection, SUB_TABLE *sub_table)
{
    UBYTE key[20] = {0};
    ULONG hash_key = 0;
    USHORT cache_index = 0;
    STATUS pmtcache_status = NOT_OK;
    XCONNTYPE xconn_type = (XCONNTYPE)0xFF;
    TRANSPORT_REF current_transport_ref = {0};
    BOOLEAN do_free_pmt_sections = TRUE;

    (*sub_table->class->Lock)(sub_table, 0);
    if (XCGetXconnType(xconnection, &xconn_type) == OK)
    {
        if (xconn_type == XCONNTYPE_LIVE_VIEWING)
        {
            if (CurrentTransportReference(&current_transport_ref, xconnection))
            {
                /* Don't cache PMT for CABLE VOD,IP vod services & HTTP TS streaming(CQ 981580) */
                if(NOT_OK == IsIPService(sub_table, &current_transport_ref))
                {
                    sprintf((char *)key, "%u,%u,%u", sub_table->table_id_extension_1,current_transport_ref.transport_stream_id,current_transport_ref.original_network_id);
                    hash_key = GenerateHashKey(key, strlen((char *)key));

                    /* Search Curr service ref. availability in Cache */
                    pmtcache_status = CheckPMTSectionAvailableInCache(f_pmt_cache_data, hash_key, &cache_index);
                    if (pmtcache_status == OK)
                    {
                        do_free_pmt_sections = FALSE;

                        sub_table->section_count = 0;
                        sub_table->section = NULL;
                        sub_table->version_number = 0;

                        SET_STATUS(sub_table->status, ST_EMPTY);
                        RESET_STATUS(sub_table->status, ST_COMPLETE);
                        RESET_STATUS(sub_table->status, ST_NEW_VERSION);
                        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FreePMTSectionsIfNotInCache", "DON'T Free PMT Sections in Cache. ServRef(%u,%u,%u) Hash(%lu)",
                            sub_table->table_id_extension_1,
                            current_transport_ref.transport_stream_id,
                            current_transport_ref.original_network_id,
                            hash_key));
                    }
                }
            }
        }
    }

    if(do_free_pmt_sections == TRUE)
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FreePMTSectionsIfNotInCache", "Free PMT Sections not in cache. ServRef(%u,%u,%u) xconntype[%x] Hash(%lu)",
            sub_table->table_id_extension_1,
            current_transport_ref.transport_stream_id,
            current_transport_ref.original_network_id,
            xconn_type,
            hash_key));
        /* free pmt sections if not in cache */
        (*sub_table->class->FreeSections)(sub_table);

        RESET_STATUS(sub_table->status, ST_CACHE);
    }
    (*sub_table->class->Unlock)(sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CachePMT
 *  Description   : Cache PMT sections when new PMT section is arrived.
 *  Parameters    : SUB_TABLE *sub_table
 *  Changes       : PMT_CACHE_DATA
 *  Returns       : none
 *
  ******************************************************************************/
static void CachePMT (SUB_TABLE *sub_table)
{
    UBYTE key[20] = {0};
    STATUS pmtcache_status  = NOT_OK;
    STATUS slot_status      = NOT_OK;
    USHORT cache_index      = 0;
    ULONG hash_key          = 0;
    USHORT pmt_section_size = 0;
    TRANSPORT_REF current_transport_ref = {0};
    XCONNTYPE xconn_type = (XCONNTYPE)0xFF;

    (*sub_table->class->Lock)(sub_table, 0);
    if (XCGetXconnType(sub_table->xconnection, &xconn_type) == OK)
    {
        if (xconn_type == XCONNTYPE_LIVE_VIEWING)
        {
            if(CurrentTransportReference(&current_transport_ref, sub_table->xconnection))
            {
                /* Don't cache PMT for CABLE VOD,IP vod services & HTTP TS streaming(CQ 981580) */
                if(NOT_OK == IsIPService(sub_table, &current_transport_ref))
                {
                    sprintf((char *)key, "%u,%u,%u", sub_table->table_id_extension_1,current_transport_ref.transport_stream_id,current_transport_ref.original_network_id);
                    hash_key = GenerateHashKey(key, strlen((char *)key));
                    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CachePMT", "Search Serv in Cache (%u,%u,%u) hashkey(%lu)",
                        sub_table->table_id_extension_1,
                        current_transport_ref.transport_stream_id,
                        current_transport_ref.original_network_id,
                        hash_key));

                    /* Search Curr service ref. availability in Cache */
                    pmtcache_status = CheckPMTSectionAvailableInCache(f_pmt_cache_data, hash_key, &cache_index);
                    if (pmtcache_status == OK)
                    {
                        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CachePMT", "Serv Ref found in Cache (%u,%u,%u) hashkey(%lu) Index(%u)",
                            sub_table->table_id_extension_1,
                            current_transport_ref.transport_stream_id,
                            current_transport_ref.original_network_id,
                            f_pmt_cache_data[cache_index].hash_key,
                            cache_index));

                        /* Update the Subtable PMT section pointer in Cache pointer for respective cache slot */
                        CachePMTSections(sub_table, cache_index, hash_key);
                    }
                    else
                    {
                        /* Extract PMT section size */
                        pmt_section_size = ExtractPmtSectionSize((UBYTE *)(sub_table->section + 1));
                        /*
                         * Avoid new slot allocation to store the PMT section in cache, if no free pmt cache memory is available to store atleast one
                         * PMT section in cache. This is done because if the input hashkey is lesser than the previous stored hashkey's in their
                         * respective slots, then sorting of f_pmt_cache_data is done based on hashkey.
                         * This sorting of PMT section data shouldn't be done in case of no free pmt cache memory available.
                         */
                        if ((pmt_section_size > 0) && (f_free_mem_available_for_pmt_cache > (sizeof(SECTION) + pmt_section_size)))
                        {
                            /* Current service reference not matched in PMT cache. Allocate a new cache slot if available and add PMT section in cache */
                            slot_status = AllocateSlotToCachePMT(f_pmt_cache_data, hash_key, &cache_index);
                            if(slot_status == OK)
                            {
                                /* Allocate supplementary section memory and cache PMT section in allocated new slot */
                                PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CachePMT", "Serv Ref NOT found in Cache, Add it(%u,%u,%u) Index(%u)",
                                    sub_table->table_id_extension_1,
                                    current_transport_ref.transport_stream_id,
                                    current_transport_ref.original_network_id,
                                    cache_index));

                                /* Allocate supplementary section memory and update the PMT section in the first cache slot */
                                CachePMTSections(sub_table, cache_index, hash_key);
                            }
                            else
                            {
                                /* PMT cache slot is full. Free the first allocated cache slot */
                                if ((g_no_of_pmt_cached == CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE) && (g_no_of_pmt_cached > 0))
                                {
                                    cache_index = 0;
                                    /* PMT cache slot is full. Free the first allocated cache slot */
                                    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CachePMT", "Free the 1st cached slot, when PMT cache slots are full"));
                                    FreeCachedPMTSlot(cache_index, sub_table);
                                    RESET_STATUS(sub_table->status, ST_CACHE);


                                    /* Current service reference not matched in PMT cache. Allocate a new cache slot if available and add PMT section in cache */
                                    slot_status = AllocateSlotToCachePMT(f_pmt_cache_data, hash_key, &cache_index);
                                    if(slot_status == OK)
                                    {
                                        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CachePMT", "PMT cache slot is full, update section in 1st slot (%u,%u,%u) Index(%u)",
                                            sub_table->table_id_extension_1,
                                            current_transport_ref.transport_stream_id,
                                            current_transport_ref.original_network_id,
                                            cache_index));

                                        /* Allocate supplementary section memory and update the PMT section in the first cache slot */
                                        CachePMTSections(sub_table, cache_index, hash_key);
                                    }
                                    else
                                    {
                                        PMT_CACHE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CachePMT", "FATAL!!! After Freeing a slot, allocate slot SHOULD NOT FAIL g_no_of_pmt_cached = %u", g_no_of_pmt_cached));
                                    }
                                }
                            }
                        }
                        else
                        {
                            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CachePMT", "No Free  PMTCache memory!!! PMTSectSize(%u) freeMem[%lu] MaxPmtcacheMem[%d] NoOfPmtCached[%lu] MaxPmtToCache[%d]",
                                (sizeof(SECTION) + pmt_section_size),
                                f_free_mem_available_for_pmt_cache,
                                MEMORY_FOR_MAX_NUM_OF_PMT_TO_CACHE_IN_BYTES,
                                g_no_of_pmt_cached,
                                CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE));
                        }
                    }
                }
            }
        }
    }
    (*sub_table->class->Unlock)(sub_table);
}

/*******************************************************************************
 *
 *  Function Name : IsIPService
 *  Description   : Check Is IP service or not by validating its service reference.
 *  Parameters    : SUB_TABLE *sub_table, TRANSPORT_REF *current_transport_ref
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
static STATUS IsIPService(SUB_TABLE *sub_table, TRANSPORT_REF *current_transport_ref)
{
    STATUS ret_status = NOT_OK;
    SERVICE_REF service_ref = {0};
    IP_DELIVERY_DESC_EX nw_delivery_params;

    service_ref.service_id = sub_table->table_id_extension_1;
    service_ref.transport_stream_id = current_transport_ref->transport_stream_id;
    service_ref.original_network_id = current_transport_ref->original_network_id;

    ret_status = GetNwfDeliveryParams(&service_ref, &nw_delivery_params);

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
    /* For IVP platforms(DMT6 V1/V2), ENABLE_EMD_SUPPORT is enabled and
     * GetNwfDeliveryParams() returns ERROR status when the Live source is SAT.
     * As it is going to data_provider to get the delivery system, data_provider API
     * getDeliveryInfoFromDb() was returning ERROR status as the delivery type was
     * returning as SERVICE_DELIVERY_TYPE_SAT in this case.
     * Data provider API expected return value is OK/ERROR and it is not matching with
     * our expected return value. So forcefully changing the return value as NOT_OK
     * in case of other return value
     */
    if( OK != ret_status)
    {
        ret_status = NOT_OK;
    }
/* END_IRIS_LIVE_PMT_CACHE */

    return ret_status;
}

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
/*******************************************************************************
 *
 *  Function Name : ProcessSignalLockStatus
 *  Description   : Reset the falgs when signal Loss happen when PMT cache Enabled
 *
 *  Parameters    : void* payload
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ProcessSignalLockStatus(void *payload)
{
    DBM_EV_SIGNAL_STATUS *pld = (DBM_EV_SIGNAL_STATUS*)payload;

    if( (NULL != pld) &&
        (SIGNAL_STATUS_SIGNAL_NOT_LOCKED == pld->signal_status))
    {
        f_Cached_PMT_Info.pmt_version = 0XFF;
        f_Cached_PMT_Info.isNotified  = FALSE;
    }
}

/*******************************************************************************
 *
 *  Function Name : NotifySubTableCompletePMT
 *  Description   : Notify client Modules requested for PMT
 *
 *  Parameters    : IN SUB_TABLE * sub_table
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void NotifySubTableCompletePMT(SUB_TABLE * sub_table)
{
    XCONNTYPE         xconn_type       = (XCONNTYPE)0xFF;
    UBYTE             pmt_section_ver  = 0xFF;
    UBYTE            *pui8section      = NULL;

    if(sub_table != NULL)
    {
        if( (XCGetXconnType(sub_table->xconnection, &xconn_type) == OK) &&
            (xconn_type         == XCONNTYPE_LIVE_VIEWING) &&
            (sub_table->section != NULL) )
        {
            (*sub_table->class->Lock)(sub_table, 0);
            pui8section = (*sub_table->section->class->GetSectionData)(sub_table->section);
            pmt_section_ver = ExtractPmtVersion(pui8section);
            (*sub_table->class->Unlock)(sub_table);

            if( ( pmt_section_ver     != 0xFF)&&
                ((pmt_section_ver     != f_Cached_PMT_Info.pmt_version)||
                 (TRUE                != f_Cached_PMT_Info.isNotified )) )
            {
                SubTableAvailable (((SUB_TABLE_PMT *) sub_table)->sub_table_handle);
                f_Cached_PMT_Info.pmt_version = pmt_section_ver;
            }
        }
        /* For the recording & other than Live viewing scenarios*/
        else
        {
            SubTableAvailable (((SUB_TABLE_PMT *) sub_table)->sub_table_handle);
        }
    }
}
/* END_IRIS_LIVE_PMT_CACHE */

#endif /* ENABLE_PMT_CACHING_SUPPORT */

void SetPMTSIAvailableCallback(NotifySIAvailableCallback notifyNewPMTAvailableCallback)
{
    f_notifyNewPMTAvailableCallback = notifyNewPMTAvailableCallback;
}

