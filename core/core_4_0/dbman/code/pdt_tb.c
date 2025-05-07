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
*  Task/Module Name    :  DBManager: Private Data Table
*  File Name           :  pdt_tb.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  PDT initialisation and methods.
*                         PDT is acquired as a common table, so
*                         the subtables won't be discarded when the xconnection
*                         is destroyed, they will be moved onto another xconn
*                         unless they are thrown away by the client.
*                         PDTs, as well as PMTs and EIT-PFs can be requested
*                         from CASM so they have some extra processing.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.24  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:24  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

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

/* Intermodule includes */
#include "xt_t048.h"
#include "enqutils.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "pdt_tb.h"
#include "pdt_st.h"
#include "schduler.h"
#include "freelist.h"
#include "eitpf_st.h"

#define FIRST_FECM_TABLE_ID (0xb0)

static void InitialiseTablePDT(TABLE *self);
static void NewTransportStreamPDT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompletePDT(TABLE *self, SUB_TABLE *sub_table);
static UBYTE GetPDTSubtableReschedulePriority(SUB_TABLE *sub_table);
static STATUS EnableServicePDT(TABLE *self, USHORT section_PID, const SUB_TABLE_ID *sub_table_id, SUB_TABLE_HANDLE *sub_table_handle, XCONNECTION xconnection, BOOLEAN ComnXConnBased);
static STATUS DisableServicePDT(TABLE *self, SUB_TABLE_HANDLE *sub_table_handle);
static UBYTE GetPdtTableId(TABLE *self, SUB_TABLE *sub_table);
static USHORT GetPdtPid(SUB_TABLE *self);
static SUB_TABLE *GetPdtSubTable(TABLE *self, const SUB_TABLE_ID *sub_table_id, XCONNECTION xconnection,USHORT section_PID);

static TABLE *PdtMatchTableId(USHORT table_id);

static void ScheduleTablePDT(TABLE *self, XCONNECTION xconnection);

static void DescheduleTablePDT(TABLE *self, XCONNECTION xconnection);

extern void AssocSubTableToHandle(SUB_TABLE *sub_table, SUB_TABLE_HANDLE *sub_table_handle,
    SUB_TABLE_HANDLE *handles[]);
extern STATUS ReleaseSubTableFromHandle(SUB_TABLE_HANDLE* ClbckFn[], SUB_TABLE_HANDLE* FnSTAvailable);

extern BOOLEAN SubTablePlayback(HANDLE handle);

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
extern void GetAuxDataSubtableHandle(COMPONENT_TYPE comp_type, HANDLE *handle);
BOOLEAN DerefAndValidateHandle(HANDLE AuxData_Handle, XCONNECTION xconnection);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

const TABLE_CLASS_PDT class_pdt =
{
    InitialiseTablePDT,
    ScheduleTablePDT,
    DescheduleTablePDT,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamPDT,
    SubTableCompletePDT,
    GetFirstSubTable,
    GetPdtTableId,
    GetPDTTimeout,
    GetPdtPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    PdtMatchTableId,
    EnableServicePDT,
    DisableServicePDT
};

/* private data table object instantiation */

TABLE_PDT table_pdt =
{
    &class_pdt,
    PDT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER *)&scheduler,
    NULL,
    FALSE,              /* negative filtering */
    0
};

/*******************************************************************************
 *
 *  Function Name : InitialisePdtTable
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void InitialiseTablePDT(TABLE *self)
{
    /* NO INITIALISATION REQUIRED - no table wide semaphore to create */
}

/*******************************************************************************
 *
 *  Function Name : SubTableComplete
 *  Description   : Check if the number of acquired sections is the same of
 *                  the total number of sections in given subtable.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN SubTableComplete(SUB_TABLE *sub_table)
{
    BOOLEAN Res = FALSE;
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    UBYTE *p_section_data = NULL;
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

    if(sub_table->section != NULL)
    {
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
        /* Get the section data start pointer */
        p_section_data = (UBYTE*)((sub_table->section) + 1);

        /* Check if the section data is in standard section fromat, if the
        section syntax indicator bitis not set, section number can not be checked,
                so for every section with new version received take as sub table complete */
        if(!SECTION_SYNTAX_INDICATOR_SET(p_section_data[SECTION_LENGTH_OFFSET]))
        {
            /* Current section and last section number can not be checked,
                so considered for each section with new version as sub table complete */
            Res = TRUE;
        }
        else
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
        {
            Res = (BOOLEAN)(sub_table->section_count ==
                (*sub_table->section->class->GetLastSectionNumber)(sub_table->section) + 1);
        }
    }
    return Res;
}


/*******************************************************************************
 *
 *  Function Name : NewTransportStreamPDT
 *  Description   : If the new status is in the xconnection used to keep the PDT
 *                  updated and network is unknown, schedule the PDT.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_pdt
 *  Returns       : none.
 *
 ******************************************************************************/
static void NewTransportStreamPDT (TABLE * self, TRANSPORT_REF * transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    SCH_PRIORITY scheduler_priority;

    if(self->sub_table != NULL)
    {
        sub_table = (*self->class->GetFirstSubTable) (self, xconnection);
        if(ActionStopSIAcquire(self,transport_ref) != OK)
        {
            while (sub_table != NULL)
            {
                if(((SUB_TABLE_PDT *)sub_table)->PID != PID_CAT)
                {
                    SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                    (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
                }

                sub_table = (*sub_table->class->GetNextXlink) (sub_table);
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

    if (self->acquisition_control == (ACQUISITION_CONTROLLER *) & scheduler)
    {
        scheduler_priority = transport_ref->valid ? SYSTEM_PRIORITY : NORMAL_PRIORITY;

        sub_table = (*self->class->GetFirstSubTable) (self, xconnection);

        while (sub_table != NULL)
        {
            (void) (*self->acquisition_control->class->DescheduleSubTable) (sub_table);

            if (transport_ref->valid == FALSE)
            {
                /*
                 * Do not free up sections if tuning to a known transport stream
                 * to remove latency associated with re-acquiring but free
                 * everything if manual tuning.
                 */
                (*sub_table->class->FreeSections) (sub_table);
                if (STATUS_SET (sub_table->status, ST_COMPLETE))
                {
                    /*
                     * call all registered callback functions
                     * with SUB_TABLE_ERROR bit set
                     */
                    SubTableUnavailable (((SUB_TABLE_PDT *) sub_table)->sub_table_handle);
                }
            }

            /* re-schedule sub-table */
            (void) (*self->acquisition_control->class->ScheduleSubTable) (sub_table, scheduler_priority);
            sub_table = (*sub_table->class->GetNextXlink) (sub_table);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompletePDT
 *  Description   : If new version, notify application. Reschedule the table.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_pdt, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompletePDT(TABLE *self, SUB_TABLE *sub_table)
{
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    HANDLE private_data_handle = NULL;
    BOOLEAN subtable_hndl_matched = FALSE;
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
    UBYTE schedule_Priority = NORMAL_PRIORITY;

    if(((SUB_TABLE_PDT *)sub_table)->table_id == FIRST_FECM_TABLE_ID)
    {
        PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompletePDT",
            "First FECM ST_status 0x%x", sub_table->status));
    }

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
    if(((SUB_TABLE_PDT *)sub_table)->table_id == TID_SCTE_35_RULE_SPLICE ||\
        ((SUB_TABLE_PDT *)sub_table)->table_id ==TID_TMS_PAM)
    {
        if (!((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE)))
        {
            PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompletePDT",
                    "New Version [%d] arrived! table_id [0x%x], PID [0x%x]", sub_table->version_number,
            ((SUB_TABLE_PDT *)sub_table)->table_id,((SUB_TABLE_PDT *)sub_table)->PID));
            SubTableAvailable(((SUB_TABLE_PDT *)sub_table)->sub_table_handle);
        }
        else
        {
            PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompletePDT", "Section request got timeout for table id 0x%x ",
                                                    ((SUB_TABLE_PDT *)sub_table)->table_id));
        }
    } else
#endif
/* END_IRIS_DATA_PDT */
    if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
        PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompletePDT",
            "New Version [%d] arrived! table_id [0x%x], PID [0x%x]", sub_table->version_number,
            ((SUB_TABLE_PDT *)sub_table)->table_id,((SUB_TABLE_PDT *)sub_table)->PID));

        SubTableAvailable(((SUB_TABLE_PDT *)sub_table)->sub_table_handle);
    }

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    else if ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE))
    {
        /* An event to be posted in case of auxillary private data is
            un-available, so compare the sub table handle and
            post an event only for Auxillary PDT*/
        GetAuxDataSubtableHandle(CT_PRIVATE_DATA, &private_data_handle);

        if(private_data_handle != NULL)
        {
            subtable_hndl_matched = PDTSubTableUnavailable(((SUB_TABLE_PDT *)sub_table)->sub_table_handle,
                                                           private_data_handle);
            /* If sub table handle matched */
            if(subtable_hndl_matched == TRUE)
            {
                if(sub_table->section != NULL)
                {
                    /* Free section buffer, allocated previously,
                        as each section is taken as sub table complete */
                    (*sub_table->class->FreeSections)(sub_table);
                }
            }

        }
    }
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
    schedule_Priority = GetPDTSubtableReschedulePriority(sub_table);

    (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, schedule_Priority);
}


/*******************************************************************************
 *
 *  Function Name : EnableServicePDT
 *  Description   : Request the acquisition of the PDT with given parameters.
 *
 *  Parameters    : TABLE *self, USHORT section_PID, UBYTE table_id,
 *                    USHORT table_id_extension, SUB_TABLE_HANDLE *sub_table_handle,
 *                    XCONNECTION xconnection
 *  Changes       : table_pdt, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServicePDT(TABLE *self,
                               USHORT section_PID,
                               const SUB_TABLE_ID *sub_table_id,
                               SUB_TABLE_HANDLE *sub_table_handle,
                               XCONNECTION xconnection,
                               BOOLEAN ComnXConnBased)
{
    SUB_TABLE *sub_table;
    STATUS status = OK;
    TRANSPORT_REF transport_ref;


    if (XCGetCurrentTransportRef(xconnection, &transport_ref) == OK)
    {
         if((ActionStopSIAcquire(self,&transport_ref) != OK) &&
                                              (section_PID != PID_CAT))
         {
             return NOT_OK;
         }
    }

    PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServicePDT",
        "tsid [%d], NID [%d], section_PID [0x%x], table_id [0x%x]",
        transport_ref.transport_stream_id, transport_ref.original_network_id, section_PID, sub_table_id->table_id));

    sub_table = GetPdtSubTable(self, sub_table_id, xconnection,section_PID);

    if (sub_table == NULL)
    {
        sub_table = (*free_pdt_sub_tables.Pop)(&free_pdt_sub_tables);
        if (sub_table != NULL)
        {
            AssocSubTableToHandle(sub_table, sub_table_handle, ((SUB_TABLE_PDT *)sub_table)->sub_table_handle);
            /*
            st_extensions.table_id_extension_1;
            st_extensions.sub_table_id_mask;
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
            */
            sub_table->table_id_extension_1 = sub_table_id->table_id_extensions.extension_1;
            sub_table->table_id_extension_2 = sub_table_id->table_id_extensions.extension_2;
            sub_table->table_id_extension_3 = sub_table_id->table_id_extensions.extension_3;
            sub_table->type = sub_table_id->sub_table_id_mask;
            sub_table->version_number = 0;
            ((SUB_TABLE_PDT *)sub_table)->PID = section_PID;
            ((SUB_TABLE_PDT *)sub_table)->table_id = sub_table_id->table_id;

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
            if(sub_table_id->req_type == ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS)
            {
                ((SUB_TABLE_PDT *)sub_table)->req_type = sub_table_id->req_type;
                ((SUB_TABLE_PDT *)sub_table)->filter_params.control= sub_table_id->filter_params.control;
                ((SUB_TABLE_PDT *)sub_table)->filter_params.timeout = sub_table_id->filter_params.timeout;
                memcpy(((SUB_TABLE_PDT *)sub_table)->filter_params.value, sub_table_id->filter_params.value, DEMUX_SECT_FILTER_CONFIG_LENGTH);
                memcpy(((SUB_TABLE_PDT *)sub_table)->filter_params.mask, sub_table_id->filter_params.mask, DEMUX_SECT_FILTER_CONFIG_LENGTH);
                memcpy(((SUB_TABLE_PDT *)sub_table)->filter_params.mode, sub_table_id->filter_params.mode, DEMUX_SECT_FILTER_CONFIG_LENGTH);
            }
            else
            {
                ((SUB_TABLE_PDT *)sub_table)->req_type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;
                memset(&(((SUB_TABLE_PDT *)sub_table)->filter_params), 0, sizeof(SECTION_FILTER_REQ_PARAMS));
            }
#endif
/* END_IRIS_DATA_PDT */

#ifdef XCONN_BASED_PDT
			if(xconnection == XCONNECTION_INVALID)
              ((SUB_TABLE_PDT *)sub_table)->ComnXConnBased = TRUE;
			else
			  ((SUB_TABLE_PDT *)sub_table)->ComnXConnBased = FALSE;
#else

		    ((SUB_TABLE_PDT *)sub_table)->ComnXConnBased = ComnXConnBased;
#endif


            (*((SUB_TABLE_PDT *)sub_table)->class->SetXconnection)(sub_table, xconnection);
            AddSubTable(self, sub_table);
            (*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
        }
        else
        {
            PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableServicePDT", "Error in enabling Sub Table!!"));
            status = PDT_MAX_SUB_TABLES_ENABLED;
        }
    }
    else
    {
        AssocSubTableToHandle(sub_table, sub_table_handle, ((SUB_TABLE_PDT *)sub_table)->sub_table_handle);
        if (SubTableComplete(sub_table))
        {
            PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableServicePDT",
                "AssocSubTableToHandle SubTableComplete sub_table_handle [0x%x]", sub_table_handle));

            sub_table_handle->id |= SUB_TABLE_AVAILABLE;
            if (sub_table_handle->FnSTAvailable)
            {
                sub_table_handle->FnSTAvailable((HANDLE)sub_table_handle->id);
            }
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : DisableServicePDT
 *  Description   : Disable acquisition of PDT with given parameters
 *
 *  Parameters    : TABLE *self, SUB_TABLE_HANDLE *sub_table_handle
 *  Changes       : table_pdt, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServicePDT(TABLE *self, SUB_TABLE_HANDLE *sub_table_handle)
{
    SUB_TABLE *sub_table;
    STATUS status = PDT_SUB_TABLE_NOT_ENABLED;

    /* sub_table = GetPdtSubTable(self, table_id, table_id_extension); */
    sub_table = sub_table_handle->sub_table;
    if (sub_table != NULL)
    {
        if (ReleaseSubTableFromHandle(((SUB_TABLE_PDT *)sub_table)->sub_table_handle, sub_table_handle) ==
            FREE_OF_DEPENDENCIES)
        {
            PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableServicePDT ",
                "ReleaseSubTableFromHandle sub_table_handle [0x%x], table_id [0x%x], PID [0x%x]",
                sub_table_handle, ((SUB_TABLE_PDT *)sub_table)->table_id,((SUB_TABLE_PDT *)sub_table)->PID));

            RemoveThisSubTable(NULL, sub_table);
            (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
            (*sub_table->class->FreeSections)(sub_table);
             /* CQ486384: CAT requires special handling because CAT needs to be collected irrespective
                           of HOME/ UNKNOWN Networks. But other tables like FECM can only be scheduled
                           in HOME Network only. ST_NO_SI_ACQUIRE is set for those sub tables when
                           box tunes to UNKNOWN network and is not reset properly when cancelling
                           the requests for those sub tables. Now, the reset of ST_NO_SI_ACQUIRE
                           is done for all subtables while freeing them  */
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            (*free_pdt_sub_tables.Push)(&free_pdt_sub_tables, sub_table);
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : GetPdtSubTable
 *  Description   : Find PDT which has table_id and table_extension given
 *                  in the xconnection passed as parameter.
 *
 *  Parameters    : TABLE *self, onst SUB_TABLE_ID *sub_table_id, XCONNECTION xconnection
 *  Changes       :
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE *GetPdtSubTable(TABLE *self,
                                 const SUB_TABLE_ID *sub_table_id,
                                 XCONNECTION xconnection,
                                 USHORT section_PID)
{
    SUB_TABLE *sub_table;

    for (
        sub_table = (*self->class->GetFirstSubTable)(self, xconnection);
        sub_table != NULL;
        sub_table = (*sub_table->class->GetNextXlink)(sub_table)
    )
    {
        if (((((SUB_TABLE_PDT *)sub_table)->table_id == sub_table_id->table_id) &&
            (((SUB_TABLE_PDT *)sub_table)->table_id != TID_SCTE_35_RULE_SPLICE)&&
            (sub_table->type == sub_table_id->sub_table_id_mask))
/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
            || ((((SUB_TABLE_PDT *)sub_table)->table_id == TID_SCTE_35_RULE_SPLICE) &&
               (sub_table->type == sub_table_id->sub_table_id_mask) &&
               (((SUB_TABLE_PDT *)sub_table)->PID == section_PID))
#endif
/* END_IRIS_DATA_PDT */
            )
        {
            switch (sub_table_id->sub_table_id_mask)
            {
                case EXTENSIONS_123:
                        if (sub_table->table_id_extension_3 != sub_table_id->table_id_extensions.extension_3)
                            continue; /* not a match -> get next sub-table */
                case EXTENSIONS_12:
                        if (sub_table->table_id_extension_2 != sub_table_id->table_id_extensions.extension_2)
                            continue; /* not a match -> get next sub-table */
                case EXTENSIONS_1:
                        if (sub_table->table_id_extension_1 != sub_table_id->table_id_extensions.extension_1)
                            continue; /* not a match -> get next sub-table */
                case EXTENSIONS_NONE:
                    break; /* sub-table found -> break from switch */
                default:
                    return NULL;
            }
            break; /* break from loop */
        }
    }

    return sub_table;
}


/*******************************************************************************
 *
 *  Function Name : GetPdtTableId
 *  Description   : Get table_id of given PDT subtable.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE GetPdtTableId(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
       a common signature for the GetTableId functions. */

    return (((SUB_TABLE_PDT *)sub_table)->table_id);
}


/*******************************************************************************
 *
 *  Function Name : GetPdtPid
 *  Description   : Get PID of given sub-table.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
static USHORT GetPdtPid(SUB_TABLE *self)
{
    return (((SUB_TABLE_PDT *)self)->PID);
}

/*******************************************************************************
 *
 *  Function Name : CORE_LockSISubTable
 *  Description   : Provides exclusive read/write access to all sections
 *                  comprising a sub-table. Subtable sections updates that
 *                  appear in the transport stream are ignored until the
 *                  subtable is unlocked.
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE *CORE_LockSISubTable(HANDLE subtable_tag)
{
    SECTION *section;
    SUB_TABLE *subtable;
    SUB_TABLE_HANDLE *sub_handle;

#ifdef ENABLE_NWFILE_PLAYBACK
    if( (!SubTablePlayback(subtable_tag)) && (IsNwfPbkSubTable(subtable_tag) == FALSE) )
#else /* !ENABLE_NWFILE_PLAYBACK */
    if(!SubTablePlayback(subtable_tag))
#endif /* ENABLE_NWFILE_PLAYBACK */
    {
        sub_handle = DerefHandle(subtable_tag);

        if (sub_handle != NULL)
        {
            if ((subtable = sub_handle->sub_table) != NULL)
            {
                if ((*subtable->class->Lock)(subtable, 30 /* need to #define this */))
                {
                    section = GetFirstSection(subtable);
                    if (section != NULL)
                    {
                        switch (subtable->parent->type)
                        {
                            case PDT:
                                ((SUB_TABLE_PDT *)subtable)->section_ptr = section;
                            break;

                            case EIT_PF:
                                ((SUB_TABLE_EIT_PF *)subtable)->section_ptr = section;
                            break;

                            default:
                            break;
                        }
                        return (section->class->GetSectionData(section));
                    }

                    subtable->class->Unlock(subtable);
                }
            }
        }

        /* if we get this far something has gone wrong */
        return NULL;
    }
#ifdef ENABLE_NWFILE_PLAYBACK
    else if(IsNwfPbkSubTable(subtable_tag) == TRUE)
    {
        return(LockNwfPbkSISubTable(subtable_tag));
    }
#endif /* ENABLE_NWFILE_PLAYBACK */
    else
    {
        return(LockSISubTablePlayback(subtable_tag));
    }
}


/*******************************************************************************
 *
 *  Function Name : CORE_UnlockSISubTable
 *  Description   : Reverses the action of a previous call of CORE_LockSISubTable
 *                  by removing the lock estblished on the sections of the
 *                  identified subtable. By unlocking the subtable, sections
 *                  buffered in RAM will be replaced with newer versions of the
 *                  same sections as they become available in the transport
 *                  stream.
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void CORE_UnlockSISubTable(HANDLE subtable_tag)
{
#ifdef ENABLE_NWFILE_PLAYBACK
    if( (!SubTablePlayback(subtable_tag)) && (IsNwfPbkSubTable(subtable_tag) == FALSE) )
#else /* !ENABLE_NWFILE_PLAYBACK */
    if(!SubTablePlayback(subtable_tag))
#endif /* ENABLE_NWFILE_PLAYBACK */
    {
        SUB_TABLE_HANDLE *sub_handle = DerefHandle(subtable_tag);
        SUB_TABLE *sub_table;

        if (sub_handle != NULL)
        {
            if ((sub_table = sub_handle->sub_table) != NULL)
            {
                sub_table->class->Unlock(sub_table);
            }
        }
    }
#ifdef ENABLE_NWFILE_PLAYBACK
    else if(IsNwfPbkSubTable(subtable_tag) == TRUE)
    {
        UnlockNwfPbkSISubTable(subtable_tag);
    }
#endif /* ENABLE_NWFILE_PLAYBACK */
    else
    {
        UnlockSISubTablePlayback(subtable_tag);
    }
}


/*******************************************************************************
 *
 *  Function Name : CORE_NextSISubTableSection
 *  Description   : Provides read/write access to consecutive sections
 *                  comprising a subtable.
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : UBYTE*
 *
 ******************************************************************************/
UBYTE *CORE_NextSISubTableSection(HANDLE subtable_tag)
{
/* why couldn't we pass a UBYTE* section in then cast
   and do secton->next? rather than having to add another
   section pointer to each subtable we want to allow this
   function to be used on?
   Then we could make a new fn' CORE_GetSectionData()...*/
    if (!SubTablePlayback(subtable_tag))
    {
        SUB_TABLE_HANDLE *sub_handle = DerefHandle(subtable_tag);
        SUB_TABLE *subtable;
        SECTION *next_section;
        UBYTE *section_data = NULL;

        if (sub_handle != NULL)
        {
            subtable = sub_handle->sub_table;
            /* only allow next section advancement on PDT / EIT PF subtable access only */
            if (subtable != NULL)
            {
                switch (subtable->parent->type)
                {
                    case PDT:
                        {
                            SUB_TABLE_PDT *pdt_subtable = (SUB_TABLE_PDT*)subtable;

                            if((*pdt_subtable->class->Lock)((SUB_TABLE *)pdt_subtable,30))
                            {
                                if (pdt_subtable->section_ptr != NULL)
                                {
                                    next_section = pdt_subtable->section_ptr->class->GetNextSection(pdt_subtable->section_ptr);
                                    if (next_section != NULL)
                                    {
                                        pdt_subtable->section_ptr = next_section;
                                        section_data = next_section->class->GetSectionData(next_section);
                                    }
                                }
                                (*pdt_subtable->class->Unlock)((SUB_TABLE *)pdt_subtable);
                                return section_data;
                            }
                        }
                        break;

                    case EIT_PF:
                        {
                            SUB_TABLE_EIT_PF *pf_subtable = (SUB_TABLE_EIT_PF*)subtable;

                            if((*pf_subtable->class->Lock)((SUB_TABLE *)pf_subtable,30))
                            {
                                if (pf_subtable->section_ptr != NULL)
                                {
                                    next_section = pf_subtable->section_ptr->class->GetNextSection(pf_subtable->section_ptr);
                                    if (next_section != NULL)
                                    {
                                        pf_subtable->section_ptr = next_section;
                                         section_data = next_section->class->GetSectionData(next_section);
                                    }
                                }
                                (*pf_subtable->class->Unlock)((SUB_TABLE *)pf_subtable);
                                return section_data;
                            }
                        }
                        break;

                    default:
                        break;
                }
            }
        }
        /* failed to obtain next section - table remains locked */
        return NULL;
    }
    else
    {
        return(NextSISubTableSectionPlayback(subtable_tag));
    }
}

/*******************************************************************************
 *
 *  Function Name : PdtMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *                : The function simply checks to see if the table id is found
 *                : in the range of private table id's.
 *                :
 *                : NOTE:
 *                : If we define a specific private table as a full table
 *                : class this function will have to be updated to know which
 *                : table_id's are defined as classes of their own.  For example
 *                : if we defined a FECM class then we would have to remove the
 *                : FECM table id from the if comparison below where we compare
 *                : the table id to the range of private table id's. An
 *                : alternative to this is to ensuring that the match for
 *                : private table is last in all of the table class matches in
 *                : DBM_GetTableFromTidPid(), and is last element in any linked
 *                : table lists.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *PdtMatchTableId(USHORT table_id)
{
    if((table_id >= MIN_USER_TABLE_ID) &&
       (table_id <= MAX_USER_TABLE_ID))
    {
        return((TABLE*)&table_pdt);
    }

    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : CheckForAndInitPdtSubTable
 *  Description   : This function checks to see if it is a PDT subtable and if
 *                : it is initialises the extra private data that PDT subtables have.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : UBYTE table_id
 *                : USHORT pid
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/

void CheckForAndInitPdtSubTable(SUB_TABLE *sub_table, UBYTE table_id, USHORT pid)
{
    SUB_TABLE_PDT *pdt_sub_table = (SUB_TABLE_PDT *)sub_table;


    /* is this a PDT subtable? */
    if (PdtMatchTableId(table_id) != NULL)
    {
        /* yes, so init private data members */
        pdt_sub_table->table_id = table_id;
        pdt_sub_table->PID = pid;
    }

}

/*******************************************************************************
 *
 *  Function Name : ScheduleTablePDT
 *  Description   : This function schedules the private data table,
 *                : Based on the variable ComnXConnBased to schedules in common
 *                   Xconnection or Xconectio based.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
void ScheduleTablePDT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TRANSPORT_REF transport_ref;

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    SUB_TABLE_PDT *pdt_sub_table = NULL;
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

    (void)CurrentTransportReference(&transport_ref, xconnection);

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if(ActionStopSIAcquire(self,&transport_ref) != OK)
        {
            SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
        else
        {
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
        pdt_sub_table = (SUB_TABLE_PDT *)sub_table;
        if((pdt_sub_table->ComnXConnBased) == TRUE)
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
        {
            if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
            {
                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
            }
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : DescheduleTablePDT
 *  Description   : This function schedules the private data table,
 *                : Based on the variable ComnXConnBased to schedules in common
 *                   Xconnection or Xconectio based.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
void DescheduleTablePDT(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    SUB_TABLE_PDT *pdt_sub_table = NULL;
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
        pdt_sub_table = (SUB_TABLE_PDT *)sub_table;
        if((pdt_sub_table->ComnXConnBased) == TRUE)
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
        {
            if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
            {
                (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
            }
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : DerefAndValidateHandle
 *  Description   : Function to dereference and validate the sub table handle.
 *
 *  Parameters    : HANDLE AuxData_Handle
 *                : XCONNECTION xconnection
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
BOOLEAN DerefAndValidateHandle(HANDLE AuxData_Handle, XCONNECTION xconnection)
{
    SUB_TABLE_HANDLE *sub_handle = DerefHandle(AuxData_Handle);

    return (sub_handle->sub_table->xconnection == xconnection)?(TRUE) : (FALSE) ;
}
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : CORE_GetXconnectionBySubTableHandle
 *  Description      : Get Xconnection By Sub TableHandle
 *
 *  Parameters      : subtable_tag- subtable
 *  Changes          : none
 *  Returns            : ULONG
 *
 ******************************************************************************/
#if defined (VG_SESSION_SUPPORT) || defined (ENABLE_DAI_PDT_SUPPORT)
ULONG CORE_GetXconnectionBySubTableHandle (HANDLE subtable_tag)
{
   SUB_TABLE *subtable;
   SUB_TABLE_HANDLE *sub_handle;
   ULONG xconnection = INVALID_XCONNECTION;

   sub_handle = DerefHandle(subtable_tag);

   if (sub_handle != NULL)
   {
      if ((subtable = sub_handle->sub_table) != NULL)
      {
         xconnection = GetXconnectionSubTable(subtable);
      }
   }
   return xconnection;
}
#endif /*VG_SESSION_SUPPORT || ENABLE_DAI_PDT_SUPPORT*/

/*******************************************************************************
 *
 *  Function Name : GetPDTSubtableReschedulePriority
 *  Description  : Resechedule the subtable priority
 *
 *  Parameters      : sub_table - subtable of current table
 *  Returns            : UBYTE schedule_Priority
 *
 ******************************************************************************/
static UBYTE GetPDTSubtableReschedulePriority(SUB_TABLE *sub_table)
{
    UBYTE schedule_Priority = NORMAL_PRIORITY;

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
    if(sub_table != NULL)
    {
        switch(((SUB_TABLE_PDT *)sub_table)->table_id)
        {
            case TID_SCTE_35_RULE_SPLICE:
            case TID_TMS_PAM:
            schedule_Priority = SYSTEM_PRIORITY;
                break;
            default:
                schedule_Priority = NORMAL_PRIORITY;
                break;
        }
    }
#endif
/* END_IRIS_DATA_PDT */

    return schedule_Priority;
}

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
/*******************************************************************************
 *
 *  Function Name : FreePDTSubtableSections
 *  Description  : Free subtable sections
 *
 *  Parameters      : sub_handle - subtable handle
 *  Returns            : STATUS free_Section_Status - OK/NOT_OK
 *
 ******************************************************************************/
STATUS FreePDTSubtableSections(SUB_TABLE_HANDLE *sub_handle)
{
    SUB_TABLE *subtable;
    STATUS status = NOT_OK;

    if (sub_handle != NULL)
    {
        if((subtable = sub_handle->sub_table) != NULL)
        {
            if ((*subtable->class->Lock)(subtable,0))
            {
                if(subtable->section != NULL)
                {
                    (*subtable->class->FreeSections)(subtable);
                    status = OK;
                }
                (*subtable->class->Unlock)(subtable);
            }
        }
    }
    return status ;
}
#endif
/* END_IRIS_DATA_PDT */
