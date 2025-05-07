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
*  Task/Module Name    :  DB Manager: Time and Date Table
*  File Name           :  tdt_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  TABLE initialisation and methods (most of them the
*                         generic ones). TDT is acquired as common table, i.e.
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
#include "apidbm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "xt_t048.h" /* needed for rtc.h */
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "tdt_tb.h"
#include "freelist.h"
#include "dbman.h"


static void NewTransportStreamTDT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteTDT(TABLE *self, SUB_TABLE *sub_table);
static TABLE *TdtMatchTableId(USHORT table_id);
static void ScheduleTableTDT(TABLE *self, XCONNECTION xconnection);
static void BumpUpTDT(TABLE *self);

const TABLE_CLASS_TDT class_tdt =
{
    InitialiseTable,
    ScheduleTableTDT,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamTDT,
    SubTableCompleteTDT,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
	TdtMatchTableId,
	BumpUpTDT
};

/* time and date instantiation */

TABLE_TDT table_tdt =
{
    &class_tdt,
    TDT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL
};


/*******************************************************************************
 *
 *  Function Name : ScheduleTableTDT
 *  Description   : Schedule the TDT subtables.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleTableTDT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TRANSPORT_REF transport_ref;
    BOOLEAN b_thrid_party_tdt_allowed = FALSE;

    /*ULive01724746-STB displays wrong TOT/TDT in all the areas upon tuning to 3rd party FTA services*/
#ifdef CORE_CONFIG_ACQUIRE_TIME_FOR_THIRD_PARTY_SERVICES
        if(GetThirdPartyPurchaseStatus() == TRUE)
        {
            b_thrid_party_tdt_allowed = TRUE;
        }
#endif /* CORE_CONFIG_ACQUIRE_TIME_FOR_THIRD_PARTY_SERVICES */

    (void)CurrentTransportReference(&transport_ref, xconnection);

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if(b_thrid_party_tdt_allowed == FALSE)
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
 *  Function Name : NewTransportStreamTDT
 *  Description   : If xconnection is the one used to acquire the common
 *                  tables and the new TS is in an unknown network, the TDT
 *                  is re-scheduled.
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_tdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void NewTransportStreamTDT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0,0,0,EXTENSIONS_NONE};
    BOOLEAN b_thrid_party_tdt_allowed = FALSE;
/*ULive01724746-STB displays wrong TOT/TDT in all the areas upon tuning to 3rd party FTA services*/
#ifdef CORE_CONFIG_ACQUIRE_TIME_FOR_THIRD_PARTY_SERVICES
    if(GetThirdPartyPurchaseStatus() == TRUE)
    {
        b_thrid_party_tdt_allowed = TRUE;
    }
#endif /* CORE_CONFIG_ACQUIRE_TIME_FOR_THIRD_PARTY_SERVICES */

    if((b_thrid_party_tdt_allowed == FALSE) &&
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
        sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
        if(sub_table == NULL)
        {
            if((sub_table = (*free_tdt_sub_tables.Pop)(&free_tdt_sub_tables)) != NULL)
            {
                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                AddSubTable(self, sub_table);
            }
        }

        if((!transport_ref->valid) && (sub_table != NULL))
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteTDT
 *  Description   : If new version, notifies other modules afected and
 *                  re-schedule the table.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_tdt
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteTDT(TABLE *self, SUB_TABLE *sub_table)
{
  /* The parameter self is unused, but it is passed in to maintain
     a common signature for the subTableComplete functions. */


    if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
		/* Notify other tasks affected */
		NewTdt();
    }

    /* ULive00783802-TDT needs to be acquired with normal priority if subtable status is complete
    In SubtableCompleteTDT(), FreeSections is called after NewTDT, the flag for ST_COMPLETE is reset,
    due to which CORE will schedule again for acquisition with system priority, and reacquire the same
    TDT again immediately. Because of this NewTDT notification is being made very often.
    */
    if(!((*sub_table->class->Status)(sub_table, ST_COMPLETE)))
    {
        (*sub_table->class->FreeSections)(sub_table);
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
    }
    else
    {
        (*sub_table->class->FreeSections)(sub_table);
    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
    }
}

/*******************************************************************************
 *
 *  Function Name : TdtMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *TdtMatchTableId(USHORT table_id)
{
    if(table_id == TID_TDT)
    {
        return((TABLE *)&table_tdt);
    }

    return(NULL);
}


/*******************************************************************************
 *
 *  Function Name : BumpUpTDT
 *  Description   :  This function Bumps Up TDT Priorities
 *  Parameters    : TDT TABLE
 *
 *
 *  Changes       : TDT Subtables' priority
 *  Returns       : None
 *
 ******************************************************************************/
static void BumpUpTDT(TABLE *self)
{
    SUB_TABLE   *sub_table;

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        (*sub_table->class->SetPriority)(sub_table, SYSTEM_PRIORITY);
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

