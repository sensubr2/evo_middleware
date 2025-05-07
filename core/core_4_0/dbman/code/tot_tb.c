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
*  Task/Module Name    :  DB Manager: Time Offset Table
*  File Name           :  tot_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  TABLE initialisation and methods (most of them the
*                         generic ones). TOT is acquired as common table, i.e.
*                         only in one xconnection because it is the same in
*                         all the network.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:00:58  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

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
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apidbm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "xt_t048.h" /* needed for rtc.h */
#include "rtc.h"
#include "tdt_nq.h"
#include "ca_core.h"
#include "database.h"
#include "dbm_if.h"


/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "tot_tb.h"
#include "freelist.h"
#include "dbman.h"

#ifdef TIME_DATE_FROM_TOT
/* Number of system ticks delay to reject multiple TOTs . */
#define MINIMUM_TOT_UPDATE_THRESHOLD_PERIOD     100
#endif

static void NewTransportStreamTOT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteTOT(TABLE *self, SUB_TABLE *sub_table);
static void EnableTimeOffsetTable(TABLE *self, COUNTRY_CODE country, UBYTE regoin);
static TABLE *TotMatchTableId(USHORT table_id);
static void ScheduleTableTOT(TABLE *self, XCONNECTION xconnection);
static void BumpUpTOT(TABLE *self);
#ifdef TIME_DATE_FROM_TOT
void GetAndSetTimeDateFromTOT(void);
#endif
const TABLE_CLASS_TOT class_tot =
{
    InitialiseTable,
    ScheduleTableTOT,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamTOT,
    SubTableCompleteTOT,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
TotMatchTableId,
    EnableTimeOffsetTable,
    BumpUpTOT
};

/* time offset instantiation */
TABLE_TOT table_tot =
{
    &class_tot,
    TOT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER *)&scheduler,
    NULL,
    FALSE,              /* negative filtering */
    {{0,0,0}},
    0
};


/*******************************************************************************
 *
 *  Function Name : ScheduleTableTOT
 *  Description   : Schedule the TDT subtables.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleTableTOT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TRANSPORT_REF transport_ref;
    BOOLEAN b_thrid_party_tot_allowed = FALSE;

    /*ULive01724746-STB displays wrong TOT/TDT in all the areas upon tuning to 3rd party FTA services*/
#ifdef CORE_CONFIG_ACQUIRE_TIME_FOR_THIRD_PARTY_SERVICES
    if(GetThirdPartyPurchaseStatus() == TRUE)
    {
        b_thrid_party_tot_allowed = TRUE;
    }
#endif /* CORE_CONFIG_ACQUIRE_TIME_FOR_THIRD_PARTY_SERVICES */

    (void)CurrentTransportReference(&transport_ref, xconnection);

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if(b_thrid_party_tot_allowed == FALSE)
        {
            if(ActionStopSIAcquire(self,&transport_ref) != OK)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            }
            else
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            }
        }

        if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}


/*******************************************************************************
 *
 *  Function Name : NewTransportStreamTOT
 *  Description   : If xconnection used to keep TOT updated and uknown network
 *                  and TOT already being acquired; re-schedule acquisition.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_tot, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void NewTransportStreamTOT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    BOOLEAN b_thrid_party_tot_allowed = FALSE;

/*ULive01724746-STB displays wrong TOT/TDT in all the areas upon tuning to 3rd party FTA services*/
#ifdef CORE_CONFIG_ACQUIRE_TIME_FOR_THIRD_PARTY_SERVICES
    if(GetThirdPartyPurchaseStatus() == TRUE)
    {
        b_thrid_party_tot_allowed = TRUE;
    }
#endif /* CORE_CONFIG_ACQUIRE_TIME_FOR_THIRD_PARTY_SERVICES */

    if((b_thrid_party_tot_allowed == FALSE) &&
       (GetCommonXconnectionNumber() == xconnection) && 
       (self->sub_table != NULL))
    {
        if(ActionStopSIAcquire(self,transport_ref) != OK)
        {
            SET_STATUS(self->sub_table->status, ST_NO_SI_ACQUIRE);
            return;
        }
        else
        {
            RESET_STATUS(self->sub_table->status, ST_NO_SI_ACQUIRE);
        }
    }

    /* Check if the xconnection with new TS is being used to keep this table */
    if (GetCommonXconnectionNumber() == xconnection)
    {
        if(!transport_ref->valid) /* unknown network */
        {
            sub_table = (*self->class->GetFirstSubTable)(self, xconnection);

            if(sub_table != NULL)
            {
                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteTOT
 *  Description   : If new version, extract offset of country selected by
 *                  the application and update RTC task. Re-schedule the
 *                  acquisition.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_tot, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteTOT(TABLE *self, SUB_TABLE *sub_table)
{
    TIME_OFFSET seconds_offset;
    NDS_TIME nds_time;
    LONG seconds;

    if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
#ifdef TIME_DATE_FROM_TOT
        GetAndSetTimeDateFromTOT();
#endif
        if (GetTimeOffset((((TABLE_TOT *)self)->country),
                          (((TABLE_TOT *)self)->region),
                          &seconds_offset) == OK)
        {
          SetNewRtcOffset(&seconds_offset);
          GetUtcNdsCurrentTime(&nds_time);
          GetOffset(&nds_time, &seconds);
          NewTot(((TABLE_TOT *)self)->country,
                 ((TABLE_TOT *)self)->region,
                   seconds);

        }
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
        else
        {
            if (ExtractNetworkIdFromNitTable() == 1)
            {
                  NewTot(((TABLE_TOT *)(void *)self)->country,
                         ((TABLE_TOT *)(void *)self)->region,
                           0);
            }
        }
#endif
    }
    (*sub_table->class->FreeSections)(sub_table);
#ifndef TATASKY_DISASTER_RECOVERY_HANDLING
    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
#else
    if(!((*sub_table->class->Status)(sub_table, ST_COMPLETE)))
    {
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
    }
    else
    {
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
    }
#endif
}


/*******************************************************************************
 *
 *  Function Name : EnableTimeOffsetTable
 *  Description   : Called to configure the country and region whose offset
 *                  should be used to keep calculate the RTC.
 *
 *  Parameters    : TABLE *self, COUNTRY_CODE country, UBYTE region
 *  Changes       : table_tot, scheduler
 *  Returns       : none
 *
 ******************************************************************************/
static void EnableTimeOffsetTable(TABLE *self, COUNTRY_CODE country, UBYTE region)
{
    SUB_TABLE *sub_table;

    if((sub_table = (*self->class->GetFirstSubTable)
    (self, GetCommonXconnectionNumber())) == NULL)
    {
      if((sub_table = (*free_tot_sub_tables.Pop)(&free_tot_sub_tables)) != NULL)
      {
        AddSubTable(self, sub_table);
      }
    }
    else
    {
      /* deschedule the sub_table and reset its fields */
      (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
      SET_STATUS(sub_table->status, ST_EMPTY);
      RESET_STATUS(sub_table->status, ST_NEW_VERSION);
      RESET_STATUS(sub_table->status, ST_COMPLETE);
    }

    ((TABLE_TOT *)self)->country = country;
    ((TABLE_TOT *)self)->region = region;
    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
}

/*******************************************************************************
 *
 *  Function Name : TotMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *TotMatchTableId(USHORT table_id)
{
    if(table_id == TID_TOT)
    {
        return((TABLE *)&table_tot);
    }

    return(NULL);
}

/*******************************************************************************
*
*  Function Name    :   GetCountryAndRegionId
*  Description      :   Get the country and region ID
*  Parameters       :   country, region
*  Returns          :   None
*
******************************************************************************/

STATUS GetCountryAndRegionId(UBYTE *region, UBYTE* country)
{
    DB_ACCESS_CONTROL access;
    STATUS status = ERROR;
    if ((region == NULL) || (country == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else if(OpenTable(&access, TOT, 0, XCONNECTION_INVALID) == OK)
    {
        memcpy (country,((TABLE_TOT *)access.table)->country.country, sizeof(COUNTRY_CODE));
        *region = ((TABLE_TOT *)access.table)->region;
        CloseTable(&access);
        status = OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : BumpUpTOT
 *  Description   :  This function Bumps Up TOT Priorities
 *  Parameters    : TOT TABLE
 *
 *
 *  Changes       : TOT Subtables' priority
 *  Returns       : None
 *
 ******************************************************************************/
static void BumpUpTOT(TABLE *self)
{
    SUB_TABLE   *sub_table;

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        (*sub_table->class->SetPriority)(sub_table, SYSTEM_PRIORITY);
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

#ifdef TIME_DATE_FROM_TOT
void GetAndSetTimeDateFromTOT()
{
	{
    ULONG                   current_time;
    ULONG                   sys_ticks;
    USHORT                  date;
    NDS_TIME                nds_time;
    PL_NEW_TDT_SUB_TABLE    new_tdt;
    static ULONG            tot_time = 0;
    static ULONG            tot_ticks = 0;
    STATUS status = OK;
#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
    status = GetSavedTimeForEITCanning(&current_time, &date);
    if(status != OK)
#endif
   {
    status = GetTimeDatefromTOT(&current_time, &date);
   }
    if(status == OK)
    {

        /* To ignore frequent updates within threshold time */
        sys_ticks = OSTimeGet();

        if( (current_time != tot_time) || ((sys_ticks - tot_ticks) > MINIMUM_TOT_UPDATE_THRESHOLD_PERIOD) )
        {

            SetNewRTCTime(date, current_time, RTC_SOURCE_TDT);
            tot_time  = current_time;
            tot_ticks = sys_ticks;
        }
        NewTdtFromTot(current_time,
                      date);
    }
    }
}

#endif