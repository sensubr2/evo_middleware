/*******************************************************************************************************
*  Copyright (c) 1996  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*********************************************************************************************************
*  Project Name        : XTV
*  Task/Module Name    : xt_trig.c
*  File Name           :
*  Author              : Karina Markarian
*  Originated          :
*
*  Description         : Implements Trigger feature functionality
*                        Triggers are needed to initiate start/stop record of the booked for record event
*                        at the exact  time the event starts/stops. Trigger is requested to be set
*                        by PSC at about 2 min before  the event is due to start.
*                        The following code will set the event trigger and will
*                        monitor this trigger by comparing it with  EIT_PF tables.
*                        DBMan will set  the notification to the trigger code once
*                        such a table is decoded.
*                        Once event actual start/stop is detected the PSC is informed.
*                        It is up to PSC now  to initiate start/stop of the record iself
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.20  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:09:20  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coretask.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "sems.h"

#define NOT_FOUND           MAX_OPEN_XCONNECTIONS
#define TID_EIT_PF_ACTUAL   (UBYTE)0x4E
#define STRING_TERMINATOR   '\0'

typedef struct trigger_obj
{
  XCONNECTION xconnection;
  USHORT event_id;
  BOOLEAN record_started; /* used to stop event record only if it was ever started */
  BOOLEAN in_use;
  HANDLE eit_pf_handle;
}TRIGGER_OBJ;

static TRIGGER_OBJ trigger_array [MAX_OPEN_XCONNECTIONS];

static STATUS PFAquisitionRequest(DVB_EVENT_REF *dvb_ev_ref, TRIGGER_OBJ *trigger_obj, BOOLEAN enable);
static void NewEITPFtable(HANDLE eit_pf_handle);

/*****************************************************************************
 * Function Name : InitialiseTriggerArray
 * Description   : Called  from SVM task
 *                 initialises elements of the trigger array
 *
 * Parameters    : void
 *               :
 * Returns       : void
 *
 *****************************************************************************/
 void InitialiseTriggerArray(void)
 {
	 UBYTE i;

     for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
	 {
		 trigger_array[i].in_use = FALSE;
         trigger_array[i].record_started = FALSE;
		 trigger_array[i].eit_pf_handle = NULL;
	 }
}

/*****************************************************************************
 * Function Name : XMW_TRIGGER_Request
 * Description   : Called  from PSC
 *                 Creates trigger structure for the event to record
 *
 * Parameters    : IN : xconnection  - xconnection to start trigger monitoring on
 *               :
 * Returns       : XSTATUS_OK             on successful completion
 *               : XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
 *               : XSTATUS_IN_USE         there is already one eventRef being
 *                                        monitored on this connection
 *               : XSTATUS_ERROR          otherwise
 *
 *****************************************************************************/
XSTATUS XMW_TRIGGER_Request(XCONNECTION xconnection)
{
    UBYTE  i, free_slot = NOT_FOUND;
    DVB_EVENT_REF dvb_event_ref;

    if (XCGetDvbEventRef(xconnection, &dvb_event_ref) != OK)
    {
       TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_TRIGGER_Request", "%d Error %d", xconnection, XSTATUS_PARAM_ERROR));
       /* failed to obtain  dvb_event_ref */
        return XSTATUS_PARAM_ERROR;
    }

       /* make sure that the event is not already monitored for trigger start */
    for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if (trigger_array[i].in_use)
        {
            if (trigger_array[i].xconnection == xconnection)
                /* do not duplicate this trigger */
            {
                /* if the event is already running, notify the PSC anyway */
                if (trigger_array[i].record_started == TRUE)
                {
                    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_TRIGGER_Request", "X48_TRIGGER_Notify_Status %d Started", xconnection));
                    X48_TRIGGER_Notify_Status(xconnection, XTRIGGER_STATUS_STARTED);
                }

                TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_TRIGGER_Request", "%d Error %d", xconnection, XSTATUS_IN_USE));
                return XSTATUS_IN_USE;
            }
        }
        else
        {
            free_slot = i; /* find the free slot in the trigger array along the way */
        }

    }

    if (free_slot != NOT_FOUND)
    {
        trigger_array[free_slot].event_id = dvb_event_ref.event_id;
        trigger_array[free_slot].xconnection = xconnection;
        trigger_array[free_slot].in_use = TRUE;


        if (PFAquisitionRequest(&dvb_event_ref, &trigger_array[free_slot], TRUE) == OK)
        {
            TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_TRIGGER_Request", "%d", xconnection));
#ifdef NORTH_AMERICAN_CABLE
            if (((int)trigger_array[free_slot].eit_pf_handle) & SUB_TABLE_AVAILABLE)
            {
                /* SUB_TABLE_AVAILABLE flag in handle at this point means that
                 * the subtable was available at the time we enabled it.
                 * It must have been generated by psuedo EIT PF code
                 * NewEITPFtable() will have already have been called but
                 * will not have matched the handle because it isn't assigned
                 * untill CORE_EnableSISubTable() in PFAquisitionRequest() has returned
                 * So call again now if subtable was already available when enabled */
                 NewEITPFtable(trigger_array[free_slot].eit_pf_handle);
            }
#endif
            return XSTATUS_OK;
        }
        else
        {
            TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_TRIGGER_Request", "%d Error %d", xconnection, XSTATUS_ERROR));
            return XSTATUS_ERROR;
        }
    }

    /* trigger array is full at the moment */
    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_TRIGGER_Request", "%d Error", xconnection, XSTATUS_ERROR));
    return XSTATUS_ERROR;
}

/***************************************************************************************
 *
 *  Function Name :  NewEITPFtable
 *  Description   :  Callback function for EIT-PF arrival.
 *                   Arrival of EIT_PF table whith the different event id in its "present" part
 *                   signals the end of the current event
 *
 *  Parameters    : IN: xconnection
 *  Changes       :
 *  Returns       : void
 ********************************************************************************************/

void NewEITPFtable (HANDLE eit_pf_handle)
{
    XTRIGGER_INFO event_info;
    MW_CACHED_PRIVATE_DATA cached_data;
    MW_EXTENDED_PRIVATE_DATA extended_data;
    USHORT pf_event_id;
    DVB_EVENT_REF dvb_event_ref;
    SERVICE_REF service_ref;
    UBYTE i;

    event_info.cached  = &cached_data;
    event_info.extended  = &extended_data;

    /* init event name/synopsis to NULL */
    event_info.cached->title[0] = STRING_TERMINATOR;
    event_info.extended->event_description[0] = STRING_TERMINATOR;
    event_info.extended->service_name[0] = STRING_TERMINATOR;
    event_info.extended->event_extended_description[0] = STRING_TERMINATOR;

    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewEITPFtable", "TRIGGER HANDLE %x", eit_pf_handle));
    for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if ((HANDLE_CMP(trigger_array[i].eit_pf_handle, eit_pf_handle) == 0) && trigger_array[i].in_use)
        {
             /* use XCGetDvbEventRef  to get service_ref parameters of the PF table */
            if (XCGetDvbEventRef(trigger_array[i].xconnection, &dvb_event_ref) != OK)
            {
                TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewEITPFtable", "X48_TRIGGER_Notify_Status %d Not Found", trigger_array[i].xconnection));
                X48_TRIGGER_Notify_Status(trigger_array[i].xconnection, XTRIGGER_STATUS_ERROR_EVENT_NOT_FOUND);
                /* there is no point in further processing */
                return;
            }
            /* although event_id is obtained from the call to XCGetDvbEventRef - to be sure -
            get event_id from the PF table itself  -  but fill the service_ref structure first */
            service_ref.service_id = dvb_event_ref.service_id;
            service_ref.transport_stream_id = dvb_event_ref.transport_stream_id;
            service_ref.original_network_id = dvb_event_ref.original_network_id;

           /* extract "present" event id from the PF table  */
           if (ExtractPFEventId(&service_ref, &pf_event_id, trigger_array[i].xconnection) != OK)
           {
                TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewEITPFtable", "X48_TRIGGER_Notify_Status %d No PF", trigger_array[i].xconnection));
                X48_TRIGGER_Notify_Status(trigger_array[i].xconnection, XTRIGGER_STATUS_ERROR_NO_PF_INFO);
                /* there is no point in further processing */
                return;
           }

           if (trigger_array[i].event_id == pf_event_id)
           {
                if (trigger_array[i].record_started == FALSE)
                {
                    trigger_array[i].record_started = TRUE;

                    /* at this point can inform PSC - start record  */
                    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewEITPFtable", "X48_TRIGGER_Notify_Status %d Started", trigger_array[i].xconnection));
                    SemsIndicateEventHasStarted (trigger_array[i].xconnection);
                    X48_TRIGGER_Notify_Status(trigger_array[i].xconnection, XTRIGGER_STATUS_STARTED);
                }
                /* need to supply an info about the event to record - extract data from PF, also NIT and SDT */
                /* arrival of the PF table for the given event id after event started to run - (record_started == TRUE)
                will mean the the PF table data has been updated  - extract the updated info */
                if (ExtractEventInfoFromTables(&dvb_event_ref, &event_info, trigger_array[i].xconnection) != OK)
                {
                    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewEITPFtable", "X48_TRIGGER_Notify_Status %d No PF", trigger_array[i].xconnection));
                    X48_TRIGGER_Notify_Status(trigger_array[i].xconnection, XTRIGGER_STATUS_ERROR_NO_PF_INFO);
                    /* there is no point in further processing */
                    return;
                }
                X48_TRIGGER_Notify_Info(trigger_array[i].xconnection, &event_info);

                /* this notification is not implemented for Phase 1 CQ9588 - comment it out
                X48_TRIGGER_Notify_LinkedInfo(trigger_array[i].xconnection, linked_locator_event_info, linked_event_info); */
           }
           else
           {
                /* PF with different "present" event id has arrived -
                stop record now  - but do it  only if record has ever started */

                if (trigger_array[i].record_started)
                {
                    trigger_array[i].in_use = FALSE;
                    trigger_array[i].record_started = FALSE;
                    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewEITPFtable", "X48_TRIGGER_Notify_Status %d Stopped", trigger_array[i].xconnection));
                    X48_TRIGGER_Notify_Status(trigger_array[i].xconnection, XTRIGGER_STATUS_STOPPED);
                    PFAquisitionRequest(&dvb_event_ref, &trigger_array[i], FALSE);
                }
            }
        }
    }
}


/*********************************************************************
 * Function:     XcTriggerArrayTidy
 *
 * Description: Called from the XCDestroyXConn
 *              Checks trigger array -   will remove any trigger
 *               still existing for the given xconn in case it was
 *               not removed by checking EIT PF tables -
 *               it will prevent trigger array from getting clogged
 *               It also cancels EIT-PF acquisition.
 *
 * Returns:     void
 * Parameters:  IN:   XCONNECTION xconnection
 **********************************************************************/
void XcTriggerArrayTidy(XCONNECTION xconnection)
{
    UBYTE i;

    for (i = 0; i < MAX_OPEN_XCONNECTIONS; i ++)
    {
        if (trigger_array[i].xconnection == xconnection)
        {
            trigger_array[i].in_use = FALSE;
            trigger_array[i].record_started = FALSE;

            /* Disable EIT-PF */
            if (trigger_array[i].eit_pf_handle)
            {
                CORE_DisableSISubTable(trigger_array[i].eit_pf_handle);
                trigger_array[i].eit_pf_handle = NULL;
            }
        }
    }
}


/*********************************************************************
 * Function:     PFAquisitionRequest
 *
 * Description:  Requests EIT-PF to DBMan using CA-CORE interface.
 *               Because we use the EIT-PF actual, we only need to pass
 *               service_id onto the DBM since the table will be unique.
 *
 * Returns:     STATUS
 * Parameters:  IN:          SERVICE_REF, BOOLEAN enable
 *              IN/OUT:      TRIGGER_OBJ *trigger_obj
 *
 **********************************************************************/
static STATUS PFAquisitionRequest(DVB_EVENT_REF *dvb_ev_ref,
                          TRIGGER_OBJ *trigger_obj, BOOLEAN enable)
{
    SUB_TABLE_ID sub_table_id;
    STATUS status = OK;

    if (enable)
    {
        TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PFAquisitionRequest", "Enable TRIGGER PF %u", dvb_ev_ref->service_id));
        sub_table_id.table_id = TID_EIT_PF_ACTUAL;
        sub_table_id.table_id_extensions.extension_1 = dvb_ev_ref->service_id;
        sub_table_id.table_id_extensions.extension_2 = dvb_ev_ref->transport_stream_id;
        sub_table_id.table_id_extensions.extension_3 = dvb_ev_ref->original_network_id;
        sub_table_id.sub_table_id_mask = EXTENSIONS_123;

        if ((trigger_obj->eit_pf_handle = CORE_EnableSISubTable((TAG)trigger_obj->xconnection,
                                                                REDUNDANT, &sub_table_id,
                                                                NewEITPFtable)) == NULL)
        {
            TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PFAquisitionRequest", "Enable TRIGGER PF %u FAILURE", dvb_ev_ref->service_id));
            status = NOT_OK;
        }
        TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PFAquisitionRequest", "Enable TRIGGER PF %u handle %x", dvb_ev_ref->service_id, trigger_obj->eit_pf_handle));
    }
    else if (trigger_obj->eit_pf_handle)
    {
        TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PFAquisitionRequest", "Disable TRIGGER PF %u HANDLE", dvb_ev_ref->service_id, trigger_obj->eit_pf_handle));
        CORE_DisableSISubTable(trigger_obj->eit_pf_handle);
        trigger_obj->eit_pf_handle = NULL;
    }

    return (status);
}

