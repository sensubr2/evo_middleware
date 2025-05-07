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
*  Task/Module Name    :  DBManager: Code Download Table acquisition
*  File Name           :  cdt_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Table methods of CDT table.
*                         CDT is acquired only in one xconnection, normally
*                         in live-viewing or in live-pause. The application
*                         is responsible to disable the acquisition.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:50:22  $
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
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"

/* Intermodule includes */
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "ca_core.h"
#include "database.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "cdt_tb.h"
#include "cdt_st.h"
#include "allocwdg.h"
#include "freelist.h"


static void NewTransportStreamCDT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteCDT(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableServiceCDT(TABLE *self, USHORT code_id, USHORT pid, UBYTE section_number, USHORT time_period, UBYTE priority);
static STATUS DisableServiceCDT(TABLE *self, USHORT code_id);
static TABLE *CdtMatchTableId(USHORT table_id);

const TABLE_CLASS_CDT class_cdt =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamCDT,
    SubTableCompleteCDT,
    GetFirstSubTable,
    GetTableId,
    NULL,                   /* timeout defined in sub-table */
    NULL,                   /* pid defined in sub-table */
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    CdtMatchTableId,
    EnableServiceCDT,
    DisableServiceCDT
};

/* code download table object instantiation */

TABLE_CDT table_cdt =
{
  &class_cdt,
  CDT,
  0,
  0,
  NULL,
  (ACQUISITION_CONTROLLER*)&scheduler,
  NULL,
  FALSE           /* negative filtering */
};


/*******************************************************************************
 *
 *  Function Name : NewTransportStreamCDT
 *  Description   : If the xconnection given is the one used to acquire the CDT
 *                    and the network is unknown. CDT is re-scheduled.
 *
 *  Parameters    : TABLE *self
 *                    TRANSPORT_REF *transport_ref
 *                    XCONNECTION xconnection
 *  Changes       : table_cdt and scheduler
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamCDT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SCH_PRIORITY priority;
    SUB_TABLE *sub_table;

    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
        if((GetCommonXconnectionNumber() == xconnection) && (self->sub_table != NULL))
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
                if((sub_table = (*self->class->GetFirstSubTable)(self, xconnection)) != NULL)
                {
                    priority = (*sub_table->class->GetPriority)(sub_table);
                    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, priority);
                }
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteCDT
 *  Description   : Notify download module of the arrival of this CDT subtable.
 *
 *  Parameters    : TABLE *self
 *                    SUB_TABLE *sub_table
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteCDT(TABLE *self, SUB_TABLE *sub_table)
{
  /* The parameter self is unused, but it is passed in to maintain
     a common signature for the subTableComplete functions. */

  TID_EXTENSIONS cdt_extensions;
  ACQUISITION_PARAMETERS acq_params;
  USHORT timeout;

  if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
  {
    /* notify download */
    (*sub_table->class->GetExtensions)(sub_table, &cdt_extensions);
    (*sub_table->class->AcquisitionParams)(sub_table, &acq_params, &timeout);
    CodeDldSectionStatus(cdt_extensions.table_id_extension_1,
                acq_params.params.acq_params.first_section_number,
                         ST_NEW_VERSION);
  }
  else if ((*sub_table->class->Status)(sub_table, ST_EMPTY))
  {
    /* notify download */
    (*sub_table->class->GetExtensions)(sub_table, &cdt_extensions);
        (*sub_table->class->AcquisitionParams)(sub_table, &acq_params, &timeout);
    CodeDldSectionStatus(cdt_extensions.table_id_extension_1,
                acq_params.params.acq_params.first_section_number,
                         ST_EMPTY);
  }
  (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
}


/*******************************************************************************
 *
 *  Function Name : EnableServiceCDT
 *  Description   : Request the acquisition of the CDT with the parameters
 *                    given (pid, section_number, etc).
 *
 *  Parameters    :    TABLE *self,
 *                    USHORT code_id,
 *                    USHORT pid,
 *                    UBYTE section_number,
 *                    USHORT time_period,
 *                    UBYTE priority
 *  Changes       :    table_cdt and scheduler
 *  Returns       :    STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceCDT(TABLE *self,
                               USHORT code_id,
                               USHORT pid,
                               UBYTE section_number,
                               USHORT time_period,
                               UBYTE priority)
{
  TID_EXTENSIONS st_extensions = {0,0,0,EXTENSIONS_NONE};
  USHORT timeout;
  STATUS status = CDT_SECTION_ENABLED;
  SUB_TABLE *sub_table;

  if((*self->class->GetFirstSubTable)(self, GetCommonXconnectionNumber()) == NULL)
  {
    st_extensions.table_id_extension_1 = code_id;
    st_extensions.sub_table_id_mask = EXTENSIONS_1;

    if((sub_table = (*free_cdt_sub_tables.Pop)(&free_cdt_sub_tables)) != NULL)
    {
      (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

      timeout = time_period * AWD_ONE_SECOND;
      /* CDT Specific */
      (((SUB_TABLE_CDT *)sub_table)->class->SetAcquisitionParams)(sub_table, pid, timeout, section_number);

      AddSubTable(self, sub_table);
      (void)(*self->acquisition_control->class->ScheduleSubTable)(self->sub_table, priority);
    }
  }
  else
  {
    status = CDT_MAX_SECTIONS_ENABLED;
  }
  return (status);
}


/*******************************************************************************
 *
 *  Function Name : DisableServiceCDT
 *  Description   :    Disable the acquisition of the CDT with table_id given.
 *
 *  Parameters    :    TABLE *self
 *                    USHORT code_id
 *  Changes       : table_cdt and scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceCDT(TABLE *self, USHORT code_id)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;
  STATUS status = CDT_SECTION_DISABLED;

  st_extensions.table_id_extension_1 = code_id;
  st_extensions.sub_table_id_mask = EXTENSIONS_1;

  if((sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
  {
    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    (*sub_table->class->FreeSections)(sub_table);
  }
  else
  {
    status = CDT_SECTION_NOT_ENABLED;
  }
  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CdtTotMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *CdtMatchTableId(USHORT table_id)
{
    if(table_id == TID_CDT)
        return((TABLE *)&table_cdt);

    return(NULL);
}

