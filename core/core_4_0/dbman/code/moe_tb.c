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
*  Task/Module Name    :  DBManager: Multioffer Event Table
*  File Name           :  moe_tb.c
*  Author              :  Saravanan V
*  Originated          :  19/02/08
*
*  Description         :  Initialisation and internal methods of MOE.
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
#include "database.h"
#include "xt_t048.h"
#include "dbconfig.h"
#include "coretask.h"
#include "sienq.h"  /* only for Distill Section */
#include "coredbg.h"
#include "ca_core.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "freelist.h"
#include "schduler.h"
#include "moe_st.h"
#include "moe_tb.h"
#include "mocontrol.h"
#include "moevent.h"

#ifdef PPV_MULTIOFFER_SUPPORT
static void NewTransportStreamMOE(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteMOE(TABLE *self, SUB_TABLE *sub_table);
static TABLE *MoeMatchTableId(USHORT table_id);
static STATUS EnableMOEAcquisition(TABLE *self, USHORT event_subtable_id );
static STATUS DisableMOEAcquisition(TABLE *self);

/* MOE table class object instantiation */
const TABLE_CLASS_MOE class_moe =
{
   InitialiseTable,
   ScheduleTable,
   DescheduleTable,
   XconnectionCreated,
   XconnectionDestroyed,
   NewTransportStreamMOE,
   SubTableCompleteMOE,
   GetFirstSubTable,
   GetTableId,
   GetTimeout,
   GetPid,
#ifdef NORTH_AMERICAN_CABLE
   SearchForSubTable,
   SetAcqController,
   GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
   MoeMatchTableId,
   EnableMOEAcquisition,
   DisableMOEAcquisition
};

/* MOE table object instantiation */

TABLE_MOE table_moe =
{
   &class_moe,
   MOE,
   0,
   0,
   NULL,
   (ACQUISITION_CONTROLLER *)&scheduler,
   NULL,
   FALSE           /* negative filtering */
};

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamMOE
 *  Description   : This will be executed only in the case of MOE table collection
 *                : started and stopped before the completion. This might happen
 *                : when there is signal loss.
 *                : Note: The MOE acquisition is triggered from MOC (control table)
 *                : table collection completion.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_moe, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamMOE(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    MO_SUBTABLE_COLLECTON_INFO mo_collection_info = { 0 };

    MOControl_GetSubtableCollectionInfo( &mo_collection_info );
    if ( ( mo_collection_info.moe_subtable_initial_collection_status == MO_TABLE_COLLECTON_STARTED ) ||
            ( mo_collection_info.moe_subtable_collection_status == MO_TABLE_COLLECTON_STARTED ))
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
                 * MOE is collection is already started. It means, adding subtable and extension
                 * is already done. So in this case only schedule the table with existing params
                 */

                sub_table = self->sub_table;
                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY );
                MOE_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamMOE", "PPV Multioffer ScheduleSubTable\n" ));
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteMOE
 *  Description   :
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteMOE(TABLE *self, SUB_TABLE *sub_table)
{
   USHORT subtable_id_to_collect = MO_INVALID_SUBTABLE_ID;

   MOE_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteMOE","SubTable[%d] Mask[%d] ST_COMPLETE[%d] ST_UNAVAILABLE[%d]", sub_table->table_id_extension_1, sub_table->type,
    ((*sub_table->class->Status)(sub_table, ST_COMPLETE)), ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE )) ));

      TID_EXTENSIONS st_extensions = {0};
      (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

   if (((*sub_table->class->Status)(sub_table, ST_COMPLETE)) ||
      (((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE )) && (st_extensions.sub_table_id_mask != EXTENSIONS_NONE)))
   {
      DisableMOEAcquisition(self);

      if ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE ))
      {
         MOE_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteMOE","SubTable ST_UNAVAILABLE[%d]", sub_table->table_id_extension_1));
      }

      if ( st_extensions.sub_table_id_mask == EXTENSIONS_NONE )
      {
         MOControl_UpdateMEventTabletableCollectionStatus( MO_TABLE_COLLECTON_COMPLETED, TRUE, MO_INVALID_SUBTABLE_ID );
      }
      else
      {
         /*
          * 1. Clear the processed event subtable update bit
          * 2. Check whether some more update bits to be processed
          * 3. If all the bits are processed, set the collection completion status
          * 4. If some more bits are yet to be processed, get the subtable ID and trigger subtable acquisition
          */

         MOControl_UpdateMEventTabletableCollectionStatus( MO_TABLE_COLLECTON_STARTED, FALSE, st_extensions.table_id_extension_1 );

         MOControl_GetEventSubtableIDToCollect( &subtable_id_to_collect );
         if ( subtable_id_to_collect == MO_INVALID_SUBTABLE_ID )
         {
            /* Collection completed, no more update bits to process*/
            MOControl_UpdateMEventTabletableCollectionStatus( MO_TABLE_COLLECTON_COMPLETED, FALSE, MO_INVALID_SUBTABLE_ID );
         }
         else
         {
             MOEvent_DeleteEventRecord( subtable_id_to_collect );
             EnableMOEAcquisition( self, subtable_id_to_collect );
         }
      }
   }
}


/*******************************************************************************
 *
 *  Function Name : MoeMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *MoeMatchTableId(USHORT table_id)
{
   if( table_id == TID_MOE )
   {
       return((TABLE *)&table_moe);
   }
   return(NULL);
}


/*******************************************************************************
 *
 *  Function Name : EnableMOEAcquisition
 *  Description   : Enables the MOE acquisition
 *                : Note:This function will be invoked in two different scnarios
 *                :  1. No extension set case(Initial Acquisition)
 *                :  2. Set event subtable ID as extension(Only to acquire the
 *                :     updates)
 *  Parameters    : TABLE *self
 *                : USHORT event_subtable_id
 *  Changes       : table_moe and scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableMOEAcquisition(TABLE *self, USHORT event_subtable_id )
{
   TID_EXTENSIONS st_extensions;
   STATUS status = NOT_OK;
   SUB_TABLE *sub_table;

   if((sub_table = (*self->class->GetFirstSubTable)(self, GetCommonXconnectionNumber())) == NULL)
   {
     if((sub_table = (*free_moe_sub_tables.Pop)(&free_moe_sub_tables)) != NULL)
     {
       if (event_subtable_id == MO_INVALID_SUBTABLE_ID )
       {
          /* Initial acquisition case */
          st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
       }
       else
       {
          /* Table update case */
          ((SUB_TABLE_MOE*)sub_table)->moe_section_rcvd_bitmask = 0;
          st_extensions.sub_table_id_mask = EXTENSIONS_1;
          st_extensions.table_id_extension_1 = event_subtable_id;
       }

       (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
       AddSubTable(self, sub_table);
       (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
       status = OK;
     }
   }
   else
   {
      if (event_subtable_id == MO_INVALID_SUBTABLE_ID )
       {
          /* Initial acquisition case */
          st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
       }
       else
       {
          /* Table update case */
          ((SUB_TABLE_MOE*)sub_table)->moe_section_rcvd_bitmask = 0;
          st_extensions.sub_table_id_mask = EXTENSIONS_1;
          st_extensions.table_id_extension_1 = event_subtable_id;
       }
       (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
       (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
       status = OK;
   }
   MOE_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableMOEAcquisition", "ev_sub_id [%d] status[%d] sub_table->status[%d]", event_subtable_id, status, sub_table->status ));
   return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableMOEAcquisition
 *  Description   : Disable the acquisition of the MOE
 *                : Note:This function will be invoked in two different scnarios
 *                :  1. No extension set case
 *                :  2. Set event subtable ID as extension
 *                :  To handle both the case, it always extracts the extension
 *                :  and uses the same to disable the acquisiton
 *  Parameters    : TABLE *self
 *
 *  Changes       : table_moe and scheduler.
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableMOEAcquisition(TABLE *self)
{
   SUB_TABLE *sub_table;
   TID_EXTENSIONS st_extensions;
   STATUS status = NOT_OK;

   st_extensions.table_id_extension_1 = MO_INVALID_SUBTABLE_ID;
   st_extensions.sub_table_id_mask = EXTENSIONS_NONE;

   /* Considering that there will be always one subtable for MOE collection*/
   if((sub_table = (*self->class->GetFirstSubTable)(self, GetCommonXconnectionNumber())) != NULL)
   {
      (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
      (*sub_table->class->FreeSections)(sub_table);
      status = OK;
   }

   MOE_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableMOEAcquisition", "Status[%d]", status ));
   return(status);
}

#endif /* PPV_MULTIOFFER_SUPPORT */

