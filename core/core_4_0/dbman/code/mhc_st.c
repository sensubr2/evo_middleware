/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager: MHC Sub-table
*  File Name           :  mhc_st.c
*  Author              :  Ramesh Babu P
*  Originated          :  18/12/08
*
*  Description         :  Intenal methods of MHC subtable. Only a few are
*                         different from the general sub_table methods.
*
******************************************************************************/
/*Ansi includes*/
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
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apimhc.h"
#include "apisvm.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "coredbg.h"
#include "mhcmwif.h"
#include "mhc_st.h"


static void SetMhcPid(SUB_TABLE *self, USHORT mhc_pid);
static void SetMhcTableId(SUB_TABLE *self, UBYTE mhc_table_id);
static void SetMhcTimeout(SUB_TABLE *self, ULONG timeout);
static void SetMhcUserTag(SUB_TABLE *self, ULONG user_tag);
static void SetMhcRequestHandle(SUB_TABLE *self, ULONG request_handle);
static void SetMhcSectionListener(SUB_TABLE *self, MHC_SECTION_LISTENER mhc_section_listener);
static void AcquisitionParamsMHC(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
static void SubTableSectionAcquiredMHC(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconection);
static void SetMhcOpenFilterMode(SUB_TABLE *self, BOOLEAN open_filter_enabled);
static void SetMhcControlledOpenFilterMode(SUB_TABLE *self, BOOLEAN controlled_open_filter_enabled);

extern SUB_TABLE *GetSubTableFromRequestTag(TAG request_tag, USHORT event_qualifier);

BOOLEAN IsControlledOpenFilteringEnabled(SUB_TABLE *self);

#ifdef ENABLE_ENC_SUPPORT
BOOLEAN IsOpenFilteringEnabled(SUB_TABLE *self);
BOOLEAN HandleSectionMHC(HDI_PL_SECTION_ACQUIRED_XT *pld, 
                           OS_EVENT **event, 
                           UBYTE *dest_id, 
                           ULONG *msg_ev);
#endif

/* service monitor mhc sub-table class instantiation */

const SUB_TABLE_CLASS_MHC sub_table_class_mhc =
{
  LockSubTable,
  UnlockSubTable,
  SetNextSubTable,
  GetNextSubTable,
  SetExtensions,
  GetExtensions,
  AllocationState,
  SubTableParams,
  AcquisitionParamsMHC,
  SubTableSectionAcquiredMHC,
  SubTableStatus,
  FreeSections,
  GetFirstSection,
  SetPriority,
  GetPriority,
  SetXconnectionSubTable,
  GetXconnectionSubTable,
  GetNextSubTable,
  SetMhcPid,
  SetMhcTableId,
  SetMhcTimeout,
  SetMhcUserTag,
  SetMhcRequestHandle,
  SetMhcSectionListener,
  SetMhcOpenFilterMode,
  SetMhcControlledOpenFilterMode
};


/*******************************************************************************
 *
 *  Function Name : SetMhcPid
 *  Description   : Set PID of MHC subtable
 *
 *  Parameters    : SUB_TABLE *self, USHORT mhc_pid
 *  Changes       : PID of given subtable.
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetMhcPid(SUB_TABLE *self, USHORT mhc_pid)
{
    ((SUB_TABLE_MHC *)self)->pid = mhc_pid;
}


/*******************************************************************************
 *
 *  Function Name : SetMhcTableId
 *  Description   : Set table ID of given subtable.
 *
 *  Parameters    : SUB_TABLE *self, UBYTE mhc_table_id
 *  Changes       : table_id of given subtable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetMhcTableId(SUB_TABLE *self, UBYTE mhc_table_id)
{
    ((SUB_TABLE_MHC *)self)->table_id = (UBYTE)mhc_table_id;
}


/*******************************************************************************
 *
 *  Function Name : SetMhcTimeout
 *  Description   : Set timeout of given subtable.
 *
 *  Parameters    : SUB_TABLE *self, ULONG timeout
 *  Changes       : timeout of given subtable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetMhcTimeout(SUB_TABLE *self, ULONG timeout)
{
    ((SUB_TABLE_MHC *)self)->timeout = timeout;
}


/*******************************************************************************
 *
 *  Function Name : SetMhcUserTag
 *  Description   : Set user tag of given subtable.
 *
 *  Parameters    : SUB_TABLE *self, ULONG user_tag
 *  Changes       : user_tag of given subtable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetMhcUserTag(SUB_TABLE *self, ULONG user_tag)
{
    ((SUB_TABLE_MHC *)self)->user_tag = user_tag;
}


/*******************************************************************************
 *
 *  Function Name : SetMhcRequestHandle
 *  Description   : Set request_handle of given subtable.
 *
 *  Parameters    : SUB_TABLE *self, ULONG request_handle
 *  Changes       : request_handle of given subtable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetMhcRequestHandle(SUB_TABLE *self, ULONG request_handle)
{
    ((SUB_TABLE_MHC *)self)->request_handle = request_handle;
}


/*******************************************************************************
 *
 *  Function Name : SetMhcSectionListener
 *  Description   : Set mhc section listener to given subtable.
 *
 *  Parameters    : SUB_TABLE *self, MHC_SECTION_LISTENER mhc_section_listener
 *  Changes       : section listener of given subtable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetMhcSectionListener(SUB_TABLE *self, MHC_SECTION_LISTENER mhc_section_listener)
{
    ((SUB_TABLE_MHC *)self)->mhc_section_listener = mhc_section_listener;
}
/*******************************************************************************
 *
 *  Function Name : SetMhcOpenFilterMode
 *  Description   : Set Open Filter flag of MHC subtable
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN open_filter_enabled
 *  Changes       : Updates open_filter_enabled.
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetMhcOpenFilterMode(SUB_TABLE *self, BOOLEAN open_filter_enabled)
{
    ((SUB_TABLE_MHC *)self)->open_filter_enabled = open_filter_enabled;
}

/*******************************************************************************
 *
 *  Function Name : SetMhcControlledOpenFilterMode
 *  Description   : Set Controlled Open Filter flag of MHC subtable
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN controlled_open_filter_enabled
 *  Changes       : Updates controlled_open_filter_enabled.
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetMhcControlledOpenFilterMode(SUB_TABLE *self, BOOLEAN controlled_open_filter_enabled)
{
    ((SUB_TABLE_MHC *)self)->controlled_open_filter_enabled = controlled_open_filter_enabled;
}



/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsMHC
 *  Description   : Get acquisition params of given subtable.
 *
 *  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void AcquisitionParamsMHC(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;
    SUB_TABLE_PARAMS sub_table_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;

    acquisition_params->pid = ((SUB_TABLE_MHC *)self)->pid;
    *timeout = ((SUB_TABLE_MHC *)self)->timeout;

    /* Added & moved for the more stringent HDI checks */
    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;

    if (self->version_number != MHC_INVALID_VERSION_NUMBER)
    {
        acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE_VERSION;
    }
    else
    {
        acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
    }

    if(IsControlledOpenFilteringEnabled(self))
    {                  
        acq_params->type = ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS;        
        acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
        (*self->class->SubTableParams)(self, &sub_table_params);
        acq_params->params.sec_filt.pid = ((SUB_TABLE_MHC *)self)->pid;
        acq_params->params.sec_filt.control_word = DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;            
        acq_params->params.sec_filt.value[0] = sub_table_params.table_id;            
        acq_params->params.sec_filt.mask[0] = 0xFF;
        /* open filter except for module 0 */
        acq_params->params.sec_filt.value[1] = 0;
        acq_params->params.sec_filt.value[2] = 0;
        acq_params->params.sec_filt.mask[1] = 0xFF;
        acq_params->params.sec_filt.mask[2] = 0xFF;            
        acq_params->params.sec_filt.mode[1] = 0xFF;
        acq_params->params.sec_filt.mode[2] = 0xFF;              
    }

}

/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredMHC
 *  Description   : Like normal type but with lock on adding section only
 *                      not waiting for sub table complete.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SubTableSectionAcquiredMHC(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    void* section_data;
    ULONG section_length;

    MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMHC", "MHC_DBG Section Acquired for Request handle :%d",
    ((SUB_TABLE_MHC *)self)->request_handle));

    if (new_version)
    {
        if (section != NULL)
        {
            if ((*section->class->TestCrcOk)(section, xconnection,TRUE))
            {
                if((*self->class->GetXconnection)(self) == xconnection)
                {
                    if(STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
                    {
                        if (STATUS_SET(self->status, ST_UPDATING))
                        {
                            RESET_STATUS(self->status, ST_UPDATING);
                        }
                        else
                        {
                            RESET_STATUS(self->status, ST_NEW_VERSION);
                        }
                        (void) FreeSectionBuffer(section);
                        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                        return;
                    }

                    if (!STATUS_SET(self->status, ST_UPDATING))
                    {
                        SET_STATUS(self->status, ST_UPDATING);
                    }

                    if (STATUS_SET(self->status, ST_UPDATING))
                    {
                        MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMHC", "MHC_DBG Section Acquired section 0x%X", section));

                        /* MHC Wants only Section Data so skip SECTION Struture header and give */
                        section_data = (void*)(section + 1);

                        /*NOTE: todo..extract lenght and replace dummy 0 value*/
                        section_length = 0;

                        if (((SUB_TABLE_MHC *)self)->mhc_section_listener != NULL)
                        {
                            (*((SUB_TABLE_MHC *)self)->mhc_section_listener)(
                                    ((SUB_TABLE_MHC *)self)->request_handle,
                                    0,
                                    ((SUB_TABLE_MHC *)self)->user_tag,
                                    section_data,
                                    section_length);
                        }
                        else
                        {
                            (void) FreeSectionBuffer(section);
                        }
                    }
                    else
                    {
                        MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMHC", "MHC_DBG Table Not in updating state free the section 0x%X", section));

                        (void) FreeSectionBuffer(section);
                    }
                }
                else/*xconnection didnt match*/
                {
                    (void) FreeSectionBuffer(section);
                }
            }
            else    /* crc failure */
            {
                MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE," SubTableSectionAcquiredMHC", "MHC_DBG CRC failed, free the section 0x%X", section));

                (void) FreeSectionBuffer(section);
            }
        }
        else    /* no memory available for acquisition */
        {
            MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMHC", "MHC_DBG Driver Section Memory NuLL"));
        }
    }
    else    /* version unchanged */
    {
        MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMHC", "MHC_DBG Version Unchanged"));

        if (STATUS_SET(self->status, ST_UPDATING))
        {
            RESET_STATUS(self->status, ST_UPDATING);
        }
        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
    }
}

BOOLEAN IsControlledOpenFilteringEnabled(SUB_TABLE *self)
{
   return (((SUB_TABLE_MHC *)self)->controlled_open_filter_enabled);
}

#ifdef ENABLE_ENC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : HandleSectionMHC
 *  Description   : 
 *  Parameters    : 
 *
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN HandleSectionMHC(HDI_PL_SECTION_ACQUIRED_XT *pld, 
                           OS_EVENT **event, 
                           UBYTE *dest_id, 
                           ULONG *msg_ev)
{
    SUB_TABLE   *sub_table = NULL;
    SECTION     *section = NULL;
    UBYTE *section_data = NULL;
    BOOLEAN is_handled = FALSE;
    BOOLEAN is_open_filter = FALSE;

    sub_table = GetSubTableFromRequestTag(pld->request_tag, pld->event_qualifier);

    if(sub_table == NULL)
    {
       /*Do  nothing */
       is_handled = TRUE;
    }
    else 
    {
       is_open_filter = IsOpenFilteringEnabled(sub_table);

        MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleSectionMHC", "OpenFilter:%d SubTable:0x%x", is_open_filter, sub_table));
       
        if(is_open_filter == TRUE)
        {
            is_handled = TRUE;

           /* Post the sections here */

            section = (SECTION *)pld->section_buffer_id;
            section_data = (*section->class->GetSectionData)(section);

            if (((SUB_TABLE_MHC *)sub_table)->mhc_section_listener != NULL)
            {
                (*((SUB_TABLE_MHC *)sub_table)->mhc_section_listener)(
                        ((SUB_TABLE_MHC *)sub_table)->request_handle,
                        MHC_SECTION_ACQUIRED,
                        ((SUB_TABLE_MHC *)sub_table)->user_tag,
                        section_data,
                        0); /* Length is anyways passed as part of section_data */
            }

        }
    }

     return is_handled;
}

BOOLEAN IsOpenFilteringEnabled(SUB_TABLE *self)
{
   return (((SUB_TABLE_MHC *)self)->open_filter_enabled);
}
#endif

