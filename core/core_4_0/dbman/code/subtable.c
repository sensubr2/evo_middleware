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
*  Task/Module Name    :  DB Manager: Sub-table
*  File Name           :  subtable.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Subtable general class definitions. We have two
*                         general class types to be used in common tables or
*                         in tables xconnection-dependant.
*                         Some of the methods implemented here as generic
*                         are used also in private implementation of
*                         SUB_TABLE_CLASS in several tables.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:24  $
*
******************************************************************************/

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
#ifdef CDI
#include "hdishim_demux.h"
#endif
#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
#include "hdievent.h"
#endif /* #if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) */

#include "device.h"


/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "ca_core.h"
#include "database.h"
#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#include "eitscfl.h"
#endif

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "dbman.h"


#include "xtvtypes.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "eitpf_tb.h"
#ifdef ENABLE_EMD_SUPPORT
#include "eitsc_tb.h"
#include "sienq.h"
#include "si_nq.h"
#include "event_api.h"
#endif /* ENABLE_EMD_SUPPORT */

/* generic sub-table class instantiation to be used with multiple xconn tables */
const SUB_TABLE_CLASS sub_table_class_xconn =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParams,
    SubTableSectionAcquired,
    SubTableStatus,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionSubTable,    /* xconn is stored in the sub_table */
    GetXconnectionSubTable, /* xconn is read form sub_table */
    GetNextXlink
};

/* generic sub-table class instantiation to be used with common tables */
const SUB_TABLE_CLASS sub_table_class_common =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParams,
    SubTableSectionAcquired,
    SubTableStatus,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionCommon,    /* it shouldn't be used with this kind of tables */
    GetXconnectionCommon,    /* xconn is read from global structure in dbmanger.c */
    GetNextSubTable            /* xconnection-independant */
};

/*******************************************************************************
 *
 *  Function Name : LockSubTable
 *  Description   : Actually locks the parent table
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN LockSubTable(SUB_TABLE *self, USHORT wait_time)
{
    return(LockTable(self->parent, wait_time));
}


/*******************************************************************************
 *
 *  Function Name : UnlockSubTable
 *  Description   : Actually unlocks the parent table
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN UnlockSubTable(SUB_TABLE *self)
{
    return(UnlockTable(self->parent));
}

/*******************************************************************************
 *
 *  Function Name : SetNextSubTable
 *  Description   : set next subtable.
 *
 *  Parameters    : SUB_TABLE *self, SUB_TABLE *next
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void SetNextSubTable(SUB_TABLE *self, SUB_TABLE *next)
{
    self->next = next;
}


/*******************************************************************************
 *
 *  Function Name : GetNextSubTable
 *  Description   : Get next subtable
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
SUB_TABLE * GetNextSubTable(SUB_TABLE *self)
{
    return (self->next);
}


/*******************************************************************************
 *
 *  Function Name : SetExtensions
 *  Description   : Set extensions in given subtable
 *
 *  Parameters    : SUB_TABLE *self, TID_EXTENSIONS *tid_extensions
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void SetExtensions(SUB_TABLE *self, TID_EXTENSIONS *tid_extensions)
{
    /* since the GetExtensions() is based on mask,
     * there is no harm in setting all the extensions
     */
    self->table_id_extension_3 = tid_extensions->table_id_extension_3;
    self->table_id_extension_2 = tid_extensions->table_id_extension_2;
    self->table_id_extension_1 = tid_extensions->table_id_extension_1;
    self->type = tid_extensions->sub_table_id_mask;
}


/*******************************************************************************
 *
 *  Function Name : GetExtensions
 *  Description   : get extensions of given subtable
 *
 *  Parameters    : SUB_TABLE *self, TID_EXTENSIONS *tid_extensions
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void GetExtensions(SUB_TABLE *self, TID_EXTENSIONS *tid_extensions)
{
    tid_extensions->table_id_extension_3 = self->table_id_extension_3;
    tid_extensions->table_id_extension_2 = self->table_id_extension_2;
    tid_extensions->table_id_extension_1 = self->table_id_extension_1;
    tid_extensions->sub_table_id_mask = self->type;
}


/*******************************************************************************
 *
 *  Function Name : AllocationState
 *  Description   : State machine of subtable acquisition. It update sub_table
 *                  given as parameter and notifies also the scheduler.
 *
 *  Parameters    : SUB_TABLE *self, UBYTE allocation_state
 *  Changes       : scheduler
 *  Returns       : none
 *
 ******************************************************************************/
void AllocationState(SUB_TABLE *self, UBYTE allocation_state)
{
    switch (allocation_state)
    {
        case ALLOCATION_GRANTED:
            SET_STATUS(self->status, ST_ALLOCATED);
            RESET_STATUS(self->status, ST_UNAVAILABLE);
            (*self->parent->acquisition_control->class->AllocationGranted)(self, self->priority);
            break;
        case ALLOCATION_SUSPENDED:
            RESET_STATUS(self->status, ST_ALLOCATED);
            if (STATUS_SET(self->status, ST_UPDATING))
            {
                (void)(*self->class->Unlock)(self);
                RESET_STATUS(self->status, ST_UPDATING);
            }
            (*self->parent->acquisition_control->class->AllocationSuspended)(self, self->priority);
            break;
        case ALLOCATION_TIMEOUT:
            SET_STATUS(self->status, ST_UNAVAILABLE);
            if (STATUS_SET(self->status, ST_UPDATING))
            {
                (void)(*self->class->Unlock)(self);
                RESET_STATUS(self->status, ST_UPDATING);
            }
            (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
            break;
        case ALLOCATION_CANCELLED:
            RESET_STATUS(self->status, ST_ALLOCATED);
            if (STATUS_SET(self->status, ST_UPDATING))
            {
                (void)(*self->class->Unlock)(self);
                RESET_STATUS(self->status, ST_UPDATING);
            }
            break;
        default:
            break;
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableParams
 *  Description   : Get sub_table_params of given subtable
 *
 *  Parameters    : SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SubTableParams(SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params)
{
    sub_table_params->table_id = (*self->parent->class->GetTableId)(self->parent, self);

  /* The follow through in the switch statement below is intentional;
     the usage of any particular table id extension necessarily entails
     the usage of those which follow in the switch. */
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
    switch (self->type)
    {
        case EXTENSIONS_123:
            sub_table_params->table_id_extension_3 = self->table_id_extension_3;
        case EXTENSIONS_12:
            sub_table_params->table_id_extension_2 = self->table_id_extension_2;
        case EXTENSIONS_1:
            sub_table_params->table_id_extension_1 = self->table_id_extension_1;
        case EXTENSIONS_NONE:
            sub_table_params->sub_table_id_mask = self->type;
            break;
        default:
            break;
    }
/*lint +e616*/
    return;
}


/*******************************************************************************
 *
 *  Function Name : AcquisitionParams
 *  Description   : Get acquisition params in given subtable.
 *
 *  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params,
 *                  USHORT *timeout
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void AcquisitionParams(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;

    *timeout = (*self->parent->class->GetTimeout)(self->parent, self);
    acquisition_params->pid = (*self->parent->class->GetPid)(self);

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


/*******************************************************************************
 *
 *  Function Name : SectionAcquired
 *  Description   : Generic function to process the arrival of a section. Check
 *                  CRC, xconnection, version number, section number...
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SubTableSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    UBYTE new_version_number;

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

            if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))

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
 *  Function Name : SubTableStatus
 *  Description   : Update status of given subtable. Return previus status.
 *
 *  Parameters    : SUB_TABLE *self, STATUS field
 *  Changes       : self
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN SubTableStatus(SUB_TABLE *self, STATUS field)
{
    STATUS current_status;

    current_status = self->status;
    if (field == ST_NEW_VERSION)
    {
        RESET_STATUS(self->status, ST_NEW_VERSION);
    }
    if (STATUS_SET(current_status, field))
    {
        return (TRUE);
    }
    else
    {
        return (FALSE);
    }
}


/*******************************************************************************
 *
 *  Function Name : FreeSections
 *  Description   : Free sections of given subtable.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeSections(SUB_TABLE *self)
{
    SECTION *free_section;
    SECTION *next_section;

    free_section = self->section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    self->section_count = 0;
    self->section = NULL;
    self->version_number = 0;

    SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
    RESET_STATUS(self->status, ST_COMPLETE);
    RESET_STATUS(self->status, ST_NEW_VERSION);
}


/*******************************************************************************
 *
 *  Function Name : GetFirstSection
 *  Description   : Get first section of given subtable
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : none
 *  Returns       : SECTION *
 *
 ******************************************************************************/
SECTION * GetFirstSection(SUB_TABLE *self)
{
    return (self->section);
}


/*******************************************************************************
 *
 *  Function Name : AddSection
 *  Description   : Add section to given subtable. They are ordered by section
 *                  number.
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void AddSection(SUB_TABLE *self, SECTION *section)
{
    UBYTE new_section_number;
    UBYTE next_section_number;
    SECTION *this_section = NULL;
    SECTION *next_section;
#ifdef ENABLE_EMD_SUPPORT
    DB_ACCESS_CONTROL access = {0};
    STATUS status = OK;
    SERVICE_REF service_ref;
#endif

    new_section_number = (*section->class->GetSectionNumber)(section);
    next_section = self->section;
    while (next_section != NULL)
    {
        next_section_number = (*next_section->class->GetSectionNumber)(next_section);
        if (new_section_number <= next_section_number)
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
        self->section_count++;

#if defined(ENABLE_EMD_SUPPORT) && !defined(CORE_DISABLE_DVBSI)

        /* With MHSI support collection of PF is not handled as of now*/
        if((GetTableIdOfSubTable(self)) == TID_EIT_PF_ACTUAL)
        {
            service_ref.service_id = self->table_id_extension_1;
            service_ref.transport_stream_id = self->table_id_extension_2;
            service_ref.original_network_id = self->table_id_extension_3;

            status = CDB_CCI_NewVersionPF(&service_ref, 0, 0);

            /* setup access structure */
            access.table = (TABLE*)&table_eit_pf;
            access.sub_table = self;
            access.section = NULL;
            access.day_offset = 0;
            access.start_date = 0 ;

            DistillSection(&access, (*section->class->GetSectionData)(section), EITPF_TABLE_STATE_ACQUISITION);
        }
#endif /* ENABLE_EMD_SUPPORT, !CORE_DISABLE_DVBSI */

        if (self->section_count == ((*section->class->GetLastSectionNumber)(section) + 1))
        {
            SET_STATUS(self->status, ST_COMPLETE);
        }

        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
    }
    else if (next_section_number != new_section_number)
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
        self->section_count++;

#if defined(ENABLE_EMD_SUPPORT) && !defined(CORE_DISABLE_DVBSI)

        /* With IBSI support collection of PF is not handled as of now*/
        if((GetTableIdOfSubTable(self)) == TID_EIT_PF_ACTUAL)
        {
            /* setup access structure */
            access.table = (TABLE*)&table_eit_pf;
            access.sub_table = self;
            access.section = NULL;
            access.day_offset = 0;
            access.start_date = 0;

            DistillSection(&access, (*section->class->GetSectionData)(section), EITPF_TABLE_STATE_ACQUISITION);
        }
#endif /* ENABLE_EMD_SUPPORT, !CORE_DISABLE_DVBSI */

        if (self->section_count == ((*section->class->GetLastSectionNumber)(section) + 1))
        {
            NEG_FILT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "AddSection","Table type:%d completed", ((TABLE*)(self->parent))->type));
            SET_STATUS(self->status, ST_COMPLETE);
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


/*******************************************************************************
 *
 *  Function Name : SetPriority
 *  Description   : Set priority to given subtable
 *
 *  Parameters    : SUB_TABLE *self, UBYTE priority
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void SetPriority(SUB_TABLE *self, UBYTE priority)
{
    self->priority = priority;
}


/*******************************************************************************
 *
 *  Function Name : GetPriority
 *  Description   : Get priority of given subtable
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : none
 *  Returns       : UBYTE (priority)
 *
 ******************************************************************************/
UBYTE GetPriority(SUB_TABLE *self)
{
    return (self->priority);
}


/*******************************************************************************
 *
 *  Function Name : SetXconnection
 *  Description   : Sets the X-Connection of this sub_table
 *
 *  Parameters    : SUB_TABLE *self
 *                : XCONNECTION xconnection
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void SetXconnectionSubTable(SUB_TABLE *self, XCONNECTION xconnection)
{
  self->xconnection = xconnection;
}


/*******************************************************************************
 *
 *  Function Name : GetXconnectionSubTable
 *  Description   : Gets the X-Connection of this sub_table
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : none
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
XCONNECTION GetXconnectionSubTable(SUB_TABLE *self)
{
  return(self->xconnection);
}


/*******************************************************************************
 *
 *  Function Name : GetXconnectionCommon
 *  Description   : Gets the X-Connection used to acquire global tables.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : None
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
XCONNECTION GetXconnectionCommon(SUB_TABLE *self)
{
    /* SUB_TABLE not used, it is just to be compliant with prototype in SUB_TABLE */
    return(GetCommonXconnectionNumber());
}


/*******************************************************************************
 *
 *  Function Name : SetXconnectionCommon
 *  Description   : Empty function to be compliant with sub_table methods.
 *
 *  Parameters    : SUB_TABLE *self, XCONNECTION xconnection
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetXconnectionCommon(SUB_TABLE *self, XCONNECTION xconnection)
{
    /* xconnection is stored in a global structure in the case of Common tables */
    /* This shouldn't be called ever anyway */
}


/*******************************************************************************
 *
 *  Function Name : GetNextXlink
 *  Description   : Used to navigate the Virtual X-Connection only by tables
 *                    which can have sub_tables from different xconnections.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : none
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
SUB_TABLE * GetNextXlink(SUB_TABLE *self)
{
  SUB_TABLE *sub_table = NULL;
  XCONNECTION xconnection;

  xconnection = (*self->class->GetXconnection)(self);

  /* get the next sub_table */
  sub_table = (*self->class->GetNextSubTable)(self);

  while(sub_table != NULL)
  {
    if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
      return(sub_table);

    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
  }
  return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : GetBatNitIdFromSubtable
 *  Description   : Parses the given subtable to provide the id.
 *  Parameters    : SUB_TABLE* sub_table
 *  Changes       : None
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT GetBatNitIdFromSubtable(SUB_TABLE* sub_table )
{
    USHORT bat_nit_id = 0;
    SECTION* section = NULL;
    TID_EXTENSIONS st_extensions;

    section = (*sub_table->class->GetFirstSection)(sub_table);
    if(section != NULL)
    {
        st_extensions.sub_table_id_mask = EXTENSIONS_1;
        (*section->class->GetSectionExtensions)(&st_extensions, section);
        bat_nit_id = st_extensions.table_id_extension_1;
    }

    return ( bat_nit_id );
}

