/*****************************************************************************
*  Copyright (c) 2005  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  SERVICE MODULE SECTION TABLE
*  File Name           :  smt_tb.c
*  Author              :
*  Originated          :  20/09/05
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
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
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "database.h"
#include "ca_core.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "smt_tb.h"
#include "allocwdg.h"

#ifdef AZ_MODULE
#define SMT_TIMEOUT        60

static void NewTransportStream(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void ServiceSubTableComplete(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableServiceSubTable (TABLE *self, USHORT moduleid);
static STATUS DisableServiceSubTable (TABLE *self, USHORT moduleid);
STATUS ProcessSmtSections(USHORT tableidextention, USHORT moduleid);
STATUS InitSmtAccess(USHORT moduleid, DB_ACCESS_CONTROL *access, UBYTE **section);
static void XconnectionCreatedSMT(TABLE *self, XCONNECTION xconnection);
static void XconnectionDestroyedSMT(TABLE *self, XCONNECTION xconnection);

#ifdef AZ_MULTIPLE_BUFFER
BOOLEAN    smt_enabled = FALSE;
#endif /* AZ_MULTIPLE_BUFFER */

const SERVICE_TABLE_CLASS service_class =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreatedSMT,
    XconnectionDestroyedSMT,
    NewTransportStream,
    ServiceSubTableComplete,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
    EnableServiceSubTable,
    DisableServiceSubTable
};

/* service module table object instantiation */

SERVICE_MODULE_TABLE service_module_table =
{
    &service_class,
    SMT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER *)&scheduler,
    NULL,
    FALSE               /* negative filtering */
};


/*******************************************************************************
 *
 *  Function Name : NewTransportStream
 *  Description   : Deschedules acquisition of language module section when transport
 *                    stream changes
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void NewTransportStream(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

    /* Check if the xconnection with new TS is being used to keep this table */
    if (GetCommonXconnectionNumber() == xconnection)
    {
        if(!transport_ref->valid)
        {
            if ((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
            {
                (*sub_table->class->FreeSections)(sub_table);
                (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
                (*free_smt_sub_tables.Push)(&free_smt_sub_tables, sub_table);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ServiceSubTableComplete
 *  Description   : Process Service module table and re-schedules the same table
 *                    if the subtable acquisition not completed
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ServiceSubTableComplete(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
       a common signature for the subTableComplete functions. */

    if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION) &&
         (*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
        ProcessSmtSections(sub_table->table_id_extension_1, sub_table->table_id_extension_2);
    }
    else if (!(*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
        (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
    }
}

/*******************************************************************************
 *
 *  Function Name : EnableServiceSubTable
 *  Description   : Schedules to acquire service module section
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS EnableServiceSubTable (TABLE *self, USHORT moduleid)
{
    TID_EXTENSIONS st_extensions;
    SUB_TABLE    *sub_table;
    STATUS status = SMT_SUB_TABLE_ENABLED;

    st_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
    st_extensions.table_id_extension_2 = SERVICE_MODULE_ID;
    st_extensions.sub_table_id_mask = EXTENSIONS_12;

    if (GetSubTable(self, &st_extensions, GetCommonXconnectionNumber()) == NULL)
    {
        sub_table = (*free_smt_sub_tables.Pop)(&free_smt_sub_tables);
        if(sub_table != NULL)
        {
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
            AddSubTable(self, sub_table);

            /* schedule if no other currently scheduled */
            (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
        }
        else
        {
            status = SMT_MAX_SUB_TABLES_ENABLED;
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DisableServiceSubTable
 *  Description   : Deschedules acquisition of the service module sections
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS DisableServiceSubTable (TABLE *self, USHORT moduleid)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions;
    STATUS status = SMT_SUB_TABLE_DISABLED;

    st_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
    st_extensions.table_id_extension_2 = SERVICE_MODULE_ID;
    st_extensions.sub_table_id_mask = EXTENSIONS_12;

    if ((sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
    {
        (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        (*sub_table->class->FreeSections)(sub_table);
        (*free_smt_sub_tables.Push)(&free_smt_sub_tables, sub_table);
    }
    else
    {
        status = SMT_SUB_TABLE_NOT_ENABLED;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSmtSections
 *  Description   : Processes service module sections
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessSmtSections(USHORT tableidextention, USHORT moduleid)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;

    status = InitSmtAccess(moduleid, &access, &section);
    if (status == OK)
    {
        do
        {
            /*Process service section */
            ADAMProcessServSection (section);

            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : InitSmtAccess
 *  Description   : Locates first section
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS InitSmtAccess(USHORT moduleid, DB_ACCESS_CONTROL *access, UBYTE **section)
{
    STATUS status;
    TID_EXTENSIONS tid_extensions;

    tid_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
    tid_extensions.table_id_extension_2 = SERVICE_MODULE_ID;
    tid_extensions.sub_table_id_mask = EXTENSIONS_12;
    status = OpenTable(access, SMT, SMT_TIMEOUT, XCONNECTION_INVALID);
    if (status == OK)
    {
         status = LocateSubTable(access, &tid_extensions);
         if (status == OK)
         {
              status = LocateFirstSection(access, section);
         }
         if (status != OK)
         {
            CloseTable(access);
         }
    }
    return (status);
}

static void XconnectionCreatedSMT(TABLE *self, XCONNECTION xconnection)
{
#ifdef AZ_MULTIPLE_BUFFER
    if (smt_enabled == TRUE
            && xconnection == GetCommonXconnectionNumber())
    {
        EnableServiceSubTable(self,SERVICE_MODULE_ID);
        smt_enabled =  FALSE;
    }
#endif /* AZ_MULTIPLE_BUFFER */
}

static void XconnectionDestroyedSMT(TABLE *self, XCONNECTION xconnection)
{
#ifdef AZ_MULTIPLE_BUFFER

    XconnectionDestroyed(self, xconnection);

    /* Deschedule and free all the sections with this xconnection */
    if (self->sub_table != NULL)
    {
        smt_enabled = TRUE;
    }
#endif /* AZ_MULTIPLE_BUFFER */

}
#endif /* AZ_MODULE */








