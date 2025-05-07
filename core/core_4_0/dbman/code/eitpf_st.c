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
*  Task/Module Name    :  DB Manager: Sub-table
*  File Name           :  eitpf_st.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Subtable general class definitions. We have two
*                         general class types to be used in common tables or
*                         in tables xconnection-dependant.
*                         Some of the methods implemented here as generic
*                         are used also in private implementation of
*                         SUB_TABLE_CLASS in several tables.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:24  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"

/* Intermodule includes */
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#include "eitscfl.h"
#endif
#include "ca_core.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"

void SubTableParamsEITPF(SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params);
void FreeSectionsEITPF(SUB_TABLE *self);


/* generic sub-table class instantiation to be used with multiple xconn tables */
const SUB_TABLE_CLASS sub_table_class_eit_pf =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParamsEITPF,
    AcquisitionParams,
    SubTableSectionAcquired,
    SubTableStatus,
    FreeSectionsEITPF,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionSubTable,	/* xconn is stored in the sub_table */
    GetXconnectionSubTable, /* xconn is read form sub_table */
    GetNextXlink
};


/*******************************************************************************
 *
 *  Function Name : SubTableParamsEITPF
 *  Description   : Get sub_table_params of given subtable
 *
 *  Parameters    : SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SubTableParamsEITPF(SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params)
{
    sub_table_params->table_id = (*self->parent->class->GetTableId)(self->parent, self);
    sub_table_params->table_id_extension_1  = self->table_id_extension_1;
    sub_table_params->sub_table_id_mask     = EXTENSIONS_1;
}

/*******************************************************************************
 *
 *  Function Name : FreeSectionsEITPF
 *  Description   : Free sections of eitpf subtable.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeSectionsEITPF(SUB_TABLE *self)
{
    SECTION *free_section;
    SECTION *next_section;

    free_section = self->section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    self->section_count = 0;
    self->section = NULL;
    self->version_number = 0;

    SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
    RESET_STATUS(self->status, ST_COMPLETE);
    RESET_STATUS(self->status, ST_NEW_VERSION);
    RESET_STATUS(self->status, ST_SUPPLEMENTARY);

}


