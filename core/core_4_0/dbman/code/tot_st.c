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
*  Task/Module Name    :  DB Manager: Time Offset Table Sub-table
*  File Name           :  tot_st.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  TOT subtable methods. Most of them are the
*                         generic ones.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:00:58  $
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

/* API includes */
#include "apitype.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "tot_tb.h"


static void SubTableSectionAcquiredTOT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void AcquisitionParamsTOT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);


/* tot sub-table class instantiation */

const SUB_TABLE_CLASS sub_table_class_tot =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParamsTOT,
    SubTableSectionAcquiredTOT,
    SubTableStatus,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionCommon,
    GetXconnectionCommon,
    GetNextSubTable,		/* xconn independant */
};


/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredTOT
 *  Description   : Process the arrival of a new TOT section.
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       : table_tot
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableSectionAcquiredTOT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
  /* The parameter new_version is unused, but it is passed in to maintain
     a common signature for the subTableComplete functions. */

  if (section != NULL)
  {

	if((*self->class->GetXconnection)(self) == xconnection)
	{
		if(STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
		{
			RESET_STATUS(self->status, ST_NEW_VERSION);
			(void) FreeSectionBuffer(section);

			(*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
			return;
		}
	}

    if((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))
    {
      if((*self->class->GetXconnection)(self) == xconnection)
      {
        self->section = section;
        (*section->class->SetNextSection)(section, NULL);
        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
        SET_STATUS(self->status, ST_COMPLETE);
        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
      }
      else
      {
        (void)FreeSectionBuffer(section);
      }
    }
    else
    {
      (void) FreeSectionBuffer(section);
    }
  }
}


/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsTOT
 *  Description   : Get the acquisition parameter for the given sub_table.
 *
 *  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params,
 *                  USHORT *timeout
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void AcquisitionParamsTOT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;

    acquisition_params->pid = (*self->parent->class->GetPid)(self);
    *timeout = (*self->parent->class->GetTimeout)(self->parent, self);
    acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
    /* Added for the more stringent HDI checks */
    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;

}

