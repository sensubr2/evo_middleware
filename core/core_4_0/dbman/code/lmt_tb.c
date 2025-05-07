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
*  Task/Module Name    :  LANGUAGE MODULE SECTION TABLE
*  File Name           :  lang_tb.c
*  Author              :
*  Originated          :  19/09/05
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
#include "lmt_tb.h"
#include "allocwdg.h"

#ifdef AZ_MODULE
#define LMT_TIMEOUT           (60)
#define MOST_SIGNIFICANT_BIT_SET   (0x8000)

static USHORT usCurrentLanguage;

static void NewTransportStream(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void LanguageSubTableComplete(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableLanguageSubTable (TABLE *self,USHORT language);
static STATUS DisableLanguageSubTable (TABLE *self, USHORT language);
STATUS ProcessLmtSections(USHORT language, USHORT moduleid);
STATUS InitLmtAccess(USHORT language, DB_ACCESS_CONTROL *access, UBYTE **section);

extern STATUS DisableAzTable(USHORT identity,TABLE_TYPE table);
extern void ADAMFlushAllAZData (void);
extern STATUS EVECanUpdateAZDataStructures (void);
extern void ADAMFlushLetterAndEventAZData (void);
extern STATUS ADAMProcessLangSection (UBYTE *section);







const LANGUAGE_TABLE_CLASS lang_class =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStream,
    LanguageSubTableComplete,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
    EnableLanguageSubTable,
    DisableLanguageSubTable
};

/* language module table object instantiation */

LANG_MODULE_TABLE language_module_table =
{
    &lang_class,
    LMT,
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
 *  Description   : Schedules acquisition of language module section when transport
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
            /* Flush all data */
            ADAMFlushAllAZData ();

            st_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
            st_extensions.table_id_extension_2 = LANGUAGE_MODULE_ID;
            st_extensions.table_id_extension_3 = usCurrentLanguage;
            st_extensions.sub_table_id_mask = EXTENSIONS_123;

            if ((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
            {
                (*sub_table->class->FreeSections)(sub_table);
                AddSubTable(self, sub_table);
                (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : LanguageSubTableComplete
 *  Description   : Process language module table and re-schedules the same table
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void LanguageSubTableComplete(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
       a common signature for the subTableComplete functions. */

    if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION) &&
         (*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
        ProcessLmtSections(sub_table->table_id_extension_3, sub_table->table_id_extension_2);
    }

    if ((*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
        (*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
    }
    else
    {
        (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
    }
}

/*******************************************************************************
 *
 *  Function Name : EnableLanguageSubTable
 *  Description   : Schedules to acquire language module section of the currently
 *                    set language
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS EnableLanguageSubTable (TABLE *self,USHORT language)
{
    TID_EXTENSIONS st_extensions;
    SUB_TABLE    *sub_table;
    STATUS status = LMT_SUB_TABLE_ENABLED;

    usCurrentLanguage = language | MOST_SIGNIFICANT_BIT_SET;

    st_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
    st_extensions.table_id_extension_2 = LANGUAGE_MODULE_ID;
       st_extensions.table_id_extension_3 = usCurrentLanguage;
    st_extensions.sub_table_id_mask = EXTENSIONS_123;

    if (GetSubTable(self, &st_extensions, GetCommonXconnectionNumber()) == NULL)
    {
        sub_table = (*free_lmt_sub_tables.Pop)(&free_lmt_sub_tables);
        if(sub_table != NULL)
        {
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
            AddSubTable(self, sub_table);

            /* schedule if no other currently scheduled */
            (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
        }
        else
        {
            status = LMT_MAX_SUB_TABLES_ENABLED;
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DisableLanguageSubTable
 *  Description   : Deschedules acquisition of the language module sections
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS DisableLanguageSubTable (TABLE *self, USHORT language)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions;
    STATUS status = LMT_SUB_TABLE_DISABLED;

    st_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
    st_extensions.table_id_extension_2 = LANGUAGE_MODULE_ID;
    st_extensions.table_id_extension_3 = language | MOST_SIGNIFICANT_BIT_SET;
    st_extensions.sub_table_id_mask = EXTENSIONS_123;

    if ((sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
    {
        (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        (*sub_table->class->FreeSections)(sub_table);
        (*free_lmt_sub_tables.Push)(&free_lmt_sub_tables, sub_table);
    }
    else
    {
        status = LMT_SUB_TABLE_NOT_ENABLED;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessLmtSections
 *  Description   : Processes language module sections
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessLmtSections(USHORT language, USHORT moduleid)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status = NOT_OK;

    if (EVECanUpdateAZDataStructures () == OK)
    {
        /* Disable the old event module section filtering */
        status = DisableAzTable (0xFFFF, EMT);

        /* Deschedule the old language's section filtering */
        status = DisableAzTable (SERVICE_MODULE_ID, SMT);

        ADAMFlushLetterAndEventAZData();

        status = InitLmtAccess(language, &access, &section);
        if (status == OK)
        {
            do
            {
                /*Process language section */
                ADAMProcessLangSection (section);

                status = LocateNextSection(&access, &section);
            } while (status == OK);
            CloseTable(&access);
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : InitLmtAccess
 *  Description   : Locates first section
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS InitLmtAccess(USHORT language, DB_ACCESS_CONTROL *access, UBYTE **section)
{
    STATUS status;
    TID_EXTENSIONS tid_extensions;

    tid_extensions.table_id_extension_1 = AZ_TABLE_ID_EXTENTION;
    tid_extensions.table_id_extension_2 = LANGUAGE_MODULE_ID;

    tid_extensions.table_id_extension_3 = language;
    tid_extensions.sub_table_id_mask = EXTENSIONS_123;

    status = OpenTable(access, LMT, LMT_TIMEOUT, XCONNECTION_INVALID);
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











