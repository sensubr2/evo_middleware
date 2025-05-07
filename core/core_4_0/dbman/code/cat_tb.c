/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: CA Table acquisition control
*  File Name           :  cat_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  CAT is a table which can be different in every
*                         transpor stream. For this reason, it is being
*                         acquired in all the xconnections opened. When
*                         an xconnection is destroyed, all the CAT subtables
*                         acquired from that xconnection are discarded.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:18:22  $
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
#include "apixdbg.h"

/* Intermodule includes */
#include "ca_core.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include  "cat_st.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"

static void ScheduleTableCAT(TABLE *self, XCONNECTION xconnection);
static void XconnectionDestroyedCAT(TABLE *self, XCONNECTION xconnection);
static void NewTransportStreamCAT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteCAT(TABLE *self, SUB_TABLE *sub_table);
static TABLE *CatMatchTableId(USHORT table_id);
static void DisableCATSubTableHandles (SUB_TABLE *sub_table);
extern void AssocSubTableToHandle(SUB_TABLE *sub_table, SUB_TABLE_HANDLE *sub_table_handle, SUB_TABLE_HANDLE *handles[]);

const TABLE_CLASS class_cat =
{
  InitialiseTable,
  ScheduleTableCAT,
  DescheduleTable,
  XconnectionCreated,
  XconnectionDestroyedCAT,
  NewTransportStreamCAT,
  SubTableCompleteCAT, 
  GetFirstSubTable,
  GetTableId,
  GetTimeout,
  GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */  
  CatMatchTableId
};

/* conditional access table object instantiation */

TABLE table_cat =
{
  &class_cat,
  CAT,
  0,
  0,
  NULL,
 (ACQUISITION_CONTROLLER*)&scheduler,
  NULL,
  FALSE
};

/*******************************************************************************
 *
 *  Function Name : DisableCATSubTableHandles
 *  Description   : Frees all the cat subtable handles
 *
 *  Parameters    : SUB_TABLE *sub_table
 *  Changes       : sub_table
 *  Returns       : void
 *
 ******************************************************************************/
static void DisableCATSubTableHandles (SUB_TABLE *sub_table)
{
   UBYTE indx = 0;
    
   for (indx = 0; indx < MAX_NUM_ST_CLBCK_FNS; indx++)
   {
       if (((SUB_TABLE_CAT *)sub_table)->sub_table_handle[indx])
       {
           CAT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableCATSubTableHandles",
                              "Free subtable handles associated with Subtable "));          
           /* Relinquish sub_table handle */
          FREE_HANDLE(((SUB_TABLE_CAT *)sub_table)->sub_table_handle[indx]);

          ((SUB_TABLE_CAT *)sub_table)->sub_table_handle[indx]->sub_table = NULL;
          ((SUB_TABLE_CAT *)sub_table)->sub_table_handle[indx]->FnSTAvailable = NULL;
          ((SUB_TABLE_CAT *)sub_table)->sub_table_handle[indx] = NULL;
       }
   }  
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamCAT
 *  Description   : Deschedule and remove all CAT subtables from the xconnection
 *                  given as parameter and initialise again the acquisition
 *                  with the table_extensions given also as parameter.
 *
 *  Parameters    : TABLE *self
 *                  TRANSPORT_REF *transport_ref
 *                  XCONNECTION xconnection
 *  Changes       : table_cat and scheduler
 *  Returns       : void
 *
 ******************************************************************************/
static void NewTransportStreamCAT(TABLE *self, TRANSPORT_REF *transport_ref, 
                                                                   XCONNECTION xconnection)
{
   SUB_TABLE *sub_table;
   TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
   SUB_TABLE_HANDLE *sub_table_handle;

   CAT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamCAT"," xconnection : %d", xconnection));

    if((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
    {
        DisableCATSubTableHandles (sub_table);
        (*sub_table->class->FreeSections)(sub_table);

        CAT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamCAT", "DescheduleSubTable"));

        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    }
    else
    {
        /* there is no sub_table instance for this X-Connection
        so we must Pop one from the free list stack */
        sub_table = (*free_cat_sub_tables.Pop)(&free_cat_sub_tables);
    }

    if (sub_table != NULL)
    {
        CAT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamCAT", "Subtable not null"));

        (sub_table->class->SetExtensions)(sub_table, &st_extensions);

        /* set X-Connection */
        (sub_table->class->SetXconnection)(sub_table, xconnection);

        if ((sub_table_handle = GetFreeHandle (CA_ProcessCATTable)) != NULL) 
        {
            CAT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamCAT", "calling AssocSubTableToHandle"));
            AssocSubTableToHandle(sub_table, sub_table_handle,  ((SUB_TABLE_CAT *)sub_table)->sub_table_handle);
        }

        AddSubTable(self, sub_table);

        CAT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamCAT", "schedule CAT Table at system priority"));

        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteCAT
 *  Description   : Notify other parts of the core about the arrival (see NewCat)
 *                  and reschedule again the acquisition.
 *
 *  Parameters    : TABLE *self
 *                  SUB_TABLE *sub_table
 *  Changes       : scheduler
 *  Returns       : void
 *
 ******************************************************************************/
static void SubTableCompleteCAT(TABLE *self, SUB_TABLE *sub_table)
{
   /* The parameter self is unused, but it is passed in to maintain
   a common signature for the subTableComplete functions. */

   if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
   {    
      CAT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteCAT", 
                       "xconnection: %d", (*sub_table->class->GetXconnection)(sub_table)));

      SubTableAvailable(((SUB_TABLE_CAT *)sub_table)->sub_table_handle);
   }
   (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
}


/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedCAT
 *  Description   : This function deschedule and free all CAT subtables with
 *                  the xconnection given as parameter.
 *
 *  Parameters    : TABLE *self
 *                         XCONNECTION xconnection
 *
 *  Changes       : Scheduler queues and table_cat
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnectionDestroyedCAT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    SUB_TABLE *next_sub_table;
    TID_EXTENSIONS tid_extensions;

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
            DisableCATSubTableHandles (sub_table);

            /* Clear all sub_table fields related to xconn, version numb, section numb */
            (*sub_table->class->FreeSections)(sub_table);

            /* Clear all sub_table fields related to xconn, version numb, section numb */
            sub_table->status = ST_EMPTY;
            sub_table->section = NULL;
            sub_table->section_count = 0;
            sub_table->xconnection = XCONNECTION_INVALID;
            sub_table->version_number = 0;

            /* push the sub_table back onto the correct table stack */
            (*free_cat_sub_tables.Push)(&free_cat_sub_tables, sub_table);
        }

        sub_table = next_sub_table;
    }
}

/*******************************************************************************
 *
 *  Function Name : ScheduleTableCAT
 *  Description   : Schedule the CAT subtables
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleTableCAT(TABLE *self, XCONNECTION xconnection)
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

/*******************************************************************************
 *
 *  Function Name : CatMatchTableId
 *  Description   : 
 *
 *  Parameters    : table_id
 *
 *  Changes       : none
 *  Returns       : None
 *
 ******************************************************************************/
static TABLE *CatMatchTableId(USHORT table_id)
{
    if(table_id == TID_CAT)
    {
        return((TABLE *)&table_cat);
    }    
    return(NULL);
}



