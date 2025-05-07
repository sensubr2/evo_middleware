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
*  Task/Module Name    :  DBManager:
*  File Name           :  sctesub_st.c
*  Author              :  Akash R
*  Originated          :  30/04/12
*  Description         :  SCTE-27 subtable methods.
*
*****************************************************************************/
/* ANSI includes */

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "device.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"
#include "enqutils.h"
#include "subevent.h"
#include "sctesub.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "sctesub_st.h"

static void SubTableSectionAcquiredSCTE( SUB_TABLE *self, BOOLEAN new_version,
                                         SECTION *section, XCONNECTION xconnection );
static void AcquisitionParamsSCTE( SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);

BOOLEAN HandleSectionScte(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);


const SUB_TABLE_CLASS_SCTE_SUB sub_table_class_scte_sub =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParamsSCTE,
    SubTableSectionAcquiredSCTE,
    SubTableStatus,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionSubTable,    /* xconn is stored in the sub_table */
    GetXconnectionSubTable, /* xconn is read form sub_table */
    GetNextXlink
};

/*******************************************************************************
*
*  Function Name :  SubTableSectionAcquiredSCTE
*  Description   :  Stub - for class maintaining purpose
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void SubTableSectionAcquiredSCTE( SUB_TABLE *self, BOOLEAN new_version,
                                         SECTION *section, XCONNECTION xconnection)
{
    self = self;
    new_version = new_version;
    section = section;
    xconnection = xconnection;
}

/*******************************************************************************
*
*  Function Name :  AcquisitionParamsSCTE
*  Description   :  To the acquisition parameters related to the given subtable
*  Parameters    :  sub_table
*  Changes       :  timeout
*                   acquisition_params
*  Returns       :  None
*
******************************************************************************/
static void AcquisitionParamsSCTE(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;
    *timeout = (*self->parent->class->GetTimeout)(self->parent, self);
    acquisition_params->pid = (*self->parent->class->GetPid)(self);

    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;
    acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
}

/*******************************************************************************
*
*  Function Name :  SCTE_SEC_SecArrived
*  Description   :  Handler function to parse the incoming section acquired event
*                   obtained from HDI. In this case, the event will be sent to
*                   SUB_TASK, but since SUB_TASK doesnt know how to dereference
*                   the HDI event, we need a function inside DBM to do the job
*  Parameters    :  void*
*  Changes       :
*  Returns       :  None
*
******************************************************************************/
UBYTE* SCTE_GetData( void* msg )
{
    HDI_PL_SECTION_ACQUIRED_XT *payload = (HDI_PL_SECTION_ACQUIRED_XT*)msg;
    SECTION *section = NULL;
    UBYTE *section_data = NULL;

    section = (SECTION *)payload->section_buffer_id;

    if ( section != NULL )
    {
        section_data = (*section->class->GetSectionData)(section);
    }

    return ( section_data );
}

/*******************************************************************************
*
*  Function Name :  SCTE_FreeBuffer
*  Description   :  Wrapper function to call FreeSectionBuffer.
*
*  Parameters    :  void*
*  Changes       :
*  Returns       :  None
*
******************************************************************************/

void SCTE_FreeBuffer( void* msg )
{
    HDI_PL_SECTION_ACQUIRED_XT *payload = (HDI_PL_SECTION_ACQUIRED_XT*)msg;
    SECTION *section = NULL;

    section = (SECTION *)payload->section_buffer_id;

    if ( section != NULL )
    {
        FreeSectionBuffer(section );
    }
}

/*******************************************************************************
 *
 *  Function Name :  CheckSCTESection
 *  Description   :  This function shall be called from OSQPostToCore() to decide
 *                   to which task the incoming section event must be posted.
 *
 *  Parameters    :  void*
 *  Changes       :  None
 *  Returns       :  OK                  - If the section is identified as SCTE27
 *                                         section & it is required.
 *                   ILLEGAL_PARAMETER   - If the section doesnt belong SCTE27
 *
 ******************************************************************************/
STATUS CheckSCTESection(void* msg )
{
    HDI_PL_SECTION_ACQUIRED_XT *pld = (HDI_PL_SECTION_ACQUIRED_XT *)msg;
    UBYTE *section_data = NULL;
    STATUS ret_status = ILLEGAL_PARAMETER;
    SECTION* section = NULL;


    if ( pld != NULL )
    {
        section = (SECTION *)pld->section_buffer_id;

        if ( section != NULL )
        {
            section_data = (UBYTE *)((*section->class->GetSectionData)(section));
        }

        if ( ( section_data != NULL ) &&
             ( section_data[TABLE_ID_OFFSET] == TID_SCTE_SUB ) )
        {
            ret_status = OK;
        }
    }

    return ( ret_status );
}

/*******************************************************************************
 *
 *  Function Name : HandleSectionScte
 *  Description   : Checks for incoming SCTE section whether required/not.
 *  Parameters    : void *msg
 *  Changes       : none
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN HandleSectionScte(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev)
{
    BOOLEAN is_required = TRUE;

#ifdef ENABLE_SCTE_SUBTITLES
    if (OK != CheckSCTESection(pld))
    {
        is_required = FALSE;
    }
#endif

    if (TRUE == is_required)
    {
        *event = SUB_EV_QUEUE;
        *dest_id = SUB_TASK;
        *msg_ev = SUB_EV_SCTE_SECTION_ACQUIRED;
    }

    return is_required;
}

