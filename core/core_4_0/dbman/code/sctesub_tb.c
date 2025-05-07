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
*  Task/Module Name    :  DBManager
*  File Name           :  sctesub_tb.c
*  Author              :  Akash R
*  Originated          :  30/04/12
*  Description         :  SCTE-27 table methods.
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "ca_core.h"
#ifdef ENABLE_MHC_SUPPORT
#include "mhcmwif.h"
#endif /* ENABLE_MHC_SUPPORT */
#include "dbmevent.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "sctesub_tb.h"
#include "sctesub_st.h"
#include "schduler.h"
#include "freelist.h"

static void SubTableCompleteSCTESub( TABLE *self, SUB_TABLE *sub_table);
static TABLE* SCTESubMatchTableId(USHORT table_id);
static USHORT GetSCTESubPid(SUB_TABLE *sub_table);
static STATUS DisableServiceSCTESub(
                                ULONG request_handle,
                                XCONNECTION xconnection );

static void NewTransportStreamSCTESub(
                                TABLE *self,
                                TRANSPORT_REF *transport_reference,
                                XCONNECTION xconnection );

static STATUS EnableServiceSCTESub(
                                USHORT pid,
                                XCONNECTION xconnection,
                                ULONG *request_handle );

static SUB_TABLE* RemoveSCTESubTable(
                                TABLE* self, ULONG request_handle,
                                XCONNECTION xconnection );

static ULONG GetUniqueHandle( void );

const TABLE_CLASS_SCTE27_SUB class_scte_sub =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamSCTESub,
    SubTableCompleteSCTESub,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetSCTESubPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    SCTESubMatchTableId,
    EnableServiceSCTESub,
    DisableServiceSCTESub
};

TABLE_SCTE_SUB table_scte_subtitles =
{
    &class_scte_sub,
    SCTE_SUB,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL,
    FALSE    /* negative filtering */
};


/*******************************************************************************
*
*  Function Name :  GetUniqueHandle
*  Description   :  This function is responsible to provide an unique handle
*                   everytime it is called. 0(zero) is treated as invalid.
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  ULONG
*
******************************************************************************/
static ULONG GetUniqueHandle( void )
{
    static ULONG unique_request_handle = 0;

    unique_request_handle++;

    if ( unique_request_handle == 0 )
    {
        unique_request_handle = 1;
    }

    return ( unique_request_handle );
}

/*******************************************************************************
*
*  Function Name :  NewTransportStreamSCTESub
*  Description   :  Stub - added to maintain table structure
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void NewTransportStreamSCTESub ( TABLE *self,
                                        TRANSPORT_REF *transport_reference,
                                        XCONNECTION xconnection )
{
    /* Take No action; these calls are just stubs for this table.
     * Added to maintain the table structure. */
     SCTE_SUB_LEVEL2_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "NewTransportStreamSCTESub",
                           "Do nothing" ));
     transport_reference = transport_reference;
     self = self;
     xconnection = xconnection;
}


/*******************************************************************************
*
*  Function Name :  SubTableCompleteSCTESub
*  Description   :  Stub - added to maintain table structure
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void SubTableCompleteSCTESub ( TABLE *self, SUB_TABLE *sub_table )
{
    /* Take No action; these calls are just stubs for this table.
     * Added to maintain the table structure. */
     SCTE_SUB_LEVEL2_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteSCTESub",
                           "Do nothing" ));
     self = self;
     sub_table = sub_table;
}

/*******************************************************************************
*
*  Function Name :  SCTESubMatchTableId
*  Description   :  Provide the table structure if the table_id given matches
*                   SCTE27 table_id.
*  Parameters    :  table_id
*  Changes       :  None
*  Returns       :  TABLE*
*
******************************************************************************/
static TABLE* SCTESubMatchTableId ( USHORT table_id )
{
    TABLE* table = NULL;

    if ( table_id == TID_SCTE_SUB )
    {
        table = (TABLE*)(void*)&table_scte_subtitles;
    }

    return ( table );
}

/*******************************************************************************
*
*  Function Name :  RemoveSCTESubTable
*  Description   :
*
*  Parameters    :  request_handle
*                   xconnection
*  Changes       :  subtable linked list in the SCTE-27 table structure
*  Returns       :  SUB_TABLE*
*
******************************************************************************/
static SUB_TABLE* RemoveSCTESubTable( TABLE* self, ULONG request_handle, XCONNECTION xconnection )
{
    SUB_TABLE *prev_sub_table = NULL, *sub_table = NULL;
    BOOLEAN st_found = FALSE;

    sub_table = self->sub_table;

    while ( sub_table != NULL )
    {
        if ( ( (((SUB_TABLE_SCTE_SUB*)sub_table)->request_handle) == request_handle ) &&
             ( (((SUB_TABLE_SCTE_SUB*)sub_table)->xconnection) == xconnection) )
        {
            st_found = TRUE;
            break;
        }

        prev_sub_table = sub_table;
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    if ( TRUE == st_found )
    {
        if ( prev_sub_table == NULL )
        {
            self->sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
        else
        {
            (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, (*sub_table->class->GetNextSubTable)(sub_table));
        }
    }
    else
    {
        sub_table = NULL;
    }

    return ( sub_table );
}
/*******************************************************************************
*
*  Function Name :  DisableServiceSCTESub
*  Description   :  Class function to disable the table that has been allocated.
*  Parameters    :  request_handle - to uniquely identify the allocation
*                   xconnection - corresponding xconnection for the allocation
*  Changes       :  Removes the section filter request attached to the subtable.
*                   Pushes the subtable back to the free pool.
*  Returns       :  STATUS - OK, if successful
*
******************************************************************************/
static STATUS DisableServiceSCTESub( ULONG request_handle, XCONNECTION xconnection )
{
    TABLE *self = (TABLE*)((void*)(&table_scte_subtitles));
    SUB_TABLE_SCTE_SUB* sub_table = NULL;
    STATUS status = NOT_OK;

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableServiceSCTESub",
                          "Request Handle:%d; xconn:%d", request_handle, xconnection ));

    sub_table = (SUB_TABLE_SCTE_SUB*)RemoveSCTESubTable(self, request_handle, xconnection );

    if ( sub_table != NULL )
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)( ((SUB_TABLE*)sub_table) );
        (*free_scte_sub_tables.Push)( &free_scte_sub_tables, sub_table);
        status = OK;
    }

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableServiceSCTESub",
                          "Exit status:%d", status ));

    return ( status );
}

/*******************************************************************************
*
*  Function Name :  EnableServiceSCTESub
*  Description   :  Class function to enable a request for SCTE-27 table.
*  Parameters    :  pid - pid where the data is found
*                   xconnection - corresponding xconnection
*  Changes       :  request_handle
*  Returns       :  STATUS - OK, if enabled successfully
*
******************************************************************************/
static STATUS EnableServiceSCTESub( USHORT pid,
                                    XCONNECTION xconnection,
                                    ULONG *request_handle )
{
    TABLE *self = (TABLE*)((void*)(&table_scte_subtitles));
    SUB_TABLE *sub_table = NULL;
    STATUS status = NOT_OK;
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };

    *request_handle = GetUniqueHandle();
    sub_table = (*free_scte_sub_tables.Pop)( &free_scte_sub_tables );

    if ( sub_table != NULL )
    {
        (( SUB_TABLE_SCTE_SUB*)sub_table)->request_handle  = *request_handle;
        (( SUB_TABLE_SCTE_SUB*)sub_table)->pid             = pid;
        (( SUB_TABLE_SCTE_SUB*)sub_table)->xconnection     = xconnection;

        (*sub_table->class->SetExtensions)(sub_table, &tid_extensions );

        AddSubTable(self, (SUB_TABLE*)sub_table);

        (void)(*self->acquisition_control->class->ScheduleSubTable)( sub_table, SYSTEM_PRIORITY );

        status = OK;

        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableServiceSCTESub",
                              "Sub-table added & scheduled; pid:%d; xcon:%d handle:%d",
                              pid, xconnection, *request_handle ));
    }
    else
    {
        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableServiceSCTESub",
                              "Max Sub-tables already enabled" ));
    }

    return ( status );
}

/*******************************************************************************
*
*  Function Name :  GetSCTESubPid
*  Description   :  Class function to get the pid corresponding to the given
*                   sub-table.
*  Parameters    :  sub_table
*  Changes       :  None
*  Returns       :  pid
*
******************************************************************************/
static USHORT GetSCTESubPid( SUB_TABLE *sub_table )
{
    USHORT pid;

    pid = ( (SUB_TABLE_SCTE_SUB*)sub_table )->pid;

    SCTE_SUB_LEVEL2_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSCTESubPid",
                          "pid:%d", pid ));

    return ( pid );
}

