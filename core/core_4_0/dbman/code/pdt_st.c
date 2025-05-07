/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Database Manager
*  File Name           :    pdt_st.c
*  Author              :    Paul Duplock
*  Originated          :    24-03-03
*
*  Description         :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:24  $
*
******************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "pdt_st.h"
#include "enqutils.h"
#include "apixdbg.h"
#include "coredbg.h"

static BOOLEAN LockPdtSubTable(SUB_TABLE *self, USHORT wait_time);
static BOOLEAN UnlockPdtSubTable(SUB_TABLE *self);

static void SetXconnectionPDT(SUB_TABLE *self, XCONNECTION xconnection);
static XCONNECTION GetXconnectionPDT(SUB_TABLE *self);

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined (ENABLE_USER_PRIVATE_DATA_SUPPORT) || defined (ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
static void SubTableSectionAcquiredPDT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void Add_NonStandard_PrivateSection(SUB_TABLE *self, SECTION *section);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT || ENABLE_DAI_PDT_SUPPORT || IRIS_DATA_PDT */
/* END_IRIS_DATA_PDT */

static void AcquisitionParamsPDT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
static BOOLEAN Is_NonStandard_PrivateSection(SUB_TABLE *self, SECTION *section,UBYTE *p_section_data);
static BOOLEAN Is_NonStandard_PrivateSection_Table(SUB_TABLE *self, SECTION *section,UBYTE *p_section_data);

const SUB_TABLE_CLASS sub_table_class_pdt =
{
    LockPdtSubTable,
    UnlockPdtSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParamsPDT,

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined (ENABLE_USER_PRIVATE_DATA_SUPPORT) || defined (ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
    SubTableSectionAcquiredPDT,
#else
    SubTableSectionAcquired,
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT || ENABLE_DAI_PDT_SUPPORT || IRIS_DATA_PDT */
/* END_IRIS_DATA_PDT */

    SubTableStatus,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionPDT,
    GetXconnectionPDT,
    GetNextSubTable
};

/*******************************************************************************
 *
 *  Function Name : LockPdtSubTable
 *  Description   :
 *
 *  Parameters    : SUB_TABLE *self
 *                : USHORT wait_time
 *
 *  Changes       : None
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
static BOOLEAN LockPdtSubTable(SUB_TABLE *self, USHORT wait_time)
{
    SUB_TABLE_PDT *pdt_subtable = (SUB_TABLE_PDT *)self;
#ifdef USE_OSAL_INTERFACE_API
    OSAL_STATUS status;
    status = OSAL_LOCK_MUTEX(pdt_subtable->mutex);
    if (status == OSAL_STATUS_OK)
        return TRUE;
    else
        return FALSE;
#else
    UBYTE err;
    UBYTE task_id;

    task_id = OSGetTaskID();
    if (pdt_subtable->locked)
    {
        if (task_id == pdt_subtable->task_id)
        {
            pdt_subtable->locked++;
            return (TRUE);
        }
    }
    OSSemPend (pdt_subtable->semaphore, wait_time, &err);
    if (err == OS_TIMEOUT)
    {
        return (FALSE);
    }
    else
    {
        pdt_subtable->locked++;
        pdt_subtable->task_id = task_id;
        return (TRUE);
    }
#endif
}



/*******************************************************************************
 *
 *  Function Name : UnlockPdtSubTable
 *  Description   :
 *
 *  Parameters    : SUB_TABLE *self
 *
 *  Changes       : None
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
static BOOLEAN UnlockPdtSubTable(SUB_TABLE *self)
{
    SUB_TABLE_PDT *pdt_subtable = (SUB_TABLE_PDT *)self;
#ifdef USE_OSAL_INTERFACE_API
    OSAL_STATUS status;
    status = OSAL_UNLOCK_MUTEX(pdt_subtable->mutex);
    if (status == OSAL_STATUS_OK)
        return TRUE;
    else
        return FALSE;
#else
    UBYTE task_id;

    task_id = OSGetTaskID();
    if (pdt_subtable->locked)
    {
        if (pdt_subtable->task_id == task_id)
        {
            pdt_subtable->locked--;
            if (pdt_subtable->locked == 0)
            {
                OSSemPost (pdt_subtable->semaphore);
                return (TRUE);
            }
            else
            {
                return (FALSE);
            }
        }
        else
        {
            return (TRUE);
        }
    }
    else
    {
        return (TRUE);
    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : SetXconnectionPDT
 *  Description   :
 *
 *  Parameters    : SUB_TABLE *self , XCONNECTION xconnection
 *
 *  Changes       : Sets the PDT sheduling method, Common Xconnection or
 *                       XConnection based
 *  Returns       : NONE
 *
 ******************************************************************************/

static void SetXconnectionPDT(SUB_TABLE *self, XCONNECTION xconnection)
{

#if defined(ENABLE_USER_PRIVATE_DATA_SUPPORT) || defined(XCONN_BASED_PDT)

    if((self) && ((((SUB_TABLE_PDT *)self)->ComnXConnBased) == FALSE))
    {
        SetXconnectionSubTable(self, xconnection);
    }
    else
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
    {
        SetXconnectionCommon(self, xconnection);
    }
}

/*******************************************************************************
 *
 *  Function Name : GetXconnectionPDT
 *  Description   :
 *
 *  Parameters    : SUB_TABLE *self
 *
 *  Changes       : Gets the PDT sheduling method, Xconnection based or Common XConnection
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
static XCONNECTION GetXconnectionPDT(SUB_TABLE *self)
{
    XCONNECTION Xconn;

#if defined(ENABLE_USER_PRIVATE_DATA_SUPPORT) || defined(XCONN_BASED_PDT)
    if((self) && ((((SUB_TABLE_PDT *)self)->ComnXConnBased) == FALSE))
    {
        Xconn = GetXconnectionSubTable(self);
    }
    else
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
    {
        Xconn = GetXconnectionCommon(self);
    }

    return Xconn;
}

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined (ENABLE_USER_PRIVATE_DATA_SUPPORT) || defined (ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredPDT
 *  Description   : Function to process the arrival of a section. Check
 *                  CRC, xconnection, version number, section number...
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SubTableSectionAcquiredPDT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    UBYTE new_version_number = 0;
    UBYTE *p_section_data = NULL;

    if (new_version)
    {
        if (section != NULL)
        {
            if((*self->class->GetXconnection)(self) == xconnection)
            {
                if((!(STATUS_SET (self->status, ST_SUPPLEMENTARY)))
                    && STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
                {
                    if (STATUS_SET(self->status, ST_UPDATING))
                    {
                        FreeSections(self);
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
                if (!STATUS_SET(self->status, ST_UPDATING))
                {
                    if ((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
                    {
                        SET_STATUS(self->status, ST_UPDATING);
                    }
                }
                if (STATUS_SET(self->status, ST_UPDATING))       /* parent table locked */
                {
                    /* Get the section data start pointer */
                    p_section_data = (*section->class->GetSectionData)(section);

                    /* Check if the section is non standard private sections*/
                    if((p_section_data != NULL) && (Is_NonStandard_PrivateSection(self, section,p_section_data)))
                    {
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
                         /* Get the Version number field in case non standard private data section */
                        new_version_number = p_section_data [NON_STANDARD_PRIVATE_SECTION_VERSION_FIELD];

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
#endif
                        if (STATUS_SET(self->status, ST_EMPTY))
                        {
                            /* Add the section, if sub table is empty */
                            Add_NonStandard_PrivateSection(self, section);
                        }
                        else
                        {
                            /* It is assumed that for non standard private section for every new version
                                section, it is taken as sub table complete
                                i,e only 1 section of private data shall be present in subtable */
                            /* Free the old version of private data, and update the new version of
                            section data */
                            FreeSections(self);
                            Add_NonStandard_PrivateSection(self, section);
                        }
                    }
                    else /* if it is standard section format data, continue as normal */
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
                        AddSection(self, section);
                    }

                    if (STATUS_SET(self->status, ST_COMPLETE))
                    {
                        (void)(*self->class->Unlock)(self);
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
            (void)(*self->class->Unlock)(self);
            RESET_STATUS(self->status, ST_UPDATING);
        }

        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
    }
}

/*******************************************************************************
 *
 *  Function Name : Add_NonStandard_PrivateSection
 *  Description   : Add non standard section to given subtable.
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
static void Add_NonStandard_PrivateSection(SUB_TABLE *self, SECTION *section)
{
    SECTION *this_section = NULL;
    SECTION *next_section = NULL;

    next_section = self->section;

    while (next_section != NULL)
    {
        this_section = next_section;
        next_section = (*this_section->class->GetNextSection)(this_section);
    }

    if (next_section == NULL)
    {
        /* when the very first section getting added to the subtable */
        if (this_section == NULL)
        {
            self->section = section;
        }
        else
        {
            /* This else case should not be entered, as we are storing only
            one section of auxillary private data, for every section received
            it is taken as sub table complete */
        }

        /* Currently at max there will be 1 section of Auxillary private
        section stored, so the count is reset and incremented */
        self->section_count = 0;
        self->section_count++;

        (*section->class->SetNextSection)(section, NULL);

        SET_STATUS(self->status, ST_COMPLETE);

        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
    }
}
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT || ENABLE_DAI_PDT_SUPPORT || IRIS_DATA_PDT */
/* END_IRIS_DATA_PDT */

/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsPDT
 *  Description   : Get acquisition params in given subtable.
 *
 *  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void AcquisitionParamsPDT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{

    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
    if(((SUB_TABLE_PDT *)self)->req_type == ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS)
    {
        acq_params->type = ((SUB_TABLE_PDT *)self)->req_type;
        acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
        acq_params->params.sec_filt.pid = ((SUB_TABLE_PDT *)self)->PID;

        if(((SUB_TABLE_PDT *)self)->filter_params.control == ACQUISITION_PARAMS_SECT_FILTER_CW_IS_CRC_REQUIRED)
        {
            acq_params->params.sec_filt.control_word = DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;
        }
        else if(((SUB_TABLE_PDT *)self)->filter_params.control == ACQUISITION_PARAMS_SECT_FILTER_CW_IS_CRC_FAILURE_NOTIFY_REQUIRED)
        {
            acq_params->params.sec_filt.control_word = DEMUX_SECT_FILTER_CW_IS_CRC_FAILURE_NOTIFY_REQUIRED;
        }
        else
        {
            acq_params->params.sec_filt.control_word = DEMUX_SECT_FILTER_CW_ONE_SHOT;
        }

        *timeout = ((SUB_TABLE_PDT *)self)->filter_params.timeout;
        memcpy( &acq_params->params.sec_filt.value, &((SUB_TABLE_PDT *)self)->filter_params.value, DEMUX_SECT_FILTER_CONFIG_LENGTH );
        memcpy(&acq_params->params.sec_filt.mask, &((SUB_TABLE_PDT *)self)->filter_params.mask, DEMUX_SECT_FILTER_CONFIG_LENGTH);
        memcpy(&acq_params->params.sec_filt.mode, &((SUB_TABLE_PDT *)self)->filter_params.mode, DEMUX_SECT_FILTER_CONFIG_LENGTH);
    }
    else
#endif /* ENABLE_DAI_PDT_SUPPORT || IRIS_DATA_PDT */
    {
        acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;

        acquisition_params->pid = (*self->parent->class->GetPid)(self);
       *timeout = (*self->parent->class->GetTimeout)(self->parent, self);

        /*
         * moved this before the test as HDI check for
         * valid version numbers without checking the mask first.
         * Also pre-set first section number to be garenteed to be
         * less than last section number for same reason
         */
        acquisition_params->version_number = self->version_number;
        acquisition_params->first_section_number = 0;

        /* what about new version needed  */
        if (STATUS_SET(self->status, ST_COMPLETE))
        {
            /* Check for negative filter flag */
            if ( ((TABLE*)(self->parent))->use_negative_filter == TRUE)
            {
                acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE_VERSION_NEGATIVE;

                NEG_FILT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "AcquisitionParams", "Type:%d PID:%d",
                    ((TABLE*)(self->parent))->type,
                    acquisition_params->pid));
            }
            else
            {
                acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE_VERSION;
            }
        }
        else
        {
            acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
        }
    }
/* END_IRIS_DATA_PDT */
}

/*******************************************************************************
 *
 *  Function Name : Is_NonStandard_PrivateSection
 *  Description   : Function to get section  is followed by non standard private section or not
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section,UBYTE *p_section_data
 *  Changes       :
 *  Returns       : TRUE - Non standard private section
 *                : FALSE - Standard private data section
 *
 ******************************************************************************/
static BOOLEAN Is_NonStandard_PrivateSection(SUB_TABLE *self, SECTION *section,UBYTE *p_section_data)
{
    UBYTE new_version_number = 0;
    BOOLEAN is_nonstandard_privatesection = FALSE;

    if(Is_NonStandard_PrivateSection_Table(self,section,p_section_data))
    {
        is_nonstandard_privatesection = TRUE;
    }
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    else
    {
        /* Check if the section is in standard section fromat, if the bit
                is not set, section number can not be checked,
                so for every section received take as sub table complete */
        if((!SECTION_SYNTAX_INDICATOR_SET(p_section_data[SECTION_LENGTH_OFFSET])) )
        {
                is_nonstandard_privatesection = TRUE;
        }
    }
#endif
    return is_nonstandard_privatesection;
}

/*******************************************************************************
 *
 *  Function Name : Is_NonStandard_PrivateSection_Table
 *  Description   : Function to get table  is followed by non standard private section or not
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section,UBYTE *p_section_data
 *  Changes       :
 *  Returns       : TRUE - Non standard private table
 *                : FALSE - Standard private data table
 *
 ******************************************************************************/
static BOOLEAN Is_NonStandard_PrivateSection_Table(SUB_TABLE *self, SECTION *section,UBYTE *p_section_data)
{
    USHORT tableID = 0;
    BOOLEAN nonstandard_privatesection_table = FALSE;

    tableID = (*self->parent->class->GetTableId)(self->parent, self);
    switch(tableID)
    {
        case TID_SCTE_35_RULE_SPLICE:
        case TID_TMS_PAM:
        {
            if(!SECTION_SYNTAX_INDICATOR_SET(p_section_data[SECTION_LENGTH_OFFSET]))
            {
                nonstandard_privatesection_table = TRUE;
            }
        }
        break;
        default:
            nonstandard_privatesection_table = FALSE;
        break;
    }
    return nonstandard_privatesection_table;
}
