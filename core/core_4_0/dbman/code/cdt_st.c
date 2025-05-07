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
*  File Name           :  cdt_st.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Internal methods to manage CDT sub_tables.
*                         CDT is acquired only in one xconnection, normally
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
#include "cdt_tb.h"
#include "schduler.h"
#include "cdt_st.h"

static void SubTableSectionAcquiredCDT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void SetAcquisitionParamsCDT(SUB_TABLE *self, USHORT pid, USHORT timeout, UBYTE section_number);
static void AcquisitionParamsCDT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);

/* download cdt sub-table class instantiation */
const SUB_TABLE_CLASS_CDT sub_table_class_cdt =
{
  LockSubTable,
  UnlockSubTable,
  SetNextSubTable,
  GetNextSubTable,
  SetExtensions,
  GetExtensions,
  AllocationState,
  SubTableParams,
  AcquisitionParamsCDT,
  SubTableSectionAcquiredCDT,
  SubTableStatus,
  FreeSections,
  GetFirstSection,
  SetPriority,
  GetPriority,
  SetXconnectionCommon,
  GetXconnectionCommon,
  GetNextSubTable,		/* xconn independant */
  SetAcquisitionParamsCDT,
};


/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredCDT
 *  Description   : Controls the arrival of a CDT subtable, including CRC
 *                  checking, version number, etc.
 *
 *  Parameters    : SUB_TABLE *self
 *					BOOLEAN new_version
 *					SECTION *section
 *					XCONNECTION xconnection
 *  Changes       : table_cdt and scheduler
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableSectionAcquiredCDT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
	UBYTE new_version_number;

	if (new_version)
	{
		if (section != NULL)
		{
			if(STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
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

			if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))
			{
				if((*self->class->GetXconnection)(self) == xconnection)
				{
					if ((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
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
						(void)(*self->class->Unlock)(self);
						(*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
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


/*******************************************************************************
 *
 *  Function Name : SetAcquisitionParamsCDT
 *  Description   : Fill in the acquisition params of the CDT in the sub_table
 *                  given as parameter.
 *
 *  Parameters    : SUB_TABLE *self
 *					USHORT pid
 *					USHORT timeout
 *					UBYTE section_number
 *  Changes       : subtable given
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetAcquisitionParamsCDT(SUB_TABLE *self, USHORT pid, USHORT timeout, UBYTE section_number)
{
  ((SUB_TABLE_CDT *)self)->pid = pid;
  ((SUB_TABLE_CDT *)self)->timeout = timeout;
  ((SUB_TABLE_CDT *)self)->section_number = section_number;
}


/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsCDT
 *  Description   : Extract the acquisition params from the sub_table given
 *					and fill in the output parameters acquisition_params and
 *					timeout.
 *
 *  Parameters    : SUB_TABLE *self
 *					ACQUISITION_PARAMETERS *acq_params
 *					USHORT *timeout
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
static void AcquisitionParamsCDT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;

    acquisition_params->pid = ((SUB_TABLE_CDT *)self)->pid;
    acquisition_params->first_section_number = ((SUB_TABLE_CDT *)self)->section_number;
    acquisition_params->last_section_number = ((SUB_TABLE_CDT *)self)->section_number;

    /* Added for the more stringent HDI checks */
    acquisition_params->version_number = self->version_number;
    *timeout = ((SUB_TABLE_CDT *)self)->timeout;

    if (self->section != NULL)
    {
        acquisition_params->acquisition_mask = ACQUIRE_SECTIONS_VERSION;
    }
    else
    {
        acquisition_params->acquisition_mask = ACQUIRE_SECTIONS;
    }
}

