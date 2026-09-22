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
*  Task/Module Name    :  DBManager: EIT-SC Sub-table
*  File Name           :  eitsc_st.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  EIT-SC subtable methods.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.30  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:54:44  $
*
*****************************************************************************/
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
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"
#ifdef CDB_USED
#include "apicdb.h"
#endif

/* Intermodule includes */
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "dbconfig.h"
#include "enqutils.h"
#include "tv_core.h"
#include "xt_t048.h"
#include "coretask.h"
#ifdef TRUST_EITSC_FLAG_FROM_SDT
#include "sienq.h"
#include "si_nq.h"
#endif /*TRUST_EITSC_FLAG_FROM_SDT*/
#include "ca_core.h"
#include "mhcmwif.h"
#ifdef EITSC_FAST_LOAD
#include "eitscfl.h"
#endif
#include "coredbg.h"
#include "crcommon.h"
#ifdef CDB_USED
#include "cdb.h"
#endif

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "svc_db.h"
#include "eit_db.h"
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
#include "eitsc_tb.h"
#include "eitsc_st.h"
#include "schduler.h"
#include "eitdata.h"

/* convert between section number and segment/segment section number */

#define INVALID_DAYS 0xFF
#define SEGMENT_NUMBER(section_number) (section_number / SEGMENT_SECTION_SIZE)
#define SEGMENT_SECTION_NUMBER(section_number) (section_number % SEGMENT_SECTION_SIZE)

/* test and set for section acquired */

#define SECTION_NOT_ACQUIRED(acquired, segment, section) (acquired[segment] & (1 << section))
#define SECTION_ACQUIRED(acquired, segment, section) (acquired[segment] &= ~(1 << section))

/* test segment empty */

#define SEGMENT_EMPTY(acquired, segment) (acquired[segment] == 0xFF)    /* test */
#define GET_SEGMENT_LAST_SECTION_NUMBER(section) (*((*section->class->GetSectionData)(section) + 12))

#define GET_LAST_TABLE_ID(section) (*((*section->class->GetSectionData)(section) + 13))

#define SEGMENT_LAST_SECTION(acquired, segment, last_section) (acquired[segment] &= segment_range_mask[last_section])

/* set segment range */

static const UBYTE segment_range_mask[SEGMENT_SECTION_SIZE] = {0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F, 0xFF};

/* overiding methods of generic sub table class */

static void SetNextSubTableEITSC(SUB_TABLE *self, SUB_TABLE *next);
static void SubTableSectionAcquiredEITSC(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void EitscSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void ResetSectionsAcquired(SUB_TABLE *self);
static void AddEitScSection(SUB_TABLE *self, SECTION *section);
static void SetEitScSegmentRange(SUB_TABLE *self, SECTION *section);
static void EitscAcquisitionParams(SUB_TABLE *self, ACQUISITION_PARAMS *acq_params, USHORT *timeout);
static void AcquisitionParamsEITSC(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
static USHORT GetDaySegmentOffset(SUB_TABLE *self, USHORT date, EITSC_DATA_FORM data_form);
static EIT_SCHED_DAYS GetDays(SUB_TABLE *self);
static UBYTE EitscGetDaysFromTableId(UBYTE table_id);
static void COREEitscFillTableIdMask(UBYTE table_id, UBYTE *val, UBYTE *mask, UBYTE *mode);
static void COREEitscFillSectionNumberMask(UBYTE *val, UBYTE *mask, UBYTE *mode);

#ifdef EITSC_OPEN_FILTER_MONITORING
static void EITSCOpenFilterMonitoringSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static BOOLEAN EitscIsSectionRequiredOpenFilterMonitoring(SUB_TABLE *sub_table, UBYTE *sec_data);
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
BOOLEAN EitscIsSectionRequired(SUB_TABLE *sub_table, UBYTE *sec_data);
#endif

#ifdef EITSC_FAST_LOAD
static void EITSCOpenFilterAcquisitionSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
#if (defined (EITSC_FAST_LOAD) && !defined (CDI))
static BOOLEAN EitscIsSectionRequiredOpenFilterAcquisition(UBYTE *sec_data);
#endif /* #if (defined (EITSC_FAST_LOAD) && !defined (CDI)) */
void InvokeResetSection(SUB_TABLE *self);
#endif /* EITSC_FAST_LOAD */

#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
void CaptureSectionDebug(SUB_TABLE *self,  UBYTE cur_day_offset, UBYTE section_number, USHORT size);
#endif

#ifdef EITSC_FAST_LOAD_DEBUG
void CaptureSubtableCompleteDebug(SUB_TABLE *self,  UBYTE table_id, UBYTE cur_day_offset, ULONG time_ticks, UBYTE sec_num, UBYTE last_sec_num, UBYTE segment_number, UBYTE ver_num);
#endif

BOOLEAN HandleSectionEitsc(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);

extern SUB_TABLE *GetSubTableFromRequestTag(TAG request_tag, USHORT event_qualifier);

#ifdef CDI
extern void SetFilterParams(SECTION_FILTER_PARAMS *filter_params,
                                                ACQUISITION_PARAMS *acquisition_params,
                                                SUB_TABLE_PARAMS *sub_table_params);
#endif /* CDI */


const SUB_TABLE_CLASS_EIT_SC sub_table_class_eit_sc =
{
  LockSubTable,
  UnlockSubTable,
  SetNextSubTableEITSC,
  GetNextSubTable,
  SetExtensions,
  GetExtensions,
  AllocationState,
  SubTableParams,
  AcquisitionParamsEITSC,
  SubTableSectionAcquiredEITSC,
  SubTableStatus,
  ResetSectionsAcquired,
  GetFirstSection,
  SetPriority,
  GetPriority,
  SetXconnectionCommon,        /* it shouldn't be used with this table */
  GetXconnectionCommon,
  GetNextSubTable,            /* this table storage is not based on xconn */
  GetDaySegmentOffset,
  GetDays,
};

#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
eit_sc_acquisition_time sec_acq_time[DBG_LIST_SIZE] = {0};
int sec_acq_index = 0;
#endif

#ifdef EITSC_FAST_LOAD_DEBUG
static UBYTE f_eit_sec_rcv = 0;
set_alloc svc_comp_list[DBG_LIST_SIZE] = {0};
USHORT svc_list_index = 0;
ULONG eitsc_start_time =0;
#endif

#ifdef EITSC_FAST_LOAD
USHORT g_svc_count_tbl[EITSC_OPEN_FILTER_SUBTABLE_CNT] = {0};
USHORT  g_svc_count= 0;
UBYTE g_eitsc_days_acquired = 0;
#endif /* #ifdef EITSC_FAST_LOAD */

/*******************************************************************************
*
*  Function Name : EitscGetDaysFromTableId
*  Description   :
*
*  Parameters    : table_id
*
*  Changes       :
*  Returns       : UBYTE days
*
******************************************************************************/
static UBYTE EitscGetDaysFromTableId(UBYTE table_id)
{
    UBYTE days = INVALID_DAYS;

    switch (table_id)
    {
        case TID_EIT_SC_DAYS_0_3_ACTUAL:
        case TID_EIT_SC_DAYS_0_3_OTHER:
            days = (UBYTE)DAYS_0_3;
            break;
        case TID_EIT_SC_DAYS_4_7_ACTUAL:
        case TID_EIT_SC_DAYS_4_7_OTHER:
            days = (UBYTE)DAYS_4_7;
            break;
        default:
            /*
            * when FAST LOAD EIT collection is enabled, only global subtables are assigned with proper table id and all service subtables are left floating.
            * so when this function is called from ResetSectionAcquired during language change as part of DisableAllEITService, this returns days=0xFF,
            * which causes array boundary crosses and related crashes. so setting it to DAYS_0_3 in default case, as tata always uses EIT_DAYS_PER_CYCLE=4 across different platform.
            * As on today no project set to EIT_DAYS_PER_CYCLE=8, suppose if any project set EIT_DAYS_PER_CYCLE=8 days, then this fix needs to be enhanced further accordingly.
            */
            days = (UBYTE)DAYS_0_3;
            break;
    }

    return days;
}

#ifdef EITSC_FAST_LOAD
/*******************************************************************************
*
*  Function Name : EITSCOpenFilterAcquisitionSectionAcquired
*  Description   : Process the arrival of a new EIT-SC section without no extensions set to filter
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_eit_sch, scheduler...
*  Returns       : None.
*
******************************************************************************/

static void EITSCOpenFilterAcquisitionSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    EIT_SEC_IDENTITY  eitsc_sec_identity;
    TID_EXTENSIONS  st_extensions;
    SUB_TABLE           *sub_table = NULL;
    BOOLEAN             sub_tbl_complete = FALSE;
    BOOLEAN             svc_complete_flag = TRUE;
    BOOLEAN             subtable_partial_complete = FALSE;
    SVC_LIST            *curr = NULL;
    UBYTE               *sec_data = NULL;
    USHORT indx = 0;
    UBYTE days = (UBYTE)DAYS_0_3;


    curr = svc_list_head_ptr;
    indx = indx;
    if ( new_version )
    {
        if (section != NULL)
        {
            sec_data = section->class->GetSectionData(section);
            EitExtractSectionIdentity(sec_data, &eitsc_sec_identity);
            /*Search for the service*/
            while (curr != NULL)
            {
                if ((curr->svc_ref.service_id == eitsc_sec_identity.svc_ref.service_id) &&
                    (curr->svc_ref.transport_stream_id == eitsc_sec_identity.svc_ref.transport_stream_id)  &&
                    (curr->svc_ref.original_network_id  == eitsc_sec_identity.svc_ref.original_network_id))
                {
                    /*CQ 860185*/
                    /* CQ 877996 - On version update dont discard the data from old version
                     * if the status is NO, dont set the sub table and service status
                     * if the status is YES, allow to set the sub table and service status */

                    if (STATUS_SET(curr->service_acq_status, SVC_LIST_STATE_DISABLED))
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EITSCOpenFilterAcquisitionSectionAcquired",
                                "EITSC rejected for service sid[%u] tid[%u] nid[%u]",
                                eitsc_sec_identity.svc_ref.service_id,
                                eitsc_sec_identity.svc_ref.transport_stream_id,
                                eitsc_sec_identity.svc_ref.original_network_id));
                        curr = NULL;
                    }
                    break;
                }
                curr = curr->next;
            }

            days = EitscGetDaysFromTableId(eitsc_sec_identity.table_id);
            /*Check if the service is completed*/
            if (curr != NULL)
            {
                svc_complete_flag = TRUE;
#if (EITSC_FAST_LOAD < FOUR_DAY)
                /* Check the completion of EITSC acquisition for only the day for which
                   acquisition is supposed to happen currently. */
                if (((int)(curr->state[g_eitsc_days_acquired]) & SVC_COMPLETE) != SVC_COMPLETE)
                {
                    svc_complete_flag = FALSE;
                }
#else /* for day 4 and day 8 */
                if ((curr->state[days] & SVC_COMPLETE) != SVC_COMPLETE)
                {
                    svc_complete_flag = FALSE;
                }
#endif
                if (!svc_complete_flag)
                {
                     st_extensions.table_id_extension_1 = eitsc_sec_identity.svc_ref.service_id;
                     st_extensions.table_id_extension_2 = eitsc_sec_identity.svc_ref.transport_stream_id;
                     st_extensions.table_id_extension_3 = eitsc_sec_identity.svc_ref.original_network_id;
                     st_extensions.sub_table_id_mask = EXTENSIONS_123;
/*CQ 897288*/
                     sub_table = GetEitScSubTable((TABLE*)self->parent, (TID_EXTENSIONS *)&st_extensions, (EIT_SCHED_DAYS)days);

                    if (sub_table != NULL)
                    {
                        /*CQ 860185*/
                        /* CQ 877996 - On version update dont ignore the old version datas set the subtable status
                         * as INCOMPLETE, and set the service status as it is pulled out from fast load so
                         * new version datas will be collected on high priority once fast load is completed*/
#ifndef EIT_PERIODIC_FAST_LOAD
                        if((STATUS_SET(curr->service_acq_status, SVC_LIST_STATE_ACQUISITION_STOPPED)) ||
                            ((!(*sub_table->class->Status)(sub_table, ST_EMPTY)) &&
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
                            (STATUS_SET(((SUB_TABLE_EIT_SC *)sub_table)->full_schedule_collection_status,ST_COMPLETE)) &&
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */
                            (sub_table->version_number != eitsc_sec_identity.ver_no)))
                        {
                            if(!(STATUS_SET(curr->service_acq_status, SVC_LIST_STATE_ACQUISITION_STOPPED)) &&
                                !(*sub_table->class->Status)(sub_table, ST_EMPTY))
                            {
                                g_svc_count--;
                                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EITSCOpenFilterAcquisitionSectionAcquired",
                                    "EITSC version update from[%u] to[%u] for service sid[%u] tid[%u] nid[%u] and g_svc_count[%u]",
                                    sub_table->version_number, eitsc_sec_identity.ver_no,
                                    eitsc_sec_identity.svc_ref.service_id,
                                    eitsc_sec_identity.svc_ref.transport_stream_id,
                                    eitsc_sec_identity.svc_ref.original_network_id,
                                    g_svc_count));
                            }
                            /* If version update happens for any service while fast load is happening
                             * we should update both subtable status as ST_ACQUISITION_STOPPED for that service */
                            /* set the subtable status as acquisition complete */
                            SET_STATUS(sub_table->status, ST_ACQUISITION_STOPPED);
                            /* set the service status as pulled out, it means that these services are
                             * pulled out from the fast load updation since version updates happened
                             * for these services ,it will be collected on high priority after fast load completed */
                            SET_STATUS(curr->service_acq_status, SVC_LIST_STATE_ACQUISITION_STOPPED);
                            FreeSectionBuffer(section);
                        }
                        else
#endif
                        {
                            EitscSectionAcquired(sub_table, new_version, section, xconnection);
                            sub_tbl_complete = FALSE;
#if (EITSC_FAST_LOAD < FOUR_DAY)
                            if ( g_svc_count_tbl[g_eitsc_days_acquired] == g_svc_count)
                            {
                                sub_tbl_complete = TRUE;

                                EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"EITSCOpenFilterAcquisitionSectionAcquired","SubTable Complete SvcCountTbl[%d] = %d\n", g_eitsc_days_acquired, g_svc_count_tbl[g_eitsc_days_acquired]));

                                g_svc_count_tbl[g_eitsc_days_acquired] = 0;
                            }
#else /* greater than equal to 4 days (i.e. 4 days and 8 days) */
                            if(g_svc_count_tbl[days] == g_svc_count)
                            {
                                sub_tbl_complete = TRUE;

                                EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "EITSCOpenFilterAcquisitionSectionAcquired","SubTable Complete SvcCountTbl[%d] = %d\n", days, g_svc_count_tbl[days]));

                                g_svc_count_tbl[indx] = 0;
                            }
#endif
                            if (sub_tbl_complete)
                            {
#if (EITSC_FAST_LOAD < FOUR_DAY)
                                if(g_eitsc_days_acquired < (NUM_OF_DAYS-1))
                                {
                                    subtable_partial_complete = TRUE;
                                }
                                else
#endif
                                {
                                    subtable_partial_complete =FALSE;
                                }

                                /*As the sub table complete is for day 0 - mark 50 and 60 as complete, day 1 mark 51 and 61 as complete*/
                                switch((EIT_SCHED_DAYS)days)
                                {
                                    case DAYS_0_3:
                                    {
                                        sub_table = EitscGetOpenFilterSubTable((TABLE*)self->parent, TID_EIT_SC_DAYS_0_3_ACTUAL);
                                        if  (subtable_partial_complete)
                                        {
                                            RESET_STATUS(sub_table->status, ST_UPDATING);
                                            (*sub_table->parent->acquisition_control->class->AllocationComplete)(sub_table, sub_table->priority, sub_table->parent);
                                        }
                                        else
                                        {
                                            SET_STATUS(sub_table->status, ST_COMPLETE);
                                            RESET_STATUS(sub_table->status, ST_UPDATING);
                                            (*sub_table->parent->acquisition_control->class->AllocationComplete)(sub_table, sub_table->priority, sub_table->parent);
                                        }

                                        sub_table = EitscGetOpenFilterSubTable((TABLE*)self->parent, TID_EIT_SC_DAYS_0_3_OTHER);
                                        if  (subtable_partial_complete)
                                        {
                                            RESET_STATUS(sub_table->status, ST_UPDATING);
                                            (*sub_table->parent->acquisition_control->class->AllocationComplete)(sub_table, sub_table->priority, sub_table->parent);
                                        }
                                        else
                                        {
                                            SET_STATUS(sub_table->status, ST_COMPLETE);
                                            RESET_STATUS(sub_table->status, ST_UPDATING);
                                            (*sub_table->parent->acquisition_control->class->AllocationComplete)(sub_table, sub_table->priority, sub_table->parent);
                                        }
                                        break;
                                    }
                                    case DAYS_4_7:
                                    {
                                        sub_table = EitscGetOpenFilterSubTable((TABLE*)self->parent, TID_EIT_SC_DAYS_4_7_ACTUAL);
                                        if  (subtable_partial_complete)
                                        {
                                            RESET_STATUS(sub_table->status, ST_UPDATING);
                                            (*sub_table->parent->acquisition_control->class->AllocationComplete)(sub_table, sub_table->priority, sub_table->parent);
                                        }
                                        else
                                        {
                                            SET_STATUS(sub_table->status, ST_COMPLETE);
                                            RESET_STATUS(sub_table->status, ST_UPDATING);
                                            (*sub_table->parent->acquisition_control->class->AllocationComplete)(sub_table, sub_table->priority, sub_table->parent);
                                        }

                                        sub_table = EitscGetOpenFilterSubTable((TABLE*)self->parent, TID_EIT_SC_DAYS_4_7_OTHER);
                                        if  (subtable_partial_complete)
                                        {
                                            RESET_STATUS(sub_table->status, ST_UPDATING);
                                            (*sub_table->parent->acquisition_control->class->AllocationComplete)(sub_table, sub_table->priority, sub_table->parent);
                                        }
                                        else
                                        {
                                            SET_STATUS(sub_table->status, ST_COMPLETE);
                                            RESET_STATUS(sub_table->status, ST_UPDATING);
                                            (*sub_table->parent->acquisition_control->class->AllocationComplete)(sub_table, sub_table->priority, sub_table->parent);
                                        }
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    else /*Service Subtable is not available hence free the section*/
                    {
                        (void) FreeSectionBuffer(section);
                    }
                }
                else /*Service Subtable is completed hence free the section*/
                {
                    (void) FreeSectionBuffer(section);
                }
            }
            else /*Service Count is reached max*/
            {
                (void) FreeSectionBuffer(section);
            }
        }
    }
    else    /* version unchanged */
    {
        if (section != NULL)
        {
            (void) FreeSectionBuffer(section);
        }
    }
}
#endif

/*******************************************************************************
*
*  Function Name : EitscSectionAcquired
*  Description   : Process the arrival of a new EIT-SC section
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_eit_sch, scheduler...
*  Returns       : None.
*
******************************************************************************/
static void EitscSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    STATUS status = OK;
    UBYTE new_version_number;
#ifdef STORE_EITSC_ONLY_IN_CDB
    SERVICE_REF service_ref;
    UBYTE segment_number;
#endif

    if (new_version)
    {
        if (section != NULL)
        {
            if((*self->class->GetXconnection)(self) == xconnection)
            {
                if(STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
                {
                    if (STATUS_SET(self->status, ST_UPDATING))
                    {
                        FreeSections(self);
                        (void)(*self->class->Unlock)(self);
                        RESET_STATUS(self->status, ST_UPDATING);
                    }
                    else
                    {
                        RESET_STATUS(self->status, ST_NEW_VERSION);
                    }
                    (void) FreeSectionBuffer(section); /* moved out common for if and else case */
                    (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                    return;
                }
            }

            if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))
            {
                if((*self->class->GetXconnection)(self) == xconnection)
                {
                    if((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
                    {   /* parent table locked */
                        if (!STATUS_SET(self->status, ST_UPDATING))
                        {
                            SET_STATUS(self->status, ST_UPDATING);
                        }

                        if (STATUS_SET(self->status, ST_UPDATING))       /* parent table locked */
                        {
                            new_version_number = (*section->class->GetVersionNumber)(section);
                            /* Below code is required to avoid below scenario

                            Scenario:
                            Incase EITSC Fast Load configured for collecting 4 days of eit info per cycle
                            EIT info will be flushed out from guide.

                            Reason:
                            In case project uses configuration(CDB + fast load[4days/cycle]), sections with
                            same version will be reaching the core since acquisition mask won't be set to
                            ACQUIRE_SUB_TABLE_VERSION. Why this is so because ACQUIRE_SUB_TABLE_VERSION mask
                            will be set only if subtable complete(ST_COMPLETE Flag is set) which in case
                            of global subtable wont be there.

                            How EITSC data flushed out from guide?
                            Ans: Upon recieving the section with same version CDB_CCI_SubtableComplete will be called
                            which in turn check for CDB Load Stage( which in our case is CDB_LD_SUBTABLE_COMPLETE
                            since subtable is already completed by the time) and further it will flush the data.
                            */

                            if((STATUS_SET(self->status, ST_COMPLETE))
                                && (self->version_number == new_version_number))
                            {
                                (void)(*self->class->Unlock)(self);
                                (void) FreeSectionBuffer(section);
                                return;
                            }
                            if (!STATUS_SET(self->status, ST_EMPTY))
                            {
                                if (self->version_number != new_version_number)
                                {
                                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EITSCSectionAcquired",
                                        "EITSC version update from[%u] to[%u] for service sid[%u] tid[%u] nid[%u], D:%d",
                                        self->version_number, new_version_number,
                                        self->table_id_extension_1,
                                        self->table_id_extension_2,
                                        self->table_id_extension_3,
                                        ((SUB_TABLE_EIT_SC *)self)->days));
#ifdef STORE_EITSC_ONLY_IN_CDB
                                    /*CQ 666245*/
                                    service_ref.service_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_1;
                                    service_ref.transport_stream_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_2;
                                    service_ref.original_network_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_3;

                                    status = CDB_CCI_NewVersion(&service_ref, ((SUB_TABLE_EIT_SC*)self)->days, ((SUB_TABLE_EIT_SC*)self)->inter_start_date);

                                    for (segment_number = 0; segment_number < NUM_OF_SEGMENTS; segment_number++)
                                    {
                                        EMPTY_SEGMENT(((SUB_TABLE_EIT_SC*)self)->sections_acquired, segment_number);
                                    }

#endif /* STORE_EITSC_ONLY_IN_CDB */
                                    self->version_number = new_version_number;

                                    ResetSectionsAcquired(self);
                                    SetEitScSegmentRange(self, section);
                                }
                            }
                            else
                            {
                                /*  The below code is added to delete the data
                                *  that is stored in the RAM by reading from
                                *  flash during boot-up.
                                */
                                status = OK;
#ifdef STORE_EITSC_ONLY_IN_CDB
                                /*CQ 666245*/
                                service_ref.service_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_1;
                                service_ref.transport_stream_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_2;
                                service_ref.original_network_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_3;

                                status = CDB_CCI_NewVersion(&service_ref, ((SUB_TABLE_EIT_SC*)self)->days, ((SUB_TABLE_EIT_SC*)self)->inter_start_date);
#endif /* STORE_EITSC_ONLY_IN_CDB */
                                if (status == OK)
                                {
                                    self->version_number = new_version_number;
                                    SetEitScSegmentRange(self, section);
                                }
                            }

                            if (status == OK)
                            {
                                AddEitScSection(self, section);
                                if (STATUS_SET(self->status, ST_COMPLETE))
                                {
#if (defined (STORE_EITSC_ONLY_IN_CDB) && !defined (ENABLE_EMD_SUPPORT))
                                    /*CQ 666245*/
                                    service_ref.service_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_1;
                                    service_ref.transport_stream_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_2;
                                    service_ref.original_network_id = ((SUB_TABLE_EIT_SC*)self)->table_id_extension_3;
                                    /*All sections are acquired on subtable*/
                                    /*TODO: Call this fucntion from SubtableComplete: This is not the right place to handle this; to be taken up later*/
                                    status = CDB_CCI_SubtableComplete(&service_ref, ((SUB_TABLE_EIT_SC*)self)->days, ((SUB_TABLE_EIT_SC*)self)->inter_start_date);
#endif

                                    RESET_STATUS(self->status, ST_UPDATING);
                                    (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                                }
                            }
                        }
                        (void)(*self->class->Unlock)(self);
                    }
                }
            }

            (void) FreeSectionBuffer(section);

        }
        else    /* no memory available for acquisition */
        {
            /* some memory freeing based upon priority */
        }
    }
    else    /* version unchanged */
    {
#ifdef EITSC_FAST_LOAD
        if (self->table_id_extension_1 != 0) /*Do the AllocationComplete only for ServiceSubtables*/
#endif
        {
            if (STATUS_SET(self->status, ST_UPDATING))
            {
                RESET_STATUS(self->status, ST_UPDATING);
            }
            (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
        }
    }
}

/*******************************************************************************
*
*  Function Name : SubTableSectionAcquiredEITSC
*  Description   : Process the arrival of a new EIT-SC section.
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_eit_sch, scheduler...
*  Returns       : None.
*
******************************************************************************/
static void SubTableSectionAcquiredEITSC(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    do
    {
#ifdef EITSC_FAST_LOAD
        if ((EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
            && (EXTENSIONS_NONE == self->type))
        {
            EITSCOpenFilterAcquisitionSectionAcquired(self, new_version, section,  xconnection);
            break;
        }
#endif /* #ifdef EITSC_FAST_LOAD */

#ifdef EITSC_OPEN_FILTER_MONITORING
        /* Section 0 of any service is acquired */
        if ((EITSC_TABLE_STATE_MONITORING == table_eit_sc.acquisition_state)
            && (EXTENSIONS_NONE == self->type))
        {
            EITSCOpenFilterMonitoringSectionAcquired(self, new_version, section,  xconnection);
            break;
        }
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */

        /* This call is open here, since if any of the above condition is met, the control will not come here */
        EitscSectionAcquired(self, new_version, section, xconnection);
    } while (FALSE);
}

#ifdef EITSC_OPEN_FILTER_MONITORING
/*******************************************************************************
*
*  Function Name : EITSCOpenFilterMonitoringSectionAcquired
*  Description   : Process the arrival of a new EIT-SC section on Open Filter.
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_eit_sch, scheduler...
*  Returns       : None.
*
******************************************************************************/
static void EITSCOpenFilterMonitoringSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    STATUS              status = NOT_OK;
    EIT_SEC_IDENTITY  eitsc_sec_identity;
    SVC_DATA_EITSC      *svc_data_eitsc = NULL;
    EITSC_DB_DATA       *eitsc_db_data = NULL;
    UBYTE               days = (UBYTE)DAYS_0_3;
    UBYTE               *sec_data = NULL;

    if (new_version)
    {
        if(NULL != section)
        {
            sec_data = section->class->GetSectionData(section);
            EitExtractSectionIdentity(sec_data, &eitsc_sec_identity);
            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EITSCOpenFilterMonitoringSectionAcquired",
                    "svc <%d %d %d> table_id 0x%x sec no %d",
                    eitsc_sec_identity.svc_ref.service_id, eitsc_sec_identity.svc_ref.transport_stream_id,
                    eitsc_sec_identity.svc_ref.original_network_id, eitsc_sec_identity.table_id,
                    eitsc_sec_identity.section_number));
            status = (*table_eit_sc.svc_db->LocateItem)(table_eit_sc.svc_db,
                            (const SERVICE_REF *)&eitsc_sec_identity.svc_ref,
                            (SVC_DATA **)&svc_data_eitsc);
            if (OK == status)
            {
                days = EitscGetDaysFromTableId(eitsc_sec_identity.table_id);
                eitsc_db_data = svc_data_eitsc->eitsc_db_data;
                while ((NULL != eitsc_db_data) && (NULL != eitsc_db_data->sub_table))
                {
                    if (eitsc_db_data->sub_table->days == days)
                    {
                        if (eitsc_sec_identity.ver_no != eitsc_db_data->sub_table->version_number)
                        {
#ifdef TRUST_EITSC_FLAG_FROM_SDT
                            if(!FLAG_STATUS(eitsc_db_data->sub_table->eitsc_flag_in_sdt, EITSC_AVAILABLE))
                            {
                                (void)FreeSectionBuffer(section);
                                break;
                            }
#endif
                            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                "EITSCOpenFilterMonitoringSectionAcquired",
                                                "version change identified curr ver %d, new ver %d",
                                                eitsc_db_data->sub_table->version_number,
                                                eitsc_sec_identity.ver_no));
                            EitscSectionAcquired((SUB_TABLE *)(eitsc_db_data->sub_table), new_version, section, xconnection);
                            if ((!(STATUS_SET(((SUB_TABLE *)(eitsc_db_data->sub_table))->status, ST_COMPLETE)))
                                && (!(STATUS_SET(((SUB_TABLE *)(eitsc_db_data->sub_table))->status, ST_SCHEDULED_FOR_ACQ))))
                            {
                                SET_STATUS(((SUB_TABLE *)(eitsc_db_data->sub_table))->status, ST_SCHEDULED_FOR_ACQ);
                                (void)EitscScheduleSubTable(eitsc_db_data->sub_table);
                            }

                            RESET_STATUS(((SUB_TABLE *)(eitsc_db_data->sub_table))->status, ST_ACQUISITION_STOPPED);
                        }
                        /* While individual subtable is in process of collection "section 0"
                           should be passed to subtable even when there is no change in version.
                           Since "section 0" will be received by only open filter and update over update
                           within the period of individual subtable collection requires "section 0" again
                           to go for ST_COMPLTE */
                        else if (STATUS_SET(((SUB_TABLE *)(eitsc_db_data->sub_table))->status, ST_SCHEDULED_FOR_ACQ))
                        {
                            EitscSectionAcquired((SUB_TABLE *)(eitsc_db_data->sub_table), new_version, section, xconnection);
                        }
                        else
                        {
                            (void)FreeSectionBuffer(section);
                        }

                        break;
                    }

                    eitsc_db_data = eitsc_db_data->next;
                }

                if (NULL == eitsc_db_data)
                {
                    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EITSCOpenFilterMonitoringSectionAcquired",
                        "subtable not found for days %d", days));
                    (void)FreeSectionBuffer(section);
                }
            }
            else
            {
                (void)FreeSectionBuffer(section);
            }
        }
    }
    else    /* version unchanged */
    {
        if (section != NULL)
        {
            (void)FreeSectionBuffer(section);
        }
    }
}
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */

#ifdef EITSC_FAST_LOAD_DEBUG
/*******************************************************************************
*
*  Function Name : CaptureSubtableCompleteDebug
*  Description   : Method to print the eit sc fast load debug prints.
*
*  Parameters    : None
*  Changes       : None
*  Returns       : None.
*
******************************************************************************/
void CaptureSubtableCompleteDebug(SUB_TABLE *self,  UBYTE table_id, UBYTE cur_day_offset, ULONG time_ticks, UBYTE sec_num, UBYTE last_sec_num, UBYTE segment_number, UBYTE ver_num)
{
    BOOLEAN found = FALSE;
    USHORT indx= 0, offset = 0;

    if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
    {
        /*Get table id indx for state*/
        switch (table_id) {
            case TID_EIT_SC_DAYS_0_3_ACTUAL:
            case TID_EIT_SC_DAYS_0_3_OTHER:
                offset = cur_day_offset;
                break;
            case TID_EIT_SC_DAYS_4_7_ACTUAL:
            case TID_EIT_SC_DAYS_4_7_OTHER:
                offset = cur_day_offset + 4;
                break;
        }
        while(indx < svc_list_index)
        {
            if ((svc_comp_list[indx].svcId == self->table_id_extension_1) &&
                (svc_comp_list[indx].ts_id == self->table_id_extension_2) &&
                (svc_comp_list[indx].network_id == self->table_id_extension_3))
                {
                    svc_comp_list[indx].action = 6;
                    svc_comp_list[indx].acquisition_time[offset] = time_ticks;
                    svc_comp_list[indx].table_id[offset] = table_id;
                    svc_comp_list[indx].secNum[offset] = sec_num;
                    svc_comp_list[indx].lastSecNum[offset] = last_sec_num;
                    svc_comp_list[indx].segNum[offset] = segment_number;
                    svc_comp_list[indx].verNum[offset] = ver_num;
                    found = TRUE;
                    break;
                }
            indx++;
        }
        if (!found)
        {
            svc_comp_list[svc_list_index].action = 6;
            svc_comp_list[svc_list_index].acquisition_time[offset] = time_ticks;
            svc_comp_list[svc_list_index].svcId = self->table_id_extension_1;
            svc_comp_list[svc_list_index].ts_id= self->table_id_extension_2;
            svc_comp_list[svc_list_index].network_id= self->table_id_extension_3;
            svc_comp_list[svc_list_index].table_id[offset] = table_id;
            svc_comp_list[svc_list_index].secNum[offset] = sec_num;
            svc_comp_list[svc_list_index].verNum[offset] = ver_num;
            svc_comp_list[svc_list_index].lastSecNum[offset] = last_sec_num;
            svc_comp_list[svc_list_index].segNum[offset] = segment_number;
            svc_list_index++;
        }

        /*CDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"","Partial Subtable Complete Offset %d tableId 0x%x svc_id %d timeticks %ld\n",offset, table_id, self->table_id_extension_1,time_ticks));*/
    }
}
#endif
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG

/*******************************************************************************
*
*  Function Name : CaptureSectionDebug
*  Description   : Method to print the eit sc fast load debug prints.
*
*  Parameters    : None
*  Changes       : table_eit_sch
*  Returns       : None.
*
******************************************************************************/
void CaptureSectionDebug(SUB_TABLE *self,  UBYTE cur_day_offset, UBYTE section_number, USHORT size)
{

    USHORT indx = 0;
    SUB_TABLE_PARAMS sub_table_params;
    (*self->class->SubTableParams)(self, &sub_table_params);


    if (sec_acq_index > 0)
    {
        while(indx <= sec_acq_index)
        {
            if ((sec_acq_time[indx].svcId == self->table_id_extension_1) &&
            (sec_acq_time[indx].ts_id == self->table_id_extension_2) &&
            (sec_acq_time[indx].network_id == self->table_id_extension_3) &&
            (sec_acq_time[indx].action == 0 || sec_acq_time[indx].action == 4))
            {
                switch(sub_table_params.table_id)
                {
                    case TID_EIT_SC_DAYS_0_3_ACTUAL:
                    case TID_EIT_SC_DAYS_0_3_OTHER:
                        sec_acq_time[indx].sec_day_0_3[cur_day_offset][sec_acq_time[indx].sec_count_day_0_3].section_acquired_time = OSTimeGet();
                        sec_acq_time[indx].sec_day_0_3[cur_day_offset][sec_acq_time[indx].sec_count_day_0_3].section_number = section_number;
                        sec_acq_time[indx].sec_day_0_3[cur_day_offset][sec_acq_time[indx].sec_count_day_0_3].table_id= sub_table_params.table_id;
                        sec_acq_time[indx].sec_day_0_3[cur_day_offset][sec_acq_time[indx].sec_count_day_0_3].sec_size = size;
                        sec_acq_time[indx].sec_count_day_0_3++;
                    break;

                    case TID_EIT_SC_DAYS_4_7_ACTUAL:
                    case TID_EIT_SC_DAYS_4_7_OTHER:
                        sec_acq_time[indx].sec_day_4_7[cur_day_offset+4][sec_acq_time[indx].sec_count_day_4_7].section_acquired_time = OSTimeGet();
                        sec_acq_time[indx].sec_day_4_7[cur_day_offset+4][sec_acq_time[indx].sec_count_day_4_7].section_number = section_number;
                        sec_acq_time[indx].sec_day_4_7[cur_day_offset+4][sec_acq_time[indx].sec_count_day_4_7].table_id= sub_table_params.table_id;
                        sec_acq_time[indx].sec_day_4_7[cur_day_offset+4][sec_acq_time[indx].sec_count_day_4_7].sec_size = size;
                        sec_acq_time[indx].sec_count_day_4_7++;
                    break;
                }
                break;
            }
            indx++;
        }
    }
}
#endif

/*******************************************************************************
*
*  Function Name : AddEitScSection
*  Description   : Add new section to a EIT-SCH subtable.
*
*  Parameters    : SUB_TABLE *self, SECTION *section
*  Changes       : table_eit_sch
*  Returns       : None.
*
******************************************************************************/
static void AddEitScSection(SUB_TABLE *self, SECTION *section)
{
    STATUS              status = OK;
    DB_ACCESS_CONTROL   access;
    EIT_SEC_IDENTITY    eitsc_sec_identity;
    UBYTE               segment_last_section_number = 0;
    UBYTE               segment_number = 0;
    UBYTE               segment_section_number = 0;
    UBYTE               segment_last_section = 0;
    UBYTE               last_sec_num = 0;
    UBYTE               *sec_data = NULL;
#ifdef EITSC_FAST_LOAD
    USHORT              indx=0;
    USHORT              cur_day_offset=0;
    USHORT              st_offset=0;
    USHORT              end_offset=0;
    USHORT              st_seg_num=0;
    USHORT              end_seg_num=0;
    SVC_LIST            *curr = NULL;
#endif /* #ifdef EITSC_FAST_LOAD */

#ifdef EITSC_FAST_LOAD_DEBUG
    static ULONG f_first_tick;
    ULONG curr_ticks;
/*CQ 897288*/
    if (f_eit_sec_rcv == 0)
    {
        f_eit_sec_rcv = 1;
        curr_ticks = f_first_tick = OSTimeGet();
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddEitScSection","EIT Schedule First Section Received at Tick=%ld.\n", f_first_tick));
        eitsc_start_time = f_first_tick;
    }
    else
    {
        curr_ticks = OSTimeGet();
    }
#endif /* #ifdef EITSC_FAST_LOAD_DEBUG */

    sec_data = section->class->GetSectionData(section);
    EitExtractSectionIdentity(sec_data, &eitsc_sec_identity);
    last_sec_num = (*section->class->GetLastSectionNumber)(section);
    segment_number = (UBYTE)SEGMENT_NUMBER(eitsc_sec_identity.section_number);
    segment_section_number = (UBYTE)SEGMENT_SECTION_NUMBER(eitsc_sec_identity.section_number);
#if  defined(EITSC_FAST_LOAD)
        curr = svc_list_head_ptr;
        /*Search for the service*/
        while (curr != NULL)
        {
            if ((curr->svc_ref.service_id == eitsc_sec_identity.svc_ref.service_id)&&
                (curr->svc_ref.transport_stream_id == eitsc_sec_identity.svc_ref.transport_stream_id) &&
                (curr->svc_ref.original_network_id == eitsc_sec_identity.svc_ref.original_network_id) &&
                (STATUS_SET(curr->service_acq_status, SVC_LIST_STATE_ENABLED)))
            {
                break;
            }
            curr = curr->next;
        }
        if(curr == NULL)
        {
            return;
        }

#if (EITSC_FAST_LOAD < FOUR_DAY)
        if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
        {
            cur_day_offset = ((USHORT)(segment_number / DAY_SEGMENT_SIZE)) ;
            st_offset = g_eitsc_days_acquired;
            end_offset = g_eitsc_days_acquired + EITSC_SPLIT_DAY;
        for(indx=0; indx<(g_eitsc_days_acquired + EITSC_SPLIT_DAY); indx++)
        {
            if (((int)(curr->state[indx]) & SVC_COMPLETE ) != SVC_COMPLETE)
            {
                st_offset = indx;
                end_offset = ( g_eitsc_days_acquired  + EITSC_SPLIT_DAY );
                st_seg_num = st_offset *  DAY_SEGMENT_SIZE;
                end_seg_num = end_offset * DAY_SEGMENT_SIZE ;
                break;
            }
        }
        st_seg_num = (st_offset *  DAY_SEGMENT_SIZE);
        end_seg_num =  end_offset * DAY_SEGMENT_SIZE ;
        /*Skip all the Section that does not fall under the offset*/
        if ((cur_day_offset < st_offset) ||
             (cur_day_offset >= end_offset))
        {
            return;
        }
    }
#endif
#endif

#ifdef EITSC_OPEN_FILTER_MONITORING
    if (EITSC_TABLE_STATE_MONITORING == table_eit_sc.acquisition_state)
    {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddEitScSection", "svc <%d %d %d>, D: %d, sec num %d, last sec num %d",
                            self->table_id_extension_1,
                            self->table_id_extension_2,
                            self->table_id_extension_3,
                            ((SUB_TABLE_EIT_SC *)self)->days,
                            eitsc_sec_identity.section_number,
                            last_sec_num));
    }
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */

    if (SECTION_NOT_ACQUIRED(((SUB_TABLE_EIT_SC *)self)->sections_acquired, segment_number, segment_section_number))
    {
        if (SEGMENT_EMPTY(((SUB_TABLE_EIT_SC *)self)->sections_acquired, segment_number))
        {
            segment_last_section_number = GET_SEGMENT_LAST_SECTION_NUMBER(section); /* extract from section */
            segment_last_section = (UBYTE)SEGMENT_SECTION_NUMBER(segment_last_section_number);
            SEGMENT_LAST_SECTION(((SUB_TABLE_EIT_SC *)self)->sections_acquired, segment_number, segment_last_section);
            ((SUB_TABLE_EIT_SC *)self)->last_table_id = GET_LAST_TABLE_ID(section);

        }

        /* setup access structure */
        access.table = (TABLE*)&table_eit_sc;
        access.sub_table = self;
        access.section = NULL;
        access.day_offset = (USHORT)(segment_number / DAY_SEGMENT_SIZE);
        access.start_date = ((SUB_TABLE_EIT_SC *)self)->inter_start_date; /* will be 0 on 1st pass */

        /* should only fail if we fail to allocate the initial memory for the 4 day memory event data chunk */
        EXT_INFO_STORE2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddEitScSection", "S:%d; T:%d; N:%d",
                            self->table_id_extension_1,
                            self->table_id_extension_2,
                            self->table_id_extension_3));

#ifdef ENABLE_EMD_SUPPORT

        status = DistillSection(&access, (*section->class->GetSectionData)(section), table_eit_sc.acquisition_state);

#else /* !ENABLE_EMD_SUPPORT */

        status = DistillSection(&access, (*section->class->GetSectionData)(section));

#endif /* ENABLE_EMD_SUPPORT */
        if (status == OK)
        {
            /* initialise self->inter_start_date if needed */
            if ((((SUB_TABLE_EIT_SC *)self)->inter_start_date == 0) && (access.start_date != 0))
            {
                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddEitScSection", "EIT Received S:%u\tD:%i", self->table_id_extension_1, ((SUB_TABLE_EIT_SC *)self)->days));
                ((SUB_TABLE_EIT_SC *)self)->inter_start_date = access.start_date;
            }
            SECTION_ACQUIRED(((SUB_TABLE_EIT_SC *)self)->sections_acquired, segment_number, segment_section_number);
        }
        else
        {
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddEitScSection", "EIT Failed mem for init S: %u", self->table_id_extension_1));
        }

        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
        CaptureSectionDebug(self, cur_day_offset, eitsc_sec_identity.section_number,section->size);
#endif
    }

  /* check for sub-table complete */
#if defined(EITSC_FAST_LOAD) && (EITSC_FAST_LOAD < FOUR_DAY)
    if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
    {
        for (segment_number = st_seg_num; segment_number < end_seg_num; segment_number++)
        {
            if (((SUB_TABLE_EIT_SC *)self)->sections_acquired[segment_number]) /* all bits reset when segment complete */
            {
                break;
            }
        }

        if (segment_number == end_seg_num)
        {
            for(indx=st_offset; indx<end_offset; indx++)
            {
                if (curr != NULL)
                {
                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "AddEitScSection",
                                    "EIT Schedule acquired for a day[%d] service [%u %u %u]",
                                    indx,
                                    self->table_id_extension_1,
                                    self->table_id_extension_2,
                                    self->table_id_extension_3));
                    /*CQ 897288*/
                    curr->state[indx] = (SERVICE_STATE)SVC_COMPLETE;
                    g_svc_count_tbl[indx]++;
                }
            }

#if defined(EITSC_FAST_LOAD_DEBUG)
            CaptureSubtableCompleteDebug(self, eitsc_sec_identity.table_id, g_eitsc_days_acquired,
                                    (curr_ticks-f_first_tick), eitsc_sec_identity.section_number,
                                    last_sec_num, segment_number,  eitsc_sec_identity.ver_no);
#endif
        }
    }
#endif

    for (segment_number = 0; segment_number <= ((SUB_TABLE_EIT_SC *)self)->max_segment_number; segment_number++)
    {
        if (((SUB_TABLE_EIT_SC *)self)->sections_acquired[segment_number]) /* all bits reset when segment complete */
        {
            break;
        }
    }


    if (segment_number == (((SUB_TABLE_EIT_SC *)self)->max_segment_number + 1))
    {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "AddEitScSection",
            "EIT Schedule ST_COMPLETE D%d service [%u %u %u]",
            ((SUB_TABLE_EIT_SC *)self)->days,
            self->table_id_extension_1,
            self->table_id_extension_2,
            self->table_id_extension_3));
        SET_STATUS(self->status, ST_COMPLETE);
#if defined(EITSC_FAST_LOAD) && (EITSC_FAST_LOAD >= FOUR_DAY)
        cur_day_offset = EitscGetDaysFromTableId(eitsc_sec_identity.table_id);
        if (curr != NULL)
        {
#ifndef EIT_PERIODIC_FAST_LOAD
            curr->state[cur_day_offset] = SVC_COMPLETE;
#endif
            g_svc_count_tbl[cur_day_offset]++;
        }

        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddEitScSection","VMJ ST_COMPLETE of Service %d of table 0x%x  service_count [%u]\n", self->table_id_extension_1, eitsc_sec_identity.table_id, g_svc_count_tbl[cur_day_offset]));

#endif

#if ((EITSC_FAST_LOAD >= FOUR_DAY ) && defined(EITSC_FAST_LOAD_DEBUG))
        CaptureSubtableCompleteDebug(self, eitsc_sec_identity.table_id,
                    EITSC_SPLIT_DAY, (curr_ticks-f_first_tick),
                    eitsc_sec_identity.section_number, last_sec_num,
                    segment_number,  eitsc_sec_identity.ver_no);
#endif
    }
}

/*******************************************************************************
*
*  Function Name : ResetSectionsAcquired
*  Description   : Reset sections acquired of given EIT-SCH subtable.
*
*  Parameters    : SUB_TABLE *self
*  Changes       : table_eit_sc
*  Returns       : None.
*
******************************************************************************/
static void ResetSectionsAcquired(SUB_TABLE *self)
{
    /*CQ 897288*/
#ifndef STORE_EITSC_ONLY_IN_CDB
    UBYTE segment_number = 0;
#endif /*STORE_EITSC_ONLY_IN_CDB */

#if  defined(EITSC_FAST_LOAD)
    USHORT indx;
    SVC_LIST *curr;
    curr = svc_list_head_ptr;
#endif

#ifndef STORE_EITSC_ONLY_IN_CDB
    for (segment_number = 0; segment_number < NUM_OF_SEGMENTS; segment_number++)
    {
        EMPTY_SEGMENT(((SUB_TABLE_EIT_SC*)self)->sections_acquired, segment_number);
    }
#endif
    /* Reset dates & times to zero until sub table used */
    ((SUB_TABLE_EIT_SC*)self)->inter_start_date = 0;

    SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
    RESET_STATUS(self->status, ST_COMPLETE);
    RESET_STATUS(self->status, ST_NEW_VERSION);

#if  defined(EITSC_FAST_LOAD)
    if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
    {
        while(curr != NULL)
        {
            if ((curr->svc_ref.service_id == self->table_id_extension_1) &&
            (curr->svc_ref.transport_stream_id == self->table_id_extension_2) &&
            (curr->svc_ref.original_network_id == self->table_id_extension_3) &&
            (STATUS_SET(curr->service_acq_status, SVC_LIST_STATE_ENABLED)))
            {
#if (EITSC_FAST_LOAD < FOUR_DAY)
                for (indx=0;indx<NUM_OF_DAYS;indx++)
                {
                    /*CQ 897288*/
                    curr->state[indx] = (SERVICE_STATE)SVC_EMPTY;
                    /*CDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ResetSectionsAcquired","ResetAllSections Svc Count of day %d = %d svcId %d\n",indx, svc_count_tbl[indx], curr->svc_ref.service_id));*/
                    if (g_svc_count_tbl[indx] != 0)
                        g_svc_count_tbl[indx] -= 1;
                }
#else
                indx = EitscGetDaysFromTableId(((SUB_TABLE_EIT_SC *)self)->table_id);
                if (g_svc_count_tbl[indx] != 0)
                    g_svc_count_tbl[indx] -= 1;

                curr->state[indx] = SVC_EMPTY;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ResetSectionsAcquired"," ResetAllSections Svc Count of day %d = %d svcId %d\n",indx, g_svc_count_tbl[indx], curr->svc_ref.service_id));
#endif
                break;
            }

            curr = curr->next;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ResetSectionsAcquired","Reset Service Id %d\n",self->table_id_extension_1));
    }
#endif

#if !defined(STORE_EITSC_ONLY_IN_CDB)
    /* free intermediate events data too */
    EitReleaseInter(self);
#endif
}


/*******************************************************************************
*
*  Function Name : SetEitScSegmentRange
*  Description   : Update segment range of section in an EIT-SCH subtable.
*
*  Parameters    : SUB_TABLE *self, SECTION *section
*  Changes       : table_eit_sch
*  Returns       : None
*
******************************************************************************/
static void SetEitScSegmentRange(SUB_TABLE *self, SECTION *section)
{
    UBYTE last_section_number;  /* refers to sub-table */
    UBYTE last_segment_number;
    UBYTE segment_number;

    last_section_number = (*section->class->GetLastSectionNumber)(section);
    last_segment_number = (UBYTE)SEGMENT_NUMBER(last_section_number);

    /*
    * self->max_segment_number is calculated when an EIT SC subtable is added by the EPG and used
    * to limit the amount of EIT SC stored in RAM last_segment_number (1 segment = 3 hours) is the
    * actual amount of EIT SC being broadcast for this subtable the following code will set out-of-range
    * (i.e. all sections set to acquired) segments that are bigger than the smaller of these 2 values
    * This means that no EIT will be stored/processed that is either more than the max Core will
    * allow in RAM or more than is currently being broadcast
    */
    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetEitScSegmentRange",
                                "EITSC max_segment_number for service sid[%u] tid[%u] nid[%u] day[%d]",
                                last_segment_number,
                                ((SUB_TABLE_EIT_SC *)self)->table_id_extension_1,
                                ((SUB_TABLE_EIT_SC *)self)->table_id_extension_2,
                                ((SUB_TABLE_EIT_SC *)self)->table_id_extension_3,
                                ((SUB_TABLE_EIT_SC *)self)->days));

    if (last_segment_number < ((SUB_TABLE_EIT_SC *)self)->max_segment_number)
    {
        for (segment_number = MAX_SEGMENT_NUMBER; segment_number >  last_segment_number; segment_number--)
        {
            SEGMENT_OUT_OF_RANGE(((SUB_TABLE_EIT_SC *)self)->sections_acquired, segment_number);
        }
    }
    else
    {
        for (segment_number = MAX_SEGMENT_NUMBER; segment_number >  ((SUB_TABLE_EIT_SC *)self)->max_segment_number; segment_number--)
        {
            SEGMENT_OUT_OF_RANGE(((SUB_TABLE_EIT_SC *)self)->sections_acquired, segment_number);
        }
    }
}

/*******************************************************************************
*
*  Function Name : EitscAcquisitionParams
*  Description   : Get acquisition params of given subtable.
*
*  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMS *acquisition_params,
*                  USHORT *timeout
*  Changes       : None.
*  Returns       : None.
*
******************************************************************************/
static void EitscAcquisitionParams(SUB_TABLE *self, ACQUISITION_PARAMS *acquisition_params, USHORT *timeout)
{
    acquisition_params->pid = (self->parent->class->GetPid)(self);
    *timeout = (self->parent->class->GetTimeout)(self->parent, self);
#ifdef EITSC_FAST_LOAD
    acquisition_params->last_section_number = 0;
#endif
    /* Added & moved for the more stringent HDI checks */
    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;

    if(STATUS_SET(self->status, ST_COMPLETE))
    {
        #if defined (EITSC_FAST_LOAD) && defined(EIT_PERIODIC_FAST_LOAD)
		    acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
        #else
		    acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE_VERSION;
        #endif
    }
    else
    {
        acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
    }
}

/*******************************************************************************
*
*  Function Name : AcquisitionParamsEITSC
*  Description   : Get acquisition params of given subtable.
*
*  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMS *acquisition_params,
*                  USHORT *timeout
*  Changes       : None.
*  Returns       : None.
*
******************************************************************************/
static void AcquisitionParamsEITSC(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS acquisition_params;
    SUB_TABLE_PARAMS sub_table_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;
    EitscAcquisitionParams(self, &acquisition_params, timeout);

    do
    {
#if defined (CDI) && defined (EITSC_FAST_LOAD)
        if (table_eit_sc.acquisition_state == EITSC_TABLE_STATE_ACQUISITION)
        {
            acq_params->type = ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS;
        }
#endif

#if defined (EITSC_OPEN_FILTER_MONITORING)
        if ((EITSC_TABLE_STATE_MONITORING == table_eit_sc.acquisition_state)
                && (EXTENSIONS_NONE == self->type))
        {
            acq_params->type = ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS;
}
#endif

        if (acq_params->type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS)
        {
            memcpy(&acq_params->params, &acquisition_params, sizeof(acquisition_params));
        }
#if defined (EITSC_OPEN_FILTER_MONITORING) || (defined (EITSC_FAST_LOAD) && defined (CDI))
        else
        {
            (*self->class->SubTableParams)(self, &sub_table_params);
            SetFilterParams(&(acq_params->params.sec_filt), &acquisition_params, &sub_table_params);
            COREEitscFillTableIdMask(sub_table_params.table_id,
                                    &acq_params->params.sec_filt.value[0],
                                    &acq_params->params.sec_filt.mask[0],
                                    &acq_params->params.sec_filt.mode[0]);
            COREEitscFillSectionNumberMask(&acq_params->params.sec_filt.value[4],
                                            &acq_params->params.sec_filt.mask[4],
                                            &acq_params->params.sec_filt.mode[4]);
        }
#endif
    } while (FALSE);
}

/*******************************************************************************
*
*  Function Name : GetDaySegmentOffset
*  Description   : Returns offset between given day and start day of subtable
*                  given.
*
*  Parameters    : SUB_TABLE *self, USHORT date, EITSC_DATA_FORM data_form
*  Changes       : None
*  Returns       : USHORT (day_difference)
*
******************************************************************************/
static USHORT GetDaySegmentOffset(SUB_TABLE *self, USHORT date, EITSC_DATA_FORM data_form)
{
    USHORT day_difference;
    USHORT form_start_date = 0;

    /*** CQ882336 ***/
    /* EIT data format type will be used to identify corresponding fomat start date in terms of MJD. */
    if(data_form == NORM_EITSC_DATA)
    {
        form_start_date = ((SUB_TABLE_EIT_SC *)self)->norm_start_date;
    }
    else if(data_form == INTER_EITSC_DATA)
    {
        form_start_date = ((SUB_TABLE_EIT_SC *)self)->inter_start_date;
    }

    if(date >= form_start_date)
    {
        day_difference = (USHORT)(date - form_start_date);

        if(day_difference >= NUM_OF_DAYS)
        {
          day_difference = DATE_NOT_IN_SUB_TABLE;
        }
    }
    else
    {
        day_difference = DATE_NOT_IN_SUB_TABLE;
    }

    return (day_difference);
}



/*******************************************************************************
*
*  Function Name : GetDays
*  Description   : Get days of EIT-SCH.
*
*  Parameters    : SUB_TABLE *self
*  Changes       : None.
*  Returns       : EIT_SCHED_DAYS
*
******************************************************************************/
static EIT_SCHED_DAYS GetDays(SUB_TABLE *self)
{
  return (((SUB_TABLE_EIT_SC *)self)->days);
}

/*******************************************************************************
*
*  Function Name :  SetNextSubTableEITSC
*  Description   :  Update self->next pointer.
*
*  Parameters    :  SUB_TABLE *self, SUB_TABLE *next
*  Changes       :  table_eit_sch
*  Returns       :  None.
*
******************************************************************************/
static void SetNextSubTableEITSC(SUB_TABLE *self, SUB_TABLE *next)
{
  self->next = next;
}


#ifdef EITSC_FAST_LOAD
/*******************************************************************************
*
*  Function Name :  InvokeResetSection
*  Description   :  Resets the section acquired of self
*
*  Parameters    :  SUB_TABLE *self
*  Changes       :  table_eit_sch
*  Returns       :  None.
*
******************************************************************************/
void InvokeResetSection(SUB_TABLE *self)
{
    CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InvokeResetSection", "ResetSectionsAcquired Calling"));
    ResetSectionsAcquired(self);
}
#endif /* EITSC_FAST_LOAD */

#ifdef TEST_FILTER_USAGE
/*******************************************************************************
*
*  Function Name :  GetDaysFromSubTable
*  Description   :  gets the day for which sub table belongs
*
*  Parameters    :  SUB_TABLE *eit_subtable
*  Changes       :  None
*  Returns       :  None.
*
******************************************************************************/
ULONG GetDaysFromSubTable(SUB_TABLE* eit_subtable)
{
    SUB_TABLE_EIT_SC *temp = (SUB_TABLE_EIT_SC*)eit_subtable;
    return (temp->days);
}
#endif /*TEST_FILTER_USAGE*/


#ifdef CDB_USED
/****************************************************************************
 *
 *  Function Name : GetEitScDays
 *  Description   :
 *
 *  Parameters    : SUB_TABLE_EIT_SC *sub_table, USHORT *service_index
 *
 *  Modifies      :
 *
 *  Returns       : OK
 *
 ******************************************************************************/
USHORT  GetEitScDays(DB_ACCESS_CONTROL *db_access)
{
    USHORT  days;
    /*CQ 666245*/
    days = (USHORT)((SUB_TABLE_EIT_SC*)db_access->sub_table)->class->GetDays(db_access->sub_table);
    return days;
}

#endif /* CDB_USED */

#ifdef TRUST_EITSC_FLAG_FROM_SDT
/*******************************************************************************
 *
 *  Function Name : ConfigureEitscSubtable
 *  Description   : Configures the field eitsc_flag_in_sdt in the
 *                :      SUB_TABLE_EIT_SC
 *  Parameters    : SUB_TABLE *self, BOOLEAN eitsc_flag
 *  Changes       : eitsc_flag_in_sdt
 *  Returns       : NONE
 *
 ******************************************************************************/
void ConfigureEitscSubtable(SUB_TABLE *self, BOOLEAN eitsc_flag)
{
    SUB_TABLE_EIT_SC * sub_table = (SUB_TABLE_EIT_SC *)self;
    if(sub_table != NULL)
    {
        SET_FLAG(sub_table->eitsc_flag_in_sdt, SDT_ACQUIRED);
        if(eitsc_flag == TRUE)
        {
            SET_FLAG(sub_table->eitsc_flag_in_sdt, EITSC_AVAILABLE);
            if (TRUE == EitscIsStateProperToScheduleSubTable())
            {
                /* If the subtable was never scheduled, we have to schedule it */
                if((!FLAG_STATUS(sub_table->eitsc_flag_in_sdt, EITSC_ST_SCHEDULED)) &&
                ((sub_table->days == DAYS_0_3) ||(STATUS_SET(sub_table->status, ST_FULL_DEPTH_SCHEDULE))))
                {
                    (*sub_table->class->SetPriority)((SUB_TABLE *)sub_table, HIGH_PRIORITY);
                    (void)EitscScheduleSubTable(sub_table);
                    EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigureEitscSubtable","The eitsc flag is TRUE & scheduled for <serv_id:%d ts_id %d nw_id %d >",self->table_id_extension_1,self->table_id_extension_2,self->table_id_extension_3));
                }
                else
                {
                    EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigureEitscSubtable","SCHEDULED EARLIER"));
                }
            }
        }
        else
        {
            RESET_FLAG(sub_table->eitsc_flag_in_sdt, EITSC_AVAILABLE);
            EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigureEitscSubtable","The eitsc flag is FALSE"));

            /* since the table eitsc flag has been update to false, it has to be descheduled.*/
            if(FLAG_STATUS(sub_table->eitsc_flag_in_sdt, EITSC_ST_SCHEDULED))
            {
                /* set the flag that it has been descheduled */
                (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                RESET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
            }
        }
    }
}
#endif /*TRUST_EITSC_FLAG_FROM_SDT*/

/*******************************************************************************
 *
 *  Function Name : EitscScheduleSubTable
 *  Description   : schedule EITSC sub table
 *  Parameters    : SUB_TABLE_EIT_SC *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscScheduleSubTable(SUB_TABLE_EIT_SC *self)
{
    STATUS status = OK;

    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscScheduleSubTable",
        "svc <%d %d %d> days %d",
        self->table_id_extension_1, self->table_id_extension_2, self->table_id_extension_3, self->days));
    do
    {
#ifdef TRUST_EITSC_FLAG_FROM_SDT
/*According to Evolution architecture, if we enable EITSC_FAST_LOAD, we have to enable TRUST_EITSC_FLAG_FROM_SDT. but in case of ISDBT, we do EIT scan to acquire EIT for 3rd party services for which the EITSC flag in SDT may not be set always. So, we need the below check to be present */
        if((FLAG_STATUS(self->eitsc_flag_in_sdt, EITSC_AVAILABLE) && !FLAG_STATUS(self->eitsc_flag_in_sdt, EITSC_ST_SCHEDULED))
#ifdef ENABLE_ISDBTb_SUPPORT
        ||  (EitscScan_IsRunning() == TRUE)
#endif
        )
        {
            SET_FLAG(self->eitsc_flag_in_sdt, EITSC_ST_SCHEDULED);
            (*self->parent->acquisition_control->class->ScheduleSubTable)((SUB_TABLE *)self, (*self->class->GetPriority)((SUB_TABLE *)self));
            EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScheduleSubTable","Scheduling for service %u",
                self->table_id_extension_1));
        }
        else if (FLAG_STATUS(self->eitsc_flag_in_sdt, EITSC_ST_SCHEDULED))
        {
            status = NOT_OK;
            EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscScheduleSubTable","  EIT already scheduled for svc <%d %d %d> days %d",
                                self->table_id_extension_1, self->table_id_extension_2, self->table_id_extension_3, self->days));
            break;
        }
        else
        {
            status = NOT_OK;
            EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscScheduleSubTable","  EIT not available for service. So not scheduling subtable for svc <%d %d %d> days %d",
                self->table_id_extension_1, self->table_id_extension_2, self->table_id_extension_3, self->days));
            break;
        }
#else /* TRUST_EITSC_FLAG_FROM_SDT */
        (*self->parent->acquisition_control->class->ScheduleSubTable)((SUB_TABLE *)self, (*self->class->GetPriority)(self));
#endif /* TRUST_EITSC_FLAG_FROM_SDT */
    } while (FALSE);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscDescheduleSubTable
 *  Description   : Deschedule EITSC sub table
 *  Parameters    : SUB_TABLE_EIT_SC *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscDescheduleSubTable(SUB_TABLE_EIT_SC *self)
{
    STATUS status = OK;

#ifdef TRUST_EITSC_FLAG_FROM_SDT
    RESET_FLAG(self->eitsc_flag_in_sdt, EITSC_ST_SCHEDULED);
#endif /*TRUST_EITSC_FLAG_FROM_SDT*/
    (void)(*self->parent->acquisition_control->class->DescheduleSubTable)((SUB_TABLE *)self);

    return status;
}

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
/*******************************************************************************
 *
 *  Function Name : EitscIsSectionRequiredOpenFilterAcquisition
 *  Description   : Check whether incoming section required/not
 *                  during acquisition.
 *  Parameters    : SECTION *section
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static BOOLEAN EitscIsSectionRequiredOpenFilterAcquisition(UBYTE *sec_data)
{
    BOOLEAN is_required = TRUE;
#if (defined (EITSC_FAST_LOAD) && !defined (CDI))
    UBYTE   cur_day_offset = 0;
    UBYTE   section_number = 0;
    UBYTE   segment_number = 0;

    section_number = sec_data[SECTION_NUMBER_OFFSET];
    segment_number = (UBYTE)SEGMENT_NUMBER(section_number);
    cur_day_offset = ((USHORT)(segment_number / DAY_SEGMENT_SIZE));

    /*Skip all the Section that does not fall under the offset*/
    if ((cur_day_offset <  g_eitsc_days_acquired)
        || (cur_day_offset >=  g_eitsc_days_acquired + EITSC_SPLIT_DAY))
    {
        is_required = FALSE;
    }

#endif /* #if (defined (EITSC_FAST_LOAD) && !defined (CDI)) */
    return is_required;
}
#endif

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
/*******************************************************************************
 *
 *  Function Name : EitscIsSectionRequiredOpenFilterAcquisition
 *  Description   : Check whether incoming section required/not
 *                  during monitoring.
 *  Parameters    : SECTION *section
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static BOOLEAN EitscIsSectionRequiredOpenFilterMonitoring(SUB_TABLE *sub_table, UBYTE *sec_data)
{
    BOOLEAN                     is_required = TRUE;
#ifdef EITSC_OPEN_FILTER_MONITORING
    STATUS                      status = NOT_OK;
    EIT_SEC_IDENTITY            eitsc_sec_identity;
    SVC_DATA_EITSC              *svc_data_eitsc = NULL;
    EITSC_DB_DATA               *eitsc_db_data = NULL;
    UBYTE                       days = (UBYTE)DAYS_0_3;

    do
    {
        EitExtractSectionIdentity(sec_data, &eitsc_sec_identity);
        status = (*table_eit_sc.svc_db->LocateItem)(table_eit_sc.svc_db,
                                            (const SERVICE_REF *)&eitsc_sec_identity.svc_ref, (SVC_DATA **)&svc_data_eitsc);
        if (OK != status)
        {
            is_required = FALSE;
            break;
        }

        days = EitscGetDaysFromTableId(eitsc_sec_identity.table_id);
        eitsc_db_data = svc_data_eitsc->eitsc_db_data;
        while ((NULL != eitsc_db_data) && (NULL != eitsc_db_data->sub_table))
        {
            if (eitsc_db_data->sub_table->days == days)
            {
                if ((eitsc_db_data->sub_table->version_number == eitsc_sec_identity.ver_no)
                    && !(STATUS_SET(((SUB_TABLE *)(eitsc_db_data->sub_table))->status, ST_ACQUISITION_STOPPED)))
                {
                    is_required = FALSE;
                }
                else
                {
                    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscIsSectionRequiredOpenFilterMonitoring",
                        "svc <%d %d %d> days %d Existing ver %d Incoming ver %d",
                        eitsc_sec_identity.svc_ref.service_id, eitsc_sec_identity.svc_ref.transport_stream_id,
                        eitsc_sec_identity.svc_ref.original_network_id, days,
                        eitsc_db_data->sub_table->version_number, eitsc_sec_identity.ver_no));
                }

                break;
            }

            eitsc_db_data = eitsc_db_data->next;
        }
    } while (FALSE);
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */

    return is_required;
}
#endif

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
/*******************************************************************************
 *
 *  Function Name : EitscIsSectionRequired
 *  Description   : Check whether incoming section required/not based
 *                  on version check.
 *  Parameters    : void *msg
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN EitscIsSectionRequired(SUB_TABLE *sub_table, UBYTE *sec_data)
{
    BOOLEAN is_required = TRUE;

    do
    {
        if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
        {
            is_required = EitscIsSectionRequiredOpenFilterAcquisition(sec_data);
        }
        else
        {
            is_required = EitscIsSectionRequiredOpenFilterMonitoring(sub_table, sec_data);
        }
    } while (FALSE);

    return is_required;
}

#endif /* #if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) */

/*******************************************************************************
 *
 *  Function Name : EitExtractSectionIdentity
 *  Description   : Extract the field from section Header
 *  Parameters    : SECTION *section
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void EitExtractSectionIdentity(UBYTE *sec_data, EIT_SEC_IDENTITY *eit_sec_identity)
{
    /* Get table ID and service ID */
    eit_sec_identity->table_id = *sec_data;
    sec_data += 3;
    eit_sec_identity->svc_ref.service_id = (*sec_data++ << 8);
    eit_sec_identity->svc_ref.service_id += *sec_data++;
    eit_sec_identity->ver_no = ((*sec_data++ & 0x3E) >> 1);
    eit_sec_identity->section_number = *sec_data++;
    sec_data += 1;
    eit_sec_identity->svc_ref.transport_stream_id = (*sec_data++ << 8);
    eit_sec_identity->svc_ref.transport_stream_id += *sec_data++;
    eit_sec_identity->svc_ref.original_network_id = (*sec_data++ << 8);
    eit_sec_identity->svc_ref.original_network_id += *sec_data;
}

/*******************************************************************************
 *
 *  Function Name : HandleSectionEitsc
 *  Description   : Checks for incoming EITSC section whether required/not.
 *  Parameters    : void *msg
 *  Changes       : none
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN HandleSectionEitsc(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev)
{
    SECTION     *section = NULL;
    UBYTE       table_id = 0;
    UBYTE       *sec_data = NULL;
    BOOLEAN     is_required = TRUE;
    SUB_TABLE   *sub_table = NULL;

    do
    {
        /* When there is no fast load and no open filter monitoring, none of the check is required, simply allow all sections */
#if (!defined (EITSC_FAST_LOAD) && !defined(EITSC_OPEN_FILTER_MONITORING))
        break;
#endif
        /* When there is FAST LOAD enabled for CDI projects, during Acquisition allow all sections */
#if (defined (EITSC_FAST_LOAD) && defined (CDI))
        if (table_eit_sc.acquisition_state == EITSC_TABLE_STATE_ACQUISITION)
        {
            break;
        }
#endif

#if (defined (EITSC_FAST_LOAD) && !defined (CDI) && !defined(EITSC_OPEN_FILTER_MONITORING))
        if (table_eit_sc.acquisition_state == EITSC_TABLE_STATE_MONITORING)
        {
            break;
        }
#endif

#if (!defined (EITSC_FAST_LOAD) && defined(EITSC_OPEN_FILTER_MONITORING))
        if (table_eit_sc.acquisition_state == EITSC_TABLE_STATE_ACQUISITION)
        {
            break;
        }
#endif

        sub_table = GetSubTableFromRequestTag(pld->request_tag, pld->event_qualifier);
        if (NULL == sub_table)
        {
            is_required = FALSE;
            break;
        }
#ifdef EITSC_OPEN_FILTER_MONITORING
        else
        {
            if ((table_eit_sc.acquisition_state == EITSC_TABLE_STATE_MONITORING) && (EXTENSIONS_NONE != sub_table->type))
            {
                break;
            }
        }
#endif

        section = (SECTION *)pld->section_buffer_id;
        sec_data = section->class->GetSectionData(section);
        table_id = sec_data[TABLE_ID_OFFSET];
        if (((table_id >= TID_EIT_SC_DAYS_0_3_ACTUAL) && (table_id <= eit_sc_actual_tids[table_eit_sc.max_4_days]))
            || ((table_id >= TID_EIT_SC_DAYS_0_3_OTHER) && (table_id <= eit_sc_other_tids[table_eit_sc.max_4_days])))
        {
            is_required = EitscIsSectionRequired(sub_table, sec_data);
        }
    } while (FALSE);

    if (TRUE == is_required)
    {
        *event = DBM_EV_QUEUE;
        *dest_id = DBM_TASK;
        *msg_ev = HDI_EV_SECTION_ACQUIRED_XT;
    }

    return is_required;
}


#if (defined (CDI) && defined (EITSC_FAST_LOAD) ) || defined (EITSC_OPEN_FILTER_MONITORING)
/*******************************************************************************
*
*  Function Name : COREEitscFillTableIdMask
*  Description   : Set TableId Mask
*
*  Parameters    : UBYTE table_id,UBYTE *val, UBYTE *mask, UBYTE *mode
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void COREEitscFillTableIdMask(UBYTE table_id, UBYTE *val, UBYTE *mask, UBYTE *mode)
{
    do
    {
        if (EITSC_TABLE_STATE_MONITORING == table_eit_sc.acquisition_state)
        {
            if (DAYS_0_3 == table_eit_sc.max_4_days)
            {
                *mask = 0xFF; /* 1111 1110 */
            }
            else if (DAYS_4_7 == table_eit_sc.max_4_days)
            {
                *mask = 0xFE; /* 1111 111(0) - bracketed one is don't care */
            }
            else
            {
                break;
            }

            /* In mode 0 represents positive filtering and 1 represents negative filtering
             * 0x50 - 0101 0000
             * 0x51 - 0101 0001
             * -------------------
             *        0101 000(0)
             * -------------------
             * Value shall be 0101 0000 and mode shall be 0000 0000
             * Hence 0101 000(0), ()is don't care for DAYS_4_7, it will allow sections
             * for 0x50 or/and 0x51
             *
             * 0x60 - 0110 0000
             * 0x61 - 0110 0001
             * -------------------
             *        0110 000(0)
             * -------------------
             * Value shall be 0110 0000 and mode shall be 0000 0000
             * Hence 0110 000(0), ()is don't care for DAYS_4_7, it will allow sections
             * for 0x60 or/and 0x61
             */

            if ((table_id >= 0x50) && (table_id <= 0x5F))
            {
                *val = 0x50; /* 0101 000(0) - ()is don't care for DAYS_4_7 */
                *mode = 0x00; /* 0000 0000 */
            }
            else if ((table_id >= 0x60) && (table_id <= 0x6F))
            {
                *val = 0x60; /* 0110 000(0) - ()is don't care for DAYS_4_7 */
                *mode = 0x00; /* 0000 0000 */
            }
            else
            {
                break;
            }

            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "COREEitscFillTableIdMask",
                "table_id 0x%x, val 0x%x, mask 0x%x, mode 0x%x", table_id, *val, *mask, *mode));
        }
    } while (FALSE);
}

/*******************************************************************************
*
*  Function Name : COREEitscFillSectionNumberMask
*  Description   : Set Section Number Mask
*
*  Parameters    : UBYTE *val, UBYTE *mask, UBYTE *mode
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void COREEitscFillSectionNumberMask(UBYTE *val, UBYTE *mask, UBYTE *mode)
{
    if (EITSC_TABLE_STATE_MONITORING == table_eit_sc.acquisition_state)
    {
        /* In mode 0 represents positive filtering and 1 represents negative filtering
         * section number 0x00 - 0000 0000 is expected
         *
         * Value should be 0000 000(1) and mode shall be 0000 000(1)
         * Hence 0000 000(*), if this * is not 1, it will allow, thus section 0
         * will arrive
         */

        *mask = 0xFF; /* 1111 1111 - here all bits has to considered */
        *val = 0x00; /* 0000 0000 - all are expected to be 0 */
        *mode = 0x00; /* 0000 0000 - all are positively filtered */

        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "COREEitscFillSectionNumberMask[Monitoring]",
                                    "val 0x%x, mask 0x%x, mode 0x%x", *val, *mask, *mode));
    }
#ifdef EITSC_FAST_LOAD
    else  /* in case of first time collection */
    {
        *mode = 0x00;
        switch(EITSC_SPLIT_DAY)
        {
            case 1:
            *mask = 0xC0;
            break;
            case 2:
            *mask = 0x80;
            break;
            case 4:
            *mask = 0x00;
            break;
            default:
            /* nothing */
            break;
        }

        switch (g_eitsc_days_acquired)
        {
            case 0:
            *val = 0x00; /* (00)00 0000 - MSB two bits are expected to be 00 */
            break;
            case 1:
            *val = 0x40; /* (01)00 0000 - MSB two bits are expected to be 01 */
            break;
            case 2:
            *val = 0x80; /* (10)00 0000 - MSB two bits are expected to be 10 */
            break;
            case 3:
            *val = 0xC0; /* (11)00 0000 - MSB two bits are expected to be 11 */
            break;
            default:
            /* do nothing */
            break;
        }
        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREEitscFillSectionNumberMask[FTA]",
                                    "val 0x%x, mask 0x%x, mode 0x%x", *val, *mask, *mode));
    }
#endif /* EITSC_FAST_LOAD */
}
#endif /* #if (defined (CDI) && defined (EITSC_FAST_LOAD) ) || defined (EITSC_OPEN_FILTER_MONITORING)*/

