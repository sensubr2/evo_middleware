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
*  Task/Module Name    :  DBManager: Code Download Subtable acquisition
*  File Name           :  APIT_st.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Internal methods to manage APIT sub_tables.
*                         APIT is acquired only in one xconnection, normally
*                         in live-viewing or in live-pause. The application
*                         is responsible to disable the acquisition.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:50:06  $
*
******************************************************************************/

#include <stdio.h>
#include "string.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisectn.h"

/* InterModule includes */
#include "apit_int.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "apitb_st.h"
#include "apitb_tb.h"
#include "enqutils.h"
#include "coredbg.h"

static void SubTableSectionAcquiredAPIT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void SetAcquisitionParamsAPIT(SUB_TABLE *self, TAG tag, FILTER_PARAMS *acq_params, USHORT timeout, REQUEST_NOTIFICATION callback);
static void AcquisitionParamsAPIT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
static void SubTableParamsAPIT(SUB_TABLE * self, SUB_TABLE_PARAMS * sub_table_params);
static void FreeSectionsAPIT(SUB_TABLE *self);
static void AddSectionAPIT( SUB_TABLE_APIT *self, SECTION *section );
/* download apit sub-table class instantiation */
const SUB_TABLE_CLASS_APIT sub_table_class_apit =
{
  LockSubTable,
  UnlockSubTable,
  SetNextSubTable,
  GetNextSubTable,
  SetExtensions,
  GetExtensions,
  AllocationState,
  SubTableParamsAPIT,
  AcquisitionParamsAPIT,
  SubTableSectionAcquiredAPIT,
  SubTableStatus,
  FreeSectionsAPIT,
  GetFirstSection,
  SetPriority,
  GetPriority,
  SetXconnectionSubTable,
  GetXconnectionSubTable,
  GetNextXlink,
  SetAcquisitionParamsAPIT
};


/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredAPIT
 *  Description   : Controls the arrival of a APIT subtable, including CRC
 *                  checking, version number, etc.
 *
 *  Parameters    : SUB_TABLE *self
 *                  BOOLEAN new_version
 *                  SECTION *section
 *                  XCONNECTION xconnection
 *  Changes       : table_apit and scheduler
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableSectionAcquiredAPIT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    if (new_version)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredAPIT","New_version: %d xconn: %d",
                                            new_version,
                                            xconnection));
        if (section != NULL)
        {
            if((*self->class->GetXconnection)(self) == xconnection)
            {
                if ((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
                {
                    AddSectionAPIT((SUB_TABLE_APIT*)self, section );
                    (void)(*self->class->Unlock)(self);
                    if ( STATUS_SET(self->status, ST_COMPLETE) )
                    {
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
    }
    else    /* version unchanged */
    {
        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
    }
}


/*******************************************************************************
 *
 *  Function Name : SetAcquisitionParamsAPIT
 *  Description   : Fill in the acquisition params of the APIT in the sub_table
 *                  given as parameter.
 *
 *  Parameters    : SUB_TABLE *self
 *                    USHORT pid
 *                    USHORT timeout
 *                    UBYTE section_number
 *  Changes       : subtable given
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetAcquisitionParamsAPIT(SUB_TABLE *self, TAG tag, FILTER_PARAMS *acq_params, USHORT timeout, REQUEST_NOTIFICATION callback)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAcquisitionParamsAPIT","TAG: %d PID: 0x%X TID: 0x%X",
        tag, acq_params->pid, acq_params->value[0]));

    ((SUB_TABLE_APIT *)self)->tag = tag;
    memcpy(&((SUB_TABLE_APIT *)self)->acq_params, acq_params, sizeof(FILTER_PARAMS));
    ((SUB_TABLE_APIT *)self)->timeout = timeout;
    ((SUB_TABLE_APIT *)self)->notify = callback;
}


/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsAPIT
 *  Description   : Extract the acquisition params from the sub_table given
 *                    and fill in the output parameters acquisition_params and
 *                    timeout.
 *
 *  Parameters    : SUB_TABLE *self
 *                    ACQUISITION_PARAMETERS *acquisition_params
 *                    USHORT *timeout
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
static void AcquisitionParamsAPIT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
#ifdef CDI
    acq_params->type = ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS;
    acq_params->params.sec_filt.pid = ((SUB_TABLE_APIT *)self)->acq_params.pid;
    memcpy(&(acq_params->params.sec_filt.value[0]), &(((SUB_TABLE_APIT *)self)->acq_params.value[0]), 12);
    memcpy(&(acq_params->params.sec_filt.mode[0]), &(((SUB_TABLE_APIT *)self)->acq_params.mode[0]), 12);
    memcpy(&(acq_params->params.sec_filt.mask[0]), &(((SUB_TABLE_APIT *)self)->acq_params.mask[0]), 12);
#else
    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;
    acq_params->params.acq_params.pid = ((SUB_TABLE_APIT *)self)->acq_params.pid;
    acq_params->params.acq_params.first_section_number = 0;
    acq_params->params.acq_params.last_section_number = 0;
    acq_params->params.acq_params.acquisition_mask = ACQUIRE_SUB_TABLE;
#endif
    *timeout = ((SUB_TABLE_APIT *)self)->timeout;
}

/*******************************************************************************
 *
 *  Function Name : SubTableParamsAPIT
 *  Description   : Extract the sub_table_params from the sub_table given
 *                  and fill in the output parameters sub_table_params
 *
 *
 *  Parameters    : SUB_TABLE *self
 *                  SUB_TABLE_PARAMS * sub_table_params
 *
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
void SubTableParamsAPIT(SUB_TABLE * self, SUB_TABLE_PARAMS * sub_table_params)
{
    SUB_TABLE_APIT* apit_st = (SUB_TABLE_APIT*) self;
    /*This function is actually useless since this feature is implemented for CDI & we use sect_filt structure; not sub_table_params*/
    sub_table_params->table_id = apit_st->acq_params.value[0];
    sub_table_params->table_id_extension_1 = apit_st->table_id_extension_1;
    sub_table_params->table_id_extension_2 = apit_st->table_id_extension_2;
    sub_table_params->table_id_extension_3 = apit_st->table_id_extension_3;
    sub_table_params->sub_table_id_mask = EXTENSIONS_NONE;

}

/*******************************************************************************
 *
 *  Function Name : AddSectionAPIT
 *  Description   :
 *
 *  Parameters    : SUB_TABLE_APIT *self
 *                  SECTION* section
 *
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
static void AddSectionAPIT( SUB_TABLE_APIT *self, SECTION *section )
{
    USHORT slot_number = 0;
    STORE_SECTION_STATUS status = STORE_SECTION_NOT_OK;
    FILTER_TYPE filt_type= FILTER_TYPE_TABLE; /* Error init */
    UBYTE *section_p = NULL;

    status = SetSectionSlot(self->tag, section, &slot_number );

    if ( status == STORE_SECTION_OK )
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddSectionAPIT"," OK and notify application"));
        section_p = (*section->class->GetSectionData)(section);
        self->notify(self->tag, slot_number, FILTER_STATUS_SECTION_ACQUIRED, GET_SECTION_LENGTH(section_p) + 3);

        (void)GetFilteringType(self->tag, &filt_type);
        if ( filt_type == FILTER_TYPE_SIMPLE )
        {
            SET_STATUS(self->status, ST_COMPLETE);
        }
    }
    else if ( status == STORE_SECTION_MAX_SECTIONS_COLLECTED )
    {
        (void) FreeSectionBuffer(section);
        SET_STATUS(self->status, ST_COMPLETE);
    }
    else
    {
        (void) FreeSectionBuffer(section);
    }

    CORE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"AddSectionAPIT", "tag:%d; section count:%d; status:%d",
               self->tag, slot_number, status ));
}

/*******************************************************************************
 *
 *  Function Name : FreeSectionsAPIT
 *  Description   :
 *
 *  Parameters    : SUB_TABLE_APIT *self
 *
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
static void FreeSectionsAPIT(SUB_TABLE *self)
{

    ResetAllSectionSlots(((SUB_TABLE_APIT*)self)->tag);

    self->section_count = 0;
    self->section = NULL;
    self->version_number = 0;

    SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
    RESET_STATUS(self->status, ST_COMPLETE);

}

