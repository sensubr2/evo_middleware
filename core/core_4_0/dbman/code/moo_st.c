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
*  Task/Module Name    :  DBManager: MOO Sub-table
*  File Name           :  moo_st.c
*  Author              :  Saravanan V
*  Originated          :  19/02/08
*
*  Description         :  MOO subtable methods.
*                      :
*
******************************************************************************/

/* ANSI Includes */
#include <string.h>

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
#include "sienq.h" /* only for Distill Section */
#include "enqutils.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "mocontrol.h"
#include "mooffer.h"
#include "moo_st.h"

#ifdef PPV_MULTIOFFER_SUPPORT
extern void ParseMooSection ( UBYTE* moo_section );

/* overriding methods of generic sub table class */
static void SubTableSectionAcquiredMOO(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void InvalidateMOOSectionsAcquired(SUB_TABLE *self);
static void AddMOOSection(SUB_TABLE *self, SECTION *section);
static void AcquisitionParamsMOO(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);


/* mooffer sub-table class instantiation */
const SUB_TABLE_CLASS_MOO sub_table_class_moo =
{
   LockSubTable,
   UnlockSubTable,
   SetNextSubTable,
   GetNextSubTable,
   SetExtensions,
   GetExtensions,
   AllocationState,
   SubTableParams,
   AcquisitionParamsMOO,
   SubTableSectionAcquiredMOO,
   SubTableStatus,
   InvalidateMOOSectionsAcquired,
   GetFirstSection,
   SetPriority,
   GetPriority,
   SetXconnectionCommon,        /* it shouldn't be used with this table */
   GetXconnectionCommon,
   GetNextSubTable            /* this table storage is not based on xconn */
};

/*******************************************************************************
*
*  Function Name : SubTableSectionAcquiredMOO
*  Description   : Process the arrival of a new PPV Offer Table section.
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_moo, scheduler...
*  Returns       : None.
*
******************************************************************************/
static void SubTableSectionAcquiredMOO(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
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
									/* This new version, so invalidate the old version */
									self->version_number = new_version_number;
									InvalidateMOOSectionsAcquired(self);
								}
							}
							else
							{
								/* Receiving the first version, preserve the version number */
								self->version_number = new_version_number;
							}
							MOO_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMOO", "Self Ver[%d] new_version [%d]\n", self->version_number, new_version_number ));
							AddMOOSection(self, section);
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
*  Function Name : AddMOOSection
*  Description   : Add new section to a MOO subtable.
*
*  Parameters    : SUB_TABLE *self, SECTION *section
*  Changes       : table_moo
*  Returns       : None.
*
******************************************************************************/
static void AddMOOSection(SUB_TABLE *self, SECTION *section)
{
    UBYTE section_number, last_section_number, bitcounter = 0, version;
    UBYTE *moo_section_data = NULL;

    moo_section_data = (*section->class->GetSectionData)(section);
    if ( moo_section_data != NULL )
    {
       section_number = moo_section_data[6];
       last_section_number = moo_section_data[7];
       version = SECTION_VERSION ( moo_section_data [5] );

       MOO_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddMOOSection", "PPV Multioffer TID [%2x] SN [%2x] LSN [%2x] version[%d] \n", moo_section_data[0],
                                                                                              section_number,
                                                                                              last_section_number,
                                                                                              version ));
       /*
        * 1. Check whether we have received all the sections this version and
        * 	set the subtable status as ST_COMPLETE to start monitoring
        * 2. To collect the remaining sections of this table, set the subtable
        * 	status as ST_NEW_VERSION and reset ST_EMPTY status
        */

        /* Check whether this section is already received or not */
        if( !(((SUB_TABLE_MOO*)self)->moo_section_rcvd_bitmask [section_number / sizeof(ULONG)] & ( 1 << (section_number % sizeof(ULONG)))) )
        {
           /* This is new section parse it and set the bit also */
           ParseMooSection((*section->class->GetSectionData)(section));
           /* Based on parsing status set the bit */
           ((SUB_TABLE_MOO*)self)->moo_section_rcvd_bitmask [section_number / sizeof(ULONG)] |= ( 1 << (section_number % sizeof(ULONG)));
        }

        /* Check whether we have received all sections or not, if not look for more sections */
        for ( bitcounter =0; bitcounter <= last_section_number; ++bitcounter )
        {
           if (!(((SUB_TABLE_MOO*)self)->moo_section_rcvd_bitmask [bitcounter / sizeof(ULONG)] & ( 1 << (bitcounter % sizeof(ULONG)))) )
           {
              break;
           }
        }

        if ( bitcounter > last_section_number )
        {
           SET_STATUS(self->status, ST_COMPLETE);
        }
        else
        {
           RESET_STATUS(self->status, ST_EMPTY);
           SET_STATUS(self->status, ST_NEW_VERSION);
        }
    }
}


/*******************************************************************************
*
*  Function Name : InvalidateMOOSectionsAcquired
*  Description   : Reset sections acquired of given MOO subtable.
*
*  Parameters    : SUB_TABLE *self
*  Changes       : table_moo
*  Returns       : None.
*
******************************************************************************/
static void InvalidateMOOSectionsAcquired(SUB_TABLE *self)
{
    SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
    RESET_STATUS(self->status, ST_COMPLETE);
    RESET_STATUS(self->status, ST_NEW_VERSION);
    MOO_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InvalidateMOOSectionsAcquired", " " ));
}

/*******************************************************************************
*
*  Function Name : AcquisitionParamsMOO
*  Description   : Get acquisition params of given subtable.
*
*  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params
*                  USHORT *timeout
*  Changes       : None.
*  Returns       : None.
*
******************************************************************************/
static void AcquisitionParamsMOO(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;
    acquisition_params->pid = (self->parent->class->GetPid)(self);
    *timeout = (self->parent->class->GetTimeout)(self->parent, self);

    /* Added & moved for the more stringent HDI checks */
    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;

    /* Always acquire the subtable, do not look for any version change */
    acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
    MOO_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AcquisitionParamsMOO", " " ));

}

#endif /* PPV_MULTIOFFER_SUPPORT */

