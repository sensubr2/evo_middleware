/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 4.5
*  Task/Module Name    :    Database Manager
*  File Name           :    eitpfo_st.c
*  Author              :    Goutham J
*  Originated          :    12-02-2009
*
*  Description         :    EITPF Others specific subtable functions.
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
#include "hdievent.h"

#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidbm.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "coredbg.h"
#include "enqutils.h"
#include "cmi_cmm.h"
#include "coretask.h"
#include "sienq.h"
#include "si_nq.h"
#include "ts_db.h"
#include "svc_db.h"
#include "xconn.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "filtctl.h"
#include "eitscan.h"
#include "eitsc.h"
#include "eitsc_st.h"
#include "eitpfo_st.h"
#include "eitpfo_tb.h"

/* Sub table class functions*/
static void SubTableSectionAcquiredEITPFO(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void AcquisitionParamsEITPFO(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);

/*Functions for open filter subtable*/
static void SubtableSectionAcquiredEITPFOGlobal(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);

/*Functions for handling the EITPFO sections */
BOOLEAN HandleSectionEitpfo(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);
static BOOLEAN EitpfoIsSectionRequired(SUB_TABLE *sub_table, UBYTE *sec_data);
static BOOLEAN EITPFOSectionMatch(SVC_DATA_EITPFO *svc_data, EIT_SEC_IDENTITY *sec_identity);

/*Function to set the section filter params*/
static void COREEITPFOFillSectionNumberMask(UBYTE *val, UBYTE *mask, UBYTE *mode, UBYTE table_id);


const SUB_TABLE_CLASS_EIT_PFO sub_table_class_eit_pfo =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParamsEITPFO,
    SubTableSectionAcquiredEITPFO,
    SubTableStatus,
    FreeSectionsEITPFO,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionCommon,
    GetXconnectionCommon,
    GetNextSubTable
};

/*******************************************************************************
 *
 *  Function Name : CopySectionToCMM
 *  Description   : This function copies section structure and section data from
 *                : section buffer and stores it into CMM memory. Also returns pointer
 *                : to CMM where the section is stored.
 *  Parameters    : SECTION *section - Pointer to section buffer
 *
 *  Changes       :
 *  Returns       : SECTION* - Pointer to CMM.
 *
 ******************************************************************************/
static SECTION* CopySectionToCMM(SECTION *section)
{
    USHORT      buffer_size = 0;
    USHORT      section_size = 0;
    UBYTE       *section_data = NULL;
    SECTION     *cmm_section = NULL;

    /* Get the section size */
    section_data = (*section->class->GetSectionData)(section);
    /* CQ 1477442: MiniGuide feature */
    section_size = (((section_data[1] & SI_LOWER_NIBBLE_MASK) * BYTE_OFFSET) + section_data[2] + 
        ((BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3 + BITS_SECTION_LENGTH) >> BITS_TO_BYTES)); /* Header added */
    /* Total memory to be allocated = section data size + section structure size */
    buffer_size = section_size + sizeof(SECTION);

    cmm_section = (SECTION *)PseudoMalloc(buffer_size);
    if (cmm_section != NULL)
    {
        /* Copy whole section data including section structure */
        (void)memcpy((void *)cmm_section, (void*)section, buffer_size);
    }
    return (cmm_section);
}


/* CQ 1477442: MiniGuide feature */
/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredEITPFO
 *  Description   : Processes the arrival of an EITPFO section.
 *                  Copies the section buffer to CMI memory keeping section
 *                  data structure design intact.
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SubTableSectionAcquiredEITPFO(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    /* the parameter xconnection is unused here
     as EIT-PFO has no concept of X-Connections */
    UBYTE       new_version_number = 0;
    SECTION     *cmm_section = NULL;
#ifdef EITPFO_TEST_ROUTINE
    UBYTE       *section_data = NULL;
#endif

    if (self->type == EXTENSIONS_NONE)
    {
        SubtableSectionAcquiredEITPFOGlobal(self, new_version, section, xconnection);
        return;
    }
    if (new_version)
    {
        if (section != NULL)
        {
#ifdef EITPFO_TEST_ROUTINE
            section_data = (*section->class->GetSectionData)(section);
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableSectionAcquiredEITPFO","Tableid[%x] Service[%d, %d, %d] Section[%d]",
            section_data[0],((section_data[3]*BYTE_OFFSET)+section_data[4]), ((section_data[8]*BYTE_OFFSET)+section_data[9]),
                ((section_data[10]*BYTE_OFFSET)+section_data[11]), section_data[6]));
#endif
            
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableSectionAcquiredEITPFO","sec cnt: %d\n",
                                    self->section_count));
            if((*self->class->GetXconnection)(self) == xconnection)
            {
                if(STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
                {
                    if (STATUS_SET(self->status, ST_UPDATING))
                    {
                        FreeSectionsEITPFO(self);
                        (void)(*self->class->Unlock)(self);
                        RESET_STATUS(self->status, ST_UPDATING);
                    }
                    else
                    {
                        RESET_STATUS(self->status, ST_NEW_VERSION);
                    }
                    (void) FreeSectionBuffer(section); /* moved out common for if and else case */
                    (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                    return;
                }
            }
            if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection, TRUE))
            {
                if((*self->class->GetXconnection)(self) == xconnection)
                {
                    if((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
                    {   /* parent table locked */
                        if (!STATUS_SET(self->status, ST_UPDATING))
                        {
                            SET_STATUS(self->status, ST_UPDATING);
                        }
                        if (STATUS_SET(self->status, ST_UPDATING))  /* parent table locked */
                        {
                            new_version_number = (*section->class->GetVersionNumber)(section);
                            if (!STATUS_SET(self->status, ST_EMPTY))
                            {
                                if (self->version_number != new_version_number)
                                {
                                    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableSectionAcquiredEITPFO","version mismatch Old Version[%d] New Version[%d]",
                                    self->version_number, new_version_number));
                                    self->version_number = new_version_number;
                                    FreeSectionsEITPFO(self);
                                }
                            }
                            else
                            {
                                self->version_number = new_version_number;
                            }
                            /* Since we can have EITPFO sections for many services, copy section to CMM instead of keeping
                             it in section buffer. Later free the section buffer. */
                            cmm_section = CopySectionToCMM(section);
                            if (cmm_section != NULL)
                            {
                                AddSection(self, cmm_section);
                            }
                            if (STATUS_SET(self->status, ST_COMPLETE))
                            {
                                RESET_STATUS(self->status, ST_UPDATING);
                                (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                            }
                        }
                        (void)(*self->class->Unlock)(self);
                    }
                }
            }
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableSectionAcquiredEITPFO","free section buffer called"));
            (void) FreeSectionBuffer(section);
        }
        else    /* no memory available for acquisition */
        {
            /* some memory freeing based upon priority */
        }
    }
    else    /* version unchanged */
    {
        if (STATUS_SET(self->status, ST_UPDATING))
        {
            RESET_STATUS(self->status, ST_UPDATING);
        }
        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
    }
}


/*******************************************************************************
 *
 *  Function Name : SubtableSectionAcquiredEITPFOGlobal
 *  Description   : Processes the arrival of a global EITPFO section.
 *                  
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void SubtableSectionAcquiredEITPFOGlobal(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    TID_EXTENSIONS  st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    SUB_TABLE       *sub_table = NULL;

    if (new_version)
    {
        if (section != NULL)
        {
            st_extensions.sub_table_id_mask = EXTENSIONS_123;
            (*section->class->GetSectionExtensions)(&st_extensions,section);
            sub_table = GetSubTable((TABLE*)self->parent, (TID_EXTENSIONS *)&st_extensions, xconnection);
            if (sub_table != NULL)
            {
                EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubtableSectionAcquiredEITPFOGlobal","st ext <%d %d %d>",
                    st_extensions.table_id_extension_1, st_extensions.table_id_extension_2, st_extensions.table_id_extension_3));
                SubTableSectionAcquiredEITPFO(sub_table, new_version, section, xconnection);
            }
            else
            {
                (void) FreeSectionBuffer(section);
            }
        }
    }
    else/* version unchanged */
    {
        if (section != NULL)
        {
            (void) FreeSectionBuffer(section);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsEITPFO
 *  Description   : Sets the acqusition params for the eitpfo sub table
 *                  
 *  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params
 *                  USHORT *timeout
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void AcquisitionParamsEITPFO(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    UBYTE table_id = INVALID_TABLE_ID;
    AcquisitionParams(self, acq_params, timeout);

    if(( TRUE == IsEITPFOOpenFilterMonitoringEnabled()) &&
       (EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING == EITPFOGetGlobalSubtableState()) && 
       (self->type == EXTENSIONS_NONE))
    {
        table_id = (*self->parent->class->GetTableId)(self->parent, self);
        acq_params->type = ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS;
        acq_params->params.sec_filt.control_word = DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;
        acq_params->params.sec_filt.pid = (*self->parent->class->GetPid)(self);
        acq_params->params.sec_filt.value[0] = table_id;
        acq_params->params.sec_filt.mask[0]  = 0xFF;
        acq_params->params.sec_filt.mode[0] = 0x00;
        COREEITPFOFillSectionNumberMask(&acq_params->params.sec_filt.value[4],
                                 &acq_params->params.sec_filt.mask[4],
                                 &acq_params->params.sec_filt.mode[4],
                                 table_id);
    }
}


/*******************************************************************************
*
*  Function Name : HandleSectionEitpfo
*  Description   : Checks for incoming Eitpfo section whether required/not.
*  Parameters    : HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event
*                   UBYTE *dest_id, ULONG *msg_ev
*  Changes       : none
*  Returns       : BOOLEAN is_required
*
  ******************************************************************************/
 BOOLEAN HandleSectionEitpfo(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev)
 {
     BOOLEAN     is_required = TRUE;
     SECTION     *section = NULL;
     UBYTE       *sec_data = NULL;
     SUB_TABLE   *sub_table = NULL;
     /*lint -e717*/
    do
    {
        sub_table = GetSubTableFromRequestTag(pld->request_tag, pld->event_qualifier);
        if (NULL == sub_table)
        {
             is_required = FALSE;
             break;
        }
        section = (SECTION *)pld->section_buffer_id;
        sec_data = section->class->GetSectionData(section);
        is_required = EitpfoIsSectionRequired(sub_table, sec_data);
    }while(FALSE);
    /*lint +e717*/
    if (TRUE == is_required)
    {
        *event = DBM_EV_QUEUE;
        *dest_id = DBM_TASK;
        *msg_ev = HDI_EV_SECTION_ACQUIRED_XT;
    }
    return is_required;
}


/*******************************************************************************
 *
 *  Function Name : EitpfoIsSectionRequired
 *  Description   : Check whether incoming section required/not
 *  Parameters    : SUB_TABLE *sub_table, UBYTE *sec_data
 *  Changes       : None
 *  Returns       : BOOLEAN is_required
 *
 ******************************************************************************/
static BOOLEAN EitpfoIsSectionRequired(SUB_TABLE *sub_table, UBYTE *sec_data)
{
    BOOLEAN                     is_required = TRUE;
    STATUS                      status = NOT_OK;
    EIT_SEC_IDENTITY            eitpfo_sec_identity = {{0},0xFF, 0xFF, 0xFF};
    SVC_DATA_EITPFO             *svc_data_eitpfo = NULL;

    sub_table = sub_table; /*Remove pclint warning*/
    /*lint -e717*/
    do
    {
        EitExtractSectionIdentity(sec_data, &eitpfo_sec_identity);
        status = (*table_eit_pfo.svc_db->LocateItem)(table_eit_pfo.svc_db, (const SERVICE_REF *)&eitpfo_sec_identity.svc_ref,
        ((SVC_DATA **)((void **) &svc_data_eitpfo)));
        /*Discard the section which does not belong to the service list requested by the application,
         *hence not found in the database for eitpfo collection*/
        if (OK != status)
        {
            is_required = FALSE;
            break;
        }
        /*During initial acqusition version update is not allowed.If subtable is in updating state 
         *reject if the section is already collected*/
        if(EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION == EITPFOGetGlobalSubtableState())
        {
            if(STATUS_SET(svc_data_eitpfo->sub_table->status, ST_COMPLETE))
            {
                is_required = FALSE;
            }
            else if(STATUS_SET(svc_data_eitpfo->sub_table->status, ST_UPDATING))
            {
                if (svc_data_eitpfo->sub_table->version_number == eitpfo_sec_identity.ver_no)
                {
                    if(TRUE == EITPFOSectionMatch(svc_data_eitpfo, &eitpfo_sec_identity))
                    {
                        is_required = FALSE;
                    }
                }
                /*version update reject section*/
                else
                {
                    is_required = FALSE;
                }
            }
        }
        else/*EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING*/
        {
            /*During version monitoring if there is no version mismatch and sub table in updating state
             *reject if the section is already collected*/
            if (svc_data_eitpfo->sub_table->version_number == eitpfo_sec_identity.ver_no)
            {
                if(!STATUS_SET(svc_data_eitpfo->sub_table->status, ST_UPDATING))
                {
                    is_required = FALSE;
                }
                else
                {
                    if(TRUE == EITPFOSectionMatch(svc_data_eitpfo, &eitpfo_sec_identity))
                    {
                        is_required = FALSE;
                    }
                }
            }
        }
    }while(FALSE);
    /*lint +e717*/
    if(is_required == TRUE)
    {
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitpfoIsSectionRequired",
        "svc <%d %d %d> Existing ver %d Incoming ver %d sec cnt %d inc sec num %d",
        eitpfo_sec_identity.svc_ref.service_id, eitpfo_sec_identity.svc_ref.transport_stream_id,
        eitpfo_sec_identity.svc_ref.original_network_id,
        svc_data_eitpfo->sub_table->version_number, eitpfo_sec_identity.ver_no,
        svc_data_eitpfo->sub_table->section_count,
        eitpfo_sec_identity.section_number));
    }
    return is_required;
}


/*******************************************************************************
*
*  Function Name : EITPFOSectionMatch
*  Description   : Check for the section number match in the exsisting subtable DB
*
*  Parameters    : SVC_DATA_EITPFO *svc_data, EIT_SEC_IDENTITY *sec_identity
*  Changes       : none
*  Returns       : Boolean match
*
******************************************************************************/
static BOOLEAN EITPFOSectionMatch(SVC_DATA_EITPFO *svc_data, EIT_SEC_IDENTITY *sec_identity)
{
    UBYTE                   *section_data = NULL;
    SECTION                 *section = NULL;
    EIT_SEC_IDENTITY        svc_eitpfo_sec_identity= {{0},0xFF, 0xFF, 0xFF};
    BOOLEAN                 match = FALSE;

    section = svc_data->sub_table->section;
    if(section != NULL)
    {
        section_data = (*section->class->GetSectionData)(section);
        EitExtractSectionIdentity(section_data, &svc_eitpfo_sec_identity);
        if(svc_eitpfo_sec_identity.section_number == sec_identity->section_number)
        {
            match = TRUE;
        }
    }
    return match;
}


 /*******************************************************************************
 *
 *  Function Name : COREEITPFOFillSectionNumberMask
 *  Description   : Set Section Number Mask
 *
 *  Parameters    : UBYTE *val, UBYTE *mask, UBYTE *mode, UBYTE table_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void COREEITPFOFillSectionNumberMask(UBYTE *val, UBYTE *mask, UBYTE *mode, UBYTE table_id)
{
    /*Removal of pclint warnings*/
    val = val;
    mask = mask;
    mode = mode;
    table_id = table_id;
#ifdef EITPFO_OPEN_FILTER_MONITORING
    static UBYTE prev_actual_val = 0x00;
    static UBYTE prev_other_val = 0x00;

    *mask = 0xFF; /* All bits have to be considered */
    *mode = 0x00; /* Positively filtered */
    *val = 0x00; /* Acquire section 0 sections */
    /*Check if any subtable is in updating state. If so toggle the section acquisition mask*/
    switch(table_id)
    {
        case TID_EIT_PF_ACTUAL:
            if(table_eit_pfo.monitor_mask[0])
            {
                prev_actual_val ^= 0x01;  /* Toggle section value to acquire section 0 and 1 in alternate cycle*/
                *val = prev_actual_val;
            }
            else
            {
                prev_actual_val = *val; /*Restore the previous value*/
                table_eit_pfo.monitor_mask[0] = 0x01;/*Set the mask for actual sub table during monitoring*/
            }
            break;
#ifndef CORE_CONFIG_EITPFO_IN_ACTUAL_TID
        case TID_EIT_PF_OTHER:
            if(table_eit_pfo.monitor_mask[1])
            {
                prev_other_val ^= 0x01; /* Toggle section value to acquire section 0 and 1 in alternate cycle*/
                *val = prev_other_val;
            }
            else
            {
                prev_other_val = *val; /*Restore the previous value*/
                table_eit_pfo.monitor_mask[1] = 0x01;/*Set the mask for others sub table during monitoring*/
            }
        break;
#endif
        default:
            EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "COREEITPFOFillSectionNumberMask","Invalid table id %x\n", table_id));
        break;
    }
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "COREEITPFOFillSectionNumberMask","sec val: table id :%d %d\n", *val, table_id));
#endif /* EITPFO_OPEN_FILTER_MONITORING */
}


