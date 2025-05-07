/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Terrestrial virtual channel table
*  File Name           :  tvct_tb.c
*  Author              :  Abhijit Pal
*  Originated          :  13-11-03
*
*  Description         :  SDT-Actual initialisation and internal methods.
*                         SDT-A is acquired as a common table. In the first
*                         xconnection is used to check if the STB is in the
*                         proper network, sending transport_stream_id and
*                         original_network_id to the SVM.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   abhijitp  $$Date:   Jul 03 2007 14:59:26  $
*
******************************************************************************/
/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "xconn.h"
#include "coredbg.h"
#include "ca_core.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "tvct_nq.h"

static void XconnectionDestroyedTVCT(TABLE *self, XCONNECTION xconnection);
static void NewTransportStreamTVCT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteTVCT(TABLE *self, SUB_TABLE *sub_table);
static TABLE *TVCTMatchTableId(USHORT table_id);

const TABLE_CLASS class_tvct =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyedTVCT,
    NewTransportStreamTVCT,
    SubTableCompleteTVCT,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    TVCTMatchTableId
};

/* Terrestrial virtual channel table object instantiation */

TABLE table_tvct =
{
    &class_tvct,
    TVCT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL,
    FALSE              /* negative filtering */
};

#define NULL_CONSUMER_XCONNECTION STARTUP_XCONNECTION

/*******************************************************************************
 *  Function Name : XconnectionDestroyedTVCT
 *  Description   : De-schedule the acquisition of the TVCT subtables with
 *                  the xconnection given as parameter.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void XconnectionDestroyedTVCT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

    /* call the defaul destructor first */
    XconnectionDestroyed(self, xconnection);

    sub_table = RemoveSubTable(self, &st_extensions, xconnection);

    /* Deschedule and free all the sections with this xconnection */
    if(sub_table != NULL)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);

        (*sub_table->class->FreeSections)(sub_table);
        RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        (*free_tvct_sub_tables.Push)(&free_tvct_sub_tables,sub_table);
    }
}

/*******************************************************************************
 *  Function Name : NewTransportStreamTVCT
 *  Description   : Re-schedule the acquisition of the TVCT on tuning to a new TS
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref,
 *                  XCONNECTION xconnection
 *  Changes       : table_tvct, scheduler...
 *  Returns       : none.
 ******************************************************************************/
static void NewTransportStreamTVCT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    SUB_TABLE *sub_table;
    STATUS status = NOT_OK;
    XCONNTYPE xconn_type;

    status = XCGetXconnType(xconnection, &xconn_type);

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "NewTransportStreamTVCT",
                      "XCONN_DBG - at[%u] NewTransportStreamTVCT xconnection %u xconn_type %d",
                      OSTimeGet(),xconnection,xconn_type));

    if((status == OK )&&(xconn_type == XCONNTYPE_NULL_CONSUMER))
    {
        /*For TVCT, the ts ref will always be invalid as we are just tuning to the
          network search delivery descriptor, without knowing the actual ts ref,
          so cannot know whether the TS belongs to other network. Thus check for other
          network is not required here, and scheduling for sub table always*/
        if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
        {
            /* Delete TVCT subtable of the previous transport stream*/
            if((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
            {
                /*Free the sections of the previous TS TVCT sub table*/
                (*sub_table->class->FreeSections)(sub_table);
            }
            else
            {
                sub_table = (*free_tvct_sub_tables.Pop)(&free_tvct_sub_tables);
            }

            if (sub_table != NULL)
            {
                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                (*sub_table->class->SetXconnection)(sub_table, xconnection);

                AddSubTable(self, sub_table);

                (*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : SubTableCompleteTVCT
 *  Description   : Notifies application and service monitor of the arrival
 *                  of a new TVCT.
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteTVCT(TABLE *self, SUB_TABLE *sub_table)
{
    TRANSPORT_REF actual_transport_ref;
    TID_EXTENSIONS tvct_extensions;
    XCONNECTION xconnection = (*sub_table->class->GetXconnection)(sub_table);

    if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
        if(GetTVCTActualTransportRef(xconnection, &actual_transport_ref) == OK)
        {
            tvct_extensions.table_id_extension_1 = actual_transport_ref.transport_stream_id;
            tvct_extensions.sub_table_id_mask = EXTENSIONS_1;
            (*sub_table->class->SetExtensions)(sub_table, &tvct_extensions);

            /* notify svm about tvct received*/
            ActualTVCTTransportReference(&actual_transport_ref, xconnection);
        }
    }
    else    /* notify svm : unable to locate TVCT*/
    {
        actual_transport_ref.valid = FALSE;
        /* svm */
        ActualTVCTTransportReference(&actual_transport_ref, xconnection);
    }
}

/*******************************************************************************
 *
 *  Function Name : TVCTMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *TVCTMatchTableId(USHORT table_id)
{
    if (table_id == TID_TVCT)
    {
        return((TABLE *)&table_tvct);
    }

    return(NULL);
}


