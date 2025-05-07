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
#include "hdievent.h"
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
#include "emt_tb.h"
#include "allocwdg.h"

#ifdef AZ_MODULE
#define EMT_TIMEOUT        60

static UBYTE module_id_index = 0;

static void NewTransportStream(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void EventSubTableComplete(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableEventSubTable (TABLE *self,USHORT moduleid);
static STATUS DisableEventSubTable (TABLE *self,USHORT moduleid);
STATUS InitEmtAccess(USHORT moduleid, DB_ACCESS_CONTROL *access, UBYTE **section);
STATUS ProcessEmtSections(USHORT tableidextention, USHORT moduleid);
/*CQ 897288*/
extern USHORT ADAMGetEmtModuleId(UBYTE moduleIndex);
extern UBYTE ADAMGetNumberOfEmtModuleIds(void);
extern STATUS ADAMProcessEventSection (UBYTE *section);
const EVENT_TABLE_CLASS event_class =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStream,
    EventSubTableComplete,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
    EnableEventSubTable,
    DisableEventSubTable
};

/* service module table object instantiation */

EVENT_MODULE_TABLE event_module_table =
{
    &event_class,
    EMT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER *)&scheduler,
    NULL,
    FALSE           /* negative filtering */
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
            sub_table = self->sub_table;
            while (sub_table != NULL)
            {
                if ((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
                {
                    (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
                    (*sub_table->class->FreeSections)(sub_table);
                    (*free_emt_sub_tables.Push)(&free_emt_sub_tables, sub_table);

                    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : EventSubTableComplete
 *  Description   : Process Event module table and re-schedules the same table
 *                    if the subtable acquisition not completed
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void EventSubTableComplete(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
       a common signature for the subTableComplete functions. */

    TID_EXTENSIONS st_extensions;
    SUB_TABLE *cur_sub_table;
    USHORT moduleId = 0xFFFF;

    if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION) &&
         (*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
        moduleId = ADAMGetEmtModuleId(module_id_index);
        if(sub_table->table_id_extension_2 == moduleId)
        {
            while(module_id_index < ADAMGetNumberOfEmtModuleIds())
            {
                moduleId = ADAMGetEmtModuleId(module_id_index);
                if(ProcessEmtSections(sub_table->table_id_extension_1, moduleId) == OK)
                {
                    st_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
                    st_extensions.table_id_extension_2 = moduleId;
                    st_extensions.sub_table_id_mask = EXTENSIONS_12;

                    if ((cur_sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
                    {
                        (*self->acquisition_control->class->DescheduleSubTable)(cur_sub_table);
                        (*cur_sub_table->class->FreeSections)(cur_sub_table);
                        (*free_emt_sub_tables.Push)(&free_emt_sub_tables, cur_sub_table);
                    }
                    module_id_index++;
                }
                else
                {
                    break;
                }
            }
        }
    }
    else if (!(*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
        (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);

    }
}

/*******************************************************************************
 *
 *  Function Name : EnableEventSubTable
 *  Description   : Schedules to acquire event module section of a particular
 *                    moduleid
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS EnableEventSubTable (TABLE *self,USHORT moduleid)
{
    TID_EXTENSIONS st_extensions;
    SUB_TABLE    *sub_table;
    STATUS status = EMT_SUB_TABLE_ENABLED;
    UBYTE count = 0;

    for(count=0;count<ADAMGetNumberOfEmtModuleIds();count++)
    {
        st_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
        st_extensions.table_id_extension_2 = ADAMGetEmtModuleId(count);
        st_extensions.sub_table_id_mask = EXTENSIONS_12;

        if(st_extensions.table_id_extension_2 != 0xFFFF)
        {
            if (GetSubTable(self, &st_extensions, GetCommonXconnectionNumber()) == NULL)
            {
                sub_table = (*free_emt_sub_tables.Pop)(&free_emt_sub_tables);
                if(sub_table != NULL)
                {
                    (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                    AddSubTable(self, sub_table);

                    /* schedule if no other currently scheduled */
                    (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
                }
                else
                {
                    status = EMT_MAX_SUB_TABLES_ENABLED;
                    break;
                }
            }
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DisableEventSubTable
 *  Description   : Deschedules acquisition of the event module sections
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS DisableEventSubTable (TABLE *self,USHORT moduleid)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions;
    STATUS status = EMT_SUB_TABLE_NOT_ENABLED;
    UBYTE count;

    module_id_index = 0;

    for(count=0;count<ADAMGetNumberOfEmtModuleIds();count++)
    {
        st_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
        st_extensions.table_id_extension_2 = ADAMGetEmtModuleId(count);
        st_extensions.sub_table_id_mask = EXTENSIONS_12;
        if ((sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
        {
            (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
            (*sub_table->class->FreeSections)(sub_table);
            (*free_emt_sub_tables.Push)(&free_emt_sub_tables, sub_table);
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessEmtSections
 *  Description   : Processes event module sections
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessEmtSections(USHORT tableidextention, USHORT moduleid)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status = OK;
    STATUS module_Available_status = NOT_OK;

    module_Available_status = InitEmtAccess(moduleid, &access, &section);
    if (module_Available_status == OK)
    {
        do
        {
            /*Process event module section */
            ADAMProcessEventSection(section);

            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }
    return (module_Available_status);
}

/*******************************************************************************
 *
 *  Function Name : InitEmtAccess
 *  Description   : Locates first section
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS InitEmtAccess(USHORT moduleid, DB_ACCESS_CONTROL *access, UBYTE **section)
{
    STATUS status;
    TID_EXTENSIONS tid_extensions;

    tid_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
    tid_extensions.table_id_extension_2 = moduleid;
    tid_extensions.sub_table_id_mask = EXTENSIONS_12;
    status = OpenTable(access, EMT, EMT_TIMEOUT, XCONNECTION_INVALID);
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
#endif /* AZ_MODULE */








