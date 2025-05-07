/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compressed Dynamic EIT Storage
*  Task/Module Name    : DVBSI
*  File Name           : eitdata.c
*  Author              : Dave Willetts
*  Creation Date       : 29/10/2002
*
*  Description         : Functions that deal with EIT_DATA blocks, the chunks of memory
*                      : that store EIT_SC schedule data.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   blands  $$Date:   Sep 08 2004 13:50:34  $
*
******************************************************************************/

/* General includes */
#include <stdlib.h>
#include <string.h>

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
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "database.h"
#include "cmi_cmm.h"
#include "eitscan.h"
#include "eitsc.h"
#include "huffman.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "eitdata.h"
#include "eitsc_st.h"
#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "svc_db.h"
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
#include "eitsc_tb.h"

/*
* how many hours (in seconds) to reduce synopsis / events by
* per call to ReduceSynopsisDepthTo() or ShrinkSubtableEvents()
*/
#define SYNOPSIS_DECREMENT_HOURS   (3UL * 60UL * 60UL)
#define EVENT_SHRINK_HOURS         (3UL * 60UL * 60UL)

/* imported function prototypes */
extern STATUS CMIMemoryShrink(MEMORY_TAG *tag_in, USHORT shrink_amount);
extern STATUS ManageNVODEventList(USHORT us_command,
                                  const NVOD_REF_EVENT_INFO *p_ref_service,
                                  EIT_NVOD_REF_EVENT *ref_event);

/* filescope function types */
static void ReduceSynopsisDepthTo(TABLE *table, USHORT cutoff_day, USHORT cutoff_time);
static void ReduceSubtableSynopsisTo(EIT_NORM_DATA_HEADER *data, UBYTE cutoff_day, USHORT cutoff_time);
static void ShrinkSubtableEvents(SUB_TABLE_EIT_SC *subtable, UBYTE cutoff_day, USHORT cutoff_time);
static void RemoveLaterSynopsisDays(EIT_NORM_DATA_HEADER *data_header, USHORT cutoff_day);


/****************************************************************************
 *
 *  Function Name : ReduceSynopsisDepthTo()
 *  Description   : Called when we want to free up some CMM memory.
 *                : Walks through the SUB_TABLE_EIT_SC structures deleting synopsis for events
 *                : after the cutoff given to us.
 *
 *  Parameters    : table - pointer to the TABLE_EIT_SC structure to do the subtable walk with.
 *                : cutoff_day, cutoff_time - start day and time of event after
 *                                            which no synopsis should be stored
 *
 *  Modifies      :
 *  Returns       :
 *
 ******************************************************************************/
static void ReduceSynopsisDepthTo(TABLE *table, USHORT cutoff_day, USHORT cutoff_time)
{
    SUB_TABLE_EIT_SC* eit_sub_table;
    EIT_NORM_DATA_HEADER *data_header;
    EIT_SCHED_DAYS days;
    BOOLEAN still_trying = TRUE;
    USHORT actual_cutoff_date;
    USHORT subtable_cutoff_day_offset;

    /* table should already be locked */
    days = ((TABLE_EIT_SC*)table)->max_4_days;
    while(still_trying)
    {
        if(days == DAYS_0_3)
        {
            still_trying = FALSE;
        }
        eit_sub_table = (SUB_TABLE_EIT_SC*)((TABLE_EIT_SC*)table)->sub_table[days];
        while (eit_sub_table != NULL)
        {
            if ((eit_sub_table->norm_start_date != 0) &&
                (eit_sub_table->comp_status != EIT_COMPRESS_RUNNING))
            {
                actual_cutoff_date = (eit_sub_table->norm_start_date -
                                     (USHORT)(eit_sub_table->days * (EIT_SCHED_DAYS)NUM_OF_DAYS)) +
                                     cutoff_day;

                subtable_cutoff_day_offset = (*eit_sub_table->class->GetDaySegmentOffset)((SUB_TABLE*)eit_sub_table,
                                                                                           actual_cutoff_date, NORM_EITSC_DATA);

                if (subtable_cutoff_day_offset != DATE_NOT_IN_SUB_TABLE)
                {
                    if (EitDataLock((SUB_TABLE*)eit_sub_table, (void**)&data_header) == OK)
                    {
                        /* Only reduce synopsis if we have non-NVOD events */
                        if(!(data_header->events_stored & EIT_DATA_FLAG_NVOD))
                        {
                            ReduceSubtableSynopsisTo(data_header,
                                                     (UBYTE)subtable_cutoff_day_offset,
                                                     cutoff_time);
                        }
                        /* unlock data! */
                        EitDataUnlock((SUB_TABLE*)eit_sub_table);
                    }
                }
            }
            eit_sub_table = (SUB_TABLE_EIT_SC*)(*eit_sub_table->class->GetNextSubTable)((SUB_TABLE*)eit_sub_table);
        }
        days--;
    }
}

/*******************************************************************************
 *
 *  Function Name : ReduceSubtableSynopsisTo
 *  Description   :
 *
 *     uses reallocation - so need free memory to copy reduced chunk across -
 *     else we just drop all synopsis in the chunk
 *     may be updated to use CMM resize instead
 *
 *  Parameters    : data - pointer to head of events memory block
 *                : cutoff_day, cutoff_time - start day and time of event after
 *                                             which no synopsis should be stored
 *  Changes       : subtable data and synopsis block
 *  Returns       :
 *
 ******************************************************************************/

static void ReduceSubtableSynopsisTo(EIT_NORM_DATA_HEADER *data, UBYTE cutoff_day, USHORT cutoff_time)
{
    EIT_SYNOPSIS_HEADER *synopsis_header, *new_synopsis_data;
    EIT_EVT_NORM *events_start;
    MEMORY_TAG new_synopsis_tag;
    USHORT current_offset, next_valid_day_offset, next_day_event_offset;
    USHORT new_synopsis_size;
    STATUS status = NOT_OK;
    UBYTE triedToReduceSynopsis = 0;
    UBYTE cutoff_found = 0;
    UBYTE release_chunk = 0;

    events_start = (EIT_EVT_NORM*)&data[1];
    current_offset = data->day_first_event[cutoff_day];

    /* if there are some events stored for that day */
    if (current_offset != EIT_DATA_INVALID)
    {
        next_valid_day_offset = cutoff_day;
        next_day_event_offset = EIT_DATA_INVALID;

        /* get next valid day offset */
        while (next_valid_day_offset < 3)
        {
            next_valid_day_offset++;
            if (data->day_first_event[next_valid_day_offset] != EIT_DATA_INVALID)
            {
                next_day_event_offset = data->day_first_event[next_valid_day_offset];
                break;
            }
        }

        /* find events that are after the cutoff point */
        while((current_offset < next_day_event_offset) &&
               (current_offset < data->events_stored))
        {
            if ((events_start[current_offset].start_time >= cutoff_time) &&
                 (cutoff_found == 0))
            {
            /* get next valid synopsis offset after cut off, the current one
               could be invalid with valid ones following */
                while((current_offset < next_day_event_offset) &&
                       (current_offset < data->events_stored))
                {
                    if(events_start[current_offset].synopsis != EIT_DATA_INVALID)
                    {
                        cutoff_found = 1;
                        break;
                    }
                    current_offset++;
                }
            }

            if(cutoff_found == 1)
            {
                /* only need to reduce synopsis once, when we reach the cutoff point
                   as all following synopsis for that day is removed once the cutoff
                   point is found also follwowing day should have been removed already
                   as we always work backwards from eit_table->synopsis_cutoff */
                if (triedToReduceSynopsis != 1)
                {
                    triedToReduceSynopsis = 1;
                    /* copy the synopsis we want to keep to a new memory block */
                    if (CMIMemoryLock(data->day_synopsis[cutoff_day], (void**)&synopsis_header) == OK)
                    {
                        new_synopsis_size = (events_start[current_offset].synopsis & ~EIT_STRING_COMPRESSED);
                        /* if bigger than 1st possible synopsis offset */
                        if (new_synopsis_size > EIT_SYNOPSIS_HEADER_SIZE)
                        {
                            /* not worried about EIT_current_allowed_mem_usage here as we
                               are doing this because we have reached it already! */
                            if (CMIMemoryRequest(&new_synopsis_tag, NO_DISCARD, new_synopsis_size) == OK)
                            {
                                if (CMIMemoryLock(new_synopsis_tag, (void**)&new_synopsis_data) == OK)
                                {
                                    memcpy(new_synopsis_data, synopsis_header, new_synopsis_size);
                                    new_synopsis_data->chunk_size = new_synopsis_size;
                                    EitDecMemUsage((ULONG)synopsis_header->chunk_size -
                                                   new_synopsis_data->chunk_size);

                                    (void)CMIMemoryRelease(&(data->day_synopsis[cutoff_day]));
                                    data->day_synopsis[cutoff_day] = new_synopsis_tag;
                                    (void)CMIMemoryUnlock(data->day_synopsis[cutoff_day]);
                                    status = OK;
                                }
                                else
                                {
                                    /* this should not happen!Only just requested
                                       it with NO_DISCARD */
                                    CMIMemoryRelease(&new_synopsis_tag);
                                }
                            }
                            else /* else STB out of CMM memory!So delete whole chunk */
                            {
                                release_chunk = 1;
                            }
                        }
                        else /* chunk size is zero so no need to re-size, just release */
                        {
                            release_chunk = 1;
                        }
                    }

                    if (release_chunk == 1)
                    {
                        EitDecMemUsage(((ULONG)synopsis_header->chunk_size + EIT_CMM_PER_CHUNK_OVERHEAD));

                        (void)CMIMemoryRelease(&data->day_synopsis[cutoff_day]);

                        data->day_synopsis[cutoff_day] = NULL;
                        /* reset offset to start of day so we invalidate all offsets if
                           we delete chunk when cut off is in the middle */
                        current_offset = data->day_first_event[cutoff_day];
                        status = OK;
                    }
                }

                /* reset event synopsis offset to invalid. still in loop so does this
                   for each offset untill end of this day */
                if (status == OK)
                {
                    events_start[current_offset].synopsis = EIT_DATA_INVALID;
                }
            }
            current_offset++;
        }
    }
    /*

    */
    if (cutoff_day < 3)
    {
        RemoveLaterSynopsisDays(data, cutoff_day);
    }
}

/****************************************************************************
 *
 *  Function Name : RemoveLaterSynopsisDays
 *  Description   : This function drops synopsis day blocks that exist after
 *                  the current cut-off day.
 *                  We may have missed some synopsis in later days because this
 *                  subtable was being compressed during previous synopsis deletion
 *
 *  Parameters In  : data_header - pointer to header of events data block
 *                   cutoff_day - current synopsis cut-off day
 *
 *  Modifies      : data_header->day_synopsis[]
 *  Returns       :
 *
 ******************************************************************************/
static void RemoveLaterSynopsisDays(EIT_NORM_DATA_HEADER *data_header, USHORT cutoff_day)
{
    EIT_SYNOPSIS_HEADER *synopsis_header;
    EIT_EVT_NORM *events_start;
    USHORT next_valid_day_offset = cutoff_day;
    USHORT current_offset = EIT_DATA_INVALID;

    events_start = (EIT_EVT_NORM*)&data_header[1];

    /* get next valid day event offset */
    while (next_valid_day_offset < 3)
    {
        next_valid_day_offset++;
        if (data_header->day_first_event[next_valid_day_offset] != EIT_DATA_INVALID)
        {
            current_offset = data_header->day_first_event[next_valid_day_offset];
            break;
        }
    }

    while (current_offset < data_header->events_stored)
    {
        if (events_start[current_offset].synopsis != EIT_DATA_INVALID)
        {
            /* invalidate synopsis offset */
            events_start[current_offset].synopsis = EIT_DATA_INVALID;
            /*
             * determine the day offset from the event offset,
             * work backwards throught the array
             */
            for (cutoff_day = 4; cutoff_day != 0; cutoff_day--)
            {
                if (current_offset >= data_header->day_first_event[cutoff_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    cutoff_day--;
                    break;
                }
            }

            if (data_header->day_synopsis[cutoff_day] != NULL)
            {
                /* delete synopsis day chunk */
                if (CMIMemoryLock(data_header->day_synopsis[cutoff_day], (void**)&synopsis_header) == OK)
                {
                    EitDecMemUsage(((ULONG)synopsis_header->chunk_size + EIT_CMM_PER_CHUNK_OVERHEAD));
                    (void)CMIMemoryRelease(&data_header->day_synopsis[cutoff_day]);
                    data_header->day_synopsis[cutoff_day] = NULL;
                }
            }
        }

        current_offset++;
    }
}

/****************************************************************************
 *
 *  Function Name : TryToLoseSomeSynopsis
 *  Description   : Called when we start adding events to a new version of an
 *                : SUB_TABLE_EIT_SC.  Attempts to allocate and initialise a chunk of
 *                : memory for the intermediate chunk.
 *                : Table already locked?
 *
 *  Parameters In  : table - the EIT_SC table
 *
 *
 *  Modifies      :
 *  Returns       : TRUE      - When there was synopsis to remove and we removed some
 *                              or we just decremented the synopsis cut off because
 *                              there was no synopsis to remove.
 *                : FALSE     - When synopsis_cutoff is zero
 *
 ******************************************************************************/
BOOLEAN TryToLoseSomeSynopsis(TABLE *table)
{
    BOOLEAN retval = FALSE;
    ULONG cutoff = ((TABLE_EIT_SC*)table)->synopsis_cutoff;
    USHORT cutoff_time;
    USHORT cutoff_day;

    if (((TABLE_EIT_SC*)table)->synopsis_cutoff > 0)
    {
        if (((TABLE_EIT_SC*)table)->synopsis_cutoff >= SYNOPSIS_DECREMENT_HOURS)
        {
            cutoff -= SYNOPSIS_DECREMENT_HOURS;
            cutoff_day = (cutoff  / SECONDS_IN_DAY);
            cutoff_time = (USHORT)((cutoff - ((ULONG)cutoff_day * SECONDS_IN_DAY)) /
                           DIS_START_TIME_OFFSET);

            (void)ReduceSynopsisDepthTo(table, cutoff_day, cutoff_time);
            retval = TRUE;

            ((TABLE_EIT_SC*)table)->synopsis_cutoff = cutoff;
        }
    }
    else /* double check we are have 0 synopsis - may have missed some during compression */
    {
        ReduceSynopsisDepthTo(table, 0, 0);
    }

    return (retval);
}


#ifdef ENABLE_NVOD_SUPPORT
/****************************************************************************
 *
 *  Function Name : UnlinkNvodRefEvent
 *  Description   : Unlinks the nvod event from the ref list in mangnvod.c
 *
 *  Parameters    : SUB_TABLE *subtable - pointer to EIT NVOD subtable
 *                  EIT_EVT_NVOD *event - pointer to EIT NVOD event to unlink
 *
 *  Modifies      : NVOD ref events list links
 *  Returns       :
 *
 ******************************************************************************/
void UnlinkNvodRefEvent(SUB_TABLE *subtable, EIT_EVT_NVOD *event)
{
    NVOD_REF_EVENT_INFO ref_event_info;
    EIT_NVOD_REF_EVENT current_ref_event_pointer, next_ref_event_pointer;
    EIT_EVT_NVOD *current_ref_event = NULL;
    EIT_EVT_NVOD *next_ref_event;
    EIT_NVOD_DATA_HEADER *current_event_data_header = NULL; /* used to satisfy GetNvodEvent() */
    STATUS status;

    ref_event_info.service_id = event->ref_service_id;
    ref_event_info.original_network_id = subtable->table_id_extension_3;
    ref_event_info.event_id = event->ref_event_id;

    /* find head of ref list for this reference event */
    status = ManageNVODEventList(NVODEV_MGR_FIND_REF_SVC, &ref_event_info, &current_ref_event_pointer);
    if (status == OK)
    {
        status = GetNvodEvent(current_ref_event_pointer,
                              &current_ref_event,
                              &current_event_data_header);
    }

    if( (OK == status) && (NULL != current_ref_event) && (NULL != current_event_data_header) )
    {
        /*if the event is at the start of the list - update ref list */
        if((event->event_id == current_ref_event->event_id) &&
            (subtable->table_id_extension_1 == current_event_data_header->service_id))
        {
            if (current_ref_event->next_tss_evt_data_tag == NULL)
            {
                ManageNVODEventList(NVODEV_MGR_DELETE_REF_SVC, &ref_event_info, NULL);
            }
            else
            {
                /*get next ref event pointer from current ref event */
                next_ref_event_pointer.data_tag = current_ref_event->next_tss_evt_data_tag;
                next_ref_event_pointer.event_offset = current_ref_event->next_tss_evt_num;

                ManageNVODEventList(NVODEV_MGR_UPDATE_SLOT, &ref_event_info, &next_ref_event_pointer);
            }
            event->next_tss_evt_data_tag = NULL;
            event->next_tss_evt_num = EIT_DATA_INVALID;
            CMIMemoryUnlock(current_ref_event_pointer.data_tag);
        }
        else /*run though the list searching for the event - working one ahead */
        {
            next_ref_event_pointer.data_tag = current_ref_event->next_tss_evt_data_tag;
            next_ref_event_pointer.event_offset = current_ref_event->next_tss_evt_num;

            /*current_ref_event already pointing to start of ref list
             while we haven't reached the end of the list */
            while((next_ref_event_pointer.data_tag != NULL) && (status == OK))
            {
                /* current_event_data_header not used! */
                status = GetNvodEvent(next_ref_event_pointer, &next_ref_event,
                                       &current_event_data_header);

                if (status == OK)
                {
                    /* if the next event is the one we want then link the current event to it
                    thus, unlinking the event passed into this function
                    the event will be removed from memory by a separate function
                    or when subtable->data is updated */
                    if ((event->event_id == next_ref_event->event_id) &&
                            (subtable->table_id_extension_1 == current_event_data_header->service_id))
                    {
                        current_ref_event->next_tss_evt_data_tag = event->next_tss_evt_data_tag;
                        current_ref_event->next_tss_evt_num = event->next_tss_evt_num;
                        event->next_tss_evt_data_tag = NULL;
                        event->next_tss_evt_num = EIT_DATA_INVALID;
                        CMIMemoryUnlock(next_ref_event_pointer.data_tag);
                        /* current is unlocked when loop exits anyway */
                        break;
                    }

                    /*increment pointers and unlock the data! */
                    CMIMemoryUnlock(current_ref_event_pointer.data_tag);
                    current_ref_event_pointer.data_tag = next_ref_event_pointer.data_tag;
                    current_ref_event_pointer.event_offset = next_ref_event_pointer.event_offset;
                    current_ref_event = next_ref_event;

                    next_ref_event_pointer.data_tag = next_ref_event->next_tss_evt_data_tag;
                    next_ref_event_pointer.event_offset = next_ref_event->next_tss_evt_num;
                    /* next_ref_event is locked at top of loop */
                }
            }
            if (current_ref_event_pointer.data_tag != NULL)
            {
                CMIMemoryUnlock(current_ref_event_pointer.data_tag);
            }
        }
    }
}

/****************************************************************************
 *
 *  Function Name : AddNvodRefEvent
 *  Description   : Links in the nvod event to the ref list in mangnvod.c
 *
 *  Parameters    : SUB_TABLE *subtable - pointer to EIT NVOD subtable
 *                  EIT_EVT_NVOD *event - pointer to NVOD event to link in
 *                  USHORT event_offset - the NVOD events offset in the events data block
 *                  EIT_NVOD_DATA_HEADER *header_to - pointer to NVOD events block that
 *                                                    the event is being copied to
 *                  USHORT start_day - start day offset of event 0 - 3
 *                  MEMORY_TAG this_data_tag - memory tag of NVOD events block that
 *                                             the event is being copied to
 *
 *  Modifies      : NVOD ref events list links
 *  Returns       :
 *
 ******************************************************************************/
void AddNvodRefEvent(SUB_TABLE *subtable,
                     EIT_EVT_NVOD *event,
                     USHORT event_offset,
                     EIT_NVOD_DATA_HEADER *header_to,
                     USHORT start_day,
                     MEMORY_TAG this_data_tag)
{
    EIT_EVT_NVOD *current_nvod_event, *next_nvod_event;
    EIT_NVOD_DATA_HEADER *eit_data_header;
    EIT_NVOD_REF_EVENT p_this_ref_event;
    EIT_NVOD_REF_EVENT p_current_ref_event = {NULL, EIT_DATA_INVALID};
    EIT_NVOD_REF_EVENT p_next_ref_event = {NULL, EIT_DATA_INVALID};
    NVOD_REF_EVENT_INFO event_nvod_ref_info;
    USHORT nvod_event_start_day; /* 0-3 */
    STATUS status;
    USHORT event_mjd_start_day = start_day + ((SUB_TABLE_EIT_SC*)subtable)->norm_start_date;
    USHORT event_time = event->start_time;

    p_this_ref_event.data_tag = this_data_tag;
    p_this_ref_event.event_offset = event_offset;

    event_nvod_ref_info.event_id = event->ref_event_id;
    event_nvod_ref_info.service_id = event->ref_service_id;
    event_nvod_ref_info.original_network_id = subtable->table_id_extension_3;

    /* Locate the reference service, if present, in the NVOD event list. Returns a pointer to
     the 1st event in the ref event chain - which could be zero (no events).*/
    status = ManageNVODEventList (NVODEV_MGR_FIND_REF_SVC, &event_nvod_ref_info, &p_current_ref_event);

    if (status == NVODEV_ERR_SVC_NOT_FOUND) /* The service is not listed. Add an entry for it.*/
    {
        /* Add a new reference service to the NVOD event list. Make this event the first one.*/
        status = ManageNVODEventList (NVODEV_MGR_ADD_REF_SVC, &event_nvod_ref_info, &p_this_ref_event);
        /* We've linked in the new event. The forward pointers have been defaulted to NULL
         therefore, that's all to be done for this event.*/
    }
    else /* there are existing reference events for this ref_event_info */
    {
        if (status == OK) /* only continue if no error */
        {
            /* get (lock) the first event in the nvod reference list
               so we can use the event start day / time below */
            if (p_current_ref_event.data_tag != this_data_tag)
            {
                status = GetNvodEvent(p_current_ref_event, &current_nvod_event, &eit_data_header);
            }
            else /* can't use subtable->data as it is either out-of-date (refers to old data) or NULL
                    so must use header_to that will become subtable->data after we have finished adding events */
            {
                current_nvod_event = (EIT_EVT_NVOD *)(&header_to[1]) + p_current_ref_event.event_offset;
                status = OK;
            }

            /* If we locked the event / subtable data */
            if (status == OK)
            {
                if (p_current_ref_event.data_tag != this_data_tag)
                {
                    GetNvodEventStartDay(eit_data_header, p_current_ref_event, &nvod_event_start_day);
                    nvod_event_start_day += eit_data_header->start_date;
                }
                else
                {
                    GetNvodEventStartDay(header_to, p_current_ref_event, &nvod_event_start_day);
                    nvod_event_start_day += header_to->start_date;
                }

                /* test to see if the new event is earlier than the first event in the list. */
                if ((event_mjd_start_day < nvod_event_start_day) ||
                   ((event_mjd_start_day == nvod_event_start_day) &&
                    (event_time <= current_nvod_event->start_time)))
                {
                    /*update event pointer*/
                    event->next_tss_evt_data_tag = p_current_ref_event.data_tag;
                    event->next_tss_evt_num = p_current_ref_event.event_offset;
                    /* Link the NVOD event list root to the new event. Note ref_service is const */
                    (void)ManageNVODEventList(NVODEV_MGR_UPDATE_SLOT, &event_nvod_ref_info,
                                                &p_this_ref_event);
                    if (p_current_ref_event.data_tag != this_data_tag)
                    {
                        CMIMemoryUnlock(p_current_ref_event.data_tag);
                    }
                }
                else /* have to search the linked list for the event later in time than this one*/
                {
                    /* get pointer to next event from the list head in mangnvod.c array
                     current_nvod_event already = head of list, from preceding code */
                    p_next_ref_event.data_tag = current_nvod_event->next_tss_evt_data_tag;
                    p_next_ref_event.event_offset = current_nvod_event->next_tss_evt_num;

                    /* Run through the list 'looking' at the next event after the current.
                    This loop does not execute if there is only one event, which is dealt with above */
                    while ((p_next_ref_event.data_tag != NULL) && (status == OK))
                    {
                        /* get (lock) the next nvod event */
                        if (p_next_ref_event.data_tag != this_data_tag)
                        {
                            status = GetNvodEvent(p_next_ref_event, &next_nvod_event, &eit_data_header);
                        }
                        else /*can't use subtable->data as it is either out-of-date (refers to old data) or NULL */
                        {
                            next_nvod_event = ((EIT_EVT_NVOD *)(&header_to[1])) + p_next_ref_event.event_offset;
                            status = OK;
                        }

                        if (status == OK)
                        {
                            if (p_next_ref_event.data_tag != this_data_tag)
                            {
                                GetNvodEventStartDay(eit_data_header, p_next_ref_event, &nvod_event_start_day);
                                nvod_event_start_day += eit_data_header->start_date;
                            }
                            else
                            {
                                GetNvodEventStartDay(header_to, p_next_ref_event, &nvod_event_start_day);
                                nvod_event_start_day += header_to->start_date;
                            }

                            /* test to see if new event is earlier than the next in list */
                            if ((event_mjd_start_day < nvod_event_start_day) ||
                               ((event_mjd_start_day == nvod_event_start_day) &&
                                (event_time <= next_nvod_event->start_time)))
                            {
                                if (p_next_ref_event.data_tag != this_data_tag)
                                {
                                    CMIMemoryUnlock(p_next_ref_event.data_tag);
                                    /* current event unlocked on loop exit */
                                }
                                break; /* next event is earlier so break out of loop */
                            }
                            /* increment next and current nvod ref event pointer*/
                            if (p_current_ref_event.data_tag != this_data_tag)
                            {
                                CMIMemoryUnlock(p_current_ref_event.data_tag);
                            }
                            p_current_ref_event.data_tag = p_next_ref_event.data_tag;
                            p_current_ref_event.event_offset = p_next_ref_event.event_offset;
                            current_nvod_event = next_nvod_event;

                            p_next_ref_event.data_tag = next_nvod_event->next_tss_evt_data_tag;
                            p_next_ref_event.event_offset = next_nvod_event->next_tss_evt_num;
                        }
                    }
                    if (status == OK)
                    {
                        if ((p_current_ref_event.data_tag != this_data_tag) &&
                             (p_current_ref_event.data_tag != NULL))
                        {
                            CMIMemoryUnlock(p_current_ref_event.data_tag);
                        }
                         /*
                         * We can get here via two routes. Either a next event was found that was
                         * later than the new event or the new event is later than all existing events
                         * p_next_ref_event.data_tag will be NULL if its the end of the list
                         */
                        event->next_tss_evt_data_tag = p_next_ref_event.data_tag;
                        event->next_tss_evt_num = p_next_ref_event.event_offset;
                        current_nvod_event->next_tss_evt_data_tag = this_data_tag;
                        current_nvod_event->next_tss_evt_num = event_offset;
                    }
                }
             }
         }/* else, had trouble with ManageNVODEventList*/
     }
}

/****************************************************************************
 *
 *  Function Name : GetNvodEvent
 *  Description   : Locks the memory tag for the events memory block and
 *                : returns the block header + the event specified by the
 *                : offset from the nvod event ref
 *
 *  Parameters    : EIT_NVOD_REF_EVENT ref_event - NVOD reference event 'pointer' structure
 *          Out   : EIT_EVT_NVOD **event - pointer to actual NVOD event
 *                  EIT_NVOD_DATA_HEADER **eit_data_header - pointer to header of NVOD events block
 *
 *  Modifies      : **event, **eit_data_header
 *  Returns       : OK if successful else ERROR
 *
 ******************************************************************************/
STATUS GetNvodEvent(EIT_NVOD_REF_EVENT ref_event,
                    EIT_EVT_NVOD **event,
                    EIT_NVOD_DATA_HEADER **eit_data_header)
{
    STATUS status = ERROR;
    if (ref_event.data_tag != NULL)
    {
        /* get event from ref_event */
        if (CMIMemoryLock(ref_event.data_tag, (void**)eit_data_header) == OK)
        {
            *event = ((EIT_EVT_NVOD*)(&(*eit_data_header)[1]))+ ref_event.event_offset;
            status = OK;
        }
    }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : GetNvodEventStartDay
 *  Description   : returns the day offset (0 -3) for the ref event using
 *                : the header from the memory block that contains the event
 *
 *  Parameters    : EIT_NVOD_DATA_HEADER *eit_data_header - pointer to header of NVOD events block
 *                  EIT_NVOD_REF_EVENT ref_event - NVOD reference event 'pointer' structure
 *            Out : USHORT *start_day - start day offset of event, 0 - 3
 *
 *  Modifies      : *start_day
 *  Returns       :
 *
 ******************************************************************************/
void GetNvodEventStartDay(EIT_NVOD_DATA_HEADER *eit_data_header,
                          EIT_NVOD_REF_EVENT ref_event,
                          USHORT *start_day)
{
    SHORT i;

    for (i = 3 ; i >= 0 ; i--)
    {
        *start_day = i;
        /* can do this because ref_event.event_offset will always be < EIT_DATA_INVALID */
        /* EIT_DATA_INVALID = value of day_first_event[i] if there are no events for that day */
        if (ref_event.event_offset >= eit_data_header->day_first_event[i])
        {
            break;
        }
    }
}
#endif /* ENABLE_NVOD_SUPPORT */


/****************************************************************************
 *
 *  Function Name : EitDataLock
 *  Description   : Locks and dereferences the chunk of memory pointed to by subtable->data
 *
 *
 *  Parameters    : subtable - The schedule sub table we are interested in
 *                : header - The address where the pointer to the EIT_DATA chunk
 *                           should be returned
 *
 *  Modifies      : header
 *  Returns       : OK        If successful
 *                  NOT_OK    If the subtable->data tag is invalid
 *
 ******************************************************************************/
STATUS EitDataLock(SUB_TABLE *subtable, void **header)
{
    STATUS status;

    if((subtable == NULL) || (((SUB_TABLE_EIT_SC*)subtable)->data == NULL) || (header == NULL))
    {
        status =  NOT_OK;/* Should never be called with NULL subtable or subtable->data */
    }
    else
    {
        status = CMIMemoryLock(((SUB_TABLE_EIT_SC*)subtable)->data, header);
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : EitDataUnlock
 *  Description   : Unlocks the CMM chunk locked by EitDataLock
 *
 *
 *  Parameters    : subtable - The schedule sub table for which we are
 *                             unlocking the EIT_DATA chunk
 *
 *  Modifies      :
 *  Returns       : OK        If successful
 *                  NOT_OK    If the subtable->data tag is invalid
 *
 ******************************************************************************/
STATUS EitDataUnlock(SUB_TABLE *subtable)
{
    STATUS status;

    if((subtable == NULL) || (((SUB_TABLE_EIT_SC*)subtable)->data == NULL))
    {
        status = NOT_OK;
    }
    else
    {
        status = CMIMemoryUnlock(((SUB_TABLE_EIT_SC*)subtable)->data);
    }

    return (status);
}


/****************************************************************************
 *
 *  Function Name : EitReleaseData
 *  Description   : release's subtable data and updates EIT memory usage
 *                  in eitinter.c
 *
 *  Parameters    : subtable - pointer to EIT subtable
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
void EitReleaseData(SUB_TABLE *subtable)
{
    MEMORY_TAG old_data_tag;
    EIT_NORM_DATA_HEADER *dead_chunk;
#ifdef ENABLE_NVOD_SUPPORT
    EIT_NVOD_DATA_HEADER *nvod_data;
    EIT_EVT_NVOD *eit_nvod_event;
#endif /* ENABLE_NVOD_SUPPORT */
    EIT_SYNOPSIS_HEADER *synopsis_header;
    ULONG old_data_usage = 0;
    USHORT i;

    old_data_tag = ((SUB_TABLE_EIT_SC*)subtable)->data;

    if (old_data_tag != NULL)
    {
        if(CMIMemoryLock(old_data_tag, (void **)&dead_chunk) == OK)
        {
#ifdef ENABLE_NVOD_SUPPORT
            if(dead_chunk->events_stored & EIT_DATA_FLAG_NVOD)
            {
                old_data_usage = (EIT_NVOD_DATA_HEADER_SIZE
                           + ((dead_chunk->events_stored & ~ EIT_DATA_FLAG_NVOD) * EIT_EVT_NVOD_SIZE)
                           + EIT_CMM_PER_CHUNK_OVERHEAD);

                /* table already locked */
                if (EitDataLock(subtable, (void**)&nvod_data) == OK)
                {
                    eit_nvod_event = (EIT_EVT_NVOD*)&nvod_data[1];
                    for(i = 0 ; i < (nvod_data->events_stored & ~EIT_DATA_FLAG_NVOD) ; i++)
                    {
                        UnlinkNvodRefEvent(subtable, eit_nvod_event);
                        eit_nvod_event++;
                    }
                }
            }
            else
#endif /* ENABLE_NVOD_SUPPORT */
            {
                old_data_usage = (EIT_NORM_DATA_HEADER_SIZE
                           + ((ULONG)dead_chunk->events_stored * EIT_EVT_NORM_SIZE)
                           + dead_chunk->string_space + EIT_CMM_PER_CHUNK_OVERHEAD);
                /* also include the old synopsis memory */
                for (i = 0 ; i < 4 ; i++)
                {
                    if (dead_chunk->day_synopsis[i] != NULL)
                    {
                        if(CMIMemoryLock(dead_chunk->day_synopsis[i], (void**)&synopsis_header) == OK)
                        {
                            old_data_usage += synopsis_header->chunk_size + EIT_CMM_PER_CHUNK_OVERHEAD;
                        }
                        CMIMemoryRelease(&dead_chunk->day_synopsis[i]);
                    }
                }
            }
        }

        (void)CMIMemoryRelease(&old_data_tag);
        EitDecMemUsage(old_data_usage);
        ((SUB_TABLE_EIT_SC*)subtable)->data = NULL;
    }
}

/****************************************************************************
 *
 *  Function Name : TryToShrinkEvents
 *  Description   : Deletes stored events across all EIT subtables by EVENT_SHRINK_HOURS
 *                  Called when we have no synopsis stored and need memory for new events
 *
 *  Parameters    : table - pointer to EIT SC table
 *
 *  Modifies      : Stored events
 *
 *  Returns       : TRUE if we attempt to delete some events else FALSE
 *
 ******************************************************************************/
BOOLEAN TryToShrinkEvents(TABLE *table)
{
    EIT_SCHED_DAYS days;
    SUB_TABLE_EIT_SC *eit_sub_table;
    BOOLEAN b_ret_status = FALSE;
    BOOLEAN still_trying = TRUE;
    USHORT actual_cutoff_date;
    USHORT subtable_cutoff_day_offset;
    USHORT cutoff_time;
    USHORT cutoff_day;

    if (((TABLE_EIT_SC*)table)->shrink_events_cutoff > 0)
    {
        if (((TABLE_EIT_SC*)table)->shrink_events_cutoff >= EVENT_SHRINK_HOURS)
        {
            b_ret_status = TRUE;
            ((TABLE_EIT_SC*)table)->shrink_events_cutoff -= EVENT_SHRINK_HOURS;
            cutoff_day = (((TABLE_EIT_SC*)table)->shrink_events_cutoff  / SECONDS_IN_DAY);
            cutoff_time = (USHORT)((((TABLE_EIT_SC*)table)->shrink_events_cutoff -
                                  (cutoff_day * SECONDS_IN_DAY)) / DIS_START_TIME_OFFSET);

            days = ((TABLE_EIT_SC*)table)->max_4_days;
            while(still_trying)
            {
                if (days == DAYS_0_3)
                {
                    still_trying = FALSE;
                }
                eit_sub_table = (SUB_TABLE_EIT_SC*)((TABLE_EIT_SC*)table)->sub_table[days];
                while (eit_sub_table != NULL)
                {
                    if ((eit_sub_table->norm_start_date != 0) &&
                        (eit_sub_table->comp_status != EIT_COMPRESS_RUNNING))
                    {
                        actual_cutoff_date = (eit_sub_table->norm_start_date -
                                             (USHORT)(eit_sub_table->days * (EIT_SCHED_DAYS)NUM_OF_DAYS)) +
                                             cutoff_day;
                        subtable_cutoff_day_offset = (*eit_sub_table->class->GetDaySegmentOffset)
                                                     ((SUB_TABLE*)eit_sub_table, actual_cutoff_date, NORM_EITSC_DATA);
                        if (subtable_cutoff_day_offset != DATE_NOT_IN_SUB_TABLE)
                        {
                            ShrinkSubtableEvents(eit_sub_table,
                                                (UBYTE)subtable_cutoff_day_offset,
                                                cutoff_time);
                        }
                    }
                    eit_sub_table = (SUB_TABLE_EIT_SC*)(*eit_sub_table->class->GetNextSubTable)((SUB_TABLE*)eit_sub_table);
                }
                days--;
            }
        }
    }

    return (b_ret_status);
}

/****************************************************************************
 *
 *  Function Name : ShrinkSubtableEvents
 *  Description   : find event after cut off and shrink the event memory block
 *                  remove all event data if needed
 *
 *  Parameters    : SUB_TABLE_EIT_SC *subtable - pointer to EIT subtable
 *                  UBYTE cutoff_day, USHORT cutoff_time - start day and time of event after
 *                                                         which events should be delteted
 *
 *  Modifies      : events data, updates EIT memory usage in eitinter.c
 *
 *  Returns       :
 *
 ******************************************************************************/
static void ShrinkSubtableEvents(SUB_TABLE_EIT_SC *subtable, UBYTE cutoff_day, USHORT cutoff_time)
{
    EIT_NORM_DATA_HEADER *norm_data;
    EIT_EVT_NORM *norm_events_start;
    BOOLEAN memory_discarded = FALSE;
    BOOLEAN cutoff_found = FALSE;
    USHORT cutoff_event_offset, i;
    USHORT string_copy_size = 0;
    USHORT total_shrink_size;

#ifdef ENABLE_NVOD_SUPPORT
    EIT_NVOD_DATA_HEADER *nvod_data;
    EIT_EVT_NVOD *nvod_events_start, *nvod_event;
    USHORT nvod_offset;
#endif /* ENABLE_NVOD_SUPPORT */

    if (EitDataLock((SUB_TABLE*)subtable, (void**)&norm_data) == OK)
    {
#ifdef ENABLE_NVOD_SUPPORT
        if (norm_data->events_stored & EIT_DATA_FLAG_NVOD)
        {
            /* NVOD Events*/
            nvod_data = (EIT_NVOD_DATA_HEADER*)norm_data;
            nvod_events_start = (EIT_EVT_NVOD*)&nvod_data[1];
            /* start on first event for cutoff day */
            cutoff_event_offset = nvod_data->day_first_event[cutoff_day];

            while(cutoff_event_offset < (nvod_data->events_stored & ~EIT_DATA_FLAG_NVOD))
            {
                if (nvod_events_start[cutoff_event_offset].start_time >= cutoff_time)
                {
                    cutoff_found = TRUE;
                    break;
                }
                cutoff_event_offset++;
            }

            if (cutoff_found == TRUE)
            {
                if(cutoff_event_offset > 0)
                {
                    /* first unlink the events */
                    for (nvod_offset = (USHORT)((nvod_data->events_stored & ~EIT_DATA_FLAG_NVOD) - 1UL);
                            nvod_offset >= cutoff_event_offset ; nvod_offset--)
                    {
                        nvod_event = &nvod_events_start[nvod_offset];
                        UnlinkNvodRefEvent((SUB_TABLE*)subtable, nvod_event);
                    }
                    total_shrink_size = (USHORT)((nvod_data->events_stored & ~EIT_DATA_FLAG_NVOD)
                                         - cutoff_event_offset) * EIT_EVT_NVOD_SIZE;
                    nvod_data->events_stored = (USHORT)(cutoff_event_offset | EIT_DATA_FLAG_NVOD);
                    CMIMemoryShrink(&subtable->data, total_shrink_size);
                    EitDecMemUsage(total_shrink_size);
                    /* need to invalidate the day_offset if we have deleted all events for a day */
                    for (i = 0 ; i < 4 ; i++)
                    {
                        if ((nvod_data->day_first_event[i] >= cutoff_event_offset) &&
                            (nvod_data->day_first_event[i] != EIT_DATA_INVALID))
                        {
                            nvod_data->day_first_event[i] = EIT_DATA_INVALID;
                        }
                    }
                }
                else /* just release the data */
                {
                    EitReleaseData((SUB_TABLE*)subtable);
                    memory_discarded = TRUE;
                }
            }
        }
        else /* NORM Events */
#endif /* ENABLE_NVOD_SUPPORT */
        {
            norm_events_start = (EIT_EVT_NORM*)&norm_data[1];
            /* start on first event for cutoff day */
            cutoff_event_offset = norm_data->day_first_event[cutoff_day];

            while(cutoff_event_offset < norm_data->events_stored)
            {
                if (norm_events_start[cutoff_event_offset].start_time >= cutoff_time)
                {
                    /* get next valid name offset after cut off, the current one could be
                       invalid with valid ones following */
                    i = cutoff_event_offset;
                    string_copy_size = 0;
                    while(i < norm_data->events_stored)
                    {
                        if(norm_events_start[i].extended_info != EIT_DATA_INVALID)
                        {
                            string_copy_size= (norm_events_start[i].extended_info & ~EIT_STRING_COMPRESSED) ;
                            break;
                        }
                        i++;
                    }
                    cutoff_found = TRUE;
                    break;
                }
                cutoff_event_offset++;
            }

            if (cutoff_found == TRUE)
            {
                if (cutoff_event_offset > 0)
                {
                    /* copy the strings down to the new location */
                    if (string_copy_size != 0)
                    {
                        memmove(&norm_events_start[cutoff_event_offset],
                                &norm_events_start[norm_data->events_stored],
                                string_copy_size);
                    }
                    total_shrink_size = ((norm_data->events_stored - cutoff_event_offset) * EIT_EVT_NORM_SIZE)
                                        + (norm_data->string_space - string_copy_size);
                    /* should always return OK if the above code works! */
                    CMIMemoryShrink(&subtable->data, total_shrink_size);
                    norm_data->events_stored = cutoff_event_offset;
                    norm_data->string_space = string_copy_size;

                    EitDecMemUsage(total_shrink_size);

                    /* need to invalidate the day_offset if we have deleted all events for a day */
                    for (i = 0 ; i < 4 ; i++)
                    {
                        if((norm_data->day_first_event[i] >= cutoff_event_offset) &&
                           (norm_data->day_first_event[i] != EIT_DATA_INVALID))
                        {
                            norm_data->day_first_event[i] = EIT_DATA_INVALID;
                        }
                    }
                }
                else /* just release the data */
                {
                    EitReleaseData((SUB_TABLE*)subtable);
                    memory_discarded = TRUE; /* so we don't try to unlock it later */
                }
            }
        }

        /* unlock the memory block if we haven't discarded it */
        if (memory_discarded == FALSE)
        {
            CMIMemoryUnlock(subtable->data);
        }
    }
}

/****************************************************************************
 *
 *  Function Name : EitCompressCheck
 *  Description   : Determine if the data is NVOD events or not
 *
 *  Parameters    : DB_ACCESS_CONTROL *access - access struct of subtable we want to work on
 *
 *  Modifies      :
 *  Returns       : OK - if normal events
 *                : ERROR - if NVOD events or we can't lock the memory block
 *
 ******************************************************************************/
STATUS EitCompressCheck(DB_ACCESS_CONTROL *db_access)
{
    EIT_NORM_DATA_HEADER *data_header;
    STATUS status = ERROR;

    if (db_access->sub_table != NULL)
    {
        if (((SUB_TABLE_EIT_SC*)db_access->sub_table)->comp_status == EIT_UNCOMPRESSED)
        {
            status = OK;
            if (EitDataLock(db_access->sub_table, (void**)&data_header) == OK)
            {
                if (data_header->events_stored & EIT_DATA_FLAG_NVOD)
                {
                    status = ERROR; /* can't compress NVOD events */
                }

                EitDataUnlock(db_access->sub_table);
            }
            else
            {
                status = ERROR;
            }
        }
    }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : EitSetNewSynopsisTag
 *  Description   : Sets a synopsis day to a new memory tag
 *
 *  Parameters    : SUB_TABLE *sub_table - pointer to EIT subtable
 *                  MEMORY_TAG new_tag - new synopsis data's memory tag
 *                  UBYTE synopsis_day - associated synopsis day
 *
 *  Modifies      : data_header->day_synopsis[synopsis_day]
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
static STATUS EitSetNewSynopsisTag(SUB_TABLE_EIT_SC *sub_table, MEMORY_TAG new_tag, UBYTE synopsis_day)
{
    EIT_NORM_DATA_HEADER *data_header;
    EIT_SYNOPSIS_HEADER *synopsis_header, *new_synopsis_header;
    STATUS status = NOT_OK;

    if (EitDataLock((SUB_TABLE*)sub_table, (void**)&data_header) == OK)
    {
        if (data_header->day_synopsis[synopsis_day] != NULL)
        {
            if (CMIMemoryLock(data_header->day_synopsis[synopsis_day], (void**)&synopsis_header) == OK)
            {
                if (CMIMemoryLock(new_tag, (void**)&new_synopsis_header) == OK)
                {
                    EitDecMemUsage(synopsis_header->chunk_size);
                    CMIMemoryRelease(&data_header->day_synopsis[synopsis_day]);

                    EitIncMemUsage(new_synopsis_header->chunk_size);
                    CMIMemoryUnlock(new_tag);
                    status = OK;
                }
                else
                {
                    CMIMemoryUnlock(data_header->day_synopsis[synopsis_day]);
                }
            }
        }
        EitDataUnlock((SUB_TABLE*)(void*)sub_table);
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : EitSetNewDataTag
 *  Description   : Set subtable->data to a new memory tag. Old data is released
 *                  with a direct CMM call as we don't want to release synopsis too
 *
 *  Parameters    : SUB_TABLE *sub_table - pointer to EIT subtable
 *                  MEMORY_TAG new_tag - memory tag of new data
 *
 *  Modifies      : subtable->data
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
static STATUS EitSetNewDataTag(SUB_TABLE_EIT_SC *sub_table, MEMORY_TAG new_tag)
{
    EIT_NORM_DATA_HEADER *data_header = NULL;
    EIT_NORM_DATA_HEADER *new_data_header = NULL;
    ULONG current_size = 0, new_size = 0;       /* CQ1471087 */
    USHORT day = 0;
    STATUS status = NOT_OK;

    if (EitDataLock((SUB_TABLE*)(void*)sub_table, (void**)&data_header) == OK)
    {
        if (CMIMemoryLock(new_tag, (void**)&new_data_header) == OK)
        {
            current_size = EIT_NORM_DATA_HEADER_SIZE +
                            (data_header->events_stored * EIT_NORM_INTER_SIZE) +
                            data_header->string_space;
            new_size = EIT_NORM_DATA_HEADER_SIZE +
                        (new_data_header->events_stored * EIT_NORM_INTER_SIZE) +
                        new_data_header->string_space;

            /* CQ772137 */
            for (day = 0; day < NUM_OF_DAYS; day++)
            {
                (void)EitSetNewSynopsisTag(sub_table,
                                            new_data_header->day_synopsis[day],
                                            day);
            }

            EitDecMemUsage(current_size);
            (void)CMIMemoryRelease(&sub_table->data);
            sub_table->data = new_tag;
            EitIncMemUsage(new_size);
            /* unlock newly assigned data */
            (void)EitDataUnlock((SUB_TABLE*)(void*)sub_table);
            status = OK;
        }
        else
        {
            (void)EitDataUnlock((SUB_TABLE*)(void*)sub_table);
        }
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : EitSetSubtableDataTag
 *  Description   : Sets one of an EIT SC subtables data tag to a new memory tag
 *
 *  Parameters    : SERVICE_REF *service_ref - pointer to service ref struct of
 *                  subtable we are interested in
 *
 *                  USHORT start_date - start date of the subtable
 *                  MEMORY_TAG new_tag - new memory tag
 *
 *  Modifies      :
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
STATUS EitSetSubtableDataTag(SERVICE_REF *service_ref,
                             USHORT start_date,
                             MEMORY_TAG new_tag)
{
    TID_EXTENSIONS st_extensions;
    TABLE_EIT_SC *eit_table;
    SUB_TABLE_EIT_SC *eit_subtable;
    BOOLEAN found = FALSE;
    EIT_SCHED_DAYS days;
    STATUS status = NOT_OK;

    if ((service_ref != NULL) && (new_tag != NULL))
    {
        eit_table = &table_eit_sc;

        /* find subtable */
        for (days = DAYS_0_3; (days <= eit_table->max_4_days) && (found == FALSE); days++)
        {
            eit_subtable = (SUB_TABLE_EIT_SC*)eit_table->sub_table[days];
            while ((eit_subtable != NULL) && (found == FALSE))
            {
                /* match start date and extensions */
                if (eit_subtable->norm_start_date == start_date)
                {
                    (*eit_subtable->class->GetExtensions)((SUB_TABLE*)eit_subtable, &st_extensions);
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
                    switch(eit_subtable->type)
                    {
                        case EXTENSIONS_123:
                            if (st_extensions.table_id_extension_3 != service_ref->original_network_id)
                                break;
                        case EXTENSIONS_12:
                            if (st_extensions.table_id_extension_2 != service_ref->transport_stream_id)
                                break;
                        case EXTENSIONS_1:
                            if (st_extensions.table_id_extension_1 != service_ref->service_id)
                                break;
                        case EXTENSIONS_NONE:
                                found = TRUE;
                            break;
                        default:
                            break;
                    }
/*lint +e616*/
                }

                if (found != TRUE) /* don't increment subtable if we have found the right one */
                {
                    eit_subtable = (SUB_TABLE_EIT_SC*)(*eit_subtable->class->GetNextSubTable)((SUB_TABLE*)eit_subtable);
                }
            }
        }

        if( (TRUE == found) && (NULL != eit_subtable) )
        {
            LockTable((TABLE*)eit_table, 0);
            /*
             * CQ772137
             * Check for name tag event only.
             */
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitSetSubtableDataTag", "EIT Set Comp Data ST: %u, D: %i", eit_subtable->table_id_extension_1, eit_subtable->days));
            status = EitSetNewDataTag(eit_subtable, new_tag);
            UnlockTable((TABLE*)(void*)eit_table);
        }
    }
    return (status);
}

