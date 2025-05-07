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
*  Task/Module Name    :  DBManager: Multioffer PPV Control Table
*  File Name           :  moc_tb.c
*  Author              :  Saravanan V
*  Originated          :  07/03/08
*
*  Description         :  Initialisation and internal methods of MOC.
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
#include "moc_tb.h"
#include "moo_tb.h"
#include "moe_tb.h"
#include "mocontrol.h"
#include "mooffer.h"
#include "moevent.h"
#include "enqutils.h"

#ifdef PPV_MULTIOFFER_SUPPORT
static void NewTransportStreamMOC(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteMOC(TABLE *self, SUB_TABLE *sub_table);
static TABLE *MocMatchTableId(USHORT table_id);
void MOControl_DiscardAndUpdateOfferData(void);

UBYTE f_moc_previous_version_processed = MO_INVALID_VERSION;
extern UBYTE mo_currency_code[3];
void MOControl_InformLanguageChanged(void);

/* Multi offer control table class object instantiation */
const TABLE_CLASS_MOC class_moc =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamMOC,
    SubTableCompleteMOC,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    MocMatchTableId
};

/* multi offer control table object instantiation */

TABLE_MOC table_moc =
{
    &class_moc,
    MOC,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER *)&scheduler,
    NULL,
    FALSE           /* negative filtering */
};

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamMOC
 *  Description   :
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_moc, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamMOC(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    XCONNECTION common_xconnection_number;

    common_xconnection_number = GetCommonXconnectionNumber();
    if((common_xconnection_number == xconnection) && (self->sub_table != NULL))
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
        if (common_xconnection_number == xconnection)
        {
            /*
             * 1. Remove table which is already scheduled
             * 2. De-schedule the sub table
             * 3. Set the table extensions and xconnection
             * 4. Add the sub table
             * 5. Schedule the table with high priority
             */
            if((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
            {
                if(transport_ref->valid)
                {
                    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
                }
            }
            else
            {
                /*
                 * There is no sub_table instance for this X-Connection so we must
                 * Pop one from the free list stack
                 */
                sub_table = (*free_moc_sub_tables.Pop)(&free_moc_sub_tables);
            }

            st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
            st_extensions.table_id_extension_1 = 0;
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

            AddSubTable(self, sub_table);
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
            MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamMOC","PPV Multioffer ScheduleSubTable\n" ));
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MOControl_DiscardAndUpdateOfferData
 *  Description   : Delete existing offer data and enable acquisiton of fresh data
 *                : Called upon version change and SI language change.
 *                : This function can be called 1. When there is a new version of
 *                : table available and the same is indicated through MOC. 2. When application
 *                : changes the SI language.
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
void MOControl_DiscardAndUpdateOfferData(void)
{
   /*
    * 1. Disable the on going offer table acquisition (if any) and set collection not started state
    * 2. Free all the stored offer records
    * 3. Update the collection status to MO_TABLE_COLLECTON_STARTED
    * 4. Start the acquisition and cache the updated offer information
    *
    *  Note: The offer acquisition can be enabled in two cases, the cases are
    *        a. Whenever the offer database is empty.
    *        b. Whenever the offer update flag is set
    */

   MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_DiscardAndUpdateOfferData","Called by task[%d]", OSGetTaskID()));
   (*table_moo.class->DisableMOOAcquisition)((TABLE *)&table_moo);
   MOOffer_DeleteAllOfferRecords();
   MOControl_UpdateMOfferTableCollectionStatus( MO_TABLE_COLLECTON_STARTED );
   (*table_moo.class->EnableMOOAcquisition)((TABLE *)&table_moo);
}

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteMOC
 *  Description   :
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteMOC(TABLE *self, SUB_TABLE *sub_table)
{
   if ((*sub_table->class->Status)(sub_table, ST_COMPLETE))
   {
      DB_ACCESS_CONTROL mo_offer_table_access, mo_event_table_access;
      MO_SUBTABLE_COLLECTON_INFO mo_collection_info;

      MOControl_GetSubtableCollectionInfo( &mo_collection_info );

      /*
       * Offer table data can be updated only when the offer database
       * memory is in idle state. If it is not in idle state, continue
       * monitoring and update the offer database in next sub table
       * complete call.
       *
       * Note1:Subtable complete is invoked in version unchanged case also
       * Note2:Once WrtieLock is succcess, it has to be unlocked
       */
      if( f_moc_previous_version_processed != mo_collection_info.new_moc_version_to_be_processed )
      {
         if ( MOControl_LockMoDataCache( &mo_offer_table_access, &mo_event_table_access) == OK )
         {
            USHORT numeric_code;
            f_moc_previous_version_processed = mo_collection_info.new_moc_version_to_be_processed;
            CA_GetCurrencyCode(&numeric_code);
            GetCurrencyCodeAlphaFromNumeric(numeric_code, mo_currency_code);
            /* OFFER TABLE ACQUISITION TRIGGER HANDLING */
            if( ( mo_collection_info.offer_table_update_flag == TRUE ) ||
                   ( mo_collection_info.moo_subtable_collection_status == MO_TABLE_COLLECTON_NOT_STARTED ))
            {
                MOControl_DiscardAndUpdateOfferData();
            }

            /* EVENT TABLE ACQUISITION TRIGGER */
            if ( mo_collection_info.moe_subtable_initial_collection_status != MO_TABLE_COLLECTON_COMPLETED )
            {
               /*
                * Initial acquisition
                * -------------------
                *  1. Disable the on going event table acquisition (if any) and set collection not started state
                *  2. Delete the existing records (if any)
                *  3. Update moe_subtable_initial_collection_status to MO_TABLE_COLLECTON_STARTED
                *  4. Trigger the open filter for collecting all the event sub table sections
                *
                *  Note: Once the initial moe acquisition is completed successfully, never change the
                *        initial acquisition completion state and only moe updates be handled
                */

                (*table_moe.class->DisableMOEAcquisition)((TABLE *)&table_moe);

               /*
                * This to handle a special case, where the initial acquisition has just started
                * and control version changes before the completion of initial acquisition
                */
                MOEvent_DeleteAllEventRecords();
                MOControl_UpdateMEventTabletableCollectionStatus( MO_TABLE_COLLECTON_STARTED, TRUE, MO_INVALID_SUBTABLE_ID );
                (*table_moe.class->EnableMOEAcquisition)((TABLE *)&table_moe, MO_INVALID_SUBTABLE_ID );

            }
            else if( mo_collection_info.event_table_update_flag == TRUE )
            {
               /*  Acquire only the updated event sub tables
                *  ----------------------------------------
                *  1. Disable the on going event table acquisition (if any)
                *  1. Delete if some sub table records (moe sections) are already stored for this sub table
                *  2. Get the first updated sub table id by checking event_subtable_flag_map
                *  3. Update moe_subtable_collection_status to MO_TABLE_COLLECTON_STARTED
                *  4. Trigger collection only for that sub table
                *     Note: The remaining bits of event_subtable_flag_map is handled in SubTableCompleteMOE()
                */
                USHORT event_subtable_id = 0;

                MOControl_GetEventSubtableIDToCollect( &event_subtable_id );

                if ( event_subtable_id !=  MO_INVALID_SUBTABLE_ID ) /* To avoid fake event updates */
                {
                     (*table_moe.class->DisableMOEAcquisition)((TABLE *)&table_moe);

                     MOEvent_DeleteUpdatedEventRecords();
                     MOControl_UpdateMEventTabletableCollectionStatus( MO_TABLE_COLLECTON_STARTED, FALSE, MO_INVALID_SUBTABLE_ID );

                     (*table_moe.class->EnableMOEAcquisition)((TABLE *)&table_moe, event_subtable_id );
                }
                else
                {
                     MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteMOC", " MOE Update Flag is set but Update bit is not set" ));
                }
            }
            MOControl_UnLockMoDataCache(&mo_offer_table_access, &mo_event_table_access);
         }
      }
      MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteMOC"," "));
   }
   /* schedule again - will monitor for updates */
   (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
   MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteMOC"," Schedule MOC SubTable for version monitoring\n"));
}


/*******************************************************************************
 *
 *  Function Name : MocMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       : None
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *MocMatchTableId(USHORT table_id)
{
    if(table_id == TID_MOC )
    {
        return((TABLE *)&table_moc);
    }
    return(NULL);
}

/**********************************************************************************
*
*  Function Name : MOControl_InformLanguageChanged()
*  Description   : Flushes entire
*  Parameters    : None
*                :
*  Changes       : None
*  Returns       : STATUS.
*
************************************************************************************/
void MOControl_InformLanguageChanged(void)
{
      MO_SUBTABLE_COLLECTON_INFO mo_collection_info;
      DB_ACCESS_CONTROL mo_offer_table_access, mo_event_table_access;

      MOControl_GetSubtableCollectionInfo( &mo_collection_info );
    /* Only offer table needs to be updated as it is the only table that carry "names"
       To update the existing data, we need to kake sure that some data is already acquired and cached */
    if (( mo_collection_info.moo_subtable_collection_status != MO_TABLE_COLLECTON_NOT_STARTED ))
    {
        if ( MOControl_LockMoDataCache( &mo_offer_table_access, &mo_event_table_access) == OK )
        {
            MOControl_DiscardAndUpdateOfferData();
            MOControl_UnLockMoDataCache(&mo_offer_table_access, &mo_event_table_access);
        }
    }
}

#endif /* PPV_MULTIOFFER_SUPPORT */

