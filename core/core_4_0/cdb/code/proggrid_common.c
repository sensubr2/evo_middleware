/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           :
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/
/*lint -e607*/

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "assert.h"
#include "system_common.h"

/* HDI Includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apicdb.h"
#include "apixdbg.h"
#include "apidbm.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "bfs.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "rtc.h"
#include "crtimes.h"
#include "cdb.h"
#include "dbengine_api.h"

#if defined (ENABLE_EMD_SUPPORT)
#include "sqlite3.h"
#endif /* ENABLE_EMD_SUPPORT */

/* Intramodule includes */
#include "cdbconfig.h"
#include "dbconfig.h"
#include "cdbevent.h"
#include "cdbcomn.h"
#include "proggrid.h"
#include "cmi_cmm.h"
#include "crcommon.h"
#include "enqutils.h"

/*lint +e607*/

/*Keep count of number of tables in each database*/
int f_num_of_tables[CDB_EI_MAX_NUMBER_OF_DAYS] = {0};

CDB_CONFIG   f_cdb_pg_config;

DBENGINE_API_DbContext* f_cdb_pg_handle[CDB_EI_MAX_NUMBER_OF_DAYS];

DBENGINE_API_Stmt *f_pg_insert_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
DBENGINE_API_Stmt *f_pg_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
DBENGINE_API_Stmt *f_pg_delete_stcrossover_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];

/*******************************************************************************
 *
 *    Function Name : CDB_PG_GenerateRowId
 *    Description   : Utility function to change ROWID. Note that entries to sqlite
                    : database gets ordered based on ROWIDs automatically. Hence there
                    : are two implementations of generation of ROWIDs.
                    : 1) In case of single memory, in order for API to execute in
                    : less time, insertion should be based on service so that all events
                    : belonging to a service appears continuously.
                    : 2) In case of CMM + CDB, cdb will be used only for search feature.
                    : ROWIDs should be based on time so that expensive ORDER_BY clause
                    : used for sorting is avoided.
 *
 *  Parameters    : service_ref_index   serv index of service as stored in CDB service list
                    etime               end time of the event
                    eday                day to which the event corresponds
                    key                 to store the generated key
 *  Changes       : key                 generated key
 *  Returns       : STATUS
 *
 ******************************************************************************/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
/*****************************************************************************
        |                      |          |
        |1 1 1 1 1 1 1 1 1 1 1 | 1 1 1 1  | 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1
        |                      |          |
            11 bits               4 bits        17 bits
            service Ref Index     event day     end time.

 To Shift    (32-11)=21bits    (32-15)=17  (32-32)=0

 ARRANGEMENT: BASED ON SERVICE
 ******************************************************************************/
void CDB_PG_GenerateRowId(UBYTE storage_bit, USHORT service_ref_index, ULONG etime,
                        USHORT day_offset, int64_t *key)
{
    /*No check for the storage bit at this place; taken care at the caller side */
    *key = (int64_t)(((int64_t)service_ref_index << CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK)
                | (int64_t)((storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK)
                | (int64_t)((day_offset << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK)
                | (int64_t)((etime << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK);
}
#else
/*****************************************************************************
        |                     |          |
     1  | 1 1 1 1 1 1 1 1 1 1 | 1 1 1 1  | 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1
        |                     |          |
 Signed        10 bits           4 bits        17 bits
  Bit       service Ref Index     event day          end time.

 To Shift    (32-11)=21bits    (32-15)=17  (32-32)=0

 ARRANGEMENT: BASED ON SERVICE
 ******************************************************************************/
void CDB_PG_GenerateRowId(UBYTE storage_bit, USHORT service_ref_index, ULONG etime,
                        USHORT day_offset, int *key)
{
    /*No check for the storage bit at this place; taken care at the caller side */
    *key = (int)(((service_ref_index << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK)
                | ((storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK)
                | ((day_offset << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK)
                | ((etime << CDB_PG_END_TIME_SHIFT)& CDB_PG_TIME_MASK)) ;
}
#endif
/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetDBDay
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
 USHORT CDB_PG_GetDBDay(UBYTE event_day, USHORT subtable_start_date, CDB_EVENT_TABLE_DATA *data,
                            USHORT* db_id)
{
    /*IMPORTANT! This is the algorithm to compute the database in which event should be stored. Please refer to CDB event storage
    low level design document for details. Please donot make any changes to this.*/
    USHORT event_day_date;
    USHORT  db_index;
    USHORT  day_offset;
    USHORT subtable_indx = 0;

    /*The actual database in which this event should go.*/
    /* this ranges from 0-6*/
    db_index = event_day;

    /*to make sure we never exceed the limit*/
    if (db_index >= f_cdb_pg_config.days_of_ei_to_store)
    {
        db_index = f_cdb_pg_config.days_of_ei_to_store - 1;
    }

    subtable_indx = db_index/4;

    /*As per the subtable start date, what should be the actual start date of event */
    /*NOTE! Subtable_indx will always be in limited range; can go to thr maximum value of 63 so can safely perform typecast
    to USHORT*/
    event_day_date = subtable_start_date + event_day - (USHORT)(4*(subtable_indx));

    /*Crossover event*/
    if ((data->start_time + data->duration) > END_OF_DAY)
    {
        day_offset = (USHORT)((data->start_time + data->duration) / END_OF_DAY);

        db_index += (USHORT)data->start_day + day_offset - event_day_date ;

        /*To make sure limit is never exceeeded*/
        if (db_index >= f_cdb_pg_config.days_of_ei_to_store)
        {
            db_index = f_cdb_pg_config.days_of_ei_to_store - 1;
        }

        /*Subtable crossover event condition*/
        if(db_index >= (USHORT)((subtable_indx+1)*4))
        {
            /*always store in the first database of next subtable*/
            /* this is to amke sure events are always sorted.*/
            db_index = (USHORT)((subtable_indx+1)*4);

            /* this is subtable crossover event*/
            *db_id = STCO_EVENT_DBID;
        }
        else
        {
            *db_id = (USHORT)data->start_day + day_offset + 2 - subtable_start_date ;
            if(*db_id > LDCO_EVENT_DBID)
            {
                *db_id = LDCO_EVENT_DBID;
            }
        }
    }
    else
    {
        if(data->start_day > event_day_date)
        {
            db_index = db_index + (USHORT)data->start_day - event_day_date;
        }

        /*To make sure limit is never exceeeded*/
        if (db_index >= f_cdb_pg_config.days_of_ei_to_store)
        {
            db_index = f_cdb_pg_config.days_of_ei_to_store - 1;
        }

        /*Subtable crossover event condition*/
        if(db_index >= (subtable_indx+1)*4)
        {
            /* this is subtable crossover event*/
            *db_id = STCO_EVENT_DBID;
        }
        else
        {
            *db_id = 2 + (USHORT)data->start_day - subtable_start_date;
        }
    }
    return db_index;
}

#ifndef ENABLE_EMD_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CDB_PG_DiscardSubtableEvents
 *  Description   : To store the event into program grid db on the given day
 *
 *  Parameters    : event_day       day the event belongs to
 *                  data            event data to store
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_PG_DiscardSubtableEvents( DBENGINE_API_Stmt* pg_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES],
                                     USHORT start_day,
                                     USHORT end_day, USHORT serv_index, UBYTE storage_bit)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int  ret_status = OK;
    USHORT tbl_indx = 0;
    USHORT day_index = 0;
    for (day_index = start_day;
        ((day_index <= end_day) && (day_index < f_cdb_pg_config.days_of_ei_to_store));
        day_index++)
    {
        for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
        {
            if (pg_delete_stmt[day_index][tbl_indx] != NULL)
            {
                status = DBENGINE_API_Reset(pg_delete_stmt[day_index][tbl_indx]);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DiscardSubtableEvents", "DBENGINE_API_Reset [%u] Failed with 0x%x", day_index, status));
                }

#ifdef CDB_EXTENDED_SERVICES_SUPPORT
                status = DBENGINE_API_BindInt64(pg_delete_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int64_t)serv_index << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK);
#else
                status = DBENGINE_API_BindInt(pg_delete_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int)serv_index << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
#endif
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DiscardSubtableEvents", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                }

#ifdef CDB_EXTENDED_SERVICES_SUPPORT
                status = DBENGINE_API_BindInt64(pg_delete_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int64_t)(serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK);
#else
                status = DBENGINE_API_BindInt(pg_delete_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int)(serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
#endif
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DiscardSubtableEvents", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                }

                status = DBENGINE_API_BindInt(pg_delete_stmt[day_index][tbl_indx], THIRD_ELEMENT, (((int)storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK) );
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DiscardSubtableEvents", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                }

                status = DBENGINE_API_BindInt(pg_delete_stmt[day_index][tbl_indx], FOURTH_ELEMENT, ((1 << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK));
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DiscardSubtableEvents", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                }

                status = DBENGINE_API_BindInt(pg_delete_stmt[day_index][tbl_indx], FIFTH_ELEMENT, ((LDCO_EVENT_DBID << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK));
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DiscardSubtableEvents", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                }

                status = DBENGINE_API_Step(pg_delete_stmt[day_index][tbl_indx]);
                if (status != DBENGINE_API_STATUS_DONE)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DiscardSubtableEvents", "DBENGINE_API_Step [%u] Failed with 0x%x", day_index, status));
                    status = DBENGINE_API_Reset(pg_delete_stmt[day_index][tbl_indx]);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DiscardSubtableEvents", "DBENGINE_API_Reset [%u] Failed with 0x%x", day_index, status));
                    }

                    ret_status  = (int)E_CDB_INTERNAL_ERROR;
                    break;
                }
                else
                {
                    ret_status = (int)OK;
                }
            }
        }
    }
    return (STATUS)ret_status;
}
#endif /* ENABLE_EMD_SUPPORT */

