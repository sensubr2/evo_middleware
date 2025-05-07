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
*  Task/Module Name    :  DBManager: EIT-SC Database Access Control
*  File Name           :  eitsc_db.c
*  Author              :  Ian Parsons
*  Originated          :  07/04/96
*
*  Description         :  Functions used to acquired event information
*                         in EIT-SC. They are called from DVBSI.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:54:44  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "tv_core.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "eitsc_st.h"
#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "svc_db.h"
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
#include "eitsc_tb.h"
#include "eitdata.h"

#ifdef CIRCULAR_GUIDE_SUPPORT
#define END_OF_DAY (86400)

static UBYTE FindNextCircularStOffset(UBYTE st_offset, BOOLEAN backward_req);
static void FindNextForwardPossibleDay(USHORT prev_subtable_start_date,
                                    UBYTE reqd_st_offset,
                                    NDS_TIME curr_nds_time,
                                    UBYTE st_offset,
                                    USHORT *subtable_start_date,
                                    GRID_WINDOW_REQ *grid_req);
static void FindNextBackwardPossibleDay(USHORT prev_subtable_start_date,
                                    UBYTE reqd_st_offset,
                                    UBYTE st_offset,
                                    USHORT *subtable_start_date,
                                    GRID_WINDOW_REQ *grid_req);
#endif /* CIRCULAR_GUIDE_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : LocateEitSchedSubTable
 *  Description   : Locate EIT-SC subtable of given parameters (table extensions
 *                  and date). The subtable pointer is asigned in "access".This
 *                  function should be invoked individually for norm and inter
 *                  eit data formats and corresponding start dates will be used
 *                  to calculate day segment offset to provide access to subtable.
 *
 *  Parameters    : DB_ACCESS_CONTROL *access,
 *                  TID_EXTENSIONS *tid_extensions, USHORT mjd_date,
 *                  EITSC_DATA_FORM data_form
 *  Changes       : None.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS LocateEitSchedSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions, USHORT mjd_date, EITSC_DATA_FORM data_form)
{
    STATUS status = DB_SUB_TABLE_UNAVAILABLE;
    USHORT utc_mjd;
    EIT_SCHED_DAYS max_day_group;
    EIT_SCHED_DAYS day_group;
    SHORT day_offset;
    SHORT day_required;
    SUB_TABLE *sub_table;

    if (access->table != NULL)
    {
        if (GetMJD(&utc_mjd) == OK)
        {
            max_day_group = (*table_eit_sc.class->GetMax4Days)((TABLE *)&table_eit_sc);
            day_offset = (SHORT)(mjd_date - utc_mjd);
            if(day_offset < 0)
            {
                day_offset = 0;
            }
            day_required = DATE_NOT_IN_SUB_TABLE;
            day_group = (EIT_SCHED_DAYS)(day_offset / NUM_OF_DAYS);
            if((day_offset >= 0)&& (day_group <= max_day_group))
            {
                do
                {
                    if ((sub_table = GetEitScSubTable((TABLE *)&table_eit_sc, tid_extensions, day_group)) != NULL)
                    {
                        day_required = (*((SUB_TABLE_EIT_SC*)sub_table)->class->GetDaySegmentOffset)(sub_table, mjd_date, data_form);
                        if (day_required != DATE_NOT_IN_SUB_TABLE)
                        {
                            access->sub_table = sub_table;
                            access->day_offset = day_offset;

                            /*** CQ882336 ***/
                            /* EIT data format type will be used to identify and provide corresponding  fomat start date in terms of MJD */
                            if(data_form == NORM_EITSC_DATA)
                            {
                                access->start_date = ((SUB_TABLE_EIT_SC*)sub_table)->norm_start_date;
                            }
                            else if(data_form == INTER_EITSC_DATA)
                            {
                                access->start_date = ((SUB_TABLE_EIT_SC*)sub_table)->inter_start_date;
                            }
                            status = DB_SUB_TABLE_AVAILABLE;
                        }
                        else
                            day_group++; /* work our way to the end of the sub tables */
                    }
                }
                while ((day_required == DATE_NOT_IN_SUB_TABLE) && (sub_table != NULL) && (day_group <= max_day_group));

#ifdef ENABLE_OOB_SUPPORT
                if((status != DB_SUB_TABLE_AVAILABLE) && /* we haven't found the sub-table already */
                   (day_required == DATE_NOT_IN_SUB_TABLE) && /* day is not in the sub_table */
                   (day_group > max_day_group)) /* we are looking for somthing beyond the cached depth */
                {
                    status = DB_REQUEST_SI_ON_DEMAND;
                }
#endif /* ENABLE_OOB_SUPPORT */
            }
#ifdef ENABLE_OOB_SUPPORT
            else if(day_group > max_day_group)
            {
                status = DB_REQUEST_SI_ON_DEMAND;
            }
#endif /* ENABLE_OOB_SUPPORT */
        }
    }
    else
    {
        status = DB_TABLE_INVALID;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : LockEitSubtableData
 *  Description   : locks the subtable data and returns pointer + start_date
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :ERROR, OK
 *
 ******************************************************************************/
STATUS LockEitSubtableData(DB_ACCESS_CONTROL *access, void **norm_data_header, USHORT *start_date)
{
    STATUS status = ERROR;

    status = EitDataLock(access->sub_table, norm_data_header);
    if (status == OK)
    {
        /*** CQ882336 ***/
        /* Represents MJD start date of Norm EIT data form */
        if(start_date != NULL)
        {
            *start_date = ((SUB_TABLE_EIT_SC*)access->sub_table)->norm_start_date;
        }
    }
    return (status);
}
/*******************************************************************************
 *
 *  Function Name : UnlockEitSubtableData
 *  Description   : unlocks the subtable data
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void UnlockEitSubtableData(DB_ACCESS_CONTROL *access)
{
    EitDataUnlock(access->sub_table);
}

/*******************************************************************************
 *
 *  Function Name : LockEitSubtableInterData
 *  Description   : locks the subtable intermediate data and returns pointer + start_date
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :ERROR, OK
 *
 ******************************************************************************/
STATUS LockEitSubtableInterData(DB_ACCESS_CONTROL *access, void **norm_inter_header, USHORT *start_date)
{
    STATUS status = ERROR;

    status = EitInterDataLock(access->sub_table, norm_inter_header);
    if (status == OK)
    {
        /*** CQ882336 ***/
        /* Represents MJD start date of Inter EIT data form */
        if(start_date != NULL)
        {
            *start_date = ((SUB_TABLE_EIT_SC*)access->sub_table)->inter_start_date;
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : UnlockEitSubtableInterData
 *  Description   : unlocks the subtable data
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void UnlockEitSubtableInterData(DB_ACCESS_CONTROL *access)
{
    EitInterDataUnLock(access->sub_table);
}


/*******************************************************************************
 *
 *  Function Name : GetEitScSubtableDataTag
 *  Description   :  returns the subtables data tag
 *
 *  Parameters    : In: access - access structure
 *                  Out: initialised access
 *                  Out: memory_tag
 *                  Out: start_day
 *  Changes       :
 *  Returns       :ERROR, OK
 *
 ******************************************************************************/
STATUS GetEitScSubtableDataTag(DB_ACCESS_CONTROL *access, TAG *memory_tag, USHORT *start_day)
{
    STATUS status = ERROR;

    if (access->sub_table != NULL)
    {
        if (((SUB_TABLE_EIT_SC*)access->sub_table)->data != NULL)
        {
            *memory_tag = ((SUB_TABLE_EIT_SC*)access->sub_table)->data;
            *start_day = ((SUB_TABLE_EIT_SC*)access->sub_table)->norm_start_date;
            status = OK;
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : LocateFirstEitScSubTable
 *  Description   : This function will locate the first sub-table in the eit-sc
 *                : table based on the tid_extensions provided.
 *
 *  Parameters    : DB_ACCESS_CONTROL *access
 *                : TID_EXTENSIONS *tid_extensions
 *
 *  Changes       : access->sub_table
 *  Returns       : STATUS OK if access->sub_table is non NULL
 *
 ******************************************************************************/
STATUS LocateFirstEitScSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions)
{
    SUB_TABLE *sub_table = NULL;
    EIT_SCHED_DAYS max_days = ((TABLE_EIT_SC*)access->table)->class->GetMax4Days(access->table);
    EIT_SCHED_DAYS days = DAYS_0_3;

    /* search all day-groups for 1st subtable */
    while (days <= max_days)
    {
        sub_table = GetEitScSubTable(access->table, tid_extensions, days);
        if (sub_table != NULL)
        {
            access->sub_table = sub_table;
            break;
        }
        days++;
    }

    return((sub_table != NULL) ? DB_SUB_TABLE_AVAILABLE:DB_SUB_TABLE_UNAVAILABLE);
}

#ifdef ENABLE_EITDB_SUPPORT
/*******************************************************************************
 *
 *  Function Name : LocateLastEitScSubTable
 *  Description   : This function will locate the last sub-table in the eit-sc
 *                : table based on the tid_extensions provided.
 *
 *  Parameters    : DB_ACCESS_CONTROL *access
 *                : TID_EXTENSIONS *tid_extensions
 *
 *  Changes       : access->sub_table
 *  Returns       : STATUS OK if access->sub_table is non NULL
 *
 ******************************************************************************/
STATUS LocateLastEitScSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions)
{
    SUB_TABLE *sub_table = NULL;
    EIT_SCHED_DAYS max_days = ((TABLE_EIT_SC*)access->table)->class->GetMax4Days(access->table);

    /* search all day-groups for Last subtable */
    sub_table = GetEitScSubTable(access->table, tid_extensions, max_days);

    if (sub_table != NULL)
    {
        access->sub_table = sub_table;
    }

    return((sub_table != NULL) ? DB_SUB_TABLE_AVAILABLE:DB_SUB_TABLE_UNAVAILABLE);
}


/*******************************************************************************
 *
 *  Function Name : LocatePrevEitScSubTable
 *  Description   : This function will locate the sub-table in the previous
 *                : day-group relative to the access->sub_table pointer and the
 *                : tid_extensions
 *
 *  Parameters    : DB_ACCESS_CONTROL *access
 *                : TID_EXTENSIONS *tid_extensions
 *
 *  Changes       : access->sub_table
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS LocatePrevEitScSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions)
{
    SUB_TABLE *sub_table = NULL;
    EIT_SCHED_DAYS days;

    if (access->sub_table != NULL)
    {
        days = ((SUB_TABLE_EIT_SC*)access->sub_table)->class->GetDays(access->sub_table);
        /* search all day-groups for subtable, but start in next day-group */
        if(days > DAYS_0_3)
        {
            days--;
            sub_table = GetEitScSubTable(access->table, tid_extensions, days);

            if (sub_table != NULL)
            {
                access->sub_table = sub_table;
            }
        }
    }
    return((sub_table != NULL) ? DB_SUB_TABLE_AVAILABLE:DB_SUB_TABLE_UNAVAILABLE);
}
#endif

/*******************************************************************************
 *
 *  Function Name : LocateNextEitScSubTable
 *  Description   : This function will locate the sub-table in the next
 *                : day-group relative to the access->sub_table pointer and the
 *                : tid_extensions
 *
 *  Parameters    : DB_ACCESS_CONTROL *access
 *                : TID_EXTENSIONS *tid_extensions
 *
 *  Changes       : access->sub_table
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS LocateNextEitScSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions)
{
    SUB_TABLE *sub_table = NULL;
    EIT_SCHED_DAYS max_days = ((TABLE_EIT_SC*)access->table)->class->GetMax4Days(access->table);
    EIT_SCHED_DAYS days;

    if (access->sub_table != NULL)
    {
        days = ((SUB_TABLE_EIT_SC*)access->sub_table)->class->GetDays(access->sub_table);
        /* search all day-groups for subtable, but start in next day-group */
        while (++days <= max_days)
        {
            sub_table = GetEitScSubTable(access->table, tid_extensions, days);
            if (sub_table != NULL)
            {
                access->sub_table = sub_table;
                break;
            }
        }
    }

    return((sub_table != NULL) ? DB_SUB_TABLE_AVAILABLE:DB_SUB_TABLE_UNAVAILABLE);
}


/*******************************************************************************
 *
 *  Function Name : EitScSetCompRun
 *  Description   : Sets subtables comp_status to EIT_COMPRESS_RUNNING
 *                  Protects against synopsis / events being deleted during
 *                  compression
 *
 *  Parameters    : DB_ACCESS_CONTROL *access - pointer to access struct
 *                  containing the subtable we want to work on
 *
 *  Changes       : access->sub_table->comp_status
 *
 *  Returns       :
 *
 ******************************************************************************/
void EitScSetCompRun(DB_ACCESS_CONTROL *db_access)
{
    if (db_access->sub_table != NULL)
    {
       ((SUB_TABLE_EIT_SC*)db_access->sub_table)->comp_status = EIT_COMPRESS_RUNNING;
    }
}

/*******************************************************************************
 *
 *  Function Name : EitScSetCompComplete
 *  Description   : Sets subtables comp_status to EIT_COMPRESSED
 *                  This protects it against being compressed more than once
 *
 *  Parameters    : DB_ACCESS_CONTROL *access - pointer to access struct
 *                  containing the subtable we want to work on
 *
 *  Changes       : access->sub_table->comp_status
 *  Returns       :
 *
 ******************************************************************************/
void EitScSetCompComplete(DB_ACCESS_CONTROL *db_access)
{
    if (db_access->sub_table != NULL)
    {
        ((SUB_TABLE_EIT_SC*)db_access->sub_table)->comp_status = EIT_COMPRESSED;
    }
}

/*******************************************************************************
 *
 *  Function Name : GetEitScSubtableServiceRef
 *  Description   : Sets subtables comp_status to EIT_COMPRESSED
 *                  This protects it against being compressed more than once
 *
 *  Parameters    : DB_ACCESS_CONTROL *access - pointer to access struct
 *                  containing the subtable we want to work on
 *                  service_ref = pointer to service ref to copy data to
 *
 *  Changes       : service_ref
 *  Returns       : OK, ERROR
 *
 ******************************************************************************/
STATUS GetEitScSubtableServiceRef(DB_ACCESS_CONTROL *access, SERVICE_REF *service_ref)
{
    TID_EXTENSIONS eit_ref_extensions;
    STATUS status = ERROR;

    if (access->sub_table != NULL)
    {
        (access->sub_table->class->GetExtensions)(access->sub_table, &eit_ref_extensions);
        service_ref->service_id = eit_ref_extensions.table_id_extension_1;
        service_ref->transport_stream_id = eit_ref_extensions.table_id_extension_2;
        service_ref->original_network_id = eit_ref_extensions.table_id_extension_3;
        status = OK;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetEitScSubtableDays
 *  Description   : Gets the days parameter of a subtable
 *
 *  Parameters    : DB_ACCESS_CONTROL *access - pointer to access struct
 *                  containing the subtable we want to work on
 *                  USHORT *days - pointer to number of days
 *
 *  Changes       : days
 *  Returns       : OK, ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS GetEitScSubtableDays(DB_ACCESS_CONTROL *access, USHORT *days)
{
    STATUS status = ILLEGAL_PARAMETER;

    if (access != NULL && days != NULL)
    {
        *days = (USHORT)((SUB_TABLE_EIT_SC*)access->sub_table)->class->GetDays(access->sub_table);
        status = OK;
    }
    return status;
}

#ifdef CIRCULAR_GUIDE_SUPPORT
/*******************************************************************************
 *  Function Name : FindNextCircularStOffset
 *  Description   : This function calculate the next subtable offset for which the events has to be copied
 *                  This is called when events to be copied is from more than one subtable.
 *  Parameters    : IN st_offset, backward_req
 *  Returns       : UBYTE (st_offset)
 ******************************************************************************/
static UBYTE FindNextCircularStOffset(UBYTE st_offset, BOOLEAN backward_req)
{
    UBYTE max_4_days = (UBYTE)table_eit_sc.max_4_days;
    if (FALSE == backward_req)
    {
        st_offset++;
        if ((max_4_days + 1) == st_offset)
        {
            st_offset = 0;
        }
    }
    else
    {
        if (0 == st_offset)
        {
            st_offset = max_4_days;
        }
        else
        {
            st_offset--;
        }
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNextCircularStOffset",
            "st_off(%d) Backward(%s)",st_offset, ((backward_req == FALSE) ? "FALSE": "TRUE")));

    return st_offset;
}

/*******************************************************************************
 *  Function Name : FindNextForwardPossibleDay
 *  Description   : This function update the grid_req->start_date_time
 *                  This is called when events to be copied is from more than one subtable.
 *  Parameters    : IN prev_subtable_start_date, reqd_st_offset, curr_nds_time, st_offset
 *                : IN,OUT *grid_req, *subtable_start_date
 *  Returns       : none
 ******************************************************************************/
static void FindNextForwardPossibleDay(USHORT prev_subtable_start_date,
                                    UBYTE reqd_st_offset,
                                    NDS_TIME curr_nds_time,
                                    UBYTE st_offset,
                                    USHORT *subtable_start_date,
                                    GRID_WINDOW_REQ *grid_req)
{
    grid_req->start_date_time.mjd  = *subtable_start_date + 4;
    grid_req->start_date_time.mutc = 0;

    /* If we are moving back to the same subtable which initially requested,
       update mjd with first day of requested subtable */
    if ((0 == *subtable_start_date) && (st_offset == reqd_st_offset))
    {
        *subtable_start_date = prev_subtable_start_date;
        grid_req->start_date_time.mjd  = *subtable_start_date;
    }
    else if (0 == st_offset)
    {
        grid_req->start_date_time.mjd  = curr_nds_time.mjd;
    }
    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNextForwardPossibleDay",
            "st_off(%d) st_date(%d) st_start_date(%d)", st_offset, grid_req->start_date_time.mjd, *subtable_start_date));
}

/*******************************************************************************
 *  Function Name : FindNextBackwardPossibleDay
 *  Description   : This function update the grid_req->start_date_time
 *                  This is called when events to be copied is from more than one subtable.
 *  Parameters    : IN prev_subtable_start_date, reqd_st_offset, st_offset
 *                : IN,OUT *grid_req, *subtable_start_date
 *  Returns       : none
 ******************************************************************************/
static void FindNextBackwardPossibleDay(USHORT prev_subtable_start_date,
                                    UBYTE reqd_st_offset,
                                    UBYTE st_offset,
                                    USHORT *subtable_start_date,
                                    GRID_WINDOW_REQ *grid_req)
{
    UBYTE max_4_days = (UBYTE)table_eit_sc.max_4_days;

    grid_req->start_date_time.mjd  = *subtable_start_date - 1;
    grid_req->start_date_time.mutc = END_OF_DAY;

    /* If we are moving back to the same subtable which initially requested,
       update mjd with last day of requested subtable */
    if ((0 == *subtable_start_date) && (st_offset == reqd_st_offset))
    {
        *subtable_start_date = prev_subtable_start_date;
        grid_req->start_date_time.mjd  = *subtable_start_date + 3;
    }
    else if (max_4_days == st_offset)
    {
        grid_req->start_date_time.mjd  = *subtable_start_date + ((max_4_days + 1) * 4 ) - 1;
    }
    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNextBackwardPossibleDay",
            "st_off(%d) st_date(%d) st_start_date(%d)", st_offset, grid_req->start_date_time.mjd, *subtable_start_date));
}

/*******************************************************************************
 *  Function Name : ProcessCircularInBandEvents
 *  Description   : This fuction gets the grid event details through a single core call.
 *                  This also supports in retrieving the event information in circular fashion(across subtable).
 *
 *  Parameters    : IN grid_flags
 *                : IN *grid_req_app
 *                : IN,OUT *grid_resp
 *  Returns       : Status
 ******************************************************************************/
STATUS ProcessCircularInBandEvents(UBYTE grid_flags, GRID_WINDOW_REQ *grid_req_app, GRID_WINDOW_RESP *grid_resp)
{
    STATUS status = NOT_OK;
    NDS_TIME curr_nds_time;
    UBYTE reqd_st_offset = 0; /* to maintain subtable offset */
    UBYTE reqd_day_offset = 0; /* to maintain day offset within  the subtable, ranges from 0-3 */
    SUB_TABLE *serv_sub_table = NULL;
    UBYTE st_offset = 0;
    UBYTE day_offset = 0;
    UBYTE service_count = 0;
    UBYTE num_subtables_to_traverse = 0;
    UBYTE max_4_days = (UBYTE)table_eit_sc.max_4_days;
    DB_ACCESS_CONTROL access;
    EIT_NORM_DATA_HEADER *norm_data = NULL;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data = NULL;
    USHORT subtable_start_date = 0;
    USHORT prev_subtable_start_date = 0;
    TID_EXTENSIONS tid_extensions;
    GRID_WINDOW_REQ app_requested_values;
    GRID_WINDOW_REQ *grid_req = &app_requested_values;
    BOOLEAN backward_req = FALSE;
    CIRC_GRID_WINDOW_REQ circ_grid_req = {NULL, NULL, {0,0}};
    UBYTE i = 0;
    USHORT event_id = 0;
    GRID_SERVICE_INFO *service_info = NULL;

    do
    {
        if (!(grid_flags & (UBYTE)GRID_FLAG_CIRCULAR))
        {
            EIT_CIRCULAR_ERR_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents", "Wrap Around flag not set" ));
            status = NOT_OK;
            break;
        }

        if (grid_flags & (UBYTE)GRID_FLAG_BACKWARD)
        {
            backward_req = TRUE;
        }

        if (GetUtcNdsCurrentTime(&curr_nds_time) != OK)
        {
            EIT_CIRCULAR_ERR_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents", "Current Time not available" ));
            status = NOT_OK;
            break;
        }

        memcpy(grid_req, grid_req_app, sizeof(GRID_WINDOW_REQ));

        /* Force the request to current time, incase of invalid start_date_time request */
        if ((grid_req->start_date_time.mjd < curr_nds_time.mjd) ||
            ((grid_req->start_date_time.mjd == curr_nds_time.mjd) &&
             (grid_req->start_date_time.mutc < curr_nds_time.mutc)))
        {
            EIT_CIRCULAR_ERR_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents","Invalid Time Request[%d %d], forced to current Time[%d %d]",
                    grid_req->start_date_time.mjd,grid_req->start_date_time.mutc,
                    curr_nds_time.mjd,curr_nds_time.mutc));

            grid_req->start_date_time.mjd  = curr_nds_time.mjd;
            grid_req->start_date_time.mutc = curr_nds_time.mutc;
            reqd_st_offset = reqd_day_offset = 0;
        }
        else
        {
            /* Calculate day offset & subtable offset */
            reqd_day_offset = grid_req->start_date_time.mjd - curr_nds_time.mjd;
            reqd_st_offset  = reqd_day_offset / NUM_OF_DAYS;
            reqd_day_offset = reqd_day_offset % NUM_OF_DAYS;
        }

        if (reqd_st_offset > max_4_days)
        {
            EIT_CIRCULAR_ERR_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents", "Wrong Start Date" ));
            status = NOT_OK;
            break;
        }

        status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);
        if (status != OK)
        {
            EIT_CIRCULAR_ERR_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents", "Open Table Failed" ));
            status = NOT_OK;
            break;
        }

        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents",
                "Num serv:%d;Time[%d %d]; Offset[%d %d] CurrTime[%d]",
                grid_resp->num_services, grid_req->start_date_time.mjd,
                grid_req->start_date_time.mutc, reqd_st_offset, reqd_day_offset, curr_nds_time.mutc ));

        for (service_count = 0; service_count < grid_resp->num_services; service_count++)
        {
            /* Start the request for each service with the original requested parameters */
            st_offset = reqd_st_offset;
            day_offset = reqd_day_offset;

            /* reset the other variables */
            serv_sub_table = NULL;

            /* The number of sub-tables to traverse for a service must be equal to the number of subtables we have + 1.
             * This is because we must end at the same sub-table we started from. We have done + 2 below, because our numbering starts from 0 & not 1 */
            num_subtables_to_traverse = max_4_days + 2;

            tid_extensions.table_id_extension_1 = grid_resp->grid_resp_serv[service_count].serv_ref.service_id;
            tid_extensions.table_id_extension_2 = grid_resp->grid_resp_serv[service_count].serv_ref.transport_stream_id;
            tid_extensions.table_id_extension_3 = grid_resp->grid_resp_serv[service_count].serv_ref.original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;
            grid_resp->grid_resp_serv[service_count].no_of_events = 0;

            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents","Serv_ref(%u,%u,%u) num_subtables_to_traverse(%d)",
                    tid_extensions.table_id_extension_1,
                    tid_extensions.table_id_extension_2,
                    tid_extensions.table_id_extension_3,
                    num_subtables_to_traverse));

            /* Quit event searching in subtables when the requested number of events are found or if wWe have traversed
               from subtable 'n' & reached back to same subtable after wraparound */
            while (num_subtables_to_traverse > 0)
            {
                norm_data = NULL;
                inter_data = NULL;
                status = NOT_OK;
                grid_req->start_date_time.mutc = ( grid_req->start_date_time.mutc / DIS_START_TIME_OFFSET );

                EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents",
                        "Accessing ST:%d; Req_Date_Time:[%d %d] service_count(%d)",
                        st_offset, grid_req->start_date_time.mjd,
                        grid_req->start_date_time.mutc, service_count));

                /* Update the circular grid structure */
                circ_grid_req.grid_req = grid_req;
                circ_grid_req.grid_resp = grid_resp;
                circ_grid_req.curr_date_time.mjd = curr_nds_time.mjd;
                circ_grid_req.curr_date_time.mutc = curr_nds_time.mutc / DIS_START_TIME_OFFSET;
                circ_grid_req.service_offset = service_count;
                circ_grid_req.backward_flag = backward_req;

                if ((serv_sub_table = GetEitScSubTable((TABLE *)&table_eit_sc, &tid_extensions, (EIT_SCHED_DAYS)st_offset)) != NULL)
                {
                    access.sub_table = serv_sub_table;
                    prev_subtable_start_date = subtable_start_date; /* Store the previous subtable startdate */
                    subtable_start_date = 0;

                    if ((status = LockEitSubtableData( &access, (void**)&norm_data, &subtable_start_date)) == OK)
                    {
                        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents","Accessing Norm Data. MJD(%d) st_start_date(%d) day_offset(%d)",
                                circ_grid_req.grid_req->start_date_time.mjd,
                                subtable_start_date,
                                day_offset));

                        circ_grid_req.sub_table_start_date = subtable_start_date;

                        /* CQ 1268330 */
                        /* If the subtable start date of normalized event database is less than that of requested MJD,
                         * then modified the day offset based on the subtable start date obtained */
                        if ((circ_grid_req.grid_req->start_date_time.mjd - subtable_start_date) < 4)
                        {
                            day_offset = circ_grid_req.grid_req->start_date_time.mjd - subtable_start_date;
                            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents","Modified day_offset(%d)!!!",day_offset));
                        }

                        (void)ProcessCircularNormRequest(&circ_grid_req, norm_data, day_offset);
                        UnlockEitSubtableData(&access);
                    }
                    else if ((status = LockEitSubtableInterData(&access, (void**)&inter_data, &subtable_start_date)) == OK)
                    {
                        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents","Accessing Inter Data. st_start_date(%d)",subtable_start_date));
                        circ_grid_req.sub_table_start_date = subtable_start_date;
                        (void)ProcessCircularInterRequest(&circ_grid_req, inter_data);
                        UnlockEitSubtableInterData(&access);
                    }
                    else
                    {
                        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents", "Both Inter/Norm unavailable... Status(%x)",status ));
                    }
                }
                else
                {
                    EIT_CIRCULAR_ERR_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents","No Subtable for ST_offset:%d",st_offset));
                }

                if (grid_resp->grid_resp_serv[service_count].no_of_events == grid_resp->no_of_events)
                {
                    status = OK;
                    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents",
                            "Required Number of Events Found. EvtsObtained(%d)", grid_resp->grid_resp_serv[service_count].no_of_events));
                    break;
                }

                /* If req. evts not available in curr subtable, update the st_offset, day_offset and mjd, before switching to next/prev subtable */
                st_offset = FindNextCircularStOffset(st_offset, backward_req);
                if (backward_req == TRUE)
                {
                    FindNextBackwardPossibleDay(prev_subtable_start_date,
                                            reqd_st_offset,
                                            st_offset,
                                            &subtable_start_date,
                                            grid_req);
                }
                else
                {
                    FindNextForwardPossibleDay(prev_subtable_start_date,
                                            reqd_st_offset,
                                            curr_nds_time,
                                            st_offset,
                                            &subtable_start_date,
                                            grid_req);
                }
                EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInBandEvents", "num_subtables_to_traverse(%d) ",num_subtables_to_traverse));
                num_subtables_to_traverse--;
            }
            /*ULive01722016*/
            /*Adding missing use case to remove the duplicated event in the return event list, PSB for an example: */
            /* if only 3 events in the stream,EPG needs 7 events,will return duplicated events to EPG,below code is remove duplicated events.
               why got duplicated events,here is steps:
               1. get 3 events from subtable 0, not enough 7 events,go step 2.
               2. get 0 events from subtable 1, not enough 7 events,go step 3.
               3. get 3 events from subtable 0 again,then return 6 events to EPG including 3 duplicated events.
            */
            service_info = &grid_resp->grid_resp_serv[service_count];
            if(service_info->no_of_events >=2)
            {
               event_id = service_info->p_grid_event[0].event_id;
               for( i = 1 ; i < service_info->no_of_events ; i++)
               {
                    if(event_id == service_info->p_grid_event[i].event_id)
                    {
                        service_info->no_of_events = i;
                        break;
                    }
               }
            }            
        }

        CloseTable(&access);
    } while (FALSE);
    return (status);
}
#endif /* CIRCULAR_GUIDE_SUPPORT */

