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
*  Task/Module Name    :  DBManager: AIT Sub-table
*  File Name           :  ait_st.c
*  Author              :  Tuttu Sunny
*  Originated          :  11/4/11
*
*  Description         :  AIT subtable methods.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.01  $$Author:   tuttus  $$Date:   Apr 11 2011 14:59:24  $
*
******************************************************************************/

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
#include "api_ait.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "ait_st.h"
#include "ait_tb.h"

static void AcquisitionParamsAIT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);

static void SetXconnectionAITSubTable(SUB_TABLE *self, XCONNECTION xconnection);

static XCONNECTION GetXconnectionAITSubTable(SUB_TABLE *self);

static void SetAitPid(SUB_TABLE *self, USHORT pid);

static void ResetAitPid(SUB_TABLE *self);

static void SubTableSectionAcquiredAIT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);

/* service monitor ait sub-table class instantiation */

const SUB_TABLE_CLASS_AIT sub_table_class_ait =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParamsAIT,
    SubTableSectionAcquiredAIT,
    SubTableStatus,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionAITSubTable,
    GetXconnectionAITSubTable,
    GetNextXlink,
    SetAitPid,
    ResetAitPid
};

/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsAIT
 *  Description   : Get the acquisition params of given subtable and store
 *                  the values in "acquisition_params".
 *
 *  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params,
 *                  USHORT *timeout
 *  Changes       : table_ait
 *  Returns       : None.
 *
 ******************************************************************************/
static void AcquisitionParamsAIT(SUB_TABLE *self,
                                        ACQUISITION_PARAMETERS *acq_params,
                                        USHORT *timeout)
{
    ACQUISITION_PARAMS *acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;

    acquisition_params->pid = ((SUB_TABLE_AIT *)(void *)self)->pid;
    *timeout = (*self->parent->class->GetTimeout)(self->parent, self);
    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;
    acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
}

/*******************************************************************************
 *
 *  Function Name : GetXconnectionAITSubTable
 *  Description   : Gets the X-Connection of this table
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : none
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
static XCONNECTION GetXconnectionAITSubTable(SUB_TABLE *self)
{
    return(((TABLE_AIT *)(void *)(self->parent))->xconnection);
}

/*******************************************************************************
 *
 *  Function Name : SetXconnectionAITSubTable
 *  Description   : Sets the X-Connection of the AIT table.
 *
 *  Parameters    : SUB_TABLE *self
 *                : XCONNECTION xconnection
 *  Changes       : table_ait
 *  Returns       : none
 *
 ******************************************************************************/
static void SetXconnectionAITSubTable(SUB_TABLE *self, XCONNECTION xconnection)
{
    xconnection = xconnection; /* pc lint 715 */
    self = self; /* pc lint 715 */
}

/*******************************************************************************
 *
 *  Function Name : SetAitPid
 *  Description   : Get PID of AIT from the PMT and store the value in given
 *                  subtable.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : table_ait
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetAitPid(SUB_TABLE *self, USHORT pid)
{
    ((SUB_TABLE_AIT *)(void *)self)->pid = pid;
}

/*******************************************************************************
 *
 *  Function Name : ResetAitPid
 *  Description   : Clear PID of given subtable.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : table_ait
 *  Returns       : None
 *
 ******************************************************************************/
static void ResetAitPid(SUB_TABLE *self)
{
    ((SUB_TABLE_AIT *)(void *)self)->pid = AIT_INVALID_APP_PID;
}

/*******************************************************************************
*
*  Function Name : SubTableSectionAcquired
*  Description   : AIT function to process the arrival of a section. Check
*                  CRC, xconnection, version number, section number...
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       :
*  Returns       :
*
******************************************************************************/
static void SubTableSectionAcquiredAIT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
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

            if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection, TRUE ))
            {
              if((*self->class->GetXconnection)(self) == xconnection)
              {
                if ((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))       /* parent table locked */
                {
                    SET_STATUS(self->status, ST_UPDATING);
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
                    (void)(*self->class->Unlock)(self);
                    RESET_STATUS(self->status, ST_UPDATING);

                    if (STATUS_SET(self->status, ST_COMPLETE))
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
        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
    }
}

