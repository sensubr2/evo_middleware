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
*  Task/Module Name    :  DB Manager: Service Description Table
*  File Name           :  sdt_tb.c
*  Author              :  Anxo Cerqueiro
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
*  $Revision:   1.8  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:26  $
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
#include "apiinit.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apisienq.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "xconn.h"
#include "sienq.h"
#include "coredbg.h"
#include "ca_core.h"
#include "si_nq.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "svc_db.h"
#include "ts_clnt_db.h"
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
#include "sdt_tb.h"
#include "sdta_tb.h"
#include "eitpf_tb.h"
#include "eitsc_tb.h"
#include "schduler.h"
#include "freelist.h"
#include "allocwdg.h"

static void XconnectionDestroyedSDTA(TABLE *self, XCONNECTION xconnection);
static void NewTransportStreamSDTA(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteSDTA(TABLE *self, SUB_TABLE *sub_table);

static void SetTsRefStatus(TABLE *self, BOOLEAN new_ts_status);
static BOOLEAN GetTsRefStatus(TABLE *self);

static TABLE *SdtaMatchTableId(USHORT table_id);
static void DeSchAndPassSDTAsection(TABLE *self, SUB_TABLE *sub_table, TRANSPORT_REF actual_transport_ref);

const TABLE_CLASS_SDTA class_sdta =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyedSDTA,
    NewTransportStreamSDTA,
    SubTableCompleteSDTA,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    SdtaMatchTableId,
    SetTsRefStatus,
    GetTsRefStatus
};

/* service description table object instantiation */

TABLE_SDTA table_sdta =
{
    &class_sdta,
    SDTA,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER*)&scheduler,
    NULL,
    FALSE,              /* negative filtering */
    FALSE
};

#define NULL_CONSUMER_XCONNECTION STARTUP_XCONNECTION

/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedSDTA
 *  Description   : De-schedule the acquisition of the SDT-A subtables with
 *                  the xconnection given as parameter.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnectionDestroyedSDTA(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
#ifdef THIRD_PARTY_SERVICES
    TRANSPORT_REF actual_transport_ref = {0};
    BOOLEAN is_home_network = FALSE;
    USHORT original_nw_id = 0;

    /*CQ975702*/
    GetActualTransportRef(xconnection, &actual_transport_ref);
#endif  /*THIRD_PARTY_SERVICES*/

    /* call the defaul destructor first */
    XconnectionDestroyed(self, xconnection);

    sub_table = RemoveSubTable(self, &st_extensions, xconnection);

    /* Deschedule and free all the sections with this xconnection */
    if(sub_table != NULL)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);

#ifdef THIRD_PARTY_SERVICES
        original_nw_id = ExtractNetworkIdFromNitTable();

        /* CQ01254096*/
        is_home_network = IsHomeNetwork(actual_transport_ref.original_network_id);

        /* The SDT-A of the previous tuned service has to be stored as SDT-O */
        if((original_nw_id != 0 ) &&  (is_home_network == TRUE))
#endif  /*THIRD_PARTY_SERVICES*/
        {
            /* Pass the sections into the SDT in case the SDT-Others for
            this TS is not available yet */
            (*table_sdt.class->PassSDTSections)((TABLE *)&table_sdt, sub_table);
        }
        (*sub_table->class->FreeSections)(sub_table);
        RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        (*free_sdta_sub_tables.Push)(&free_sdta_sub_tables,sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamSDTA
 *  Description   : Re-schedule the acquisition of the SDT-A and store
 *                  the transport stream status.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref,
 *                  XCONNECTION xconnection
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none.
 *
 ******************************************************************************/
static void NewTransportStreamSDTA(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    TRANSPORT_REF actual_transport_ref = {0};
    SUB_TABLE *sub_table;
    STATUS status = NOT_OK;
    XCONNTYPE xconn_type;

    status = XCGetXconnType(xconnection, &xconn_type);

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "NewTransportStreamSDTA",
                      "XCONN_DBG - at[%u] NewTransportStreamSDTA xconnection %u xconn_type %d ",
                      OSTimeGet(),
                      xconnection,
                      xconn_type));

    sub_table = GetSubTable(self, &st_extensions, xconnection);

    if(( status == OK ) && ((xconn_type == XCONNTYPE_NULL_CONSUMER) ||
                            (xconn_type == XCONNTYPE_LIVE_VIEWING) ||
                            (xconn_type == XCONNTYPE_SCHEDULED_RECORD)))
    {
        /*CQ 902622:This if condition is added to prevent marking the SDT subtable with
        NO_SI_ACQUIRE. This is required in case the the null ts id and null network
        id is not updated yet from NIT and SDTA is required to update them.
        This will only be required for acquiring SI through NULL cosumer xconn,
        and also if SDTA is not received during boot up*/
        if((xconn_type != XCONNTYPE_NULL_CONSUMER) ||
            ((transport_ref->original_network_id != 0)&&(transport_ref->transport_stream_id != 0)))
        {
            if(ActionStopSIAcquire(self,transport_ref) != OK)
            {
                status = GetActualTransportRef(xconnection, &actual_transport_ref);

                while ((sub_table != NULL))
                {
                    SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                    sub_table = (*sub_table->class->GetNextXlink) (sub_table);
                }

                if((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
                {
                    DeSchAndPassSDTAsection(self, sub_table, actual_transport_ref);
                    (*free_sdta_sub_tables.Push)(&free_sdta_sub_tables, sub_table);
                }
                return;
            }
            else
            {
                while (sub_table != NULL)
                {
                    RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                    sub_table = (*sub_table->class->GetNextXlink) (sub_table);
                }
            }
        }
        else
        {
            while (sub_table != NULL)
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextXlink) (sub_table);
            }
        }

        if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
        {
            status=GetActualTransportRef(xconnection, &actual_transport_ref);

            if ((!transport_ref->valid) ||
                (status!= OK) ||
                (actual_transport_ref.transport_stream_id != transport_ref->transport_stream_id) ||
                (actual_transport_ref.original_network_id != transport_ref->original_network_id))
            {
                /* delete SDTactual of previous transport stream */
                if((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
                {
                    DeSchAndPassSDTAsection(self, sub_table, actual_transport_ref);
                }
                else
                {
                    sub_table = (*free_sdta_sub_tables.Pop)(&free_sdta_sub_tables);
                }

                if (sub_table != NULL)
                {
                    st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                    (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
                    (*sub_table->class->SetXconnection)(sub_table, xconnection);

                    AddSubTable(self, sub_table);

                    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
                }
            }

            (((TABLE_SDTA *)self)->class->SetTsRefStatus)(self, transport_ref->valid);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : DeSchAndPassSDTAsection()
 *  Description   :
 *  Parameters    : TABLE *self, TRANSPORT_REF actual_transport_ref
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void DeSchAndPassSDTAsection(TABLE *self, SUB_TABLE *sub_table, TRANSPORT_REF actual_transport_ref)
{
#ifdef THIRD_PARTY_SERVICES
    BOOLEAN is_home_network = FALSE;
    USHORT original_nw_id = 0;
#endif  /*THIRD_PARTY_SERVICES*/

    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);

#ifdef THIRD_PARTY_SERVICES
    original_nw_id = ExtractNetworkIdFromNitTable();

    /* CQ01254096*/
    is_home_network = IsHomeNetwork(actual_transport_ref.original_network_id);

    /* CQ654151 */
    /* The SDT-A of the previous tuned service has to be stored as SDT-O */
    if((original_nw_id != 0) && (is_home_network == TRUE))
#endif  /*THIRD_PARTY_SERVICES*/
    {
        /* Pass the sections into the SDT in case the SDT-Others for
        this TS is not available yet */
        (*table_sdt.class->PassSDTSections)((TABLE *)&table_sdt, sub_table);

    }

    (*sub_table->class->FreeSections)(sub_table);
}

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteSDTA
 *  Description   : Notifies application and service monitor of the arrival
 *                  of a new SDT-A.
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_sdt, scheduler...
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableCompleteSDTA(TABLE *self, SUB_TABLE *sub_table)
{
    TRANSPORT_REF actual_transport_ref;
    TID_EXTENSIONS sdt_extensions;
    XCONNECTION xconnection = (*sub_table->class->GetXconnection)(sub_table); 
    TRANSPORT_REF dbm_null_cons_tsref;

    if((((TABLE_SDTA *)self)->class->GetTsRefStatus)(self))
    {
        if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
        {
            if(GetActualTransportRef(xconnection, &actual_transport_ref) == OK)
            {
                sdt_extensions.table_id_extension_1 = actual_transport_ref.transport_stream_id;
                sdt_extensions.table_id_extension_2 = actual_transport_ref.original_network_id;
                sdt_extensions.sub_table_id_mask = EXTENSIONS_12;
                (*sub_table->class->SetExtensions)(sub_table, &sdt_extensions);

                /* notify application */
                /* CQ 877839 */
                NewSdta(&sdt_extensions,xconnection);

                /*This is required in case if null ts id and null network id are invalid but the tsref becomes true. This will happen
                    in case when creating null consumer xconnection for the first time, the tsref will be true but the null ids may
                    not be updated because of SDTA not getting received at the first place when we are moving out of null consumer.
                    This scenario will only happen if the null ts id and null network id is not updated through NIT due to delivery
                    descriptor mismatch.===> This is for CQ 902622*/
                if(xconnection == (ULONG)NULL_CONSUMER_XCONNECTION)
                {
                     if(CurrentTransportReference(&dbm_null_cons_tsref,xconnection) == TRUE)
                     {
                        if((dbm_null_cons_tsref.original_network_id == 0)||(dbm_null_cons_tsref.transport_stream_id == 0))
                        {
                            ActualTransportReference(&actual_transport_ref,xconnection);
                        }
                     }
                }
/* CQ:868826 */
#ifdef TRUST_EITSC_FLAG_FROM_SDT
                UpdateSvcListAndEitscFlag(sub_table, SDTA);
#endif /* TRUST_EITSC_FLAG_FROM_SDT */
            }
        }
#ifdef ENABLE_SATCR_SUPPORT
        else if((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE))
        {
            DBM_SDTATimedout(sub_table); /* CQ 1280608 */
        }
#endif
    }
    else    /* First SDT-Actual -> validate transport reference */
    {
        if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
        {
            if(GetActualTransportRef(xconnection, &actual_transport_ref) == OK)
            {
                sdt_extensions.table_id_extension_1 = actual_transport_ref.transport_stream_id;
                sdt_extensions.table_id_extension_2 = actual_transport_ref.original_network_id;
                sdt_extensions.sub_table_id_mask = EXTENSIONS_12;
                (*sub_table->class->SetExtensions)(sub_table, &sdt_extensions);

                /* notify application */
                /* CQ 877839 */
                NewSdta(&sdt_extensions,xconnection);

                /* notify svm */
                ActualTransportReference(&actual_transport_ref, xconnection);

                if(DBMAN_IsStepScanSearching() != TRUE)
                {
                    /* sets current transport ref */
                    (((TABLE_SDTA *)self)->class->SetTsRefStatus)(self, TRUE);
/* CQ:868826 */
#ifdef TRUST_EITSC_FLAG_FROM_SDT
                    UpdateSvcListAndEitscFlag(sub_table, SDTA);
#endif /* TRUST_EITSC_FLAG_FROM_SDT */
                    /* notify eit tables */
                    (*table_eit_pf.class->NewTransportStream)((TABLE *)&table_eit_pf, &actual_transport_ref, xconnection);
#ifndef CORE_DISABLE_DVBSI
                    (*table_eit_sc.class->NewTransportStream)((TABLE *)&table_eit_sc, &actual_transport_ref, xconnection);
#endif /* !CORE_DISABLE_DVBSI */
                }
            }
        }
        else    /* notify svm : unable to locate sdt actual */
        {
            actual_transport_ref.valid = FALSE;
            /* svm */
            ActualTransportReference(&actual_transport_ref, xconnection);

#ifdef ENABLE_SATCR_SUPPORT
            if((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE))
            {
                DBM_SDTATimedout(sub_table);/* CQ 1280608 */
            }
#endif
        }
    }

    if(DBMAN_IsStepScanSearching() == FALSE)
    {
/* CQ 1280208 Only on SATCR retry SDTA should be schedueled with system priority */
#ifdef ENABLE_SATCR_SUPPORT
        if ( ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE)) &&
             (TRUE == IsSwitchModeSATCR()))
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteSDTA","satcr request is retrying hence, try collecting SDTA for first time"));
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY); /* satcr request is retrying hence, try collecting sdta for first time */
        }
        else
#endif /* ENABLE_SATCR_SUPPORT */
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetTsRefStatus
 *  Description   : Check if TS reference is valid
 *  Parameters    : TABLE *self
 *
 *  Changes       : none
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN GetTsRefStatus(TABLE *self)
{
  return(((TABLE_SDTA *)self)->current_ts_ref_valid);
}


/*******************************************************************************
 *
 *  Function Name : SetTsRefStatus
 *  Description   : Validate Transport reference.
 *  Parameters    : TABLE *self
 *                : BOOLEAN new_ts_status
 *
 *  Changes       : table_sdt
 *  Returns       : none
 *
 ******************************************************************************/
static void SetTsRefStatus(TABLE *self, BOOLEAN new_ts_status)
{
  ((TABLE_SDTA *)self)->current_ts_ref_valid = new_ts_status;
}



/*******************************************************************************
 *
 *  Function Name : SdtMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *SdtaMatchTableId(USHORT table_id)
{
    if (table_id == TID_SDT_ACTUAL)
    {
        return((TABLE *)&table_sdt);
    }

    return(NULL);
}

