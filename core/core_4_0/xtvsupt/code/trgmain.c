/******************************************************************************
*  Copyright (c) 1996  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*  Project Name        : XTV
*  Task/Module Name    : trgtask
*  File Name           : trgmain.c
*  Author              : Richard Mckee
*  Originated          : 01/12/03
*
*  Description         : Implements Trigger feature for xconnection events.
*                        This triggering mechanism will notify the PSC whenever
*                        a new event begins on the xconnection supplied.
*                        This will be achieved by registering a callback
*                        function with the Database Manager for EIT/PF tables
*                        involving the service on the xconnection.
*                        The Database Manager will call the callback function
*                        when such a table is decoded and any changes
*                        thereafter.
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:09:20  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apisienq.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "tv_core.h"        /* Needed by Xpush_types.h  & apixtv.h */
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "rtc.h"
#include "crtimes.h"
#include "si_nq.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "crcommon.h"       /* Common CRID resolver routines */

/* Intramodule includes */
#include "trgmain.h"
#include "trgevent.h"
#include "sems.h"


#define NOT_FOUND           MAX_OPEN_XCONNECTIONS
#define TID_EIT_PF_ACTUAL   (UBYTE)0x4E
#define STRING_TERMINATOR   '\0'
/* CQ:791200 */
#define MAX_NUM_EIT_PF_ACCESS_RETRIES   (3)

typedef enum event_trigger_state
{
    IDLE,
    ACQUIRING_EIT,
    MONITORING
} EVENT_TRIGGER_STATE;

typedef struct event_trigger_obj
{
    XCONNECTION         xconnection;
    USHORT              event_id;
    EVENT_TRIGGER_STATE state;
    HANDLE              eit_handle;
    /* CQ:791200 */
    USHORT              table_retries_left;      /* Indicates the no of retries left */
    TAG                 alarm_handle;            /* To store the Alarm handle */
} EVENT_TRIGGER_OBJ;

static EVENT_TRIGGER_OBJ event_trigger[MAX_OPEN_XCONNECTIONS];

static void EitAcquired(HANDLE eit_handle);
static void MakeXlocatorEvent(DVB_EVENT_REF *dvb, XLOCATOR_EVENT *xloc);

/* CQ:791200 */
/* This is the CallBack function which gets on timer expiration*/

void TrgPollTimer(void *alarm_id);

extern void GetUshortFromTwoUbytes(UBYTE in_byte1, UBYTE byte2,
                                  USHORT *out_short);
extern void GetUlongFromFourUbytes(UBYTE in_byte1, UBYTE in_byte2,
                                   UBYTE in_byte3, UBYTE byte4,
                                   ULONG *out_long);

extern STATUS RecordReplayAccessInfo(UBYTE *extended_info, UBYTE *access_info, UBYTE num_bytes);

/******************************************************************************
 *
 *  Function Name : InitEventTrigger
 *  Description   : Called from TRG task
 *                  initialises elements of the event trigger array
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
 void TrgInitEventTrigger(void)
 {
     UBYTE i;

     for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
     {
         event_trigger[i].state = IDLE;
         event_trigger[i].eit_handle = NULL;
         /* CQ:791200 */
         event_trigger[i].alarm_handle = NULL;
     }
}

/******************************************************************************
 *
 *  Function Name : ActionTrgStartMonitoring
 *  Description   : Starts the acquisition of the EIT information
 *
 *  Parameters    : IN: payload containing xconnection
 *  Changes       :
 *  Returns       : OK/ERROR/ILLEGAL_PARAMETER
 *
 *****************************************************************************/
STATUS ActionTrgStartMonitoring(void *payload)
{
    STATUS status = ERROR;
    XCONNECTION xconnection = ((TRG_PL_START_MONITORING *)payload)->xconnection;
    UBYTE i, free_slot = NOT_FOUND;
    DVB_EVENT_REF event_ref;
    SUB_TABLE_ID sub_tid;

    if (XCGetDvbEventRef(xconnection, &event_ref) != OK)
    {
        /* failed to obtain event_ref */
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        /* make sure that the xconnection is not already monitored */
        for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
        {
            if (event_trigger[i].state != IDLE)
            {
                if (event_trigger[i].xconnection == xconnection)
                {
                    /* already monitored */
                    if (event_trigger[i].state == MONITORING)
                    {
                        /* need to trigger the event again */
                        event_trigger[i].state = ACQUIRING_EIT;
                        EitAcquired(event_trigger[i].eit_handle);
                    }

                    return OK;
                }
            }
            else
            {
                /* find a free slot along the way */
                free_slot = i;
            }

        }

        if (free_slot != NOT_FOUND)
        {
            /* Request EIT-PF from DBMan using CA-CORE interface */
            sub_tid.table_id = TID_EIT_PF_ACTUAL;
            sub_tid.table_id_extensions.extension_1 = event_ref.service_id;
            sub_tid.table_id_extensions.extension_2 = event_ref.transport_stream_id;
            sub_tid.table_id_extensions.extension_3 = event_ref.original_network_id;
            sub_tid.sub_table_id_mask = EXTENSIONS_123;

            event_trigger[free_slot].eit_handle = CORE_EnableSISubTable((TAG)xconnection,
                                                                        REDUNDANT,
                                                                        &sub_tid,
                                                                        TrgEitAcquired);

            if (event_trigger[free_slot].eit_handle != NULL)
            {
                event_trigger[free_slot].xconnection = xconnection;
                event_trigger[free_slot].state = ACQUIRING_EIT;
                status = OK;
            }
        }
    }

    return (status);
}


/******************************************************************************
 *
 *  Function Name : ActionTrgEitAcquired
 *  Description   : Process the EIT_PF table
 *
 *  Parameters    : IN: payload containing EIT handle
 *  Changes       :
 *  Returns       : OK
 *
 *****************************************************************************/
STATUS ActionTrgEitAcquired(void *payload)
{
    HANDLE eit_handle = ((TRG_PL_EIT_ACQUIRED *)payload)->eit_handle;
    /* CQ:791200 */
    USHORT i;
    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTrgEitAcquired", "calling EitAcquired eithandle = %u",(TAG)eit_handle));
    if(((TRG_PL_EIT_ACQUIRED *)payload)->internal_event == FALSE)
    {
        /*internal_event == FALSE means event posted from DBMan context. Init the pf_access retries here.
          Every time PF is notified by DBMan, we give MAX_NUM_EIT_PF_ACCESS_RETRIES number of chances to
          Trigger task for accesing PF table. This is done because sometimes DBMan has locked the EIT_PF table
          when Trigger task tries to access it and we were returning XCONN_EVENT_STATUS_ERROR_NO_INFO to XTV because of this*/

        for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
        {
            if ((event_trigger[i].state != IDLE) &&
                (HANDLE_CMP(event_trigger[i].eit_handle, eit_handle) == 0))
            {
                event_trigger[i].table_retries_left = MAX_NUM_EIT_PF_ACCESS_RETRIES;
            }
        }
    }

    EitAcquired(eit_handle);

    return OK;
}
/******************************************************************************
 *
 *  Function Name : ActionTrgEitAcquired
 *  Description   : Process the EIT_PF table
 *
 *  Parameters    : IN: payload containing EIT handle
 *  Changes       :
 *  Returns       : OK
 *
 *****************************************************************************/
STATUS ActionTrgNotifyPSC(void *payload)
{
    MW_CACHED_PRIVATE_DATA cached_data = {0};
    MW_EXTENDED_PRIVATE_DATA extended_data = {{0}};
    XTRIGGER_INFO event_info;
    XCONNECTION conn;
    XCONN_EVENT_INFO notify_event_info = {{0}};
    CRID_INFO crid_info = {0};
    SERVICE_REF service_ref;
    DVB_EVENT_REF event_ref;
    DATA_IN_EX_INFO data_in_ex_info;
#ifdef ENABLE_BDL_SUPPORT
    STATUS ex_info_status;
    USHORT bytes_processed = 0;
    UBYTE *extended_info;
    UBYTE content_tag;
    USHORT temp_last_tx_time = 0;
    USHORT temp_exp_time = 0;
#endif
    MEMORY_TAG fecm_memory_tag;
    USHORT pf_event_id = 0xFFFF;
    UBYTE *purchase_data_budle;

    UBYTE crid_data_block[EXTENDED_DATA_LENGTH] = {0};

    data_in_ex_info.data = crid_data_block;
    data_in_ex_info.length = EXTENDED_DATA_LENGTH;

    event_ref.event_id= ((TRG_PL_PURCHASE_DATA_BUNDLE*)payload)->event_ref.event_id;
    event_ref.service_id= ((TRG_PL_PURCHASE_DATA_BUNDLE*)payload)->event_ref.service_id;
    event_ref.transport_stream_id= ((TRG_PL_PURCHASE_DATA_BUNDLE*)payload)->event_ref.transport_stream_id;
    event_ref.original_network_id= ((TRG_PL_PURCHASE_DATA_BUNDLE*)payload)->event_ref.original_network_id;
    conn=(XCONNECTION)((TRG_PL_PURCHASE_DATA_BUNDLE*)payload)->connection;
    fecm_memory_tag = ((TRG_PL_PURCHASE_DATA_BUNDLE*)payload)->purchase_data_bundle_tag;
    if (CMIMemoryLock(fecm_memory_tag, (void **)&purchase_data_budle) == OK)
    {
        memcpy(extended_data.purchase_info.purchase_data,purchase_data_budle,MAX_PURCHASE_BUNDLE_SIZE);
        extended_data.is_purchase_info_valid=XTRUE;
        CMIMemoryRelease(&fecm_memory_tag);
        PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTrgNotifyPSC", "is_purchase_info_valid <TRUE> Bundle Notified Xconnd :%d",conn));
    }
    else
    {
        extended_data.is_purchase_info_valid=XFALSE;
        CMIMemoryRelease(&fecm_memory_tag);
        PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTrgNotifyPSC", "ERROR: is_purchase_info_valid <FALSE> Bundle NOT Notified Xconnd :%d",conn));
    }
    event_info.cached = &cached_data;
    event_info.extended = &extended_data;

    /* init event name/synopsis to NULL */
    event_info.cached->title[0] = STRING_TERMINATOR;
    event_info.extended->event_description[0] = STRING_TERMINATOR;
    event_info.extended->service_name[0] = STRING_TERMINATOR;
    event_info.extended->event_extended_description[0] = STRING_TERMINATOR;

    notify_event_info.record_restrictions = 0;
    if (ExtractEventInfoFromTables(&event_ref,&event_info,conn) != OK)
    {
        PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTrgNotifyPSC", "ExtractEventInfoFromTables NO EVENT INFO conn-%d Calling CORE_PurchaseDataBundle", conn));
        /* Retrieving PF info failed. Repeat process of acquiring FECM again so that PSC gets the event info. */
        PurchaseDataBundle(&event_ref,NULL,(TAG)conn);
        return NOT_OK;
    }

    service_ref.service_id = event_ref.service_id;
    service_ref.transport_stream_id = event_ref.transport_stream_id;
    service_ref.original_network_id = event_ref.original_network_id;

    /*CQ 764767*/
    /* extract "present" event id from the PF table  */
    if (ExtractPFEventId(&service_ref, &pf_event_id, conn) != OK)
    {
        PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTrgNotifyPSC", "ExtractPFEventId event_id could not be retreived."));
        /* Retrieving PF info failed. Repeat process of acquiring FECM again so that PSC gets the event info. */
        PurchaseDataBundle(&event_ref,NULL,(TAG)conn);
        return NOT_OK;
    }

    PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTrgNotifyPSC",
        " Event_ref.event_id : %d and pf_event_id :%d ",event_ref.event_id,pf_event_id));

    if(pf_event_id != event_ref.event_id)
    {
        PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTrgNotifyPSC", "event_id from PF [%d] does not match the payload event_id [%d] service_id [%d].", pf_event_id, event_ref.event_id, event_ref.service_id));
        /* Retrieving PF info failed. Repeat process of acquiring FECM again so that PSC gets the event info. */
        PurchaseDataBundle(&event_ref,NULL,(TAG)conn);
        return NOT_OK;
    }

    /* Indicate there are NO record restrictions */
    notify_event_info.record_restrictions = 0;
    notify_event_info.cached = event_info.cached;
    notify_event_info.extended = event_info.extended;
    notify_event_info.start_time= event_info.start_time;
    notify_event_info.duration = event_info.duration;

    /* Update Series link properties if it is available in the Schedule */
    if(ExtractSeriesInfo(event_ref, &crid_info) == OK)
    {
        notify_event_info.cached->series_id = crid_info.series_id;
        notify_event_info.cached->series_exp_date =
        (XULONG)ConvertExpiryDateToXTime(crid_info.series_exp_date);
        notify_event_info.cached->ucrid = crid_info.upid;
        notify_event_info.cached->ucrid_exp_date =
        (XULONG)ConvertExpiryDateToXTime(crid_info.upid_exp_date);
    }
    else
    {
        TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTrgNotifyPSC", "EitAcquired() - ExtractSeriesInfo() returns NOT_OK"));
    }

#ifdef ENABLE_BDL_SUPPORT
    ex_info_status = ExtractExtendedInfo(event_ref,&data_in_ex_info);

    cached_data.service_type = XSERVICE_TYPE_DIGITAL_TV;

    if(ex_info_status == OK)
    {
        extended_info = data_in_ex_info.data;

        content_tag = extended_info[bytes_processed];
        bytes_processed += 1;

        if(content_tag & UPID_MASK)
        {
            bytes_processed += BYTES_UPID_DATA;
        }
        if(content_tag & SERIES_MASK)
        {
            bytes_processed += BYTES_SERIES_DATA;
        }
        if(content_tag & PUSH_MASK)
        {
            bytes_processed += (extended_info[bytes_processed] * MIN_BYTES_PUSH_DATA);
            bytes_processed += 1; /* number of pushs */
        }

        if(content_tag & PULL_MASK)
        {
            bytes_processed = bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)extended_info[bytes_processed]);
            bytes_processed += 1; /* no of pulls */
        }

        if (content_tag & REPEAT_INFO_MASK)
        {
            bytes_processed = bytes_processed + (MAX_REPEAT_INFO_LENGTH * (UBYTE)extended_info[bytes_processed]);
            bytes_processed += 1; /* no of repeats */
        }

        if (content_tag & EXTENDED_INFO_MASK)
        {
            bytes_processed += 2; /* For Extended info 2 bytes are used */
        }

        if (content_tag & BDL_INFO_MASK)
        {
            cached_data.service_type = XSERVICE_TYPE_BDL;

            cached_data.bdl_ce_position_in_te = 0;                    /* always assign 0 as there is no bdl_ce_position_in_te info available in BDL desc */

            /*  BDL descriptor is extracted as defined below, refer (SKYD-DSN-534).
            bdl_descriptor() {
            descriptor_tag    8
            descriptor_length     8
            last_tx_date    16
            file_size    64
            asset_type    8
            asset_expiration_date_time    16}*/

            GetUshortFromTwoUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
                                                                &temp_last_tx_time);
            cached_data.bdl_content_last_transmission_time = (XULONG)ConvertExpiryDateToXTime(temp_last_tx_time);

            bytes_processed += 2;

            GetUlongFromFourUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
                               extended_info[bytes_processed+2],extended_info[bytes_processed+3], &cached_data.bdl_content_size_msword);

            GetUlongFromFourUbytes(extended_info[bytes_processed+4],extended_info[bytes_processed+5],
                               extended_info[bytes_processed+6],extended_info[bytes_processed+7], &cached_data.bdl_content_size_lsword);

            bytes_processed +=8;
            bytes_processed +=1; /* skipping the byte for Asset type */

            GetUshortFromTwoUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
                                                                &temp_exp_time);
            cached_data.bdl_asset_exp_time = ConvertExpiryDateToXTime(temp_exp_time);

            BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionTrgNotifyPSC", "BDL Found EV:%d,SR:%d,TS:%d ce pos in te %d ltt %x ce size msw %u ce size lsw %u asset exp time %x",
                                                          event_ref.event_id,
                                                          event_ref.service_id,
                                                          event_ref.transport_stream_id,
                                                          cached_data.bdl_ce_position_in_te,
                                                          cached_data.bdl_content_last_transmission_time,
                                                          cached_data.bdl_content_size_msword,
                                                          cached_data.bdl_content_size_lsword, 
                                                          cached_data.bdl_asset_exp_time));
        }
    }
#endif /* ENABLE_BDL_SUPPORT */

    X48_XCONN_EVENT_Notify_Info(conn,&notify_event_info);

    return OK;
}

/******************************************************************************
 *
 *  Function Name : EitAcquired
 *  Description   : Arrival of EIT_PF table with a different event id in its
 *                  "present" part signals the start of a new event
 *
 *  Parameters    : IN: eit_handle
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
static void EitAcquired(HANDLE eit_handle)
{
    XTRIGGER_INFO event_info;
    XCONN_EVENT_INFO notify_event_info = {{0}};
    XLOCATOR_EVENT xlocator_event;
    MW_CACHED_PRIVATE_DATA cached_data = {0};
    MW_EXTENDED_PRIVATE_DATA extended_data = {{0}};
    USHORT pf_event_id;
    DVB_EVENT_REF event_ref;
    SERVICE_REF service_ref;
    UBYTE i;
    CRID_INFO crid_info = {0};
    STATUS status = NOT_OK;
    STATUS ex_info_status;
    UBYTE *extended_info;
#ifdef ENABLE_BDL_SUPPORT
    USHORT bytes_processed = 0;
    UBYTE content_tag;
    USHORT temp_last_tx_time = 0;
    USHORT temp_exp_time = 0;
#endif
    DATA_IN_EX_INFO data_in_ex_info;
    UBYTE crid_data_block[EXTENDED_DATA_LENGTH] = {0};

    data_in_ex_info.data = crid_data_block;

    event_info.cached = &cached_data;
    event_info.extended = &extended_data;

    /* init event name/synopsis to NULL */
    event_info.cached->title[0] = STRING_TERMINATOR;
    event_info.extended->event_description[0] = STRING_TERMINATOR;
    event_info.extended->service_name[0] = STRING_TERMINATOR;
    event_info.extended->event_extended_description[0] = STRING_TERMINATOR;

    for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if ((event_trigger[i].state != IDLE) &&
            (HANDLE_CMP(event_trigger[i].eit_handle, eit_handle) == 0))
        {
             /* use XCGetDvbEventRef to get service_ref parameters */
            if (XCGetDvbEventRef(event_trigger[i].xconnection, &event_ref) != OK)
            {
                TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitAcquired", "X48_XCONN_EVENT_Notify_Status xconn %d No DVB Event Ref",
                              event_trigger[i].xconnection));
                X48_XCONN_EVENT_Notify_Status(event_trigger[i].xconnection,
                                              NULL,
                                              XCONN_EVENT_STATUS_ERROR_NO_INFO);
                /* there is no point in further processing */
                return;
            }

            /* although event_id is obtained from the call to XCGetDvbEventRef -
               to be sure - get event_id from the PF table itself  -
               but fill in the service_ref structure first */
            service_ref.service_id = event_ref.service_id;
            service_ref.transport_stream_id = event_ref.transport_stream_id;
            service_ref.original_network_id = event_ref.original_network_id;

            /* extract "present" event id from the PF table  */
            /* CQ:791200 */
            if ((status = ExtractPFEventId(&service_ref,
                                 &pf_event_id,
                                 event_trigger[i].xconnection)) != OK)
            {
                TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitAcquired", "Status from ExtractpfEvent =  %d event id = %d",
                                                                                      status,
                                                                                      event_trigger[i].event_id));
                if((status == DB_TABLE_TIMEOUT) && (event_trigger[i].table_retries_left != 0))
                {
                    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitAcquired", "EIT PF Table Timedout retry xconn %d event Id = %d retries = %d",
                                                                                              event_trigger[i].xconnection,
                                                                                              event_trigger[i].event_id,
                                                                                              event_trigger[i].table_retries_left));
                    event_trigger[i].table_retries_left--;
                    event_trigger[i].alarm_handle = SetAlarm((ULONG) 5, (ALARM_CALLBACK_FN) TrgPollTimer);
                    if(event_trigger[i].alarm_handle == NULL)
                    {
                        TRIGGERS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"EitAcqured","Failed to create alarm for xconnection = %d eithandle = %d and event id = %d",
                                                                                   event_trigger[i].xconnection,
                                                                                   event_trigger[i].eit_handle,
                                                                                   event_trigger[i].event_id));
                    }
                }
                else
                {
                    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitAcquired", "X48_XCONN_EVENT_Notify_Status xconn %d No PF Event Id",
                                  event_trigger[i].xconnection));
                    X48_XCONN_EVENT_Notify_Status(event_trigger[i].xconnection,
                                                  NULL,
                                                  XCONN_EVENT_STATUS_ERROR_NO_INFO);
                /* there is no point in further processing */
                }
                return;
            }

            /* Use current event id obtained for event info query */
            event_ref.event_id = pf_event_id;

            /* check for the first event or a subsequent new event */
            if ((event_trigger[i].state == ACQUIRING_EIT) ||
                (event_trigger[i].event_id != pf_event_id))
            {
                event_trigger[i].event_id = pf_event_id;
                event_trigger[i].state = MONITORING;

                /* Notify SEMS that event has started */
                (void)SEMS_IndicateEventHasStarted (i,(const DVB_EVENT_REF*)&event_ref);

                /* notify the PSC that an event has started */
                TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitAcquired", "X48_XCONN_EVENT_Notify_Status xconn %d event started",
                            event_trigger[i].xconnection));
                MakeXlocatorEvent(&event_ref,&xlocator_event);
                X48_XCONN_EVENT_Notify_Status(event_trigger[i].xconnection,
                                              &xlocator_event,
                                              XCONN_EVENT_STATUS_NEW_EVENT);
            }

            /* need to supply any info about the event -
               extract data from PF, also NIT and SDT */
            /* CQ:791200 */
            if ((status = ExtractEventInfoFromTables(&event_ref,
                                           &event_info,
                                           event_trigger[i].xconnection)) != OK)
            {
                if((status == DB_TABLE_TIMEOUT) && (event_trigger[i].table_retries_left != 0))
                {
                    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitAcquired", "EIT PF Table Timedout retry xconn %d event id = %d retries = %d",
                                                              event_trigger[i].xconnection,
                                                              event_trigger[i].event_id,
                                                              event_trigger[i].table_retries_left));
                    event_trigger[i].table_retries_left--;
                    event_trigger[i].alarm_handle = SetAlarm((ULONG) 5, (ALARM_CALLBACK_FN) TrgPollTimer);
                    if(event_trigger[i].alarm_handle == NULL)
                    {
                        TRIGGERS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"EitAcqured","Failed to create alarm for xconnection = %d eithandle = %d and event id = %d",
                                                                                   event_trigger[i].xconnection,
                                                                                   event_trigger[i].eit_handle,
                                                                                   event_trigger[i].event_id));
                    }


                }
                else
                {
                    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitAcquired", "X48_XCONN_EVENT_Notify_Status xconn %d No PF Info",
                                event_trigger[i].xconnection));
                    X48_XCONN_EVENT_Notify_Status(event_trigger[i].xconnection,
                                                  NULL,
                                                  XCONN_EVENT_STATUS_ERROR_NO_INFO);
                    /* there is no point in further processing */
                }
                return;
            }

            /* Indicate there are NO record restrictions */
            notify_event_info.record_restrictions = 0;

            notify_event_info.cached = event_info.cached;
            notify_event_info.extended = event_info.extended;
            notify_event_info.start_time= event_info.start_time;
            notify_event_info.duration = event_info.duration;

            /* Update Series link properties if it is available in the Schedule */
            if(ExtractSeriesInfo(event_ref, &crid_info) == OK)
            {
                notify_event_info.cached->series_id = crid_info.series_id;
                notify_event_info.cached->series_exp_date =
                                                       (XULONG)ConvertExpiryDateToXTime(crid_info.series_exp_date);
                notify_event_info.cached->ucrid = crid_info.upid;
                notify_event_info.cached->ucrid_exp_date =
                                     (XULONG)ConvertExpiryDateToXTime(crid_info.upid_exp_date);
            }
            else
            {
                TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitAcquired", "EitAcquired() - ExtractSeriesInfo() returns NOT_OK"));
            }

#ifdef ENABLE_EMD_SUPPORT
            UBYTE record_replay_info = 0;
            if (OK == GetRecordReplayInfo(event_ref, &record_replay_info))
            {
                notify_event_info.record_restrictions = record_replay_info;
            }
#else
            /* ULive01274860: Record replay descriptors needs to be exposed to XTV */
            memset(data_in_ex_info.data, 0, EXTENDED_DATA_LENGTH);
            data_in_ex_info.length = EXTENDED_DATA_LENGTH;

            ex_info_status = ExtractExtendedInfo(event_ref,&data_in_ex_info);

            if(OK == ex_info_status)
            {
                UBYTE access_info = 0;

                extended_info = data_in_ex_info.data;

                /* 1st byte of rec replay desc will return the requried details */
                if(OK == RecordReplayAccessInfo(extended_info, &access_info, 1))
                {
                    notify_event_info.record_restrictions = access_info;
                }
            }
#endif

#ifdef ENABLE_BDL_SUPPORT

            /* CQ 775160 */
            memset(data_in_ex_info.data, 0, EXTENDED_DATA_LENGTH);
            data_in_ex_info.length = EXTENDED_DATA_LENGTH;

            /* Get the extended info from schedule and update BDL info */
            ex_info_status = ExtractExtendedInfo(event_ref,&data_in_ex_info);

            cached_data.service_type = XSERVICE_TYPE_DIGITAL_TV;

            BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitAcquired", "BDL extracted extended info status %d event ref[%u %u %u %u]",
                                                        ex_info_status,
                                                        event_ref.event_id,
                                                        event_ref.service_id,
                                                        event_ref.transport_stream_id,
                                                        event_ref.original_network_id));

            if(ex_info_status == OK)
            {
                extended_info = data_in_ex_info.data;

                content_tag = extended_info[bytes_processed];
                bytes_processed += 1;

                BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitAcquired", "BDL content_tag %u",
                                                              content_tag));

                if(content_tag & UPID_MASK)
                {
                    bytes_processed += BYTES_UPID_DATA;
                }
                if(content_tag & SERIES_MASK)
                {
                    bytes_processed += BYTES_SERIES_DATA;
                }
                if(content_tag & PUSH_MASK)
                {
                    bytes_processed += (extended_info[bytes_processed] * MIN_BYTES_PUSH_DATA);
                    bytes_processed += 1; /* number of pushs */
                }

                if(content_tag & PULL_MASK)
                {
                    bytes_processed = bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)extended_info[bytes_processed]);
                    bytes_processed += 1; /* no of pulls */
                }

                if (content_tag & REPEAT_INFO_MASK)
                {
                    bytes_processed = bytes_processed + (MAX_REPEAT_INFO_LENGTH * (UBYTE)extended_info[bytes_processed]);
                    bytes_processed += 1; /* no of repeats */
                }

                if (content_tag & EXTENDED_INFO_MASK)
                {
                    bytes_processed += 2; /* For Extended info 2 bytes are used */
                }

                if (content_tag & BDL_INFO_MASK)
                {
                    cached_data.service_type = XSERVICE_TYPE_BDL;

                    cached_data.bdl_ce_position_in_te = 0;                    /* always assign 0 as there is no bdl_ce_position_in_te info available in BDL desc */

                    GetUshortFromTwoUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
                                                                &temp_last_tx_time);
                    cached_data.bdl_content_last_transmission_time = (XULONG)ConvertExpiryDateToXTime(temp_last_tx_time);

                    bytes_processed += 2;

                    GetUlongFromFourUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
                                       extended_info[bytes_processed+2],extended_info[bytes_processed+3], &cached_data.bdl_content_size_msword);

                    GetUlongFromFourUbytes(extended_info[bytes_processed+4],extended_info[bytes_processed+5],
                                       extended_info[bytes_processed+6],extended_info[bytes_processed+7], &cached_data.bdl_content_size_lsword);

	            bytes_processed +=8;
	            bytes_processed +=1; /* skipping the byte for Asset type */

	            GetUshortFromTwoUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
	                                                                &temp_exp_time);
	            cached_data.bdl_asset_exp_time = ConvertExpiryDateToXTime(temp_exp_time);
			
                    BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitAcquired", "BDL Found EV:%d,SR:%d,TS:%d ce pos in te %d ltt %x ce size msw %u ce size lsw %u asset exp time %x",
                                                                  event_ref.event_id,
                                                                  event_ref.service_id,
                                                                  event_ref.transport_stream_id,
                                                                  cached_data.bdl_ce_position_in_te,
                                                                  cached_data.bdl_content_last_transmission_time,
                                                                  cached_data.bdl_content_size_msword,
                                                                  cached_data.bdl_content_size_lsword,
                                                                  cached_data.bdl_asset_exp_time));
                }
            }
#endif /* ENABLE_BDL_SUPPORT */

            X48_XCONN_EVENT_Notify_Info(event_trigger[i].xconnection,
                                        &notify_event_info);

            /* this notification is not implemented for Phase 1 CQ9588
            X48_XCONN_EVENT_Notify_LinkedInfo(event_trigger[i].xconnection,
                                              &linked_locator_event_info,
                                              &linked_event_info); */

        }
    }
}


/******************************************************************************
 *
 *  Function Name : ActionTrgStopMonitoring
 *  Description   : Removes the event trigger for the given xconnection
 *                  and cancels EIT-PF acquisition.
 *
 *  Parameters    : IN: payload containing xconnection
 *  Changes       :
 *  Returns       : OK
 *
 *****************************************************************************/
STATUS ActionTrgStopMonitoring(void *payload)
{
    UBYTE i;
    XCONNECTION xconnection = ((TRG_PL_STOP_MONITORING *)payload)->xconnection;

    for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if ((event_trigger[i].state != IDLE) &&
            (event_trigger[i].xconnection == xconnection))
        {
            event_trigger[i].state = IDLE;

            /* Disable EIT-PF Acquisition */
            if (event_trigger[i].eit_handle)
            {
                CORE_DisableSISubTable(event_trigger[i].eit_handle);
                event_trigger[i].eit_handle = NULL;
                /* CQ:791200 */
                if(event_trigger[i].alarm_handle != NULL)
                {
                    CancelAlarm(event_trigger[i].alarm_handle);
                }
                event_trigger[i].alarm_handle = NULL;
            }
         SEMS_IndicateEventHasStopped(i);
        }
    }

    return OK;
}


/******************************************************************************
 *
 *  Function Name : MakeXlocatorEvent
 *  Description   : Make Xlocator event from DVB event reference.
 *
 *  Parameters    : IN : DVB_EVENT_REF
 *                  OUT: XLOCATOR_EVENT
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
static void MakeXlocatorEvent(DVB_EVENT_REF *dvb, XLOCATOR_EVENT *xloc)
{
    xloc->tag = XLOCATOR_TYPE_EVENT_DVB_SI_VALID;
    xloc->original_network_id[1] = (UBYTE)(dvb->original_network_id & 0x00FF);
    xloc->original_network_id[0] = (UBYTE)((dvb->original_network_id & 0xFF00)>>8);
    xloc->transport_stream_id[1] = (UBYTE)(dvb->transport_stream_id & 0x00FF);
    xloc->transport_stream_id[0] = (UBYTE)((dvb->transport_stream_id & 0xFF00)>>8);
    xloc->service_id[1] = (UBYTE)(dvb->service_id & 0x00FF);;
    xloc->service_id[0] = (UBYTE)((dvb->service_id & 0xFF00)>>8);
    xloc->event_id[1] = (UBYTE)(dvb->event_id & 0x00FF);
    xloc->event_id[0] = (UBYTE)((dvb->event_id & 0xFF00)>>8);

}

/* CQ:791200 */
/******************************************************************
 * Function Name : TrgPollTimer

 * Description   : This is the CallBack function which gets on
                         timer expiration.

 * Parameters  : alarm_id[IN] - alarm handle
 *
 * Returns       : None
*******************************************************************/

void TrgPollTimer(void *alarm_id)
{
       USHORT i;
    for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if ((event_trigger[i].state != IDLE) &&
            (HANDLE_CMP(event_trigger[i].alarm_handle, alarm_id ) == 0))
        {

                TrgRepostEitAcquired(event_trigger[i].eit_handle);
                CancelAlarm(event_trigger[i].alarm_handle);
                event_trigger[i].alarm_handle = NULL;
                break;
        }
    }

}

