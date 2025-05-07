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
*  Task/Module Name    :  DBManager: Multioffer extended info Table
*  File Name           :  mox_tb.c
*  Author              :  Saravanan V
*  Originated          :  19/02/08
*
*  Description         :  Initialisation and internal methods of MOX.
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
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "dbconfig.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "ca_core.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "mox_tb.h"
#include "moextend.h"

#ifdef PPV_MULTIOFFER_SUPPORT
static void NewTransportStreamMOX(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteMOX(TABLE *self, SUB_TABLE *sub_table);
static TABLE *MoxMatchTableId(USHORT table_id);
static STATUS EnableMOXAcquisition(TABLE *self, USHORT offer_id);
static STATUS DisableMOXAcquisition(TABLE *self, USHORT offer_id );

/* MOX table class object instantiation */
const TABLE_CLASS_MOX class_mox =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamMOX,
    SubTableCompleteMOX,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    MoxMatchTableId,
    EnableMOXAcquisition,
    DisableMOXAcquisition
};

/* MOX table object instantiation */

TABLE_MOX table_mox =
{
   &class_mox,
   MOX,
   0,
   0,
   NULL,
   (ACQUISITION_CONTROLLER *)&scheduler,
   NULL,
   FALSE           /* negative filtering */
};

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamMOX
 *  Description   :
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_mox, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamMOX(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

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
            /* eanble the table acquisition and proceed */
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
             * 1. Remove table which is already scheduled
             * 2. DeSchedule the subtable
             * 3. Set the table extensions and xconnection
             * 4. Add the subtable
             * 5. Schedule the table with normal priority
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
                sub_table = (*free_mox_sub_tables.Pop)(&free_mox_sub_tables);
            }

            st_extensions.sub_table_id_mask = EXTENSIONS_1;
            st_extensions.table_id_extension_1 = 0;
            (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

            AddSubTable(self, sub_table);
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
            MOX_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamMOX", " PPV Multioffer ScheduleSubTable\n" ));
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableCompleteMOX
 *  Description   : Notify application if new version
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_mox
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteMOX(TABLE *self, SUB_TABLE *sub_table)
{

   if ((*sub_table->class->Status)(sub_table, ST_COMPLETE ))
   {
      TID_EXTENSIONS mox_extensions;
      USHORT offer_id, offer_extended_info_length = 0;
      TAG tag = NULL;

      /*
       * 1. Extract the offer_id and length from offer extended info cache
       *    memory and Extract the tag information by passing offer_id
       * 2. Check this offer_id with filter extenson, if matches then notify
       *    MOX arrival to application
       * 3. If not, notify mox arrival with error code to application
       */

      (*sub_table->class->GetExtensions)(sub_table, &mox_extensions );

      MOExtend_GetExtendedInfo( &offer_id, &offer_extended_info_length );
      MOExtend_GetMoxAcqusitionTag( offer_id, &tag );

      if ( ( tag != NULL )&& ( mox_extensions.table_id_extension_1 == offer_id ) )
      {
         NotifyMOXArrival( tag, offer_extended_info_length, OK);
         MOX_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteMOX", "NotifyMOXArrival subtale_id[%d] len[%d]", mox_extensions.table_id_extension_1, offer_extended_info_length ));
      }
      else
      {
         NotifyMOXArrival( NULL, 0, NOT_OK);
         MOX_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteMOX", "NotifyMOXArrival subtale_id[%d]", mox_extensions.table_id_extension_1 ));
      }
      DisableMOXAcquisition( self, mox_extensions.table_id_extension_1 );
   }
   else if ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE ))
   {
      NotifyMOXArrival( NULL, 0, DATA_NOT_AVAILABLE);
   }
}


/*******************************************************************************
 *
 *  Function Name : MoxMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *MoxMatchTableId(USHORT table_id)
{
    if( table_id == TID_MOX )
    {
        return((TABLE *)&table_mox);
    }
    return(NULL);
}


/*******************************************************************************
 *
 *  Function Name : EnableMOXAcquisition
 *  Description   : Start the
 *
 *  Parameters    : TABLE *self
 *                         USHORT offer_id
 *  Changes       : table_mox and scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableMOXAcquisition(TABLE *self, USHORT offer_id)
{
   TID_EXTENSIONS st_extensions;
   STATUS status = NOT_OK;
   SUB_TABLE *sub_table;

   if((sub_table = (*self->class->GetFirstSubTable)(self, GetCommonXconnectionNumber())) == NULL)
   {
      if((sub_table = (*free_mox_sub_tables.Pop)(&free_mox_sub_tables)) != NULL)
      {
        st_extensions.table_id_extension_1 = offer_id;
        st_extensions.sub_table_id_mask = EXTENSIONS_1;

        (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

        AddSubTable(self, sub_table);
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, SYSTEM_PRIORITY);
        status = OK;
      }
   }
   MOX_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableMOXAcquisition", " PPV Multioffer offer_id [%d] status[%d] sub_table->status[%d]", offer_id, status, sub_table->status ));
   return(status);
}


/*******************************************************************************
 *
 *  Function Name : DisableMOXAcquisition
 *  Description   : Disable the acquisition of the MOX with the given offer_od.
 *
 *  Parameters    : TABLE *self
 *                          USHORT bouquet_id
 *
 *  Changes       : table_mox and scheduler.
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableMOXAcquisition(TABLE *self, USHORT offer_id )
{
   SUB_TABLE *sub_table;
   TID_EXTENSIONS st_extensions;
   STATUS status = NOT_OK;

   st_extensions.table_id_extension_1 = offer_id;
   st_extensions.sub_table_id_mask = EXTENSIONS_1;
   if((sub_table = RemoveSubTable(self, &st_extensions, GetCommonXconnectionNumber())) != NULL)
   {
      (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
      (*sub_table->class->FreeSections)(sub_table);
      (*free_mox_sub_tables.Push)(&free_mox_sub_tables, sub_table);
      status = OK;
   }
   MOX_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableMOXAcquisition","offer_id [%d] status[%d]", offer_id, status ));
   return(status);
}

#endif /* PPV_MULTIOFFER_SUPPORT */

