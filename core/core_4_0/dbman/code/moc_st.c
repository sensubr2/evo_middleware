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
*  Task/Module Name    :  DBManager: MOC Sub-table
*  File Name           :  moc_st.c
*  Author              :  Saravanan V
*  Originated          :  07/03/08
*
*  Description         :  MOC subtable methods.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:    $$Author:     $$Date:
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
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"


/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "enqutils.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "sienq.h" /* only for Distill Section */
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "mocontrol.h"

#ifdef PPV_MULTIOFFER_SUPPORT
extern void ParseMocSection ( UBYTE* moc_section );

/* overriding methods of generic sub table class */
static void SubTableSectionAcquiredMOC(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void InvalidateMOCSectionsAcquired(SUB_TABLE *self);
static void AddMOCSection(SUB_TABLE *self, SECTION *section);


const SUB_TABLE_CLASS sub_table_class_moc =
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
    SubTableSectionAcquiredMOC,
    SubTableStatus,
    InvalidateMOCSectionsAcquired,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionCommon,        /* it shouldn't be used with this table */
    GetXconnectionCommon,
    GetNextSubTable            /* this table storage is not based on xconn */
};

/*******************************************************************************
*
*  Function Name : SubTableSectionAcquiredMOC
*  Description   : Process the arrival of a new PPV Control Table section.
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_moc, scheduler...
*  Returns       : None.
*
******************************************************************************/
static void SubTableSectionAcquiredMOC(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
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
						 * 2. ST_UPDATING is means sub table is already locked, so relase it
						 * 3. Reset the ST_UPDATING of subtable, notify the sub table completion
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
						 * 2. Reset sub table ST_NEW_VERSION status, as we are not looking for any new version
						 * 3. Notify the sub table completion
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
							MOC_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMOC", "Self Ver[%d] New Ver[%d]\n", self->version_number, new_version_number ));
							if (!STATUS_SET(self->status, ST_EMPTY))
							{
								if (self->version_number != new_version_number)
								{
									/* This new version, so invalidate the old version */
									self->version_number = new_version_number;
									InvalidateMOCSectionsAcquired(self);
								}
							}
							else
							{
								/* Receiving the first version, preserve the version number */
								self->version_number = new_version_number;
							}
							AddMOCSection(self, section);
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
		else /* no memory available for acquisition */
		{
			/* some memory freeing based upon priority */
		}
	}
	else    /* version unchanged */
	{
		MOC_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMOC", "Version unchanged" ));
		if (STATUS_SET(self->status, ST_UPDATING))
		{
			RESET_STATUS(self->status, ST_UPDATING);
		}
		(*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
	}
}


/*******************************************************************************
*
*  Function Name : AddMOCSection
*  Description   : Add new section to a MOC subtable.
*
*  Parameters    : SUB_TABLE *self, SECTION *section
*  Changes       : table_moc
*  Returns       : None.
*
******************************************************************************/
static void AddMOCSection(SUB_TABLE *self, SECTION *section)
{
	UBYTE section_number, last_section_number,version;
	UBYTE *moc_section_data = NULL;
	USHORT subtable_id;

	moc_section_data = (*section->class->GetSectionData)(section);
	if ( moc_section_data != NULL )
	{
		section_number = moc_section_data[6];
		last_section_number = moc_section_data[7];
		subtable_id = (( moc_section_data [3] << 8 ) | moc_section_data [4] );
		version = SECTION_VERSION ( moc_section_data [5] );

		MOC_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddMOCSection", "PPV Multioffer TID [%2x] SN [%2x] LSN [%2x] SUID [%d] Ver [%d]\n", moc_section_data[0],
																																	section_number,
																																	last_section_number,
																																	subtable_id,
																																	version ));
		/*
		 * Note: PPV control sub table size will be less than 1K, it means, the section number and
		 *       the last section number will always be 0
		 */
		ParseMocSection( moc_section_data );
		SET_STATUS(self->status, ST_COMPLETE);
	}
}


/*******************************************************************************
*
*  Function Name : InvalidateMOCSectionsAcquired
*  Description   : Reset sections acquired of given MOC subtable.
*
*  Parameters    : SUB_TABLE *self
*  Changes       : table_moc
*  Returns       : None.
*
******************************************************************************/
static void InvalidateMOCSectionsAcquired(SUB_TABLE *self)
{
    SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
    RESET_STATUS(self->status, ST_COMPLETE);
    RESET_STATUS(self->status, ST_NEW_VERSION);

    MOC_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InvalidateMOCSectionsAcquired"," PPV Multioffer "));
}

#endif /* PPV_MULTIOFFER_SUPPORT */

