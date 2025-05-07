/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DVBSI: EIT EVENT
*  File Name           :  eitevent.c
*  Author              :  Ian Parsons
*  Originated          :  28/02/96 18:57:03
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.39  $$Author:   basawarajb  $$Date:   Jul 04 2007 11:49:36  $
*
******************************************************************************/

/* ANSI includes */
#include <ctype.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apidbm.h"
#include "apiinit.h"

#ifdef CDB_USED
#include "apicdb.h"
#endif
#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "enqutils.h"
#include "xt_t048.h"
#include "sienq.h"
#ifdef ENABLE_EITDB_SUPPORT
#include "eitdb_norm.h"
#endif
#include "si_nq.h"
#include "huffman.h"
#include "dvb.h"
#include "rtc.h"
#include "crtimes.h"
#include "coredbg.h"
#include "core_cfg.h"
#ifdef CDB_USED
#include "cdb.h"
#endif

/* Intramodule  includes */
#include "eitevent.h"

#ifdef ENABLE_EMD_SUPPORT
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "eitsc_tb.h"
#include "eitsc_st.h"

#include "system_common.h"
#include "event_db.h"
#include "crc_db.h"

#endif /* ENABLE_EMD_SUPPORT */

#define EMD_PRINT_STATISTICS
//#define EIT_DBG(X)                      CoreDebugLog X

/*
* used in DistilSection() to hold temp event
* data common to both normal and NVOD events
*/
typedef struct
{
    USHORT event_id;
#if defined(ENABLE_SARFT_SUPPORT) || defined(ENABLE_EMD_SUPPORT)
    UBYTE free_ca_mode;
#endif /* defined(ENABLE_SARFT_SUPPORT) || defined(ENABLE_EMD_SUPPORT) */
/*CQ773470*/
#ifdef STORE_EITSC_ONLY_IN_CDB
    ULONG start_time;
#else
    USHORT start_time;
#endif
    USHORT start_day;
    UBYTE ca_priv1;
    UBYTE ca_priv0;
    USHORT rating;
    ULONG duration;
    SHORT_EVENT *preftype;
    SHORT_EVENT pref;
    SHORT_EVENT def;
    UBYTE genre;
    UBYTE content;
#ifdef EPG_INFO_BITS
    UBYTE epg_info [MAX_NUM_EPG_INFO_BYTES];
#endif
#ifdef OPPV_IDENTIFIER
    CONTENT_IDENTIFIER content_identifier;
#endif
}SCH_TEMP_EVENT_STORAGE;

#define EVENT_TYPE_NORMAL                   (0)
#define EVENT_TYPE_NONE                     (1)
#define EVENT_TYPE_NVOD                     (2)
#define MAX_ID_LENGTH                       (4)
#define BITS_PER_BYTE                       (8)
#define USER_DEFINED_CONTENT_NIBBLE (0XF)

#define MAX_NUMBER_OF_DAYS_IN_EIT_TABLE     (4)
#define MIN_ACTUAL_EIT_TABLE_ID             (0x50)
#define MAX_ACTUAL_EIT_TABLE_ID             (0x5E)
#define MIN_OTHER_EIT_TABLE_ID              (0x60)
#define MAX_OTHER_EIT_TABLE_ID              (0x6E)
#define GET_DAY_FROM_SECTION(section_number)    (section_number / 64)


#ifdef DVB_EXTENDED_INFO_SUPPORT
UBYTE dvb_extended_info_buffer[MAX_DVB_EXTENDED_EVENT_INFO_LENGTH];
#else
UBYTE dvb_extended_info_buffer[1];
#endif

/*
 * this macro will return the number associated with a string length, masking
 * off the top bit as this is used to signify if the string is compressed or
 * not.
 */
#define NUM(a) (a & ~EIT_STRING_COMPRESSED)

/*CQ789831
While event info is parsed, duration was rounded to 30min because of this event is not played backed
completely when compared with brodcasted event. This Change is required to avoid rounding duration*/
#ifdef NO_DURATION_ROUNDING
#define CALCULATE_EVENT_END_TIME(start_time, duration_rating) ((ULONG)start_time + ((((ULONG)duration_rating) >> DIS_DURATION_SHIFT )/DIS_START_TIME_OFFSET))
#else
#define CALCULATE_EVENT_END_TIME(start_time, duration_rating) ((ULONG)start_time + ((((ULONG)duration_rating) >> DIS_DURATION_SHIFT ) * (DIS_DURATION_OFFSET / DIS_START_TIME_OFFSET)) )
#endif

#ifdef ENABLE_EMD_SUPPORT
STATUS DistillSection (DB_ACCESS_CONTROL *access, UBYTE *section, USHORT acquisition_state);
#else
/* distils DVB sections into refined events */
STATUS DistillSection (DB_ACCESS_CONTROL *access, UBYTE *section);
#endif /* ENABLE_EMD_SUPPORT */

/* Local Functions */
static STATUS CopyNormEventOut(GENRE_SCH_GRID_EVENT *grid_event,
                               USHORT event_offset,
                               UBYTE max_size,
                               EIT_NORM_DATA_HEADER *norm_data_header);

static void CopyTextOut(unsigned int copy_size,
                        USHORT *max_size,
                        UBYTE *event_description,
                        UBYTE *source_desc);

STATUS GetEventName(EIT_NORM_DATA_HEADER *norm_data_header,
                           USHORT offset,
                           UBYTE *p_name,
                           USHORT name_length);

static void GetEventSynopsis(EIT_NORM_DATA_HEADER *norm_data_header,
                             USHORT day,
                             USHORT offset,
                             UBYTE *p_synopsis,
                             USHORT synopsis_length,
                             UBYTE *max_size);

USHORT GetFirstInterDayEvent(EIT_NORM_INTERMEDIATE **event,
                                    EIT_INTERMEDIATE_DATA_HEADER *inter_header,
                                    UBYTE day_offset);

static void GetInterEventSynopsis(EIT_INTERMEDIATE_DATA_HEADER* inter_data_header,
                                  EIT_NORM_INTERMEDIATE *event,
                                  UBYTE *p_synopsis,
                                  USHORT synopsis_length,
                                  UBYTE *max_size);

void GetInterEventName(EIT_INTERMEDIATE_DATA_HEADER *inter_header,
                              EIT_NORM_INTERMEDIATE *event,
                              UBYTE *p_name,
                              USHORT name_length);

#ifdef SERIES_LINK
static STATUS CopyNormEventInfoOut(CR_EVENT_DATA *event_data, USHORT event_offset,
                                        EIT_NORM_DATA_HEADER *norm_data_header);

static STATUS CopyInterEventInfoOut(CR_EVENT_DATA *event_data, USHORT event_offset,
                                        EIT_INTERMEDIATE_DATA_HEADER *inter_data_header);

static USHORT GetDayOffset(EIT_NORM_DATA_HEADER *norm_data_header, USHORT event_offset);
#endif


static STATUS GridWindowCopyNormEventOut(
                        GRID_EVENT_INFO *grid_event,
                        USHORT actual_day,
                        USHORT event_offset,
                        UBYTE max_size, UBYTE  max_synopsis_len,
                        EIT_NORM_DATA_HEADER *norm_data_header,
                        USHORT info_req_flag);

static STATUS GridWindowCopyInterEventOut(
                        GRID_EVENT_INFO *grid_event,
                        EIT_NORM_INTERMEDIATE *actual_event,
                        UBYTE max_size, UBYTE  max_synopsis_len,
                        EIT_INTERMEDIATE_DATA_HEADER *inter_header,
                        USHORT info_req_flag);


STATUS GetInterLastEventOfSubtable(EIT_NORM_INTERMEDIATE **event,
    EIT_INTERMEDIATE_DATA_HEADER *inter_header);

USHORT GetInterLastDayEvent( EIT_INTERMEDIATE_DATA_HEADER *inter_header,
    USHORT day_offset, EIT_NORM_INTERMEDIATE **event);

USHORT GetLastDayEvent(EIT_NORM_DATA_HEADER *norm_data_header, USHORT day_offset);


#ifdef CIRCULAR_GUIDE_SUPPORT
static void CopyEventData(GRID_EVENT_INFO *grid_event, EIT_EVT_NORM *actual_event, USHORT event_start_date );

static USHORT CalculateNormEventStartDate(
                                        EIT_NORM_DATA_HEADER *norm_data,
                                        USHORT evt_offset,
                                        USHORT sub_table_start_date);

static void CalculateForwardNormEventCopyOffset(CIRC_NORM_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,
                                        EIT_NORM_DATA_HEADER *norm_data);

static void CalculateBackwardNormEventCopyOffset(CIRC_NORM_GRID_EVT_OFFSET_REQ   *circ_grid_offset_req);

static USHORT FindNextDayEventOffset(UBYTE day_offset, EIT_NORM_DATA_HEADER *norm_data);

static BOOLEAN FindNormEventOffset(
                                EIT_NORM_DATA_HEADER *norm_data,
                                NDS_TIME *request_time,
                                UBYTE day_offset,
                                USHORT sub_table_start_date,
                                USHORT *event_offset);

static void CopyNormEventData( EIT_NORM_DATA_HEADER *norm_data,
                        USHORT evt_start_copy_offset,
                        USHORT sub_table_start_date,
                        GRID_EVENT_INFO *grid_event,
                        UBYTE max_title_length,
                        USHORT  num_of_events);

static void SortEventData(GRID_EVENT_INFO *grid_event, UBYTE num_events_to_copy, UBYTE num_events_obt, UBYTE max_title_length);

static void CopyInterEventData(GRID_EVENT_INFO *grid_event,
                        EIT_INTERMEDIATE_DATA_HEADER *inter_data,
                        EIT_NORM_INTERMEDIATE *event_start,
                        UBYTE max_title_length,
                        UBYTE num_events_to_copy,
                        USHORT sub_table_start_date);

static USHORT CalculateForwardInterEventCopyOffset(
                                CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,
                                USHORT *evt_start_copy_offset,
                                EIT_INTERMEDIATE_DATA_HEADER *inter_data);

static USHORT CalculateBackwardInterEventCopyOffset(
                                        CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,
                                        USHORT *evt_start_copy_offset);

static BOOLEAN FindInterEventOffset(CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,
                                CIRC_GRID_WINDOW_REQ *circ_grid_req,
                                EIT_INTERMEDIATE_DATA_HEADER *inter_data);
#endif /* CIRCULAR_GUIDE_SUPPORT */

#ifdef ENABLE_EMD_SUPPORT

static ULONG getEITLoopCRC(UBYTE * self, USHORT crc_data_length);

static STATUS Validate_And_AddSectionCRCInfoToDB(UBYTE *section, USHORT acquisition_state);

static STATUS GetTimeDetailsofFirstandLastEvent(
                                        UBYTE *                 section,
                                        SCH_TEMP_EVENT_STORAGE* start_event_info,
                                        SCH_TEMP_EVENT_STORAGE* end_event_info);

#endif /* ENABLE_EMD_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : GetInterSynopsis
 *  Description   :
 *
 *  Parameters    :
 *                  inter_data_header - pointer to 'locked' intermediate event block
 *                  day_offset  0 -3 (i.e the 4 days per subtable)
 *                  event_id
 *                  max_size - max size of app buffer
 *                  event_description - pointer to app buffer
 *  Changes       : event_description, max_size
 *  Returns       : max_size, status
 *
 ******************************************************************************/
STATUS GetInterSynopsis(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, USHORT day_offset, USHORT event_id,
                   UBYTE *max_size, UBYTE *event_description)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count;

    if ((inter_data_header != NULL) &&
        (max_size != NULL) &&
        (event_description != NULL) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        start_of_events = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];

        if (day_offset != EIT_DATA_INVALID) /* get 1st event for day */
        {
            event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)day_offset);
        }
        else /* start from 1st event */
        {
            event_count = 0;
            current_event = &start_of_events[inter_data_header->first_event];
        }

        if ((current_event != NULL) && (event_count != EIT_DATA_INVALID))
        {
            while (event_count < inter_data_header->events_stored)
            {
                if (event_id == current_event->evt.event_id)
                {
                    if (current_event->evt.synopsis != EIT_DATA_INVALID)
                    {
                        status = OK;
                    }
                    break;
                }
                if (current_event->next_event != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_event->next_event];
                }
                event_count++;
            }

            if (status == OK)
            {
                GetInterEventSynopsis(inter_data_header,
                                      current_event,
                                      event_description,
                                      *max_size,
                                      max_size);
            }
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetSynopsis
 *  Description   :
 *
 *  Parameters    :
 *                  norm_data_header - pointer to 'locked' normal event block
 *                  day_offset  0 -3 (i.e the 4 days per subtable)
 *                  event_id
 *                  max_size - max size of app buffer
 *                  event_description - pointer to app buffer
 *  Changes       : event_description, max_size
 *  Returns       : max_size, status
 *
 ******************************************************************************/
STATUS GetSynopsis(EIT_NORM_DATA_HEADER *norm_data_header, USHORT day_offset, USHORT event_id,
                   UBYTE *max_size, UBYTE *event_description)
{
    EIT_EVT_NORM *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0; /* used if day_offset = EIT_DATA_INVALID
                              * To start from 1st event, independant of day.
                              */
    USHORT current_day = EIT_DATA_INVALID;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];

    if (day_offset != EIT_DATA_INVALID) /* if we are using passed in day_offset as start of search */
    {
        event_offset = norm_data_header->day_first_event[day_offset];
    }

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if (events_start[event_offset].event_id == event_id)
        {
            if (events_start[event_offset].synopsis != EIT_DATA_INVALID)
            {
                /*
                 * determine the day offset from the event offset,
                 * work backwards throught the array
                 */
                for (current_day = 4; current_day != 0; current_day--)
                {
                    if (event_offset >= norm_data_header->day_first_event[current_day - 1])
                    {
                        /* remove the offset of one (current day is unsigned) */
                        current_day--;
                        status = OK;
                        break;
                    }
                }
            }

            break;
        }
        event_offset++;
    }

    if (status == OK)
    {
        GetEventSynopsis(norm_data_header,
                         current_day,
                         event_offset,
                         event_description,
                         *max_size,
                         max_size);
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : CopyNormEventOut
 *  Description   :
 *
 *  Parameters    : grid_event - pointer to structure to copy to
 *                  event_offset - offset by number of events into the memory block
 *                  max_size - max size of app string buffer
 *                  norm_data_header - pointer to start of 'locked' memory block
 *                                     containing the events
 *  Changes       : grid_event->event_name
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS CopyNormEventOut(GENRE_SCH_GRID_EVENT *grid_event, USHORT event_offset,
                               UBYTE max_size, EIT_NORM_DATA_HEADER *norm_data_header)
{
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[event_offset];

    grid_event->event_start_time     = actual_event->start_time;
    grid_event->event_start_time     *= DIS_START_TIME_OFFSET;
    grid_event->event_id             = actual_event->event_id;
    grid_event->event_genre          = actual_event->genre;
    grid_event->event_content        = actual_event->content;
    grid_event->event_rating         = (UBYTE)(actual_event ->duration_rating & DIS_RATING_MASK);
    grid_event->event_duration       = (((ULONG)actual_event->duration_rating) >> DIS_DURATION_SHIFT);
    grid_event->event_duration       *= DIS_DURATION_OFFSET;

    (void)GetEventName(norm_data_header, event_offset, grid_event->event_name, max_size);

    return (OK);
}

#ifdef EPG_INFO_BITS
/*******************************************************************************
 *
 *  Function Name : CopyEpgInformationOut
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 STATUS CopyEpgInformationOut(UBYTE *epg_info,UBYTE epg_info_length, USHORT event_offset,
                                EIT_NORM_DATA_HEADER *norm_data_header)
{
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    UBYTE epg_info_index=0;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[event_offset];
    while(epg_info_index < epg_info_length && epg_info_index < MAX_NUM_EPG_INFO_BYTES)
    {
        *epg_info++ = actual_event->epg_info[epg_info_index];
        epg_info_index += 1;
    }
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name :CopyInterEpgInformationOut
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 STATUS CopyInterEpgInformationOut(UBYTE *epg_info,UBYTE epg_info_length, USHORT event_offset,
                                EIT_INTERMEDIATE_DATA_HEADER *inter_header)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL, *actual_event = NULL;
    UBYTE epg_info_index=0;
    events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_header[1];
    actual_event = &events_start[event_offset];
    while(epg_info_index < epg_info_length && epg_info_index < MAX_NUM_EPG_INFO_BYTES)
    {
        *epg_info++ = actual_event->evt.epg_info[epg_info_index];
        epg_info_index += 1;
    }

    return (OK);
}
#endif

#ifdef OPPV_IDENTIFIER
/*******************************************************************************
 *
 *  Function Name : CopyContentIdentifierOut
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS CopyContentIdentifierOut(CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier, USHORT event_offset,
                                EIT_NORM_DATA_HEADER *norm_data_header)
{
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[event_offset];
    if (content_identifier_type == OPPV_CONTENT_IDENTIFIER)
        {
            *content_identifier = actual_event->content_identifier;
        }

    return (OK);
}


/*******************************************************************************
 *
 *  Function Name :CopyInterContentIdentifierOut
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 STATUS CopyInterContentIdentifierOut(CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier, USHORT event_offset,
                                EIT_INTERMEDIATE_DATA_HEADER *inter_header)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL, *actual_event = NULL;

    events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_header[1];
    actual_event = &events_start[event_offset];
    if (content_identifier_type == OPPV_CONTENT_IDENTIFIER)
        {
            *content_identifier = actual_event->evt.content_identifier;
        }

    return (OK);
}
#endif

/*******************************************************************************
 *
 *  Function Name : CopyInterEventOut
 *  Description   :
 *
 *  Parameters    : grid_event - pointer to structure to copy to
 *  Changes       : grid_event->event_name
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS CopyInterEventOut(GENRE_SCH_GRID_EVENT *grid_event, EIT_NORM_INTERMEDIATE *actual_event,
                               UBYTE max_size, EIT_INTERMEDIATE_DATA_HEADER *inter_header)
{
    grid_event->event_start_time     = actual_event->evt.start_time;
    grid_event->event_start_time     *= DIS_START_TIME_OFFSET;
    grid_event->event_id             = actual_event->evt.event_id;
    grid_event->event_genre          = actual_event->evt.genre;
    grid_event->event_content        = actual_event->evt.content;
    grid_event->event_rating         = (UBYTE)(actual_event->evt.duration_rating & DIS_RATING_MASK);
    grid_event->event_duration       = (((ULONG)actual_event->evt.duration_rating) >> DIS_DURATION_SHIFT);
    grid_event->event_duration       *= DIS_DURATION_OFFSET;

    GetInterEventName(inter_header, actual_event, grid_event->event_name, max_size);

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : CopyTextOut
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CopyTextOut(unsigned int length, USHORT *max_size, UBYTE *event_description,
                            UBYTE *source_desc)
{
    USHORT copy_size = 0;

    copy_size = CopyDvbStringToBuffer(event_description, source_desc, (USHORT)length, *max_size);
    while(( source_desc[copy_size - 1]== STRING_TERMINATOR) && (copy_size > 0))
    {
        copy_size--;
    }
    (*max_size) = copy_size;
}


/*******************************************************************************
 *
 *  Function Name : GetInterLastEventOfSubtable
 *  Description   : Gets last event of inter format.
 *
 *  Parameters    : EIT_NORM_INTERMEDIATE **event: OUT: Event information get s tored here.
 *                : EIT_INTERMEDIATE_DATA_HEADER *inter_header: IN: Inter data header.

 *  Changes       : event: Stores the address of last event.
 *  Returns       : OK on success, NOT_OK on failure
 *
 ******************************************************************************/
STATUS GetInterLastEventOfSubtable(EIT_NORM_INTERMEDIATE **event, EIT_INTERMEDIATE_DATA_HEADER *inter_header)
{
    STATUS status = NOT_OK;
    EIT_NORM_INTERMEDIATE *events_start = NULL, *current_event = NULL;
    USHORT num_events;

    if ((event != NULL) && (inter_header != NULL) &&
        (inter_header->first_event != EIT_DATA_INVALID))
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_header[1];
        current_event = &events_start[inter_header->first_event];

        /* Go to the last event of the sub_table by going through linked list */
        for (num_events = 0; num_events < inter_header->events_stored ; num_events++)
        {
            if ((current_event != NULL) && (current_event->next_event != EIT_DATA_INVALID))
            {
                current_event = &events_start[current_event->next_event];
            }
        }
        *event = current_event;
        status = OK;
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : GetInterLastDayEvent
 *  Description   : Gets the last event that belongs to given day
 *
 *  Parameters    : event: OUT: To store the event data
 *                : inter_header: IN:
 *                : day_offset: IN:
 *  Changes       : event
 *  Returns       : EIT_DATA_INVALID or count of event
 *
 ******************************************************************************/

USHORT GetInterLastDayEvent(EIT_INTERMEDIATE_DATA_HEADER *inter_header, USHORT day_offset, EIT_NORM_INTERMEDIATE **event)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL, *current_event = NULL;
    USHORT event_count = EIT_DATA_INVALID;
    USHORT i;

    if ((event != NULL) && (inter_header != NULL) &&
        (inter_header->first_event != EIT_DATA_INVALID))
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_header[1];
        current_event = &events_start[inter_header->first_event];

        for (i = 0; i < inter_header->events_stored ; i++)
        {
            if (current_event->start_day == day_offset)
            {
                /* As long as there is event belonging to this day, update event_count
                 * and event pointer */
                event_count = i;
                *event = current_event;
            }
            else if (current_event->start_day > day_offset)
            {
                /* Break once we hit next day event */
                break;
            }
            else
            {
                /* else if ladder */
            }

            if (current_event->next_event != EIT_DATA_INVALID)
            {
                current_event = &events_start[current_event->next_event];
            }
        }
    }

    return (event_count);
}


/*******************************************************************************
 *
 *  Function Name : GetLastDayEvent
 *  Description   : Returns index of last event of the given day if available else. .
 *                : EIT_DATA_INVALID is returned if there is not even a single event
 *                : starting in the given day.
 *  Parameters    : norm_data_header, day_offset
 *  Changes       : None
 *  Returns       : EIT_DATA_INVALID or valid index of event
 *
 ******************************************************************************/
USHORT GetLastDayEvent(EIT_NORM_DATA_HEADER *norm_data_header, USHORT day_offset)
{
    USHORT event_offset = EIT_DATA_INVALID;
    USHORT next_valid_day_event_offset = EIT_DATA_INVALID;
    USHORT next_day_offset;

    if (norm_data_header != NULL)
    {
        /* Get the index of first event startig this day */
        event_offset = norm_data_header->day_first_event[day_offset];
        if (event_offset != EIT_DATA_INVALID)
        {
            /* There is a valid event this day. The index of last event of the day can be found by
             * knowing the index(valid) of first event starting from next day */
            next_day_offset = day_offset + 1;
            while (next_day_offset <= 3)
            {
                /* Find offset of first event starting next day */
                next_valid_day_event_offset = norm_data_header->day_first_event[next_day_offset];
                if (next_valid_day_event_offset != EIT_DATA_INVALID)
                {
                    /* Break-out as valid event is found */
                    break;
                }
                next_day_offset++;
            }

            if (next_valid_day_event_offset != EIT_DATA_INVALID)
            {
                /* Since the offsets are sequential, subtracting 1 from next valid event offset
                 * gives the last event of the day as we have proved that there is an event
                 * starting this day(even in case of gap in schedule) */
                event_offset = next_valid_day_event_offset - 1;
            }
            else /* next_valid_day_event_offset == EIT_DATA_INVALID */
            {
                /* There are no events that start next day or afterwards till end of sub table*/
                event_offset = norm_data_header->events_stored - 1;
            }
        }
    }
    return (event_offset);
}


/*******************************************************************************
 *
 *  Function Name : GetFirstInterDayEvent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : EIT_DATA_INVALID or USHORT count of events searched
 *
 ******************************************************************************/
USHORT GetFirstInterDayEvent(EIT_NORM_INTERMEDIATE **event, EIT_INTERMEDIATE_DATA_HEADER *inter_header, UBYTE day_offset)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL, *current_event = NULL;
    USHORT event_count = EIT_DATA_INVALID;
    USHORT i;

    if ((event != NULL) && (inter_header != NULL))
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_header[1];
        current_event = &events_start[inter_header->first_event];

        for (i = 0; i < inter_header->events_stored ; i++)
        {
            if ((current_event != NULL) && (current_event->start_day == day_offset))
            {
                /* found 1st event for day */
                event_count = i;
                *event = current_event;
                break;
            }
            if ((current_event != NULL) && (current_event->next_event != EIT_DATA_INVALID))
            {
                current_event = &events_start[current_event->next_event];
            }
        }
    }

    return (event_count);
}


/*******************************************************************************
 *
 *  Function Name : CheckIfEventInRequiredTime
 *  Description   : Returns TRUE if the given event lies in the specied time on given date.
 *
 *  Parameters    : grid_event: IN: Pointer to grid event. Holds event information.
 *                : search: IN: Holds search parameters.
 *                : mjd_event_start_day: IN:
 *  Changes       :
 *  Returns       : EIT_DATA_INVALID or USHORT count of events searched
 *
 ******************************************************************************/
BOOLEAN CheckIfEventInRequiredTime(GENRE_SCH_GRID_EVENT *grid_event, NDS_TIME *search_time_date)
{
    ULONG event_end_time = 0;
    USHORT event_end_day = 0;
    BOOLEAN found_event = FALSE;

    /* No need to proceed if event start day is after requested day */
    if (search_time_date->mjd >= grid_event->event_start_day)
    {
        /* Calculate event end day by adding duration to start day */
        event_end_day = grid_event->event_start_day + (USHORT)(( grid_event->event_start_time + grid_event->event_duration)/DIS_DAY_SEC);

        /* The search day is on OR before event end day */
        if (search_time_date->mjd <= event_end_day)
        {
            /* Calculate event end time from the start of the day */
            event_end_time = ( grid_event->event_start_time + grid_event->event_duration)%DIS_DAY_SEC;

            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfEventInRequiredTime", "Search Details: Date: %d Time: %d",
                search_time_date->mjd, search_time_date->mutc));

            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfEventInRequiredTime", "Event Details: SD: %d ST: %d ED: %d ET: %d",
                 grid_event->event_start_day, grid_event->event_start_time,
                 event_end_day, event_end_time));

            if (event_end_day == grid_event->event_start_day)
            {
                /* Event starts and ends on the same day. So compare
                 * 1. Start time
                 * 2. End time */
                 if ((search_time_date->mutc >= grid_event->event_start_time) &&
                     (search_time_date->mutc < event_end_time))
                 {
                     EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfEventInRequiredTime", "Same day event: Basic Case"));
                     found_event = TRUE;
                 }
            }
            else
            {
                /* Event spans atleast 2 days */
                if ((search_time_date->mjd == grid_event->event_start_day))
                {
                    /* Search day is event start day. Check if search time is after start time */
                    if (search_time_date->mutc >= grid_event->event_start_time)
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfEventInRequiredTime", "Multiple days event: Start time case"));
                        found_event = TRUE;
                    }
                }
                else if (search_time_date->mjd == event_end_day)
                {
                    /* Search day is event end day. Check if search time in before end time */
                    if (search_time_date->mutc < event_end_time)
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfEventInRequiredTime", "Multiple days event: End time case"));
                        found_event = TRUE;
                    }
                }
                else
                {
                    /* By now it is proved that the event spans atleast 3 days because either
                     * start day or end day should have matched search day. So there is no need
                     * to compare time/day here as search day lies between start day and end day */
                     EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfEventInRequiredTime", "Multiple days event: Between start day and end day case"));
                     found_event = TRUE;
                }
            }
        }
    }

    return (found_event);
}


/*******************************************************************************
 *
 *  Function Name : GetLastEventOfSubtable
 *  Description   : Returns the last event of the requested sub_table.
 *                : The function checks in NORM data first and if information is
 *                : not available, checks INTER data.
 *  Parameters    : tid_extensions: IN: Table ID extensions.
 *                : last_event_of_previous_subtable: OUT: Last event of sub_table
 *                : max_size: IN: Max size of event name that can be stored in
 *                : pointer pointed by last_event_of_subtable->event_name.
 *                : mjd_start_day: IN: Sub_table start day that needs
 *  Changes       : last_event_of_previous_subtable
 *  Returns       : OK - Success
 *                : NOT_OK, etc - Failure
 *
 ******************************************************************************/
STATUS GetLastEventOfSubtable(TID_EXTENSIONS* tid_extensions,
    GENRE_SCH_GRID_EVENT *last_event_of_subtable, UBYTE max_size, USHORT mjd_start_day)
{
    STATUS status = NOT_OK;
    EIT_NORM_DATA_HEADER *norm_data_header = NULL;
    EIT_INTERMEDIATE_DATA_HEADER *inter_header = NULL;
    EIT_NORM_INTERMEDIATE *event = NULL;
    USHORT day_offset, day_offset_of_last_event=EIT_DATA_INVALID;
    USHORT start_date;
    DB_ACCESS_CONTROL access;

    status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);
    if (status == OK)
    {
        status = LocateEitSchedSubTable(&access, tid_extensions, mjd_start_day, NORM_EITSC_DATA);

        /* try to lock the current data first */
        if ((status == OK) && ((status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date))== OK))
        {
            /* In NORM format the index of last event of sub_table is events_stored - 1 */
            if (CopyNormEventOut(last_event_of_subtable, (norm_data_header->events_stored - 1),
                max_size, norm_data_header) == OK)
            {
                /* Find the day of the event */
                last_event_of_subtable->event_start_day = start_date;

                for(day_offset = 0; day_offset < 4; day_offset++)
                {
                    if (norm_data_header->day_first_event[day_offset] != EIT_DATA_INVALID)
                    {
                        /* Since NORM data is not NULL, there is atleast one event.
                         * day_offset_of_last_event is assigned atleast once */
                        day_offset_of_last_event = day_offset;
                    }
                }

                /* Update the event start day by adding the number of days from start of sub_table
                 * that has atleast one event per day */
                last_event_of_subtable->event_start_day+=day_offset_of_last_event;
            }
            UnlockEitSubtableData(&access);
        }
        /* Last sub-table could be in 'inter' format */
        else if((status = LocateEitSchedSubTable(&access, tid_extensions, mjd_start_day, INTER_EITSC_DATA)) == OK)
        {
            status = LockEitSubtableInterData(&access, (void**)&inter_header, &start_date);
            if (status == OK)
            {
                status = GetInterLastEventOfSubtable(&event, inter_header);
                if (status == OK)
                {
                    if (CopyInterEventOut(last_event_of_subtable,
                        event, max_size, inter_header) == OK)
                    {
                        last_event_of_subtable->event_start_day = start_date;
                        last_event_of_subtable->event_start_day += event->start_day;
                    }
                }
                UnlockEitSubtableInterData(&access);
            }
        }
        CloseTable(&access);
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchInterEventPresent
 *  Description   : Runs through intermediate events to find present event for
 *                  given time
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header - pointer to
 *                  header of intermediate events memory block
 *
 *                  UBYTE max_size - max size of output name string buffer
 *
 *                  GENRE_SCH_GRID_EVENT *grid_event - pointer to client struct
 *                      to copy event data too
 *
 *                  DIS_SEARCH_TIMES *search - struct containing time info to
 *                      perform search with
 *
 *  Changes       : grid_event variables
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
STATUS ProcessSchInterEventPresent(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                   UBYTE max_size,
                                   GENRE_SCH_GRID_EVENT *grid_event,
                                   DIS_SEARCH_TIMES *search)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    ULONG event_end_time;
    BOOLEAN found_event = FALSE;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count;
    NDS_TIME event_time_date;
    USHORT last_valid_event_day;

    event_time_date.mjd = grid_event->event_start_day;
    event_time_date.mutc = search->requested_time * 2;

    if ((search->day < 4) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1]);

        /* get first event for search day */
        event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)(search->day));

        if (event_count == EIT_DATA_INVALID) /* No valid event this day */
        {
            /* There may not be an event that starts this day. But there could be
            * an event that has started on previous day but has spilled to requested day.*/

            last_valid_event_day = search->day;

            while ((event_count == EIT_DATA_INVALID) && (last_valid_event_day > 0))
            {
                /* Loop until last event that starts before (search->day - 1) */
                last_valid_event_day--;
                grid_event->event_start_day--;
                event_count = GetInterLastDayEvent(inter_data_header,last_valid_event_day,
                                                    &current_event);
            }

            if ((event_count != EIT_DATA_INVALID) && (current_event != NULL))
            {
                /* There is an event that starts before search->day */
                if (CopyInterEventOut(grid_event, current_event, max_size, inter_data_header) == OK)
                {
                    if (CheckIfEventInRequiredTime(grid_event, &event_time_date) == TRUE)
                    {
                        /* Check if the event falls in required time and day */
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchInterEventPresent", "CheckIfEventInRequiredTime Called"));
                        status = OK;
                    }
                }
            }
        }
        else /* Valid event present this day */
        {
            /* if the req_time is before the start of this days events */
            if ((current_event != NULL) && (search->requested_time < current_event->evt.start_time))
            {
                /* find first event of previous valid day and update search day and req_time  */
                event_count = EIT_DATA_INVALID;

                while ((search->day > 0) && (event_count == EIT_DATA_INVALID))
                {
                    search->day--;
                    grid_event->event_start_day--;
                    search->requested_time += DIS_DAY_SEC_OFFSET;
                    /* get first event for search day */
                    event_count = GetFirstInterDayEvent(&current_event,
                                                        inter_data_header,
                                                        (UBYTE)(search->day));
                }
            }

            /* run through events for this day */
            /* current event and offset should already = first event for search day */
            while((current_event != NULL) && (current_event->evt.start_time <= search->requested_time) &&
                    (current_event->start_day == search->day) &&
                    (event_count < inter_data_header->events_stored))
            {
                event_end_time = CALCULATE_EVENT_END_TIME(current_event->evt.start_time, current_event->evt.duration_rating);

                if (search->requested_time < event_end_time)
                {
                    found_event = TRUE;
                    break;
                }
                if (current_event->next_event != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_event->next_event];
                }
                event_count++;
            }

            if (found_event == TRUE)
            {
                status = CopyInterEventOut(grid_event, current_event, max_size, inter_data_header);
            }
            else
            {   /* if we have events left after the current
                event then we have found a gap in events.
                return WARN_EVENT_NOT_AVAILABLE so that
                app does NOT display 'info not available' message */
                if (event_count < inter_data_header->events_stored)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchEventPresent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :  OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
STATUS ProcessSchEventPresent(EIT_NORM_DATA_HEADER *norm_data_header, UBYTE max_size,
                                 GENRE_SCH_GRID_EVENT *grid_event, DIS_SEARCH_TIMES *search)
{
    STATUS status = WARN_NOT_AVAILABLE;
    ULONG event_end_time;
    USHORT current_offset;
    USHORT next_day_offset = EIT_DATA_INVALID;
    USHORT start_day_offset;
    EIT_EVT_NORM *start_of_events = NULL, *current_event = NULL;
    BOOLEAN found_event = FALSE;
    NDS_TIME event_time_date;
    USHORT last_day_last_event_offset = EIT_DATA_INVALID;

    event_time_date.mjd = grid_event->event_start_day;
    event_time_date.mutc = search->requested_time*2;

    if (search->day < 4)
    {
        start_of_events = ((EIT_EVT_NORM*)(void*)&norm_data_header[1]);
        /* jump to start of the day we are interested in */
        current_offset = norm_data_header->day_first_event[search->day];

        if (current_offset == EIT_DATA_INVALID) /* No valid event starts on the search day */
        {
            /* Check if there is valid event previous day that spills to search day and time */
            while ((search->day > 0) && (last_day_last_event_offset == EIT_DATA_INVALID))
            {
                search->day--;
                grid_event->event_start_day--;
                last_day_last_event_offset =  GetLastDayEvent(norm_data_header, search->day);
            }

            if (last_day_last_event_offset != EIT_DATA_INVALID)
            {
                /* There is an event starting at least a day before the currently
                 * requested search day */
                if (CopyNormEventOut(grid_event, last_day_last_event_offset,
                    max_size, norm_data_header) == OK)
                {
                    /* Check if the event falls in required day and time */
                    if (CheckIfEventInRequiredTime(grid_event, &event_time_date) == TRUE)/* Falls in required time */
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchEventPresent", "CheckIfEventInRequiredTime Called"));
                        status = OK;
                    }
                }
            }
        }
        else /* There is an event starting this day */
        {
            current_event = &start_of_events[current_offset];

            /* if the req_time is before the start of this days events*/
            if (search->requested_time < current_event->start_time)
            {
                /* if there are preceeding events - determine the day that the preceeding event falls on */
                if (current_offset > 0)
                {
                    current_offset--;
                    current_event = &start_of_events[current_offset];
                    event_end_time = CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating);

                    /* find previous day offset, because we could have a day missing in the middle */
                    for (start_day_offset = 4 ; start_day_offset > 0 ; start_day_offset--)
                    {
                        /* can do this because ref_event.event_offset will always be < EIT_DATA_INVALID */
                        /* EIT_DATA_INVALID = value of day_first_event[i] if there are no events for that day */
                        if (current_offset >= norm_data_header->day_first_event[start_day_offset - 1])
                        {
                            start_day_offset--; /* re-adjust start day */
                            break;
                        }
                    }
                    grid_event->event_start_day -= (search->day - start_day_offset);

                    search->requested_time += (DIS_DAY_SEC_OFFSET * ((ULONG)search->day - start_day_offset));

                    if (search->requested_time < event_end_time)
                    {
                        found_event = TRUE;
                    }
                    else
                    {   /* to work the same way as current_offset comparison further down
                        when found_event is FALSE and other code path is used from:
                        'if (search->requested_time < current_event->start_time)' */
                        current_offset++;
                    }
                }
            }
            else
            {
                /* get next valid day offset - so we don't over run to next day in the events loop */
                while(search->day < 3)
                {
                    next_day_offset = norm_data_header->day_first_event[search->day+1];
                    if (next_day_offset != EIT_DATA_INVALID)
                    {
                        break;
                    }
                    search->day++;
                }
                /* run through events for this day */
                /* current event and offset should already = first event for this day */
                while( (current_event->start_time <= search->requested_time) &&
                        (current_offset < next_day_offset) &&
                        (current_offset < norm_data_header->events_stored))
                {
                    event_end_time = CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating);

                    /* should also work if req time is during last event and event duration runs into next day */
                    if (search->requested_time < event_end_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                    ++current_offset;
                    if (current_offset < norm_data_header->events_stored)
                    {
                        current_event = &start_of_events[current_offset];
                    }
                }
            }
            if (found_event == TRUE)
            {
                /*status = copy event out to grid_event. Grid event start day is set before ProcessSchEventPresent() is called */
                status = CopyNormEventOut(grid_event, current_offset, max_size, norm_data_header);
            }
            else
            {   /* if we have events left after the current
                   event then we have found a gap in events.
                   return WARN_EVENT_NOT_AVAILABLE so that
                   app does NOT display 'info not available' message */
                if (current_offset < norm_data_header->events_stored)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSchInterEventFollowing
 *  Description   : Runs through intermediate events to find event following the
 *                  given time
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header - pointer to
 *                  header of intermediate events memory block
 *
 *                 UBYTE max_size - max size of output name string buffer
 *
 *                 GENRE_SCH_GRID_EVENT *grid_event - pointer to client struct
 *                     to copy event data too
 *
 *                 DIS_SEARCH_TIMES *search - struct containing time info to
 *                     perform search with
 *
 *  Changes       : grid_event variables
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
STATUS ProcessSchInterEventFollowing(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                     UBYTE max_size,
                                     GENRE_SCH_GRID_EVENT *grid_event,
                                     DIS_SEARCH_TIMES *search,
                                     BOOLEAN first_event)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    BOOLEAN found_event = FALSE;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count;

    if ((search->day < 4) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1]);

        /* get first event for search day */
        event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)(search->day));

        if ((current_event != NULL) && (event_count != EIT_DATA_INVALID))
        {
            /* run through events for this day */
            while((current_event->start_day == search->day) &&
                   (event_count < inter_data_header->events_stored))
            {
                /*
                 * should also work if req time is during last event and event
                 * duration runs into next day
                 */
                if (first_event == TRUE)
                {
                    if (search->requested_time < current_event->evt.start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                else
                {
                    if (search->requested_time <= current_event->evt.start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }

                if (current_event->next_event != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_event->next_event];
                }
                event_count++;
            }

            if ((found_event == FALSE) && (event_count < inter_data_header->events_stored))
            {
                /*
                * got to end of day but not end of events without finding the event
                * so get next valid event current_event will already = next event
                * on next day, so set found to TRUE and increment day
                */
                grid_event->event_start_day += (current_event->start_day - search->day);
                found_event = TRUE;
            }

            if ((current_event != NULL) && (found_event == TRUE))
            {
                status = CopyInterEventOut(grid_event, current_event, max_size, inter_data_header);
            }
            else
            {
                if (event_count < inter_data_header->events_stored)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchEventFollowing
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :  OK, , WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
STATUS ProcessSchEventFollowing(EIT_NORM_DATA_HEADER *norm_data_header,
                                UBYTE max_size,
                                GENRE_SCH_GRID_EVENT *grid_event,
                                DIS_SEARCH_TIMES *search,
                                BOOLEAN first_event)
{
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT current_offset;
    USHORT next_day_offset = EIT_DATA_INVALID;
    USHORT next_day_count = 0;
    EIT_EVT_NORM *current_event = NULL;
    EIT_EVT_NORM *start_of_events = NULL;
    BOOLEAN found_event = FALSE;

    if (search->day < 4)
    {
        start_of_events = ((EIT_EVT_NORM*)(void*)&norm_data_header[1]);
        current_offset = norm_data_header->day_first_event[search->day];

        if (current_offset != EIT_DATA_INVALID)
        {
            /* get next valid day offset - so we don't over run to next day in the events loop */
            while(((search->day + next_day_count) < 3) && (next_day_offset == EIT_DATA_INVALID))
            {
                next_day_count++;
                next_day_offset = norm_data_header->day_first_event[search->day + next_day_count];
            }
            /* run through events for this day */
            /* current event and offset should already = first event for this day */
            while((current_offset < next_day_offset) &&
                   (current_offset < norm_data_header->events_stored))
            {
                if (current_offset != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_offset];
                }

                /* should also work if req time is during last event and event duration runs into next day */
                if ((current_event != NULL) && (first_event == TRUE))
                {
                    if (search->requested_time < current_event->start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                else
                {
                    if ((current_event != NULL) && (search->requested_time <= current_event->start_time))
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                current_offset++;
            }

            if ((found_event == FALSE) && (current_offset < norm_data_header->events_stored))
            {
                /* got to end of day without finding the event so get next valid event */
                /*current offset will already = next event, so set found to TRUE and increment day */
                grid_event->event_start_day += next_day_count;
                found_event = TRUE;
            }

            if (found_event == TRUE)
            {
                /* status = copy event out to grid_event. Remember that the start day is already set! */
                status = CopyNormEventOut(grid_event, current_offset, max_size, norm_data_header);
            }
            else
            {
                if (current_offset < norm_data_header->events_stored)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : GetInterExtendedEventInfo
 *  Description   : This fucntion will return extended information about a
 *                : specific event, not including its timing information.
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header
 *                :     - pointer to locked normal event block
 *                : EXTENDED_EVENT_INFO *event_info
 *                :     - sructure to copy information into
 *                : USHORT event_id
 *                :     - id of the required event
 *
 *  Changes       : event_description
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetInterExtendedEventInfo(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                            EXTENDED_EVENT_INFO *event_info,
                            USHORT event_id)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL,  *actual_event = NULL;

    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;

    UBYTE max_size; /* only used to satisfy GetEventSynopsis() */

    USHORT event_count;

    /* find the actual offset of the event using the event id */

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start != NULL)
            {
                if(events_start[event_offset].evt.event_id == event_id)
                {
                    actual_event = &events_start[event_offset];
                    break;
                }
                event_offset = events_start[event_offset].next_event;
            }
        }
    }

   if(actual_event != NULL)
   {
       if(actual_event->evt.synopsis != EIT_DATA_INVALID)
       {
           max_size = event_info->event_synopsis_length;
           GetInterEventSynopsis(inter_data_header,
                            actual_event,
                            event_info->event_synopsis,
                            event_info->event_synopsis_length,
                            &max_size);
           event_info->event_synopsis_length = max_size;
       }

       GetInterEventName(inter_data_header,
                          actual_event,
                          event_info->event_title,
                          event_info->event_title_length);

       event_info->event_genre = actual_event->evt.genre;
       event_info->event_content = actual_event->evt.content;
       event_info->event_rating = (UBYTE)(actual_event->evt.duration_rating & DIS_RATING_MASK);

       status = OK;
   }

   return(status);


}

/*******************************************************************************
 *
 *  Function Name : GetExtendedEventInfo
 *  Description   : This fucntion will return extended information about a
 *                : specific event, not including its timing information.
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data_header
 *                :     - pointer to locked normal event block
 *                : EXTENDED_EVENT_INFO *event_info
 *                :     - sructure to copy information into
 *                : USHORT event_id
 *                :     - id of the required event
 *
 *  Changes       : event_description
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetExtendedEventInfo(EIT_NORM_DATA_HEADER *norm_data_header,
                            EXTENDED_EVENT_INFO *event_info,
                            USHORT event_id)
{
    EIT_EVT_NORM *events_start = NULL;
    EIT_EVT_NORM *actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT actual_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;
    UBYTE max_size; /* only used to satisfy GetEventSynopsis() */

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if((events_start != NULL) && (events_start[event_offset].event_id == event_id))
        {
            actual_event = &events_start[event_offset];
            actual_offset = event_offset;

            /*
             * determine the day offset from the event offset,
             * work backwards throught the array
             */
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }

            break;
        }

        event_offset++;
    }

    if((current_day != EIT_DATA_INVALID) &&
       (actual_event != NULL))
    {
        if(actual_event->synopsis != EIT_DATA_INVALID)
        {
            max_size = event_info->event_synopsis_length;
            GetEventSynopsis(norm_data_header,
                             current_day,
                             actual_offset,
                             event_info->event_synopsis,
                             event_info->event_synopsis_length,
                             &max_size);
            event_info->event_synopsis_length = max_size;
        }

        (void)GetEventName(norm_data_header,
                           actual_offset,
                           event_info->event_title,
                           event_info->event_title_length);

        event_info->event_genre = actual_event->genre;
        event_info->event_content = actual_event->content;
        event_info->event_rating = (UBYTE)(actual_event->duration_rating & DIS_RATING_MASK);

        status = OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetEventByEventId
 *  Description   : This fucntion will return information about a
 *                : specific event
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data_header
 *                :     - pointer to locked normal event block
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                :     - sructure to copy information into
 *                : USHORT event_id
 *                :     - id of the required event
 *                :UBYTE max_size
 *                      - maximum event name length
 *
 *  Changes       : event_description
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetEventByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
                         GENRE_SCH_GRID_EVENT *event_info,
                         USHORT event_id,
                         UBYTE max_size)
{
    EIT_EVT_NORM *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if((events_start != NULL) && (events_start[event_offset].event_id == event_id))
        {
            /*
             * determine the day offset from the event offset,
             * work backwards throught the array
             */
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }

            break;
        }

        event_offset++;
    }

    if(current_day != EIT_DATA_INVALID)
    {
        event_info->event_start_day += current_day;
        CopyNormEventOut(event_info,
                         event_offset,
                         max_size,
                         norm_data_header);
        status = OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetInterEventByEventId
 *  Description   : This fucntion will return information about a
 *                : specific event
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header
 *                :     - pointer to locked normal event block
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                :     - sructure to copy information into
 *                : USHORT event_id
 *                :     - id of the required event
 *                :UBYTE max_size
 *                      - maximum event name length
 *
 *  Changes       : event_description
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetInterEventByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                              GENRE_SCH_GRID_EVENT *event_info,
                              USHORT event_id,
                              UBYTE max_size)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL,  *actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start != NULL)
            {
                if(events_start[event_offset].evt.event_id == event_id)
                {
                    actual_event = &events_start[event_offset];
                    break;
                }
                event_offset = events_start[event_offset].next_event;
            }
        }

        if(actual_event != NULL)
        {
            event_info->event_start_day += actual_event->start_day;
            CopyInterEventOut(event_info,
                              actual_event,
                              max_size,
                              inter_data_header);
            status = OK;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CheckAndGetInbandEventByEventId
 *  Description   : This fucntion will return information about a
 *                : specific event
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data_header
 *                :     - pointer to locked normal event block
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                :     - structure to copy information into
 *                : USHORT event_id
 *                :     - id of the required event
 *                : BOOLEAN *last_event_flag
 *                :     - to indicate event_info is updated with last event in cache
 *                        if requested event not available in cache
 *  Changes       : event_description
 *  Returns       : status
 *
 ******************************************************************************/
STATUS CheckAndGetInbandEventByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
                         GENRE_SCH_GRID_EVENT *event_info,
                         USHORT event_id,BOOLEAN *last_event_flag)
{
    EIT_EVT_NORM *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;
    EIT_EVT_NORM *last_event = NULL;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if((events_start != NULL) && (events_start[event_offset].event_id == event_id))
        {
            /*
             * determine the day offset from the event offset,
             * work backwards throught the array
             */
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }

            break;
        }

        event_offset++;
    }

    if(current_day != EIT_DATA_INVALID)
    {
        event_info->event_start_day += current_day;

        CopyNormEventOut(event_info,
                         event_offset,
                         MAX_DVB_TITLE,
                         norm_data_header);
        status = OK;
    }
    /* If requested event not available in cache, Update event_info
           structure with last event in cache so that
           caller can find if the event was part of OOB schedule */
    else
    {
        if(events_start != NULL)
        {
            last_event = &events_start[event_offset - 1]; /* ULive01483248 */
            event_info->event_start_day += current_day;

            event_info->event_start_time = last_event->start_time;
            event_info->event_start_time     *= DIS_START_TIME_OFFSET;

            event_info->event_duration   = (((ULONG)last_event->duration_rating) >> DIS_DURATION_SHIFT);
            event_info->event_duration  *= DIS_DURATION_OFFSET;
            *last_event_flag = TRUE;
        }
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : CheckAndGetInbandInterEventByEventId
 *  Description   : This fucntion will return information about a
 *                : specific event
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header
 *                :     - pointer to locked normal event block
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                :     - sructure to copy information into
 *                : USHORT event_id
 *                :     - id of the required event
 *                : BOOLEAN *last_event_flag
 *                :     - to indicate event_info is updated with last event in cache
 *                        if requested event not available in intermediate cache
 *  Changes       : event_description
 *  Returns       : status
 *
 ******************************************************************************/
STATUS CheckAndGetInbandInterEventByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                              GENRE_SCH_GRID_EVENT *event_info,
                              USHORT event_id,BOOLEAN *last_event_flag)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL,  *actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;
    EIT_NORM_INTERMEDIATE  *last_event = NULL;

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start != NULL)
            {
                if(events_start[event_offset].evt.event_id == event_id)
                {
                    actual_event = &events_start[event_offset];
                    break;
                }
                last_event = &events_start[event_offset]; /* ULive01474843 */
                event_offset = events_start[event_offset].next_event;
            }
        }

        if(actual_event != NULL)
        {
            event_info->event_start_day += actual_event->start_day;

            CopyInterEventOut(event_info,
                              actual_event,
                              MAX_DVB_TITLE,
                              inter_data_header);
            status = OK;
        }
        /* If requested event not available in cache, Update event_info
           structure with last event in cache so that
           caller can find if the event was part of OOB schedule */
        else
        {
            if(events_start != NULL && last_event != NULL)
            {
                event_info->event_start_day += last_event->start_day;

                event_info->event_start_time = last_event->evt.start_time;
                event_info->event_start_time     *= DIS_START_TIME_OFFSET;

                event_info->event_duration   = (((ULONG)last_event->evt.duration_rating) >> DIS_DURATION_SHIFT);
                event_info->event_duration  *= DIS_DURATION_OFFSET;
                *last_event_flag = TRUE;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CheckAndGetInbandEventExInfoByEvId
 *  Description   : This fucntion will return complete information including
 *                : synopsis and crid about a specific event
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data_header
 *                :     - pointer to locked normal event block
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                :     - structure to copy information into
 *                : USHORT event_id
 *                :     - id of the required event
 *                : BOOLEAN *last_event_flag
 *                :     - to indicate event_info is updated with last event in cache
 *                        if requested event not available in cache
 *                : USHORT info_req_flag
 *                      - flag indicating if we need to copy synopsis and CRID info for the event
 *  Changes       : event_description
 *  Returns       : status
 *
 ******************************************************************************/
STATUS CheckAndGetInbandEventExInfoByEvId(EIT_NORM_DATA_HEADER *norm_data_header,
                         GRID_EVENT_INFO *event_info,
                         USHORT event_id,BOOLEAN *last_event_flag, USHORT info_req_flag)
{
    EIT_EVT_NORM *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;
    EIT_EVT_NORM *last_event = NULL;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if((events_start != NULL) && (events_start[event_offset].event_id == event_id))
        {
            /*
             * determine the day offset from the event offset,
             * work backwards throught the array
             */
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }

            break;
        }

        event_offset++;
    }

    if(current_day != EIT_DATA_INVALID)
    {
        event_info->start_date_time.mjd += current_day;

        GridWindowCopyNormEventOut(event_info,
                        current_day,
                         event_offset,
                         MAX_DVB_TITLE,
                         MAX_DVB_SYNOPSIS,
                         norm_data_header,
                         info_req_flag);

        status = OK;
    }
    /* If requested event not available in cache, Update event_info
       structure with last event in cache so that
       caller can find if the event was part of OOB schedule */
    else
    {
        if(events_start != NULL)
        {
            last_event = &events_start[event_offset - 1]; /* ULive01483248 */
            event_info->start_date_time.mjd += current_day;

            event_info->start_date_time.mutc = last_event->start_time;
            event_info->start_date_time.mutc     *= DIS_START_TIME_OFFSET;

            event_info->event_duration   = (((ULONG)last_event->duration_rating) >> DIS_DURATION_SHIFT);
            event_info->event_duration  *= DIS_DURATION_OFFSET;
            *last_event_flag = TRUE;
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CheckAndGetInbandInterEventExInfoByEvId
 *  Description   : This fucntion will return complete information including
 *                : synopsis and crid about a specific event
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header
 *                :     - pointer to locked normal event block
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                :     - sructure to copy information into
 *                : USHORT event_id
 *                :     - id of the required event
 *                : BOOLEAN *last_event_flag
 *                :     - to indicate event_info is updated with last event in cache
 *                        if requested event not available in cache
 *                : USHORT info_req_flag
 *                      - flag indicating if we need to copy synopsis and CRID info for the event
 *  Changes       : event_description
 *  Returns       : status
 *
 ******************************************************************************/
STATUS CheckAndGetInbandInterEventExInfoByEvId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                              GRID_EVENT_INFO *event_info,
                              USHORT event_id,BOOLEAN *last_event_flag, USHORT info_req_flag)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL, *actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;
    EIT_NORM_INTERMEDIATE  *last_event = NULL;


    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start != NULL)
            {
                if(events_start[event_offset].evt.event_id == event_id)
                {
                    actual_event = &events_start[event_offset];
                    break;
                }

                last_event = &events_start[event_offset]; /* ULive01483248 */
                event_offset = events_start[event_offset].next_event;
            }
        }

        if(actual_event != NULL)
        {
            event_info->start_date_time.mjd += actual_event->start_day;

            GridWindowCopyInterEventOut(event_info, actual_event,
                                        MAX_DVB_TITLE, MAX_DVB_SYNOPSIS,
                                        inter_data_header,
                                        info_req_flag);

            status = OK;
        }
        /* If requested event not available in cache, Update event_info
           structure with last event in cache so that
           caller can find if the event was part of OOB schedule */
        else
        {
            if(events_start != NULL && last_event != NULL)
            {
                event_info->start_date_time.mjd += last_event->start_day;

                event_info->start_date_time.mutc = last_event->evt.start_time;
                event_info->start_date_time.mutc *= DIS_START_TIME_OFFSET;

                event_info->event_duration   = (((ULONG)last_event->evt.duration_rating) >> DIS_DURATION_SHIFT);
                event_info->event_duration  *= DIS_DURATION_OFFSET;
                *last_event_flag = TRUE;
            }
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetEventSynopsis
 *  Description   : This fucntion will return the synopsis of a given event
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data_header
 *                :     - pointer to locked normal event block
 *                : USHORT day
 *                :     - day of event we are interested in
 *                : USHORT offset
 *                :     - event offset
 *                : UBYTE *p_synopsis
 *                :     - pointer to the buffer to store synopsis information to
 *                : USHORT synopsis_length
 *                :     - length of buffer to hold synopsis information
 *                : UBYTE *max_size
 *                :     In  - max size of output buffer
 *                :     Out - returns actual size of string copied
 *
 *  Changes       : p_synopsis
 *  Returns       : None
 *
 ******************************************************************************/
static void GetEventSynopsis(EIT_NORM_DATA_HEADER *norm_data_header,
                             USHORT day,
                             USHORT offset,
                             UBYTE *p_synopsis,
                             USHORT synopsis_length,
                             UBYTE *max_size)
{
    EIT_SYNOPSIS_HEADER *synopsis_header = NULL;
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    TAG synopsis_tag = norm_data_header->day_synopsis[day];
    USHORT string_length = 0;
    UBYTE *extended_info;
    USHORT extended_info_length = 0;
    UBYTE *strings_start;
    USHORT next_day_event_offset;

    /* This variable is just to satisfy the CopyAndExpand function */
    USHORT loc_max_size = (USHORT)(*max_size);

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[offset];

    /* get the synopsis information */
    if((actual_event != NULL) &&
       (actual_event->synopsis != EIT_DATA_INVALID) &&
       (p_synopsis != NULL) &&
       (synopsis_length > 0))
    {
        next_day_event_offset = EIT_DATA_INVALID;
        /* lock the synopsis data */
        if(CMIMemoryLock(synopsis_tag,
                         (void**)&synopsis_header) == OK)
        {
            if(actual_event->synopsis & EIT_STRING_COMPRESSED)
            {
                /*
                 * the synopsis string is compressed, uncompress it
                 * to the event info structure
                 */
                 CopyAndExpand((((UBYTE*)synopsis_header) + NUM(actual_event->synopsis)),
                               p_synopsis,
                               (USHORT)synopsis_length,
                               &loc_max_size);
                 *max_size = (UBYTE)loc_max_size;
            }
            else
            {
                /*
                 * copy uncompressed string
                 * the length is difference between offset of this
                 * string and next valid event name string
                 */

                /* get next valid synopsis offset */
                offset++;

                while(day < 3)
                {
                    day++;
                    if (norm_data_header->day_first_event[day] != EIT_DATA_INVALID)
                    {
                        next_day_event_offset = norm_data_header->day_first_event[day];
                        break;
                    }
                }

                while((offset < next_day_event_offset) &&
                      (offset < norm_data_header->events_stored))
                {
                    if ((events_start[offset].synopsis) != EIT_DATA_INVALID)
                    {
                        /*
                         * we have found the next event in this day offset so we
                         * can take the length as the difference between the two
                         * synopsie
                         * - we do the subtraction just before the copy
                         */
                        string_length = NUM(events_start[offset].synopsis);
                        break;
                    }
                    offset++;
                }

                /*
                 * check if we have reached the end of the days events
                 */
                if ((offset == next_day_event_offset) ||
                    (offset == norm_data_header->events_stored))
                {
                    /* we have reached the end of the days events, so lets take the
                     * synopsis length as the difference between ther current synopsis
                     * position and the end fo the data chunk.
                     * - we do the subtraction just before the copy
                     */
                    string_length = synopsis_header->chunk_size;
                }

                /* calculate the final synopsis length */
                if(string_length != 0)
                {
                    string_length -= NUM(actual_event->synopsis);

                    /* Read the extended event info length stored along with name tag */
                    strings_start = (UBYTE*)(&(events_start[norm_data_header->events_stored]));
                    if(actual_event->extended_info != EIT_DATA_INVALID)
                    {
                        if (ExtendedOffsetInExInfo(&(strings_start[NUM(actual_event->extended_info)]),
                                               &extended_info) == OK)
                        {
                            extended_info_length = GET_16BITS(extended_info);
                            string_length -= NUM(extended_info_length);
                        }
                    }

                    CopyTextOut(string_length,
                                &loc_max_size,
                                p_synopsis,
                                ((UBYTE*)synopsis_header) + actual_event->synopsis);
                    *max_size = (UBYTE)loc_max_size;
                }
            }

            /* we are finished with the synopsis chunk so we can unlock it */
            CMIMemoryUnlock(synopsis_tag);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetInterEventSynopsis
 *  Description   : This fucntion will return the synopsis of a given event
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *norm_data_header
 *                :     - pointer to locked intermedaite event block
 *                : EIT_NORM_INTERMEDIATE *event
 *                      - pointer to intermediate event we are interested in
 *                : UBYTE *p_synopsis
 *                :     - pointer to the buffer to store synopsis information to
 *                : USHORT synopsis_length
 *                :     - length of buffer to hold synopsis information
 *                : UBYTE *max_size
 *                :     In  - max size of output buffer
 *                :     Out - returns actual size of string copied
 *
 *  Changes       : p_synopsis
 *  Returns       : None
 *
 ******************************************************************************/
static void GetInterEventSynopsis(EIT_INTERMEDIATE_DATA_HEADER* inter_data_header,
                                  EIT_NORM_INTERMEDIATE *event,
                                  UBYTE *p_synopsis,
                                  USHORT synopsis_length,
                                  UBYTE *max_size)
{
    EIT_INTERMEDIATE_SYNOPSIS_HEADER *synopsis_header;
   /* This variable is just to satisfy the CopyTextOut function */
    USHORT loc_max_size = (USHORT)(*max_size);

   synopsis_length = synopsis_length;   /*To remove PCLint 715*/

    if ((inter_data_header != NULL) &&
        (event != NULL) &&
        (p_synopsis != NULL) &&
        (max_size != NULL))
    {
        if ((event->evt.synopsis != EIT_DATA_INVALID) &&
            (inter_data_header->day_synopsis[event->start_day]->tag != NULL))
        {
            if (CMIMemoryLock(inter_data_header->day_synopsis[event->start_day]->tag, (void**)&synopsis_header) == OK)
            {
                CopyTextOut(event->synopsis_length,
                            &loc_max_size,
                            p_synopsis,
                            &((UBYTE*)synopsis_header)[event->evt.synopsis]);
                *max_size = (UBYTE)loc_max_size;

                CMIMemoryUnlock(inter_data_header->day_synopsis[event->start_day]->tag);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : NameOffsetInExInfo
 *  Description   : This fucntion will return the length of the data stored
 *                  corresponding to each event such as the PUSH,SERIES_LINK,
 *                  REPEAT_INFO etc.
 *
 *  Parameters    : Pointer to the start of the name for that particular event in
 *                  the memory chunk of events.
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
USHORT NameOffsetInExInfo(UBYTE *extended_info)
{
    USHORT bytes_processed = 0;
     UBYTE content_tag;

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
         bytes_processed = bytes_processed + (MIN_BYTES_PUSH_DATA * (UBYTE)extended_info[bytes_processed]);
         bytes_processed += 1;
     }

     if(content_tag & PULL_MASK)
     {
         bytes_processed = bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)extended_info[bytes_processed]);
         bytes_processed += 1;
     }

    if (content_tag & REPEAT_INFO_MASK)
    {
        bytes_processed = bytes_processed + (MAX_REPEAT_INFO_LENGTH * (UBYTE)extended_info[bytes_processed]);
        bytes_processed+=1;
    }

    if (content_tag & EXTENDED_INFO_MASK)
    {
        bytes_processed += 2;
    }

    if (content_tag & BDL_INFO_MASK)
    {
        bytes_processed += MAX_BDL_INFO_LENGTH;
    }

    /*ULive01257469-Implementation of catchup for PDL3*/
    if (content_tag & RECORD_REPLAY_INFO_MASK)
    {
        bytes_processed += MAX_RECORD_REPLAY_INFO_LENGTH;
    }

    return bytes_processed;
}

/********************************************************************************************
 *
 *  Function Name : ExtendedOffsetInExInfo
 *  Description   : This fucntion will return the length of the extended info
 *                  stored along with extra data in the name chunk of the event.
 *                  It is the responsibility of the caller to validate the offset for which this
 *                  function is being called. If the offset is wrong, invalid, then it leads
 *                  to unpredictable behaviour of the box. The box might crash also.
 *
 *  Parameters    : Pointer to the start of the name for that particular event in
 *                  the memory chunk of events.
 *
 *  Changes       :
 *  Returns       :
 *
 ********************************************************************************************/
STATUS ExtendedOffsetInExInfo(UBYTE *extended_info, UBYTE **extended_info_length)
{
   STATUS status = NOT_OK;
   USHORT bytes_processed = 0;
   UBYTE content_tag;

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
       bytes_processed = bytes_processed + (MIN_BYTES_PUSH_DATA * (UBYTE)extended_info[bytes_processed]);
       bytes_processed += 1;
   }

   if(content_tag & PULL_MASK)
   {
       bytes_processed = bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)extended_info[bytes_processed]);
       bytes_processed += 1;
   }

   if (content_tag & REPEAT_INFO_MASK)
   {
       bytes_processed = bytes_processed + (MAX_REPEAT_INFO_LENGTH * (UBYTE)extended_info[bytes_processed]);
       bytes_processed += 1;
   }

   if (content_tag & EXTENDED_INFO_MASK)
   {
       *extended_info_length = (&extended_info[bytes_processed]);
       status = OK;
   }
   return (status);
}
/*******************************************************************************
 *
 *  Function Name : GetEventName
 *  Description   : This fucntion will return the name a given event
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data_header
 *                :     - pointer to locked normal event block
 *                : USHORT offset
 *                :     - event offset
 *                : UBYTE *p_name
 *                :     - pointer to the buffer to store event name information to
 *                : USHORT name_length
 *                :     - length of buffer to hold name information
 *
 *  Changes       : p_name
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetEventName(EIT_NORM_DATA_HEADER *norm_data_header,
                           USHORT offset,
                           UBYTE *p_name,
                           USHORT name_length)
{
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    UBYTE *extended_info_strings_start;
    STATUS status = OK;
    USHORT string_length = 0,name_offset=0;
    USHORT temp_len;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[offset];
    extended_info_strings_start = (UBYTE*)(&events_start[norm_data_header->events_stored]);

    /* now get the name information */
    if((actual_event != NULL) &&
       (actual_event->extended_info != EIT_DATA_INVALID) &&
       (p_name != NULL) &&
       (name_length > 0))
    {
        temp_len = name_length;

        if(actual_event->extended_info & EIT_STRING_COMPRESSED)
        {
            /*
             * the event name string is compressed, uncompress it
             * to the event info structure
             */
            name_offset = NameOffsetInExInfo(&(extended_info_strings_start[actual_event->extended_info & 0x7fff]));
            if(CopyAndExpand(&extended_info_strings_start[NUM(actual_event->extended_info) + name_offset],
                             p_name,
                             name_length,
                             &temp_len) != OK)
            {
                status = NOT_OK;
            }
        }
        else
        {
            /*
             * copy uncompressed string
             * the length is difference between offset of this
             * string and next valid event name string
             */

            /* get next valid name offset */
            offset++;

            while(offset < norm_data_header->events_stored)
            {
                if(events_start[offset].extended_info != EIT_DATA_INVALID)
                {
                    /*
                     * we have found the next event in this day offset so we
                     * can take the length as the difference between the two
                     * synopsie
                     * - we do the subtraction just before the copy
                     */
                    string_length = NUM(events_start[offset].extended_info);
                    break;
                }
                offset++;
            }

            /*
             * check if we have reached the end of the days events
             */
            if(offset == norm_data_header->events_stored)
            {
                /* we have reached the end of the names pool, so lets take the
                 * name length as the difference between the current name
                 * position and the end of the pool.
                 * - we do the subtraction just before the copy
                 */
                string_length = norm_data_header->string_space;
            }

            /* calculate the actual string length */
            if(string_length != 0)
            {
                string_length -= NUM(actual_event->extended_info);
                name_offset = NameOffsetInExInfo(&(extended_info_strings_start[actual_event->extended_info]));
                CopyTextOut(string_length - name_offset,
                            &temp_len,
                            p_name,
                            &extended_info_strings_start[actual_event->extended_info + name_offset]);
            }

            if(temp_len == 0)
            {
                status = NOT_OK;
            }
        }
    }
    else
    {
        status = NOT_OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetEventName
 *  Description   : This fucntion will return the name a given event
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_header
 *                :     - pointer to locked intermediate event block
 *                : EIT_NORM_INTERMEDIATE *event - pointer to intermediate event
 *                : UBYTE *p_name
 *                :     - pointer to the buffer to store event name information to
 *                : USHORT name_length
 *                :     - length of buffer to hold name information
 *
 *  Changes       : p_name
 *  Returns       :
 *
 ******************************************************************************/
void GetInterEventName(EIT_INTERMEDIATE_DATA_HEADER *inter_header,
                              EIT_NORM_INTERMEDIATE *event,
                              UBYTE *p_name,
                              USHORT name_length)
{
    USHORT max_size;
    USHORT name_offset;

    if ((event->extended_info_length > 0) &&
        (p_name != NULL) &&
        (name_length > 0) &&
        (event != NULL) &&
        (inter_header != NULL))
    {
        max_size = name_length;

        if (event->evt.extended_info != EIT_DATA_INVALID)
        {
            name_offset = NameOffsetInExInfo(&((UBYTE*)inter_header)[inter_header->chunk_size - event->evt.extended_info]);
            CopyTextOut(event->extended_info_length - name_offset,
                        &max_size,
                        p_name,
                        &((UBYTE*)inter_header)[(inter_header->chunk_size - event->evt.extended_info) + name_offset]);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : DistillSection
 *  Description   : Accepts raw DVB EIT SC sections and condenses the information
 *                  into memory blocks allocated with the CMM. Also attempts to
 *                  compress the name / synopsis strings.
 *
 *  Parameters    : access - initialised DB_ACCESS_CONTROL structure, contains
 *                           subtable we are working on
 *                           table parent of the subtable
 *                           start_date used as a return parameter
 *                           day_offset 0 - 3 for the subtable
 *
 *                  section - pointer to the section data - Not SECTION structure
 *
 *  Changes       : access->start_date
 *  Returns       : OK, otherwise ERROR - only if we fail to allocate memory for events when
 *                  we see the 1st section for a subtable
 *
 ******************************************************************************/
#ifdef ENABLE_EMD_SUPPORT

STATUS DistillSection (DB_ACCESS_CONTROL *access, UBYTE *section, USHORT acquisition_state)

#else /* !ENABLE_EMD_SUPPORT */

STATUS DistillSection (DB_ACCESS_CONTROL *access, UBYTE *section)

#endif /* ENABLE_EMD_SUPPORT */
{
    STATUS                  status = OK;
    SCH_TEMP_EVENT_STORAGE  event_info;
    EIT_EVT_NORM            normal_event;
    USHORT                  bytes_proc;
    USHORT                  end_of_event;
    UBYTE                   event_type;
    ULONG                   data_specifier;
    BOOLEAN                 NDS_private_data_specifier = FALSE;
    UBYTE *                 content_data;
    USHORT                  content_length;
    UBYTE                   repeat_data[TOTAL_MAX_REPEAT_INFO_LENGTH];
    USHORT                  repeat_data_length;
    BOOLEAN                 preferred_extended_descriptor;
    USHORT                  total_extended_length;
    UBYTE *                 bdl_data;
    USHORT                  bdl_length;
    UBYTE  *                xtv_record_replay_info;
    USHORT                  record_replay_info_length;
    NDS_TIME                current_nds_time;
    ULONG                   isolang;
#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
    BOOLEAN irdeto_serial_link_event = FALSE;
    BOOLEAN is_series_event = FALSE;
    USHORT bits_processed = 0;
    USHORT serial_link_event_cnt = 0;
    UBYTE series_link_event_name[DIS_MAX_DVB_STRING_LENGTH + DIS_MAX_DELIMITER_LENGTH] = { 0 };
    IRDETO_SERIAL_LINK irdeto_serial_link_info = { 0 };
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

#ifdef ENABLE_NVOD_SUPPORT
    NVOD_REF_EVENT_INFO ref_event_info = {0};
    EIT_EVT_NVOD nvod_event;
    USHORT original_network_id;
#endif /* ENABLE_NVOD_SUPPORT */

#ifdef EPG_INFO_BITS
    UBYTE epg_info_index=0;
#endif /* #ifdef EPG_INFO_BITS */
#ifdef DVB_EXTENDED_INFO_SUPPORT
    UBYTE required_desc_number = 0;
#ifdef DVB_ITEM_DESC_SUPPORT
    UBYTE text_desc_num = 0;
#endif
#endif /* #ifdef DVB_EXTENDED_INFO_SUPPORT */
#if defined(STORE_EITSC_ONLY_IN_CDB)
    CDB_NORMAL_EVENT_INFO cdb_eit_norm = {0};
#endif
    NDS_TIME event_end_day_nds_time;


    const ULONG end_of_section = (((((section [1] & (ULONG)SI_LOWER_NIBBLE_MASK ) *
                                   (ULONG)BYTE_OFFSET) + section [2]) - LEN_CRC) + LEN_SEC_START);

#ifdef ENABLE_NVOD_SUPPORT
    original_network_id = (USHORT)(section [10] * BYTE_OFFSET + section [11]);
#endif /* ENABLE_NVOD_SUPPORT */

#ifdef ENABLE_EMD_SUPPORT
    if((end_of_section > SIZE_EMPTY_EIT_SECTION) &&
      (OK == Validate_And_AddSectionCRCInfoToDB(section, acquisition_state)))
#endif
    {
        bytes_proc = SIZE_EMPTY_EIT_SECTION;

        while(bytes_proc < end_of_section)
        {
            /* initialise event_info - used for both normal and NVOD events */
            event_info.event_id = 0;
            event_info.start_time = 0;
            event_info.ca_priv1 = 0;
            event_info.ca_priv0 = 0;
            event_info.rating = 0;
            event_info.duration = 0;
            event_info.pref.name = NULL;
            event_info.pref.name_length = 0;
            event_info.pref.synopsis = NULL;
            event_info.pref.synopsis_length = 0;
            event_info.def.name = NULL;
            event_info.def.name_length = 0;
            event_info.def.synopsis = NULL;
            event_info.def.synopsis_length = 0;
            event_info.preftype = &event_info.def;
            event_info.genre = 0;
            event_info.content = 0;
#if defined(ENABLE_SARFT_SUPPORT) || defined(ENABLE_EMD_SUPPORT)
            event_info.free_ca_mode = 0;
#endif /* defined(ENABLE_SARFT_SUPPORT) || defined(ENABLE_EMD_SUPPORT) */
            content_data = NULL ;
            content_length = 0;
            repeat_data_length = 0;
            preferred_extended_descriptor = FALSE;
            total_extended_length = 0;

#ifdef DVB_EXTENDED_INFO_SUPPORT
#ifdef DVB_ITEM_DESC_SUPPORT
            text_desc_num = 0;
#endif
            memset(dvb_extended_info_buffer, 0x00 , MAX_DVB_EXTENDED_EVENT_INFO_LENGTH);
#else
            dvb_extended_info_buffer[0] = 0;
#endif

            bdl_data = NULL;
            bdl_length = 0;

            xtv_record_replay_info = NULL;
            record_replay_info_length = 0;

#ifdef EPG_INFO_BITS
            memset(event_info.epg_info, '\0', MAX_NUM_EPG_INFO_BYTES);
#endif
#ifdef OPPV_IDENTIFIER
            memset(event_info.content_identifier.oppv_content_identifier, '\0', sizeof(CONTENT_IDENTIFIER));
#endif

            /* Retrieve the event id from the loop header. */
            event_info.event_id = (USHORT)((section[bytes_proc] * BYTE_OFFSET) +
                                  section [bytes_proc + 1]);
            event_info.start_day = (USHORT)(((section[bytes_proc + 2] * BYTE_OFFSET) +
                                   section [bytes_proc + 3]));
            bytes_proc += 4;

    /*CQ773470*/
#ifdef STORE_EITSC_ONLY_IN_CDB
            event_info.start_time = (ULONG)
                                (BcdTimeToBinary((ULONG)((section [bytes_proc] * (ULONG)SHORT_OFFSET)
                                + (section [bytes_proc + 1] * (ULONG)BYTE_OFFSET)
                                + (section [bytes_proc + 2]))));
#else

            event_info.start_time = (USHORT)
                                (BcdTimeToBinary((ULONG)((section [bytes_proc] * (ULONG)SHORT_OFFSET)
                                + (section [bytes_proc + 1] * (ULONG)BYTE_OFFSET)
                                + (section [bytes_proc + 2]))) / DIS_START_TIME_OFFSET);

#endif
            event_info.duration = BcdTimeToBinary((ULONG)
                                ((section [bytes_proc +3] * (ULONG)SHORT_OFFSET)
                                + (section [bytes_proc + 4] * (ULONG)BYTE_OFFSET)
                                + (section [bytes_proc + 5])));
            bytes_proc += 6;

            /* return subtable start_day in access structure if not initialised yet */
            if ((access->start_date == 0) && (event_info.start_day != 0))
            {
                GetUtcNdsCurrentTime(&current_nds_time);
#ifdef GMT_MINUS_OFFSET
                if (event_info.start_day >= (current_nds_time.mjd-1))
                {
                    access->start_date = (USHORT)(event_info.start_day - access->day_offset);
                }
#else
                if (event_info.start_day >= current_nds_time.mjd)
                {
                    access->start_date = (USHORT)(event_info.start_day - access->day_offset);
                }
                else
                {
                    event_end_day_nds_time.mjd = event_info.start_day;
                    event_end_day_nds_time.mutc = event_info.start_time;
                    (void)AddSecondsToNdsTime(&event_end_day_nds_time, event_info.duration);
                    if((event_info.start_day < current_nds_time.mjd) &&           /* Event start day is in past day */
                       (event_end_day_nds_time.mjd >= current_nds_time.mjd)&&     /* Event end day is in current day or future day */
                       ((event_end_day_nds_time.mjd - current_nds_time.mjd) < 4)) /* Event ends within first four days */
                    {
                        /* This is first section in this service which has event cross over event, update the subtable start day as current day */
                        access->start_date = current_nds_time.mjd;
                    }
                }
#endif
            }
#if defined(ENABLE_SARFT_SUPPORT) || defined(ENABLE_EMD_SUPPORT)
            event_info.free_ca_mode = ((section[bytes_proc] & 0x10) >> 4);
#endif /* defined(ENABLE_SARFT_SUPPORT) || defined(ENABLE_EMD_SUPPORT) */

            end_of_event = ((((section[bytes_proc] & 0x0FUL) * (ULONG)BYTE_OFFSET) +
                                section [bytes_proc + 1]) + (bytes_proc + 2));
            bytes_proc += 2;

            event_type = EVENT_TYPE_NONE;
            if(end_of_event > bytes_proc)
            {
                ULONG new_bytes_proc = bytes_proc;
                event_type = EVENT_TYPE_NORMAL;
                while (new_bytes_proc < end_of_event)
                {
                    if(section [new_bytes_proc++] == (UBYTE)DT_TIME_SHIFTED_EVENT)
                    {
                        event_type = EVENT_TYPE_NVOD;
                        break;
                    }
                    new_bytes_proc += (section[new_bytes_proc] + 1UL); /* descriptor_length */
                }
            }

#ifdef ENABLE_NVOD_SUPPORT
            if(event_type == EVENT_TYPE_NVOD)
            {
                while (bytes_proc < end_of_event)
                {
                    const UBYTE descriptor_tag = section [bytes_proc];
                    const UBYTE descriptor_length = section [bytes_proc + 1];

                    switch (descriptor_tag)
                    {
                        case DT_TIME_SHIFTED_EVENT:
                            ref_event_info.service_id = (USHORT)(section [bytes_proc + 2] *
                                                        BYTE_OFFSET + section [bytes_proc + 3]);
                            ref_event_info.event_id = (USHORT)(section [bytes_proc + 4] *
                                                      BYTE_OFFSET + section [bytes_proc + 5]);
                        break;
                        case DT_CA_PRIVATE:
                            event_info.ca_priv0 = section [bytes_proc + 2];
                            if (descriptor_length >= 2)
                            {
                                event_info.ca_priv1 = section [bytes_proc + 3];
                            }
                        break;
                        default:
                        break;
                    }
                    /* Advance bytes_proc to end of descriptor. */
                    bytes_proc += (2UL + descriptor_length);
                }

                ref_event_info.original_network_id = original_network_id;

                /* setup NVOD event */
                nvod_event.ref_service_id = ref_event_info.service_id;
                nvod_event.ref_event_id = ref_event_info.event_id;
                nvod_event.start_time = event_info.start_time;
                nvod_event.event_id = event_info.event_id;
                nvod_event.ca_priv0 = event_info.ca_priv0;
                nvod_event.ca_priv1 = event_info.ca_priv1;
#if (defined(NORTH_AMERICAN_CABLE) ||defined(NO_DURATION_ROUNDING))
                nvod_event.duration_rating = (event_info.duration / DIS_DURATION_OFFSET);
#else
                nvod_event.duration_rating = (USHORT)((ULONG)event_info.duration / (ULONG)DIS_DURATION_OFFSET);
#endif
                nvod_event.duration_rating <<= DIS_DURATION_SHIFT;
                nvod_event.duration_rating += (event_info.rating & DIS_RATING_MASK);
                /* assuming that we have found a ref_event_info descriptor */
                nvod_event.next_tss_evt_num = EIT_DATA_INVALID;
                nvod_event.next_tss_evt_data_tag = NULL;

                status = StoreNvodEvent(access, &nvod_event);

                if (status != OK)
                {   /* return an error ONLY if we cannot allocate memory chunk for the 4 days of inter data
                      this should result in the section NOT being set to acquired */
                    return (ERROR);
                }
            }
            else
#endif /* ENABLE_NVOD_SUPPORT */
            {
                if(event_type == EVENT_TYPE_NORMAL) /* Non-NVOD time-shifted event descriptor(s)*/
                {
#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
                    irdeto_serial_link_event = FALSE;
                    is_series_event = FALSE;
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */
                    while (bytes_proc < end_of_event)
                    {
                        ULONG end_of_descriptor;
                        const UBYTE descriptor_tag = section [bytes_proc];
                        const UBYTE descriptor_length = section [bytes_proc + 1];
                        ISO639 section_lang;

                        end_of_descriptor = (ULONG)(2 + bytes_proc + descriptor_length);
                        switch (descriptor_tag)
                        {
                            case DT_SHORT_EVENT:
                                section_lang.lang[0] = (UBYTE)tolower(section[bytes_proc + 2]);
                                section_lang.lang[1] = (UBYTE)tolower(section[bytes_proc + 3]);
                                section_lang.lang[2] = (UBYTE)tolower(section[bytes_proc + 4]);
                                /* try to match pref lang  or alternate lang*/
                                isolang = ((section_lang.lang[0] * (ULONG)SHORT_OFFSET)
                                          + (section_lang.lang[1] * (ULONG)BYTE_OFFSET)
                                          + (section_lang.lang[2]));
                                if ( ( g_preferred_storage.language == isolang )||
                                     ( isAlternateLanguageMatched(g_preferred_storage.language, isolang) == TRUE ) )
                                {
                                    event_info.preftype = &event_info.pref;
                                    event_info.pref.name_length = section [bytes_proc + 5];
                                    event_info.pref.name = &section [bytes_proc + 6];
                                    bytes_proc +=  (6UL + (event_info.pref.name_length));
                                    event_info.pref.synopsis_length = section [bytes_proc];
                                    event_info.pref.synopsis = &section [bytes_proc + 1];
                                }
                                /* if we haven't matched the pref lang try to match default lang (or)
                                   get the first lang in stream if lang is set as {'0','0','0'},
                                   independent of box lang set *//*(event_info.def.name == NULL) && (g_preferred_storage.default_language == DEFAULT_LANG_NULL)*/
                                else
                                {
                                    if((event_info.preftype != &event_info.pref) &&
                                        (event_info.def.name_length == 0) &&
                                        ((g_preferred_storage.default_language == (((section_lang.lang[0] * (ULONG)SHORT_OFFSET)
                                                                                  + (section_lang.lang[1] * (ULONG)BYTE_OFFSET)
                                                                                  + ((ULONG)section_lang.lang[2])))) ||
                                         (g_preferred_storage.default_language == DEFAULT_LANG_NULL)
                                          ))
                                    {
                                        event_info.def.name_length = section [bytes_proc + 5];
                                        event_info.def.name = &section [bytes_proc + 6];
                                        bytes_proc += (6UL + (event_info.def.name_length));
                                        event_info.def.synopsis_length = section [bytes_proc];
                                        event_info.def.synopsis = &section [bytes_proc + 1];
                                    }
                                }
                            break;

#ifdef DVB_EXTENDED_INFO_SUPPORT
                            case DT_EXTENDED_EVENT:
                            {
                                UBYTE extended_info_lang[3], present_desc_number, last_desc_number;
                                UBYTE length_items = 0;
                                UBYTE desc_text_char_length = 0;
#ifdef DVB_ITEM_DESC_SUPPORT
                                UBYTE item_desc[MAX_ITEM_DESC_LENGTH] = {0};
                                USHORT max_size = MAX_DVB_EXTENDED_EVENT_INFO_LENGTH;
#endif
                                bytes_proc += 2;
                                present_desc_number = (section[bytes_proc] & 0xF0) >> 4;
                                last_desc_number = section[bytes_proc] & 0x0F;


                                /* Extract exended langauge info */
                                extended_info_lang[0] = section[bytes_proc + 1];
                                extended_info_lang[1] = section[bytes_proc + 2];
                                extended_info_lang[2] = section[bytes_proc + 3];
                                bytes_proc += 4; /* 1 byte desc number + 3 bytes language */

                                /* Extract length of item char */
                                length_items = section[bytes_proc];

                                /*ULive01299628:Item descriptor support in extended event descriptor*/
#ifdef DVB_ITEM_DESC_SUPPORT
                                if(length_items != 0)
                                {
                                    memcpy((UBYTE*)&item_desc[0],(UBYTE*)&section[bytes_proc + 1],
                                            sizeof(UBYTE) * length_items);
                                }
#endif
                                bytes_proc += ( length_items + 1); /* 1 byte length item + length of items */
                                desc_text_char_length = section[bytes_proc];
                                bytes_proc += 1; /* 1 byte for text_length */

                                EXT_INFO_STORE2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSection", "Extended Info: E:%d; curr_desc:%d; last_desc:%d; Lang:%c%c%c",
                                               event_info.event_id,
                                               present_desc_number,
                                               last_desc_number,
                                               extended_info_lang[0],
                                               extended_info_lang[1],
                                               extended_info_lang[2]));

                                isolang = (( extended_info_lang[0] * (ULONG)SHORT_OFFSET )
                                     + ( extended_info_lang[1] * (ULONG)BYTE_OFFSET )
                                     + (ULONG)(extended_info_lang[2] ));

                                if ( ( g_preferred_storage.language == isolang) ||
                                ( isAlternateLanguageMatched(g_preferred_storage.language, isolang) == TRUE ) )
                                {
                                    /* If the current descriptor language is same as the preferred language,
                                    * we have to store this. */
                                    if (preferred_extended_descriptor == FALSE)
                                    {/*
                                    * "preferred_extended_descriptor" tells us whether we have earlier a
                                    * descriptor of this lang. If not, we have to restart our count of 1024
                                    * characters
                                    */
                                        preferred_extended_descriptor = TRUE;
                                        total_extended_length = 0;
#ifdef DVB_ITEM_DESC_SUPPORT
                                        text_desc_num = 0;
#endif
                                    }
                                    if (required_desc_number == present_desc_number)
                                    {
#ifdef DVB_ITEM_DESC_SUPPORT
                                        /*ULive01299628:Item descriptor support in extended event descriptor*/
                                        if(length_items != 0)
                                        {
                                            text_desc_num ++;
                                            ProcessItemDescEitAndCopy(&item_desc[0], length_items, dvb_extended_info_buffer,
                                                                    &total_extended_length, text_desc_num, max_size);
                                        }
                                        /*When the item desc has the DVB language prefix we should not store the prefix
                                        *again for the text descriptor while storing the extended info*/
                                        if (desc_text_char_length != 0 && text_desc_num != 0)
                                        {
                                            if(section[bytes_proc] == DVB_8859_EXT_PRE)
                                            {
                                                bytes_proc += DVB_EXT_PREFIX_LEN;
                                                desc_text_char_length -= DVB_EXT_PREFIX_LEN;
                                            }
                                            else if((section[bytes_proc] >= DVB_CYRILLIC_PRE) &&
                                                    (section[bytes_proc] <= HIGHEST_DVB_PREFIX))
                                            {
                                                bytes_proc += DVB_PREFIX_LEN;
                                                desc_text_char_length -= DVB_PREFIX_LEN;
                                            }
                                        }
#endif
                                        if(desc_text_char_length != 0)
                                        {
                                            desc_text_char_length = (((total_extended_length + desc_text_char_length) > MAX_DVB_EXTENDED_EVENT_INFO_LENGTH)?
                                                                    ((UBYTE)(MAX_DVB_EXTENDED_EVENT_INFO_LENGTH - total_extended_length)): desc_text_char_length);

                                            /* Copy the data to the "dvb_extended_info_buffer" buffer */
                                            memcpy((UBYTE*)&dvb_extended_info_buffer[total_extended_length],
                                                    (UBYTE*)&section[bytes_proc],
                                                    sizeof(UBYTE) * desc_text_char_length);
                                            total_extended_length += desc_text_char_length;
                                        }
                                        required_desc_number = required_desc_number + 1;
                                    }
                                } /* End if: preferred language */
                                else
                                {   /*
                                    * The lang of the current descriptor is not the preferred one
                                    * and we have not got the preferred language descriptor before
                                    * this. Then, we have to store this descriptor if:
                                    * 1. The lang matches with the default langague.
                                    * 2. The default lang is NULL.
                                    */

                                    if ((preferred_extended_descriptor == FALSE) &&
                                        ((g_preferred_storage.default_language == (((extended_info_lang[0] * (ULONG)SHORT_OFFSET)
                                         + (extended_info_lang[1] * (ULONG)BYTE_OFFSET)
                                         + ((ULONG)extended_info_lang[2])))) ||
                                            (g_preferred_storage.default_language == DEFAULT_LANG_NULL)))
                                    {
                                        if (required_desc_number == present_desc_number)
                                        {
#ifdef DVB_ITEM_DESC_SUPPORT
                                            /*ULive01299628:Item descriptor support in extended event descriptor*/
                                            if(length_items != 0)
                                            {
                                                text_desc_num ++;
                                                ProcessItemDescEitAndCopy(&item_desc[0], length_items, dvb_extended_info_buffer,
                                                                        &total_extended_length, text_desc_num, max_size);
                                            }
                                            if (desc_text_char_length != 0 && text_desc_num != 0)
                                            {
                                                if(section[bytes_proc] == DVB_8859_EXT_PRE)
                                                {
                                                    bytes_proc += DVB_EXT_PREFIX_LEN;
                                                    desc_text_char_length -= DVB_EXT_PREFIX_LEN;
                                                }
                                                else if((section[bytes_proc] >= DVB_CYRILLIC_PRE) &&
                                                        (section[bytes_proc] <= HIGHEST_DVB_PREFIX))
                                                {
                                                    bytes_proc += DVB_PREFIX_LEN;
                                                    desc_text_char_length -= DVB_PREFIX_LEN;
                                                }
                                            }
#endif
                                            if(desc_text_char_length != 0)
                                            {
                                                desc_text_char_length = ((total_extended_length + desc_text_char_length > MAX_DVB_EXTENDED_EVENT_INFO_LENGTH)?
                                                                    ((UBYTE)(MAX_DVB_EXTENDED_EVENT_INFO_LENGTH - total_extended_length)): desc_text_char_length);

                                                memcpy((UBYTE*)&dvb_extended_info_buffer[total_extended_length],
                                                        (UBYTE*)&section[bytes_proc],
                                                        sizeof(UBYTE) * desc_text_char_length );
                                                total_extended_length += desc_text_char_length;
                                            }
                                            required_desc_number = required_desc_number + 1;
                                        }
                                    }
                                } /* End else: preferred language */

                                bytes_proc += desc_text_char_length;

                                if( present_desc_number == last_desc_number )
                                {   /*
                                    * We found all the descriptors for this langauge.
                                    * If we have find Extended Info in more than one
                                    * language in the stream, then the descriptor number
                                    * for each language starts with Zero. Hence we have to
                                    * reset the var: required_desc_number each time
                                    * present_desc_number is equal to last_desc_number
                                    */
                                    required_desc_number = 0;
                                    EXT_INFO_STORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSection",
                                                      "Extended_Info: Event:%d; extended_info_length:%d",
                                                      event_info.event_id,
                                                      total_extended_length));
                                }
                            }
                            break;
#endif /*end ifdef DVB_EXTENDED_INFO_SUPPORT */

                            case DT_CONTENT:
#ifdef ENABLE_SARFT_SUPPORT
                                event_info.genre = section [bytes_proc + 2];
                                event_info.content = section [bytes_proc + 3];
#else
                                if( (core_config_params.ignore_nds_private_data_specifier == TRUE)
                                     || (NDS_private_data_specifier == TRUE) )        /*CQ282007:(TeleColumbus) Core should process CONTENT_DESCRIPTOR from EIT only if it is preceeded by NDS_PRIVATE_DATA_SPECIFIER_DESCRIPTOR*/
                                {
                                    /* The private descriptors used in OCN which may or may not have private data specifer descriptor prefix
                                      core_config_param value is used to either enable or disable all private data spicifier check
                                      the default of core config param is FALSE */
                                    /* The user nibble should be stored only if preceeded by NDS Private Descriptor */
                                    event_info.genre = section [bytes_proc + 2];
                                    event_info.content = section [bytes_proc + 3];
                                }
                                else
                                {
                                   /* Processing of the content nibble is DVB define and should be processed
                                   * irrespective of NDS Private descriptor, provided they are not User defined(0xF)
                                   */
                                    if((((section [bytes_proc + 2] ) >> 4 ) & USER_DEFINED_CONTENT_NIBBLE) != USER_DEFINED_CONTENT_NIBBLE) /* Ignoing the content nibbles if content nibble 2 is 0XF */
                                    {
                                       event_info.genre = section [bytes_proc + 2];
                                    }
                                }
#endif
                            break;

                            case DT_PARENTAL_RATING:
                                {
                                    COUNTRY_CODE country_code;
                                    ULONG country;

                                    bytes_proc += 2;
                                    while (bytes_proc < end_of_descriptor)
                                    {
                                        /* According to ISO_3166-1 standard, the country codes are in Upper Case
                                         * So convert the Country Code from sections to upper case before
                                         * checking for the preferred country code
                                         */
                                        country_code.country[0] = (UBYTE)toupper(section [bytes_proc]);
                                        country_code.country[1] = (UBYTE)toupper(section [bytes_proc + 1]);
                                        country_code.country[2] = (UBYTE)toupper(section [bytes_proc + 2]);

                                        country =
                                            ((ULONG)(((country_code.country[0])* (ULONG)SHORT_OFFSET)
                                            + ((country_code.country[1]) * (ULONG)BYTE_OFFSET)
                                            + (country_code.country[2])));

                                        bytes_proc += 3;
                                        if((country == g_preferred_storage.country) ||
                                            (country == ALL_COUNTRIES))
                                        {
                                            event_info.rating = section [bytes_proc];
                                        }
                                        if(country == g_preferred_storage.country)
                                        {
                                            break;
                                        }
                                        bytes_proc += 1;
                                    }
                                }
                            break;

                            case DT_EVENT_REPEAT:
                               bytes_proc += 2;
                               if (repeat_data_length < TOTAL_MAX_REPEAT_INFO_LENGTH)
                               {
                                  if( (core_config_params.ignore_nds_private_data_specifier == TRUE)
                                             || (NDS_private_data_specifier == TRUE) )
                                  {
                                      /* The private descriptors used in OCN which may or may not have private data specifer descriptor prefix
                                      core_config_param value is used to either enable or disable all private data spicifier check
                                      the default of core config param is FALSE*/

                                      memcpy(&repeat_data[repeat_data_length], &section[bytes_proc], MAX_REPEAT_INFO_LENGTH + 2);
                                      repeat_data_length += MAX_REPEAT_INFO_LENGTH + 2; /* 2 extra bytes. 1 time, 1 loop length */
                                  }
                               }
                               break;

                               case DT_CRID_IDENTIFIER:
                                bytes_proc += 2;
                                content_data = &section[bytes_proc];
                                content_length = descriptor_length;
#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
                                is_series_event = TRUE;
#endif
                                break;

                            case DT_BDL_DESCRIPTOR:
                            {
                                bytes_proc += 2;

                                bdl_data = &section[bytes_proc];
                                bdl_length = descriptor_length;
                            }
                            break;

                          case DT_PRIVATE_DATA_SPECIFIER:
                              bytes_proc += 2;
                              data_specifier =
                                   (ULONG)((section [bytes_proc] * LONG_OFFSET)
                                   + (section [bytes_proc + 1] * SHORT_OFFSET)
                                   + (section [bytes_proc + 2] * BYTE_OFFSET)
                                   + (section [bytes_proc + 3]));
                              bytes_proc += 4;
                              if( data_specifier == NDS_PRIVATE_DATA_SPECIFIER )
                              {
                                  NDS_private_data_specifier = TRUE;
                              }
                              else
                              {
                                    NDS_private_data_specifier = FALSE;
                              }
                          break;
#ifdef EPG_INFO_BITS
                            case DT_EPG_INFORMATION:
                                if( (core_config_params.ignore_nds_private_data_specifier == TRUE)
                                     || (NDS_private_data_specifier == TRUE)  )
                                {
                                    /* The private descriptors used in OCN which may or may not have private data specifer descriptor prefix
                                       core_config_param value is used to either enable or disable all private data spicifier check
                                       the default of core config param is FALSE */

                                    epg_info_index = 0;
                                    bytes_proc += 2;
                                    while (epg_info_index < descriptor_length && epg_info_index < MAX_NUM_EPG_INFO_BYTES)
                                    {
                                        event_info.epg_info [epg_info_index] = section [bytes_proc];
                                        epg_info_index++;
                                        bytes_proc +=1;
                                    }
                                }
                            break;
#endif
#ifdef OPPV_IDENTIFIER
                            case DT_CONTENT_IDENTIFIER:
                                if( (core_config_params.ignore_nds_private_data_specifier == TRUE)
                                     || (NDS_private_data_specifier == TRUE) )
                                {
                                    /* The private descriptors used in OCN which may or may not have private data specifer descriptor prefix
                                       core_config_param value is used to either enable or disable all private data spicifier check
                                       the default of core config param is FALSE */

                                    UBYTE identifier_type;
                                    UBYTE identifier_length;
                                    UBYTE identifier_bytes_proc = 0;
                                    UBYTE descriptor_bytes_proc = 0;

                                    bytes_proc += 2;
                                    while(descriptor_bytes_proc < descriptor_length)
                                    {
                                        identifier_type = section [bytes_proc] >> 5;
                                        identifier_length = section [bytes_proc] & 0x1F;

                                        bytes_proc += 1;

                                        /* Increase descriptor_bytes_proc variable by
                                           number of bytes processing inside the descriptor loop */
                                        descriptor_bytes_proc = (1 + identifier_length);
                                        identifier_bytes_proc = 0;

                                        switch(identifier_type)
                                        {
                                            /*Add new identifiers when required*/
                                            case OPPV_CONTENT_IDENTIFIER:
                                                while (identifier_bytes_proc < identifier_length)
                                                {
                                                    event_info.content_identifier.oppv_content_identifier[identifier_bytes_proc] = section[bytes_proc];
                                                    identifier_bytes_proc += 1;
                                                    bytes_proc += 1;
                                                }
                                                break;

                                            default:
                                                bytes_proc += identifier_length;
                                                break;
                                        }
                                    }

                                }
                              break;
#endif
                            case DT_XTV_RECORD_REPLAY:
                                xtv_record_replay_info = &section [bytes_proc + 2];
                                record_replay_info_length = descriptor_length;
                            break;

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
                             /*CQ1718341-Modification of Series Link name conversion*/
                             case DT_IRDETO_SERIAL_LINK_DESCRIPTOR:
                                bytes_proc += 2;
                                bits_processed = bytes_proc * BITS_IN_BYTE;
                                ExtractIrdetoSeriesLinkDescriptor(section, &bits_processed, &irdeto_serial_link_info, (end_of_descriptor * BITS_IN_BYTE));
                                irdeto_serial_link_event = TRUE;
                             break;
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

                            default:
                            /* No default conditions treated */
                            break;
                        }
                        bytes_proc = end_of_descriptor;
                    }

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
                    /*CQ1718341-Modification of Series Link name conversion*/
                    if((TRUE == irdeto_serial_link_event) && (TRUE == is_series_event))
                    {
                        if(TRUE == IsValidSeriesEvent(content_data,content_length))
                        {
                            UpdateSeriesLinkNameByEpisodeNo(irdeto_serial_link_info, (const UBYTE *)&event_info.preftype->name[0], event_info.preftype->name_length, &series_link_event_name[0], &serial_link_event_cnt );

                            event_info.preftype->name        = &series_link_event_name[0];
                            event_info.preftype->name_length = serial_link_event_cnt;
                        }
                    }
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

                    bytes_proc = end_of_event;

                    /* setup normal_event */
                    normal_event.content = event_info.content;
#if (defined(NORTH_AMERICAN_CABLE) ||defined(NO_DURATION_ROUNDING))
                    normal_event.duration_rating = (event_info.duration / DIS_DURATION_OFFSET);
#elif STORE_EITSC_ONLY_IN_CDB
                    normal_event.duration_rating = event_info.duration;
#else
                    normal_event.duration_rating = (USHORT)((ULONG)event_info.duration / (ULONG)DIS_DURATION_OFFSET);
#endif
                    normal_event.duration_rating <<= DIS_DURATION_SHIFT;
                    normal_event.duration_rating += (event_info.rating & DIS_RATING_MASK);
                    normal_event.event_id = event_info.event_id;
                    normal_event.genre = event_info.genre;
                    normal_event.start_time = event_info.start_time;
                    normal_event.extended_info = EIT_DATA_INVALID;
                    normal_event.synopsis = EIT_DATA_INVALID;
#if defined(ENABLE_SARFT_SUPPORT) || defined(ENABLE_EMD_SUPPORT)
                    normal_event.free_ca_mode = event_info.free_ca_mode;
#endif /* defined(ENABLE_SARFT_SUPPORT) || defined(ENABLE_EMD_SUPPORT) */

#ifdef EPG_INFO_BITS
                   for (epg_info_index = 0 ;epg_info_index < MAX_NUM_EPG_INFO_BYTES ; epg_info_index++)
                   {
                        normal_event.epg_info[epg_info_index]=event_info.epg_info[epg_info_index];
                   }
#endif
#ifdef OPPV_IDENTIFIER
                   normal_event.content_identifier = event_info.content_identifier;
#endif

#if defined(STORE_EITSC_ONLY_IN_CDB)
                    cdb_eit_norm.start_day  = event_info.start_day;

#ifndef ENABLE_EMD_SUPPORT
                    /* Calculate the current section day*/
                    cdb_eit_norm.event_day  = (4 * GetEitScDays(access)) + access->day_offset;
#endif
                    memcpy(&cdb_eit_norm.shrt_event_info, event_info.preftype, sizeof(SHORT_EVENT) );
                    memcpy(&cdb_eit_norm.norm_event, &normal_event, sizeof(EIT_EVT_NORM));
                    memcpy(cdb_eit_norm.repeat_data, repeat_data, repeat_data_length);
                    memcpy(cdb_eit_norm.content_data, content_data, content_length);

                    if (xtv_record_replay_info != NULL)
                    {
                        memcpy(cdb_eit_norm.xtv_record_replay_info, xtv_record_replay_info, record_replay_info_length);
                    }
                    if (bdl_data != NULL)
                    {
                        memcpy(cdb_eit_norm.bdl_data, bdl_data, bdl_length);
                    }
                    cdb_eit_norm.record_replay_info_length = record_replay_info_length;
                    cdb_eit_norm.bdl_length = bdl_length;
                    cdb_eit_norm.content_length = content_length;
                    cdb_eit_norm.repeat_data_length= repeat_data_length;
                    cdb_eit_norm.extended_info_length = total_extended_length;

                    cdb_eit_norm.extended_info_data = dvb_extended_info_buffer;

                    /* CQ 666245 */
                    status = StoreNormEventInfoInCDB(access, &cdb_eit_norm);
#else
                    status = StoreNormEvent(access,
                                            &normal_event,
                                            event_info.preftype,content_data,content_length,
                                            repeat_data, repeat_data_length,
                                            xtv_record_replay_info,record_replay_info_length,
                                            &dvb_extended_info_buffer[0], total_extended_length,
                                            bdl_data, bdl_length);
#endif

                    if (status != OK)
                    {   /* return an error ONLY if we cannot allocate memory chunk for the 4 days
                           of inter data this should result in the section NOT being set to acquired */
                        return (ERROR);
                    }
                }
                else
                {
                    ; /* invalid dvb event i.e. no descriptors */
                }
            }
        }
    }
    return (status);
}

#ifdef ENABLE_EMD_SUPPORT
static STATUS Validate_And_AddSectionCRCInfoToDB(UBYTE *section, USHORT acquisition_state)
{
    USHORT                  sec_len = 0;
    ULONG                   new_crc = 0;
    static ULONG            eit_start_day = 0;
    static NDS_TIME         nds_time_curr_day;
    ULONG                   curr_crc = 0;
    /* TODO : this is introdiced to store the dbs in HDD , so that low memory
       boxes can make use of this. But it is not fully impemented and tested */
    static BOOLEAN          eit_saved_in_hdd = FALSE;
    NDS_TIME                nds_time_now = {0};
    EIT_SEC_IDENTITY        eitsc_sec_identity = {{0}};
    UBYTE                   sub_table_number = 0U;
    UBYTE                   segment_number = 0;
    USHORT                  event_start_day = 0;
    USHORT                  day_skipped = 0;
    USHORT                  index = 0U;
    UBYTE                   days_of_ei_to_store = 0U;
    UBYTE                   seg_last_sec_no = 0U;
    SCH_TEMP_EVENT_STORAGE  start_event_info;
    SCH_TEMP_EVENT_STORAGE  end_event_info;

    sec_len = (((section[1] & 0xF) << 8) | section[2]) + 3;

    EitExtractSectionIdentity(section, &eitsc_sec_identity);

    /* table 0x51/0x61 is second sub table for a service and hence assign eit sub_table_number as 1 .
     * Otherwise keep the sub table number as 1 for first 4 days which means it is 0x50/0x60 table */
    if( (TID_EIT_PF_ACTUAL == section[0]) || (TID_EIT_PF_OTHER ==  section[0]))
    {
        sub_table_number = 0;
    }
    else
    {
        sub_table_number = (section[0] & MAX_NO_OF_SUBTABLE_SUPPORT);
    }

    index = (eitsc_sec_identity.section_number / 64) + (4 * sub_table_number);

    days_of_ei_to_store = CDBGetDaysOfEitToStore();

    if (index >= days_of_ei_to_store)
    {
        EIT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                                "Section out of valid days of eit to store in db : section_number=%d  index=%d  days_of_ei_to_store=%d",
                                eitsc_sec_identity.section_number, index, days_of_ei_to_store));
        return NOT_OK;
    }

    seg_last_sec_no = section[12];

    if (0 == eit_start_day)
    {
        /* MJD of the section acquired */
        event_start_day = (USHORT)(((section[(SIZE_EMPTY_EIT_SECTION + 2)] * BYTE_OFFSET) +
                                   section [(SIZE_EMPTY_EIT_SECTION + 3)]));

        /* Calculate Segment Number from Section Number */
        segment_number = GET_DAY_FROM_SECTION(eitsc_sec_identity.section_number);

        /* Derive the current MJD from the section acquired*/
        eit_start_day = event_start_day - segment_number;

        /* If we did not receive 0x50/0x60 day table from stream and we are getting tables like 0x51 or 0x52.....
           In this case, we have to subtract how many tables are available before the current table and
           subtract those many days to find exact current data from events

           USE CASE:
           ===========
           we are receiving table 0x51 at first. In this case, we should not consider 0x51 event start date as current date.
           We need subtract 4 days which is 0x50 and set as current date. */

        if( (section[0] >= MIN_ACTUAL_EIT_TABLE_ID ) && (section[0] <= MAX_ACTUAL_EIT_TABLE_ID ) )
        {
            day_skipped = section[0] - MIN_ACTUAL_EIT_TABLE_ID;
        }
        else if( (section[0] >= MIN_OTHER_EIT_TABLE_ID ) && (section[0] <= MAX_OTHER_EIT_TABLE_ID ) )
        {
            day_skipped = section[0] - MIN_OTHER_EIT_TABLE_ID;
        }
        else
        {
            day_skipped = 0U;
        }

        eit_start_day = eit_start_day - ( day_skipped * MAX_NUMBER_OF_DAYS_IN_EIT_TABLE);

        DBE_SetEITStartDay(eit_start_day);
        nds_time_curr_day.mjd = eit_start_day;
    }
    else
    {
        if (EITPF_TABLE_STATE_ACQUISITION != acquisition_state)
        {
            new_crc = getEITLoopCRC(section + 14, sec_len - (4 + 14));

            if((OK == DBE_GetEITStartDay(&eit_start_day)) && (eit_start_day != 0))
            {
                GetUtcNdsCurrentTime(&nds_time_now);

                if ( (nds_time_now.mjd != 0U) &&
                     (nds_time_curr_day.mjd != nds_time_now.mjd))
                {
                    nds_time_curr_day.mjd = nds_time_now.mjd;

                    /* Check for 21 days wrap */
                    if ( (nds_time_now.mjd - eit_start_day) > DBE_MAX_EVENT_DURATION_OFFSET)
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                                "MAX event duration offset reached and delete all DBs"));

                        if (OK != CDB_CCI_DeleteAllEventDBs( ))
                        {
                            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                                "CDB_CCI_DeleteAllEventDBs() failed"));
                        }
                    }
                    else
                    {
                        CDB_CCI_RenameAllDBs( );

                        /* New day rename all DB and update CRC db */
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                            "New Day mjd %lu mutc %lu",
                            nds_time_now.mjd, nds_time_now.mutc));

                        if (OK != CDB_CCI_UpdateCRC_Section_Number())
                        {
                            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                                "CDB_CCI_UpdateCRC_Section_Number() failed"));
                        }
                    }
                }
            }

#ifdef EITSC_FAST_LOAD
            if ( (FALSE == eit_saved_in_hdd) && (EITSC_TABLE_STATE_MONITORING == acquisition_state) )
#else /* !EITSC_FAST_LOAD */
                if ( (FALSE == eit_saved_in_hdd) && (EITSC_TABLE_STATE_ACQUISITION == acquisition_state) )
#endif /* EITSC_FAST_LOAD */
            {
                eit_saved_in_hdd = TRUE;
            }

            if (TRUE == eit_saved_in_hdd)
            {
                DBE_CRC_GetCRC(&(eitsc_sec_identity.svc_ref), sub_table_number, eitsc_sec_identity.section_number, &curr_crc);

                if (new_crc != curr_crc)
                {
                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                        "new_crc: %lu  curr_crc: %lu", new_crc, curr_crc));

                    if (0 == new_crc)
                    {
                        /* There is no data in section.
                         * Just update the crc. No need to add the section data to db */
                        DBE_CRC_UpdateCRC(&(eitsc_sec_identity.svc_ref), sub_table_number, eitsc_sec_identity.section_number, new_crc);


                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                            "Section loop crc is zero which means no data change !! Ignore section !!"));
                    }
                }
                else
                {
                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                        "CRC are same discarding section: %d", eitsc_sec_identity.section_number));
                }
            }
            else
            {
                /* First time data collection */
            }

            if ( (EITSC_TABLE_STATE_MONITORING == acquisition_state) &&
                 (new_crc != curr_crc))
            {
                /*
                   1. delete crc entry from crc db based on segement last section number
                   2. Delete events from event_db based on start time and end time
                   */
                DBE_CRC_UpdateCRC(&(eitsc_sec_identity.svc_ref), sub_table_number, eitsc_sec_identity.section_number, new_crc);

                DBE_CRC_DeleteSegementCrcData(
                                        &(eitsc_sec_identity.svc_ref),
                                        sub_table_number,
                                        eitsc_sec_identity.section_number,
                                        seg_last_sec_no);

                memset(&start_event_info,0x00,sizeof(SCH_TEMP_EVENT_STORAGE));
                memset(&end_event_info,0x00,sizeof(SCH_TEMP_EVENT_STORAGE));

                GetTimeDetailsofFirstandLastEvent(section, &start_event_info, &end_event_info);

                if (OK != CDB_CCI_DeleteSectionEvents(
                                            &(eitsc_sec_identity.svc_ref),
                                            sub_table_number,
                                            eitsc_sec_identity.section_number,
                                            start_event_info.start_time,
                                            end_event_info.start_time + end_event_info.duration))
                {
                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                        "CDB_CCI_DeleteSectionEvents() failed"));
                }
            }
            else if ((EITSC_TABLE_STATE_ACQUISITION == acquisition_state) &&
                      (TRUE == eit_saved_in_hdd) &&
                      (new_crc != curr_crc))
            {
                if (0 != curr_crc)
                {
                    /*
                       1. delete crc entry from crc db based on segement last section number
                       2. Delete events from event_db based on start time and end time
                       */
                    DBE_CRC_DeleteSegementCrcData(
                                            &(eitsc_sec_identity.svc_ref),
                                            sub_table_number,
                                            eitsc_sec_identity.section_number,
                                            seg_last_sec_no);

                    memset(&start_event_info,0x00,sizeof(SCH_TEMP_EVENT_STORAGE));
                    memset(&end_event_info,0x00,sizeof(SCH_TEMP_EVENT_STORAGE));

                    GetTimeDetailsofFirstandLastEvent(section, &start_event_info, &end_event_info);

                    if (OK != CDB_CCI_DeleteSectionEvents(
                                                &(eitsc_sec_identity.svc_ref),
                                                sub_table_number,
                                                eitsc_sec_identity.section_number,
                                                start_event_info.start_time,
                                                end_event_info.start_time + end_event_info.duration))
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                            "CDB_CCI_DeleteSectionEvents() failed"));
                    }
                }

                DBE_CRC_AddNewEntry(&(eitsc_sec_identity.svc_ref), sub_table_number, eitsc_sec_identity.section_number, new_crc);
            }
            else if ( (EITSC_TABLE_STATE_ACQUISITION == acquisition_state) &&
                      (FALSE == eit_saved_in_hdd) )
            {
                DBE_CRC_AddNewEntry(&(eitsc_sec_identity.svc_ref), sub_table_number, eitsc_sec_identity.section_number, new_crc);
            }

            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                "acquisition_state %d eit_saved_in_hdd %d ",
                acquisition_state, eit_saved_in_hdd));
        }
    }

    return OK;
}

static STATUS GetTimeDetailsofFirstandLastEvent(
                                        UBYTE *                 section,
                                        SCH_TEMP_EVENT_STORAGE* start_event_info,
                                        SCH_TEMP_EVENT_STORAGE* end_event_info)
{
    SCH_TEMP_EVENT_STORAGE  event_info;
    USHORT  bytes_proc          = SIZE_EMPTY_EIT_SECTION;
    USHORT  end_of_event        = 0U;
    const ULONG end_of_section  = (((((section [1] & (ULONG)SI_LOWER_NIBBLE_MASK ) *
                                   (ULONG)BYTE_OFFSET) + section [2]) - LEN_CRC) + LEN_SEC_START);

    while(bytes_proc < end_of_section)
    {
        /* skip event id */
        bytes_proc += 2;

        event_info.start_day = (USHORT)(((section[bytes_proc ] * BYTE_OFFSET) +
                               section [bytes_proc + 1]));

        /* skip start day of event */
        bytes_proc += 2;

/*CQ773470*/
#ifdef STORE_EITSC_ONLY_IN_CDB
        event_info.start_time = (ULONG)
                            (BcdTimeToBinary((ULONG)((section [bytes_proc] * (ULONG)SHORT_OFFSET)
                            + (section [bytes_proc + 1] * (ULONG)BYTE_OFFSET)
                            + (section [bytes_proc + 2]))));
#else

        event_info.start_time = (USHORT)
                            (BcdTimeToBinary((ULONG)((section [bytes_proc] * (ULONG)SHORT_OFFSET)
                            + (section [bytes_proc + 1] * (ULONG)BYTE_OFFSET)
                            + (section [bytes_proc + 2]))) / DIS_START_TIME_OFFSET);

#endif
        /* skip start time */
        bytes_proc += 3;

        event_info.duration = BcdTimeToBinary((ULONG)
                            ((section [bytes_proc] * (ULONG)SHORT_OFFSET)
                            + (section [bytes_proc + 1] * (ULONG)BYTE_OFFSET)
                            + (section [bytes_proc + 2])));

        /* skip duration */
        bytes_proc += 3;

        end_of_event = (((section[bytes_proc] & 0x0FUL) * (ULONG)BYTE_OFFSET) + section [bytes_proc + 1]);

        /* add two bytes of descriptors_loop_length into bytes_proc */
        bytes_proc += 2;

        /* add the descriptors_loop_length into bytes_proc */
        bytes_proc += end_of_event;

        /* fill the start event information */
        if(start_event_info->start_time == 0U)
        {
            *start_event_info = event_info;
        }

        /* fill the end event information */
        *end_event_info = event_info;
    }
}

#endif

#ifdef DVB_ITEM_DESC_SUPPORT
/*ULive01299628:Item descriptor support in extended event descriptor*/
/*******************************************************************************
 *
 *  Function Name : ProcessItemDescEitAndCopy
 *  Description   : This function will process the item descriptor in the required format
 *                  and copy to thge global buffer
 *
 *  Parameters    :[IP] UBYTE *item_desc
 *                 [IP] UBYTE length
 *                 [IP/OP] UBYTE *event_extended_description
 *                 [IP/OP] USHORT *total_extend_length
 *                 [IP] UBYTE text_desc_num
 *                 [IP] USHORT max_size
 *
 *  Changes       : Extended info buffer
 *  Returns       : Nothing
 *
 ******************************************************************************/
void ProcessItemDescEitAndCopy(UBYTE *item_desc, UBYTE length, UBYTE *event_extended_description,
                                    USHORT *total_extend_length, UBYTE text_desc_num, USHORT max_size)
{
    UBYTE format_length = 0;
    UBYTE lang_prefix_length = 0;
    UBYTE format_buffer[MAX_ITEM_DESC_LENGTH] = {0};

    if((item_desc != NULL) && (total_extend_length != NULL) && (event_extended_description != NULL))
    {
        /*Format the item descriptor*/
        format_length = FormatItemDesc(item_desc, &format_buffer[0], length, &lang_prefix_length);
        if(text_desc_num == 1)
        {
            /*Check to copy only required number of bytes*/
            format_length = CALCULATE_BYTES_TO_COPY(*total_extend_length, format_length, max_size);
            if(format_length != 0)
            {
                memcpy((UBYTE*)&event_extended_description[*total_extend_length],
                        (UBYTE*)&format_buffer[0], format_length);
                *total_extend_length += format_length;
                /* Since incase of unicode data, the delimiter is of two bytes the total_extend_length should be 2
                   less than max_size */
                if((max_size - *total_extend_length) > 1)
                {
                    /*Add the prefix 0xE0 in case of unicode data*/
                    if(event_extended_description[0] == DVB_UNICODE_PRE)
                    {
                        event_extended_description[*total_extend_length] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
                        (*total_extend_length)++;
                    }
                    event_extended_description[*total_extend_length] = DVB_UNICODE_END_OF_TEXT;
                    (*total_extend_length)++;
                }
                /*The item desc length is equal to the max size. Put end of text at the end of buffer*/
                else
                {
                    /*Add the prefic 0xE0 in case of unicode data*/
                    if(event_extended_description[0] == DVB_UNICODE_PRE)
                    {
                        event_extended_description[max_size - 2] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
                    }
                    event_extended_description[max_size - 1] = DVB_UNICODE_END_OF_TEXT;
                }
            }
        }
        else
        {
            /*Insert the next item descriptor without language prefix*/
            InsertItemDescEit(&format_buffer[lang_prefix_length],(format_length - lang_prefix_length),
                                event_extended_description, total_extend_length, max_size);
        }
    }
}

#endif
/*******************************************************************************
 *
 *  Function Name : GetNormFirstEventInfo
 *  Description   : This function will return information about the
 *                     : first event in a service, which starts after event_start_time
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data_header
 *                      :     -pointer to locked normal event block
 *                      : CR_EVENT_DATA *event_data
 *                      :     - sructure to copy information into
 *                      : USHORT event_start_time
 *                      :     - start time of the required event
 *
 *  Changes       : event_data
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetNormFirstEventInfo(EIT_NORM_DATA_HEADER *norm_data_header,ULONG event_start_time,
                                                         CR_EVENT_DATA *event_data, USHORT start_date)
{
#ifdef SERIES_LINK
    EIT_EVT_NORM *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;
    NDS_TIME nds_time;
    TIME_STAMP temp_event_start_time=0;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];

    /* find the actual offset of the event */
    while(event_offset < norm_data_header->events_stored)
    {
        current_day = GetDayOffset(norm_data_header,event_offset);
        nds_time.mjd = start_date + current_day;
        nds_time.mutc = events_start[event_offset].start_time * DIS_START_TIME_OFFSET;
        temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);

        if((temp_event_start_time >= event_start_time)&&
            (events_start[event_offset].extended_info != EIT_DATA_INVALID))
        {
            CopyNormEventInfoOut(event_data, event_offset, norm_data_header);
            event_data->start_time.time = temp_event_start_time;
            status = OK;
            break;
        }
        event_offset++;
    }

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNormFirstEventInfo", "CRID: Ev ID - %x, returns %d", event_data->event_id, status));
    return(status);
#else
    return (NOT_OK);
#endif
}


/*******************************************************************************
 *
 *  Function Name : GetInterFirstEventInfo
 *  Description   : This function will return information about the
 *                     : first event in a service, which starts after event_start_time
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *norm_data_header
 *                      :     -pointer to locked intermediate event block
 *                      : CR_EVENT_DATA *event_data
 *                      :     - sructure to copy information into
 *                      : USHORT event_start_time
 *                      :     - start time of the required event
 *
 *  Changes       : event_data
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetInterFirstEventInfo(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,ULONG event_start_time,
                                                       CR_EVENT_DATA *event_data, USHORT start_date)
{
#ifdef SERIES_LINK
    EIT_NORM_INTERMEDIATE *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;
    NDS_TIME nds_time;
    TIME_STAMP temp_event_start_time=0;

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            nds_time.mjd = start_date + events_start[event_offset].start_day;
            nds_time.mutc = events_start[event_offset].evt.start_time * DIS_START_TIME_OFFSET;
            temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);

            if((temp_event_start_time >= event_start_time) &&
                (events_start[event_offset].evt.extended_info != EIT_DATA_INVALID))
            {
                CopyInterEventInfoOut(event_data, event_offset,inter_data_header);
                event_data->start_time.time = temp_event_start_time;
                status = OK;
                break;
            }
            event_offset = events_start[event_offset].next_event;
        }
    }

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNormFirstEventInfo", "CRID: Ev ID - %x, returns %d", event_data->event_id, status));
    return(status);
#else
    return (NOT_OK);
#endif
}

/*******************************************************************************
 *
 *  Function Name : GetNormNextEventInfo
 *  Description   : This function will return information about the
 *                     : event next to a specified event in a service.
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data_header
 *                      :     -pointer to locked normal event block
 *                      : CR_EVENT_DATA *event_data
 *                      :     - sructure to copy information into. This will also
 *                               give the reference for the current event as input to the function.
 *
 *  Changes       : event_data
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetNormNextEventInfo(EIT_NORM_DATA_HEADER *norm_data_header,
                                    CR_EVENT_DATA *event_data, USHORT start_date)
{
#ifdef SERIES_LINK
    EIT_EVT_NORM *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT current_day = EIT_DATA_INVALID;
    USHORT event_offset = 0;
    NDS_TIME nds_time;
    TIME_STAMP temp_event_start_time=0;
    TIME_STAMP last_event_start_time=0;

#ifdef CORE_CRID_DBG
    XUSHORT   last_event_id;
    last_event_id = event_data->event_id;
#endif

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];

    /* To get the start time of first event from this sub-table */
    current_day = GetDayOffset(norm_data_header,event_offset);
    nds_time.mjd = start_date + current_day;
    nds_time.mutc = events_start[event_offset].start_time * DIS_START_TIME_OFFSET;
    temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);

    /* To get the start time of last event from this sub-table */
    current_day = GetDayOffset(norm_data_header,norm_data_header->events_stored-1);
    nds_time.mjd = start_date + current_day;
    nds_time.mutc = events_start[norm_data_header->events_stored-1].start_time * DIS_START_TIME_OFFSET;
    last_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);

    /* Check whether the expected event is with in this sub table */
    if (event_data->start_time.time >= last_event_start_time)
    {
        /* No point in searching in this table */
        return status;
    }

    /* We found last event in previous sub-table, try to locate first series event in this sub-table */
    if (event_data->start_time.time < temp_event_start_time)
    {
        event_offset = 0;

        /* find next series event */
        while(event_offset < norm_data_header->events_stored)
        {
            if(events_start[event_offset].extended_info != EIT_DATA_INVALID)
            {
                CopyNormEventInfoOut(event_data, event_offset, norm_data_header);
                current_day = GetDayOffset(norm_data_header,event_offset);
                nds_time.mjd = start_date + current_day;
                nds_time.mutc = events_start[event_offset].start_time * DIS_START_TIME_OFFSET;
                temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);
                event_data->start_time.time  = temp_event_start_time;
                status = OK;
                break;
            }

            /* Try Next event */
            event_offset++;
        }
    }
    else
    {
        /* Locate last event found */
        while(event_offset < norm_data_header->events_stored)
        {
            if(events_start[event_offset].event_id == event_data->event_id)
            {
                /* Time conversion to compare */
                current_day = GetDayOffset(norm_data_header,event_offset);
                nds_time.mjd = start_date + current_day;
                nds_time.mutc = events_start[event_offset].start_time * DIS_START_TIME_OFFSET;
                temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);

                /* We may have same Event ID assined for more than one event
                   check for start time which is unique per event on the same service */
                if (event_data->start_time.time == temp_event_start_time)
                {
                    break;
                }
            }
            event_offset++;
        }

        /* Succeeded to find last event */
        if(events_start[event_offset].event_id == event_data->event_id)
        {
            /* Locate next event */
            event_offset++;

            /* find next series event */
            while(event_offset < norm_data_header->events_stored)
            {
                if(events_start[event_offset].extended_info != EIT_DATA_INVALID)
                {
                    CopyNormEventInfoOut(event_data, event_offset, norm_data_header);
                    current_day = GetDayOffset(norm_data_header,event_offset);
                    nds_time.mjd = start_date + current_day;
                    nds_time.mutc = events_start[event_offset].start_time * DIS_START_TIME_OFFSET;
                    temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);
                    event_data->start_time.time  = temp_event_start_time;
                    status = OK;
                    break;
                }

                /* Try Next event */
                event_offset++;
            }
        }
    }

#ifdef CORE_CRID_DBG
    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNormNextEventInfo", "CRID: Last Ev ID - %x, Found Ev ID - %x, returns %d", last_event_id, event_data->event_id, status));
#endif
    return(status);
#else
    return (NOT_OK);
#endif
}

/*******************************************************************************
 *
 *  Function Name : GetInterNextEventInfo
 *  Description   : This function will return information about the
 *                     : event next to a specified event in a service.
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header
 *                      :     -pointer to locked inter event block
 *                      : CR_EVENT_DATA *event_data
 *                      :     - sructure to copy information into. This will also
 *                               give the reference for the current event as input to the function.
 *
 *  Changes       : event_data
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetInterNextEventInfo(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                CR_EVENT_DATA *event_data, USHORT start_date)
{
#ifdef SERIES_LINK
    EIT_NORM_INTERMEDIATE *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;
    NDS_TIME nds_time;
    TIME_STAMP temp_event_start_time=0;

#ifdef CORE_CRID_DBG
    XUSHORT   last_event_id;
    last_event_id = event_data->event_id;
#endif

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];
        event_offset = inter_data_header->first_event;

        /* To get the start time of first event from this sub-table */
        nds_time.mjd = start_date + events_start[event_offset].start_day;
        nds_time.mutc = events_start[event_offset].evt.start_time * DIS_START_TIME_OFFSET;
        temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);

        /* We found last event in previous sub-table, try to locate first series event in this sub-table */
        if (event_data->start_time.time < temp_event_start_time)
        {
            /* find next series event */
            for (event_count = 0;event_count < inter_data_header->events_stored; event_count++)
            {
                if(events_start[event_offset].evt.extended_info != EIT_DATA_INVALID)
                {
                    CopyInterEventInfoOut(event_data, event_offset,inter_data_header);
                    nds_time.mjd = start_date + events_start[event_offset].start_day;
                    nds_time.mutc = events_start[event_offset].evt.start_time * DIS_START_TIME_OFFSET;
                    temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);
                    event_data->start_time.time = temp_event_start_time;
                    status = OK;
                    break;
                }

                /* Try Next event */
                event_offset = events_start[event_offset].next_event;
            }
        }
        else
        {
            /* Locate last event found */
            for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
            {
                if(events_start[event_offset].evt.event_id == event_data->event_id)
                {
                    /* Time conversion to compare */
                    nds_time.mjd = start_date + events_start[event_offset].start_day;
                    nds_time.mutc = events_start[event_offset].evt.start_time * DIS_START_TIME_OFFSET;
                    temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);

                    /* We may have same Event ID assined for more than one event
                       check for start time which is unique per event on the same service */
                    if (event_data->start_time.time == temp_event_start_time)
                    {
                        break;
                    }
                }
                event_offset = events_start[event_offset].next_event;
            }

            /* Succeeded to find last event */
            /* ****CQ894866**** */
            /* event_data has event_id which is not matching with any one of stored events in
               intermediate form. event_offset was pointing to EIT_DATA_INVALID which indicates
               that no more events present. Condition has been added to check if event offset
               is proper before accessing event info */
            if((event_offset != EIT_DATA_INVALID)&&(events_start[event_offset].evt.event_id == event_data->event_id))
            {
                /* Locate next event */
                event_offset = events_start[event_offset].next_event;
                event_count++;

                /* find next series event */
                for (;event_count < inter_data_header->events_stored; event_count++)
                {
                    if(events_start[event_offset].evt.extended_info != EIT_DATA_INVALID)
                    {
                        CopyInterEventInfoOut(event_data, event_offset,inter_data_header);
                        nds_time.mjd = start_date + events_start[event_offset].start_day;
                        nds_time.mutc = events_start[event_offset].evt.start_time * DIS_START_TIME_OFFSET;
                        temp_event_start_time = ConvertNdsTimeToTimeStamp(&nds_time);
                        event_data->start_time.time = temp_event_start_time;
                        status = OK;
                        break;
                    }

                    /* Try Next event */
                    event_offset = events_start[event_offset].next_event;
                }
            }
        }
    }
#ifdef CORE_CRID_DBG
   CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInterNextEventInfo", "CRID: Last Ev ID - %x, Found Ev ID - %x, returns %d", last_event_id, event_data->event_id, status));
#endif
    return(status);
#else
    return (NOT_OK);
#endif
}

#ifdef SERIES_LINK
/*******************************************************************************
 *
 *  Function Name : CopyNormSeriesIdOut
 *  Description      :
 *
 *  Parameters     : event_data - pointer to structure to copy to
 *                          event_offset - offset by number of events into the memory block
 *                          norm_data_header - pointer to start of 'locked' memory block
 *                                                         containing the events
 *  Changes        : event_data
 *  Returns          : status
 *
 ******************************************************************************/
static STATUS CopyNormEventInfoOut(CR_EVENT_DATA *event_data, USHORT event_offset,
                                        EIT_NORM_DATA_HEADER     *norm_data_header)
{
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    CRID_INFO crid_info;
    crid_info.series_exp_date=0;
    crid_info.series_id=0;
    crid_info.upid=0;
    crid_info.upid_exp_date=0;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[event_offset];

    GetSeriesInfo(norm_data_header,event_offset,&crid_info);
    event_data->series_id = crid_info.series_id;
    event_data->event_id = actual_event->event_id;
    event_data->duration = (actual_event->duration_rating & DIS_DURATION_MASK)>>DIS_DURATION_SHIFT;
    event_data->duration = event_data->duration * DIS_DURATION_OFFSET;
    event_data->start_time.time = actual_event->start_time * DIS_START_TIME_OFFSET;
    event_data->ucrid = crid_info.upid;
    event_data->upid_exp_time.time =(XULONG)ConvertExpiryDateToXTime(crid_info.upid_exp_date);
    event_data->upid_exp_time.milli = 0;
    event_data->start_time.milli = 0;

    event_data->exp_time.time = (XULONG)ConvertExpiryDateToXTime(crid_info.series_exp_date);
    event_data->exp_time.milli = 0;
    event_data->start_time.milli = 0;

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : CopyInterEventInfoOut
 *  Description      :
 *
 *  Parameters     : event_data - pointer to structure to copy to
 *                          event_offset - offset by number of events into the memory block
 *                          inter_data_header - pointer to start of 'locked' memory block
 *                                                         containing the events
 *  Changes        : event_data
 *  Returns          : status
 *
 ******************************************************************************/
static STATUS CopyInterEventInfoOut(CR_EVENT_DATA *event_data, USHORT event_offset,
                                        EIT_INTERMEDIATE_DATA_HEADER *inter_data_header)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL, *actual_event = NULL;
    CRID_INFO crid_info;
    crid_info.series_exp_date=0;
    crid_info.series_id=0;
    crid_info.upid=0;
    crid_info.upid_exp_date=0;

    events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];
    actual_event = &events_start[event_offset];

    GetInterSeriesInfo(&crid_info,actual_event,inter_data_header);
    event_data->series_id = crid_info.series_id;
    event_data->event_id = actual_event->evt.event_id;
    event_data->duration = (actual_event->evt.duration_rating & DIS_DURATION_MASK)>>DIS_DURATION_SHIFT;
    event_data->start_time.time = actual_event->evt.start_time;
    event_data->ucrid = crid_info.upid;
    event_data->upid_exp_time.time =(XULONG)ConvertExpiryDateToXTime(crid_info.upid_exp_date);
    event_data->upid_exp_time.milli = 0;
    event_data->start_time.milli = 0;

    event_data->exp_time.time = (XULONG)ConvertExpiryDateToXTime(crid_info.series_exp_date);
    event_data->exp_time.milli = 0;
    event_data->start_time.milli = 0;

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : GetDayOffset
 *  Description      :
 *
 *  Parameters     : event_offset - offset by number of events into the memory block
 *                          norm_data_header - pointer to start of 'locked' memory block
 *                                                         containing the events
 *  Changes        : none
 *  Returns          : start_day
 *
 ******************************************************************************/
static USHORT GetDayOffset(EIT_NORM_DATA_HEADER *norm_data_header, USHORT event_offset)
{
    USHORT start_day=EIT_DATA_INVALID;

    for(start_day = 4; start_day !=0; start_day--)
    {
        if(event_offset >= norm_data_header->day_first_event[start_day - 1])
        {
           /* remove the offset of one (start_day is unsigned) */
           start_day--;
           break;
        }
    }
    return start_day;
}

#endif /* #ifdef SERIES_LINK */

/*******************************************************************************
 *
 *  Function Name : GetEventDVBExtendedInfo
 *  Description   :
 *
 *  Parameters    :
 *                  norm_data_header - pointer to 'locked' normal event block
 *                  day_offset  0 -3 (i.e the 4 days per subtable)
 *                  event_id
 *                  max_size - max size of app buffer
 *                  event_description - pointer to app buffer
 *  Changes       : event_description, max_size
 *  Returns       : max_size, status
 *
 ******************************************************************************/
static void  GetEventDVBExtendedInfo(EIT_NORM_DATA_HEADER *norm_data_header,
                                     USHORT day,
                                     USHORT offset,
                                     UBYTE *p_synopsis,
                                     USHORT extended_info_length,
                                     USHORT *max_size)
{
    EIT_SYNOPSIS_HEADER *synopsis_header = NULL;
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    TAG synopsis_tag;
    USHORT string_length = 0;
    USHORT next_day_event_offset;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[offset];
    synopsis_tag = norm_data_header->day_synopsis[day];

    if ((norm_data_header != NULL) &&
        (p_synopsis != NULL) &&
        (max_size != NULL) &&
        (extended_info_length > 0) &&
        (actual_event->synopsis != EIT_DATA_INVALID))
    {
        /*CQ 978365*/
        next_day_event_offset = norm_data_header->events_stored;
        /* lock the synopsis data */
        if(CMIMemoryLock(synopsis_tag,
                         (void**)&synopsis_header) == OK)
        {
            offset++;
            while(day < 3)
            {
                day++;
                if (norm_data_header->day_first_event[day] != EIT_DATA_INVALID)
                {
                    /*CQ 978365*/
                    next_day_event_offset = norm_data_header->day_first_event[day];
                    break;
                }
            }

            while((offset < next_day_event_offset) &&
                  (offset < norm_data_header->events_stored))
            {
                if ((events_start[offset].synopsis) != EIT_DATA_INVALID)
                {
                    /* we have found the next event in this day offset so we
                     * can take the length as the difference between the two
                     * synopsis
                     */
                    string_length = NUM(events_start[offset].synopsis);
                    break;
                }
                offset++;
            }

            /* check if we have reached the end of the days events */
            if ((offset == next_day_event_offset) ||
                (offset == norm_data_header->events_stored))
            {
                /* we have reached the end of the days events, so end of data is
                 * the end of chunk i.e.,
                 * data length = chunk size - current offset.
                 * here data = synopsis + extended length
                 */
                string_length = synopsis_header->chunk_size;
            }

            /* calculate the final data length */
            if(string_length != 0)
            {
                /*  pointer offset to extended info is string_length minus
                 *  the extended info length */

                string_length -= NUM(extended_info_length);

                if (extended_info_length & EIT_STRING_COMPRESSED)
                {
                    EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEventDVBExtendedInfo", "Extended Info is Compressed: offset:%d; length:%d",
                               string_length, NUM(extended_info_length)));
                    CopyAndExpand((((UBYTE*)synopsis_header) + string_length),
                                  p_synopsis,
                                  *max_size,
                                  max_size);
                }
                else
                {
                    EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEventDVBExtendedInfo", "Extended Info is Uncompressed: offset:%d; length:%d",
                                       string_length,NUM(extended_info_length)));
                    CopyTextOut(NUM(extended_info_length),
                                max_size,
                                p_synopsis,
                                (((UBYTE*)synopsis_header) + string_length));
                }
            }
            /* we are finished with the synopsis chunk so we can unlock it */
            CMIMemoryUnlock(synopsis_tag);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetDVBExtendedInfo
 *  Description   :
 *
 *  Parameters    :
 *                  norm_data_header - pointer to 'locked' normal event block
 *                  day_offset  0 -3 (i.e the 4 days per subtable)
 *                  event_id
 *                  max_size - max size of app buffer
 *                  event_description - pointer to app buffer
 *  Changes       : event_description, max_size
 *  Returns       : max_size, status
 *
 ******************************************************************************/
STATUS GetDVBExtendedInfo(EIT_NORM_DATA_HEADER *norm_data_header, USHORT day_offset, USHORT event_id,
                          USHORT *max_size, UBYTE *event_description)
{
    EIT_EVT_NORM *events_start = NULL;
    STATUS status = WARN_NOT_AVAILABLE;
    UBYTE *strings_start;
    USHORT event_offset = 0;
    /* used if day_offset = EIT_DATA_INVALID to start from 1st event, independant of day. */
    USHORT current_day = EIT_DATA_INVALID;
    UBYTE *extended_info = NULL;
    USHORT extended_info_length = 0;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    strings_start = (UBYTE*)(&(events_start[norm_data_header->events_stored]));
    EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetDVBExtendedInfo", "Event:%d", event_id));

    if (day_offset != EIT_DATA_INVALID) /* if we are using passed in day_offset as start of search */
    {
        event_offset = norm_data_header->day_first_event[day_offset];
    }

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if (events_start[event_offset].event_id == event_id)
        {
            EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetDVBExtendedInfo", "Event found:synopsis_offset:%d",
                               NUM(events_start[event_offset].synopsis)));
            if (events_start[event_offset].synopsis != EIT_DATA_INVALID)
            {
                /*
                 * determine the day offset from the event offset,
                 * work backwards throught the array
                 */
                for (current_day = 4; current_day != 0; current_day--)
                {
                    if (event_offset >= norm_data_header->day_first_event[current_day - 1])
                    {
                        /* remove the offset of one (current day is unsigned) */
                        current_day--;
                        if(events_start[event_offset].extended_info != EIT_DATA_INVALID)
                        {
                            if (ExtendedOffsetInExInfo(&(strings_start[NUM(events_start[event_offset].extended_info)]),
                                                   &extended_info) == OK)
                            {
                                extended_info_length = GET_16BITS(extended_info);
                                status = OK;
                            }
                        }
                        break;
                    }
                }
            }

            break;
        }
        event_offset++;
    }

    if (status == OK)
    {
        EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetDVBExtendedInfo", "Extended Info found: len:%d",
                           NUM(extended_info_length)));
        GetEventDVBExtendedInfo(norm_data_header,
                                current_day,
                                event_offset,
                                event_description,
                                extended_info_length,
                                max_size);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetInterEventDVBExtendedInfo
 *  Description   : To copy out the actual text data (DVB extended info) for the
 *                  given event.
 *
 *  Parameters    :
 *                  inter_data_header - pointer to 'locked' intermediate event block
 *                  day_offset  0 -3 (i.e the 4 days per subtable)
 *                  event_id
 *                  max_size - max size of app buffer
 *                  event_description - pointer to app buffer
 *  Changes       : event_description, max_size
 *  Returns       : max_size, status
 *
 ******************************************************************************/
static void GetInterEventDVBExtendedInfo(EIT_INTERMEDIATE_DATA_HEADER* inter_data_header,
                                         EIT_NORM_INTERMEDIATE *event,
                                         UBYTE *p_synopsis,
                                         USHORT extended_length,
                                         USHORT *max_size)

{

    EIT_INTERMEDIATE_SYNOPSIS_HEADER *synopsis_header;

    if ((inter_data_header != NULL) &&
        (event != NULL) &&
        (p_synopsis != NULL) &&
        (max_size != NULL) &&
        (extended_length > 0))
    {
        EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetInterEventDVBExtendedInfo", "Extended Info: offset:%d",
                  event->evt.synopsis + event->synopsis_length));
        if ((event->evt.synopsis != EIT_DATA_INVALID) &&
            (inter_data_header->day_synopsis[event->start_day]->tag != NULL))
        {
            if (CMIMemoryLock(inter_data_header->day_synopsis[event->start_day]->tag,
                              (void**)&synopsis_header) == OK)
            {
                CopyTextOut(extended_length,
                            max_size,
                            p_synopsis,
                            &((UBYTE*)synopsis_header)[event->evt.synopsis + event->synopsis_length]);

                CMIMemoryUnlock(inter_data_header->day_synopsis[event->start_day]->tag);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetInterDVBExtendedInfo
 *  Description   :
 *
 *  Parameters    :
 *                  inter_data_header - pointer to 'locked' intermediate event block
 *                  day_offset  0 -3 (i.e the 4 days per subtable)
 *                  event_id
 *                  max_size - max size of app buffer
 *                  event_description - pointer to app buffer
 *  Changes       : event_description, max_size
 *  Returns       : max_size, status
 *
 ******************************************************************************/
STATUS GetInterDVBExtendedInfo(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                               USHORT day_offset,
                               USHORT event_id,
                               USHORT *max_size,
                               UBYTE *event_description)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count;
    /*
     *
     *  The below 2 variables are to get the pointer and the actual
     *  value for extended info stored in the extended info along with name.
     *
     */
    UBYTE *extended_info = NULL;
    USHORT extended_info_length = 0;

    if ((inter_data_header != NULL) &&
        (max_size != NULL) &&
        (event_description != NULL) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetInterDVBExtendedInfo", "event:%d", event_id));
        start_of_events = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];

        if (day_offset != EIT_DATA_INVALID) /* get 1st event for day */
        {
            event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)day_offset);
        }
        else /* start from 1st event */
        {
            event_count = 0;
            current_event = &start_of_events[inter_data_header->first_event];
        }

        if ((current_event != NULL) && (event_count != EIT_DATA_INVALID))
        {
            while (event_count < inter_data_header->events_stored)
            {
                if (event_id == current_event->evt.event_id)
                {
                    EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetInterDVBExtendedInfo", "Event found: offset:%d",
                                       (current_event->evt.synopsis)));
                    if (current_event->evt.synopsis != EIT_DATA_INVALID)
                    {
                        /* Get the extended info length here from the name chunk */
                        if (current_event->evt.extended_info != EIT_DATA_INVALID)
                        {
                            if (ExtendedOffsetInExInfo(&((UBYTE*)inter_data_header)[inter_data_header->chunk_size - current_event->evt.extended_info],
                                                       &extended_info) == OK)
                            {
                                extended_info_length = GET_16BITS(extended_info);
                                status = OK;
                            }
                        }
                    }
                    break;
                }
                if (current_event->next_event != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_event->next_event];
                }
                event_count++;
            }

            if (status == OK)
            {
                EXT_INFO_CALL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetInterDVBExtendedInfo", "Extended Info found: len:%d ",
                                   extended_info_length));
                GetInterEventDVBExtendedInfo(inter_data_header,
                                             current_event,
                                             event_description,
                                             extended_info_length,
                                             max_size);
            }
        }
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : GridWindowCopyNormEventOut
 *  Description   : Copies information about the normal events into the response buffer
 *
 *  Parameters    :grid_event -Pointer to event information structure
 *                  actual_day - Day for which information is required
 *                  event_offset - Offset between 2 events
 *                  max_size - maximum length of event name
 *                  max_synopsis_length - maximum length of synopsis
 *                  norm_data_header - Header for normal data
 *                  info_req_flag - flag indicating if we need to copy synopsis
 *                  and CRID info for the event
 *  Returns       : OK
 ******************************************************************************/
static STATUS GridWindowCopyNormEventOut(
                        GRID_EVENT_INFO *grid_event,
                        USHORT actual_day,
                        USHORT event_offset,
                        UBYTE max_size, UBYTE  max_synopsis_len,
                        EIT_NORM_DATA_HEADER *norm_data_header,
                        USHORT info_req_flag)
{
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    UBYTE *name_strings_start;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[event_offset];

    grid_event->start_date_time.mutc = actual_event->start_time;
    grid_event->start_date_time.mutc  *= DIS_START_TIME_OFFSET;
    grid_event->event_id             = actual_event->event_id;
    grid_event->user_nibble = actual_event->genre;
    grid_event->event_content        = actual_event->content;
    grid_event->event_rating         = (UBYTE)(actual_event ->duration_rating & DIS_RATING_MASK);
    grid_event->event_duration       = (((ULONG)actual_event->duration_rating) >> DIS_DURATION_SHIFT);
    grid_event->event_duration       *= DIS_DURATION_OFFSET;

    (void)GetEventName(norm_data_header, event_offset, (UBYTE*)grid_event->event_title, (USHORT)max_size);

/* copying the sysnopsis if the info_req_flag bit for this is set */
    if( (actual_event->synopsis != EIT_DATA_INVALID) &&
      (info_req_flag & OOB_EI_IX_INCLUDE_SYNOPSIS) )
    {
        GetEventSynopsis(norm_data_header,
                         actual_day,
                         event_offset,
                             (UBYTE *)grid_event->synopsis,
                             (USHORT)max_synopsis_len,
                             (UBYTE *)&max_synopsis_len);
    }

    name_strings_start = (UBYTE*)(&events_start[norm_data_header->events_stored]);

    /* now get the crid information if asked in the info_req_flag*/
    if( (info_req_flag & INCLUDE_CRID_INFO) &&
      (actual_event->extended_info != EIT_DATA_INVALID) &&
       (grid_event->event_crid_info != NULL))
    {
        if(actual_event->extended_info & EIT_STRING_COMPRESSED)
        {
            SeriesInfo(&(name_strings_start[actual_event->extended_info & 0x7fff]),grid_event->event_crid_info);
        }
        else
        {
            SeriesInfo(&(name_strings_start[actual_event->extended_info]),grid_event->event_crid_info);
        }
    }

    return (OK);
}

/*******************************************************************************
 *  Function Name : GridWindowCopyInterEventOut
 *  Description   : Copies information about the inter events into the response buffer
 *
 *  Parameters    : grid_event -Pointer to event information structure
 *                  actual_event - Pointer to intermediate data
 *                  max_size - maximum length of name
 *                  max_synopsis_len - maximum length of synopsis
 *                  inter_header - Header for inter data
 *                  info_req_flag - flag indicating if we need to copy synopsis
 *                  and CRID info for the event
 *
 *  Returns       : OK
 ******************************************************************************/
static STATUS GridWindowCopyInterEventOut(
                        GRID_EVENT_INFO *grid_event,
                        EIT_NORM_INTERMEDIATE *actual_event,
                        UBYTE max_size, UBYTE  max_synopsis_len,
                        EIT_INTERMEDIATE_DATA_HEADER *inter_header,
                        USHORT info_req_flag)
{
    EIT_INTERMEDIATE_SYNOPSIS_HEADER *synopsis_header;
    USHORT max_syn_len = (USHORT)max_synopsis_len;/*CQ 968843 To avoid the word alignment problem, UBYTE value is typecasted to USHORT*/

    grid_event->start_date_time.mutc = actual_event->evt.start_time;
    grid_event->start_date_time.mutc  *= DIS_START_TIME_OFFSET;
    grid_event->event_id             = actual_event->evt.event_id;
    grid_event->user_nibble = actual_event->evt.genre;
    grid_event->event_content        = actual_event->evt.content;
    grid_event->event_rating         = (UBYTE)(actual_event->evt.duration_rating & DIS_RATING_MASK);
    grid_event->event_duration       = (((ULONG)actual_event->evt.duration_rating) >> DIS_DURATION_SHIFT);
    grid_event->event_duration       *= DIS_DURATION_OFFSET;

    GetInterEventName(inter_header, actual_event, (UBYTE*)grid_event->event_title, (USHORT)max_size);

    if ((inter_header != NULL) &&
        (actual_event != NULL))
    {
        if( (grid_event->synopsis!= NULL ) &&
          (info_req_flag & OOB_EI_IX_INCLUDE_SYNOPSIS) )
        {
            if ((actual_event->evt.synopsis != EIT_DATA_INVALID) &&
                (inter_header->day_synopsis[actual_event->start_day]->tag != NULL))
            {
                if (CMIMemoryLock(inter_header->day_synopsis[actual_event->start_day]->tag, (void**)&synopsis_header) == OK)
                {
                    CopyTextOut((unsigned int)actual_event->synopsis_length,
                                (USHORT *)&max_syn_len,/*CQ 968843*/
                                (UBYTE *)grid_event->synopsis,
                                &((UBYTE*)synopsis_header)[actual_event->evt.synopsis]);
                    (void)CMIMemoryUnlock(inter_header->day_synopsis[actual_event->start_day]->tag);
                }
            }
        }

    /* now get the crid information if its being asked in the info_req_flag */
        if ((info_req_flag & INCLUDE_CRID_INFO) &&
            (actual_event->extended_info_length > 0) &&
            (grid_event->event_crid_info!= NULL))
        {
            if (actual_event->evt.extended_info != EIT_DATA_INVALID)
            {
                SeriesInfo(&((UBYTE*)inter_header)[inter_header->chunk_size - actual_event->evt.extended_info],grid_event->event_crid_info);
            }
        }
    }
    return (OK);
}

#ifdef ENABLE_EITDB_SUPPORT
/*******************************************************************************
 *
 *  Function Name : EITDBGetNormEventStartTimeByEventId
 *  Description   : Fetches the start time of the event indicated by event id
 *
 *  Parameters    : [in] *norm_data_header => Norm data in which the event should be searched
 *                  [in] event_id => Event Id
 *                  [out] *event_start_time => Start time of the event
 *
 *  Changes       :
 *  Returns       : OK if the event is found else WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
STATUS EITDBGetNormEventStartTimeByEventId(EIT_NORM_DATA_HEADER *norm_data_header,USHORT event_id,
                                           NDS_TIME *event_start_time)
{
    EIT_EVT_NORM *events_start = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;
    EITDB_FUNC_ENTRY();
    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if((events_start != NULL) && (events_start[event_offset].event_id == event_id))
        {
             /*
             * determine the day offset from the event offset,
             * work backwards throught the array
             */
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }
            break;
        }
        event_offset++;
    }

    if(current_day != EIT_DATA_INVALID)
    {
        event_start_time->mjd += current_day;
        event_start_time->mutc = events_start[event_offset].start_time *DIS_START_TIME_OFFSET;
        status = OK;
    }
    EITDB_FUNC_EXIT(status);
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : EITDBGetInterEventStartTimeByEventId
 *  Description   : Fetches the start time of the event indicated by event id
 *
 *  Parameters    : [in] *inter_data_header => Inter data in which the event should
 *                                             be searched
 *                  [in] event_id => Event Id
 *                  [out] *event_start_time => Start time of the event
 *
 *  Changes       :
 *  Returns       : OK if the event is found else WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
STATUS EITDBGetInterEventStartTimeByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,USHORT event_id,
                                       NDS_TIME *event_start_time)
{
    EIT_NORM_INTERMEDIATE *events_start = NULL,*actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;
    EITDB_FUNC_ENTRY();
    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1];
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start != NULL)
            {
                if(events_start[event_offset].evt.event_id == event_id)
                {
                    actual_event = &events_start[event_offset];
                    break;
                }
                event_offset = events_start[event_offset].next_event;
            }
        }

        if(actual_event != NULL)
        {
            event_start_time->mjd += actual_event->start_day;
            event_start_time->mutc = actual_event->evt.start_time * DIS_START_TIME_OFFSET;
            status = OK;
        }
    }
    EITDB_FUNC_EXIT(status);
    return(status);
}

/*******************************************************************************
 *  Function Name : EITDBFetchNormEventIdByOffset
 *  Description   : This function fetches the event id of the event indicated by
 *                  the offset from the norm data
 *
 *  Parameters    : [in]*norm_data_header => Header for normal data
 *                  [in]event_offset_idx =>  Offset of the event for which the event id
 *                                           needs to be fetched
 *                  [out]*event_id => pointer to the varible holding the event id
 *
 *  Returns       : OK - if event offset is valid,
 *                  NOT_OK - if event offset is invalid
 ******************************************************************************/
STATUS EITDBFetchNormEventIdByOffset(EIT_NORM_DATA_HEADER *norm_data_header,USHORT event_offset_idx,USHORT *event_id)
{
    STATUS status = NOT_OK;
    EIT_EVT_NORM *start_of_events = NULL;
    EITDB_FUNC_ENTRY();
    if(event_offset_idx < norm_data_header->events_stored)
    {
        start_of_events = (EIT_EVT_NORM *)&norm_data_header[1];
        *event_id = start_of_events[event_offset_idx].event_id;
        status = OK;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDBFetchInterEventIdByOffset
 *  Description   : This function fetches the event id of the event indicated by
 *                  the offset from the inter data
 *
 *  Parameters    : [in]inter_header - Header for normal data
 *                  [in]event_offset_idx -  Offset of the event for which the event id
 *                                          needs to be fetched
 *                  [out]*event_id - pointer to the varible holding the event id
 *
 *  Returns       : OK - if event offset is valid,
 *                  NOT_OK - if event offset is invalid
 ******************************************************************************/
STATUS EITDBFetchInterEventIdByOffset(EIT_INTERMEDIATE_DATA_HEADER *inter_header,USHORT event_offset_idx,USHORT *event_id)
{
    STATUS status = NOT_OK;
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *inter_event = NULL;
    EITDB_FUNC_ENTRY();
    if(event_offset_idx < inter_header->events_stored)
    {
        start_of_events = (EIT_NORM_INTERMEDIATE *)&inter_header[1];
        inter_event = &start_of_events[inter_header->first_event];
        do
        {
            inter_event = &start_of_events[inter_event->next_event];
        }while(--event_offset_idx);

        *event_id = inter_event->evt.event_id;
        status = OK;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDBProcessSchEventPresent
 *  Description   : This function fetches the present norm event according to
 *                  the search time given
 *
 *  Parameters    : [in]*norm_data_header => Header for norm data
 *                  [out]*start_time => Found event's start time
 *                  [out]*event_duration => Found event's duration
 *                  [out]*event_id => Found event's id
 *                  [out]*event_offset => Found event's offset in the norm events list
 *                  [in]*search => The search params for searching the event
 *
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 ******************************************************************************/
STATUS EITDBProcessSchEventPresent(EIT_NORM_DATA_HEADER *norm_data_header,
                                   NDS_TIME *start_time,ULONG *event_duration,USHORT *event_id,
                                   USHORT *event_offset,DIS_SEARCH_TIMES *search)
{
    STATUS status = WARN_NOT_AVAILABLE;
    ULONG event_end_time;
    USHORT current_offset;
    USHORT next_offset = EIT_DATA_INVALID;
    USHORT day_offset = search->day;
    EIT_EVT_NORM *start_of_events = NULL, *current_event = NULL;
    BOOLEAN found_event = FALSE;
    USHORT actual_day = 0;
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    EITDB_FUNC_ENTRY();
    if (search->day < 4)
    {
        actual_day = start_time->mjd;
        start_of_events = ((EIT_EVT_NORM*)(void*)&norm_data_header[1]);
        /* jump to start of the day we are interested in */
        next_offset = current_offset = norm_data_header->day_first_event[search->day];
        /* Found an event which starts on the requested day */
        if (current_offset != EIT_DATA_INVALID)
        {
           current_event = &start_of_events[current_offset];
        }
        else
        {
            /* No event starts on this day, thus find the next event, thus we can
               reduce it by one to get the previous event */
            for (day_offset = search->day + 1; day_offset < 4; day_offset++)
            {
                next_offset = norm_data_header->day_first_event[day_offset];
                if (next_offset != EIT_DATA_INVALID)
                {
                    break;
                }
            }
            if (next_offset == EIT_DATA_INVALID)
            {
                next_offset = norm_data_header->events_stored;
            }
        }
        /* if the req_time is before the start of this days events*/
        if ((current_event != NULL) &&
            ((current_offset == EIT_DATA_INVALID) || (search->requested_time < current_event->start_time)))
        {
            day_offset = search->day;
            if (search->day != 0)
            {
                for (day_offset = search->day - 1; ; day_offset--)
                {
                    current_offset = norm_data_header->day_first_event[day_offset];

                    if (current_offset != EIT_DATA_INVALID)
                    {
                        break;
                    }
                }
            }
        }
        else
        {
            next_offset = norm_data_header->events_stored;
        }

        if (current_offset != EIT_DATA_INVALID)
        {
            current_event = &start_of_events[current_offset];
            actual_day -= (search->day - day_offset);
            search->requested_time += (DIS_DAY_SEC_OFFSET * (ULONG)(search->day - day_offset));
            search->day -= (search->day - day_offset);

            while(search->requested_time >= current_event->start_time)
            {
                event_end_time = CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating);

                /* should also work if req time is during last event and event duration runs into next day */
                if (search->requested_time < event_end_time)
                {
                    found_event = TRUE;
                    break;
                }
                ++current_offset;
                if (current_offset < next_offset)
                {
                    current_event = &start_of_events[current_offset];
                }
                else
                {
                    break;
                }
            }
        }

        if (found_event == TRUE)
        {
            start_time->mjd = actual_day;
            events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
            actual_event = &events_start[current_offset];
            *event_offset = current_offset;
            *event_duration = (((ULONG)actual_event->duration_rating) >> DIS_DURATION_SHIFT);
            *event_duration *= DIS_DURATION_OFFSET;
            *event_id = actual_event->event_id;
            start_time->mutc = actual_event->start_time * DIS_START_TIME_OFFSET;
            status = OK;
        }
        else
        {   /* if we have events left after the current event then we have found a gap in events.
               return WARN_EVENT_NOT_AVAILABLE so that app does NOT display 'info not available' message */
            if (current_offset <= norm_data_header->events_stored)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
        }
    }
    EITDB_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : EITDBProcessSchEventFollowing
 *  Description   : This function fetches the following norm event according to the search time given
 *
 *  Parameters    : [in]*norm_data_header => Header for norm data
 *                  [out]*start_time => Found event's start time
 *                  [out]*event_duration => Found event's duration
 *                  [out]*event_id => Found event's id
 *                  [out]*event_offset => Found event's offset in the norm events list
 *                  [in]*search => The search params for searching the event
 *                  [in]first_event => Flag to indicate if it is the first event being fetched or not
 *
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 ******************************************************************************/
STATUS EITDBProcessSchEventFollowing(EIT_NORM_DATA_HEADER *norm_data_header,NDS_TIME *start_time,
                                     ULONG *event_duration,USHORT *event_id,USHORT *event_offset,
                                     DIS_SEARCH_TIMES *search,BOOLEAN first_event)
{
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT current_offset = 0;
    /**** CQ792038 ****/
    /* The variable should be initialised to EIT_DATA_INVALID */
    USHORT next_offset = EIT_DATA_INVALID;
    USHORT next_day_offset = EIT_DATA_INVALID;
    USHORT next_day_count = 0;
    EIT_EVT_NORM *start_of_events = NULL;
    EIT_EVT_NORM *current_event = NULL;
    BOOLEAN found_event = FALSE;
    USHORT actual_day = 0;
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;
    EITDB_FUNC_ENTRY();
    if (search->day < 4)
    {
        start_of_events = ((EIT_EVT_NORM*)(void*)&norm_data_header[1]);
        current_offset = norm_data_header->day_first_event[search->day];
        actual_day = start_time->mjd;
        if (current_offset != EIT_DATA_INVALID)
        {
            /* get next valid day offset - so we don't over run to next day in the events loop */
            while(((search->day + next_day_count) < 3) && (next_day_offset == EIT_DATA_INVALID))
            {
                next_day_count++;
                next_day_offset = norm_data_header->day_first_event[search->day + next_day_count];
            }
            if (next_day_offset == EIT_DATA_INVALID)
            {
                next_day_offset = norm_data_header->events_stored;
            }
            /* run through events for this day */
            /* current event and offset should already = first event for this day */
            while(current_offset < next_day_offset)
            {
                current_event = &start_of_events[current_offset];
                /* should also work if req time is during last event and event duration runs into next day */
                if (first_event == TRUE)
                {
                    if (search->requested_time < current_event->start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                else
                {
                    if (search->requested_time <= current_event->start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                current_offset++;
            }
            if ((found_event == FALSE) && (current_offset < norm_data_header->events_stored))
            {
                /* got to end of day without finding the event so get next valid event */
                /*current offset will already = next event, so set found to TRUE and increment day */
                actual_day += next_day_count;
                search->day += next_day_count;
                found_event = TRUE;
            }
        } /* if (current_offset != EIT_DATA_INVALID) */
        else
        {
            /* If not even a single event started on this interested day, offset
               will become invalid, but there could be events on the next day */
            for (next_day_offset = search->day + 1; next_day_offset < 4; next_day_offset++)
            {
                next_offset = norm_data_header->day_first_event[next_day_offset];
                if (next_offset != EIT_DATA_INVALID)
                {
                    break;
                }
            }
            if (next_offset != EIT_DATA_INVALID)
            {
                current_offset = next_offset;
                actual_day += (next_day_offset - search->day);
                search->day += (next_day_offset - search->day);
                found_event = TRUE;
            }
            else
            {
                current_offset = norm_data_header->events_stored - 1; /* offset starts from 0 */
            }
        } /* else of if (current_offset != EIT_DATA_INVALID) */

        if (found_event == TRUE)
        {
            start_time->mjd = actual_day;
            events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
            actual_event = &events_start[current_offset];
            *event_offset = current_offset;
            *event_duration = (((ULONG)actual_event->duration_rating) >> DIS_DURATION_SHIFT);
            *event_duration *= DIS_DURATION_OFFSET;
            *event_id = actual_event->event_id;
            start_time->mutc = actual_event->start_time * DIS_START_TIME_OFFSET;
            status = OK;
        }
        else
        {
            if (current_offset <= norm_data_header->events_stored)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
        }
    }
    EITDB_FUNC_EXIT(status);
    return (status);
}


/*******************************************************************************
 *  Function Name : EITDBProcessSchInterEventPresent
 *  Description   : This function fetches the present inter event according to the search time given
 *
 *  Parameters    : [in]*inter_data_header => Header for inter data
 *                  [out]*start_time => Found event's start time
 *                  [out]*event_duration => Found event's duration
 *                  [out]*event_id => Found event's id
 *                  [out]*event_offset => Found event's offset in the inter events list
 *                  [in]*search => The search params for searching the event
 *
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 ******************************************************************************/
STATUS EITDBProcessSchInterEventPresent(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                        NDS_TIME *start_time,ULONG *event_duration,USHORT *event_id,
                                        USHORT *event_offset,DIS_SEARCH_TIMES *search)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL,*current_event = NULL;
    ULONG event_end_time;
    BOOLEAN found_event = FALSE;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count;
    USHORT actual_day = 0;
    EITDB_FUNC_ENTRY();
    if ((search->day < 4) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        actual_day = start_time->mjd;
        start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1]);

        /* get first event for search day */
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Searching for event. Search Day: %d",search->day));

        event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)search->day);

        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"First interday Event Count: %d",event_count));

        /* if the req_time is before the start of this days events */
        if ((event_count == EIT_DATA_INVALID) || (search->requested_time < current_event->evt.start_time))
        {
            /* find first event of previous valid day and update search day and req_time  */
            event_count = EIT_DATA_INVALID;

            while ((search->day > 0) && (event_count == EIT_DATA_INVALID))
            {
                search->day--;
                actual_day--;
                search->requested_time += DIS_DAY_SEC_OFFSET;
                /* get first event for search day */
                event_count = GetFirstInterDayEvent(&current_event,inter_data_header,(UBYTE)search->day);
            }
        }

        /* run through events for this day */
        /* current event and offset should already = first event for search day */
        while((NULL != current_event) && (current_event->evt.start_time <= search->requested_time) &&
                (current_event->start_day == search->day) && (event_count < inter_data_header->events_stored))
        {
            event_end_time = CALCULATE_EVENT_END_TIME(current_event->evt.start_time, current_event->evt.duration_rating);

            if (search->requested_time < event_end_time)
            {
                found_event = TRUE;
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Event found. Event Count: %d",event_count));
                break;
            }

            if (current_event->next_event != EIT_DATA_INVALID)
            {
                current_event = &start_of_events[current_event->next_event];
            }
            event_count++;
        }

        if ((current_event != NULL) && (found_event == TRUE))
        {
            start_time->mjd = actual_day;
            start_time->mutc = current_event->evt.start_time * DIS_START_TIME_OFFSET;
            *event_duration = (((ULONG)current_event->evt.duration_rating) >> DIS_DURATION_SHIFT);
            *event_duration *= DIS_DURATION_OFFSET;
            *event_offset = event_count;
            *event_id = current_event->evt.event_id;
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Event found. Event ID: %d",*event_id));
            status = OK;
        }
        else
        {   /* if we have events left after the current event then we have found a gap in events.
               return WARN_EVENT_NOT_AVAILABLE so that app does NOT display 'info not available' message */
            if (event_count < inter_data_header->events_stored)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
            else if(event_count == inter_data_header->events_stored)
            {
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"EITDBProcessSchInterEventPresent","No more event avaiable. Event count: %u",
                                                                                               event_count));
                status = WARN_NO_MORE_EVENT_AVAILABLE;
            }
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"EITDBProcessSchInterEventPresent","Event not found. status: %x",status));
        }
    }
    EITDB_FUNC_EXIT(status);
    return (status);
}


/*******************************************************************************
 *  Function Name : EITDBProcessSchInterEventFollowing
 *  Description   : This function fetches the following inter event according to the search time given
 *
 *  Parameters    : [in]*inter_data_header => Header for inter data
 *                  [out]*start_time => Found event's start time
 *                  [out]*event_duration => Found event's duration
 *                  [out]*event_id => Found event's id
 *                  [out]*event_offset => Found event's offset in the inter events list
 *                  [in]*search => The search params for searching the event
 *                  [in]first_event => Flag to indicate if it is the first event being fetched or not
 *
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 ******************************************************************************/
STATUS EITDBProcessSchInterEventFollowing(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,NDS_TIME *start_time,
                                          ULONG *event_duration,USHORT *event_id,USHORT *event_offset,
                                          DIS_SEARCH_TIMES *search,BOOLEAN first_event)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    BOOLEAN found_event = FALSE;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count = 0;
    USHORT day_offset = search->day;
    USHORT actual_day = 0;
    EITDB_FUNC_ENTRY();
    if ((search->day < 4) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        actual_day = start_time->mjd;
        start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1]);

        /* get first event for search day */
        event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)search->day);

        if ((current_event != NULL) && (event_count != EIT_DATA_INVALID))
        {
            /* run through events for this day */
            while((current_event->start_day == search->day) &&
                   (event_count < inter_data_header->events_stored))
            {
                /*should also work if req time is during last event and event duration runs into next day*/
                if (first_event == TRUE)
                {
                    if (search->requested_time < current_event->evt.start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                else
                {
                    if (search->requested_time <= current_event->evt.start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }

                if (current_event->next_event != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_event->next_event];
                }
                event_count++;
            }

            if ((found_event == FALSE) && (event_count < inter_data_header->events_stored))
            {
                /*got to end of day but not end of events without finding the event so get next valid event current_event will already = next event
                * on next day, so set found to TRUE and increment day*/
                actual_day += (current_event->start_day - search->day);
                found_event = TRUE;
            }
        }
        else
        {
            /* If not even a single event started on this interested day, offset will become invalid, but there could be events on the next day */
            while ((search->day < 3) && (event_count == EIT_DATA_INVALID))
            {
                search->day++;
                event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)search->day);
            }

            if ((current_event != NULL) && (event_count != EIT_DATA_INVALID))
            {
                actual_day += (current_event->start_day - day_offset);
                found_event = TRUE;
            }
        }

        if ((current_event != NULL) && (found_event == TRUE))
        {
            start_time->mjd = actual_day;
            start_time->mutc = current_event->evt.start_time * DIS_START_TIME_OFFSET;
            *event_duration = (((ULONG)current_event->evt.duration_rating) >> DIS_DURATION_SHIFT);
            *event_duration *= DIS_DURATION_OFFSET;
            *event_offset = event_count;
            *event_id = current_event->evt.event_id;
            status = OK;
        }
        else
        {
            if (event_count < inter_data_header->events_stored)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
            else if(event_count == inter_data_header->events_stored)
            {
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"EITDBProcessSchInterEventFollowing","No more event avaiable. Event count: %u",
                                                                                               event_count));
                status = WARN_NO_MORE_EVENT_AVAILABLE;
            }
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"EITDBProcessSchInterEventPresent","Event not found. status: %x",status));
        }
    }
    EITDB_FUNC_EXIT(status);
    return (status);
}
#endif


/*******************************************************************************
 *  Function Name : GridWindowProcessSchEventPresent
 *  Description   : this function shcedules the present event
 *
 *  Parameters    : norm_data_header - Header for normal data
 *                       max_size -  maximum length of event name
 *                      max_synopsis_len - aximum length of synopsis
 *                      grid_event -  information about the event
 *                      search - Parameters for search
 *                      info_req_flag - flag indicating if we need to copy
 *                      synopsis and CRID info for the event
 *
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 ******************************************************************************/
STATUS GridWindowProcessSchEventPresent(
                    EIT_NORM_DATA_HEADER *norm_data_header,
                    UBYTE max_size,
                    UBYTE max_synopsis_len,
                    GRID_EVENT_INFO *grid_event,
                    DIS_SEARCH_TIMES *search,
                    USHORT info_req_flag)
{
    STATUS status = WARN_NOT_AVAILABLE;
    ULONG event_end_time;
    USHORT current_offset;
    USHORT next_offset = EIT_DATA_INVALID;
    USHORT day_offset = search->day;
    EIT_EVT_NORM *start_of_events = NULL, *current_event = NULL;
    BOOLEAN found_event = FALSE;
    USHORT actual_day = 0;

    if (search->day < 4)
    {
        actual_day = grid_event->start_date_time.mjd;
        start_of_events = ((EIT_EVT_NORM*)(void*)&norm_data_header[1]);
        /* jump to start of the day we are interested in */
        next_offset = current_offset = norm_data_header->day_first_event[search->day];

        /* Found an event which starts on the requested day */
        if (current_offset != EIT_DATA_INVALID)
        {
           current_event = &start_of_events[current_offset];
        }
        else
        {
            /* No event starts on this day, thus find the next event, thus we can
               reduce it by one to get the previous event */
            for (day_offset = search->day + 1; day_offset < 4; day_offset++)
            {
                next_offset = norm_data_header->day_first_event[day_offset];
                if (next_offset != EIT_DATA_INVALID)
                {
                    break;
                }
            }

            if (next_offset == EIT_DATA_INVALID)
            {
                next_offset = norm_data_header->events_stored;
            }
        }

        /* if the req_time is before the start of this days events*/
        if ((current_event != NULL) &&
            ((current_offset == EIT_DATA_INVALID) || (search->requested_time < current_event->start_time)))
        {
            day_offset = search->day;
            if (search->day != 0)
            {
                for (day_offset = search->day - 1; ; day_offset--)
                {
                    current_offset = norm_data_header->day_first_event[day_offset];

                    if (current_offset != EIT_DATA_INVALID)
                    {
                        break;
                    }
                }
            }
        }
        else
        {
            next_offset = norm_data_header->events_stored;
        }

        if (current_offset != EIT_DATA_INVALID)
        {
            current_event = &start_of_events[current_offset];
            actual_day -= (search->day - day_offset);
            search->requested_time += (DIS_DAY_SEC_OFFSET * (ULONG)(search->day - day_offset));
            search->day -= (search->day - day_offset);

            while(search->requested_time >= current_event->start_time)
            {
                event_end_time = CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating);

                /* should also work if req time is during last event and event duration runs into next day */
                if (search->requested_time < event_end_time)
                {
                    found_event = TRUE;
                    break;
                }

                ++current_offset;

                if (current_offset < next_offset)
                {
                    current_event = &start_of_events[current_offset];
                }
                else
                {
                    break;
                }
            }
        }

        if (found_event == TRUE)
        {
            grid_event->start_date_time.mjd = actual_day;
            /*status = copy event out to grid_event. Grid event start day is set
            before ProcessSchEventPresent() is called */
            status = GridWindowCopyNormEventOut(grid_event, search->day,
                        current_offset, max_size, max_synopsis_len, norm_data_header, info_req_flag);
        }
        else
        {   /* if we have events left after the current
               event then we have found a gap in events.
               return WARN_EVENT_NOT_AVAILABLE so that
               app does NOT display 'info not available' message */
            if (current_offset <= norm_data_header->events_stored)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
        }
    }

    return (status);
}
/*******************************************************************************
 *  Function Name : GridWindowProcessSchEventFollowing
 *  Description   : this function shcedules the following event
 *
 *  Parameters    : norm_data_header - Header for normal data
 *                       max_size -  maximum length of event name
 *                      max_synopsis_len - aximum length of synopsis
 *                      grid_event -  information about the event
 *                      search - Parameters for search
 *                      info_req_flag - flag indicating if we need to copy
 *                      synopsis and CRID info for the event
 *
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 ******************************************************************************/
STATUS GridWindowProcessSchEventFollowing(
                    EIT_NORM_DATA_HEADER *norm_data_header,
                    UBYTE max_size,UBYTE max_synopsis_len,
                    GRID_EVENT_INFO *grid_event,
                    DIS_SEARCH_TIMES *search,
                    BOOLEAN first_event,
                    USHORT info_req_flag)
{
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT current_offset = 0;
    /**** CQ792038 ****/
    /* The variable should be initialised to EIT_DATA_INVALID */
    USHORT next_offset = EIT_DATA_INVALID;
    USHORT next_day_offset = EIT_DATA_INVALID;
    USHORT next_day_count = 0;
    EIT_EVT_NORM *start_of_events = NULL;
    EIT_EVT_NORM *current_event = NULL;
    BOOLEAN found_event = FALSE;
    USHORT actual_day = 0;

    if (search->day < 4)
    {
        start_of_events = ((EIT_EVT_NORM*)(void*)&norm_data_header[1]);
        current_offset = norm_data_header->day_first_event[search->day];
        actual_day = grid_event->start_date_time.mjd;
        if (current_offset != EIT_DATA_INVALID)
        {
            /* get next valid day offset - so we don't over run to next day in the events loop */
            while(((search->day + next_day_count) < 3) && (next_day_offset == EIT_DATA_INVALID))
            {
                next_day_count++;
                next_day_offset = norm_data_header->day_first_event[search->day + next_day_count];
            }

            if (next_day_offset == EIT_DATA_INVALID)
            {
                next_day_offset = norm_data_header->events_stored;
            }

            /* run through events for this day */
            /* current event and offset should already = first event for this day */
            while(current_offset < next_day_offset)
            {
                current_event = &start_of_events[current_offset];

                /* should also work if req time is during last event and event duration runs into next day */
                if (first_event == TRUE)
                {
                    if (search->requested_time < current_event->start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                else
                {
                    if (search->requested_time <= current_event->start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                current_offset++;
            }

            if ((found_event == FALSE) && (current_offset < norm_data_header->events_stored))
            {
                /* got to end of day without finding the event so get next valid event */
                /*current offset will already = next event, so set found to TRUE and increment day */
                actual_day += next_day_count;
                search->day += next_day_count;
                found_event = TRUE;
            }
        } /* if (current_offset != EIT_DATA_INVALID) */
        else
        {
            /* If not even a single event started on this interested day, offset
               will become invalid, but there could be events on the next day */
            for (next_day_offset = search->day + 1; next_day_offset < 4; next_day_offset++)
            {
                next_offset = norm_data_header->day_first_event[next_day_offset];
                if (next_offset != EIT_DATA_INVALID)
                {
                    break;
                }
            }

            if (next_offset != EIT_DATA_INVALID)
            {
                current_offset = next_offset;
                actual_day += (next_day_offset - search->day);
                search->day += (next_day_offset - search->day);
                found_event = TRUE;
            }
            else
            {
                current_offset = norm_data_header->events_stored - 1; /* offset starts from 0 */
            }
        } /* else of if (current_offset != EIT_DATA_INVALID) */

        if (found_event == TRUE)
        {
            grid_event->start_date_time.mjd = actual_day;
            /* status = copy event out to grid_event. Remember that the start day is already set! */
            status = GridWindowCopyNormEventOut(grid_event, search->day, current_offset, max_size, max_synopsis_len, norm_data_header, info_req_flag);
        }
        else
        {
            if (current_offset <= norm_data_header->events_stored)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
        }
    }
    return (status);
}
/*******************************************************************************
 *  Function Name : GridWindowProcessSchInterEventPresent
 *  Description   : this function shcedules the present inter event
 *
 *  Parameters    : inter_data_header - Header for normal data
 *                       max_size -  maximum length of inter event name
 *                      max_synopsis_len - aximum length of synopsis
 *                      grid_event -  information about the event
 *                      search - Parameters for search
 *                      info_req_flag - flag indicating if we need to copy
 *                      synopsis and CRID info for the event
 *
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 ******************************************************************************/
STATUS GridWindowProcessSchInterEventPresent(
                    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                    UBYTE max_size,UBYTE max_synopsis_len,
                    GRID_EVENT_INFO *grid_event,
                    DIS_SEARCH_TIMES *search,
                    USHORT info_req_flag)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    ULONG event_end_time;
    BOOLEAN found_event = FALSE;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count;
    USHORT actual_day = 0;

    if ((search->day < 4) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        actual_day = grid_event->start_date_time.mjd;
        start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1]);

        /* get first event for search day */
        event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)search->day);

        /* if the req_time is before the start of this days events */
        if ((event_count == EIT_DATA_INVALID) || (search->requested_time < current_event->evt.start_time))
        {
            /* find first event of previous valid day and update search day and req_time  */
            event_count = EIT_DATA_INVALID;

            while ((search->day > 0) && (event_count == EIT_DATA_INVALID))
            {
                search->day--;
                actual_day--;
                search->requested_time += DIS_DAY_SEC_OFFSET;
                /* get first event for search day */
                event_count = GetFirstInterDayEvent(&current_event,
                                                    inter_data_header,
                                                    (UBYTE)search->day);
            }
        }

        /* run through events for this day */
        /* current event and offset should already = first event for search day */
        while((NULL != current_event) && (current_event->evt.start_time <= search->requested_time) &&
                (current_event->start_day == search->day) &&
                (event_count < inter_data_header->events_stored))
        {
            event_end_time = CALCULATE_EVENT_END_TIME(current_event->evt.start_time, current_event->evt.duration_rating);

            if (search->requested_time < event_end_time)
            {
                found_event = TRUE;
                break;
            }

            if (current_event->next_event != EIT_DATA_INVALID)
            {
                current_event = &start_of_events[current_event->next_event];
            }
            event_count++;
        }

        if ((current_event != NULL) && (found_event == TRUE))
        {
            grid_event->start_date_time.mjd = actual_day;
            status = GridWindowCopyInterEventOut(grid_event, current_event, max_size, max_synopsis_len, inter_data_header, info_req_flag);
        }
        else
        {   /* if we have events left after the current
               event then we have found a gap in events.
               return WARN_EVENT_NOT_AVAILABLE so that
               app does NOT display 'info not available' message */
            if (event_count < inter_data_header->events_stored)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
        }
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : GridWindowProcessSchInterEventFollowing
 *  Description   : this function shcedules the inter following event
 *
 *  Parameters    : inter_data_header - Header for normal data
 *                       max_size -  maximum length of event name
 *                      max_synopsis_len - aximum length of synopsis
 *                      grid_event -  information about the event
 *                      search - Parameters for search
 *                      info_req_flag - flag indicating if we need to copy
 *                      synopsis and CRID info for the event
 *
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 ******************************************************************************/
STATUS GridWindowProcessSchInterEventFollowing(
                        EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                        UBYTE max_size,UBYTE max_synopsis_len,
                        GRID_EVENT_INFO *grid_event,
                        DIS_SEARCH_TIMES *search,
                        BOOLEAN first_event,
                        USHORT info_req_flag)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    BOOLEAN found_event = FALSE;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count = 0;
    USHORT day_offset = search->day;
    USHORT actual_day = 0;

    if ((search->day < 4) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        actual_day = grid_event->start_date_time.mjd;
        start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1]);

        /* get first event for search day */
        event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)search->day);

        if ((current_event != NULL) && (event_count != EIT_DATA_INVALID))
        {
            /* run through events for this day */
            while((current_event->start_day == search->day) &&
                   (event_count < inter_data_header->events_stored))
            {
                /*
                 * should also work if req time is during last event and event
                 * duration runs into next day
                 */
                if (first_event == TRUE)
                {
                    if (search->requested_time < current_event->evt.start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                else
                {
                    if (search->requested_time <= current_event->evt.start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }

                if (current_event->next_event != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_event->next_event];
                }
                event_count++;
            }

            if ((found_event == FALSE) && (event_count < inter_data_header->events_stored))
            {
                /*
                * got to end of day but not end of events without finding the event
                * so get next valid event current_event will already = next event
                * on next day, so set found to TRUE and increment day
                */
                actual_day += (current_event->start_day - search->day);
                found_event = TRUE;
            }
        }
        else
        {
            /* If not even a single event started on this interested day, offset
               will become invalid, but there could be events on the next day */
            while ((search->day < 3) && (event_count == EIT_DATA_INVALID))
            {
                search->day++;
                event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)search->day);
            }

            if ((current_event != NULL) && (event_count != EIT_DATA_INVALID))
            {
                actual_day += (current_event->start_day - day_offset);
                found_event = TRUE;
            }
        }

        if ((current_event != NULL) && (found_event == TRUE))
        {
            grid_event->start_date_time.mjd = actual_day;
            status = GridWindowCopyInterEventOut(grid_event, current_event, max_size,max_synopsis_len, inter_data_header, info_req_flag);
        }
        else
        {
            if (event_count < inter_data_header->events_stored)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
        }
    }
    return (status);
}

#ifdef CIRCULAR_GUIDE_SUPPORT
/*******************************************************************************
 *  Function Name : CopyEventData
 *  Description   : This fuction copies the single event information either from INTER or NORM into GRID_EVENT_INFO.
 *  Parameters    : GRID_EVENT_INFO *grid_event, EIT_EVT_NORM *actual_event, USHORT event_start_date
 *  Changes       : GRID_EVENT_INFO
 *  Returns       : none
 ******************************************************************************/
static void CopyEventData(GRID_EVENT_INFO *grid_event, EIT_EVT_NORM *actual_event, USHORT event_start_date )
{
    grid_event->start_date_time.mjd = event_start_date;
    grid_event->start_date_time.mutc = actual_event->start_time;
    grid_event->start_date_time.mutc *= DIS_START_TIME_OFFSET;
    grid_event->event_id             = actual_event->event_id;
    grid_event->event_content        = actual_event->content;
    grid_event->event_rating         = (UBYTE)(actual_event->duration_rating & DIS_RATING_MASK);
    grid_event->event_duration       = (((ULONG)actual_event->duration_rating) >> DIS_DURATION_SHIFT);
    grid_event->event_duration       *= DIS_DURATION_OFFSET;
}


/*******************************************************************************
 *  Function Name : CalculateNormEventStartDate
 *  Description   : This fuction calculates the input event's start date in NORM data.
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data,USHORT evt_offset, USHORT sub_table_start_date
 *  Changes       : none
 *  Returns       : USHORT (event start date in mjd)
 ******************************************************************************/
static USHORT CalculateNormEventStartDate(EIT_NORM_DATA_HEADER *norm_data,USHORT evt_offset, USHORT sub_table_start_date)
{
    USHORT day_offset = 0;

    for (day_offset = 0; day_offset < 4; day_offset++)
    {
        if (evt_offset < norm_data->day_first_event[day_offset])
        {
            break;
        }
    }

    day_offset--;
    return sub_table_start_date + day_offset;
}

/*******************************************************************************
 *  Function Name : CalculateForwardNormEventCopyOffset
 *  Description   : This fuction calculates the event start copy offset and end copy offset in NORM data, from where the
 *                  event information has to be copied into the GRID_EVENT_INFO.
 *  Parameters    : CIRC_NORM_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,EIT_NORM_DATA_HEADER *norm_data
 *  Changes       : CIRC_NORM_GRID_EVT_OFFSET_REQ
 *  Returns       : none
 ******************************************************************************/
static void CalculateForwardNormEventCopyOffset(CIRC_NORM_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,
                                        EIT_NORM_DATA_HEADER *norm_data)
{
    /* If the request evt offset is greater than present evt offset, copy the evts from req. evt offset itself */
    if (circ_grid_offset_req->request_event_offset > circ_grid_offset_req->present_event_offset)
    {
        circ_grid_offset_req->event_start_offset = circ_grid_offset_req->request_event_offset;
    }
    else /* if request_event_offset is 0 for Sn to S0 wrap around or equal to present_event_offset */
    {
        /* If the present evt offset is greater or equal to req evt offset, copy the evts from present evt offset itself */
        circ_grid_offset_req->event_start_offset = circ_grid_offset_req->present_event_offset;
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateForwardNormEventCopyOffset",
            "evtstored(%d) RequestEvtOff(%d) PresentEvtOff(%d) start_copy_offset(%d) evtsReq(%d)",
            norm_data->events_stored,
            circ_grid_offset_req->request_event_offset,
            circ_grid_offset_req->present_event_offset,
            circ_grid_offset_req->event_start_offset,
            circ_grid_offset_req->num_events_reqd));

    /* Required no. of events are available in curr subtable */
    if ((norm_data->events_stored - circ_grid_offset_req->event_start_offset) >= circ_grid_offset_req->num_events_reqd)
    {
        circ_grid_offset_req->event_end_offset = circ_grid_offset_req->event_start_offset + circ_grid_offset_req->num_events_reqd - 1;
    }
    else
    {
        /* Required no. of evts unavailable in curr. subtable. So copy the available evts in curr. subtable
           before switching to next subtable */
        circ_grid_offset_req->event_end_offset = norm_data->events_stored - 1;
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateForwardNormEventCopyOffset", "CopyOff{start:%d, end:%d)",
            circ_grid_offset_req->event_start_offset,
            circ_grid_offset_req->event_end_offset));
}

/*******************************************************************************
 *  Function Name : CalculateBackwardNormEventCopyOffset
 *  Description   : This fuction calculates the event start copy offset and end copy offset in NORM data while querying in
 *                  backward direction.
 *  Parameters    : CIRC_NORM_GRID_EVT_OFFSET_REQ   *circ_grid_offset_req
 *  Changes       : CIRC_NORM_GRID_EVT_OFFSET_REQ
 *  Returns       : none
 ******************************************************************************/
static void CalculateBackwardNormEventCopyOffset(CIRC_NORM_GRID_EVT_OFFSET_REQ   *circ_grid_offset_req)
{
    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateBackwardNormEventCopyOffset", "RequestEvtOff(%d) PresentEvtOff(%d) evtsReq(%d)",
            circ_grid_offset_req->request_event_offset,
            circ_grid_offset_req->present_event_offset,
            circ_grid_offset_req->num_events_reqd));

    /* Required no. of events available in current subtable */
    if ((circ_grid_offset_req->request_event_offset - circ_grid_offset_req->present_event_offset) >= circ_grid_offset_req->num_events_reqd)
    {
        circ_grid_offset_req->event_start_offset = circ_grid_offset_req->request_event_offset - circ_grid_offset_req->num_events_reqd;
        circ_grid_offset_req->event_end_offset = circ_grid_offset_req->request_event_offset - 1;
    }
    else
    {
        /* Required no. of events unavailable in current subtable,. Copy the availablke events from present event
           before acquiring the remaining events from the previous subtable */
        circ_grid_offset_req->event_start_offset = circ_grid_offset_req->present_event_offset;
        circ_grid_offset_req->event_end_offset = circ_grid_offset_req->request_event_offset - 1;
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateBackwardNormEventCopyOffset", "CopyOff{start:%d, end:%d)",
            circ_grid_offset_req->event_start_offset,
            circ_grid_offset_req->event_end_offset));
}


/*******************************************************************************
 *  Function Name : FindNextDayEventOffset
 *  Description   : This fuction calculates the next day event offset for the input day offset.
 *                  If the input day offset is last day of present subtable, then next day event offset
 *                  will the event stored of that subtable.
 *  Parameters    : UBYTE day_offset, EIT_NORM_DATA_HEADER *norm_data
 *  Changes       : none
 *  Returns       : USHORT
 ******************************************************************************/
static USHORT FindNextDayEventOffset(UBYTE day_offset, EIT_NORM_DATA_HEADER *norm_data)
{
    USHORT next_day_event_offset = 0;
    UBYTE curr_day_offset = 0;

    for (curr_day_offset = day_offset; curr_day_offset < 3; curr_day_offset++)
    {
        next_day_event_offset = norm_data->day_first_event[curr_day_offset + 1];
        if (next_day_event_offset == EIT_DATA_INVALID)
        {
            /* No events in this day, so continue till valid event day offset found */
            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNextDayEventOffset", "No events in day(%d).. continue", curr_day_offset));
            continue;
        }
        break;
    }

    if (curr_day_offset == 3)
    {
        next_day_event_offset =  norm_data->events_stored;
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNextDayEventOffset", "cur_day_offset(%d) next_day_event_offset(%d)",
            curr_day_offset,
            next_day_event_offset));

    return next_day_event_offset;
}

/*******************************************************************************
 *  Function Name : FindNormEventOffset
 *  Description   : This fuction calculates the requested event's offset in NORM data.
 *                  This function's input "request_time" shall be either "present event time"
 *                  or "request event time".
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data,NDS_TIME *request_time,UBYTE day_offset,
 *                  USHORT sub_table_start_date,USHORT *event_offset
 *  Changes       : none
 *  Returns       : BOOLEAN
 ******************************************************************************/
static BOOLEAN FindNormEventOffset(EIT_NORM_DATA_HEADER *norm_data,
                                NDS_TIME *request_time,
                                UBYTE day_offset,
                                USHORT sub_table_start_date,
                                USHORT *event_offset)
{
    EIT_EVT_NORM *event_start = NULL;
    EIT_EVT_NORM *current_event = NULL;
    BOOLEAN found_offset = TRUE;
    USHORT event_day_offset = 0;
    USHORT next_day_event_offset = 0;
    UBYTE cur_day_offset = 0;

    *event_offset = 0;
    event_start = ((EIT_EVT_NORM*)(void*)&norm_data[1]);

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNormEventOffset", "day:%d ST_StartDate:%d evtstored(%d)",
            day_offset,
            sub_table_start_date,
            norm_data->events_stored));

    /* Find the valid event day offset */
    for (cur_day_offset = day_offset; cur_day_offset < 4; cur_day_offset++)
    {
        event_day_offset = norm_data->day_first_event[cur_day_offset];
        if (event_day_offset == EIT_DATA_INVALID)
        {
            /* No events in this day, so continue till valid event day offset found */
            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNormEventOffset", "No events in day(%d).. continue", cur_day_offset));
            continue;
        }

        current_event = &event_start[event_day_offset];
        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNormEventOffset", "Search evt for day:%d dayOff:%d date:%d I/P(date:%d STime:%d) 1stEvtEndTime:%d evtstored(%d)",
                cur_day_offset,
                event_day_offset,
                (sub_table_start_date + cur_day_offset),
                request_time->mjd,
                request_time->mutc,
                CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating),
                norm_data->events_stored));

        /* CQ 1268330 */
        /* Find next day event offfset, so that the event search should happen only within the request day offset */
        next_day_event_offset = FindNextDayEventOffset(day_offset, norm_data);

        while ((event_day_offset < norm_data->events_stored) &&
                (event_day_offset < next_day_event_offset) &&
                ((sub_table_start_date + cur_day_offset) == request_time->mjd)&&
                 (request_time->mutc >= CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating)))
        {
            EIT_CIRCULAR_LEVEL2_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNormEventOffset", "ReqDateTime(%d %d) Curr_event{STime:%d; EndTime:%d Evtoff:%d date:%d} evtstored(%d)",
                    request_time->mjd,
                    request_time->mutc,
                    current_event->start_time,
                    CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating),
                    event_day_offset,
                    (sub_table_start_date + cur_day_offset),
                    norm_data->events_stored));

            event_day_offset++;
            current_event = &event_start[event_day_offset];
        }
        /* Successfully found event */
        break;
    }

    *event_offset = event_day_offset;

    /* cur_day_offset == 4, will occur for 4th day event query in ST1, in which ST1 has only 3days of info */
    if ((cur_day_offset == 4))
    {
        found_offset = FALSE;
        *event_offset = norm_data->events_stored;
        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNormEventOffset", "No events in 4th day, hence fetch from last event off(%d)", *event_offset));
    }
    else if (event_day_offset == norm_data->events_stored)
    {
        EIT_CIRCULAR_ERR_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindNormEventOffset", "Max events in a subtable reached, fetch from last event off(%d)"));
        found_offset = FALSE;
    }

    return found_offset;
}

/*******************************************************************************
 *  Function Name : CopyNormEventData
 *  Description   : This fuction copies the multiple event information from event start offset till event end offset
 *                  from NORM data into GRID_EVENT_INFO.
 *  Parameters    : EIT_NORM_DATA_HEADER *norm_data,USHORT evt_start_copy_offset,USHORT sub_table_start_date,
 *                  GRID_EVENT_INFO *grid_event,UBYTE max_title_length,USHORT  num_of_events
 *  Changes       : GRID_EVENT_INFO
 *  Returns       : none
 ******************************************************************************/
static void CopyNormEventData( EIT_NORM_DATA_HEADER *norm_data,
                        USHORT evt_start_copy_offset,
                        USHORT sub_table_start_date,
                        GRID_EVENT_INFO *grid_event,
                        UBYTE max_title_length,
                        USHORT  num_of_events)
{
    EIT_EVT_NORM *event_start = NULL;
    EIT_EVT_NORM *current_event = NULL;

    event_start = ((EIT_EVT_NORM*)(void*)&norm_data[1]);
    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyNormEventData", "NoOfEvtsToCopy(%d)",num_of_events));
    while (num_of_events--)
    {
        /* Copy the event information from evt_start_copy_offset in Norm data */
        current_event = &event_start[evt_start_copy_offset];
        grid_event->start_date_time.mjd = CalculateNormEventStartDate(norm_data,
                                                                        evt_start_copy_offset,
                                                                        sub_table_start_date);

        CopyEventData( grid_event,current_event, grid_event->start_date_time.mjd);
        (void)GetEventName(norm_data, evt_start_copy_offset, grid_event->event_title, max_title_length);
        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyNormEventData", "evt_offset:%d EvtId:%d, [%d STime:%d EndTime:%d], Dur:%d, Title:%s Addr:0x%x",
                evt_start_copy_offset,
                grid_event->event_id,
                grid_event->start_date_time.mjd,
                (grid_event->start_date_time.mutc / DIS_START_TIME_OFFSET),
                CALCULATE_EVENT_END_TIME((grid_event->start_date_time.mutc / DIS_START_TIME_OFFSET), (grid_event->event_duration / DIS_START_TIME_OFFSET)),
                (grid_event->event_duration / DIS_START_TIME_OFFSET),
                grid_event->event_title,
                grid_event));

        grid_event++;
        evt_start_copy_offset++;
    }
}

/*******************************************************************************
 *  Function Name : SortEventData
 *  Description   : This fuction sort multiple event information from start index till end index in both NORM and INTER data.
 *                  This function is called when events copied from more than 1 subtable.
 *  Parameters    : GRID_EVENT_INFO *grid_event, UBYTE num_events_to_copy, UBYTE num_events_obt, UBYTE max_title_length
 *  Changes       : GRID_EVENT_INFO
 *  Returns       : none
 ******************************************************************************/
static void SortEventData(GRID_EVENT_INFO *grid_event, UBYTE num_events_to_copy, UBYTE num_events_obt, UBYTE max_title_length)
{
    UBYTE start_copy_index = num_events_obt;
    UBYTE end_copy_index = num_events_obt + num_events_to_copy;

    do
    {
        start_copy_index--;
        end_copy_index--;
        grid_event[end_copy_index].start_date_time = grid_event[start_copy_index].start_date_time;
        grid_event[end_copy_index].event_duration = grid_event[start_copy_index].event_duration;
        grid_event[end_copy_index].event_id = grid_event[start_copy_index].event_id;
        grid_event[end_copy_index].event_rating = grid_event[start_copy_index].event_rating;
        grid_event[end_copy_index].event_content = grid_event[start_copy_index].event_content;
        memcpy((grid_event[end_copy_index].event_title),
                (grid_event[start_copy_index].event_title), max_title_length);

    } while (start_copy_index);
}

/*******************************************************************************
 *  Function Name : ProcessCircularNormRequest
 *  Description   : This fuction gets the grid event details from NORM data. This function is called per SubTable query.
 *                  This function needs to be called again if the remaining events to be copied belongs to different subtable.
 *  Parameters    : CIRC_GRID_WINDOW_REQ *circ_grid_req, EIT_NORM_DATA_HEADER *norm_data, UBYTE day_offset
 *  Changes       : CIRC_GRID_WINDOW_REQ
 *  Returns       : Status
 ******************************************************************************/
STATUS ProcessCircularNormRequest(CIRC_GRID_WINDOW_REQ *circ_grid_req, EIT_NORM_DATA_HEADER *norm_data, UBYTE day_offset)
{
    STATUS status = OK;
    CIRC_NORM_GRID_EVT_OFFSET_REQ   circ_grid_offset_req = {NULL, 0, 0, 0, 0, 0};
    GRID_EVENT_INFO *grid_event = NULL;
    UBYTE max_num_events_reqd = 0;
    UBYTE num_events_obt = 0;
    UBYTE num_events_to_copy = 0;
    BOOLEAN found_request_offset = FALSE;

    do
    {
        max_num_events_reqd = circ_grid_req->grid_resp->no_of_events;
        num_events_obt = circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].no_of_events;

        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest","date:%d; day_off:%d; Max_Evt:%d; Num_obt:%d; Reverse:%s; Num_Av:%d",
                circ_grid_req->sub_table_start_date, day_offset, max_num_events_reqd, num_events_obt,
                ((circ_grid_req->backward_flag == FALSE) ? "FALSE": "TRUE"), norm_data->events_stored ));

        if (TRUE == circ_grid_req->backward_flag)
        {
            /* Because in reverse order, we must fill from top always, as evt sorting is done if copied from more than 1 subtable */
            grid_event = circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].p_grid_event;
        }
        else
        {
            grid_event = &(circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].p_grid_event[num_events_obt]);
        }

        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest", "Day:%d CurrDayOffset:%d curr_date_time:%d",
                day_offset,
                norm_data->day_first_event[day_offset],
                circ_grid_req->curr_date_time.mutc));

        circ_grid_offset_req.grid_date_time = &circ_grid_req->grid_req->start_date_time;
        circ_grid_offset_req.num_events_reqd = (max_num_events_reqd - num_events_obt);

        /* Find present event offset */
        if (FALSE == FindNormEventOffset(norm_data, &(circ_grid_req->curr_date_time), 0, circ_grid_req->sub_table_start_date, &circ_grid_offset_req.present_event_offset))
        {
            EIT_CIRCULAR_ERR_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest",
                    "SUSPICIOUS !!! PresentEventOffset not found curr_date_time(%d)",circ_grid_req->curr_date_time.mutc));
            break;
        }

        /* Find requested event offset */
        found_request_offset = FindNormEventOffset(norm_data, circ_grid_offset_req.grid_date_time, day_offset,
                                    circ_grid_req->sub_table_start_date, &circ_grid_offset_req.request_event_offset);

        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest",
                "Req_event_offset(%d) PresentEventOffset(%d) curr_date_time(%d)",
                circ_grid_offset_req.request_event_offset, circ_grid_offset_req.present_event_offset, circ_grid_req->curr_date_time.mutc));

        /* When backward query done across subtable, then last event utc time is given as input, which donot match
           in FindNormEventOffset till the events_stored are reached. In that case copy the evts from events_stored */
        if ((found_request_offset == FALSE) && (circ_grid_offset_req.request_event_offset == norm_data->events_stored))
        {
            circ_grid_offset_req.request_event_offset = norm_data->events_stored;
            found_request_offset = TRUE;
            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest", "Last Event of this Subtable. ReqEvtOffset:%d",circ_grid_offset_req.request_event_offset ));
        }

        /* Requested event found */
        if (found_request_offset == TRUE)
        {
            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest", "ReqEvtOffset:%d PresEvtoffset:%d num_events_reqd(%d)",
                      circ_grid_offset_req.request_event_offset, circ_grid_offset_req.present_event_offset, circ_grid_offset_req.num_events_reqd ));

            if (TRUE == circ_grid_req->backward_flag)
            {
                /* Backward query has started from present event, so go to previous subtable for event copy */
                if (circ_grid_offset_req.request_event_offset == circ_grid_offset_req.present_event_offset)
                {
                    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest", "Present event is same as Request_event_offset(%d)", circ_grid_offset_req.request_event_offset));
                    status = NOT_OK;
                    break;
                }

                /* Calculate the event start and end copy offset in backward query */
                CalculateBackwardNormEventCopyOffset(&circ_grid_offset_req);
            }
            else
            {
                /* Calculate the event start and end copy offset in forward query */
                CalculateForwardNormEventCopyOffset(&circ_grid_offset_req, norm_data);
            }

            /* Calculate the number of events to be copied in curr subtable */
            num_events_to_copy = circ_grid_offset_req.event_end_offset - circ_grid_offset_req.event_start_offset + 1;
            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest", "StartCopyOff:%d; EndCopyOff:%d num_events_obt(%d) max_evts_req(%d)",
                    circ_grid_offset_req.event_start_offset,
                    circ_grid_offset_req.event_end_offset,
                    num_events_obt,
                    max_num_events_reqd));

            /* Re-order the grid events which are already copied in case of backward query,
               if we need to copy the events across subtable */
            if ((TRUE == circ_grid_req->backward_flag) && (0 != num_events_obt))
            {
                EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest", "Moving (%d)evts to(%d)",
                        num_events_obt, num_events_to_copy));

                SortEventData(grid_event, num_events_to_copy, num_events_obt, circ_grid_req->grid_resp->max_title_length);
            }

            /* Copy the event data from Norm for evt_start_copy_offset */
            CopyNormEventData(norm_data,
                            circ_grid_offset_req.event_start_offset,
                            circ_grid_req->sub_table_start_date,
                            grid_event,
                            circ_grid_req->grid_resp->max_title_length,
                            num_events_to_copy);
        }

        circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].no_of_events += num_events_to_copy;
        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularNormRequest", "No_of_evts_obtained(%d)",
                circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].no_of_events));

    } while (FALSE);

    return (status);
}

/*******************************************************************************
 *  Function Name : CopyInterEventData
 *  Description   : This fuction copies the multiple event information from event start offset till event end offset
 *                  from INTER data into GRID_EVENT_INFO.
 *  Parameters    : GRID_EVENT_INFO *grid_event,EIT_INTERMEDIATE_DATA_HEADER *inter_data,EIT_NORM_INTERMEDIATE *event_start,
 *                  UBYTE max_title_length,UBYTE num_events_to_copy,USHORT sub_table_start_date
 *  Changes       : GRID_EVENT_INFO
 *  Returns       : none
 ******************************************************************************/
static void CopyInterEventData(GRID_EVENT_INFO *grid_event,
                        EIT_INTERMEDIATE_DATA_HEADER *inter_data,
                        EIT_NORM_INTERMEDIATE *event_start,
                        UBYTE max_title_length,
                        UBYTE num_events_to_copy,
                        USHORT sub_table_start_date)
{
    EIT_NORM_INTERMEDIATE *start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data[1]);

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyInterEventData", "NoOfEvtsToCopy(%d)", num_events_to_copy));
    while (num_events_to_copy--)
    {
        if (NULL != event_start)
        {
            /* Copy the event data from inter for evt_start_copy_offset */
            CopyEventData(grid_event, &(event_start->evt), (sub_table_start_date + event_start->start_day));
            GetInterEventName(inter_data, event_start, (UBYTE*)grid_event->event_title, (USHORT)max_title_length );
            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyInterEventData", "EvtId:%d, date_time[%d %d], Dur:%d, Title:%s",
                    grid_event->event_id,
                    grid_event->start_date_time.mjd,
                    grid_event->start_date_time.mutc,
                    grid_event->event_duration,
                    grid_event->event_title));

            grid_event++;
            if (event_start->next_event == EIT_DATA_INVALID)
            {
                EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyInterEventData","No further event is available!!!!!!!!!!!!!(Next event is NULL)"));
                break;
            }
            event_start = &start_of_events[event_start->next_event];
        }
    }
}

/*******************************************************************************
 *  Function Name : CalculateForwardInterEventCopyOffset
 *  Description   : This fuction calculates the event start copy offset and end copy offset in INTER data, from where the
 *                  event information has to be copied into the GRID_EVENT_INFO.
 *  Parameters    : CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,USHORT *evt_start_copy_offset,
 *                  EIT_INTERMEDIATE_DATA_HEADER *inter_data
 *  Changes       : CIRC_INTER_GRID_EVT_OFFSET_REQ
 *  Returns       : USHORT (event start copy offset)
 ******************************************************************************/
static USHORT CalculateForwardInterEventCopyOffset(
                                CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,
                                USHORT *evt_start_copy_offset,
                                EIT_INTERMEDIATE_DATA_HEADER *inter_data)
{
    UBYTE num_events_to_copy = 0;

    /* If requested event offset is greater than present event offset, copy from the requested event offset */
    if (circ_grid_offset_req->event_end_offset > circ_grid_offset_req->present_event_offset)
    {
        *evt_start_copy_offset = circ_grid_offset_req->event_end_offset;
    }
    else
    {
        /* If requested event offset less than or equal to present event offset, copy from the present event offset */
        *evt_start_copy_offset = circ_grid_offset_req->present_event_offset;
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateForwardInterEventCopyOffset",
            "evtstored(%d) EvtEndOff(%d) PresEvtOff(%d) EvtStartOff(%d) StartCopyOff(%d) EvtsReq(%d)",
            inter_data->events_stored,
            circ_grid_offset_req->event_end_offset,
            circ_grid_offset_req->present_event_offset,
            circ_grid_offset_req->event_start_offset,
            *evt_start_copy_offset,
            circ_grid_offset_req->num_events_reqd));

    /* While going forward event of event_end_offset should be included */
    if ((inter_data->events_stored - *evt_start_copy_offset) >= circ_grid_offset_req->num_events_reqd)
    {
        /* Required no. of evts are available in curr subtable */
        num_events_to_copy = circ_grid_offset_req->num_events_reqd;
    }
    else
    {
        /* Required no. of evts unavailable in curr. subtable. So copy the available evts in curr. subtable
           before switching to next subtable */
        num_events_to_copy = inter_data->events_stored - *evt_start_copy_offset;
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateForwardInterEventCopyOffset",
            "start_copy_offset(%d) num_events_to_copy(%d)",*evt_start_copy_offset,num_events_to_copy));

    return num_events_to_copy;
}

/*******************************************************************************
 *  Function Name : CalculateBackwardInterEventCopyOffset
 *  Description   : This fuction calculates the event start copy offset and end copy offset in INTER data while querying in
 *                  backward direction.
 *  Parameters    : CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,USHORT *evt_start_copy_offset
 *  Changes       : CIRC_INTER_GRID_EVT_OFFSET_REQ
 *  Returns       : USHORT (event start copy offset)
 ******************************************************************************/
static USHORT CalculateBackwardInterEventCopyOffset(
                                        CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,
                                        USHORT *evt_start_copy_offset)
{
    UBYTE num_events_to_copy = 0;

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateBackwardInterEventCopyOffset",
            "EvtStartOff(%d) PresEvtOff(%d) EvtEndOff(%d) EvtsReq(%d)",
            circ_grid_offset_req->event_start_offset,
            circ_grid_offset_req->present_event_offset,
            circ_grid_offset_req->event_end_offset,
            circ_grid_offset_req->num_events_reqd));

    /* While going backward event of event_end_offset should be excluded */
    if (circ_grid_offset_req->event_start_offset > circ_grid_offset_req->present_event_offset)
    {
        *evt_start_copy_offset = circ_grid_offset_req->event_start_offset;
        num_events_to_copy = circ_grid_offset_req->num_events_reqd;
    }
    else
    {
        *evt_start_copy_offset = circ_grid_offset_req->present_event_offset;
        num_events_to_copy = circ_grid_offset_req->event_end_offset - circ_grid_offset_req->present_event_offset;
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateBackwardInterEventCopyOffset",
            "start_copy_offset(%d) num_events_to_copy(%d)",*evt_start_copy_offset,num_events_to_copy));

    return num_events_to_copy;
}

/*******************************************************************************
 *  Function Name : FindInterEventOffset
 *  Description   : This fuction calculates the requested event's offset in INTER data.
 *                  This function calculates both present event offset and request event offset
 *  Parameters    : CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,CIRC_GRID_WINDOW_REQ *circ_grid_req,
 *                  EIT_INTERMEDIATE_DATA_HEADER *inter_data
 *  Changes       : CIRC_INTER_GRID_EVT_OFFSET_REQ
 *  Returns       : BOOLEAN
 ******************************************************************************/
static BOOLEAN FindInterEventOffset(CIRC_INTER_GRID_EVT_OFFSET_REQ *circ_grid_offset_req,
                                CIRC_GRID_WINDOW_REQ *circ_grid_req,
                                EIT_INTERMEDIATE_DATA_HEADER *inter_data)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL;
    BOOLEAN found_request_offset = TRUE;
    ULONG event_start_time = 0;
    ULONG event_end_time = 0;
    USHORT event_start_date = 0;

    start_of_events = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data[1];
    circ_grid_offset_req->event_start = circ_grid_offset_req->event_end = &start_of_events[inter_data->first_event];

    while (circ_grid_offset_req->event_end_offset < inter_data->events_stored)
    {
        event_start_date = circ_grid_req->sub_table_start_date + circ_grid_offset_req->event_end->start_day;
        event_start_time = circ_grid_offset_req->event_end->evt.start_time;
        event_end_time = CALCULATE_EVENT_END_TIME(circ_grid_offset_req->event_end->evt.start_time, circ_grid_offset_req->event_end->evt.duration_rating);

        EIT_CIRCULAR_LEVEL2_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindInterEventOffset",
                "Search for RequestEvt{date:%d Time:%d) Evtdate:%d EvtStime:%d EvtEndtime:%d  EvtOff:%d evtstored(%d) NDSTime:%d 1stEvtOffset:%d",
                circ_grid_offset_req->grid_date_time->mjd,
                circ_grid_offset_req->grid_date_time->mutc,
                event_start_date,
                event_start_time,
                event_end_time,
                circ_grid_offset_req->event_end_offset,
                inter_data->events_stored,
                circ_grid_req->curr_date_time.mutc,
                inter_data->first_event));

        /* Find present event offset */
        if ((NULL == circ_grid_offset_req->present_event) &&
            (((event_start_date == circ_grid_req->curr_date_time.mjd) &&
              (event_end_time > circ_grid_req->curr_date_time.mutc)) ||
             (event_start_date > circ_grid_req->curr_date_time.mjd)))
        {
            circ_grid_offset_req->present_event_offset = circ_grid_offset_req->event_end_offset;
            circ_grid_offset_req->present_event = circ_grid_offset_req->event_end;
            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindInterEventOffset",
                    "Present Event Found---> PresentEventOffset(%d) curr_date_time(%d)",
                    circ_grid_offset_req->present_event_offset,
                    circ_grid_req->curr_date_time.mutc));
        }

        /* Find requested event offset */
        if (((event_start_date == circ_grid_offset_req->grid_date_time->mjd) &&
             (event_end_time > circ_grid_offset_req->grid_date_time->mutc)) ||
            (event_start_date > circ_grid_offset_req->grid_date_time->mjd))
        {
            /* when Grid offset is found, Present event offset should also be found else found event is an elapsed event.
               Search for grid event offset until present event offset is obtained */
            if (NULL != circ_grid_offset_req->present_event)
            {
                found_request_offset = TRUE;
                EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindInterEventOffset","Request Event Found--->"));
                break;
            }
            else
            {
                EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindInterEventOffset","Found event is an elapsed event, Continue search!!!"));
            }
        }

        /* No next event available in current subtable */
        if (circ_grid_offset_req->event_end->next_event == EIT_DATA_INVALID)
        {
            /* Increment the event_end_offset incase of last event in the subtable is the requested event.
               event_start is modified in the caller function for easy readability */
            circ_grid_offset_req->event_end_offset++;
            EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindInterEventOffset",
                    "Next event is INVALID!!!! event_end_offset(%d) events_stored(%d)",
                    circ_grid_offset_req->event_end_offset,
                    inter_data->events_stored));
            break;
        }

        /* event_start_offset is calculated only for backward query. Increment the event_start_offset, once the required
           number of events are traversed in the list */
        if ((TRUE == circ_grid_req->backward_flag) &&
            (circ_grid_offset_req->event_end_offset >= circ_grid_offset_req->num_events_reqd))
        {
            circ_grid_offset_req->event_start_offset++;
            circ_grid_offset_req->event_start = &start_of_events[circ_grid_offset_req->event_start->next_event];
        }

        circ_grid_offset_req->event_end = &start_of_events[circ_grid_offset_req->event_end->next_event];
        circ_grid_offset_req->event_end_offset++;
    }

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FindInterEventOffset",
            "EvtDate:%d; EvtStime:%d; EvtEtime:%d EvtEndOffset:%d PresEvtOffset:%d EvtStartOffset:%d",
            event_start_date, event_start_time, event_end_time,
            circ_grid_offset_req->event_end_offset,
            circ_grid_offset_req->present_event_offset,
            circ_grid_offset_req->event_start_offset));

    return found_request_offset;
}

/*******************************************************************************
 *  Function Name : ProcessCircularInterRequest
 *  Description   : This fuction gets the grid event details from INTER data. This function is called per SubTable query.
 *                  This function needs to be called again if the remaining events to be copied belongs to different subtable.
 *  Parameters    : CIRC_GRID_WINDOW_REQ *circ_grid_req, EIT_INTERMEDIATE_DATA_HEADER *inter_data
 *  Changes       : CIRC_GRID_WINDOW_REQ
 *  Returns       : Status
 ******************************************************************************/
STATUS ProcessCircularInterRequest(CIRC_GRID_WINDOW_REQ *circ_grid_req, EIT_INTERMEDIATE_DATA_HEADER *inter_data)
{
    STATUS status = OK;
    CIRC_INTER_GRID_EVT_OFFSET_REQ circ_grid_offset_req = {NULL, NULL, NULL, NULL, 0, 0, 0, 0};
    GRID_EVENT_INFO *grid_event = NULL;
    EIT_NORM_INTERMEDIATE *start_of_events = NULL;
    USHORT evt_start_copy_offset = 0;
    UBYTE max_num_events_reqd = 0;
    UBYTE num_events_to_copy = 0;
    UBYTE num_events_obt = 0;

    max_num_events_reqd = circ_grid_req->grid_resp->no_of_events;
    num_events_obt = circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].no_of_events;

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInterRequest",
            "ST_date:%d; Max_Evt:%d; Num_obt:%d; Reverse:%s; Num_Av:%d",
            circ_grid_req->sub_table_start_date, max_num_events_reqd, num_events_obt,
            ((circ_grid_req->backward_flag == FALSE) ? "FALSE": "TRUE"), inter_data->events_stored));


    if (TRUE == circ_grid_req->backward_flag)
    {
        /* Because in reverse order, we must fill from top always, as evt sorting is done if copied from more than 1 subtable */
        grid_event = circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].p_grid_event;
    }
    else
    {
        grid_event = &(circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].p_grid_event[num_events_obt]);
    }

    circ_grid_offset_req.grid_date_time = &circ_grid_req->grid_req->start_date_time;
    circ_grid_offset_req.num_events_reqd = (max_num_events_reqd - num_events_obt);
    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInterRequest",
            "Requested date:%d; STime:%d; No.OfEventsReq:%d;",
            circ_grid_offset_req.grid_date_time->mjd,
            circ_grid_offset_req.grid_date_time->mutc,
            circ_grid_offset_req.num_events_reqd));

    /* Find requested event and present event offset */
    (void)FindInterEventOffset(&circ_grid_offset_req, circ_grid_req, inter_data);

    if (TRUE == circ_grid_req->backward_flag)
    {
        /* Calculate the event start copy offset and number of events to copy in backward query */
        num_events_to_copy = CalculateBackwardInterEventCopyOffset(
                                        &circ_grid_offset_req,
                                        &evt_start_copy_offset);

        /* The returned offset will match to event Present/start offset only */
        /* already event_start is pointing to event_start_offset only so if present_event_offset is the chosen offset then it has to be modified */
        if (evt_start_copy_offset == circ_grid_offset_req.present_event_offset)
        {
            circ_grid_offset_req.event_start = circ_grid_offset_req.present_event;
        }

        /* Increment the event_start incase of last event in the subtable is the requested event*/
        if (circ_grid_offset_req.event_end_offset == inter_data->events_stored)
        {
            start_of_events = (EIT_NORM_INTERMEDIATE*)(void*)&inter_data[1];
            circ_grid_offset_req.event_start = &start_of_events[circ_grid_offset_req.event_start->next_event];
        }
    }
    else
    {
        /* Calculate the event start copy offset and number of events to copy in forward query */
        num_events_to_copy = CalculateForwardInterEventCopyOffset(
                                        &circ_grid_offset_req,
                                        &evt_start_copy_offset,
                                        inter_data);

        /* The returned offset will match to event present/end offset only */
        /* Based on offset chosen present/end, event_start should be modified */
        if (evt_start_copy_offset == circ_grid_offset_req.present_event_offset)
        {
            circ_grid_offset_req.event_start = circ_grid_offset_req.present_event;
        }
        else
        {
            circ_grid_offset_req.event_start = circ_grid_offset_req.event_end;
        }
    }

    /* Re-order the grid events which are already copied in case of backward query,
       if we need to copy the events across subtable */
    if ((TRUE == circ_grid_req->backward_flag) && (0 != num_events_obt))
    {
        EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInterRequest", "Moving (%d)evts to(%d)",
                num_events_obt, num_events_to_copy));

        SortEventData(grid_event, num_events_to_copy, num_events_obt, circ_grid_req->grid_resp->max_title_length);
    }

    CopyInterEventData(grid_event,
                       inter_data,
                       circ_grid_offset_req.event_start,
                       circ_grid_req->grid_resp->max_title_length,
                       num_events_to_copy,
                       circ_grid_req->sub_table_start_date);

    circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].no_of_events += num_events_to_copy;

    EIT_CIRCULAR_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCircularInterRequest", "No_of_evts_obtained(%d)",
            circ_grid_req->grid_resp->grid_resp_serv[circ_grid_req->service_offset].no_of_events));

    return (status);
}
#endif /* CIRCULAR_GUIDE_SUPPORT */

#ifdef ENABLE_EMD_SUPPORT
static ULONG getEITLoopCRC(UBYTE * self, USHORT crc_data_length)
{
    #define CAL_MCRC(rem, dat) (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat) >> 4)) & 0x0f],\
        (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat))) & 0x0f]

    /* chk_hw_crc_availability is added to maintain the current functionality
     * as-is & extend this function for other utilisations.
     * Added during the implementation of FEATURE_NIT_BAT_CACHING.
     * From all the current caller places, pass the value TRUE for
     * backward compatability.
     */
    ULONG   CRC;
    USHORT  offset;
    UBYTE * addr;

    static const ULONG mmask_CRC[] =
    {
            0x00000000L,
            0x04c11db7L,
            0x09823b6eL,
            0x0d4326d9L,
            0x130476dcL,
            0x17c56b6bL,
            0x1a864db2L,
            0x1e475005L,
            0x2608edb8L,
            0x22c9f00fL,
            0x2f8ad6d6L,
            0x2b4bcb61L,
            0x350c9b64L,
            0x31cd86d3L,
            0x3c8ea00aL,
            0x384fbdbdL
    };

    addr = self;
    offset = 0;
    CRC = 0xffffffffL;

    /* Calculate section crc */
    do
    {
        CAL_MCRC(CRC, addr[offset]);
    }
    while (++offset < crc_data_length);

    return CRC;
}

#endif /* ENABLE_EMD_SUPPORT */

