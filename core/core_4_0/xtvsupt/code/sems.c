/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE 4.0
*  Task/Module Name    : sems.c
*  File Name           :
*  Author              :
*  Originated          : 09/03/2011
*
*  Description         : Implements SEMs (Schedule Event Monitoring Services) feature
*                      functionality
*                      Every program booked for the record needs to be monitored for
*                      the possible schedule change or for being cancelled
*                       The latest schedule data  for each booked for record program
*                      has to be made available to the XTV services (PSC).
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.34  $$Author:   dharmendrap  $$Date:
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* CMCF Inc */
#ifdef ENABLE_MHSI_SUPPORT
#include "system_common.h"
#include "stdbool.h"
#endif
/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apisienq.h"
#ifdef ENABLE_MHSI_SUPPORT
#include "apimhsi.h"
#include "apimhsi_search.h"
#endif
#include "apisvm.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "database.h"
#include "ucos.h"
#include "rtc.h"
#include "eitscan.h"
#include "eitsc.h"
#include "sienq.h"
#include "coretask.h"
#include "crtimes.h"
#include "dvbstrng.h"
#include "xconn.h"
#include "si_nq.h"
#include "coredbg.h"
#include "crcommon.h"       /* Common CRID resolver routines */
#include "crsevent.h"
#include "enqutils.h"
#include "database.h"

#ifdef IP_CMDC_SI_CLIENT
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "oob.h"
#include "cal_sienq.h"
#include "cal_common.h"
#endif
/* Intramodule includes */
#include "sems.h"


#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
#define TIMER_RETRY_SLEEP_TIME              (100)
#define MAX_ATTEMPTS_TO_SET_TIMER           (100)
#define TIMER_DELAY_FOR_SEMS_COMPLETE_NOTIF (1 * 60 * 50) /* 1 minute */
/*
 * Max sem object info to get from MHSI in one cycle: Otherwise Sems locks the
 * sems semaphore untill it monitors all the events set to sems at max of 150
 * which takes around 2 secs and box will be stuck
 * This happens during update in MHSI while user tries to book an event or channel change
 * or booking a recording or booking a reminder etc which ever invo0ked by application
 * ulive00990234-[Developer Raised] Sems holding the control for a longer time on update in schedule for MHSI
 */
#define MAXIMUM_SEM_OBJECTS_PER_CYCLE       (5)
#endif /* (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */

#define SEMS_INVALID_NODE          (0xFFFE)

#define MAX_NUM_MONITORED_EVTS      150

#define PRESENT_EVENT_INCLUDED      (0)
#define PRESENT_EVENT_EXCLUDED      (1)

#define SEMS_HANDLE_PREFIX          (0x8000)

#define SEMS_HANDLE_TO_NODE(_H_)    ((_H_) & 0x7FFF)
#define SEMS_NODE_TO_HANDLE(_N_)    ((_N_) | SEMS_HANDLE_PREFIX)
#define SEMS_VALID_HANDLE(_H_)      (((_H_) & 0x8000) == SEMS_HANDLE_PREFIX)
#define SEMS_VALID_NODE(_N_)        ((_N_) < MAX_NUM_MONITORED_EVTS)

typedef USHORT  SEMS_NODE;              /* An Node in the SEMS OBJECTS Linked List */

typedef struct sems_monitor_event
{
    XUCHAR          psc_tag;            /* XLOCATOR TAG sent by PSC in Monitor ON. */
    DVB_EVENT_REF   event_ref;          /* Event Reference. */
    XSEMS_WINDOW    nominal_sched;      /* Nominal Scheduled Time of the event. */
    XSEMS_CHANGE    change;             /* Kind of change identified */
    BOOLEAN         notify_change;      /* Marked as to notify PSC about the change */
    BOOLEAN         triggered;            /* set by Triggers if event has started */
    UBYTE           event_name[MAX_DVB_TITLE];  /* Name of the event */
    SEMS_NODE       next_event;                 /* Link to the next event in the list */
    SEMS_NODE       prev_event;                 /* Link to the prev event in the list */

}SEMS_MONITOR_OBJECT;

typedef struct sems_running_events
{
    BOOLEAN         bRunning;
    DVB_EVENT_REF   event_ref;

}SEMS_RUNNING_EVENT;


#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
void SEMS_CB_ScheduleListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                MHSI_API_SCHEDULE_INFO*             schedule_info);

STATUS ProcessSchGetEventInfoByEventIdAndTime( DVB_EVENT_REF *dvb_event_ref,
            ULONG epoch_start_time,
            ULONG epoch_end_time,
            GENRE_SCH_GRID_EVENT *event_info);

#endif  /**/

void SEMSGetEventInfo(SEMS_MONITOR_OBJECT *sems_obj, XSEMS_EVENT_INFO *event_info, XSEMS_CHANGE *change_reason);

/* This will be moved to common header later */
#ifdef ENABLE_OOB_SUPPORT
extern STATUS ProcessSchGetInbandEventInfoByEventId(DVB_EVENT_REF *dvb_event_ref,
                                             GENRE_SCH_GRID_EVENT *event_info,
                                             BOOLEAN monitor_type,
                                             TIME_STAMP event_start_time,
                                             ULONG event_duration);

extern STATUS ProcessSchGetEventInfoExByEventId(DVB_EVENT_REF *dvb_event_ref,
                                         GRID_EVENT_INFO *p_event_info,
                                         TIME_STAMP event_start_time,
                                         ULONG event_duration);

#endif /* ENABLE_OOB_SUPPORT */

extern XSTATUS XMW_GetDisappearedLocator(XLOCATOR_EVENT old_event_ref,XSEMS_WINDOW  event_details,
                                                                   XLOCATOR_EVENT* new_event_ref);


static SEMS_NODE   f_sems_head_node = SEMS_INVALID_NODE; /* First monitored object of the linked list */
static SEMS_NODE   f_sems_tail_node = SEMS_INVALID_NODE; /* Last monitored object of the linked list */
static SEMS_NODE   f_sems_last_checked  = SEMS_INVALID_NODE;    /* Last Checked object */
static SEMS_NODE   f_sems_num_events_mon    = 0;


static SEMS_NODE   f_sems_free_list_head    = SEMS_INVALID_NODE;    /* Free list head */
static SEMS_NODE   f_sems_num_node_used = 0;    /* Total number of slots used. free list nodes + monitored obj list */


static MEMORY_TAG      f_sems_events_monitored = NULL;

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
static ULONG    monitor_end_time    = 0;
static ULONG    sems_timer_id       = INVALID_TIMER_ID;
static SEMS_NODE   f_sems_suspended_node    = SEMS_INVALID_NODE;    /* node where sems monitoring suspended temporarily */
#endif /* (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */

static SEMS_RUNNING_EVENT f_running_events[MAX_OPEN_XCONNECTIONS];

/**/
static STATUS SEMSInsertObjIntoList(SEMS_MONITOR_OBJECT *obj, SEMS_NODE *obj_loc);
static STATUS SEMSRemoveObjFromList(SEMS_NODE obj_loc);
static STATUS SEMSEmptyObjList (void);

static STATUS SEMSEnquireEventInfoFromSchedule(DVB_EVENT_REF *dvb_event_ref,
                                    const XSEMS_WINDOW      *nominal_sched,
                                    BOOLEAN                 monitor_type,
                                    GENRE_SCH_GRID_EVENT    *event_info);

static BOOLEAN  SEMSIsEventTriggered(DVB_EVENT_REF *dvb_event_ref);
static XSTATUS  SEMSGetDisappearedLocator(XLOCATOR_EVENT old_event_ref,
                            XSEMS_WINDOW  event_details,
                            XLOCATOR_EVENT* new_event_ref);

extern STATUS DVBSI_SchEventServiceGroup(SERVICE_REF * service_reference, UBYTE present_following,
                                          UBYTE max_size, GENRE_SCH_GRID_EVENT * grid_event, UBYTE * num_events,
                                          BOOLEAN use_on_demand_requests);

extern STATUS ProcessSchGetEventInfoByEventIdCache(DVB_EVENT_REF *dvb_event_ref,
					        GENRE_SCH_GRID_EVENT *event_info,
        					BOOLEAN monitor_type,
        					TIME_STAMP event_start_time,
      					       ULONG event_duration);

#ifdef IP_CMDC_SI_CLIENT
static void CopyDataSourceToDest(UBYTE *source_buffer, UBYTE* dest_buffer, USHORT dest_buffer_len);

extern void CopyStringFromSourceToDestBuffer(const UBYTE *source_string,
                                      UBYTE *destination_buffer,
                                      USHORT source_len,
                                      USHORT *dest_len);
#endif

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
static void SEMSSetSearchTimer (void);
static void SEMSClearSearchTimer (void);
#endif /* #if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */

/****************************************************************************
 *  Function Name : SEMS_Init
 *  Description   : This function initialise all the sems module.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void SEMS_Init(void)
{
    UBYTE i;
    STATUS status;

    for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        f_running_events[i].bRunning  = FALSE;
    }

    status = CMIMemoryRequest(
                    &f_sems_events_monitored,
                    0,
                    sizeof(SEMS_MONITOR_OBJECT) * MAX_NUM_MONITORED_EVTS);

    if (status != OK)
    {
        f_sems_events_monitored = NULL;
        SEMS_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"SEMS_Init", "Malloc Failed %u", sizeof(SEMS_MONITOR_OBJECT) * MAX_NUM_MONITORED_EVTS));
    }

    f_sems_head_node    = SEMS_INVALID_NODE;
    f_sems_tail_node     = SEMS_INVALID_NODE;
    f_sems_last_checked  = SEMS_INVALID_NODE;
    f_sems_num_events_mon   = 0;

    f_sems_free_list_head   = SEMS_INVALID_NODE;
    f_sems_num_node_used    = 0;

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
    f_sems_suspended_node   = SEMS_INVALID_NODE;
    MHSI_API_RegisterScheduleInfoListener(
                SEMS_CB_ScheduleListener,
                (MHSI_API_SCHEDULE_INFO_TYPE_EVENT | MHSI_API_SCHEDULE_INFO_TYPE_GROUP));
#endif /* (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */

    SEMS_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"SEMS_Init", "Init SUCCEED!" ));
}

/****************************************************************************
 *  Function Name : SEMSInsertObjIntoList
 *  Description   : This function inserts/appends a new sems object
 *                  in the list
 *
 *  Parameters    : [in] obj - new object to be inserted/appended
 *                  [out] obj_loc - location of the inserted object
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SEMSInsertObjIntoList(SEMS_MONITOR_OBJECT *obj, SEMS_NODE *obj_loc)
{
    STATUS status = NOT_OK;
    SEMS_MONITOR_OBJECT *sems_obj;
    SEMS_NODE   new_slot = SEMS_INVALID_NODE;
#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
    SEMS_NODE   temp_node;
#endif

    /* NOTE: There should be atleast one slot free in the array. */

    status = CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj);

    if (status == OK)
    {
        if (f_sems_head_node == SEMS_INVALID_NODE)
        {
            /* List is empty! */
            new_slot    = 0;
            f_sems_head_node    = 0;
            f_sems_tail_node    = 0;

            memcpy(&sems_obj[new_slot], obj, sizeof (SEMS_MONITOR_OBJECT));
            sems_obj[new_slot].next_event   = SEMS_INVALID_NODE;
            sems_obj[new_slot].prev_event   = SEMS_INVALID_NODE;
            ++f_sems_num_node_used;
        }
        else
        {
            /* List is not empty! */

            /* Get an slot from free list */
            if (f_sems_free_list_head == SEMS_INVALID_NODE)
            {
                /* Free list is Empty! So no slot to reuse. */
                /* Go to the end of allocated slots */
                new_slot    = f_sems_num_node_used;

                ++f_sems_num_node_used;
            }
            else
            {
                /* Take the first slot in the free list */
                new_slot = f_sems_free_list_head;

                /* Move to the next free slot */
                f_sems_free_list_head = sems_obj[new_slot].next_event;
            }

            memcpy(&sems_obj[new_slot], obj, sizeof (SEMS_MONITOR_OBJECT));
            sems_obj[new_slot].next_event   = SEMS_INVALID_NODE;
            sems_obj[new_slot].prev_event   = SEMS_INVALID_NODE;

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))

            temp_node = f_sems_head_node;

            while (temp_node != SEMS_INVALID_NODE)
            {
                if (sems_obj[temp_node].nominal_sched.start_time.time >= sems_obj[new_slot].nominal_sched.start_time.time)
                {
                    break;
                }
                temp_node = sems_obj[temp_node].next_event;
            }

            if (temp_node != SEMS_INVALID_NODE)
            {
                /* Insert! */
                sems_obj[new_slot].next_event   = temp_node;
                sems_obj[new_slot].prev_event   = sems_obj[temp_node].prev_event;

                if (sems_obj[temp_node].prev_event != SEMS_INVALID_NODE)
                {
                    sems_obj[sems_obj[temp_node].prev_event].next_event = new_slot;
                }

                sems_obj[temp_node].prev_event  = new_slot;

                if (temp_node == f_sems_head_node)
                {
                    f_sems_head_node = new_slot;
                }
            }
            else
            {
                /* Append! */
                sems_obj[f_sems_tail_node].next_event   = new_slot;
                sems_obj[new_slot].prev_event = f_sems_tail_node;
                f_sems_tail_node    = new_slot;
            }
#else /* (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */
            /* Append! */
            sems_obj[f_sems_tail_node].next_event   = new_slot;
            sems_obj[new_slot].prev_event = f_sems_tail_node;
            f_sems_tail_node    = new_slot;

#endif /*!(defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */

        }
        *obj_loc    = new_slot;
        ++f_sems_num_events_mon;
        CMIMemoryUnlock(f_sems_events_monitored);
    }

    return status;
}

/****************************************************************************
 *  Function Name : SEMSEmptyObjList
 *  Description   : This function makes the list empty.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS SEMSEmptyObjList (void)
{
    STATUS status = NOT_OK;
    SEMS_MONITOR_OBJECT *sems_obj;

    status = CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj);

    /* Empty the list! */
    if (status == OK)
    {
        f_sems_head_node    = SEMS_INVALID_NODE;
        f_sems_tail_node     = SEMS_INVALID_NODE;
        f_sems_last_checked  = SEMS_INVALID_NODE;
        f_sems_num_events_mon   = 0;

        f_sems_free_list_head   = SEMS_INVALID_NODE;
        f_sems_num_node_used    = 0;

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
        f_sems_suspended_node   = SEMS_INVALID_NODE;
#endif /* #if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */
        CMIMemoryUnlock(f_sems_events_monitored);
    }

    return status;
}

/****************************************************************************
 *  Function Name : SEMSRemoveObjFromList
 *  Description   : This function removes an obj from the list.
 *
 *  Parameters    : obj_loc - list node identifier
 *
 *  Changes       :
 *
 *  Returns       : the status of removal
 *
 ******************************************************************************/
static STATUS SEMSRemoveObjFromList(SEMS_NODE obj_loc)
{
    STATUS status = NOT_OK;
    SEMS_MONITOR_OBJECT *sems_obj;

    status = CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj);

    if (status == OK)
    {

        /* Move the nodes, in case any of the indicators points to the node to be removed. */
        if (f_sems_last_checked == obj_loc)
        {
            f_sems_last_checked = sems_obj[obj_loc].next_event;
        }

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
        if (f_sems_suspended_node == obj_loc)
        {
            f_sems_suspended_node = sems_obj[obj_loc].next_event;
        }
#endif /* (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */


        if (obj_loc == f_sems_head_node)
        {
            /* First node to be removed */
            if (obj_loc != f_sems_tail_node)
            {
                /* the list has more than one node */
                f_sems_head_node = sems_obj[obj_loc].next_event;
                sems_obj[f_sems_head_node].prev_event = SEMS_INVALID_NODE;
            }
        }
        else if (obj_loc == f_sems_tail_node)
        {
            /* Last node to be removed and the list has more than one node */
            f_sems_tail_node    = sems_obj[obj_loc].prev_event;
            sems_obj[f_sems_tail_node].next_event   = SEMS_INVALID_NODE;
        }
        else
        {
            /* Neither first nor last node !*/
            sems_obj[sems_obj[obj_loc].next_event].prev_event   = sems_obj[obj_loc].prev_event;
            sems_obj[sems_obj[obj_loc].prev_event].next_event   = sems_obj[obj_loc].next_event;
        }

        sems_obj[obj_loc].next_event    = SEMS_INVALID_NODE;
        sems_obj[obj_loc].prev_event    = SEMS_INVALID_NODE;

        --f_sems_num_events_mon;

        if (f_sems_num_events_mon == 0)
        {
            /* No more nodes in the list. Make the list empty!*/
            f_sems_head_node    = SEMS_INVALID_NODE;
            f_sems_tail_node     = SEMS_INVALID_NODE;
            f_sems_last_checked  = SEMS_INVALID_NODE;
            f_sems_num_events_mon   = 0;

            f_sems_free_list_head   = SEMS_INVALID_NODE;
            f_sems_num_node_used    = 0;
#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
            f_sems_suspended_node   = SEMS_INVALID_NODE;
#endif /* #if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */
        }
        else
        {
            /* Insert the freed node into the free list. */
            sems_obj[obj_loc].next_event    = f_sems_free_list_head;
            f_sems_free_list_head   = obj_loc;
        }

        CMIMemoryUnlock(f_sems_events_monitored);
    }

    return status;
}

/****************************************************************************
 *  Function Name : SEMSEnquireEventInfoFromSchedule
 *  Description   : This function Enquires the event information from the schedule
 *
 *  Parameters    : [in] dvb_event_ref  - event reference
 *                  [in] nominal_sched  - nominal schedule of the event
 *                  [in] monitor_type   - Event Monitoring on/off
 *                  [out] event_info    - event information.
 *  Changes       :
 *
 *  Returns       : the status of enquiry
 *
 ******************************************************************************/
static STATUS SEMSEnquireEventInfoFromSchedule(DVB_EVENT_REF *dvb_event_ref,
                                    const XSEMS_WINDOW      *nominal_sched,
                                    BOOLEAN                 monitor_type,
                                    GENRE_SCH_GRID_EVENT    *event_info)
{
    STATUS  status_eit;

#ifdef ENABLE_OOB_SUPPORT
    /* try to extract event info from the EIT table if available else check if it is OOB event*/
    status_eit = ProcessSchGetInbandEventInfoByEventId(
                                    dvb_event_ref,
                                    event_info,
                                    monitor_type,
                                    nominal_sched->start_time.time,
                                    (ULONG)nominal_sched->duration/MILLISECS_PER_SEC /*converting milli-sec to sec*/);
#else
    status_eit = ProcessSchGetEventInfoByEventIdCache(dvb_event_ref, event_info,
    													monitor_type,
    													nominal_sched->start_time.time,
    													(ULONG)nominal_sched->duration/MILLISECS_PER_SEC/*Converting millisec to sec */);
#endif

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SEMSEnquireEventInfoFromSchedule", "Event <0x%X,0x%X,0x%X,0x%X> retunred with %u.",
            dvb_event_ref->original_network_id,
            dvb_event_ref->transport_stream_id,
            dvb_event_ref->service_id,
            dvb_event_ref->event_id,
            status_eit));

    return status_eit;
}

/****************************************************************************
 *  Function Name : SEMSIsEventTriggered
 *  Description   : This function returns the event is triggered on not
 *
 *  Parameters    : [in] dvb_event_ref  - event reference
 *
 *  Changes       :
 *
 *  Returns       : Event Triggered or Not
 *
 ******************************************************************************/
static BOOLEAN  SEMSIsEventTriggered(DVB_EVENT_REF *dvb_event_ref)
{
    UBYTE i;
    BOOLEAN triggered = FALSE;

    for (i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if ((f_running_events[i].bRunning == TRUE) &&
            (f_running_events[i].event_ref.event_id == dvb_event_ref->event_id) &&
            (f_running_events[i].event_ref.service_id == dvb_event_ref->service_id) &&
            (f_running_events[i].event_ref.original_network_id == dvb_event_ref->original_network_id) &&
            (f_running_events[i].event_ref.transport_stream_id == dvb_event_ref->transport_stream_id))
        {
            triggered = TRUE;
            SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMSIsEventTriggered", "Event <0x%X,0x%X,0x%X,0x%X> Started Already",
                    f_running_events[i].event_ref.original_network_id,
                    f_running_events[i].event_ref.transport_stream_id,
                    f_running_events[i].event_ref.service_id,
                    f_running_events[i].event_ref.event_id));
            break;
        }
    }

    return (triggered);
}

/****************************************************************************
 *  Function Name : SEMSConvertSemsObjtoXLocator
 *  Description   : converts to USHORT to UCHAR[2] while filling in the OUT parameter
 *  Parameters    : IN: ptr to current_obj
 *                 OUT: ptr to event_ref
 *  Changes       :
 *
 *  Returns       : OUT parameter
 ******************************************************************************/
static void SEMSConvertSemsObjtoXLocator(DVB_EVENT_REF *dvb_event, XLOCATOR_EVENT *event_ref)
{

    event_ref->service_id[0] = (XUCHAR)((dvb_event->service_id)>> 8);;
    event_ref->service_id[1] = (XUCHAR)(dvb_event->service_id);

    event_ref->transport_stream_id[0] = (XUCHAR)((dvb_event->transport_stream_id)>>8);
    event_ref->transport_stream_id[1] = (XUCHAR)(dvb_event->transport_stream_id);

    event_ref->original_network_id[0] = (XUCHAR)((dvb_event->original_network_id)>>8);
    event_ref->original_network_id[1] = (XUCHAR)(dvb_event->original_network_id);

    event_ref->event_id[0] = (XUCHAR)((dvb_event->event_id)>>8);
    event_ref->event_id[1] = (XUCHAR)(dvb_event->event_id);
}

/****************************************************************************
 *
 *  Function Name : SEMS_IndicateEventHasStopped
 *  Description   : Set a flag in SEMS object to indicate that an event has stopped
 *
 *  Parameters    : event_entry
 *
 *  Changes       : event_status
 *
 *  Returns       : None
 ******************************************************************************/
void SEMS_IndicateEventHasStopped (UBYTE event_entry)
{
    UBYTE err;

    /* Obtain the semaphore */
    OSSemPend(sems_semaphore, 0, &err);

    if (event_entry < MAX_OPEN_XCONNECTIONS)
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_IndicateEventHasStopped",
                "Event <0x%X,0x%X,0x%X,0x%X> Set to Stopped @: %u",
                f_running_events[event_entry].event_ref.original_network_id,
                f_running_events[event_entry].event_ref.transport_stream_id,
                f_running_events[event_entry].event_ref.service_id,
                f_running_events[event_entry].event_ref.event_id,
                event_entry));

        f_running_events[event_entry].bRunning  = FALSE;
    }

    /* Release the semaphore */
    OSSemPost(sems_semaphore);
}

/****************************************************************************
 *
 *  Function Name : SEMS_IndicateEventHasStarted
 *  Description   : Set a flag in SEMS object to indicate that an event has started
 *
 *  Parameters    : Event reference
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS SEMS_IndicateEventHasStarted (UBYTE event_entry, const DVB_EVENT_REF* dvb_event_ref)
{
    SEMS_MONITOR_OBJECT *sems_obj;
    STATUS status = OK;
    UBYTE err;
    SEMS_NODE   obj_loc;

    /* Obtain the semaphore */
    OSSemPend(sems_semaphore, 0, &err);

    if(event_entry < MAX_OPEN_XCONNECTIONS)
    {
        /* remember that this event has now started */
        f_running_events[event_entry].bRunning  = TRUE;
        f_running_events[event_entry].event_ref.event_id = dvb_event_ref->event_id;
        f_running_events[event_entry].event_ref.service_id = dvb_event_ref->service_id;
        f_running_events[event_entry].event_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
        f_running_events[event_entry].event_ref.original_network_id = dvb_event_ref->original_network_id;

        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_IndicateEventHasStarted", "Event <0x%X,0x%X,0x%X,0x%X> Started.",
                f_running_events[event_entry].event_ref.original_network_id,
                f_running_events[event_entry].event_ref.transport_stream_id,
                f_running_events[event_entry].event_ref.service_id,
                f_running_events[event_entry].event_ref.event_id));
    }

    /* Search for event in SEMS object list */

    if(f_sems_num_events_mon > 0)
    {
        if(CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj) == OK)
        {
            obj_loc = f_sems_head_node;

            while(obj_loc != SEMS_INVALID_NODE) /* loop through the entire SEMs list */
            {
               /* try to find the item we want  */
                if( (sems_obj[obj_loc].event_ref.event_id == dvb_event_ref->event_id)
                    && (sems_obj[obj_loc].event_ref.service_id == dvb_event_ref->service_id)
                    && (sems_obj[obj_loc].event_ref.transport_stream_id == dvb_event_ref->transport_stream_id)
                    && (sems_obj[obj_loc].event_ref.original_network_id == dvb_event_ref->original_network_id))
                {
                    /* Set flag in the SEMS object that the event has been triggered */
                    sems_obj[obj_loc].triggered = TRUE;
                    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SEMS_IndicateEventHasStarted", "<%x, %x, %x, %x> Set to Triggered", dvb_event_ref->event_id, dvb_event_ref->service_id, dvb_event_ref->transport_stream_id, dvb_event_ref->original_network_id));
                    break;
                }

                obj_loc = sems_obj[obj_loc].next_event;

            } /* end while - checked all SEMs list items */
            CMIMemoryUnlock(f_sems_events_monitored);
        }
        else
        {
            status = NOT_OK;                 /* failed to lock */
        }
    }

    /* Release the semaphore */
    OSSemPost(sems_semaphore);

    return (status);
}


/****************************************************************************
 *
 *  Function Name : XMW_SEMS_MonitorOn
 *  Description   :  before creating an object to monitor - extract schedule data for
 *                 event from the current broadcast stream -
 *                  - to check if PSC supplyed event start time and duration
 *                 is up to date - if not - store the correct one - as in EIT
 *
 *  Parameters    : IN:  event_ref,  *nominal_sched
 *                 OUT: *mw_evt_handle
 *  Changes       :
 *
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
XSTATUS XMW_SEMS_MonitorOn(const XLOCATOR_EVENT *event_ref, const XSEMS_WINDOW *nominal_sched,
                                 XSEMS_MONITOR_TYPE monitor_type, MW_SEMS_HANDLE *mw_evt_handle)
{
    STATUS                  status_eit = OK;
    DVB_EVENT_REF           dvb_event_ref = {0};
    GENRE_SCH_GRID_EVENT    event_info;
    BOOLEAN                 event_changed = FALSE;
    UBYTE                   event_name[MAX_DVB_TITLE+1] = {0}; /*ULive01747323*/
    XSTATUS                 xstatus = XSTATUS_ERROR;
    UBYTE                   err;
    SEMS_MONITOR_OBJECT     new_obj;
    SEMS_NODE               obj_loc = SEMS_INVALID_NODE;
    NDS_TIME                nds_time;

    OSSemPend(sems_semaphore, 0, &err);

#ifdef CORE_MHSI_TEST
    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_MonitorOn", "Trying for sem cnt %u", sems_semaphore->OSEventCnt));
#endif
#ifdef CORE_MHSI_TEST
    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_MonitorOn", "Gotsem"));
#endif

    if ((event_ref != NULL) && (nominal_sched != NULL) && (mw_evt_handle != NULL))
    {
        if (f_sems_num_events_mon < MAX_NUM_MONITORED_EVTS)
        {
            /* fill dvb_event_ref data structure  */
            ConvertXLocatorToDVB(event_ref, &dvb_event_ref);

            /* CQ867192: Initialise event_info stack variable */
            memset((void *)&event_info, 0, sizeof(GENRE_SCH_GRID_EVENT));

            /* Initialise event_name pointer */
            event_info.event_name = event_name;

            status_eit = SEMSEnquireEventInfoFromSchedule(
                                                &dvb_event_ref,
                                                nominal_sched,
                                                (((XSEMS_MONITOR_TYPE_EVENT_INFO & monitor_type) != 0)?TRUE:FALSE),
                                                &event_info);

#if (defined(ENABLE_OOB_SUPPORT) || defined (IP_CMDC_SI_CLIENT))
            if (status_eit == DB_REQUEST_SI_ON_DEMAND)
            {
                /*Do Nothing*/
            }
            else
#endif
            {
                /* ULive00671472 */
                /* table available but event is not there */
                if ((status_eit != OK) && (status_eit != DB_SUB_TABLE_UNAVAILABLE) && (status_eit != EIT_DATA_NOT_ACCESSIBLE)
#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
                    && (status_eit != WARN_EVENT_NOT_AVAILABLE)
#endif
                )
                {
                     event_changed = TRUE;
                }
            }


            new_obj.event_ref.event_id              = dvb_event_ref.event_id;
            new_obj.event_ref.service_id            = dvb_event_ref.service_id;
            new_obj.event_ref.original_network_id   = dvb_event_ref.original_network_id;
            new_obj.event_ref.transport_stream_id   = dvb_event_ref.transport_stream_id;

            new_obj.psc_tag     = event_ref->tag;
            new_obj.triggered   = SEMSIsEventTriggered(&dvb_event_ref);
            new_obj.change = XSEMS_CHANGE_UNDEF;

            if (status_eit == OK)
            {
                nds_time.mjd    = event_info.event_start_day; /* days from 1900 */
                nds_time.mutc   = event_info.event_start_time; /* sec from 00:00 hours to event start */

                new_obj.nominal_sched.start_time.time   = ConvertNdsTimeToTimeStamp(&nds_time);/* sec since 1970 to event start */
                new_obj.nominal_sched.duration = (LONG)(event_info.event_duration) * MILLISECS_PER_SEC;/* sec to ms */

                /* Copy the event name only after eit status is OK */
                DvbStrCpy(new_obj.event_name, event_info.event_name);

                if ((XSEMS_MONITOR_TYPE_EVENT_INFO & monitor_type) != 0)
                {
                    new_obj.change = XSEMS_CHANGE_EVENT_INFO_AVAILABLE;
                    new_obj.notify_change = TRUE;
                    event_changed = TRUE;
                }
                else
                {
                    if ((new_obj.nominal_sched.start_time.time == nominal_sched->start_time.time)
                        && (new_obj.nominal_sched.duration == nominal_sched->duration))
                    {
                        new_obj.notify_change = FALSE;
                    }
                    else
                    {
                        new_obj.change = XSEMS_CHANGE_MOVED;
                        new_obj.notify_change = TRUE;
                        event_changed = TRUE;
                    }
                }
            }
            else
            {
                new_obj.nominal_sched.start_time.time = nominal_sched->start_time.time;
                new_obj.nominal_sched.duration = nominal_sched->duration;
                new_obj.notify_change = FALSE;
                SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XMW_SEMS_MonitorOn", "Going with Nominal Time"));
            }

            /* Insert the obj into the list */
            if (SEMSInsertObjIntoList(&new_obj, &obj_loc) == OK)
            {
                if (event_changed == TRUE)
                {
                    f_sems_last_checked = obj_loc;
                }

                *mw_evt_handle  = (MW_SEMS_HANDLE)SEMS_NODE_TO_HANDLE(obj_loc);

                xstatus = XSTATUS_OK;

               if((new_obj.triggered == FALSE) && (new_obj.notify_change == TRUE))
               {
                   SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XMW_SEMS_MonitorOn", "X48_SEMS_Notify_Changed () 0x%X", f_sems_last_checked));
                   /* prompt PSC to start interrogate loop */
                   (void)X48_SEMS_Notify_Changed();
               }
            }

        }
        else
        {
            xstatus = XSTATUS_NOT_AVAILABLE;
        }
    }
    else
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }

    /* Release the semaphore */
    OSSemPost(sems_semaphore);

#ifdef CORE_SEMS_DBG
    if (xstatus == XSTATUS_OK)
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_MonitorOn", "<0x%X, 0x%X, 0x%X, 0x%X> Handle 0x%X, Mon Type 0x%X",
                    dvb_event_ref.original_network_id,
                    dvb_event_ref.transport_stream_id,
                    dvb_event_ref.service_id,
                    dvb_event_ref.event_id,
                    *mw_evt_handle,
                    monitor_type));
    }
    else
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_MonitorOn", "<0x%X, 0x%X, 0x%X, 0x%X> Error %d, Mon Type %x",
                    dvb_event_ref.original_network_id,
                    dvb_event_ref.transport_stream_id,
                    dvb_event_ref.service_id,
                    dvb_event_ref.event_id,
                    xstatus,
                    monitor_type));
    }
#endif /* CORE_SEMS_DBG */


    return(xstatus);
}

/****************************************************************************
 *
 *  Function Name : XMW_SEMS_MonitorOff
 *  Description   : Removes  event from the list
 *  Parameters    : IN: mw_evt_handle - handle of the event to remove
 *                  mw_evt_handle = MW_SEMS_HANDLE_INVALID -  remove all events
 *
 *  Changes       :
 *
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
XSTATUS XMW_SEMS_MonitorOff (MW_SEMS_HANDLE mw_event_handle)
{
    SEMS_NODE   obj_loc;
    XSTATUS xstatus = XSTATUS_OK;
    UBYTE err;

    OSSemPend(sems_semaphore, 0, &err);

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_MonitorOff",
                "event_handle 0x%X", mw_event_handle));

    if (mw_event_handle == (MW_SEMS_HANDLE)MW_SEMS_HANDLE_INVALID)
    {
        /* need to remove all objects on the list */
        if (SEMSEmptyObjList() != OK)
        {
            xstatus = XSTATUS_ERROR;
        }
    }
    else
    {
        if (SEMS_VALID_HANDLE(mw_event_handle))
        {
            obj_loc = (SEMS_NODE) SEMS_HANDLE_TO_NODE(mw_event_handle);

            if ((!(SEMS_VALID_NODE(obj_loc))) || (SEMSRemoveObjFromList(obj_loc) != OK))
            {
                xstatus = XSTATUS_ERROR;
            }
        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }
    }

     /* Release the semaphore */
    OSSemPost(sems_semaphore);

#ifdef CORE_SEMS_DBG
    if (xstatus == XSTATUS_OK)
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_MonitorOff", "Handle 0x%X SUCCEED", mw_event_handle));
    }
    else
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_MonitorOff", "Error %d", xstatus));
    }
#endif /* CORE_SEMS_DBG */

    return(xstatus);
}



XSTATUS XMW_SEMS_ClearAll (void)
{
    return (XMW_SEMS_MonitorOff(MW_SEMS_HANDLE_INVALID));
}

#ifdef IP_CMDC_SI_CLIENT
/******************************************************************************
*
*  Function Name : CopyDataSourceToDest
*  Description   : Copy string from source buffer to destination buffer taking into
*                  account the encoding type
*  Params        : [IN]  const UBYTE *source_stringbuffer
*                : [IN]  USHORT dest_buffer_len
*                : [IN] UBYTE *destination_buffer
*  Returns       : none
*
******************************************************************************/
static void CopyDataSourceToDest(UBYTE *source_buffer, UBYTE* dest_buffer, USHORT dest_buffer_len)
{
	USHORT source_len = 0;

	DvbStringLength(source_buffer, &source_len);

	CopyStringFromSourceToDestBuffer(source_buffer, dest_buffer, source_len, &dest_buffer_len);
}
#endif

void SEMSGetEventInfo(SEMS_MONITOR_OBJECT *sems_obj, XSEMS_EVENT_INFO *event_info, XSEMS_CHANGE *change_reason)
{

#if (defined(ENABLE_OOB_SUPPORT) || defined(SERIES_LINK))
    CRID_INFO crid_info = {0};
#endif
    USHORT pseudo_ch = 0;
    SERVICE_REF serv_ref;
    UBYTE service_name[MAX_DVB_SERVICE_NAME + 1] = {0};

#ifdef ENABLE_BDL_SUPPORT
    DATA_IN_EX_INFO data_in_ex_info;
    STATUS ex_info_status;
    UBYTE crid_data_block[EXTENDED_DATA_LENGTH] = {0};
    USHORT temp_last_tx_time = 0;
    USHORT temp_exp_time = 0;
    UBYTE *extended_info;
    USHORT bytes_processed = 0;
    UBYTE content_tag;
#endif

    /*
     * Local variable and buffer to read synopsis. Later if there is data available,
     * this will be copied to the buffer given by XTV component.
     */
    UBYTE event_synopsis[MAX_DVB_SYNOPSIS + 1] = {0};
    UBYTE event_synopsis_len = MAX_DVB_SYNOPSIS;
    /* CQ:853428 */
    GENRE_SCH_GRID_EVENT grid_event_info = {0};

#ifdef DVB_EXTENDED_INFO_SUPPORT
    /*
     * Local variable and buffer to read synopsis. Later if there is data available,
     * this will be copied to the buffer given by XTV component.
     */
    UBYTE event_extended_info[MAX_DVB_EXTENDED_EVENT_INFO_LENGTH + 1] = { 0 };
    USHORT dvb_extended_event_info_len = MAX_DVB_EXTENDED_EVENT_INFO_LENGTH;
#endif
    ULONG start_time = 0;
    NDS_TIME nds_time = {0};

#ifdef ENABLE_OOB_SUPPORT
    GRID_EVENT_INFO p_event_info;
    UBYTE event_title[MAX_DVB_TITLE + 1] = {0};
    STATUS status = NOT_OK;
    #elif defined (IP_CMDC_SI_CLIENT)
    GRID_EVENT_INFO p_event_info;
    UBYTE ev_title[MAX_DVB_TITLE] = {0};
    STATUS status = NOT_OK;
    UBYTE ev_synopsis[MAX_DVB_SYNOPSIS] = {0};
#endif

    *change_reason = sems_obj->change;
    event_info->event_ref.tag = sems_obj->psc_tag;
    event_info->schedule.start_time.time = sems_obj->nominal_sched.start_time.time;
    start_time = sems_obj->nominal_sched.start_time.time;
    event_info->schedule.start_time.milli = 0;
    event_info->schedule.duration = sems_obj->nominal_sched.duration;

    SEMSConvertSemsObjtoXLocator(&sems_obj->event_ref,&event_info->event_ref);

    event_info->is_cached_valid = XFALSE;
    /* Currently not supported */
    event_info->is_extended_valid = XFALSE;

    /* Copy the event name  */
    DvbStrCpy(event_info->cached_info.title, sems_obj->event_name);
    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SEMS_GetEventInfo",
                "name %s",
                sems_obj->event_name,
                event_info->cached_info.title));

    serv_ref.service_id = sems_obj->event_ref.service_id;
    serv_ref.original_network_id = sems_obj->event_ref.original_network_id;
    serv_ref.transport_stream_id = sems_obj->event_ref.transport_stream_id;

    if (ServiceRefToPseudoCh(&serv_ref, &pseudo_ch, BAT) == OK)
    {
        event_info->cached_info.pseudo_ch = pseudo_ch;
    }
    else if(ServiceRefToPseudoCh(&serv_ref, &pseudo_ch, NIT) == OK)
    {
        event_info->cached_info.pseudo_ch = pseudo_ch;
    }
    else if(ServiceRefToPseudoCh(&serv_ref, &pseudo_ch, SDT) == OK)
    {
        event_info->cached_info.pseudo_ch = pseudo_ch;
    }
#ifdef IP_CMDC_SI_CLIENT
    else if ((Cal_ServiceRefToPseudoCh(&serv_ref, &pseudo_ch)) == OK)
    {
        event_info->cached_info.pseudo_ch = pseudo_ch;
    }
#endif /* IP_CMDC_SI_CLIENT */

    /* Copy the service name */
    if(ExtractServiceName(&serv_ref,
                      service_name,
                      MAX_DVB_SERVICE_NAME) == OK)
    {
        DvbStrCpy(event_info->extended_info.service_name, service_name);
    }
    else
    {
        event_info->extended_info.service_name[0] = STRING_TERMINATOR;
    }

    event_info->extended_info.event_description[0] = STRING_TERMINATOR;

    event_info->extended_info.event_extended_description[0] = STRING_TERMINATOR;

    event_info->cached_info.series_id       = INVALID_SERIES_ID;
    event_info->cached_info.series_exp_date = 0;
    event_info->cached_info.ucrid           = INVALID_UPID;
    event_info->cached_info.ucrid_exp_date  = 0;

#ifdef ENABLE_OOB_SUPPORT
    /* try to extract event info from the EIT table if available
       else if it is OOB event & change reason is event_info then
       try to get the event info from OIG server*/

    if(*change_reason == XSEMS_CHANGE_EVENT_INFO_AVAILABLE)
    {
        /* CQ867192: Initialise p_event_info stack variable */
        memset((void *)&p_event_info, 0, sizeof(GRID_EVENT_INFO));

        p_event_info.event_title = event_title;
        p_event_info.synopsis = event_synopsis;
        p_event_info.event_crid_info = &crid_info;
        status = ProcessSchGetEventInfoExByEventId(&sems_obj->event_ref, &p_event_info,
                                                    sems_obj->nominal_sched.start_time.time,
                                                    (ULONG)sems_obj->nominal_sched.duration/MILLISECS_PER_SEC);
        if(status == OK)
        {
            event_info->schedule.start_time.time = sems_obj->nominal_sched.start_time.time = ConvertNdsTimeToTimeStamp(&p_event_info.start_date_time);
            event_info->schedule.start_time.milli = 0;
            event_info->schedule.duration = (LONG)p_event_info.event_duration*MILLISECS_PER_SEC;
            sems_obj->nominal_sched.duration = (LONG)p_event_info.event_duration*MILLISECS_PER_SEC;

                /* Copy the event name  */

            DvbStrCpy(sems_obj->event_name,p_event_info.event_title);

            DvbStrCpy(event_info->cached_info.title, sems_obj->event_name);

            DvbStrCpy(event_info->extended_info.event_description, p_event_info.synopsis);

            event_info->is_cached_valid = XTRUE;
            event_info->is_extended_valid = XTRUE;

#ifdef SERIES_LINK
            /* Update Series link properties if it is available */
            event_info->cached_info.series_id       = crid_info.series_id;
            event_info->cached_info.series_exp_date = (XULONG)ConvertExpiryDateToXTime(crid_info.series_exp_date);
            event_info->cached_info.ucrid           = crid_info.upid;
            event_info->cached_info.ucrid_exp_date  = (XULONG)ConvertExpiryDateToXTime(crid_info.upid_exp_date);
#endif /* SERIES_LINK */

        }
    }
    else
#elif defined(IP_CMDC_SI_CLIENT)
    /*This function returns the data available Inband if not gets it from OOB */
    if ((OK == IsServiceAvailableInCAL(&serv_ref)) && (*change_reason == XSEMS_CHANGE_EVENT_INFO_AVAILABLE))
    {

        memset((void *)&p_event_info, 0, sizeof(GRID_EVENT_INFO));

        p_event_info.event_title = ev_title;
        p_event_info.synopsis = ev_synopsis;
        p_event_info.event_crid_info = &crid_info;

        status = ProcessSchGetEventInfoByEventIdCAL(&sems_obj->event_ref, &p_event_info);

        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo"," OOB Query for Event Info status [%d]", status));

        if (OK == status)
        {
            CopyDataSourceToDest(p_event_info.event_title, sems_obj->event_name, MAX_DVB_TITLE);

            CopyDataSourceToDest(p_event_info.event_title, event_info->cached_info.title, MAX_DVB_TITLE);

            CopyDataSourceToDest(p_event_info.synopsis, event_info->extended_info.event_description, MAX_DVB_SYNOPSIS);

            event_info->schedule.start_time.time = sems_obj->nominal_sched.start_time.time = ConvertNdsTimeToTimeStamp(&p_event_info.start_date_time);
            event_info->schedule.start_time.milli = sems_obj->nominal_sched.start_time.milli = 0;
            event_info->schedule.duration = (LONG)((p_event_info.event_duration) * MILLISECS_PER_SEC);
            sems_obj->nominal_sched.duration = (LONG)((p_event_info.event_duration) * MILLISECS_PER_SEC);

#ifdef SERIES_LINK
            /* Update Series link properties if it is available */
            event_info->cached_info.series_id = crid_info.series_id;
            event_info->cached_info.series_exp_date = (XULONG)ConvertExpiryDateToXTime(crid_info.series_exp_date);
            event_info->cached_info.ucrid = crid_info.upid;
            event_info->cached_info.ucrid_exp_date = (XULONG)ConvertExpiryDateToXTime(crid_info.upid_exp_date);
#endif

            event_info->cached_info.genre = p_event_info.user_nibble;
            event_info->cached_info.content_flags = p_event_info.event_content;
            event_info->cached_info.rating = p_event_info.event_rating;

            event_info->is_cached_valid = XTRUE;
            event_info->is_extended_valid = XTRUE;
        }
    }
    else
#endif
    {
        /* Copy the event synopsis */
        ConvertTimeStampToNdsTime(start_time, &nds_time);
#ifdef DVB_EXTENDED_INFO_SUPPORT
        /* To Copy DVB Extended Info for the given event, if available */
        if (DVBSI_GetDVBExtendedEventInfo((const DVB_EVENT_REF *)&sems_obj->event_ref,
                                          &nds_time,
                                          (UBYTE *)&(event_extended_info[0]),
                                          &dvb_extended_event_info_len,
                                          TRUE) == OK)
        {
            DvbStrCpy(event_info->extended_info.event_extended_description, event_extended_info);
        }
#endif /* end ifdef DVB_EXTENDED_INFO_SUPPORT */

        /* To Copy DVB Synopsis for the given event, if available */
        if(DVBSI_SchEventDescription((const DVB_EVENT_REF *)&sems_obj->event_ref,
                                     &nds_time,
                                     (UBYTE *)&(event_synopsis[0]),
                                     &event_synopsis_len,
                                     TRUE) == OK)
        {
            DvbStrCpy(event_info->extended_info.event_description, event_synopsis);
        }
#ifdef SERIES_LINK
        if(ExtractSeriesInfo(sems_obj->event_ref, &crid_info) == OK)
        {
            /* Update Series link properties if it is available in the Schedule */
            event_info->cached_info.series_id       = crid_info.series_id;
            event_info->cached_info.series_exp_date = (XULONG)ConvertExpiryDateToXTime(crid_info.series_exp_date);
            event_info->cached_info.ucrid           = crid_info.upid;
            event_info->cached_info.ucrid_exp_date  = (XULONG)ConvertExpiryDateToXTime(crid_info.upid_exp_date);
        }
#endif /* SERIES_LINK */
        /* CQ:853428 */
        /* Following if block added for the above CQ. The change has been made to nofify the Genre
           info during booking itself. This will prevent the events from missing genre in the
           XTV catalog */
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo"," Caling for event info"));
        if(OK == ProcessSchGetEventInfoByEventId(&sems_obj->event_ref, &grid_event_info, 0))
        {
         event_info->cached_info.genre = grid_event_info.event_genre;
         event_info->cached_info.content_flags = grid_event_info.event_content;
         event_info->cached_info.rating = grid_event_info.event_rating;
        }

         /* If event info is available, set the flag true so that XTv can do the required functionality */
        if (*change_reason == XSEMS_CHANGE_EVENT_INFO_AVAILABLE)
        {
            event_info->is_cached_valid = XTRUE;
            event_info->is_extended_valid = XTRUE;
        }
        else
        {
            event_info->is_cached_valid = XFALSE;
            event_info->is_extended_valid = XFALSE;
        }
    }

#ifdef ENABLE_BDL_SUPPORT
    data_in_ex_info.data = crid_data_block;
    data_in_ex_info.length = EXTENDED_DATA_LENGTH;

    ex_info_status = ExtractExtendedInfo(sems_obj->event_ref, &data_in_ex_info);

    event_info->cached_info.service_type = XSERVICE_TYPE_DIGITAL_TV;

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
            event_info->cached_info.service_type = XSERVICE_TYPE_BDL;

            /* always assign 0 as there is no bdl_ce_position_in_te info available in BDL desc */
            event_info->cached_info.bdl_ce_position_in_te = 0;

            GetUshortFromTwoUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
                                                                            &temp_last_tx_time);

            event_info->cached_info.bdl_content_last_transmission_time = (XULONG)ConvertExpiryDateToXTime(temp_last_tx_time);

            bytes_processed += 2;

            GetUlongFromFourUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
                               extended_info[bytes_processed+2],extended_info[bytes_processed+3], &event_info->cached_info.bdl_content_size_msword);

            GetUlongFromFourUbytes(extended_info[bytes_processed+4],extended_info[bytes_processed+5],
                               extended_info[bytes_processed+6],extended_info[bytes_processed+7], &event_info->cached_info.bdl_content_size_lsword);

            bytes_processed +=8;
            bytes_processed +=1; /* skipping the byte for Asset type */

            GetUshortFromTwoUbytes(extended_info[bytes_processed],extended_info[bytes_processed+1],
                                                                &temp_exp_time);
            event_info->cached_info.bdl_asset_exp_time = ConvertExpiryDateToXTime(temp_exp_time);

            BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SEMS_GetEventInfo", "BDL Found EV:%d,SR:%d,TS:%d ce pos in te %d ltt %x ce size msw %u ce size lsw %u asset exp time %x",
                                                          sems_obj->event_ref.event_id,
                                                          sems_obj->event_ref.service_id,
                                                          sems_obj->event_ref.transport_stream_id,
                                                          event_info->cached_info.bdl_ce_position_in_te,
                                                          event_info->cached_info.bdl_content_last_transmission_time,
                                                          event_info->cached_info.bdl_content_size_msword,
                                                          event_info->cached_info.bdl_content_size_lsword,
                                                          event_info->cached_info.bdl_asset_exp_time));

        }
    }
#endif /* ENABLE_BDL_SUPPORT */

    event_info->extended_info.is_purchase_info_valid = XFALSE;

#ifdef CORE_SEMS_DBG
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "Event Propoerties for <%x, %x, %x, %x>", sems_obj->event_ref.event_id, sems_obj->event_ref.service_id, sems_obj->event_ref.transport_stream_id, sems_obj->event_ref.original_network_id));
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "<<<Event Name - # %s #>>>", event_info->cached_info.title));
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "<<<Event Synopsis - # %s #>>>", event_info->extended_info.event_description));
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "<<<Genre %x Content Flag %x Rating %x >>>", event_info->cached_info.genre, event_info->cached_info.content_flags, event_info->cached_info.rating));
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "<<<Service Name - # %s #>>>", event_info->extended_info.service_name));
#ifdef SERIES_LINK
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "<<<Series ID - %d>>>", event_info->cached_info.series_id));
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "<<<Series Exp Date - %d>>>", event_info->cached_info.series_exp_date));
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "<<<UCRID ID - %d>>>", event_info->cached_info.ucrid));
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "<<<UCRID Exp Date - %d>>>", event_info->cached_info.ucrid_exp_date));
#endif /* SERIES_LINK */

        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_GetEventInfo", "Reas %d", *change_reason));
    }
#endif /* CORE_SEMS_DBG */

}

/***********************************************************************************
 *
 *  Function Name : XMW_SEMS_GetChangedEventInfo
 *  Description   : Called in the loop from PSC
 *                  searches through the list to check  the events schedules for change
 *
 *  Parameters    : OUT:  mw_event_handle - handle of the event whose schedule has been changed
 *                      OUT:  event_info - pointer to event info of the event whose schedule
 *                        has been changed.
 *                  OUT:  change_reason - pointer to reason for change in event schedule.
 *  Changes       : pMw_event_handle, pEvent_info, pChange_reason.
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/
XSTATUS XMW_SEMS_GetChangedEventInfo (MW_SEMS_HANDLE *mw_event_handle,
                              XSEMS_EVENT_INFO *event_info,
                              XSEMS_CHANGE *change_reason)
{
    SEMS_MONITOR_OBJECT *sems_obj;
    XSTATUS     xstatus = XSTATUS_ERROR;
    SEMS_NODE   changed_obj_loc = SEMS_INVALID_NODE;
    SEMS_NODE   start_obj_loc;
    SEMS_NODE   temp_node;
    UBYTE   err;

    /* Obtain the semaphore */
    OSSemPend(sems_semaphore, 0, &err);

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_GetChangedEventInfo", "Entry"));

    if((NULL == mw_event_handle)||(NULL == event_info)||(NULL == change_reason))
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else
    {

        if(f_sems_num_events_mon > 0)
        {
            if(CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj) == OK)
            {
                if (f_sems_last_checked == SEMS_INVALID_NODE)
                {
                    /* No Last checked node. start from the begining */
                    start_obj_loc   = f_sems_head_node;
                }
                else
                {
                    start_obj_loc = f_sems_last_checked;
                }

                temp_node = start_obj_loc;

                while (1)
                {
                    if (sems_obj[temp_node].notify_change == TRUE)
                    {
                        /* Found the object which is changed. */
                        sems_obj[temp_node].notify_change = FALSE;

                        changed_obj_loc = temp_node;

                        if (sems_obj[temp_node].next_event == SEMS_INVALID_NODE)
                        {
                            /* End of the list reached. jump to the head node. */
                            f_sems_last_checked = f_sems_head_node;
                        }
                        else
                        {
                            f_sems_last_checked = sems_obj[temp_node].next_event;
                        }

                        break;
                    }

                    if (sems_obj[temp_node].next_event == SEMS_INVALID_NODE)
                    {
                        /* End of the list reached. jump to the head node. */
                        temp_node = f_sems_head_node;
                    }
                    else
                    {
                        temp_node = sems_obj[temp_node].next_event;
                    }

                    if (temp_node == start_obj_loc)
                    {
                        /* All the events Verified. None of the events changed! */
                        break;
                    }
                }

                if (changed_obj_loc != SEMS_INVALID_NODE)
                {
                    SEMSGetEventInfo(&sems_obj[changed_obj_loc], event_info, change_reason);
                    *mw_event_handle = (MW_SEMS_HANDLE)SEMS_NODE_TO_HANDLE(changed_obj_loc);
                    xstatus = XSTATUS_OK;
                }
                else
                {
                    *mw_event_handle = (MW_SEMS_HANDLE)MW_SEMS_HANDLE_INVALID;
                    xstatus = XSTATUS_OK;
                }

                CMIMemoryUnlock(f_sems_events_monitored);
            }
        }

    }

     /* Release the semaphore */
    OSSemPost(sems_semaphore);

#ifdef CORE_SEMS_DBG
    if (xstatus == XSTATUS_OK)
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_GetChangedEventInfo", "0x%X Reas %d", (XHANDLE)*mw_event_handle, *change_reason));
    }
    else
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_GetChangedEventInfo", "Error %d", xstatus));
    }
#endif /* CORE_SEMS_DBG */

    return (xstatus);
}


/* Added for CQ875812*/
/******************************************************************************
*
*  Function Name : SEMS_ProcessDisableEitService
*  Description   : Blindly Notifies to xtv,for all the events on disabled service
*
*  Parameters    : SERVICE_REF
*  Modifies      : none
*
*  Returns       : none
*
 ******************************************************************************/
void SEMS_ProcessDisableEitService(SERVICE_REF *service_reference)
{
    SEMS_MONITOR_OBJECT *sems_obj;
    SEMS_NODE       obj_loc;
    BOOLEAN         notify_psc = FALSE;
    UBYTE           err;

    /* Obtain the semaphore */
    OSSemPend(sems_semaphore, 0, &err);

    if (f_sems_num_events_mon != 0)
    {
        obj_loc = f_sems_head_node;

        if (CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj) == OK)
        {
            while (obj_loc != SEMS_INVALID_NODE)
            {
                if ((sems_obj[obj_loc].event_ref.service_id == service_reference->service_id) &&
                    (sems_obj[obj_loc].event_ref.transport_stream_id == service_reference->transport_stream_id) &&
                    (sems_obj[obj_loc].event_ref.original_network_id == service_reference->original_network_id))
                {
                    sems_obj[obj_loc].change = XSEMS_CHANGE_CANCELLED;
                    /* only allow this change to be reported to PSC if the event has not already started */
                    /* This is to prevent situations where an event has disappeared during recording */
                    /* due to updated EIT SC coinciding with the end of an event - confusing the PSC */
                    if (sems_obj[obj_loc].triggered == FALSE)
                    {
                        sems_obj[obj_loc].notify_change = TRUE;
                        notify_psc  = TRUE;
                    }
                }

                obj_loc = sems_obj[obj_loc].next_event;

            }

            if (notify_psc == TRUE)
            {
                f_sems_last_checked = f_sems_head_node;

                SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_ProcessDisableEitService", "X48_SEMS_Notify_Changed ()"));

                (void)X48_SEMS_Notify_Changed(); /* prompt PSC to start interrogate loop */
            }
            CMIMemoryUnlock(f_sems_events_monitored);
        }
    }
    /* Release the semaphore */
    OSSemPost(sems_semaphore);
}

/*********************************************************************
 * Function: XMW_SEMS_GetTotalMonitoredEvents
 *
 * Description: returns the number of events that are currently being
 *              monitored.
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_ERROR          otherwise
 *
 * Parameters:
 *   XUSHORT*           OUT  the number of events.
 *********************************************************************/
XSTATUS XMW_SEMS_GetTotalMonitoredEvents(XUSHORT *num)
{
    *num = (XUSHORT)f_sems_num_events_mon;
    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_GetTotalMonitoredEvents", "%d", *num));
    return XSTATUS_OK;
}

/****************************************************************************
 *  Function Name : XMW_SEMS_GetMaxTotalMonitoredEvents
 *  Description   : returns max number of events that can be monitored
 *
 *  Parameters    : OUT: max number events SEMs code supports (50)
 *
 *  Changes       :
 *
 *  Returns       : XSTATUS
 ******************************************************************************/
XSTATUS XMW_SEMS_GetMaxTotalMonitoredEvents(XUSHORT *max)
{
    *max = MAX_NUM_MONITORED_EVTS;
    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SEMS_GetMaxTotalMonitoredEvents", "%d", *max));
    return XSTATUS_OK;
}

/*******************************************************************************************************************
 *  Function Name : XMW_ GetDisappearedLocator
 *  Description   : Checks if there is any event that matches the start time and duration of the event in old_event_ref.
 *                   if yes Search will be made on the same service and if there is a match the new_event_ref
 *                    will contain the event_ref and the event id of the event that matched.
 *
 *  Parameters    : IN: old_event_ref -> event reference to be checked
 *                      event_details -> contains the Start time & duration of the disappeared event
 *                  OUT: new_event_ref -> event reference of the matched event.
 *
 *  Changes       :
 *
 *  Returns       : XSTATUS -> X_OK – if there is a match
 *                  XSTATUS_NOT_AVAILABLE -> if there is no match
 *                  XSTATUS_PARAM_ERROR -> if there is a problem with the old_event_ref
 ******************************************************************************************************************/
XSTATUS XMW_GetDisappearedLocator(XLOCATOR_EVENT old_event_ref,
                                XSEMS_WINDOW  event_details,
                                XLOCATOR_EVENT* new_event_ref)
{
    XSTATUS xstatus;

    xstatus = SEMSGetDisappearedLocator(old_event_ref, event_details, new_event_ref);

    return xstatus;
}

/****************************************************************************
 *  Function Name : SemsCheckForChange
 *  Description   : checks event in the SEMs list  against letest EIT
 *  Parameters    : IN: ptr to  SEMs list object
 *  Changes       : IN: ptr to payload SEMS_PL_SEARCH
 *  Returns       : None
 ******************************************************************************/

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
static void SEMSCheckForChange(SEMS_MONITOR_OBJECT *current_obj, SEMS_PL_SEARCH *sems_search_data)
#else
static void SEMSCheckForChange(SEMS_MONITOR_OBJECT *current_obj)
#endif /* (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */
{
    GENRE_SCH_GRID_EVENT event_info;
    NDS_TIME nds_time;
    UBYTE event_name[MAX_DVB_TITLE+1] = {0};   /*ULive01747323*/
    XSEMS_WINDOW new_sched;
    STATUS status;

    /* CQ867192: Initialise event_info stack variable */
    memset((void *)&event_info, 0, sizeof(GENRE_SCH_GRID_EVENT));

    /* Initialise event_name pointer */
    event_info.event_name = event_name;

    /* try to extract event info from the EIT table. We are in the DBM context
    so any returned value different than OK means that the event has dissapeared */

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SemsCheckForChange"," Caling for event info"));

    status = ProcessSchGetEventInfoByEventIdAndTime(&current_obj->event_ref,
                                                sems_search_data->start_time,
                                                sems_search_data->end_time,
                                                &event_info);

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SemsCheckForChange", "start_time = %u, end_time = %u, notify_deleted = %d",
                        sems_search_data->start_time,
                        sems_search_data->end_time,
                        sems_search_data->bnotify_deleted_events));

#else
    status = SEMSEnquireEventInfoFromSchedule(
                                    &current_obj->event_ref,
                                    &current_obj->nominal_sched,
                                    FALSE,
                                    &event_info
                                    );
#endif

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SemsCheckForChange", "Event <0x%X , 0x%X, 0x%X, 0x%X>",
                    current_obj->event_ref.original_network_id,
                    current_obj->event_ref.transport_stream_id,
                    current_obj->event_ref.service_id,
                    current_obj->event_ref.event_id));

    if (status == DB_REQUEST_SI_ON_DEMAND)
    {
        /* This is possible only in case of OOB support */
    /*Do Nothing*/
    }
    /*ULive00671472*/
    else if ((status != OK) && (current_obj->change != XSEMS_CHANGE_CANCELLED) && (status != EIT_DATA_NOT_ACCESSIBLE)
#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
         && (TRUE == sems_search_data->bnotify_deleted_events)
#endif /* (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT)) */
    )
    {
        /*ULive00778955*/
#ifndef SUPRESS_EVENT_DISAPPEAR_NOTIFICATION
        /* Event has dissapeared */
        current_obj->change = XSEMS_CHANGE_CANCELLED;

        /* only allow this change to be reported to PSC if the event has not already started */
        /* This is to prevent situations where an event has disappeared during recording */
        /* due to updated EIT SC coinciding with the end of an event - confusing the PSC */
        if (current_obj->triggered == FALSE)
        {
            current_obj->notify_change = TRUE;
        }

        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SemsCheckForChange", "XSEMS_CHANGE_CANCELLED <0x%X, 0x%X, 0x%X, 0x%X> notify_change = 0x%X",
                            current_obj->event_ref.event_id,
                            current_obj->event_ref.service_id,
                            current_obj->event_ref.transport_stream_id,
                            current_obj->event_ref.original_network_id,
                            current_obj->notify_change));
#endif

    }
    else if (status == OK)
    {
        /* Get new schedule information */
        nds_time.mjd = event_info.event_start_day; /* days from 1900 */
        nds_time.mutc = event_info.event_start_time; /* sec from 00:00 hours to event start */
        new_sched.start_time.time = ConvertNdsTimeToTimeStamp(&nds_time);/* sec since 1970 to event start */
        new_sched.duration = (LONG)(event_info.event_duration) * 1000;/* sec to ms */

#ifdef SERIES_LINK
        /* Copy the event name */
        DvbStrCpy(current_obj->event_name, event_info.event_name);
#endif
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SemsCheckForChange", "From Sched<<<Event Name - # %s #>>>", event_info.event_name));
        if (current_obj->change == XSEMS_CHANGE_CANCELLED) /* event had reappeared */
        {
        /*ULive00778955*/
#ifndef SUPRESS_EVENT_DISAPPEAR_NOTIFICATION
            current_obj->nominal_sched.start_time.time = new_sched.start_time.time;
            current_obj->nominal_sched.duration = new_sched.duration;
            current_obj->change = XSEMS_CHANGE_REAPPEARED;
            current_obj->notify_change = TRUE;

            SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SemsCheckForChange", "XSEMS_CHANGE_REAPPEARED <0x%X, 0x%X, 0x%X, 0x%X> notify_change = 0x%X",
                            current_obj->event_ref.event_id,
                            current_obj->event_ref.service_id,
                            current_obj->event_ref.transport_stream_id,
                            current_obj->event_ref.original_network_id,
                            current_obj->notify_change));
#endif
        }
        else if ((current_obj->nominal_sched.start_time.time != new_sched.start_time.time) ||
                 (current_obj->nominal_sched.duration        != new_sched.duration))
        {
            current_obj->nominal_sched.start_time.time = new_sched.start_time.time;
            current_obj->nominal_sched.duration = new_sched.duration;
            current_obj->change = XSEMS_CHANGE_MOVED;
            current_obj->notify_change = TRUE;

            SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SemsCheckForChange", "XSEMS_CHANGE_MOVED <0x%X, 0x%X, 0x%X, 0x%X> notify_change = 0x%X",
                                current_obj->event_ref.event_id,
                                current_obj->event_ref.service_id,
                                current_obj->event_ref.transport_stream_id,
                                current_obj->event_ref.original_network_id,
                                current_obj->notify_change));
        }
    }
}

/*******************************************************************************************************************
 *  Function Name : SEMSGetDisappearedLocator
 *  Description   : Checks if there is any event that matches the start time and duration of the event in old_event_ref.
 *                   if yes Search will be made on the same service and if there is a match the new_event_ref
 *                    will contain the event_ref and the event id of the event that matched
 *
 *  Parameters    : IN: old_event_ref -> event reference to be checked
 *                      event_details -> contains the Start time & duration of the disappeared event
 *                  OUT: new_event_ref -> event reference of the matched event.
 *
 *  Changes       :
 *
 *  Returns       : XSTATUS -> X_OK – if there is a match
 *                  XSTATUS_NOT_AVAILABLE -> if there is no match
 *                  XSTATUS_PARAM_ERROR -> if there is a problem with the old_event_ref
 ******************************************************************************************************************/
static XSTATUS SEMSGetDisappearedLocator(XLOCATOR_EVENT old_event_ref,
                                        XSEMS_WINDOW  event_details,
                                        XLOCATOR_EVENT* new_event_ref)
{
    DVB_EVENT_REF dvb_event_ref;
    XSTATUS xstatus = XSTATUS_NOT_AVAILABLE;
    GENRE_SCH_GRID_EVENT    schedule_info   = {0};
    SERVICE_REF service_reference;
    UBYTE       max_events = 1;
    NDS_TIME    given_time;
    ULONG  given_duration;
    STATUS status;

    /*CQ769954*/
    if ((new_event_ref != NULL) && ((old_event_ref.tag & 0xF0) == XLOCATOR_TYPE_EVENT_DVB_SI))
    {
        ConvertXLocatorToDVB(&old_event_ref, &dvb_event_ref);

        ConvertTimeStampToNdsTime(event_details.start_time.time, &given_time);
        given_duration      = (ULONG)(event_details.duration / MILLISECS_PER_SEC);

        schedule_info.event_id         = dvb_event_ref.event_id;
        schedule_info.event_start_day  = given_time.mjd;
        schedule_info.event_start_time = given_time.mutc;

        service_reference.service_id = dvb_event_ref.service_id;
        service_reference.transport_stream_id =  dvb_event_ref.transport_stream_id;
        service_reference.original_network_id =  dvb_event_ref.original_network_id;

        status = DVBSI_SchEventServiceGroup(
                        &service_reference,
                        PRESENT_EVENT_INCLUDED,
                        (UBYTE)0,
                        &schedule_info,
                        &max_events,
                        FALSE);

        if(status != OK)
        {
            max_events = 1;
            status = DVBSI_SchEventServiceGroup(
                                        &service_reference,
                                        PRESENT_EVENT_EXCLUDED,
                                        (UBYTE)0,
                                        &schedule_info,
                                        &max_events,
                                        FALSE);
        }

        if(status == OK)
        {
            /* This comparison is to ensure that the returned event start day,  time and duration matches with that of
            the start day, time and duration of the sent event, as the start day, time and duration sent in the
            schedule_info structure of the event will be updated with the matched event*/

            if((given_time.mjd == schedule_info.event_start_day)
                && (given_time.mutc == schedule_info.event_start_time)
                && (given_duration == schedule_info.event_duration))
            {
                SEMSConvertSemsObjtoXLocator(&dvb_event_ref, new_event_ref);
                /*CQ769954*/
                new_event_ref->tag = old_event_ref.tag;
                xstatus = XSTATUS_OK;
            }
        }
    }
    else
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }

    return xstatus;
}

/* CQ 782565 This function shall Search and notify PSC in dbman context, if DBMAN_SEMS_DECOUPLE is not enabled,
 *  if not enabled, the same will be done in CRS context */
/****************************************************************************
 *  Function Name : Notify_EIT_SC_Subtable_Complete
 *  Description   : Called from DBMAN when full EIT subtable has arrived
 *                  At this point check is done for changed or CANCELLED events.
 *                  When DBMAN_SEMS_DECOUPLE is enabled, the same task is done
 *                  in CRS context. DBMAN merely posts an event to CRS indicating
 *                  that the sub-table is complete.
 *  Parameters    : pointer to table extensions
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void Notify_EIT_SC_Subtable_Complete (TID_EXTENSIONS *eit_sc)
{
#if (!defined(ENABLE_MHSI_SUPPORT) && !defined(DBMAN_SEMS_DECOUPLE))

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Notify_EIT_SC_Subtable_Complete", "DBM Received DBM_EV_SEMS_NEW_EITSC_SUBTABLE for Service [%d, %d, %d]",
                    eit_sc->table_id_extension_1, eit_sc->table_id_extension_2,
                    eit_sc->table_id_extension_3));
    SEMS_Notify_EIT_SC_Subtable_Complete (eit_sc);

#elif defined(ENABLE_CRID_RESOLVER_SUPPORT)
    STATUS status = NOT_OK;

    status = OSQEasyPostDlyLoop(eit_sc,
                    sizeof(TID_EXTENSIONS),
                    CRS_EV_QUEUE,
                    DBM_TASK,
                    CRS_TASK,
                    CR_S_EV_SEMS_EITSC_COMPLETE,
                    1,
                    1);

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Notify_EIT_SC_Subtable_Complete", "Service [%d, %d, %d] Status[%d]",
                eit_sc->table_id_extension_1, eit_sc->table_id_extension_2,
                eit_sc->table_id_extension_3, status));
#endif
}


#ifndef ENABLE_MHSI_SUPPORT
void SEMS_Notify_EIT_SC_Subtable_Complete (TID_EXTENSIONS *eit_sc)
{
    SEMS_MONITOR_OBJECT *sems_obj;
    SEMS_NODE   obj_loc;
    BOOLEAN start_psc_loop = FALSE;
    UBYTE err;

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_Notify_EIT_SC_Subtable_Complete", " for Service [%d, %d, %d]",
        eit_sc->table_id_extension_1, eit_sc->table_id_extension_2,
            eit_sc->table_id_extension_3));
    /* Obtain the semaphore */
    OSSemPend(sems_semaphore, 0, &err);

    if (f_sems_num_events_mon > 0)
    {
        if (CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj) == OK)
        {
            obj_loc = f_sems_head_node;

            while (obj_loc != SEMS_INVALID_NODE) /* loop through the entire list */
            {
                if ((sems_obj[obj_loc].event_ref.service_id          == eit_sc->table_id_extension_1) &&
                    (sems_obj[obj_loc].event_ref.transport_stream_id == eit_sc->table_id_extension_2) &&
                    (sems_obj[obj_loc].event_ref.original_network_id == eit_sc->table_id_extension_3))
                {
                    SEMSCheckForChange(&sems_obj[obj_loc]);

                    if (sems_obj[obj_loc].notify_change)
                    {
                        start_psc_loop = TRUE;    /* at least one event has changed */
                    }
                }

                obj_loc = sems_obj[obj_loc].next_event;
            }

            if (start_psc_loop == TRUE)
            {
                f_sems_last_checked = f_sems_head_node; /* start check from the beginning of the list */
                SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_Notify_EIT_SC_Subtable_Complete", "X48_SEMS_Notify_Changed ()"));

                (void)X48_SEMS_Notify_Changed(); /* prompt PSC to start interrogate loop */
            }
            CMIMemoryUnlock(f_sems_events_monitored);
        }
    }

    /* Release the semaphore */
    OSSemPost(sems_semaphore);
}
#endif

#if (defined(ENABLE_MHSI_SUPPORT) && defined(ENABLE_CRID_RESOLVER_SUPPORT))
/*******************************************************************************
 *
 *  Function Name : SEMSSetSearchTimer
 *  Description   : Sets timer for the segment complete notification from MH.SI.
 *
 *  Parameters    :
 *  Modifies      :
 *
 *  Returns       : STATUS - OK if successful, NOT_OK otherwise
 *
 ******************************************************************************/
static void SEMSSetSearchTimer (void)
{
    USHORT  tries = 0;

    while ((OK != TimerSetTimerEx(&sems_timer_id, TIMER_DELAY_FOR_SEMS_COMPLETE_NOTIF,
                                CRS_EV_QUEUE, CRS_TASK,
                                CRS_TASK, CR_S_EV_SEMS_EITSC_TIMEOUT)) &&
           (MAX_ATTEMPTS_TO_SET_TIMER > tries))

    {
        /* Have a snooze */
        OSTimeDly(TIMER_RETRY_SLEEP_TIME);
         ++tries;
    }

    if (MAX_ATTEMPTS_TO_SET_TIMER == tries)
    {
        SEMS_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "SEMSSetSearchTimer", "Search Timer Set Failed!"));;
    }
}

/*******************************************************************************
 *
 *  Function Name : SEMSClearSearchTimer
 *  Description   : Clears the timer set for segment complete notification
 *  arrival from MH.SI
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
static void SEMSClearSearchTimer (void)
{
    STATUS timer_status;

    timer_status = TimerClearTimerEx(CRS_TASK, sems_timer_id);

    if (timer_status != OK)
    {
        SEMS_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "SEMSClearSearchTimer", "Clear Timer Failed with %u!", timer_status));;
    }

    sems_timer_id = INVALID_TIMER_ID;
}

/*******************************************************************************
 *
 *  Function Name : ProcessSchGetEventInfoByEventIdAndTime
 *  Description   : This function will return the event information for an
 *                : event referenced by a DVB_EVENT_REF within the time window
 *                   given.
 *                  Does not currently work OOB
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                  ULONG epoch_start_time,
 *                  ULONG epoch_end_time,
 *                : GENRE_SCH_GRID_EVENT *event_info
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessSchGetEventInfoByEventIdAndTime( DVB_EVENT_REF *dvb_event_ref,
            ULONG epoch_start_time,
            ULONG epoch_end_time,
            GENRE_SCH_GRID_EVENT *event_info)
{
    STATUS status = NOT_OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_BY_EVENT_ID_AND_TIME evt_id_time;
    MHSI_API_EVENT_OUTPUT output_event;
    MHSI_API_EVENT_INFO mhsi_event_info;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchGetEventInfoByEventIdAndTime", "Start"));

    if((dvb_event_ref) && (event_info))
    {
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME;
        input_criteria.criteria.evt_id_time = &evt_id_time;

        input_criteria.criteria.evt_id_time->window_start_time = epoch_start_time;
        input_criteria.criteria.evt_id_time->window_end_time = epoch_end_time;
        input_criteria.criteria.evt_id_time->event_id = dvb_event_ref->event_id;
        input_criteria.criteria.evt_id_time->service_ref.service_id = dvb_event_ref->service_id;
        input_criteria.criteria.evt_id_time->service_ref.ts_id = dvb_event_ref->transport_stream_id;
        input_criteria.criteria.evt_id_time->service_ref.network_id = dvb_event_ref->original_network_id;

        output_event.elem.event_info = &mhsi_event_info;

        mhsi_status = MHSI_API_GetEventInformation( &input_criteria, &output_event);

        if( (MHSI_API_STATUS_OK != mhsi_status) || (0 == output_event.num_of_results))
        {
            status = WARN_EVENT_NOT_AVAILABLE;
        }
        else
        {
            event_info->event_content = mhsi_event_info.user_nibbles;
            event_info->event_duration = mhsi_event_info.duration;
            event_info->event_genre = mhsi_event_info.content_nibbles;
            event_info->event_rating = mhsi_event_info.event_rating;
            event_info->event_start_day = (USHORT)MHSI_EPOCH_TO_MJD(mhsi_event_info.start_date_time);
            event_info->event_start_time = MHSI_EPOCH_TO_SEC(mhsi_event_info.start_date_time);
            event_info->event_id = mhsi_event_info.event_id;

            if(event_info->event_name != NULL)
            {
                (void)CopyDvbStringToBuffer(
                                        event_info->event_name,
                                        (UBYTE*)mhsi_event_info.event_name,
                                        mhsi_event_info.event_name_length,
                                        MAX_DVB_TITLE);
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchGetEventInfoByEventIdAndTime", "Name %s",
                                event_info->event_name));
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchGetEventInfoByEventIdAndTime", "Name ptr is NULL"));
            }

            status = OK;
        }
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchGetEventInfoByEventIdAndTime", "End"));

    return status;
}

/****************************************************************************
 *  Function Name : SEMS_Notify_MHSI_Schdule_Updated
 *  Description   : search for the monitored objects in slices 5 at a time
 *                  This is required as to unblock APP Task if we monitor
 *                  all events at one shot
 *  Parameters    : IN: ptr to  SEMS_PL_SEARCH
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void SEMS_Notify_MHSI_Schdule_Updated (SEMS_PL_SEARCH *sems_search_data)
{
    SEMS_MONITOR_OBJECT *sems_obj;
    USHORT obj_cnter = 0;
    SEMS_NODE   obj_loc;
    UBYTE err;
    BOOLEAN start_psc_loop = FALSE;

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_Notify_MHSI_Schdule_Updated",
                    "Mon Start %u End %u Notify %u",
                        sems_search_data->start_time,
                        sems_search_data->end_time,
                        sems_search_data->bnotify_deleted_events));

    OSSemPend(sems_semaphore, 0, &err);

    f_sems_suspended_node   = f_sems_head_node;
    obj_loc = f_sems_head_node;

    OSSemPost(sems_semaphore);

    while (obj_loc != SEMS_INVALID_NODE)
    {
        OSSemPend(sems_semaphore, 0, &err);

        obj_loc = f_sems_suspended_node;

        if(CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj) == OK)
        {
            obj_cnter = 0;

            /* If we monitor all events at one shot then APP_TASK will get blocked, To avoid the
               APP_TASK getting blocked, search for the monitored objects will be happened for 5 objects at a time */
            while((obj_loc != SEMS_INVALID_NODE) && (obj_cnter < MAXIMUM_SEM_OBJECTS_PER_CYCLE))
            {
                SEMSCheckForChange(&sems_obj[obj_loc], sems_search_data);

                if((start_psc_loop == FALSE) &&(sems_obj[obj_loc].notify_change))
                {
                    start_psc_loop = TRUE;
                    f_sems_last_checked = obj_loc;
                }

                ++obj_cnter;

                obj_loc = sems_obj[obj_loc].next_event;
            }

            f_sems_suspended_node   = obj_loc;

            CMIMemoryUnlock(f_sems_events_monitored);
        }
        else
        {
            obj_loc = SEMS_INVALID_NODE;
            f_sems_suspended_node = SEMS_INVALID_NODE;

            SEMS_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"SEMS_Notify_EIT_SC_Subtable_Complete", "Failed to Lock the Memory"));
        }
        OSSemPost(sems_semaphore);
    }

    if (start_psc_loop == TRUE)
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_Notify_EIT_SC_Subtable_Complete", "X48_SEMS_Notify_Changed ()"));
        (void)X48_SEMS_Notify_Changed(); /* prompt PSC to start interrogate loop */
    }
}

/*************************************************************************************************************
 *
 * Function Name : SEMS_CB_ScheduleListener
 *
 * Description: This function is registered as a listener to MHSI and is called whenever there is
 *              an update to any segment, group DB or if complete notification is received.
 *              This function currently only acts upon Event DB segment update, Group DB segment update/delete
 *              and when Complete notification is received.
 *
 *          1)  First Segment Update: When first event segment update is received the following is done:
 *              a) do the search and dont notify deleted events

 *          2)  Other Segment Update : When other event segment (other than first segment) update is
 *              received the following is done:
 *              a) do not search, set the timer for segment complete notification from MH.SI.
 *              b) wait till we receive either timeout or complete.
 *
 *          3)  Group DB Update: nothing to do.
 *
 *          4)  Complete notification:
 *              a) If timer set, serach and notify including deleted events
 *              b) If only first event segment updated, do the search again and notify including deleted events
 *
 *          5)  Group DB delete notification : nothing to do
 *
 * Arguments  : schedule_info_notification : type notification received (ref MHSI_API_SCHEDULE_INFO_NOTIFICATION)
 *              schedule_info              : information for the segment/notificaton of given
 *                                           type (ref MHSI_API_SCHEDULE_INFO)
 *
 * Returns    : none
 *
 *
 *************************************************************************************************************/
void SEMS_CB_ScheduleListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                MHSI_API_SCHEDULE_INFO*             schedule_info)
{
    NDS_TIME nds_time;
    ULONG curr_time;
    SEMS_PL_SEARCH sems_payload = {0};
    static BOOLEAN bfirst_segment_updated = FALSE; /* retains status of first segment update */

    if ((MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED == schedule_info_notification))
    {
        if((MHSI_API_SCHEDULE_INFO_TYPE_EVENT & schedule_info->schedule_info_type)
            && (MHSI_API_SCHEDULE_INFO_EVENT_TYPE_BASIC & schedule_info->schedule_info.evt_segment_info->event_type))
        {
            GetUtcNdsCurrentTime(&nds_time);
            curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

            if (monitor_end_time < schedule_info->schedule_info.evt_segment_info->epoch_end_date_time)
            {
                monitor_end_time = schedule_info->schedule_info.evt_segment_info->epoch_end_date_time;
            }

            /*If current time falls in the start and end time we got the First Segment! */
            if ( (curr_time >= schedule_info->schedule_info.evt_segment_info->epoch_start_date_time)
                && (curr_time <= schedule_info->schedule_info.evt_segment_info->epoch_end_date_time))
            {
                SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "first segment (segment_no=0) updated"));
                SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "search but don't notify eleted events"));

                bfirst_segment_updated = TRUE;
                sems_payload.start_time = schedule_info->schedule_info.evt_segment_info->epoch_start_date_time;
                sems_payload.end_time = schedule_info->schedule_info.evt_segment_info->epoch_end_date_time;
                sems_payload.bnotify_deleted_events = FALSE;

                (void)OSQEasyPostDlyLoop(&sems_payload, sizeof(SEMS_PL_SEARCH), CRS_EV_QUEUE, DBM_TASK,
                                                CRS_TASK, CR_S_EV_SEMS_EITSC_COMPLETE, 1, 1);

                SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "start_time = %u, end_time = %u",
                            sems_payload.start_time,
                            sems_payload.end_time));
            }
            else if (INVALID_TIMER_ID == sems_timer_id)
            {
                /* other segment than first received, so reset the flag and set the timer if not set*/
                bfirst_segment_updated = FALSE;

                SEMSSetSearchTimer();

                SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "other segment (segment_no>0)updated"));
            }
            else
            {
                /* few more segments updated and timer already set, nothing to do */
                SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "other segment (segment_no>0)updated"));
            }
        }
        else
        {
            /* other type updated, may be string db updated */
        }
    }
    else if ((MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == schedule_info_notification))
    {
        SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "complete notification received"));

        if (INVALID_TIMER_ID != sems_timer_id)
        {
            /* we have a valid timer set which means that there is/are segment(s) updated (segment number >=1).
             * we should search all the segments and we should also notify deleted events if any.
             */
            GetUtcNdsCurrentTime(&nds_time);
            curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

            SEMSClearSearchTimer();

            sems_payload.start_time = curr_time;
            sems_payload.end_time = monitor_end_time;
            sems_payload.bnotify_deleted_events = TRUE; /* need to notify deleted events */

            (void)OSQEasyPostDlyLoop(&sems_payload, sizeof(SEMS_PL_SEARCH), CRS_EV_QUEUE, DBM_TASK,
                                    CRS_TASK, CR_S_EV_SEMS_EITSC_COMPLETE, 1, 1);

            SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "Clear timer and trigger search"));
            SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "start_time = %u, end_time = %u",
                        sems_payload.start_time,
                        sems_payload.end_time));
        }
        else if (bfirst_segment_updated == TRUE)
        {
            /* only 1st event segment (FBS or segment_no=0) updated */
            /* we can also notify if there is any deleted events */
            bfirst_segment_updated = FALSE;

            GetUtcNdsCurrentTime(&nds_time);
            curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

            sems_payload.start_time = curr_time;
            sems_payload.end_time = monitor_end_time;
            sems_payload.bnotify_deleted_events = TRUE; /* we need to notify deleted events as well */

            (void)OSQEasyPostDlyLoop(&sems_payload, sizeof(SEMS_PL_SEARCH), CRS_EV_QUEUE, DBM_TASK,
                                    CRS_TASK, CR_S_EV_SEMS_EITSC_COMPLETE, 1, 1);

            SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "Only 1st segment updated, search and notify including deleted events"));
            SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SEMS_CB_ScheduleListener", "start_time = %u, end_time = %u",
                        sems_payload.start_time,
                        sems_payload.end_time));
        }
        else
        {
            /* neither first event segment updated nor other event segment updated */
            /* could be other db updated, for e.g. group db updated */
            /* nothing to be done for SEMS in this case */
        }
    }
    else
    {
        /* other DB update */
    }
}

/*******************************************************************************
 *
 *  Function Name : TriggerSemsOnTimerTimeout
 *  Description   : triggers the searching on timeout (segment complete
 *                   notification from  MH.SI is not received within the timeout period)
 *
 *  Parameters    :
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
void TriggerSemsOnTimerTimeout (void)
{
    SEMS_PL_SEARCH sems_payload = {0};
    NDS_TIME nds_time;
    ULONG curr_time;

    GetUtcNdsCurrentTime(&nds_time);
    curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

    sems_timer_id = INVALID_TIMER_ID;

    sems_payload.start_time = curr_time;
    sems_payload.end_time = monitor_end_time;
    sems_payload.bnotify_deleted_events = FALSE;

    SEMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TriggerSemsOnTimerTimeout", "don't notify deleted events, start_time = %u, end_time = %u",
                            sems_payload.start_time,
                            sems_payload.end_time));

    SEMS_Notify_MHSI_Schdule_Updated (&sems_payload);
}
#endif

#ifdef CORE_SEMS_DBG
void Print_SEMS(void)
{
    SEMS_MONITOR_OBJECT *sems_obj;
    USHORT  obj_loc;
    UBYTE   err;

    OSSemPend(sems_semaphore, 0, &err);

    if (CMIMemoryLock(f_sems_events_monitored, (void **)&sems_obj) == OK)
    {
        obj_loc = f_sems_head_node;

        while (obj_loc != SEMS_INVALID_NODE) /* loop through the entire list */
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Print_SEMS","Curr Obj Tag: %u",SEMS_NODE_TO_HANDLE(obj_loc)));
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Print_SEMS","Curr Obj Event: <0x%X, 0x%X, 0x%X, 0x%X>",
                        sems_obj[obj_loc].event_ref.original_network_id,
                        sems_obj[obj_loc].event_ref.transport_stream_id,
                        sems_obj[obj_loc].event_ref.service_id,
                        sems_obj[obj_loc].event_ref.event_id));
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Print_SEMS","Curr Obj Psc Tag: %u",sems_obj[obj_loc].psc_tag));

            obj_loc = sems_obj[obj_loc].next_event;
        }

        CMIMemoryUnlock(f_sems_events_monitored);
    }

    OSSemPost(sems_semaphore);

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Print_SEMS","Number of monitored events:%d",(XUSHORT)f_sems_num_events_mon));
}
#endif /* CORE_SEMS_DBG */
