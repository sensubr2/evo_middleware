/*****************************************************************************
*  Copyright (c) 2003  : NDS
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
*  File Name           : eitinter.c
*  Author              : Lee Edwards
*  Creation Date       : 28/04/2003
*
*  Description         : Functions that deal with EIT_DATA intermediate blocks, the chunks of memory
*                      : that buffer EIT_SC schedule data.
*
******************************************************************************/

/* ANSI includes */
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
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "dbconfig.h"
#include "enqutils.h"
#include "dvb.h"
#include "huffman.h"
#include "crcommon.h"
#include "coredbg.h"
#include "ca_core.h"
#include "tv_core.h"
#include "sienq.h"
#include "si_nq.h"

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

#ifdef EITSC_FAST_LOAD
#include "eitscfl.h"
#endif

#ifdef CDB_USED
#include "apicdb.h"
#include "cdb.h"
#endif


/* NVOD intermediate data is only accessed in eitinter.c */
typedef struct EIT_intermediate_nvod
{
    EIT_EVT_NVOD evt;
    USHORT next_event;/*  Offset from begining of events after header.
                          Used to sort events.  Insert events into this chain in
                          intermediate chunk, then walk chain copying events
                          into EIT_DATA chunk in chronological order. */
    USHORT start_day;/* 0-3 used to find first event for a particular day.*/
} EIT_NVOD_INTERMEDIATE;

#define EIT_NVOD_INTER_SIZE (sizeof(EIT_NVOD_INTERMEDIATE))

/*
* Bit feild options used for memory allocaion
* SHRINK_EVENTS Set if we don't mind deleting current events to get more memory
* FINAL_DATA    Set if the chunk is for the final data, i.e. not intermediate buffer
*               This means that we do memory accounting on this chunk.
*               Buffered data is not included in EIT memory usage
*/
#define NONE          (0x00)
#define SHRINK_EVENTS (0x01)
#define FINAL_DATA    (0x02)

/* test for above options */
#define ALLOC_OPTION_SET(option, field) (option & (field))


/* number of events to request memory for when we need to realloc the intermediate chunk */
#define EVENT_REALLOC_NUM           (15UL)

/* evaluates to TRUE if event A is earlier than event B
   events must be either EIT_NVOD_INTERMEDIATE or EIT_NORM_INTERMEDIATE */
#define EVENT_EARLIER(eventA, eventB) \
                                        ((eventA.start_day < eventB.start_day) || \
                                        ((eventA.start_day == eventB.start_day) && \
                                        (eventA.evt.start_time < eventB.evt.start_time)))

/* How much memory the EIT_SC subsystem has used from the CMM.
Include the CMM overhead here for completeness as we will be allocating
around 150*3 chunks (given 150 services and 1.5 days of synopsis) which equates
to over 7kB of CMM 16 byte overheads. */
ULONG f_EIT_memory_usage = 0UL;


/* The size of chunk to allocate for intermediate chunks.  If an eit_sc subtable
is successfully stored without having to "realloc" the data then decrement this
variable a bit.  But if the chunk needed a "realloc" to a bigger chunk to fit the
data set the variable to this larger size.  The aim is to keep the size of
intermediate chunks down while avoiding "realloc"s as much as possible. */

static ULONG f_EIT_intermediate_nvod_size = (ULONG)EIT_INTER_DATA_HEADER_SIZE +
                                          ((EIT_100_AV_EVENTS_PER_SUBTABLE * EIT_NVOD_INTER_SIZE) / 100UL);

static ULONG f_EIT_intermediate_norm_size = (ULONG)EIT_INTER_DATA_HEADER_SIZE +
                                          (EIT_100_AV_EVENTS_PER_SUBTABLE * EIT_NORM_INTER_SIZE / 100UL) +
                                          ((EIT_100_AV_EVENTS_PER_SUBTABLE * EIT_100_AV_NAME_LEN_SEED) / 10000UL);

static ULONG f_EIT_synopsis_size = (ULONG)(EIT_100_AV_SYNOPSIS_LEN_SEED * DIS_AVE_EVENTS_PER_DAY) / 100UL;

/* How much memory from the CMM we are allowed to use.  This could change
under our feet when phase 2 of the dynamic memory management is completed
as the application could demand more memory.  Each chunk request should check
this variable and if necessary decrease synopsis storage to free up some memory */
ULONG f_EIT_current_allowed_mem_usage = (ULONG)EIT_MAX_CMM_MEM_BYTES;


/* 100 times the average event name length and the average synopsis length.
Used to calculate the average size of events and therefore how many days of
schedule we will be able to store.   Multiplied by 100 so that integer divides can
be used without losing too much precision. */
static ULONG f_EIT_av_event_name_len = (ULONG)EIT_100_AV_NAME_LEN_SEED;
static ULONG f_EIT_av_synopsis_len = (ULONG)EIT_100_AV_SYNOPSIS_LEN_SEED;

/* xpush */
typedef enum identifier_type
{
    UPID =0x00,
    SERIES=0x01,
    PUSH=0x02,
    PULL=0x03
}IDENTIFIER_TYPE;

/* filescope function prototypes */
static STATUS ReallocNormEvents(SUB_TABLE_EIT_SC *subtable);
static void StoreIntermediateSynopsis(SUB_TABLE_EIT_SC *subtable,
                                      USHORT start_day,
                                      SHORT_EVENT *event_info,
                                      EIT_NORM_INTERMEDIATE *stored_event,
                                      UBYTE *extended_info_data,
                                      USHORT extended_info_length);
static void AllocateAndCompSynopsis(SUB_TABLE_EIT_SC *subtable,
                                    EIT_NORM_DATA_HEADER *header_to,
                                    EIT_INTERMEDIATE_DATA_HEADER *header_from,
                                    EIT_NORM_INTERMEDIATE *events_from,
                                    EIT_EVT_NORM *events_to,
                                    USHORT current_event,
                                    USHORT event_count);
static STATUS EitNormInter2Comp(SUB_TABLE_EIT_SC *subtable, MEMORY_TAG *tag);
#ifdef ENABLE_NVOD_SUPPORT
static STATUS EitNvodInter2Comp(SUB_TABLE_EIT_SC *subtable, MEMORY_TAG *tag);
static STATUS EitInsertNvodIntermediateEvent(SUB_TABLE_EIT_SC *subtable,
                                             EIT_EVT_NVOD *event,
                                             USHORT start_day);
#endif
static STATUS EitInsertNormIntermediateEvent(SUB_TABLE_EIT_SC *subtable,
                                             EIT_EVT_NORM *event,
                                             EIT_NORM_INTERMEDIATE **event_out,
                                             USHORT start_day);
static STATUS EitInsertIntermediateName(SUB_TABLE_EIT_SC* subtable,
                                        EIT_NORM_INTERMEDIATE *event,
                                        UBYTE *name_string,
                                        USHORT name_length,
                                        UBYTE *content_data,
                                        USHORT content_length);

static STATUS EitInsertIntermediateSynopsis(EIT_INTERMEDIATE_SYNOPSIS_HEADER* synopsis_header,
                                            EIT_NORM_INTERMEDIATE *event,
                                            UBYTE *synopsis_string,
                                            USHORT synopsis_length,
                                            UBYTE *extended_info_data,
                                            USHORT extended_info_length);
static STATUS EitIntermediateAllocateLockInit(SUB_TABLE_EIT_SC *subtable, BOOLEAN nvod);
static STATUS EitMemoryAllocateAndLock(SUB_TABLE_EIT_SC *subtable,
                                       ULONG size_required,
                                       MEMORY_TAG *tag,
                                       void **ptr,
                                       UBYTE options);
static STATUS FormatContentData(UBYTE *content_data,
                                 USHORT *content_length,
                                 UBYTE *repeat_data,
                                 USHORT *repeat_data_length,
                                 UBYTE *xtv_record_replay_info,
                                 USHORT *record_replay_info_length,
                                UBYTE * temp_ex_info,
                                USHORT extended_info_length,
                                UBYTE *bdl_data,
                                USHORT bdl_length);
#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
BOOLEAN IsValidSeriesEvent(UBYTE *content_data, USHORT content_length);
#endif
/****************************************************************************
 *
 *  Function Name : EitDecMemUsage
 *  Description   : Decrements EIT memory usage by amount specified
 *
 *  Parameters    : num_bytes - ULONG amount in bytes
 *
 *  Modifies      : EIT_mem_usage
 *
 *  Returns       :
 *
 ******************************************************************************/
void EitDecMemUsage(ULONG num_bytes)
{
    f_EIT_memory_usage -= num_bytes;
}

/****************************************************************************
 *
 *  Function Name : EitIncMemUsage
 *  Description   : Increments EIT memory usage by amount specified
 *
 *  Parameters    : num_bytes - ULONG amount in bytes
 *
 *  Modifies      : EIT_mem_usage
 *
 *  Returns       :
 *
 ******************************************************************************/
void EitIncMemUsage(ULONG num_bytes)
{
    f_EIT_memory_usage += num_bytes;
}

/****************************************************************************
 *
 *  Function Name : EitIntermediateNormAllocateLockInit
 *  Description   : Called when we start adding events to a new version of an
 *                : SUB_TABLE_EIT_SC.  Attempts to allocate and initialise a chunk of
 *                : memory for the intermediate chunk.
 *
 *  Parameters    : subtable  - The SUB_TABLE_EIT_SC that needs an intermediate block
 *                : nvod      - flag, true if NVOD event
 *
 *  Modifies      : self->inter
 *  Returns       : OK        - When allocation was successful
 *                : non-zero  - When allocation fails
 *
 ******************************************************************************/
static STATUS EitIntermediateAllocateLockInit(SUB_TABLE_EIT_SC *subtable, BOOLEAN nvod)
{
    MEMORY_TAG tag;
    STATUS status = NOT_OK;
    USHORT i;

    status = EitMemoryAllocateAndLock(subtable,
                                      ((nvod==TRUE)? f_EIT_intermediate_nvod_size:f_EIT_intermediate_norm_size),
                                      &tag,
                                      (void **)&subtable->inter,
                                      SHRINK_EVENTS);

    if(status == OK)
    {
        subtable->inter->tag = tag;
        subtable->inter->chunk_size = nvod? f_EIT_intermediate_nvod_size:f_EIT_intermediate_norm_size;
        for(i = 0; i < 4; i++)
        {
            subtable->inter->day_synopsis[i] = NULL;
        }
        subtable->inter->gap_size = subtable->inter->chunk_size - EIT_INTER_DATA_HEADER_SIZE;
        subtable->inter->events_stored = nvod? (USHORT)EIT_DATA_FLAG_NVOD:0;
        subtable->inter->first_event = EIT_DATA_INVALID;
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : EitMemoryAllocateAndLock
 *  Description   : Allocates CMM memory. Will reduce synopsis to get the
 *                  required size if needed. If shrink_events is TRUE will
 *                  also try to delete events.
 *
 *  Parameters In : subtable - pointer to SUB_TABLE_EIT_SC
 *                  size_required - required memory size in bytes
 *                  UBYTE options - bitfield
 *                      bit 1 set if we don't mind deleting events
 *                      bit 2 set if allocation is for final data
 *
 *            Out :
 *                  tag - memory tag for memory block
 *                  ptr - pointer to locked memory block
 *
 *  Modifies      : f_EIT_memory_usage
 *  Returns       : OK        - When allocation was successful
 *                : non-zero  - When allocation fails
 *
 ******************************************************************************/

static STATUS EitMemoryAllocateAndLock(SUB_TABLE_EIT_SC *subtable,
                                       ULONG size_required,
                                       MEMORY_TAG *tag,
                                       void **ptr,
                                       UBYTE options)
{
    ULONG real_usage;
    BOOLEAN trying = TRUE;
    STATUS status = ERROR;
#ifdef CORE_EIT_DBG
    BOOLEAN did_try = FALSE;
    ULONG initmem = f_EIT_memory_usage;
#endif


    while ((trying == TRUE) &&
          ((ALLOC_OPTION_SET(options, FINAL_DATA)) &&
          (f_EIT_memory_usage + size_required > f_EIT_current_allowed_mem_usage)))
    {/* Avoid going over memory budget */
        trying = TryToLoseSomeSynopsis(subtable->parent);
#ifdef CORE_EIT_DBG
        did_try = TRUE;
#endif
    }
    while (trying == TRUE)
    {
        status = CMIMemoryRequest(tag, NO_DISCARD, (size_t)size_required);
        if (status == OK)
        {
            break;
        }
        trying = TryToLoseSomeSynopsis(subtable->parent);
#ifdef CORE_EIT_DBG
        did_try = TRUE;
#endif
    }


#ifdef CORE_EIT_DBG
    if (did_try == TRUE) {
                 EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitMemoryAllocateAndLock", "TryToLoseSomeSynopsis : %d -> %d (of %d)",initmem, f_EIT_memory_usage, f_EIT_current_allowed_mem_usage));
    }
    did_try = FALSE;
    initmem = f_EIT_memory_usage;
#endif


    if ((status != OK) && (ALLOC_OPTION_SET(options, SHRINK_EVENTS)))
    {
        /*
        * must have reduced synopsis to zero and still failed to get any memory, so must delete some events
        * i.e. memory full with events only - this should only happen with very low memory available in the STB
        * As we have no memory to copy the reduced events block across then we must run through the eit subtables
        * and shrink the size of the data already used
        */
        trying = TRUE;
        while ((trying == TRUE) &&
              ((ALLOC_OPTION_SET(options, FINAL_DATA)) &&
              (f_EIT_memory_usage + size_required > f_EIT_current_allowed_mem_usage)))
        {/* If we give up trying here the return status will be NOT_OK. */
            trying = TryToShrinkEvents(subtable->parent);
#ifdef CORE_EIT_DBG
            did_try = TRUE;
#endif
        }
        while(trying == TRUE)
        {
            status = CMIMemoryRequest(tag, (UBYTE)NO_DISCARD, (size_t)size_required);
            if (status == OK)
            {
                break;
            }
            trying = TryToShrinkEvents(subtable->parent);
#ifdef CORE_EIT_DBG
            did_try = TRUE;
#endif
        }
        /* reset shrink_events_cutoff to MAX */
        ((TABLE_EIT_SC*)subtable->parent)->shrink_events_cutoff =
                   (FOUR_DAY_SECONDS *
                   (1UL + (ULONG)((TABLE_EIT_SC*)subtable->parent)->max_4_days));
    }

#ifdef CORE_EIT_DBG
    if (did_try == TRUE) {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitMemoryAllocateAndLock", "TryToShrinkEvents : %d -> %d (of %d)",initmem, f_EIT_memory_usage, f_EIT_current_allowed_mem_usage));
    }
    did_try = FALSE;
#endif

    if (status == OK)
    {
        if ((status = CMIMemoryLock(*tag, ptr)) == OK)
        {
            if (ALLOC_OPTION_SET(options, FINAL_DATA))
            {
                real_usage = size_required + EIT_CMM_PER_CHUNK_OVERHEAD;
                f_EIT_memory_usage += real_usage;
            }
        }
        else
        {
            /*
            * Can only happen if the chunk gets discarded,
            * that cannot happen so this code path
            * should never be followed.
            */
            (void)CMIMemoryRelease(tag);
        }
    }
    return (status);
}

#ifdef ENABLE_NVOD_SUPPORT
/****************************************************************************
 *
 *  Function Name : EitNvodInter2Comp
 *  Description   : Calculates the size chunk required to store the data in
 *                : subtable->inter in compressed form. Allocates this chunk and
 *                : copies the data across in order so the "next_event" member
 *                : of each event can be disposed of.  Sets up the chunk header.
 *                : Links the NVOD chains. This version only works for
 *                : subtables containing NVOD events only.  Leaves the
 *                : compressed chunk unlocked. Intermediate data is already
 *                : chronologically ordered. i.e. next_event
 *
 *  Parameters    : subtable  The schedule sub table for which we are doing the
 *                :           data processing.
 *                : tag   The address of the new MEMORY_TAG for the compressed
 *                :       data is stored here.
 *
 *  Modifies      : *tag
 *  Returns       : OK        On success.
 *                : non-zero  If unable to allocate memory.
 *
 ******************************************************************************/
static STATUS EitNvodInter2Comp(SUB_TABLE_EIT_SC *subtable, MEMORY_TAG *tag)
{
    EIT_INTERMEDIATE_DATA_HEADER *header_from;
    EIT_NVOD_INTERMEDIATE *events_from;
    EIT_EVT_NVOD *events_to, *eit_nvod_event;
    EIT_NVOD_DATA_HEADER *header_to, *current_data;
    UBYTE *chunk;
    ULONG size_required;
    STATUS status = NOT_OK;
    USHORT i;
    USHORT current_event;
    SHORT last_day_seen = -1;

    size_required = ((((ULONG)subtable->inter->events_stored) & ~EIT_DATA_FLAG_NVOD) * EIT_EVT_NVOD_SIZE)
                     + EIT_NVOD_DATA_HEADER_SIZE;

    status = EitMemoryAllocateAndLock(subtable,
                                      size_required,
                                      tag,
                                      (void**)&chunk,
                                      (SHRINK_EVENTS | FINAL_DATA));

    if(status == OK)
    {
        /* table should already locked */
        if (EitDataLock((SUB_TABLE*)subtable, (void**)&current_data) == OK)
        {
            eit_nvod_event = (EIT_EVT_NVOD*)&current_data[1];
            for(i = 0 ; i < (current_data->events_stored & ~EIT_DATA_FLAG_NVOD) ; i++)
            {
                UnlinkNvodRefEvent((SUB_TABLE*)subtable, eit_nvod_event);
                eit_nvod_event++;
            }
        }

        current_event = subtable->inter->first_event;
        header_from = subtable->inter;
        header_to = (EIT_NVOD_DATA_HEADER*)chunk;
        /* Events start straight after the header */
        events_from = (EIT_NVOD_INTERMEDIATE *)(&header_from[1]);
        events_to = (EIT_EVT_NVOD *)(&header_to[1]);
        header_to->events_stored = subtable->inter->events_stored;
        header_to->service_id = subtable->table_id_extension_1;
        header_to->ts_id = subtable->table_id_extension_2;
        header_to->orig_net_id = subtable->table_id_extension_3;

        /*** CQ882336 ***/
        /* Norm start date will be updated just before transforming inter to norm data. */
        header_to->start_date = subtable->norm_start_date;
        header_to->day_first_event[0] = EIT_DATA_INVALID;
        header_to->day_first_event[1] = EIT_DATA_INVALID;
        header_to->day_first_event[2] = EIT_DATA_INVALID;
        header_to->day_first_event[3] = EIT_DATA_INVALID;

        /* copy events in order by following next_event offset */
        for(i = 0 ; i < (subtable->inter->events_stored & ~EIT_DATA_FLAG_NVOD) ; i++)
        {
            /* set new day offset if current event is the start of a new day */
            if(events_from[current_event].start_day > last_day_seen)
            {
                /* offset - number of events from begining */
               header_to->day_first_event[events_from[current_event].start_day] = i;
               last_day_seen = events_from[current_event].start_day;
            }
            memcpy(&events_to[i], &(events_from[current_event].evt), EIT_EVT_NVOD_SIZE);

            AddNvodRefEvent((SUB_TABLE*)subtable,
                            &events_to[i],
                            i,
                            header_to,
                            events_from[current_event].start_day,
                            *tag);

            current_event = events_from[current_event].next_event;
        }
        CMIMemoryUnlock(*tag);
    }
    return (status);
}
#endif /* ENABLE_NVOD_SUPPORT */


/****************************************************************************
 *
 *  Function Name : AllocateAndCompSynopsis
 *  Description   : Allocates correct amount of memory for new ordered synopsis block
 *                  and copies synopsis across
 *
 *  Parameters   : SUB_TABLE_EIT_SC *subtable - pointer to subtable
 *                 EIT_NORM_DATA_HEADER *header_to - pointer to head of final events mem block
 *                 EIT_INTERMEDIATE_DATA_HEADER *header_from - pointer to head of intermediate
 *                                                             events mem block
 *                 EIT_NORM_INTERMEDIATE *events_from - start of events copied from
 *                 EIT_EVT_NORM *events_to - start of events being copied to
 *                 USHORT current_event - offset of current event from
 *                 USHORT event_count - number of event from inter->events_stored
 *
 *  Modifies      :
 *  Returns       :
 *
 ******************************************************************************/
static void AllocateAndCompSynopsis(SUB_TABLE_EIT_SC *subtable,
                                      EIT_NORM_DATA_HEADER *header_to,
                                      EIT_INTERMEDIATE_DATA_HEADER *header_from,
                                      EIT_NORM_INTERMEDIATE *events_from,
                                      EIT_EVT_NORM *events_to,
                                      USHORT current_event,
                                      USHORT event_count)
{
    MEMORY_TAG new_synopsis_tag;
    EIT_SYNOPSIS_HEADER *synopsis_header;
    UBYTE *synopsis_string_from;
    BOOLEAN store_synopsis = TRUE;
    USHORT synopsis_size;
    USHORT max_cutoff_hours;
    USHORT string_length;
    UBYTE max_cutoff_day;
    UBYTE actual_event_day;
    /* keep track of start of synopsis chunks for working out offset */
    static UBYTE *synopsis_to_start[4] = {NULL, NULL, NULL, NULL};
    /* keep track of current end of last added synopsis string for working out offset */
    static UBYTE *synopsis_offset_ptrs[4] = {NULL, NULL, NULL, NULL};
    UBYTE *extended_info = NULL;

    /* allocate + store synopsis acording to EIT_hours_synopsis */
    max_cutoff_day = (UBYTE)(((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff / SECONDS_IN_DAY);
    max_cutoff_hours = (USHORT)((((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff -
                       ((ULONG)max_cutoff_day  * SECONDS_IN_DAY)) / DIS_START_TIME_OFFSET);

    actual_event_day = (UBYTE)(events_from[current_event].start_day + (NUM_OF_DAYS * (ULONG)(subtable->days)));
    while((store_synopsis == TRUE) &&
          (actual_event_day < (max_cutoff_day) ||
          ((actual_event_day == max_cutoff_day) &&
          (events_from[current_event].evt.start_time < max_cutoff_hours))))
    {
        /* if we haven't already set up this synopsis chunk */
        if (header_to->day_synopsis[events_from[current_event].start_day] == NULL)
        {
            /* allocate synopsis for this day = amount of synopsis in intermediate chunk
               should not have to re-alloc */
            synopsis_size = header_from->day_synopsis[events_from[current_event].start_day]->bytes_used -
                            (EIT_INTER_SYNOPSIS_HEADER_SIZE - EIT_SYNOPSIS_HEADER_SIZE);
            if (EitMemoryAllocateAndLock(subtable,
                                         synopsis_size,
                                         &new_synopsis_tag,
                                         (void**)&synopsis_header,
                                         FINAL_DATA) == OK)
            {
                synopsis_header->chunk_size = synopsis_size;
                header_to->day_synopsis[events_from[current_event].start_day] = new_synopsis_tag;
                synopsis_to_start[events_from[current_event].start_day] = (UBYTE*)synopsis_header;
                synopsis_offset_ptrs[events_from[current_event].start_day] = (UBYTE*)synopsis_header +
                                                                             EIT_SYNOPSIS_HEADER_SIZE;

                /* allocate + store synopsis acording to EIT_hours_synopsis */
                max_cutoff_day = (UBYTE)(((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff /
                                 SECONDS_IN_DAY);
                max_cutoff_hours = (USHORT)((((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff -
                                   (max_cutoff_day  * SECONDS_IN_DAY)) / DIS_START_TIME_OFFSET);

                /*back to the top to see if the event is still within the cutoff time */
                continue;
            }
            else
            {
                store_synopsis = FALSE;
            }
        }

        if (store_synopsis == TRUE)
        {
            /* synopsis_offset_ptrs and synopsis_to_start - should not be NULL if we get here! */
            synopsis_string_from = ((UBYTE*)header_from->day_synopsis[events_from[current_event].start_day])
                                   + events_from[current_event].evt.synopsis;
            string_length = events_from[current_event].synopsis_length;
            if(events_to[event_count].extended_info != EIT_DATA_INVALID)
            {
               if (ExtendedOffsetInExInfo((((UBYTE*)(((EIT_EVT_NORM*)&header_to[1]) + header_from->events_stored))+ events_to[event_count].extended_info ),
                                           &extended_info) == OK)
                {
                    /* If ExtendedOffsetInExInfo function returns OK, it means DVB Extended Info
                     * is present for this event. Hence, we need to copy Extended Info which is
                     * stored immediately after synopsis. The length of extended info is obtained
                     * from ExtendedOffsetInExInfo as a pointer and hence the following calculation */

                    string_length += GET_16BITS(extended_info);
                    EXT_INFO_STORE2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AllocateAndCompSynopsis", "Extended Info copied from inter2comp: Len:%d",
                                        GET_16BITS(extended_info)));
                }

            }
            memcpy(synopsis_offset_ptrs[events_from[current_event].start_day],
                   synopsis_string_from, string_length);
            events_to[event_count].synopsis = (synopsis_offset_ptrs[events_from[current_event].start_day]
                                                 - synopsis_to_start[events_from[current_event].start_day]);
            synopsis_offset_ptrs[events_from[current_event].start_day] += string_length;
            store_synopsis = FALSE;
        }
    }
}

/****************************************************************************
 *
 *  Function Name : EitNormInter2Comp
 *  Description   : Calculates the size chunk required to store the data in
 *                : subtable->inter in compressed form. Allocates this chunk and
 *                : copies the data across in order so the "next_event" member
 *                : of each event can be disposed of.  Sets up the chunk header.
 *                : This version only works for subtables containing NO NVOD
 *                : events. Leaves the compressed chunk unlocked.
 *
 *  Parameters    : subtable  The schedule sub table for which we are doing the data processing.
 *                  tag   The address of the new MEMORY_TAG for the compressed data is stored here.
 *
 *  Modifies      : *tag
 *  Returns       : OK        On success.
 *                : non-zero  If unable to allocate memory.
 *
 ******************************************************************************/
static STATUS EitNormInter2Comp(SUB_TABLE_EIT_SC *subtable, MEMORY_TAG *tag)
{
    UBYTE *extended_info_string_from, *extended_info_string_to, *extended_info_strings_start;
    EIT_NORM_INTERMEDIATE *events_from;
    EIT_EVT_NORM *events_to;
    EIT_INTERMEDIATE_DATA_HEADER *header_from;
    EIT_NORM_DATA_HEADER *header_to;
    ULONG size_required;
    STATUS status = NOT_OK;
    USHORT i;
    USHORT current_event, string_size, string_length;
    SHORT last_day_seen = -1;

    string_size = (USHORT)(subtable->inter->chunk_size - (subtable->inter->gap_size +
                  (subtable->inter->events_stored * (ULONG)EIT_NORM_INTER_SIZE) +
                  EIT_INTER_DATA_HEADER_SIZE));

    size_required = (subtable->inter->events_stored * (ULONG)EIT_EVT_NORM_SIZE) +
                    EIT_NORM_DATA_HEADER_SIZE + string_size;

    status = EitMemoryAllocateAndLock(subtable,
                                      size_required,
                                      tag,
                                      (void**)&header_to,
                                      (SHRINK_EVENTS | FINAL_DATA));

    if(status == OK)
    {
        current_event = subtable->inter->first_event;
        header_from = subtable->inter;
        /* Events start straight after the header */
        events_from = (EIT_NORM_INTERMEDIATE *)(&header_from[1]);
        events_to = (EIT_EVT_NORM *)(&header_to[1]);
        header_to->events_stored = subtable->inter->events_stored;
        header_to->day_first_event[0] = EIT_DATA_INVALID;
        header_to->day_first_event[1] = EIT_DATA_INVALID;
        header_to->day_first_event[2] = EIT_DATA_INVALID;
        header_to->day_first_event[3] = EIT_DATA_INVALID;
        header_to->day_synopsis[0] = NULL;
        header_to->day_synopsis[1] = NULL;
        header_to->day_synopsis[2] = NULL;
        header_to->day_synopsis[3] = NULL;
        header_to->string_space = string_size;

        /* get end of events - start of name strings */
        extended_info_string_to = (UBYTE*)(((EIT_EVT_NORM*)&header_to[1]) + header_from->events_stored);
        extended_info_strings_start =  (UBYTE*)(((EIT_EVT_NORM*)&header_to[1]) + header_from->events_stored);

        /* copy events in order by following next_event offset */
        for(i = 0; i < subtable->inter->events_stored; i++)
        {
            /* set new day offset if current event is the start of a new day */
            if(events_from[current_event].start_day > last_day_seen)
            {
                header_to->day_first_event[events_from[current_event].start_day] = i;
                last_day_seen = events_from[current_event].start_day;
            }
            memcpy(&events_to[i], &(events_from[current_event].evt), EIT_EVT_NORM_SIZE);
            events_to[i].extended_info = EIT_DATA_INVALID;
            events_to[i].synopsis = EIT_DATA_INVALID;

            /* need to re-order the name strings */
            if (events_from[current_event].evt.extended_info != EIT_DATA_INVALID)
            {
                extended_info_string_from = (((UBYTE*)&header_from[0]) + header_from->chunk_size) -
                                   events_from[current_event].evt.extended_info;
                string_length = events_from[current_event].extended_info_length;
                memcpy(extended_info_string_to, extended_info_string_from, string_length);
                events_to[i].extended_info = extended_info_string_to - extended_info_strings_start;
                extended_info_string_to += string_length;
            }
            /* re-order synopsis too!*/
            if ((header_from->day_synopsis[events_from[current_event].start_day] != NULL) &&
                 (events_from[current_event].evt.synopsis != EIT_DATA_INVALID))
            {
                AllocateAndCompSynopsis(subtable,
                                        header_to,
                                        header_from,
                                        events_from,
                                        events_to,
                                        current_event,
                                        i);
            }

            current_event = events_from[current_event].next_event;
        }

        /* unlock the new synopsis memory! */
        for (i = 0 ; i < 4 ; i++)
        {
            if (header_to->day_synopsis[i] != NULL)
            {
                CMIMemoryUnlock(header_to->day_synopsis[i]);
            }
        }
        /*unlock new data tag */
        CMIMemoryUnlock(*tag);
    }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : EitInter2Comp
 *  Description   : Controls the movement of data from the intermediate format
 *                  into compressed form. 1st we release the current data,
 *                  including unlinking nvod events, + update f_EIT_memory_usage
 *                  Called when the data in the intermediate chunk is complete
 *                  we first decide whether the chunk is to contain NVOD
 *                  events or normal events.  The appropriate helper is
 *                  called to do the actual compression.
 *
 *  Parameters   : subtable  The schedule sub table for which we are doing the data processing.
 *                 tag   The address of the new MEMORY_TAG for the compressed data is stored here.
 *
 *  Modifies     : *tag
 *  Returns      : OK        On success.
 *               : non-zero  If unable to allocate memory.
 *
 ******************************************************************************/
STATUS EitInter2Comp(SUB_TABLE *subtable)
{
    MEMORY_TAG comp_tag;
    STATUS status;

    /* release old data and update EIT mem usage */
    EitReleaseData(subtable);

    /*** CQ882336 ***/
    /* Norm start date will be updated with inter start date just before transforming inter to norm data. */
    ((SUB_TABLE_EIT_SC*)(void *)subtable)->norm_start_date = ((SUB_TABLE_EIT_SC*)(void *)subtable)->inter_start_date;

#ifdef ENABLE_NVOD_SUPPORT
    if(((SUB_TABLE_EIT_SC*)subtable)->inter->events_stored & EIT_DATA_FLAG_NVOD)
    {
        status = EitNvodInter2Comp((SUB_TABLE_EIT_SC*)subtable, &comp_tag);
    }
    else
#endif /* ENABLE_NVOD_SUPPORT */
    {
        status = EitNormInter2Comp((SUB_TABLE_EIT_SC*)subtable, &comp_tag);
    }
#ifdef EITSC_FAST_LOAD
    if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
    {
        if (STATUS_SET(subtable->status, ST_COMPLETE))
        {
             EitReleaseInter(subtable);
        }
    }
    else
#endif
    {
        EitReleaseInter(subtable);
    }

    if (status == OK)
    {
        /* set new data tag and flag that its strings are uncompressed */
        ((SUB_TABLE_EIT_SC*)subtable)->data = comp_tag;
        ((SUB_TABLE_EIT_SC*)subtable)->comp_status = EIT_UNCOMPRESSED;
    }

    return (status);
}

#ifdef ENABLE_NVOD_SUPPORT
/****************************************************************************
 *
 *  Function Name : EitInsertNvodIntermediateEvent
 *  Description   : build intermediate chunk - called per section acquired
 *                  Memory is already allocated and locked,
 *                  by calling EitIntermediateAllocateLockInit()
 *
 *  Parameters    : subtable -  The schedule sub table for which we are unlocking the EIT_DATA chunk
 *                  event - pointer to the event to store
 *                          start_day = 0 - 3
 *  Modifies      :
 *  Returns       : OK if inter != NULL and start_day is valid
 *
 ******************************************************************************/
static STATUS EitInsertNvodIntermediateEvent(SUB_TABLE_EIT_SC *subtable,
                                             EIT_EVT_NVOD *event,
                                             USHORT start_day)
{
    EIT_NVOD_INTERMEDIATE new_data;
    EIT_NVOD_INTERMEDIATE *p_events, *current_event, *new_addr;
    STATUS status = ERROR;

    /* check - memory is allocated, valid start day */
    if ((subtable->inter != NULL) && (start_day < 4))
    {
        /* create NVOD intermediate event data */
        new_data.evt = *event;
        new_data.next_event = EIT_DATA_INVALID;
        new_data.start_day = start_day; /* 0 -3 */

        /* add event to end of list */
        p_events = (EIT_NVOD_INTERMEDIATE*)&subtable->inter[1];
        new_addr =  &p_events[(subtable->inter->events_stored & ~EIT_DATA_FLAG_NVOD)];

        memcpy(new_addr, &new_data, EIT_NVOD_INTER_SIZE);
        subtable->inter->events_stored++;
        subtable->inter->gap_size -= EIT_NVOD_INTER_SIZE;

        /* update relevant list offsets to maintain chronological order */
        p_events = (EIT_NVOD_INTERMEDIATE*)&subtable->inter[1];

        /* working 1 event ahead - so deal with special cases first
        first ever event in subtable */
        if ((subtable->inter->events_stored & ~ EIT_DATA_FLAG_NVOD) == 1)
        {
            p_events[0].next_event = EIT_DATA_INVALID;
            subtable->inter->first_event = 0;
        }
        else
        {
            /* check if new event is earlier than current head of list */
            if (EVENT_EARLIER(new_data, p_events[subtable->inter->first_event]))
            {
                /* update new event's next_event to previous first_event offset */
                new_addr->next_event = subtable->inter->first_event;
                /* update first_event to offset of newly stored event */
                subtable->inter->first_event =
                    (USHORT)(subtable->inter->events_stored & ~EIT_DATA_FLAG_NVOD) - 1;
            }
            else
            {
                current_event = &p_events[subtable->inter->first_event];
                /* run through list while new event is earlier and
                   we haven't reached the one before the end */
                while(current_event->next_event != EIT_DATA_INVALID)
                {
                     /* if new event is earlier than the next */
                    if (EVENT_EARLIER(new_data, p_events[current_event->next_event]))
                    {
                        break;
                    }
                    /* jump to next linked event */
                    current_event = &p_events[current_event->next_event];
                }
                /* current event is the one before the insert point and next event is after insertion point
                next_event == EIT_DATA_INVALID - insert new event at the end of list */
                if (current_event->next_event == EIT_DATA_INVALID)
                {
                    new_addr->next_event = EIT_DATA_INVALID;
                }
                else /* must have found a later event so insert new event after current but before next */
                {
                    new_addr->next_event = current_event->next_event;
                }
                current_event->next_event =
                    (USHORT)(subtable->inter->events_stored & ~EIT_DATA_FLAG_NVOD) - 1;
            }
        }
        status = OK;
    }
    return (status);
}
#endif /* ENABLE_NVOD_SUPPORT */


/****************************************************************************
 *
 *  Function Name : EitInsertNormIntermediateEvent
 *  Description   : build intermediate chunk - called per section acquired
 *                  Memory is already allocated and locked,
 *                  by calling EitIntermediateAllocateLockInit()
 *                  start_day = 0 - 3
 *                  should have already checked that there is enough room in
 *                  intermediate chunk to store the event
 *
 *  Parameters   : SUB_TABLE_EIT_SC *subtable - pointer to subtable
 *                 EIT_EVT_NORM *event - pointer to event to store
 *                 USHORT start_day -
 *           Out : EIT_NORM_INTERMEDIATE **event_out - pointer to event stored in CMM
 *
 *  Modifies     : event->name
 *                 subtable->inter->gap
 *  Returns      : OK if subtable->inter != NULL and start_day is valid
 *
 ******************************************************************************/
static STATUS EitInsertNormIntermediateEvent(SUB_TABLE_EIT_SC *subtable,
                                             EIT_EVT_NORM *event,
                                             EIT_NORM_INTERMEDIATE **event_out,
                                             USHORT start_day)
{
    EIT_NORM_INTERMEDIATE *p_events, *current_event, *event_new_addr;
    EIT_NORM_INTERMEDIATE new_data;
    STATUS status = ERROR;

    /* check - memory is allocated, valid start day */
    if ((subtable->inter != NULL) && (start_day < 4))
    {
        /* create norm intermediate event data */
        new_data.evt = *event;
        new_data.next_event = EIT_DATA_INVALID;
        new_data.start_day = start_day; /* 0 -3 */

        /* add event to end of list - end of intermediate data header + (number of events * their size) */
        p_events = (EIT_NORM_INTERMEDIATE*)&subtable->inter[1];
        event_new_addr =  &p_events[subtable->inter->events_stored];
        memcpy(event_new_addr, &new_data, EIT_NORM_INTER_SIZE);
        subtable->inter->events_stored++;
        subtable->inter->gap_size -= EIT_NORM_INTER_SIZE;

        /* update relevant list offsets to maintain chronological order */
        p_events = (EIT_NORM_INTERMEDIATE*)&subtable->inter[1];

        /* working 1 event ahead - so deal with special cases first
        first ever event in subtable */
        if (subtable->inter->events_stored == 1)
        {
            p_events[0].next_event = EIT_DATA_INVALID;
            subtable->inter->first_event = 0;
        }
        else
        {
            /* check if new event is earlier than current head of list */
            if (EVENT_EARLIER(new_data, p_events[subtable->inter->first_event]))
            {
                /* update new event's next_event to previous first_event offset */
                event_new_addr->next_event = subtable->inter->first_event;
                /* update first_event to offset of newly stored event */
                subtable->inter->first_event = subtable->inter->events_stored - 1;
            }
            else
            {
                current_event = &p_events[subtable->inter->first_event];
                /* run through list while new event is earlier and we haven't reached
                   the one before the end */
                while(current_event->next_event != EIT_DATA_INVALID)
                {
                     /* if new event is earlier than the next */
                    if (EVENT_EARLIER(new_data, p_events[current_event->next_event]))
                    {
                        break;
                    }
                    /* jump to next linked event */
                    current_event = &p_events[current_event->next_event];
                }
                /* current event is the one before the insert point and next event is
                   after insertion point insert new event at the end of list */
                if (current_event->next_event == EIT_DATA_INVALID)
                {
                    event_new_addr->next_event = EIT_DATA_INVALID;
                }
                else /* must have found a later event so insert new
                        event after current but before next */
                {
                    event_new_addr->next_event = current_event->next_event;
                }
                current_event->next_event = subtable->inter->events_stored - 1;
            }
        }
        *event_out = event_new_addr;
        status = OK;
    }
    return (status);

}

/****************************************************************************
 *
 *  Function Name :FormatContentData
 *  Description   : Formats the Crid Identifier descriptor in to the proper pormat for caching
 *  Parameters   :In:   content_data
 *                      content_length
 *                      repeat_data
 *                      repeat_data_length
 *                      xtv_record_replay_info
 *                      record_replay_info_length
 *                      extended_info_length
 *                      bdl_data
 *                      bdl_length
 *
 *                Out : temp_ex_info
 *
 *  Modifies     :  temp_ex_info
 *  Returns      : Always OK
 ******************************************************************************/
static STATUS FormatContentData(UBYTE *content_data,
                                 USHORT *content_length,
                                 UBYTE *repeat_data,
                                 USHORT *repeat_data_length,
                                 UBYTE *xtv_record_replay_info,
                                 USHORT *record_replay_info_length,
                                 UBYTE * temp_ex_info,
                                 USHORT extended_info_length,
                                 UBYTE *bdl_data,
                                 USHORT bdl_length)
{
    USHORT content_data_bytes_proc = 0;
    UBYTE identifier_type;
    UBYTE identifier_length=0;
    UBYTE no_push_identifiers = 0, no_pull_identifiers = 0;
    UBYTE content_tag = 0x00;
    USHORT bytes_formatted=1;
    USHORT identifier;
    USHORT push_loc=0,pull_loc=0;
    USHORT max_id_length,length,repeat_info_time;
    UBYTE num_repeat_info_present = 0;

    memset(temp_ex_info,0x00,255);

    if(*content_length>0 && content_data!= NULL)
        for(identifier=0;identifier<=3;identifier++)
        {
            switch(identifier)
            {
                 case UPID:
                    content_data_bytes_proc=0;
                    while(content_data_bytes_proc < *content_length)
                    {
                        /*Retrieve identifier type from section*/
                            identifier_type = (content_data [content_data_bytes_proc]>>5) & 0x07;/* 0x07*/
                            /*Retrieve identifier length from section*/
                            identifier_length= ((content_data [content_data_bytes_proc]>>3) & 0x03)+1;
                        content_data_bytes_proc +=1;
/*CQ 897288*/
                        if(identifier_type==(UBYTE)UPID)
                        {
                            content_tag = content_tag | UPID_MASK;
                            /*Extract 2 bytes Expiration Date*/
                            temp_ex_info[bytes_formatted]=content_data[content_data_bytes_proc];
                            bytes_formatted+=1;content_data_bytes_proc+=1;
                            temp_ex_info[bytes_formatted]=content_data[content_data_bytes_proc];
                            length=identifier_length;
                            max_id_length = MAX_UPID_LENGTH;
                            while(length > 0)
                            {
                                temp_ex_info[bytes_formatted + max_id_length]= content_data[content_data_bytes_proc+length];
                                length--;max_id_length--;
                            }
                            bytes_formatted+=5;
                            content_data_bytes_proc =content_data_bytes_proc + identifier_length +1;
                        }
                        else
                        {
                            content_data_bytes_proc = content_data_bytes_proc +identifier_length+2;
                        }
                       }
                break;
                 case SERIES:
                    content_data_bytes_proc=0;
                    while(content_data_bytes_proc < *content_length)
                    {
                        /*Retrieve identifier type from section*/
                            identifier_type = (content_data [content_data_bytes_proc]>>5) & 0x07;/* 0x07*/
                            /*Retrieve identifier length from section*/
                            identifier_length= ((content_data [content_data_bytes_proc]>>3) & 0x03)+1;
                        content_data_bytes_proc +=1;
/*CQ 897288*/
                        if(identifier_type==(UBYTE)SERIES)
                        {
                            content_tag = content_tag | SERIES_MASK;
                            /*Extract 2 bytes Expiration Date*/
                            temp_ex_info[bytes_formatted]=content_data[content_data_bytes_proc];
                            bytes_formatted+=1;content_data_bytes_proc+=1;
                            temp_ex_info[bytes_formatted]=content_data[content_data_bytes_proc];
                            length=identifier_length;
                            max_id_length = MAX_SERIES_ID_LENGTH;
                            while(length > 0)
                            {
                                temp_ex_info[bytes_formatted + max_id_length]= content_data[content_data_bytes_proc+length];
                                length--;max_id_length--;
                            }
                            bytes_formatted+=3;
                            content_data_bytes_proc =content_data_bytes_proc + identifier_length +1;
                        }
                        else
                        {
                            content_data_bytes_proc = content_data_bytes_proc +identifier_length+2;
                        }
                    }
                    break;
                 case PUSH:
                    content_data_bytes_proc=0;
                    while(content_data_bytes_proc < *content_length)
                    {
                        /*Retrieve identifier type from section*/
                            identifier_type = (content_data [content_data_bytes_proc]>>5) & 0x07;/* 0x07*/
                            /*Retrieve identifier length from section*/
                            identifier_length= ((content_data [content_data_bytes_proc]>>3) & 0x03)+1;
                        content_data_bytes_proc +=1;
/*CQ 897288*/
                        if(identifier_type==(UBYTE)PUSH)
                        {
                            no_push_identifiers +=1;
                            if( no_push_identifiers == 1 )
                            {
                                content_tag = content_tag | PUSH_MASK;
                                push_loc = bytes_formatted;
                                bytes_formatted+=1;
                            }
                            temp_ex_info[bytes_formatted]=content_data[content_data_bytes_proc];
                            bytes_formatted+=1;content_data_bytes_proc+=1;
                            temp_ex_info[bytes_formatted]=content_data[content_data_bytes_proc];
                            length=identifier_length;
                            max_id_length = MAX_PUSH_ID_LENGTH;
                            while(length > 0)
                            {
                                temp_ex_info[bytes_formatted + max_id_length]= content_data[content_data_bytes_proc+length];
                                length--;max_id_length--;
                            }
                            bytes_formatted+=5;
                            content_data_bytes_proc =content_data_bytes_proc + identifier_length +1;
                        }
                        else
                        {
                            content_data_bytes_proc = content_data_bytes_proc +identifier_length+2;
                        }
                    }
                    break;
                case PULL:
                    content_data_bytes_proc=0;
                    while(content_data_bytes_proc < *content_length)
                        {
                            /*Retrieve identifier type from section*/
                                identifier_type = (content_data [content_data_bytes_proc]>>5) & 0x07;/* 0x07*/
                                /*Retrieve identifier length from section*/
                                identifier_length= ((content_data [content_data_bytes_proc]>>3) & 0x03)+1;
                            content_data_bytes_proc +=1;
/*CQ 897288*/
                            if(identifier_type==(UBYTE)PULL)
                            {
                                no_pull_identifiers +=1;
                                if( no_pull_identifiers == 1 )
                                {
                                    content_tag = content_tag | PULL_MASK;
                                    pull_loc = bytes_formatted;
                                    bytes_formatted+=1;
                                }
                                temp_ex_info[bytes_formatted]=content_data[content_data_bytes_proc];
                                bytes_formatted+=1;content_data_bytes_proc+=1;
                                temp_ex_info[bytes_formatted]=content_data[content_data_bytes_proc];
                                length=identifier_length;
                                max_id_length = MAX_PULL_ID_LENGTH;
                                while(length > 0)
                                {
                                    temp_ex_info[bytes_formatted + max_id_length]= content_data[content_data_bytes_proc+length];
                                    length--;max_id_length--;
                                }
                                bytes_formatted+=5;
                                content_data_bytes_proc =content_data_bytes_proc + identifier_length +1;
                            }
                            else
                            {
                                content_data_bytes_proc = content_data_bytes_proc +identifier_length+2;
                            }
                        }
                    break;
                default:
                        break;
            }
        }
    if ((*repeat_data_length > 0) && (repeat_data != NULL))
    {
        /* The parameter repeat_data, passed to this function is 14 bytes data. What is cached is 12 bytes.
        The two bytes are saved this way -
        1. While storing time, divide the number of seconds by 2.
        2. Content info loop length value in repeat_data is always constant. This too is not cached*/
        content_tag = content_tag | REPEAT_INFO_MASK;
        num_repeat_info_present = (*repeat_data_length / (MAX_REPEAT_INFO_LENGTH + 2));
        temp_ex_info[bytes_formatted] = num_repeat_info_present;
        bytes_formatted++;

        while(num_repeat_info_present != 0)
        {
            length = (MAX_REPEAT_INFO_LENGTH + 2) - 1;
            max_id_length = MAX_REPEAT_INFO_LENGTH - 1;
            temp_ex_info[bytes_formatted] = repeat_data[0];
            temp_ex_info[bytes_formatted + 1] = repeat_data[1];
            repeat_info_time = (USHORT)(BcdTimeToBinary((ULONG)((repeat_data[2] * (ULONG)SHORT_OFFSET)
                                + (repeat_data[3] * (ULONG)BYTE_OFFSET)
                                + (repeat_data[4]))) / DIS_START_TIME_OFFSET);
            temp_ex_info[bytes_formatted + 2] = (UBYTE)(repeat_info_time >> 8);
            temp_ex_info[bytes_formatted + 3] = (UBYTE)(repeat_info_time & 0x00FF);
            /* We have now processed first 5 bytes of repeat_data. Now we need to process and store
            the remaining 9 bytes*/
            while(length >= 5) /* Start processing from 6th byte ie array index = 5 */
            {
                /* Of the remaining 9 bytes, store only 8 bytes. There is no need to store 12th byte as
                it represents content info loop length, whose value is always 8+8 = 16 bits.*/
                if (length != 11) /* Skip 12th byte */
                {
                    temp_ex_info[bytes_formatted + max_id_length] = repeat_data[length];
                    max_id_length--;
                }
                length--;
            }
            bytes_formatted += MAX_REPEAT_INFO_LENGTH;
            num_repeat_info_present--;
            repeat_data += MAX_REPEAT_INFO_LENGTH + 2;
        }
    }
    if ( extended_info_length > 0 )
    {   /* Set the mask & store DVB extended info length after
        * 1. the CRID identifier Data
        * 2. Repeat Info Data
        */
        content_tag |= EXTENDED_INFO_MASK;
        temp_ex_info[bytes_formatted] = (UBYTE)((extended_info_length & 0xFF00) >> 8);
        temp_ex_info[bytes_formatted + 1] = (UBYTE)(extended_info_length & 0x00FF);
        bytes_formatted += 2;
        EXT_INFO_STORE2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormatContentData", "Extended Info Mask Set"));
    }

    if (bdl_length > 0)
    {
        content_tag |= BDL_INFO_MASK;

        /*
         * total 13 bytes (15 bytes in SKEVT-B) of BDL data
         * 2 bytes for last_tx_data, 8 bytes for bdl content size, 1 byte for asset type and 2 bytes (4 bytes in SKEVT-B) for asset expiration date. 
         */
        memcpy(&temp_ex_info[bytes_formatted], bdl_data, MAX_BDL_INFO_LENGTH);

        BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormatContentData", "BDL Info Mask Set bdl_length %d MAX_BDL_INFO_LENGTH %d", bdl_length, MAX_BDL_INFO_LENGTH));
#ifdef SKEVT_B_SCHEDULE
        BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormatContentData", "BDL Data %X %X %X %X %X %X %X %X %X %X %X %X %X %X %X",
#else
        BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormatContentData", "BDL Data %X %X %X %X %X %X %X %X %X %X %X %X %X",
#endif
                        bdl_data[ 0 ],
                        bdl_data[ 1 ],
                        bdl_data[ 2 ],
                        bdl_data[ 3 ],
                        bdl_data[ 4 ],
                        bdl_data[ 5 ],
                        bdl_data[ 6 ],
                        bdl_data[ 7 ],
                        bdl_data[ 8 ],
                        bdl_data[ 9 ],
                        bdl_data[10 ],
                        bdl_data[ 11 ],
#ifdef SKEVT_B_SCHEDULE
                        bdl_data[ 12 ],
                        bdl_data[ 13 ],
                        bdl_data[ 14 ]));                     
#else
                        bdl_data[ 12 ]));
#endif
        bytes_formatted += MAX_BDL_INFO_LENGTH;
     }

    if((*record_replay_info_length > 0) && (xtv_record_replay_info != NULL))
    {
        content_tag |= RECORD_REPLAY_INFO_MASK;
        *record_replay_info_length = (*record_replay_info_length > MAX_RECORD_REPLAY_INFO_LENGTH) ? 
                    MAX_RECORD_REPLAY_INFO_LENGTH :*record_replay_info_length;
        memcpy(&temp_ex_info[bytes_formatted], xtv_record_replay_info, *record_replay_info_length);
        bytes_formatted += MAX_RECORD_REPLAY_INFO_LENGTH;
    }

    temp_ex_info[0]=content_tag;

    if(no_push_identifiers>=1)
    {
        temp_ex_info[push_loc]=no_push_identifiers;
    }
    if(no_pull_identifiers>=1)
    {
        temp_ex_info[pull_loc]=no_pull_identifiers;
    }

    *content_length = bytes_formatted;
    push_loc=0;pull_loc=0;

    return OK;

}

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
/****************************************************************************
 *
 *  Function Name : IsValidSeriesEvent
 *  Description   : called when distiling a DVB section to identify irdeto series
 *                  link descriptor
 *
 *  Parameters    : UBYTE *content_data - pointer to series data 
 *                  USHORT content_length - length of the series content
 *
 *  Modifies      :
 *
 *  Returns       : TRUE, when content data carries valid SERIES identifier, else
 *                  FALSE
 *
 ******************************************************************************/
BOOLEAN IsValidSeriesEvent(UBYTE *content_data,USHORT content_length)
{
    USHORT content_data_bytes_proc = 0;
    USHORT identifier_length = 0;
    BOOLEAN valid_series_id = FALSE;
    UBYTE identifier_type;

    if(content_length > 0 && content_data !=NULL)
    {       
        while(content_data_bytes_proc < content_length)
        {
            /*Retrieve identifier type from section*/
            identifier_type = (content_data [content_data_bytes_proc]>>5) & 0x07;
            /*Retrieve identifier length from section*/
            identifier_length= ((content_data [content_data_bytes_proc]>>3) & 0x03)+1;
            content_data_bytes_proc +=1;
            if(identifier_type==(UBYTE)SERIES)
            {
                valid_series_id = TRUE;
                break;
            }
            else
            {
                content_data_bytes_proc = content_data_bytes_proc +identifier_length+2;
            }
        }         
    }
    
    return valid_series_id;
}
#endif /*CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT*/

/****************************************************************************
 *
 *  Function Name : EitInsertIntermediateName
 *  Description   : called after a successful event insertion
 *                  should have checked for enough memory already
 *                  Also collects Huffman stats on the string
 *
 *  Parameters   : SUB_TABLE_EIT_SC *subtable - pointer to subtable
 *                 EIT_NORM_INTERMEDIATE *event - pointer to associated event
 *                 UBYTE *name_string - pointer to event name string
 *                 USHORT name_length - length of name string
 *
 *  Modifies     :
 *
 *  Returns      : OK if new name offset is less than maximum
 *
 ******************************************************************************/
static STATUS EitInsertIntermediateName(SUB_TABLE_EIT_SC *subtable,
                                        EIT_NORM_INTERMEDIATE *event,
                                        UBYTE *name_string,
                                        USHORT name_length,
                                        UBYTE *content,
                                        USHORT content_length)
{
    UBYTE *string_new_addr;
    USHORT offset;
    STATUS status = NOT_OK;

    if (((name_string != NULL) && (name_length > 0)) ||
         ((content != NULL) && (content_length > 0))
       )
       {
            /* now add name string from bottom of memory block */
            string_new_addr = (((UBYTE*)&subtable->inter[1] +
                              (subtable->inter->events_stored * EIT_NORM_INTER_SIZE)) +
                               subtable->inter->gap_size) - (name_length + content_length);
            offset = (USHORT)(((((UBYTE*)subtable->inter) + subtable->inter->chunk_size)) - string_new_addr);
            if (offset < EIT_MAX_STRING_OFFSET)
            {
                if ( ((GetHuffmanState() == HUFF_COLLECTING_STATS) ||
                    (GetHuffmanState() == HUFF_NOT_INITIALISED)) &&
                    (name_length > 0 ) )
                {
                    (void)WhatLengthCompressed(name_string, name_length);
                }

                (void)memcpy(string_new_addr,content,content_length);
                string_new_addr = string_new_addr+content_length;
                (void)memcpy(string_new_addr, name_string, name_length);
                event->evt.extended_info = offset;
                event->extended_info_length = (UBYTE)(name_length + content_length);
                subtable->inter->gap_size = subtable->inter->gap_size -((UBYTE)name_length+(UBYTE)content_length);
                status = OK;
            }
        }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : EitInsertIntermediateSynopsis
 *  Description   : called after a successful event insertion
 *                  should have checked for enough memory already
 *                  Also, collects Huffman stats on the string
 *
 *  Parameters  : synopsis_header - pointer to locked synopsis memory block
 *                event - pointer to associated event
 *                synopsis_string - pointer to synopsis string
 *                synopsis_length - length of synopsis string
 *
 *
 *  Modifies
 *
 *  Returns       : OK - if new offset is less than maximum
 *                  NOT_OK
 *
 ******************************************************************************/
static STATUS EitInsertIntermediateSynopsis(EIT_INTERMEDIATE_SYNOPSIS_HEADER *synopsis_header,
                                            EIT_NORM_INTERMEDIATE *event,
                                            UBYTE *synopsis_string,
                                            USHORT synopsis_length,
                                            UBYTE *extended_info_data,
                                            USHORT extended_info_length)
{
    UBYTE *current_synopsis_end;
    USHORT offset;
    STATUS status = NOT_OK;

    current_synopsis_end = ((UBYTE*)&synopsis_header[0]) + synopsis_header->bytes_used;
    offset = synopsis_header->bytes_used;
    if (offset < EIT_MAX_STRING_OFFSET)
    {
        if ((GetHuffmanState() == HUFF_COLLECTING_STATS) ||
            (GetHuffmanState() == HUFF_NOT_INITIALISED))
        {
            if (synopsis_length > 0)
            {
                (void)WhatLengthCompressed(synopsis_string, synopsis_length);
            }

            if (extended_info_length > 0)
            {
                (void)WhatLengthCompressed(extended_info_data, extended_info_length);
            }
        }
        if (synopsis_length > 0)
        {
            memcpy(current_synopsis_end, synopsis_string, synopsis_length);
            event->evt.synopsis = offset;
            event->synopsis_length = (UBYTE)synopsis_length;
            synopsis_header->bytes_used += (UBYTE)synopsis_length;
            status = OK;
        }

        if ( extended_info_length > 0 )
        {
            memcpy(current_synopsis_end + synopsis_length, extended_info_data, extended_info_length);
            event->evt.synopsis = offset;
            event->synopsis_length = (UBYTE)synopsis_length;
            synopsis_header->bytes_used += extended_info_length;
            status = OK;

            EXT_INFO_STORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitInsertIntermediateSynopsis", "Synopsis:Length:%d; Offset:%d", synopsis_length, offset));
            EXT_INFO_STORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitInsertIntermediateSynopsis", "Extended_info:Length:%d; Offset:%d", extended_info_length, (offset + synopsis_length)));
        }
    }
    return (status);
}

#ifdef ENABLE_NVOD_SUPPORT
/****************************************************************************
 *
 *  Function Name : StoreNvodEvent
 *  Description   : called when distiling a DVB section to store an NVOD event
 *
 *  Parameters    : DB_ACCESS_CONTROL *access - pointer to inialised access structure
 *                  EIT_EVT_NVOD *event - pointer to event to store
 *
 *  Modifies      :
 *
 *  Returns       : OK, unless we fail to allocate any initial memory for the events
 *                  then return NOT_OK
 *
 ******************************************************************************/
STATUS StoreNvodEvent(DB_ACCESS_CONTROL *db_access, EIT_EVT_NVOD *event)
{
    MEMORY_TAG realloc_inter_tag;
    EIT_INTERMEDIATE_DATA_HEADER *realloc_inter_header;
    SUB_TABLE_EIT_SC *subtable = (SUB_TABLE_EIT_SC*)db_access->sub_table;
    ULONG realloc_size;
    STATUS store_status = NOT_OK;
    STATUS init_status = OK;

    if (subtable->inter == NULL)
    {
        /* unlocked when subtable is complete */
        init_status = EitIntermediateAllocateLockInit(subtable, TRUE);
    }

    if (init_status == OK)
    {
        store_status = OK;
        if (subtable->inter->gap_size < EIT_NVOD_INTER_SIZE)
        {
            store_status = NOT_OK;
            realloc_size = subtable->inter->chunk_size + (EVENT_REALLOC_NUM * EIT_NVOD_INTER_SIZE);
            if (EitMemoryAllocateAndLock(subtable,
                                         realloc_size,
                                         &realloc_inter_tag,
                                         (void**)&realloc_inter_header,
                                         SHRINK_EVENTS) == OK)
            {
                /*copy the events + header */
                memcpy(realloc_inter_header, subtable->inter, (size_t)subtable->inter->chunk_size);

                CMIMemoryRelease(&subtable->inter->tag);

                realloc_inter_header->tag = realloc_inter_tag;
                realloc_inter_header->chunk_size = realloc_size;
                realloc_inter_header->gap_size = realloc_inter_header->chunk_size -
                            (((realloc_inter_header->events_stored & ~EIT_DATA_FLAG_NVOD) *
                            EIT_NVOD_INTER_SIZE) + EIT_INTER_DATA_HEADER_SIZE);
                subtable->inter = realloc_inter_header;
                store_status = OK;
            }
        }

        if (store_status == OK)
        {
            EitInsertNvodIntermediateEvent(subtable, event, db_access->day_offset);
        }
    }
    return (init_status);
}
#endif /* ENABLE_NVOD_SUPPORT */

#ifdef STORE_EITSC_ONLY_IN_CDB
/****************************************************************************
 *
 *  Function Name : StoreNormEventInfoInCDB
 *  Description   : called when distiling a DVB section to store a normal event into database
 *
 *  Parameters    : DB_ACCESS_CONTROL *access - pointer to inialised access structure
 *                  EIT_EVT_NVOD *event - pointer to event to store
 *                  SHORT_EVENT *event_info - pointer to structure containing name / synopsis info
 *
 *  Modifies      :
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS StoreNormEventInfoInCDB(DB_ACCESS_CONTROL *db_access, CDB_NORMAL_EVENT_INFO *cdb_eit_norm)
{
    UBYTE *content;
    UBYTE ex_info[255]={0};
    SUB_TABLE_EIT_SC *sub_table = NULL;
    STATUS status = OK;
    SERVICE_REF serv_ref;
    EIT_SCHED_DAYS subtable_days;
    USHORT subtable_start_date;
#ifdef ENABLE_EMD_SUPPORT
    UBYTE table_type = 0;
#endif
    BOOLEAN is_pseudo_pf = FALSE;

    /*CQ 666245*/
    if(db_access != NULL)
    {

        if((cdb_eit_norm->content_data != NULL && cdb_eit_norm->content_length > 0) ||
            (cdb_eit_norm->repeat_data != NULL && cdb_eit_norm->repeat_data_length > 0) ||
            (cdb_eit_norm->xtv_record_replay_info != NULL && cdb_eit_norm->record_replay_info_length > 0) ||
            (cdb_eit_norm->bdl_data != NULL && cdb_eit_norm->bdl_length > 0) ||
            (cdb_eit_norm->extended_info_data != NULL && cdb_eit_norm->extended_info_length > 0))
        {
#ifndef DVB_EXTENDED_INFO_SUPPORT
            cdb_eit_norm->extended_info_length = 0;
#endif
            FormatContentData(cdb_eit_norm->content_data, &cdb_eit_norm->content_length, cdb_eit_norm->repeat_data, &cdb_eit_norm->repeat_data_length, cdb_eit_norm->xtv_record_replay_info, &cdb_eit_norm->record_replay_info_length, ex_info,
                    cdb_eit_norm->extended_info_length, cdb_eit_norm->bdl_data, cdb_eit_norm->bdl_length);
            content = ex_info;

            if(cdb_eit_norm->content_length > 255)
            {
                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StoreNormEvent", "Content Length > 255 Not Allowed content length %d", cdb_eit_norm->content_length));
            }

        }
        else
        {
           /*There is no crid identifier for this event*/
           ex_info[0]=0x00;
           content = ex_info;
           cdb_eit_norm->content_length = 1;
        }

#ifdef ENABLE_EMD_SUPPORT
        table_type = ((TABLE*)(db_access->table))->type;

        if(table_type == EIT_PF)
        {
            /* PF always will be in current day offset */
            cdb_eit_norm->event_day  = 0;
        }
        else
        {
            /* Calculate the current section day*/
            cdb_eit_norm->event_day  = (4*GetEitScDays(db_access)) + db_access->day_offset;
        }

        cdb_eit_norm->table_type = table_type;

        sub_table = (SUB_TABLE_EIT_SC *)(db_access->sub_table);

        if(cdb_eit_norm->table_type == EIT_PF)
        {
            /* PF will be always will be in 0th day, so 0th subtable is assigned here */
            subtable_days = DAYS_0_3;
        }
        else
        {
            subtable_days = sub_table->days;
        }

        /*ST_SUPPLEMENTARY status will be set in case of Pseudo PF*/
        /*CQ : 02330433*/
        if(STATUS_SET(sub_table->status, ST_SUPPLEMENTARY))
        {
            is_pseudo_pf = TRUE;
        }
        cdb_eit_norm->source = SOURCE_BROADCAST;
#else
        sub_table = (SUB_TABLE_EIT_SC *)(db_access->sub_table);
        subtable_days = sub_table->days;
#endif

        if(FALSE == is_pseudo_pf)
        {
            subtable_start_date = db_access->start_date;

            serv_ref.service_id             = sub_table->table_id_extension_1;
            serv_ref.transport_stream_id    = sub_table->table_id_extension_2;
            serv_ref.original_network_id    = sub_table->table_id_extension_3;

            status = CDB_CCI_StoreEvent(serv_ref, subtable_days, subtable_start_date, cdb_eit_norm, ex_info);
        }
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}
#endif



/****************************************************************************
 *
 *  Function Name : StoreNormEvent
 *  Description   : called when distiling a DVB section to store a normal non-NVOD event
 *
 *  Parameters    : DB_ACCESS_CONTROL *access           - pointer to inialised access structure
 *                  EIT_EVT_NVOD *event                 - pointer to event to store
 *                  SHORT_EVENT *event_info             - pointer to structure containing name / synopsis info
 *                  UBYTE *content_data                 -   pointer to content data
 *                  USHORT content_length               -     length of content data
 *                  UBYTE *repeat_data                  -   pointer to repeat data
 *                  USHORT repeat_data_length           -     length of repeat data
 *                  UBYTE *xtv_record_replay_info       -   pointer to record_replay data
 *                  USHORT record_replay_info_length    -     length of record_replay data
 *                  UBYTE *extended_info_data           -   pointer to extended_info data
 *                  USHORT extended_info_length         -     length of extended info data
 *                  UBYTE *bdl_data                     -   pointer to bdl data
 *                  USHORT bdl_length                   -     length of bdl data

 *  Modifies      :
 *
 *  Returns       : OK, unless we fail to allocate any initial memory for the events
 *                  then return NOT_OK
 *
 ******************************************************************************/
STATUS StoreNormEvent(DB_ACCESS_CONTROL *db_access,
                      EIT_EVT_NORM *event,
                      SHORT_EVENT *event_info,UBYTE *content_data,USHORT content_length,
                      UBYTE *repeat_data, USHORT repeat_data_length,
                      UBYTE *xtv_record_replay_info,USHORT record_replay_info_length,
                      UBYTE *extended_info_data, USHORT extended_info_length,
                      UBYTE *bdl_data, USHORT bdl_length)
{
    EIT_NORM_INTERMEDIATE *stored_event;
    SUB_TABLE_EIT_SC *subtable = (SUB_TABLE_EIT_SC*)db_access->sub_table;
    STATUS store_status = NOT_OK;
    STATUS init_status = OK;
    UBYTE *content;
    static UBYTE ex_info[255]={0};/*this for storing the crid identifier information to be appended with Name*/

    if((content_data!=NULL && content_length>0) ||
       (repeat_data != NULL && repeat_data_length > 0) ||
       (xtv_record_replay_info != NULL && record_replay_info_length > 0) ||
       (extended_info_data != NULL && extended_info_length > 0) ||
       (bdl_data != NULL && bdl_length > 0))
    {
         FormatContentData(content_data,
                            &content_length,
                            repeat_data,
                            &repeat_data_length,
                            xtv_record_replay_info,
                            &record_replay_info_length,
                            ex_info,
                            extended_info_length,
                            bdl_data,
                            bdl_length);
         content=ex_info;

         if(content_length > 255)
         {
             EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StoreNormEvent", "Content Length > 255 Not Allowed content length %d", content_length));
         }
    }
    else
    {
       /*There is no crid identifier for this event*/
       ex_info[0]=0x00;
       content= ex_info;
       content_length = 1;
    }
    if (subtable->inter == NULL)
    {
        /* intermediate memory unlocked when subtable is complete */
        init_status = EitIntermediateAllocateLockInit(subtable, FALSE);
    }

    if (init_status == OK)
    {
        store_status = OK;
        /* if we need to - realloc enough room for EVENT_REALLOC_NUM
           more events and name strings */
        if (subtable->inter->gap_size < (EIT_NORM_INTER_SIZE + (ULONG)event_info->name_length + content_length))
        {
            store_status = ReallocNormEvents(subtable);
        }

        if (store_status == OK)
        {
            if (EitInsertNormIntermediateEvent(subtable, event,
                 &stored_event, db_access->day_offset) == OK)
            {
                /* insert name string into intermediate chunk */
                store_status = EitInsertIntermediateName(subtable,
                                                         stored_event,
                                                         event_info->name,
                                                         event_info->name_length,
                                                         content,
                                                         content_length);

                StoreIntermediateSynopsis(subtable, db_access->day_offset, event_info, stored_event,
                                              extended_info_data , extended_info_length);
            }
        }
    }
    return (init_status);
}

/****************************************************************************
 *
 *  Function Name : ReallocNormEvents
 *  Description   : reallocates memory for EVENT_REALLOC_NUM more events
 *                  called when we haven't got enough room left to store
 *                  the current event
 *
 *  Parameters    : subtable - pointer to eit subtable to work on
 *
 *  Modifies      : subtable->inter
 *
 *  Returns       : NOT_OK / OK
 *
 ******************************************************************************/
static STATUS ReallocNormEvents(SUB_TABLE_EIT_SC *subtable)
{
    MEMORY_TAG realloc_inter_tag;
    EIT_INTERMEDIATE_DATA_HEADER *realloc_inter_header;
    ULONG realloc_size, string_size, header_and_events_size;
    STATUS store_status = NOT_OK;

    realloc_size = subtable->inter->chunk_size + (EVENT_REALLOC_NUM * (EIT_NORM_INTER_SIZE +
                   (f_EIT_av_event_name_len / 100)));

    if (EitMemoryAllocateAndLock(subtable,
                                 realloc_size,
                                 &realloc_inter_tag,
                                 (void**)&realloc_inter_header,
                                 SHRINK_EVENTS) == OK)
    {
        header_and_events_size = (((ULONG)subtable->inter->events_stored) * EIT_NORM_INTER_SIZE)
                                 + EIT_INTER_DATA_HEADER_SIZE;
        /*copy the events + header to top */
        memcpy(realloc_inter_header, subtable->inter, (size_t)header_and_events_size);
        /* copy the strings to bottom */
        string_size = subtable->inter->chunk_size - (header_and_events_size +
                       subtable->inter->gap_size);

        memcpy(((UBYTE*)realloc_inter_header) + (realloc_size - string_size),
               ((UBYTE*)subtable->inter) + (subtable->inter->gap_size + header_and_events_size),
               (size_t)string_size);

        CMIMemoryRelease(&subtable->inter->tag);

        realloc_inter_header->tag = realloc_inter_tag;
        realloc_inter_header->chunk_size = realloc_size;
        realloc_inter_header->gap_size = realloc_inter_header->chunk_size -
                                         (header_and_events_size + string_size);
        subtable->inter = realloc_inter_header;
        store_status = OK;
    }
    return (store_status);
}


/****************************************************************************
 *
 *  Function Name : StoreIntermediateSynopsis
 *  Description   : handles storing / reallocation of synopsis data
 *
 *  Parameters    : SUB_TABLE_EIT_SC *subtable - pointer to subtable
 *                  USHORT start_day - subtable day offset 0 - 3
 *                  SHORT_EVENT *event_info - pointer to name / synopsis info
 *                  EIT_NORM_INTERMEDIATE *stored_event - pointer to associated event
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
static void StoreIntermediateSynopsis(SUB_TABLE_EIT_SC *subtable,
                                      USHORT start_day,
                                      SHORT_EVENT *event_info,
                                      EIT_NORM_INTERMEDIATE *stored_event,
                                      UBYTE *extended_info_data,
                                      USHORT extended_info_length)
{
    MEMORY_TAG new_synopsis_tag;
    EIT_INTERMEDIATE_SYNOPSIS_HEADER *synopsis_header;
    BOOLEAN store_synopsis = TRUE;
    ULONG realloc_size;
    USHORT max_cutoff_time;
    UBYTE max_cutoff_day;
    UBYTE actual_event_day;

    /* These following variables are to access the DVB Extended info
     * stored along with the name. */
    UBYTE *point_extended_info;
    STATUS stat = NOT_OK;
    UBYTE *extended_info_length_in_name = NULL;

    if(((event_info->synopsis != NULL) && (event_info->synopsis_length != 0)) ||
       ((extended_info_data != NULL) && (extended_info_length != 0)))
    {
        /* allocate + store synopsis acording to EIT_hours_synopsis */
        max_cutoff_day = (UBYTE)(((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff /
                          SECONDS_IN_DAY);
        max_cutoff_time = (USHORT)((((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff -
                          (max_cutoff_day  * SECONDS_IN_DAY)) / DIS_START_TIME_OFFSET);
/*CQ 897288*/
        actual_event_day = (UBYTE)(start_day + (NUM_OF_DAYS * (ULONG)subtable->days));
        if ((actual_event_day < max_cutoff_day) ||
            ((actual_event_day == max_cutoff_day) &&
             (stored_event->evt.start_time < max_cutoff_time)))
        {
            while((store_synopsis == TRUE) &&
                  (actual_event_day < (max_cutoff_day) ||
                  ((actual_event_day == max_cutoff_day) &&
                   stored_event->evt.start_time < max_cutoff_time)))
            {
                if (subtable->inter->day_synopsis[start_day] == NULL)
                {
                    /*allocate synopsis for this day */
                    if (EitMemoryAllocateAndLock(subtable,
                                                 f_EIT_synopsis_size,
                                                 &new_synopsis_tag,
                                                 (void**)&synopsis_header,
                                                 NONE) == OK)
                    {
                        synopsis_header->bytes_used = EIT_INTER_SYNOPSIS_HEADER_SIZE;
                        synopsis_header->chunk_size = (USHORT)f_EIT_synopsis_size;
                        synopsis_header->tag = new_synopsis_tag;
                        subtable->inter->day_synopsis[start_day] = synopsis_header;

                        /* update cutoff using updated EIT_hours_of_synopsis from
                           EitMemoryAllocateAndLock() */
                        max_cutoff_day =
                            (UBYTE)(((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff / SECONDS_IN_DAY);
                        max_cutoff_time = (USHORT)((((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff -
                                          (max_cutoff_day * SECONDS_IN_DAY)) / DIS_START_TIME_OFFSET);

                        /*back to the top to see if the event is still within the cutoff time */
                        continue;
                    }
                    else /* haven't managed to allocate any memory so don't try to store the synopsis */
                    {
                        store_synopsis = FALSE;
                    }
                }
                else /* if we need to realloc */
                {
                    if ((subtable->inter->day_synopsis[start_day]->chunk_size +
                         event_info->synopsis_length + extended_info_length) > EIT_MAX_STRING_OFFSET)
                    {
                           /* This condition is to make sure that we store Extended Info Length as 0(ZERO)
                            * which is stored along with the name tag as there is no enough space to store
                            * the extended info */
                            store_synopsis = FALSE;
                            extended_info_length = 0;
                            if(stored_event->evt.extended_info != EIT_DATA_INVALID)
                            {
                                point_extended_info = &(((UBYTE*)subtable->inter)[subtable->inter->chunk_size - stored_event->evt.extended_info]);
                                stat = ExtendedOffsetInExInfo(point_extended_info,&extended_info_length_in_name);
                                if ( stat == OK )
                                {
                                     *extended_info_length_in_name = 0x00;
                                     *(extended_info_length_in_name + 1) = 0x00;
                                     EXT_INFO_STORE2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StoreIntermediateSynopsis", "Extended Info being discarded due to lack of memory."));
                                }
                            }
                    }

                    if ((subtable->inter->day_synopsis[start_day]->chunk_size -
                         subtable->inter->day_synopsis[start_day]->bytes_used) <
                             (event_info->synopsis_length + extended_info_length))
                    {
                        store_synopsis = FALSE;
                        realloc_size = subtable->inter->day_synopsis[start_day]->chunk_size +
                                       (EVENT_REALLOC_NUM * (f_EIT_av_synopsis_len / 100));
                        if (EitMemoryAllocateAndLock(subtable,
                                                     realloc_size,
                                                     &new_synopsis_tag,
                                                     (void**)&synopsis_header,
                                                     NONE) == OK)
                        {
                            memcpy(synopsis_header,
                                   subtable->inter->day_synopsis[start_day],
                                   subtable->inter->day_synopsis[start_day]->chunk_size);

                            CMIMemoryRelease(&subtable->inter->day_synopsis[start_day]->tag);

                            subtable->inter->day_synopsis[start_day] = synopsis_header;
                            subtable->inter->day_synopsis[start_day]->tag = new_synopsis_tag;
                            subtable->inter->day_synopsis[start_day]->chunk_size = (USHORT)realloc_size;
                            store_synopsis = TRUE;

                            /* update cutoff using updated EIT_hours_of_synopsis from
                                EitMemoryAllocateAndLock() */
                            max_cutoff_day =
                                (UBYTE)(((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff / SECONDS_IN_DAY);
                            max_cutoff_time = (USHORT)((((TABLE_EIT_SC*)subtable->parent)->synopsis_cutoff -
                                              (max_cutoff_day * SECONDS_IN_DAY)) / DIS_START_TIME_OFFSET);

                            /*back to the top to see if the event is still within the cutoff time */
                            continue;
                        }
                    }
                }

                if (store_synopsis == TRUE)
                {
                    /* synopsis should have already been allocated and locked */
                    synopsis_header = subtable->inter->day_synopsis[start_day];
                    EitInsertIntermediateSynopsis(synopsis_header,
                                                  stored_event,
                                                  event_info->synopsis,
                                                  event_info->synopsis_length,
                                                  extended_info_data,
                                                  extended_info_length);
                    store_synopsis = FALSE;
                }
            }
        }
    }
}

/****************************************************************************
 *
 *  Function Name : EitReleaseInter
 *  Description   : release's subtable data and updates f_EIT_memory_usage
 *
 *  Parameters    : SUB_TABLE *subtable - pointer to subtable
 *
 *  Modifies      : subtable->inter, f_EIT_memory_usage
 *
 *  Returns       :
 *
 ******************************************************************************/
void EitReleaseInter(SUB_TABLE *subtable)
{
    MEMORY_TAG inter_tag;
    UBYTE i;

    if (((SUB_TABLE_EIT_SC*)subtable)->inter != NULL)
    {
        inter_tag = ((SUB_TABLE_EIT_SC*)subtable)->inter->tag;
        /* don't forget the intermediate synopsis memory with normal events */
        if(!(((SUB_TABLE_EIT_SC*)subtable)->inter->events_stored & EIT_DATA_FLAG_NVOD))
        {
            for (i = 0 ; i < 4 ; i++)
            {
                if (((SUB_TABLE_EIT_SC*)subtable)->inter->day_synopsis[i] != NULL)
                {
                    CMIMemoryRelease(&((SUB_TABLE_EIT_SC*)subtable)->inter->day_synopsis[i]->tag);
                    ((SUB_TABLE_EIT_SC*)subtable)->inter->day_synopsis[i] = NULL;
                }
            }
        }

        CMIMemoryRelease(&inter_tag);
        ((SUB_TABLE_EIT_SC*)subtable)->inter = NULL;
    }
}

/****************************************************************************
 *
 *  Function Name : EitInterDataLock
 *  Description   : Locks and dereferences the chunk of memory pointed to by subtable->inter
 *
 *
 *  Parameters    : subtable -  The schedule sub table we are interested in
 *                : ptr - The address where the pointer to the EIT_DATA chunk
 *                            should be returned
 *
 *  Modifies      : *ptr
 *  Returns       : OK        If successful
 *                  NOT_OK    If subtable->inter->tag is invalid
 *
 ******************************************************************************/
STATUS EitInterDataLock(SUB_TABLE *subtable, void **ptr)
{
    STATUS status = NOT_OK;

    if ((subtable != NULL) &&
        (((SUB_TABLE_EIT_SC*)subtable)->inter != NULL) &&
        (((SUB_TABLE_EIT_SC*)subtable)->inter->tag != NULL))
    {
        status = CMIMemoryLock(((SUB_TABLE_EIT_SC*)subtable)->inter->tag, ptr);
    }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : EitInterDataUnLock
 *  Description   : Unlocks the CMM chunk locked by EitInterDataLock
 *
 *
 *  Parameters    : subtable - The schedule sub table for which we are
 *                             unlocking the EIT_DATA chunk
 *
 *  Modifies      :
 *  Returns       : OK        If successful
 *                  NOT_OK    If subtable->inter->tag is invalid
 *
 ******************************************************************************/
STATUS EitInterDataUnLock(SUB_TABLE *subtable)
{
    STATUS status = NOT_OK;

    if ((subtable != NULL) &&
        (((SUB_TABLE_EIT_SC*)subtable)->inter != NULL) &&
        (((SUB_TABLE_EIT_SC*)subtable)->inter->tag != NULL))
    {
        status = CMIMemoryUnlock(((SUB_TABLE_EIT_SC*)subtable)->inter->tag);
    }
    return (status);
}

#if defined(CDB_USED ) || defined(EITSC_FAST_LOAD)
ULONG GetCMMMemUsage()
{
   return f_EIT_memory_usage;
}
#endif

