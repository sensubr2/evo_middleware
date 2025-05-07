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

#ifdef DSMCC_USED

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
#include "dsmcc_st.h"
#include "schduler.h"

static void SetDsmccPid(SUB_TABLE *self, USHORT dsmcc_pid);
static void SetDsmccTableId(SUB_TABLE *self, UBYTE dsmcc_msg_type);
static void SetDsmccTimeout(SUB_TABLE *self, USHORT timeout);
static void SetDsmccUpdate(SUB_TABLE *self, BOOLEAN update);
static void AcquisitionParamsDSMCC(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
static void DsmccSubTableSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconection);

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
  GetNextSubTable,		/* xconn independant */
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
 *  Function Name : DsmccSectionAcquired
 *  Description   : Like normal type but with lock on adding section only
 *                      not waiting for sub table complete.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void DsmccSubTableSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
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
						AddSection(self, section);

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

#else
static char DummyVar; /* ST20 compiler doesn't like empty files */
#endif



