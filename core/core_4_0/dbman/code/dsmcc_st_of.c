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
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: DSM-CC Sub-table
*  File Name           :  dsmcc_st.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Intenal methods of DSMCC subtable. Only a few are
*                         different from the general sub_table methods.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:52:06  $
*
******************************************************************************/

#if defined(DSMCC_USED) && defined(CORE_DSMCC_OPEN_FILTER)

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

/* Intermodule includes */
#include "coredbg.h"
#include "enqutils.h"
#include "coretask.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "dsmccdbm_of.h"
#include "dsmcc_tb_of.h"
#include "dsmcc_st_of.h"
#include "schduler.h"

#define CLEAR_BIT(value, i) (value &= ~((UBYTE)(1 << i)))

static void SetDsmccPid(SUB_TABLE *self, USHORT dsmcc_pid);

static void SetDsmccTableId(SUB_TABLE *self, UBYTE dsmcc_msg_type);

static void SetDsmccTimeout(SUB_TABLE *self, USHORT timeout);

static void SetDsmccUpdate(SUB_TABLE *self, BOOLEAN update);

static void AcquisitionParamsDSMCC(SUB_TABLE *self, 
                                   ACQUISITION_PARAMETERS *acq_params, 
                                   USHORT *timeout);
                                          
static void DsmccSubTableSectionAcquired(SUB_TABLE *self, 
                                         BOOLEAN new_version, 
                                         SECTION *section, 
                                         XCONNECTION xconection);
                                                 
static void DsmccSectionAcquired(SUB_TABLE *self, 
                                 BOOLEAN new_version, 
                                 SECTION *section, 
                                 XCONNECTION xconnection);
                                       
static void AddDsmccSection(SUB_TABLE *self, SECTION *section);

static void DSMCCOpenFilterAcquisitionSectionAcquired(SUB_TABLE *self, 
                                                      BOOLEAN new_version, 
                                                      SECTION *section, 
                                                      XCONNECTION xconnection);

#ifdef CORE_DSMCC_OPEN_FILTER
static BOOLEAN DSMCCIsSectionRequired(SUB_TABLE *self, SECTION *section);

BOOLEAN HandleSectionDsmcc(HDI_PL_SECTION_ACQUIRED_XT *pld, 
                           OS_EVENT **event, 
                           UBYTE *dest_id, 
                           ULONG *msg_ev);

extern SUB_TABLE *GetSubTableFromRequestTag(TAG request_tag, USHORT event_qualifier);

#endif /* CORE_DSMCC_OPEN_FILTER */

/* service monitor dsmcc sub-table class instantiation */
const SUB_TABLE_CLASS_DSMCC sub_table_class_dsmcc =
{
  LockSubTable,
  UnlockSubTable,
  SetNextSubTable,
  GetNextSubTable,
  SetExtensions,
  GetExtensions,
  AllocationState,
  SubTableParams,
  AcquisitionParamsDSMCC,
  DsmccSubTableSectionAcquired,
  SubTableStatus,
  FreeSections,
  GetFirstSection,
  SetPriority,
  GetPriority,
  SetXconnectionSubTable,
  GetXconnectionSubTable,
  GetNextSubTable,      /* xconn independant */
  SetDsmccPid,
  SetDsmccTableId,
  SetDsmccTimeout,
  SetDsmccUpdate
};


/*******************************************************************************
 *
 *  Function Name : SetDsmccPid
 *  Description   : Set PID of DSMCC subtable
 *
 *  Parameters    : SUB_TABLE *self, USHORT dsmcc_pid
 *  Changes       : PID of given subtable.
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetDsmccPid(SUB_TABLE *self, USHORT dsmcc_pid)
{
  ((SUB_TABLE_DSMCC *)self)->pid = dsmcc_pid;
}


/*******************************************************************************
 *
 *  Function Name : SetDsmccTid
 *  Description   : Set table ID of given subtable.
 *
 *  Parameters    : SUB_TABLE *self, UBYTE dsmcc_msg_type
 *  Changes       : table_id of given subtable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetDsmccTableId(SUB_TABLE *self, UBYTE dsmcc_msg_type)
{
  ((SUB_TABLE_DSMCC *)self)->table_id = (UBYTE)dsmcc_msg_type;
}


/*******************************************************************************
 *
 *  Function Name : SetDsmccTimeout
 *  Description   : Set timeout of given subtable.
 *
 *  Parameters    : SUB_TABLE *self, USHORT timeout
 *  Changes       : timeout of given subtable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetDsmccTimeout(SUB_TABLE *self, USHORT timeout)
{
  ((SUB_TABLE_DSMCC *)self)->timeout = timeout;
}


/*******************************************************************************
 *
 *  Function Name : SetDsmccUpdate
 *  Description   : Set the internal boolean update to TRUE or FLASE.
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN update
 *  Changes       : internal boolen
 *  Returns       : void.
 *
 ******************************************************************************/
static void SetDsmccUpdate(SUB_TABLE *self, BOOLEAN update)
{
  ((SUB_TABLE_DSMCC *)self)->update = update;
}


/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsDSMCC
 *  Description   : Get acquisition params of given subtable.
 *
 *  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void AcquisitionParamsDSMCC(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;

    acquisition_params->pid = ((SUB_TABLE_DSMCC *)self)->pid;
    *timeout = ((SUB_TABLE_DSMCC *)self)->timeout;

    /* Added & moved for the more stringent HDI checks */
    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;

    if (STATUS_SET(self->status, ST_COMPLETE))
    {
        acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE_VERSION;
    }
    else
    {
        acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
    }
}


/*******************************************************************************
 *
 *  Function Name : DsmccSubTableSectionAcquired
 *  Description   : This function will add the section in corresponding subtable.
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void DsmccSubTableSectionAcquired(SUB_TABLE *self, 
                                         BOOLEAN new_version, 
                                         SECTION *section, 
                                         XCONNECTION xconnection)
{
    if(EXTENSIONS_NONE == self->type)
    {
        DSMCCOpenFilterAcquisitionSectionAcquired(self, new_version, section,  xconnection);
    }
    else
    {
        DsmccSectionAcquired(self, new_version, section, xconnection);
    }
}


/*******************************************************************************
 *
 *  Function Name : DsmccSectionAcquired
 *  Description   : Like normal type but with lock on adding section only
 *                      not waiting for sub table complete.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DsmccSectionAcquired(SUB_TABLE *self, 
                                 BOOLEAN new_version, 
                                 SECTION *section, 
                                 XCONNECTION xconnection)
{
    UBYTE new_version_number;

    if (new_version)
    {
        if (section != NULL)
        {
            if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))
            {
                if((*self->class->GetXconnection)(self) == xconnection)
                {
                    if(STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
                    {
                        if (STATUS_SET(self->status, ST_UPDATING))
                        {
                            FreeSections(self);
                            RESET_STATUS(self->status, ST_UPDATING);
                            (void)(*self->class->Unlock)(self);
                        }
                        else
                        {
                            RESET_STATUS(self->status, ST_NEW_VERSION);
                        }
                        (void) FreeSectionBuffer(section); /* moved out common for if and else case */
                        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                        return;
                    }

                    if (!STATUS_SET(self->status, ST_UPDATING))
                    {
                        SET_STATUS(self->status, ST_UPDATING);
                    }
                    if((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))  /* lock table */
                    {
                        new_version_number = (*section->class->GetVersionNumber)(section);
                        if (!STATUS_SET(self->status, ST_EMPTY))
                        {
                            if (self->version_number != new_version_number)
                            {
                                FreeSections(self);
                                self->version_number = new_version_number;
                            }
                        }
                        else
                        {
                            self->version_number = new_version_number;
                        }

                        AddDsmccSection(self, section);

                        (void)(*self->class->Unlock)(self); /* now unlock */

                        if (STATUS_SET(self->status, ST_COMPLETE))
                        {
                            RESET_STATUS(self->status, ST_UPDATING);
                            (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                        }
                    }
                    else    /* unable to lock parent table */
                    {
                        (void) FreeSectionBuffer(section);
                    }
                }
                else
                {
                    (void) FreeSectionBuffer(section);
                }
            }
            else    /* crc failure */
            {
                (void) FreeSectionBuffer(section);
            }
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
            /*    (void)(*self->parent->class->Unlock)(self->parent);*/
            RESET_STATUS(self->status, ST_UPDATING);
        }
        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
    }
}


/*******************************************************************************
 *
 *  Function Name : AddDsmccSection
 *  Description   : Whenever module size is greater than 1 MB then this function 
 *                  will be used to collect the sections instead of AddSection() fucntion.
 *  Parameters    : SUB_TABLE *self, SECTION *section, 
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AddDsmccSection(SUB_TABLE *self, SECTION *section)
{
    USHORT new_mod_block_num = 0;
    USHORT next_mod_block_num = 0;
    SECTION *this_section = NULL;
    SECTION *next_section;
    USHORT mod_total_block_count = 0;
    USHORT arrived_module_count = 0;

    /*AddSection dont have the logic to receive the section greater than 1 
      MB(256 sections), so we have achieved the logic for getting the 
      greater than 1 MB section in the if condition*/
    if(NULL != ((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info)
    {
        DSMCCGetModBlockNumFromSection((*section->class->GetSectionData)(section), &new_mod_block_num);
        next_section = self->section;

        while (next_section != NULL)
        {
            DSMCCGetModBlockNumFromSection((*section->class->GetSectionData)(next_section), &next_mod_block_num);
            if (new_mod_block_num <= next_mod_block_num)
            {
                break;
            }
            this_section = next_section;
            next_section = (*this_section->class->GetNextSection)(this_section);
        }
        
        if (next_section == NULL)
        {
            /* add the section */
            if (this_section == NULL)
            {
                self->section = section;
            }
            else
            {
                (*this_section->class->SetNextSection)(this_section, section);
            }
            (*section->class->SetNextSection)(section, NULL);

            /* In 2nd two bytes, we will get the arrived block count */
            arrived_module_count = ((((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[DSMCC_MOD_ARRIVED_BLOCK_CNT] << BYTE_SHIFT) | 
                                     (((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[DSMCC_MOD_ARRIVED_BLOCK_CNT + 1]));
            
            arrived_module_count++;

            ((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[DSMCC_MOD_ARRIVED_BLOCK_CNT] = (UBYTE)(arrived_module_count >> BYTE_SHIFT);
            ((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[DSMCC_MOD_ARRIVED_BLOCK_CNT + 1] = (UBYTE)arrived_module_count;    

            RESET_STATUS(self->status, ST_EMPTY);
            SET_STATUS(self->status, ST_NEW_VERSION);
        }
        else if (next_mod_block_num != new_mod_block_num)
        {
            /* add the section */
            if (this_section == NULL)
            {
                self->section = section;
            }
            else
            {
                (*this_section->class->SetNextSection)(this_section, section);
            }
            (*section->class->SetNextSection)(section, next_section);

            /* In 1st two bytes, we will get the total block count */
            mod_total_block_count = ((((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[0] << BYTE_SHIFT) | (((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[1]));

            /* In 2nd two bytes, we will get the arrived block count */
            arrived_module_count = ((((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[DSMCC_MOD_ARRIVED_BLOCK_CNT] << BYTE_SHIFT) | 
                                     (((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[DSMCC_MOD_ARRIVED_BLOCK_CNT + 1]));

            arrived_module_count++;

            ((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[DSMCC_MOD_ARRIVED_BLOCK_CNT] = (UBYTE)(arrived_module_count >> BYTE_SHIFT);
            ((SUB_TABLE_DSMCC *)self)->p_mod_block_count_info[DSMCC_MOD_ARRIVED_BLOCK_CNT + 1] = (UBYTE)arrived_module_count;    

            if(arrived_module_count == mod_total_block_count)
            {
                SET_STATUS(self->status, ST_COMPLETE);

                DSMCC_TRACE((CORE_SEVERITY_NONE,INS_FILE_LINE, "AddSection","Table type:%d completed", ((TABLE*)(self->parent))->type));
            }
            
            RESET_STATUS(self->status, ST_EMPTY);
            SET_STATUS(self->status, ST_NEW_VERSION);
        }
        else
        {
            /* free the section */
            (void) FreeSectionBuffer(section);
        }
    }
    else
    {
        AddSection(self, section);
    }
}


/*******************************************************************************
 *
 *  Function Name : DSMCCOpenFilterAcquisitionSectionAcquired
 *  Description   : Like normal type but with lock on adding section only
 *                      not waiting for sub table complete.
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version, SECTION *section, 
 *                  XCONNECTION xconnection
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void DSMCCOpenFilterAcquisitionSectionAcquired(SUB_TABLE *self, 
                                                      BOOLEAN new_version, 
                                                      SECTION *section, 
                                                      XCONNECTION xconnection)
{
#ifdef CORE_DSMCC_OPEN_FILTER
    TID_EXTENSIONS st_extensions = { 0 };
    UBYTE *section_data = NULL;
    USHORT es_pid = ((SUB_TABLE_DSMCC *)self)->pid;
    SUB_TABLE *sub_table = NULL;
    
    if((new_version) && (NULL != section))
    {
        st_extensions.sub_table_id_mask = EXTENSIONS_1;
        (*section->class->GetSectionExtensions)(&st_extensions, section);
        section_data = (*section->class->GetSectionData)(section);

        sub_table = GetDsmccSubTable(self->parent, &st_extensions, es_pid, section_data[0]);

        if(NULL != sub_table)
        {
            DsmccSectionAcquired(sub_table, new_version, section,  xconnection);
        }
        else
        {
            (void) FreeSectionBuffer(section);
        }
    }
#endif /* CORE_DSMCC_OPEN_FILTER */
}


#ifdef CORE_DSMCC_OPEN_FILTER
/*******************************************************************************
 *
 *  Function Name : HandleSectionDsmcc
 *  Description   : This function will check whether module request for the received 
 *                  section is came or not
 *  Parameters    : SECTION *section, 
 *
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN HandleSectionDsmcc(HDI_PL_SECTION_ACQUIRED_XT *pld, 
                           OS_EVENT **event, 
                           UBYTE *dest_id, 
                           ULONG *msg_ev)
{
    SECTION     *section = NULL;
    BOOLEAN     is_required;
    SUB_TABLE   *sub_table = NULL;

    sub_table = GetSubTableFromRequestTag(pld->request_tag, pld->event_qualifier);
    
    if (NULL == sub_table)
    {
        is_required = FALSE;
    }
    else
    {
        section = (SECTION *)pld->section_buffer_id;

        is_required = DSMCCIsSectionRequired(sub_table, section);

        if (TRUE == is_required)
        {
            *event = DBM_EV_QUEUE;
            *dest_id = DBM_TASK;
            *msg_ev = HDI_EV_SECTION_ACQUIRED_XT;
        }
    }

    return is_required;
}


/*******************************************************************************
 *
 *  Function Name : DSMCCIsSectionRequired
 *  Description   : This function will check whether module request for the received 
 *                  section is came or not
 *  Parameters    : SUB_TABLE *self, SECTION *section
 *  Changes       :
 *  Returns       : BOOLEAN 
 *
 ******************************************************************************/
static BOOLEAN DSMCCIsSectionRequired(SUB_TABLE *self, SECTION *section)
{   
    TID_EXTENSIONS st_extensions = { 0 };
    UBYTE *section_data = NULL;
    USHORT es_pid = ((SUB_TABLE_DSMCC *)self)->pid;
    BOOLEAN is_required = FALSE;
    SUB_TABLE *sub_table = NULL;

    if(NULL != section)
    {
        st_extensions.sub_table_id_mask = EXTENSIONS_1;
        (*section->class->GetSectionExtensions)(&st_extensions, section);
        section_data = (*section->class->GetSectionData)(section);

        sub_table = GetDsmccSubTable(self->parent, &st_extensions, es_pid, section_data[0]);

        if(NULL != sub_table)
        {
            is_required = TRUE;
        }
    }

    return is_required;
}

#endif /* CORE_DSMCC_OPEN_FILTER */

#else
static char DummyVar; /* ST20 compiler doesn't like empty files */
#endif



