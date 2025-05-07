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
*  Task/Module Name    :  DBManager: Multioffer offer Table
*  File Name           :  moo_tb.c
*  Author              :  Saravanan V
*  Originated          :  19/02/08
*
*  Description         :  Initialisation and internal methods of MOO.
*                         This is a common table, acquired only in one
*                         xconnection (normally live_viewing).
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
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
#include "api_cmm.h"
#include "apidbm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "dbconfig.h"
#include "coredbg.h"
#include "ca_core.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "moo_tb.h"
#include "moo_st.h"
#include "mocontrol.h"
#include "mooffer.h"

#ifdef PPV_MULTIOFFER_SUPPORT
static void NewTransportStreamMOO(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteMOO(TABLE *self, SUB_TABLE *sub_table);
static TABLE *MooMatchTableId(USHORT table_id);
static STATUS EnableMOOAcquisition(TABLE *self);
static STATUS DisableMOOAcquisition(TABLE *self);


/* MOO table class object instantiation */
const TABLE_CLASS_MOO class_moo =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamMOO,
    SubTableCompleteMOO,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    MooMatchTableId,
    EnableMOOAcquisition,
    DisableMOOAcquisition
};

/* MOO table object instantiation */

TABLE_MOO table_moo =
{
   &class_moo,
   MOO,
   0,
   0,
   NULL,
   (ACQUISITION_CONTROLLER *)&scheduler,
   NULL,
   FALSE           /* negative filtering */
};

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamMOO
 *  Description   : This will be executed only in the case of MOO table collection
 *                : started and stopped before the completion. This might happen
 *                : when there is signal loss.
 *                :  Note: The offer acquisition is triggered from MOC(control table)
 *                :         table collection completion.
 *                :
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_moo, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamMOO(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    MO_SUBTABLE_COLLECTON_INFO mo_collection_info = { 0 };

    MOControl_GetSubtableCollectionInfo( &mo_collection_info );

    if ( mo_collection_info.moo_subtable_collection_status == MO_TABLE_COLLECTON_STARTED )
    {
        SUB_TABLE *sub_table;
        if((GetCommonXconnectionNumber() == xconnection) && (self->sub_table != NULL))
        {
            sub_table = self->sub_table;
            if(ActionStopSIAcquire(self,transport_ref) != OK)
            {
                /* disable the table acquisition for other network and return */
                while (sub_table != NULL)
                {
                    SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
                return;
            }
            else
            {
                /* enable the table acquisition and proceed */
                while (sub_table != NULL)
                {
                    RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
            }
        }

        if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
        {
            /* Check if the xconnection with new TS is being used to keep this table */
            if (GetCommonXconnectionNumber() == xconnection)
            {

                   /*
                   * MOO collection has already started. It means, adding subtable and extension
                   * is already done. So in this case only schedule the table with existing params
                   */
                sub_table = self->sub_table;

                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY );
                MOO_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamMOO", " PPV Multioffer ScheduleSubTable\n" ));
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteMOO
 *  Description   : Notify MOO collection status as complete
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_moo
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteMOO(TABLE *self, SUB_TABLE *sub_table)
{
    if ((*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
         MOO_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteMOO"," "));

         DisableMOOAcquisition( self );
         MOControl_UpdateMOfferTableCollectionStatus( MO_TABLE_COLLECTON_COMPLETED );
    }
    else if ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE ))
    {
       (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY );
    }
}


/*******************************************************************************
 *
 *  Function Name : MooMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *MooMatchTableId(USHORT table_id)
{
    TABLE *return_table = NULL;
    if( table_id == TID_MOO )
    {
        return_table = (TABLE *)&table_moo;
    }
    return(return_table);
}


/*******************************************************************************
 *
 *  Function Name : EnableMOOAcquisition
 *  Description   : Enable the acquisition of MOO tables.
 *
 *  Parameters    : TABLE *self
 *
 *  Changes       : table_moo and scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableMOOAcquisition( TABLE *self)
{
   TID_EXTENSIONS st_extensions;
   STATUS status = NOT_OK;
   SUB_TABLE *sub_table;
   USHORT bit_mask_count;

   if((sub_table = (*self->class->GetFirstSubTable)(self, GetCommonXconnectionNumber())) == NULL)
   {
     if((sub_table = (*free_moo_sub_tables.Pop)(&free_moo_sub_tables)) != NULL)
     {
       st_extensions.sub_table_id_mask = EXTENSIONS_NONE;

       (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
        /* Reset the section received mask before you schedule the table */
       for (bit_mask_count = 0; bit_mask_count < MAX_MOO_SECTIONS_BIT_FLAG; ++bit_mask_count)
       {
          ((SUB_TABLE_MOO*)sub_table)->moo_section_rcvd_bitmask[bit_mask_count] = 0;
       }
       AddSubTable(self, sub_table);
       (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
       status = OK;
     }
   }
   else
   {
       st_extensions.sub_table_id_mask = EXTENSIONS_NONE;

       (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
        /* Reset the section received mask before you schedule the table */
       for (bit_mask_count = 0; bit_mask_count < MAX_MOO_SECTIONS_BIT_FLAG; ++bit_mask_count)
       {
          ((SUB_TABLE_MOO*)sub_table)->moo_section_rcvd_bitmask[bit_mask_count] = 0;
       }
       (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
       status = OK;
   }
   MOO_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableMOOAcquisition", "status[%d] sub_table->status[%d]", status, sub_table->status ));
   return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableMOOAcquisition
 *  Description   : Disable the acquisition of the MOO
 *
 *  Parameters    : TABLE *self
 *
 *
 *  Changes       : table_moo and scheduler.
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableMOOAcquisition(TABLE *self)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;
  STATUS status = NOT_OK;

  st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
  if((sub_table = (*self->class->GetFirstSubTable)(self, GetCommonXconnectionNumber())) != NULL)
  {
      (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
      (*sub_table->class->FreeSections)(sub_table);
      status = OK;
   }
  MOO_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableMOOAcquisition", "status[%d]", status ));
  return(status);
}

#endif /* PPV_MULTIOFFER_SUPPORT */

