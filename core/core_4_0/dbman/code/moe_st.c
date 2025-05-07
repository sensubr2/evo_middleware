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
*  Task/Module Name    :  DBManager: MOE Sub-table
*  File Name           :  moe_st.c
*  Author              :  Saravanan V
*  Originated          :  19/02/08
*
*  Description         :  MOE subtable methods.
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
#include "moevent.h"
#include "moe_st.h"

#ifdef PPV_MULTIOFFER_SUPPORT
extern USHORT ParseMoeSection( UBYTE* moe_section );

/* overiding methods of generic sub table class */
static void SubTableSectionAcquiredMOE(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void InvalidateMOESectionsAcquired(SUB_TABLE *self);
static void AddMOESection(SUB_TABLE *self, SECTION *section);
static void AcquisitionParamsMOE(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);

const SUB_TABLE_CLASS_MOE sub_table_class_moe =
{
   LockSubTable,
   UnlockSubTable,
   SetNextSubTable,
   GetNextSubTable,
   SetExtensions,
   GetExtensions,
   AllocationState,
   SubTableParams,
   AcquisitionParamsMOE,
   SubTableSectionAcquiredMOE,
   SubTableStatus,
   InvalidateMOESectionsAcquired,
   GetFirstSection,
   SetPriority,
   GetPriority,
   SetXconnectionCommon,        /* it shouldn't be used with this table */
   GetXconnectionCommon,
   GetNextSubTable            /* this table storage is not based on xconn */
};

/*******************************************************************************
*
*  Function Name : SubTableSectionAcquiredMOE
*  Description   : Process the arrival of a new PPV Event Table section.
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_moe, scheduler...
*  Returns       : None.
*
******************************************************************************/
static void SubTableSectionAcquiredMOE(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
	UBYTE new_version_number;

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
					 * 2. ST_UPDATING means subtable is already locked, so release it
					 * 3. Reset the ST_UPDATING of sub table, notify the sub table completion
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
								InvalidateMOESectionsAcquired(self);
							}
						}
						else
						{
							/* Receiving the first version, preserve the version number */
							self->version_number = new_version_number;
						}
						MOE_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredMOE","Self Ver[%d] New Ver[%d]\n", self->version_number, new_version_number ));
						AddMOESection(self, section);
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
}


/*******************************************************************************
*
*  Function Name : AddMOESection
*  Description   : Add new section to a MOE subtable.
*
*  Parameters    : SUB_TABLE *self, SECTION *section
*  Changes       : table_moe
*  Returns       : None.
*
******************************************************************************/
static void AddMOESection(SUB_TABLE *self, SECTION *section)
{
      UBYTE section_number, last_section_number, version, bitcounter = 0;
      UBYTE *moe_section_data = NULL;
      USHORT subtable_id, section_stored_count;
      STATUS status = ST_UPDATING;

      moe_section_data = (*section->class->GetSectionData)(section);
      if ( moe_section_data != NULL )
      {
         TID_EXTENSIONS tid_extensions;
         MO_SUBTABLE_COLLECTON_INFO collecton_info;

         section_number = moe_section_data[6];
         last_section_number = moe_section_data[7];
         subtable_id = (( moe_section_data [3] << 8 ) | moe_section_data [4] );
         version = SECTION_VERSION ( moe_section_data [5] );

         (*self->class->GetExtensions)(self, &tid_extensions);

         MOControl_GetSubtableCollectionInfo( &collecton_info );

         if ( tid_extensions.sub_table_id_mask == EXTENSIONS_NONE )
         {
            section_stored_count = ParseMoeSection( moe_section_data );
            MOE_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddMOESection", "TID [%2x] SN [%2x] LSN [%2x] SUID [%d] Ver [%d] stored[%d] col_info[%d]\n",
                                                                                          moe_section_data[0],
                                                                                                      section_number,
                                                                                                      last_section_number,
                                                                                                      subtable_id,
                                                                                          version,
                                                                                          section_stored_count,
                                                                                          collecton_info.num_event_sections ));

            /* Set the open filter collection completion status by checking num stored sections */
            if ( section_stored_count >= collecton_info.num_event_sections )
            {
               status = ST_COMPLETE;
            }
         }
         else if ( tid_extensions.sub_table_id_mask == EXTENSIONS_1 )
         {
         /*
             * 1. Check whether we have received all sections of this event subtable and
             *    set the subtable status as ST_COMPLETE
             * 2. If not, to collect the remaining sections of this subtable, set the
             *    subtable status as ST_NEW_VERSION and reset ST_EMPTY status
          */

            /* Check whether this section is already received or not, if not process it */
            if( !(((SUB_TABLE_MOE *)self)->moe_section_rcvd_bitmask & ( 1 << section_number )))
            {
               /* This is new section parse it and set the bit also */
               section_stored_count = ParseMoeSection( moe_section_data );
               ((SUB_TABLE_MOE *)self)->moe_section_rcvd_bitmask |= ( 1 << section_number );

            }

            MOE_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddMOESection", "AddMOESection TID [%2x] SN [%2x] LSN [%2x] SUID [%d] Ver [%d] stored[%d] col_info[%d]\n",
                                                                                                     moe_section_data[0],
                                                                                                     section_number,
                                                                                                     last_section_number,
                                                                                                     subtable_id,
                                                                                                     version,
                                                                                                     section_stored_count,
                                                                                                     collecton_info.num_event_sections ));

            /* Check whether we have received all sections or not, if not look for more sections */
            for ( bitcounter =0; bitcounter <= last_section_number; ++bitcounter )
            {
               if (!(((SUB_TABLE_MOE *)self)->moe_section_rcvd_bitmask & ( 1 << bitcounter )))
               {
                  break;
               }
            }

            if ( bitcounter > last_section_number )
            {
               /* Reset the collection bit mask also */
               ((SUB_TABLE_MOE *)self)->moe_section_rcvd_bitmask = 0;
               status = ST_COMPLETE;
            }
         }

         if ( status == ST_COMPLETE )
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
*  Function Name : InvalidateMOESectionsAcquired
*  Description   : Reset sections acquired of given MOE subtable.
*
*  Parameters    : SUB_TABLE *self
*  Changes       : table_moe
*  Returns       : None.
*
******************************************************************************/
static void InvalidateMOESectionsAcquired(SUB_TABLE *self)
{
   SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
   RESET_STATUS(self->status, ST_COMPLETE);
   RESET_STATUS(self->status, ST_NEW_VERSION);
}


/*******************************************************************************
*
*  Function Name : AcquisitionParamsMOE
*  Description   : Get acquisition params of given subtable.
*
*  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params,
*                  USHORT *timeout
*  Changes       : None.
*  Returns       : None.
*
******************************************************************************/
static void AcquisitionParamsMOE(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;
    acquisition_params->pid = (self->parent->class->GetPid)(self);
    *timeout = (self->parent->class->GetTimeout)(self->parent, self);

    /* Added & moved for the more stringent HDI checks */
    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;

    /* always acquire the subtable, do not monitor the version change as it is not need for MOE table */
    acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;

    MOE_ST_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AcquisitionParamsMOE", " " ));

}

#endif /* PPV_MULTIOFFER_SUPPORT */

