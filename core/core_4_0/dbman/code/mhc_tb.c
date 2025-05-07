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
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager: MHC Table
*  File Name           :  mhc_tb.c
*  Author              :  Ramesh Babu P
*  Originated          :  18/12/08
*
*  Description         :  Initialisation of table_mhc and internal methods.
*                         MHC is xconnection based so when the xconnection is
*                         destroyed all sub tables will be deleted.
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

#include "stdint.h"
#include "stdbool.h"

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
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apimhc.h"

/* Intermodule includes */
#include "mhcmwif.h"
#include "coredbg.h"
#include "ca_core.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "mhcmwif.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "mhc_tb.h"
#include "mhc_st.h"
#include "allocwdg.h"


#define MHC_REQUEST_HANDLER_COUNT_MIN_VALUE (1)
#define MHC_REQUEST_HANDLER_COUNT_MAX_VALUE (0xFFFFFFFE)

static void XconnectionDestroyedMHC(TABLE *self, XCONNECTION xconnection);
static void NewTransportStreamMHC(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteMHC (TABLE *self, SUB_TABLE *sub_table);

static STATUS EnableServiceMHC (TABLE *self,
                                XCONNECTION xconnection,
                                USHORT      pid,
                                UBYTE       table_id,
                                UBYTE       application_id,
                                USHORT      module_id,
                                UBYTE       version_number,
                                ULONG       user_tag,
                                ULONG       *request_handle,
                                MHC_SECTION_LISTENER mhc_section_listener,
                                ULONG open_filter_mode);
static STATUS DisableServiceMHC (TABLE *self,
                                XCONNECTION xconnection,
                                ULONG request_handle);
static SUB_TABLE * GetMhcSubTable(TABLE *self, XCONNECTION xconnection, TID_EXTENSIONS *tid_extensions, USHORT es_pid, UBYTE table_id);
static SUB_TABLE * RemoveMhcSubTable(TABLE *self, XCONNECTION xconnection, ULONG request_handle);
static void ScheduleTableMHC(TABLE *self, XCONNECTION xconnection);
static SUB_TABLE *GetFirstSubTableMHC(TABLE *self, XCONNECTION xconnection);
static TABLE *MatchTableIdMHC(USHORT table_id);

ULONG request_handle_counter = MHC_REQUEST_HANDLER_COUNT_MIN_VALUE;

const TABLE_CLASS_MHC class_mhc =
{
	InitialiseTable,
	ScheduleTableMHC,
	DescheduleTable,
	XconnectionCreated,
	XconnectionDestroyedMHC,
	NewTransportStreamMHC,
	SubTableCompleteMHC,
    GetFirstSubTableMHC,
	GetTableId,
	NULL,
	NULL,
	MatchTableIdMHC,
	EnableServiceMHC,
	DisableServiceMHC,
};

/* MHC table object instantiation */

TABLE_MHC table_mhc =
{
    &class_mhc,
    MHC,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER *)&scheduler,
    NULL,
    FALSE           /* negative filtering */
};


/*******************************************************************************
 *
 *  Function Name :  NewTransportStreamMHC
 *  Description   :  Method invoked when a new transport stream is selected.
 *                   It deletes all the MHC subtables only if the new TS is
 *                   in the xconnection used to get the global tables and
 *                   if the new network is unknown.
 *
 *  Parameters    :  TABLE *self, TRANSPORT_REF *transport_ref,
 *                   XCONNECTION xconnection
 *  Changes       :  table_mhc
 *  Returns       :  None
 *
 ******************************************************************************/
static void NewTransportStreamMHC(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

    /*
     * No Need to handle anything in New Transport stream
     * Enabling subtable and disabling subtable has to be done
     * by MHC.
     * In case of manual tune we hsould not have any subtables in
     * MHC table before that MHC has to disable all subtables.
     * That is applications has to stop all MHC acquistions before
     * it is deleting the xconnection.
     */

    /*
     * We should not have any subtable when the manual scan or step scan is happening
     * All the sub tables have to be deleted before manual or step scan
     */
    if(!transport_ref->valid)
    {
        sub_table = self->sub_table;

        while (sub_table != NULL)
        {
            MHC_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"NewTransportStreamMHC",
                    " MHC_DBG How come subtable not removed bef manual tune subtable %d subtable xconn %d",
                    sub_table,
                    sub_table->xconnection));

            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }

    }
}


/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedMHC
 *  Description   : Only to debug what are all the subtables are not deleted
 *					before Xconnection is destroyed.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnectionDestroyedMHC(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

    /*
     * When XConnection Destroyed is coming there should not be any
     * subtable for the destroyed xconnection subtables have to be
     * removed before the xconnection is destroyed
     */

    sub_table = self->sub_table;

    while (sub_table != NULL)
    {
        if(sub_table->xconnection == xconnection)
        {
            MHC_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"XconnectionDestroyedMHC",
                    "MHC_DBG How come subtable 0x%X belonging to destroyed xconn %d is not removed",
                    sub_table,
                    sub_table->xconnection));
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

}

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteMHC
 *  Description   : Callback invoked when MHC subtable acquisition is complete
 *                : or times out.
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_dsmcc, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteMHC (TABLE *self, SUB_TABLE *sub_table)
{
    /*
     * Only for version unchanged this function will be called,
     * There is no timeout for MHC and subtable complete also
     * will not called because dbman does not add any section
     * in subtable. all the section are given to MHC. After
     * processing section data, MHC will free the memory
    */

   if(NULL != (*((SUB_TABLE_MHC *)sub_table)->mhc_section_listener))
   {
        (*((SUB_TABLE_MHC *)sub_table)->mhc_section_listener)( ((SUB_TABLE_MHC *)sub_table)->request_handle,
                                                               MHC_SECTION_VERSION_UNCHANGED,
                                                               ((SUB_TABLE_MHC *)sub_table)->user_tag,
                                                               NULL,
                                                               0);
    }
    
    /* Schedule the subtable in high priority */
    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
}

/*******************************************************************************
 *
 *  Function Name : EnableServiceMHC
 *  Description   : Enables acquisition of the specified mhc subtable.
 *
 *  Parameters    : *self Pointer to the TABLE class (table_mhc)
 *                : xconnection
 *                : pid
 *                : table_id
 *                : application_id
 *                : module_id
 *                : version_number
 *                : user_tag
 *                : *request_handle
 *  Changes       : Could change *self
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS EnableServiceMHC(TABLE *self,
                                XCONNECTION xconnection,
                                USHORT      pid,
                                UBYTE       table_id,
                                UBYTE       application_id,
                                USHORT      module_id,
                                UBYTE       version_number,
                                ULONG       user_tag,
                                ULONG       *request_handle,
                                MHC_SECTION_LISTENER mhc_section_listener,
                                ULONG open_filter_mode)
{
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    STATUS status = MHC_TABLE_ENABLED;
    SUB_TABLE *sub_table;
    BOOLEAN open_filter_enabled = FALSE;    
    BOOLEAN controlled_open_filter_enabled = FALSE;

    /* CQ 1507084: Only if the xconnection is available with DBMAN then only proceed the request */
    if(DbmCheckIfXconnValid(xconnection) == TRUE)
    {
        if(open_filter_mode == MHC_OPEN_FILTER_MODE_NONE)
        {
            st_extensions.table_id_extension_1 = module_id;
            /* application id is 8 bits remaining 8 bits are reserved left shift by 8 bits and |0XFF */
            st_extensions.table_id_extension_2 = (application_id << 8) | 0xFF;
            st_extensions.sub_table_id_mask = EXTENSIONS_12;
        }
        else if(open_filter_mode == MHC_OPEN_FILTER_MODE_ALL_MODULES)
        {
            st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
            open_filter_enabled = TRUE;
        }
        else if(open_filter_mode == MHC_OPEN_FILTER_MODE_ALL_MODULES_EXCEPT_MODULE_0)
        {
            st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
            controlled_open_filter_enabled = TRUE;           

        }

        if((open_filter_mode == MHC_OPEN_FILTER_MODE_ALL_MODULES_EXCEPT_MODULE_0) ||
            (GetMhcSubTable(self, xconnection, &st_extensions, pid, table_id) == NULL) )
        {
            if((sub_table = (*free_mhc_sub_tables.Pop)(&free_mhc_sub_tables)) != NULL)
            {
                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

                /* update pid */
                (*((SUB_TABLE_MHC *)sub_table)->class->SetPid)(sub_table, pid);
                (*((SUB_TABLE_MHC *)sub_table)->class->SetTableId)(sub_table, table_id);
                (*((SUB_TABLE_MHC *)sub_table)->class->SetXconnection)(sub_table, xconnection);
                (*((SUB_TABLE_MHC *)sub_table)->class->SetUserTag)(sub_table, user_tag);
                (*((SUB_TABLE_MHC *)sub_table)->class->SetSectionListener)(sub_table, mhc_section_listener);
                (*((SUB_TABLE_MHC *)sub_table)->class->SetOpenFilterMode)(sub_table, open_filter_enabled);                
                (*((SUB_TABLE_MHC *)sub_table)->class->SetControlledOpenFilterMode)(sub_table, controlled_open_filter_enabled);

                /*
                 * FOR MHC no timeout is required, timeout handling will done by MHC module
                 * So set the timeout to 0xFFFF, filtctl should handle the NO Timeout case
                 */
                (*((SUB_TABLE_MHC *)sub_table)->class->SetTimeout)(sub_table,AWD_INFINITE_TIMEOUT); /* 0x0 */

                sub_table->version_number = version_number;

                *request_handle = request_handle_counter;
                (*((SUB_TABLE_MHC *)sub_table)->class->SetRequestHandle)(sub_table, request_handle_counter);

                AddSubTable(self, sub_table);

                /* schedule if no other currently scheduled */
                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);


                request_handle_counter++;
                if(request_handle_counter == MHC_REQUEST_HANDLER_COUNT_MAX_VALUE)
                {
                    request_handle_counter = MHC_REQUEST_HANDLER_COUNT_MIN_VALUE;
                }
            }
            else
            {
                status = MAX_MHC_ENABLED;
            }
        }
        else
        {
            status = MHC_SUBTABLE_ALREADY_EXIST;
        }
    }
    else
    {
        status = MHC_INVALID_XCONNECTION; /* CQ 1507084 Error case Xconn is not avilable with dbman */
    }
    
    MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableServiceMHC",
            "MHC_DBG  xconnection: %d pid: %d table_id: %d application_id: %d module_id: %d version_number: %d user_tag: 0x%X  mhc_section_listener:0x%X request_handle: %d status:0x%X",
            xconnection,
            pid,
            table_id,
            application_id,
            module_id,
            version_number,
            user_tag,
            mhc_section_listener,
            *request_handle,
            status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableServiceMHC
 *  Description   : Disables acquisition of the specified MHC table.
 *
 *  Parameters    : TABLE *self
 *                  XCONNECTION xconnection,
 *                  ULONG request_handle
 *  Changes       : Could change *self, scheduler...
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS DisableServiceMHC(TABLE *self,
                                XCONNECTION xconnection,
                                ULONG request_handle)
{
    SUB_TABLE * sub_table;
    STATUS      status = MHC_TABLE_DISABLED;

    if((sub_table = RemoveMhcSubTable(self, xconnection, request_handle)) != NULL)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);

        if (STATUS_SET(sub_table->status, ST_NO_SI_ACQUIRE))
        {
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }

        RESET_STATUS(sub_table->status, ST_UPDATING);
        (*free_mhc_sub_tables.Push)(&free_mhc_sub_tables, sub_table);
    }
    else
    {
        status = MHC_TABLE_NOT_ENABLED;
    }
    MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableServiceMHC",
            "MHC_DBG  xconnection: %d request_handle: %d status:0x%X",
            xconnection,
            request_handle,
            status));
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetMhcSubTable
 *  Description   : Returns subtable that matches with table extensions, pid and
 *                  table_id given as parameters.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions,
 *                  USHORT es_pid, UBYTE table_id
 *  Changes       : None
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * GetMhcSubTable(TABLE *self,
                                    XCONNECTION xconnection,
                                    TID_EXTENSIONS *tid_extensions,
                                    USHORT es_pid,
                                    UBYTE table_id)
{
    BOOLEAN sub_table_found = FALSE;
    TID_EXTENSIONS st_extensions;
    SUB_TABLE *sub_table;
    XCONNECTION sub_xconn;

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        sub_xconn = (*((SUB_TABLE_MHC *)sub_table)->class->GetXconnection)(sub_table);
        if(sub_xconn == xconnection)
        {
            (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

            /* The follow through in the switch statement below is intentional;
             the usage of any particular table id extension necessarily entails
             the usage of those which follow in the switch. */

            switch (tid_extensions->sub_table_id_mask)
            {
                case EXTENSIONS_123:
                    if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
                    break;
                case EXTENSIONS_12:
                    if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
                    break;
                case EXTENSIONS_1:
                    if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
                    break;
                case EXTENSIONS_NONE:
                    if((((SUB_TABLE_MHC *)sub_table)->pid == es_pid) && (((SUB_TABLE_MHC *)sub_table)->table_id == table_id))
                    {
                        sub_table_found = TRUE;
                    }
                    break;
                default:
                    break;
            }
        }
        if(!sub_table_found)
        {
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
        else
        {
            break;
        }
    }
    return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : RemoveSubTable
 *  Description   : Remove the subtable that matches with table extensions
 *                  given. A pointer to that subtable is returned.
 *
 *  Parameters    : TABLE *self, XCONNECTION xconnection, ULONG request_handle
 *  Changes       : table_mhc
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * RemoveMhcSubTable(TABLE *self, XCONNECTION xconnection, ULONG request_handle)
{
    SUB_TABLE *sub_table;
    SUB_TABLE *prev_sub_table = NULL;
    BOOLEAN sub_table_found = FALSE;

    sub_table = self->sub_table;

    while((sub_table != NULL) && (sub_table_found == FALSE))
    {
        if((((SUB_TABLE_MHC*)sub_table)->xconnection == xconnection) &&
            (((SUB_TABLE_MHC*)sub_table)->request_handle == request_handle))
        {
            sub_table_found = TRUE;
        }

        if(!sub_table_found)
        {
            prev_sub_table = sub_table;
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }

    if(sub_table_found)    /* remove from sub-table list */
    {
        LockTable(self, 0);

        if(prev_sub_table == NULL)
        {
            self->sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
        else
        {
            (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, (*sub_table->class->GetNextSubTable)(sub_table));
        }
        UnlockTable(self);
    }
    return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : ScheduleTableMHC
 *  Description   : Don't schedule complete MHC table
 *                  Individual Subtable scheduling is handled by MHC engine
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ScheduleTableMHC(TABLE *self, XCONNECTION xconnection)
{
    /* Dummy function, Oops never should be called */
}

/*******************************************************************************
 *
 *  Function Name : GetFirstSubTableMHC
 *  Description   : Locates the first sub table of the XCONNECTION if it
 *                : exists, otherwise returns NULL
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : None
 *  Returns       : SUB_TABLE
 *
 ******************************************************************************/
SUB_TABLE *GetFirstSubTableMHC(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table = NULL;

    /* locate the same x-connection */
    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
            return(sub_table);
        }

        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    return(NULL);
}
/*******************************************************************************
 *
 *  Function Name : MatchTableIdMHC
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *MatchTableIdMHC(USHORT table_id)
{
    TABLE * table = NULL;

    if(table_id == TID_MHC)
    {
        table = (TABLE *)&table_mhc;
    }

    return(table);
}

