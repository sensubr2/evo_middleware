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
*  Task/Module Name    : Huffman Compression Task
*  File Name           : hufftask.c
*  Author              : Lee Edwards
*  Creation Date       : 28/04/2003
*
*  Description         : Task to compress EIT event name / synopsis data
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "coretask.h"
#include "cmi_cmm.h"
#include "hufevent.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "huffman.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "enqutils.h"
#include "sienq.h"
#include "si_nq.h"
#include "rtc.h"
#include "coredbg.h"
#include "crcommon.h"

/*Intramodule includes*/
#include "eitevent.h"

#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#include "eitscfl.h"
#endif

OS_EVENT *HUFF_EV_QUEUE;

static void ActionCompressSubtable(HUFF_PL_COMPRESS_SUBTABLE *payload);
static STATUS CompressSubtable(DB_ACCESS_CONTROL *access);
static void CompNames(MEMORY_TAG data_tag, SERVICE_REF *service_ref, USHORT start_date);
static void CompSynopsis(MEMORY_TAG data_tag);
static STATUS AllocCpyData(MEMORY_TAG tag_in, MEMORY_TAG *new_tag);
static STATUS AllocCpySynData(EIT_NORM_DATA_HEADER *data_header, MEMORY_TAG *tag_out, UBYTE synopsis_day);

extern STATUS CMIMemoryShrink(MEMORY_TAG *tag_in, USHORT shrink_amount);

#ifdef CORE_EIT_DBG
static ULONG bytes_saved;
#endif

#ifdef HUFF_MAN_NO_QUEUE
extern OS_EVENT* huff_sync_sem;
static int huff_man_process_index  = 0;
HUFF_PL_COMPRESS_SUBTABLE huff_man_subtable[MAX_NUM_SERVICES] = { { {0}, 0 } };
int huff_man_subtable_index = 0;
#endif
/*******************************************************************************
 *
 *  Function Name : HuffmanCompTask
 *  Description   : Handles one event that compresses an EIT SC subtable's
 *                  events name / synopsis data
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
#ifdef HUFF_MAN_NO_QUEUE

void HuffmanCompTask(void *pdata)
{

    UBYTE err;

    OSSemPend(task_sync_sem, 0, &err);

    OSSemPost(task_sync_sem);

    while (1)
    {
       OSSemPend(huff_sync_sem,0,&err);
        if (huff_man_process_index < MAX_NUM_SERVICES )
        {
             if (huff_man_subtable[huff_man_process_index].service_ref.service_id != 0)
             {
                ActionCompressSubtable(&huff_man_subtable[huff_man_process_index]);
                huff_man_subtable[huff_man_process_index].service_ref.service_id = 0; /*to indicate compressed*/
                huff_man_process_index++;
             }
        }
        else
        {
            huff_man_process_index = 0;
        }
    }
}
#else
void HuffmanCompTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;

    OSSemPend(task_sync_sem, 0, &err);

    OSSemPost(task_sync_sem);

    while (1)
    {
        msg = OSQPend(HUFF_EV_QUEUE, 0, &err);

        if (msg != NULL)
        {
            switch (msg->msg_ev)
            {
                case HUFF_EV_COMPRESS_SUBTABLE:
                    ActionCompressSubtable(msg->msg_pl);
                    break;

                default:
                    break;
            }
        }
        OSFreeMsgBuffer(msg);
    }
}
#endif
/****************************************************************************
 *
 *  Function Name : ActionCompressSubtable
 *  Description   :
 *
 *   IF huffman is ready to compress
 *      compress subtable specified in payload
 *   ELSE
 *   IF huffman is now ready to build stats and compress then
 *      locate all EIT schedule subtables and compress name / synopsis data
 *      Will only compress subtables that have a valid data tag are non-NVOD
 *      and have not been compressed already
 *      This loop should only happen once after huffman has collected enough
 *      stats.
 *      All other subtables are then scheduled for compression as they complete
 *      Should only be a few subables that need compressing, i.e. the ones we
 *      collected stats on
 *   ELSE
 *      do nothing - waiting for Huffman stats to be collected
 *
 *  Parameters    : HUFF_PL_COMPRESS_SUBTABLE *payload - spec's subtable thats
 *                  ready to compress
 *
 *  Modifies      :
 *  Returns       :
 *
 ******************************************************************************/
static void ActionCompressSubtable(HUFF_PL_COMPRESS_SUBTABLE *payload)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status;

#ifdef CORE_EIT_DBG
    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCompressSubtable", "EVT S:%u\tD:%u", payload->service_ref.service_id, payload->start_date));
    bytes_saved = 0;
#endif

    if (GetHuffmanState() == HUFF_READY)
    {
        /* compress subtable specified in payload */
        tid_extensions.table_id_extension_1 = payload->service_ref.service_id;
        tid_extensions.table_id_extension_2 = payload->service_ref.transport_stream_id;
        tid_extensions.table_id_extension_3 = payload->service_ref.original_network_id;
        tid_extensions.sub_table_id_mask = EXTENSIONS_123;

        status = OpenTable(&access, EIT_SCHED, 0, XCONNECTION_INVALID);
        if (status == OK)
        {
            status = LocateEitSchedSubTable(&access, &tid_extensions, payload->start_date, NORM_EITSC_DATA);
            if (status == DB_SUB_TABLE_AVAILABLE)
            {
                CompressSubtable(&access);
            }
            CloseTable(&access);
            #ifdef CORE_EIT_DBG
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCompressSubtable", "Saved %d bytes", bytes_saved));
            #endif
        }
    }
    else /* build huffman tree and compress existing subtables if Huffman has collected all stats */
    {
     EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCompressSubtable", "Start List"));
        if (GetHuffmanState() == HUFF_BUILD_TREE)
        {
            /* build the huffman tree and set state to HUFF_READY */
            BuildHuffman();

            /* locate first EIT subtable */
            status = OpenTable(&access, EIT_SCHED, 0, XCONNECTION_INVALID);

            if (status == OK)
            {
                tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                status = LocateFirstEitScSubTable(&access, &tid_extensions);

                while (status == OK)
                {
                    while (status == OK)
                    {
                        if (CompressSubtable(&access) == OK)
                        {
                            /* get next subtable for this day group */
                            tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                            status = LocateNextSubTable(&access, &tid_extensions);
                        }
                        else
                        {
                            /* failed to re-locate subtable so restart at begining of this day group */
                            tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                            status = LocateFirstEitScSubTable(&access, &tid_extensions);
                        }
                    } /* end of day group */

                    /* get first subtable for day group following current subtables day group */
                    status = LocateNextEitScSubTable(&access, &tid_extensions);
                }
                CloseTable(&access);
            }
        }
        #ifdef CORE_EIT_DBG
     EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCompressSubtable", "End List - saved %d bytes", bytes_saved));
        #endif
    }
}

/****************************************************************************
 *
 *  Function Name : CompressSubtable
 *  Description   : Compress EIT subtable name / synopsis data
 *
 *  Parameters    : DB_ACCESS_CONTROL *access - pointer to initialised access
 *                                              structure of EIT subtable to compress
 *
 *  Modifies      :
 *  Returns       : OK if sucessfully attempted compression
 *                : NOT_OK if failed to re-locate subtable after compression - must have been deleted!
 *
 ******************************************************************************/
static STATUS CompressSubtable(DB_ACCESS_CONTROL *access)
{
    TID_EXTENSIONS tid_extensions;
    SERVICE_REF service_ref;
    MEMORY_TAG data_tag, new_tag;
    USHORT start_day;
    STATUS status = OK;

    /* keep service ref of current subtable so we can locate it again after compression */
    GetEitScSubtableServiceRef(access, &service_ref);
    if (GetEitScSubtableDataTag(access, &data_tag, &start_day) == OK)
    {
        if (EitCompressCheck(access) == OK)
        {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CompressSubtable", "S:%u\tD:%u", service_ref.service_id, start_day));
            /* copy data to compress */
            if (AllocCpyData(data_tag, &new_tag) == OK)
            {
                /*
                * set compressed status to EIT_COMPRESS_RUNNING so DBM
                * does not delete synopsis / events during compression
                */
                EitScSetCompRun(access);

                /* Close table during compression */
                CloseTable(access);

                CompSynopsis(new_tag);
                CompNames(new_tag, &service_ref, start_day);

                /* open table again to continue loop */
                OpenTable(access, EIT_SCHED, 0, XCONNECTION_INVALID);

                /* need to re-locate last subtable that we last used */
                tid_extensions.table_id_extension_1 = service_ref.service_id;
                tid_extensions.table_id_extension_2 = service_ref.transport_stream_id;
                tid_extensions.table_id_extension_3 = service_ref.original_network_id;
                tid_extensions.sub_table_id_mask = EXTENSIONS_123;
                if (LocateEitSchedSubTable(access, &tid_extensions, start_day, NORM_EITSC_DATA) != DB_SUB_TABLE_AVAILABLE)
                {
                    /* return NOT_OK if we fail to relocate the subtable we have just compressed */
                    status = NOT_OK;
                }
                else
                {
                    /* set compressed status to EIT_COMPRESSED */
                    EitScSetCompComplete(access);
                }
            }
        }
    }
    return (status);
}


/****************************************************************************
 *
 *  Function Name : CompSynopsis
 *  Description   : Run through EIT Schedule event data and compress the event name strings
 *                  Huffman must have collected enough stats to be able to compress
 *                  Then posts an event to DBM to swap with the uncompressed data
 *
 *  Parameters    : MEMORY_TAG data_tag - memory tag of copied event data block
 *                  SERVICE_REF *service_ref - service reference of subtable to compress
 *                  USHORT start_date - start_date of of subtable to compress
 *
 *  Modifies      :
 *  Returns       :
 *
 ******************************************************************************/
static void CompNames(MEMORY_TAG data_tag, SERVICE_REF *service_ref, USHORT start_date)
{
    EIT_EVT_NORM *current_event;
    EIT_EVT_NORM *events_start;
    EIT_NORM_DATA_HEADER *data_header;
    UBYTE *strings_start;
    UBYTE *comp_buffer;
    USHORT current_offset, new_string_offset, next_event_offset;
    USHORT extended_info_name_offset = 0;
    USHORT strings_size_diff;
    USHORT name_offset;
    USHORT extended_info_length, comp_length ;
    ULONG used_bits;
    MEMORY_TAG comp_tag;
    STATUS status;
    STATUS osq_status = OK;
    DBM_PL_EIT_COMP_DATA new_data_payload;
    DBM_PL_SYNC_RETURN ret_pl;
    ULONG ret_ev;
    UBYTE *name_add;
    USHORT day = 0;

    status = CMIMemoryLock(data_tag, (void**)&data_header);

    if (status == OK)
    {
        status = CMIMemoryRequest(&comp_tag, NO_DISCARD, MAX_DVB_STRING_LENGTH);
        if (status == OK)
        {
            status = CMIMemoryLock(comp_tag, (void**)&comp_buffer);
            if (status == OK)
            {
                status = NOT_OK;
                events_start = (EIT_EVT_NORM*)&(data_header[1]);
                strings_start = (UBYTE*)&(events_start[data_header->events_stored]);
                current_offset = 0;
                new_string_offset = 0;

                while (current_offset < data_header->events_stored)
                {
                    current_event = &(events_start[current_offset]);

                    if (current_event->extended_info != EIT_DATA_INVALID)
                    {
                        /* find next valid name string offset */
                        next_event_offset = current_offset + 1;
                        while (next_event_offset < data_header->events_stored)
                        {
                            if ((events_start[next_event_offset].extended_info) != EIT_DATA_INVALID)
                            {
                                extended_info_name_offset = events_start[next_event_offset].extended_info;
                                break;
                            }
                            next_event_offset++;
                        }

                        /* must have got to end of events and not found any more name strings offsets */
                        if (next_event_offset ==  data_header->events_stored)
                        {
                            /* next_string_offset must be end of data chunk */
                            extended_info_name_offset = data_header->string_space;
                        }

                        extended_info_length = extended_info_name_offset - current_event->extended_info;
                        name_offset = NameOffsetInExInfo(&(strings_start[current_event->extended_info]));

                        comp_length = WhatLengthCompressed(&(strings_start[current_event->extended_info])+ name_offset, extended_info_length - name_offset);
                        comp_length = ((comp_length + (BITS_IN_BYTE-1)) / BITS_IN_BYTE);

                        if (comp_length < (extended_info_length-name_offset))
                        {
                            CopyAndCompress(&(strings_start[current_event->extended_info]) + name_offset,
                                            comp_buffer,
                                            (extended_info_length - name_offset),
                                            MAX_DVB_STRING_LENGTH,
                                            &used_bits);

                            /*
                             * CQ772137
                             * Modified to memmove to avoid memory ovelapping while using memcpy.
                             */
                            /* copy back over uncompressed string. used_bits should be same as comp_length */
                            memmove(&(strings_start[new_string_offset]), &(strings_start[current_event->extended_info]), name_offset);
                            name_add = &(strings_start[new_string_offset]);
                            name_add = name_add+name_offset;
                            memcpy(name_add, comp_buffer, comp_length);
                            current_event->extended_info = (new_string_offset | EIT_STRING_COMPRESSED);
                            new_string_offset = new_string_offset + (comp_length + name_offset);
                        }
                        else
                        {
                            memcpy(comp_buffer, &(strings_start[current_event->extended_info]), extended_info_length);
                            /* copy back over original string */
                            memcpy(&(strings_start[new_string_offset]), comp_buffer, extended_info_length);
                            current_event->extended_info = new_string_offset;
                            new_string_offset += extended_info_length;
                        }
                    }
                    current_offset++;
                }

                /* switch uncompressed / compressed data */
                /* resize the subtable data memory */
                strings_size_diff = data_header->string_space - new_string_offset;
                CMIMemoryShrink(&data_tag, strings_size_diff);
                data_header->string_space = new_string_offset;

#ifdef EIT_DEBUG
                bytes_saved += strings_size_diff;
#endif

                /* update the subtable data tag */
                new_data_payload.new_data = data_tag;
                new_data_payload.service_ref = *service_ref;
                new_data_payload.start_date = start_date;

                /* post event to DBM to set new data tag */
                osq_status = OSQEasyPostSync(&new_data_payload,
                                             sizeof(new_data_payload),
                                             DBM_EV_QUEUE,
                                             HUFF_TASK,
                                             DBM_TASK,
                                             DBM_EV_EIT_COMP_DATA,
                                             &ret_ev, &ret_pl, sizeof(ret_pl));

                if ( ( ( osq_status == OK ) &&
                       ( ret_pl.status == OK ) ) ||
                     ( osq_status == OS_TIMEOUT ) )
                {
                    /* Here timeout will occur when we have already posted the event to
                     * DBMAN and we are waiting for the sync response. This means that
                     * DBMAN queue already has the tag n will be processed later. Hence
                     * we should not release the tag. So assume status is OK. */
                    status = OK;
                }
            }

            CMIMemoryRelease(&comp_tag);
        }

        /*
         * CQ772137
         * In case of event posting failure for name tag, free the event
         * synopsis tag for 4 days, since no events are posted for synopsis tag.
         */
        if (status != OK)
        {
            for (day = 0; day < 4; day++)
            {
                if (data_header->day_synopsis[day] != NULL)
                {
                    CMIMemoryRelease(&data_header->day_synopsis[day]);
                    data_header->day_synopsis[day] = NULL;
                }
            }
        }
        CMIMemoryUnlock(data_tag);
    }

    /* release new compressed data if we failed to  use it */
    if (status != OK)
    {
        CMIMemoryRelease(&data_tag);
    }
}

/****************************************************************************
 *
 *  Function Name : CompSynopsis
 *  Description   : Run through EIT Schedule event data and compress the event synopsis strings
 *                  Huffman must have collected enough stats to be able to compress
 *                  First locates and copies data to compress, compresses it
 *                  and then posts an event to DBM to swap with the uncompressed data
 *
 *  Parameters    : MEMORY_TAG data_tag - memory tag of copied event data block
 *                  USHORT start_date - start_date of of subtable to compress
 *                  MEMORY_TAG *synopsis_day - pointer to array of 4 synopsis memory tags
 *
 *  Modifies      :
 *  Returns       :
 *
 ******************************************************************************/
static void CompSynopsis(MEMORY_TAG data_tag)
{
    EIT_EVT_NORM *current_event;
    EIT_EVT_NORM *events_start;
    UBYTE *strings_start;
    EIT_NORM_DATA_HEADER *data_header;
    UBYTE *synopsis_header;
    USHORT event_offset, next_offset, new_string_offset;
    USHORT next_synopsis_offset = 0;
    USHORT strings_size_diff;
    USHORT synopsis_length, comp_length;
    ULONG used_bits;
    MEMORY_TAG comp_tag;
    UBYTE next_valid_day_offset, day;
    USHORT next_day_event_offset;
    STATUS status;
    UBYTE *comp_buffer;
    UBYTE *extended_info = NULL;
    USHORT extended_info_length = 0;
    USHORT actual_synop_offset;


    status = CMIMemoryLock(data_tag, (void**)&data_header);
    if (status == OK)
    {
        /* run through for each day */
        for (day = 0 ; day < 4 ; day++)
        {
            status = NOT_OK;
            if (data_header->day_synopsis[day] != NULL)
            {
                status = CMIMemoryLock(data_header->day_synopsis[day], (void**)&synopsis_header);
            }

            if (status == OK)
            {
                /* get next valid day event offset */
                next_valid_day_offset = day;
                next_day_event_offset = EIT_DATA_INVALID;

                while (next_valid_day_offset < 3)
                {
                    next_valid_day_offset++;
                    if (data_header->day_first_event[next_valid_day_offset] != EIT_DATA_INVALID)
                    {
                        next_day_event_offset = data_header->day_first_event[next_valid_day_offset];
                        break;
                    }
                }

                /* get memory to compress the strings into */
                status = CMIMemoryRequest(&comp_tag, NO_DISCARD, MAX_DVB_EXTENDED_EVENT_INFO_LENGTH);
                if (status == OK)
                {
                    status = CMIMemoryLock(comp_tag, (void**)&comp_buffer);
                    if (status == OK)
                    {
                        status = NOT_OK;
                        events_start = (EIT_EVT_NORM*)&(data_header[1]);
                        strings_start = (UBYTE*)(&(events_start[data_header->events_stored]));
                        event_offset = data_header->day_first_event[day];
                        new_string_offset = EIT_SYNOPSIS_HEADER_SIZE;

                        while ((event_offset < next_day_event_offset) &&
                                    (event_offset < data_header->events_stored))
                        {
                            current_event = &(events_start[event_offset]);

                            if (current_event->synopsis != EIT_DATA_INVALID)
                            {
                                actual_synop_offset = current_event->synopsis;
                                /* find next valid synopsis string offset */
                                next_offset = event_offset + 1;
                                while ((next_offset < next_day_event_offset) &&
                                           (next_offset < data_header->events_stored))
                                {
                                    if ((events_start[next_offset].synopsis) != EIT_DATA_INVALID)
                                    {
                                        next_synopsis_offset = events_start[next_offset].synopsis;
                                        break;
                                    }
                                    next_offset++;
                                }
                                /* if we have reached the end of the days events */
                                if ((next_offset == next_day_event_offset) ||
                                    (next_offset == data_header->events_stored))
                                {
                                    next_synopsis_offset = ((EIT_SYNOPSIS_HEADER*)synopsis_header)->chunk_size;
                                }

                                synopsis_length = next_synopsis_offset - current_event->synopsis;

                                if(current_event->extended_info != EIT_DATA_INVALID)
                                {
                                    /* Read the extended event info length stored along with name tag */
                                    if (ExtendedOffsetInExInfo(&(strings_start[current_event->extended_info]),
                                                           &extended_info) == OK)
                                    {
                                        extended_info_length = GET_16BITS(extended_info);
                                        synopsis_length -= extended_info_length;
                                    }
                                }

                                if ( synopsis_length > 0 )
                                {
                                    comp_length = WhatLengthCompressed(&synopsis_header[current_event->synopsis],
                                                                       synopsis_length);
                                    comp_length = ((comp_length + (BITS_IN_BYTE-1)) / BITS_IN_BYTE);

                                    /* to compress & store Synopsis */
                                    if (comp_length < synopsis_length)
                                    {
                                        CopyAndCompress(&(synopsis_header[current_event->synopsis]),
                                                        comp_buffer,
                                                        synopsis_length,
                                                        MAX_DVB_EXTENDED_EVENT_INFO_LENGTH,
                                                        &used_bits);

                                        /* copy back over uncompressed string. used_bits should be same as comp_length */
                                        memcpy(&(synopsis_header[new_string_offset]), comp_buffer, comp_length);
                                        current_event->synopsis = (new_string_offset | EIT_STRING_COMPRESSED);
                                        new_string_offset += comp_length;
                                    }
                                    else
                                    {
                                        memcpy(comp_buffer, &(synopsis_header[current_event->synopsis]), synopsis_length);
                                        /* copy back over original string */
                                        memcpy(&(synopsis_header[new_string_offset]), comp_buffer, synopsis_length);
                                        current_event->synopsis = new_string_offset;
                                        new_string_offset += synopsis_length;
                                    }
                                }

                                /* Synopsis is stored. Store Extended Info after synopsis, if present. */
                                if (extended_info_length > 0)
                                {
                                    if ( synopsis_length == 0)
                                    {
                                        current_event->synopsis = new_string_offset;
                                    }

                                    comp_length = WhatLengthCompressed(&(synopsis_header[actual_synop_offset + synopsis_length]),
                                                                       extended_info_length);
                                    comp_length = ((comp_length + (BITS_IN_BYTE-1)) / BITS_IN_BYTE);

                                    if ( comp_length < extended_info_length )
                                    {
                                       CopyAndCompress(&(synopsis_header[actual_synop_offset + synopsis_length]),
                                                       comp_buffer,
                                                       extended_info_length,
                                                       MAX_DVB_EXTENDED_EVENT_INFO_LENGTH,
                                                       &used_bits);
                                       memcpy(&(synopsis_header[new_string_offset]),comp_buffer, comp_length);
                                       *extended_info = (UBYTE)(((comp_length | EIT_STRING_COMPRESSED) & 0xFF00) >> 8);
                                       *(extended_info + 1) = ((UBYTE)comp_length);
                                       EXT_INFO_STORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CompSynopsis", "Extended Info compressed: Event:%d; offset:%d, comp_len:%d",
                                                           current_event->event_id,
                                                           new_string_offset,
                                                           comp_length));
                                       new_string_offset += comp_length;
                                    }
                                    else
                                    {
                                       memcpy(comp_buffer,
                                              &(synopsis_header[actual_synop_offset + synopsis_length]),
                                              extended_info_length);
                                       /* copy back over original string */
                                       memcpy(&(synopsis_header[new_string_offset]), comp_buffer, extended_info_length);
                                       EXT_INFO_STORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CompSynopsis", "Extended Info uncompressed: Event:%d; offset:%d, len:%d",
                                                           current_event->event_id,
                                                           new_string_offset,
                                                           extended_info_length));
                                       new_string_offset += extended_info_length;
                                    }
                                }   /* Extended Info is stored if present */
                            }

                            event_offset++;
                            extended_info_length = 0;
                        }

                        /* switch uncompressed / compressed data */
                        /* resize the subtable data memory */
                        strings_size_diff = ((EIT_SYNOPSIS_HEADER*)synopsis_header)->chunk_size - new_string_offset;
                        CMIMemoryShrink(&data_header->day_synopsis[day], strings_size_diff);
                        ((EIT_SYNOPSIS_HEADER*)synopsis_header)->chunk_size = new_string_offset;

#ifdef EIT_DEBUG
                        bytes_saved += strings_size_diff;
#endif
                        /*
                         * CQ772137
                         * Avoid Posting event for synopsis tag, it's internally
                         * handled in posting event for name tag. Instead set
                         * status OK always.
                         */
                            status = OK;
                        }

                    CMIMemoryRelease(&comp_tag);
                }

                CMIMemoryUnlock(data_header->day_synopsis[day]);
            }

            if ( ( status != OK ) &&
                 ( data_header->day_synopsis[day] != NULL ) )
            {
                CMIMemoryRelease(&data_header->day_synopsis[day]);
                data_header->day_synopsis[day] = NULL;
            }
        }/* end synopsis 4 day loop */

        /* unlock data tag */
        CMIMemoryUnlock(data_tag);
    }
}

/****************************************************************************
 *
 *  Function Name : AllocCpyData
 *  Description   : Copies EIT normal event data from a memory block
 *                  to a new block and returns the new tag.
 *                  Also makes a copy of synopsis data and assigns the new
 *                  tags to the new data header
 *
 *  Parameters    : MEMORY_TAG tag_in - data tag of block to copy
 *            Out : MEMORY_TAG *new_tag - pointer to tag of copied block
 *            Out : MEMORY_TAG *synopsis_day - pointer to array of 4 synopsis memory tags
 *
 *  Modifies      : *new_tag
 *  Returns       : OK if successful else non-zero
 *
 ******************************************************************************/
static STATUS AllocCpyData(MEMORY_TAG tag_in, MEMORY_TAG *new_tag)
{
    EIT_NORM_DATA_HEADER *data_header, *new_header;
    STATUS status;
    UBYTE day;
    ULONG mem_size = 0;         /* CQ1471087 */

    status = CMIMemoryLock(tag_in, (void**)&data_header);
    if (status == OK)
    {
        mem_size = EIT_NORM_DATA_HEADER_SIZE + (data_header->events_stored * EIT_EVT_NORM_SIZE)
                   + data_header->string_space;

        status = CMIMemoryRequest(new_tag, NO_DISCARD, mem_size);
        if (status == OK)
        {
            status = CMIMemoryLock(*new_tag, (void**)&new_header);
            if (status == OK)
            {
                /* copy data to new CMM memory thats owned by the Huffman task */
                memcpy(new_header, data_header, mem_size);

                /* copy synopsis data */
                for (day = 0 ; day < 4 ; day++)
                {
                    new_header->day_synopsis[day] = NULL;
                    AllocCpySynData(data_header, &new_header->day_synopsis[day], day);
                }
                CMIMemoryUnlock(*new_tag);
            }
            else
            {
                CMIMemoryRelease(new_tag);
            }
        }
        CMIMemoryUnlock(tag_in);
    }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : AllocCpySynData
 *  Description   : Copies EIT synopsis data from a memory block
 *                  to a new block and returns the new tag
 *
 *  Parameters    : EIT_NORM_DATA_HEADER *data_header - pointer to locked data block header
 *                  UBYTE synopsis_day - synopsis day to copy, 0 - 3
 *            Out : MEMORY_TAG *tag_out -  pointer to memory tag of newly copy data
 *  Modifies      : *tag_out
 *  Returns       : OK if successful else non-zero
 *
 ******************************************************************************/
static STATUS AllocCpySynData(EIT_NORM_DATA_HEADER *data_header, MEMORY_TAG *tag_out, UBYTE synopsis_day)
{
    STATUS status;
    EIT_SYNOPSIS_HEADER *synopsis_header;
    UBYTE *ptr_new;

    if (data_header->day_synopsis[synopsis_day] != NULL)
    {
        status = CMIMemoryLock(data_header->day_synopsis[synopsis_day], (void**)&synopsis_header);
        if (status == OK)
        {
            status = CMIMemoryRequest(tag_out, NO_DISCARD, synopsis_header->chunk_size);
            if (status == OK)
            {
                status = CMIMemoryLock(*tag_out, (void**)&ptr_new);
                if (status == OK)
                {
                    /* copy data to new CMM memory thats owned by the Huffman task */
                    memcpy(ptr_new, synopsis_header, synopsis_header->chunk_size);
                    CMIMemoryUnlock(*tag_out);
                }
                else
                {
                    CMIMemoryRelease(tag_out);
                    *tag_out = NULL;
                }
            }
            CMIMemoryUnlock(data_header->day_synopsis[synopsis_day]);
        }
    }
    else
    {
        status = NOT_OK;
    }
    return (status);
}

