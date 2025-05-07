/*****************************************************************************
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  DBManager: MOX Sub-table
*  File Name           :  mox_st.c
*  Author              :  Saravanan V
*  Originated          :  19/02/08
*
*  Description         :  MOX subtable methods.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*****************************************************************************/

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
#include "api_cmm.h"
#include "apidbm.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"


/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"         /* only for Distill Section */
#include "enqutils.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "cmi_cmm.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "moextend.h"

#ifdef PPV_MULTIOFFER_SUPPORT
/* overiding methods of generic sub table class */
static void SubTableSectionAcquiredMOX(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void InvalidateMOXSectionsAcquired(SUB_TABLE *self);
static void AddMOXSection(SUB_TABLE *self, SECTION *section);

/* mox sub-table class instantiation */

const SUB_TABLE_CLASS sub_table_class_mox =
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
   SubTableSectionAcquiredMOX,
   SubTableStatus,
   InvalidateMOXSectionsAcquired,
   GetFirstSection,
   SetPriority,
   GetPriority,
   SetXconnectionCommon,        /* it shouldn't be used with this table */
   GetXconnectionCommon,
   GetNextSubTable            /* this table storage is not based on xconn */
};

/*******************************************************************************
*
*  Function Name : SubTableSectionAcquiredMOX
*  Description   : Process the arrival of a new PPV Event Table section.
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_mox, scheduler...
*  Returns       : None.
*
******************************************************************************/
static void SubTableSectionAcquiredMOX(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
	UBYTE new_version_number;

	if (new_version)
	{
		if (section != NULL)
		{
			if((*self->class->GetXconnection)(self) == xconnection)
			{
				if(STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
				{
					if (STATUS_SET(self->status, ST_UPDATING))
					{
						/*
						 *  ST_NO_SI_ACQUIRE case
						 *  --------------------
						 * 1. Free the received sections
						 * 2. ST_UPDATING is means subtable is already locked, so release it
						 * 3. Reset the ST_UPDATING of subtable, notify the subtable completion
						 * 4. Return from this function
						 */
						FreeSections(self);
						(void)(*self->class->Unlock)(self);
						RESET_STATUS(self->status, ST_UPDATING);
					}
					else
					{
						/*
						 *  ST_NO_SI_ACQUIRE case and not ST_UPDATING
						 *  ------------------------------------------
						 * 1. Free the received section
						 * 2. Reset subtable ST_NEW_VERSION status, as we are not looking for any new version
						 * 3. Notify the subtable completion
						 * 4. Return from this function
						 */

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
					if((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
					{	/* parent table locked */
						if (!STATUS_SET(self->status, ST_UPDATING))
						{
							SET_STATUS(self->status, ST_UPDATING);
						}

						if (STATUS_SET(self->status, ST_UPDATING))       /* parent table locked */
						{
							new_version_number = (*section->class->GetVersionNumber)(section);
							if (!STATUS_SET(self->status, ST_EMPTY))
							{
								if (self->version_number != new_version_number)
								{
									/* This is new version, so invalidate the old version */
									self->version_number = new_version_number;
									InvalidateMOXSectionsAcquired(self);
								}
							}
							else
							{
								/* Receiving the first version, preserve the version number */
								self->version_number = new_version_number;
							}
							MOX_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMOX", "Self Ver[%d] New Ver[%d]\n", self->version_number, new_version_number ));
							AddMOXSection(self, section);
							if (STATUS_SET(self->status, ST_COMPLETE))
							{
								RESET_STATUS(self->status, ST_UPDATING);
								(*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
							}
						}
						(void)(*self->class->Unlock)(self);
					}
				}
			}

		(void) FreeSectionBuffer(section);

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
			RESET_STATUS(self->status, ST_UPDATING);
		}
		(*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
	}
}


/*******************************************************************************
*
*  Function Name : AddMOXSection
*  Description   : Add new section to a MOX subtable.
*
*  Parameters    : SUB_TABLE *self, SECTION *section
*  Changes       : table_mox
*  Returns       : None.
*
******************************************************************************/
static void AddMOXSection(SUB_TABLE *self, SECTION *section)
{
   UBYTE section_number, last_section_number;
   UBYTE *ppv_extended_section = NULL;

   ppv_extended_section = (*section->class->GetSectionData)(section);
   if ( ppv_extended_section != NULL )
   {
      section_number = ppv_extended_section[6];
      last_section_number = ppv_extended_section[7];

      MOX_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddMOXSection", "PPV Multioffer TID [%2x] SN [%2x] LSN [%2x] Offer Table \n", ppv_extended_section[0], section_number, last_section_number ));

      /* Only one section available */
      ParseMoxSection( ppv_extended_section );
      SET_STATUS(self->status, ST_COMPLETE);
   }
}


/*******************************************************************************
*
*  Function Name : InvalidateMOXSectionsAcquired
*  Description   : Reset sections acquired of given MOX subtable.
*
*  Parameters    : SUB_TABLE *self
*  Changes       : table_mox
*  Returns       : None.
*
******************************************************************************/
static void InvalidateMOXSectionsAcquired(SUB_TABLE *self)
{
	SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
	RESET_STATUS(self->status, ST_COMPLETE);
	RESET_STATUS(self->status, ST_NEW_VERSION);

	MOX_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InvalidateMOXSectionsAcquired", "PPV Multioffer \n" ));
}


#endif /* PPV_MULTIOFFER_SUPPORT */

