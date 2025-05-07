/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Database Manager
*  File Name           :    sdta_st.c
*  Author              :    SairamG
*  Originated          :    21-02-2010
*
*  Description         :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue            Author                  Date                Time
*
*  $Revision:   1.0  $$Author:   SairamG  $$Date:   Aug 21 2009 20:00:00  $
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
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "ca_core.h"
#include "sienq.h"
#include "si_nq.h"
#include "coretask.h"
#include "svmevent.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "dbman.h"

void AddSectionSDTA(SUB_TABLE *self, SECTION *section);
static void SubTableSectionAcquiredSDTA(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);

const SUB_TABLE_CLASS sub_table_class_sdta =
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
    SubTableSectionAcquiredSDTA,
    SubTableStatus,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionSubTable,     /* CQ 887818 */
    GetXconnectionSubTable,     /* CQ 887818 */
    GetNextXlink                /* CQ 887818 */
};

/*******************************************************************************
 *
 *  Function Name : AddSectionSDTA
 *  Description   : Add the SDT section or free it based on its vaildity. Only
 *                  for satcr the section will be invalid if the sdta section is 
 *                  not for the requested ts which can happen during collision. 
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section
 *  Changes       : 
 *  Returns       : none
 *
 ******************************************************************************/
void AddSectionSDTA(SUB_TABLE *self, SECTION *section)
{
	if (DBMAN_IsSDTASectionValid(
			self->xconnection, section) == TRUE)
	{
		AddSection(self, section);
	}
	else
	{
		(void) FreeSectionBuffer(section); /* moved out common for if and else case */
		FreeSections(self);
	}
}

/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredSDTA
 *  Description   : Processes the arrival of an SDTA section.
 *                  Adds incoming sections to an alternate section list,
 *                  then swaps subtables over when complete. This means
 *                  Service Data is constantly available - even during table update
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       :None
 *  Returns       :void
 *
 ******************************************************************************/
void SubTableSectionAcquiredSDTA(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    UBYTE           new_version_number;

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
                        AddSectionSDTA(self, section);/* CQ 1280208 */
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

