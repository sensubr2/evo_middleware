/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  EIT EVENT
*  File Name           :  eitevent.h
*  Author              :  Ian Parsons
*  Originated          :  22/02/98 13:37:05
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   vinitak  $$Date:   Nov 21 2006 18:52:54  $
*
***************************************************************************** */

#ifndef EIT_EVENT_INCLUDED
#define EIT_EVENT_INCLUDED

/*CQ789831
While event info is parsed, duration was rounded to 30min because of this event is not played backed
completely when compared with brodcasted event. This Change is required to avoid rounding duration*/
#ifdef NO_DURATION_ROUNDING
#define DIS_RATING_MASK                     (0x000000FF)
#define DIS_DURATION_OFFSET                 (1)
#define DIS_DURATION_MASK                   (0xFFFFFF00)
#define DIS_DURATION_SHIFT                  (8)
#else
#define DIS_RATING_MASK                     (0x000F)
#define DIS_DURATION_OFFSET                 (30)
#define DIS_DURATION_MASK                   (0xFFF0)
#define DIS_DURATION_SHIFT                  (4)

#endif


#define DIS_START_TIME_OFFSET             (2)

#define DIS_DAY_SEC_OFFSET                (43200UL)      /*  (24 * 60 * 60 / 2) */
#define DIS_DAY_SEC                       (86400UL)     /*  (24 * 60 * 60 ) */

#define ID_TYPE_MASK                     (0x07)
#define ID_TYPE_SHIFT             (5)
#define ID_LENGTH_MASK                 (0x03)
#define ID_LENGTH_SHIFT                (3)

#define DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER (0xE0)

/*The item descriptor is a UBYTE and can have max length of 256*/
#ifdef DVB_ITEM_DESC_SUPPORT
#define MAX_ITEM_DESC_LENGTH    (256)
#define CALCULATE_BYTES_TO_COPY(item1_len, item2_len, max_copy_size)(((item1_len + item2_len) > max_copy_size) ? ((UBYTE)(max_copy_size - item1_len)): item2_len)
#endif

/* if subtable 7 means, we are supporting EIT collection up to 7 * 4 days = 28 days. */
#ifdef ENABLE_EMD_SUPPORT
#define MAX_NO_OF_SUBTABLE_SUPPORT 0x07
#endif /* ENABLE_EMD_SUPPORT */

typedef struct
{
    ULONG requested_time;
    USHORT day;
    UBYTE present_following;
}DIS_SEARCH_TIMES;

STATUS ProcessSchEventPresent (
                EIT_NORM_DATA_HEADER *norm_data_header,
                UBYTE max_size,
                GENRE_SCH_GRID_EVENT *grid_event,
                DIS_SEARCH_TIMES *search );

STATUS ProcessSchEventFollowing (
                EIT_NORM_DATA_HEADER *norm_data_header,
                UBYTE max_size,
                GENRE_SCH_GRID_EVENT *grid_event,
                DIS_SEARCH_TIMES *search,
                BOOLEAN first_event );

STATUS GetLastEventOfSubtable(TID_EXTENSIONS* tid_extensions,
                              GENRE_SCH_GRID_EVENT *last_event_of_subtable,
                              UBYTE max_size, USHORT mjd_start_day);

BOOLEAN CheckIfEventInRequiredTime(GENRE_SCH_GRID_EVENT *grid_event,
    NDS_TIME *event_time_date);

STATUS GetSynopsis(EIT_NORM_DATA_HEADER *norm_data_header, USHORT day_offset, USHORT event_id, UBYTE *max_size, UBYTE *event_description);
STATUS GetDVBExtendedInfo(EIT_NORM_DATA_HEADER *norm_data_header, USHORT day_offset, USHORT event_id,USHORT *max_size, UBYTE *event_description);
STATUS GetInterDVBExtendedInfo(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, USHORT day_offset, USHORT event_id, USHORT *max_size, UBYTE *event_description);
STATUS GetExtendedEventInfo(EIT_NORM_DATA_HEADER *norm_data_header, EXTENDED_EVENT_INFO *event_info, USHORT event_id);
STATUS GetInterExtendedEventInfo(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                            EXTENDED_EVENT_INFO *event_info,
                            USHORT event_id);
STATUS GetInterSynopsis(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, USHORT day_offset, USHORT event_id, UBYTE *max_size, UBYTE *event_description);
STATUS ProcessSchInterEventPresent(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event, DIS_SEARCH_TIMES *search);

STATUS ProcessSchInterEventFollowing (
                EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                UBYTE max_size,
                GENRE_SCH_GRID_EVENT *grid_event,
                DIS_SEARCH_TIMES *search,
                BOOLEAN first_event );

STATUS GetNormSeriesIdentifierByEventId(EIT_NORM_DATA_HEADER *norm_data_header, CRID_INFO *crid_info, USHORT event_id);
STATUS GetInterSeriesIdentifierByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, CRID_INFO *crid_info, USHORT event_id);

STATUS GetNormFirstEventInfo(EIT_NORM_DATA_HEADER *norm_data_header, ULONG event_start_time,
                                                         CR_EVENT_DATA *event_data, USHORT start_date);
STATUS GetInterFirstEventInfo(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, ULONG event_start_time,
                                                       CR_EVENT_DATA *event_data, USHORT start_date);
STATUS GetNormNextEventInfo(EIT_NORM_DATA_HEADER *norm_data_header,
                                    CR_EVENT_DATA *event_data, USHORT start_date);
STATUS GetInterNextEventInfo(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                CR_EVENT_DATA *event_data, USHORT start_date);

STATUS CheckAndGetInbandEventByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
                         GENRE_SCH_GRID_EVENT *event_info,
                         USHORT event_id,BOOLEAN *last_event_flag);

STATUS CheckAndGetInbandInterEventByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                              GENRE_SCH_GRID_EVENT *event_info,
                              USHORT event_id,BOOLEAN *last_event_flag);

STATUS CheckAndGetInbandEventExInfoByEvId(EIT_NORM_DATA_HEADER *norm_data_header,
                         GRID_EVENT_INFO *event_info,
                         USHORT event_id,BOOLEAN *last_event_flag, USHORT info_req_flag);

STATUS CheckAndGetInbandInterEventExInfoByEvId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                              GRID_EVENT_INFO *event_info,
                              USHORT event_id,BOOLEAN *last_event_flag, USHORT info_req_flag);

void SeriesInfo(UBYTE *extended_info, CRID_INFO *crid_info);

#ifdef ENABLE_EITDB_SUPPORT
STATUS EITDBGetNormEventStartTimeByEventId(EIT_NORM_DATA_HEADER *norm_data_header,USHORT event_id,NDS_TIME *event_start_time);

STATUS EITDBGetInterEventStartTimeByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,USHORT event_id,NDS_TIME *event_start_time);

STATUS EITDBFetchNormEventIdByOffset(EIT_NORM_DATA_HEADER *norm_data_header,USHORT event_offset_idx,USHORT *event_id);

STATUS EITDBProcessSchEventPresent(EIT_NORM_DATA_HEADER *norm_data_header,
                    NDS_TIME *start_time,ULONG *event_duration,USHORT *event_id,USHORT *event_offset,DIS_SEARCH_TIMES *search);

STATUS EITDBProcessSchEventFollowing(EIT_NORM_DATA_HEADER *norm_data_header,
                    NDS_TIME *start_time,ULONG *event_duration,USHORT *event_id,USHORT *event_offset,DIS_SEARCH_TIMES *search,BOOLEAN first_event);

STATUS EITDBFetchInterEventIdByOffset(EIT_INTERMEDIATE_DATA_HEADER *inter_header,USHORT event_offset_idx,USHORT *event_id);

STATUS EITDBProcessSchInterEventPresent(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                    NDS_TIME *start_time,ULONG *event_duration,USHORT *event_id,USHORT *event_offset,DIS_SEARCH_TIMES *search);

STATUS EITDBProcessSchInterEventFollowing(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,NDS_TIME *start_time,
                        ULONG *event_duration,USHORT *event_id,USHORT *event_offset,DIS_SEARCH_TIMES *search,BOOLEAN first_event);
#endif

STATUS GetEventByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
                         GENRE_SCH_GRID_EVENT *event_info,
                         USHORT event_id,
                         UBYTE max_size);


STATUS GetInterEventByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                              GENRE_SCH_GRID_EVENT *event_info,
                              USHORT event_id,
                              UBYTE max_size);

USHORT NameOffsetInExInfo(UBYTE *extended_info);

STATUS GridWindowProcessSchEventPresent(EIT_NORM_DATA_HEADER *norm_data_header,
                                        UBYTE max_size,
                                        UBYTE max_synopsis_len,
                                        GRID_EVENT_INFO *grid_event,
                                        DIS_SEARCH_TIMES *search,
                                        USHORT info_req_flag);

STATUS GridWindowProcessSchEventFollowing(EIT_NORM_DATA_HEADER *norm_data_header,
                                          UBYTE max_size,UBYTE max_synopsis_len,
                                          GRID_EVENT_INFO *grid_event,
                                          DIS_SEARCH_TIMES *search,
                                          BOOLEAN first_event,
                                          USHORT info_req_flag);

STATUS GridWindowProcessSchInterEventPresent(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                             UBYTE max_size,UBYTE max_synopsis_len,
                                             GRID_EVENT_INFO *grid_event,
                                             DIS_SEARCH_TIMES *search,
                                             USHORT info_req_flag);

STATUS GridWindowProcessSchInterEventFollowing(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                               UBYTE max_size,UBYTE max_synopsis_len,
                                               GRID_EVENT_INFO *grid_event,
                                               DIS_SEARCH_TIMES *search,
                                               BOOLEAN first_event,
                                               USHORT info_req_flag);

STATUS RepeatInfo(UBYTE *extended_info, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info);

STATUS RecordReplayAccessInfo(UBYTE *extended_info, UBYTE *access_info, UBYTE num_bytes);

STATUS GetRecordReplayAccessInfo(EIT_NORM_DATA_HEADER *norm_data_header,
                           USHORT offset,
                           UBYTE *access_info,
                           UBYTE num_bytes);

STATUS GetRecordReplayInfo(DVB_EVENT_REF event_ref, UBYTE *record_replay_info);

STATUS GetSeriesInfo(EIT_NORM_DATA_HEADER *norm_data_header,
                           USHORT offset,
                           CRID_INFO *crid_info);

STATUS GetRepeatInfo(EIT_NORM_DATA_HEADER *norm_data_header,
                           USHORT offset, UBYTE *num_repeat_info,
                           EVENT_REPEAT_INFO *event_repeat_info);

STATUS GetEventRepeatInfoByEventId(EIT_NORM_DATA_HEADER *norm_data_header, UBYTE *num_repeat_info,
                         EVENT_REPEAT_INFO *event_repeat_info,
                         USHORT event_id);

STATUS GetEventRecordReplayAccessInfoByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
                         UBYTE *access_info,
                         UBYTE num_bytes,
                         USHORT event_id);

STATUS GetSeriesInfoByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
                         CRID_INFO *crid_info,
                         USHORT event_id);


void GetInterRepeatInfo(UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info,
                              EIT_NORM_INTERMEDIATE *event,
                              EIT_INTERMEDIATE_DATA_HEADER *inter_header);

void GetInterEventRecordReplayAccessInfo(UBYTE *access_info,
                              UBYTE num_bytes,
                              EIT_NORM_INTERMEDIATE *event,
                              EIT_INTERMEDIATE_DATA_HEADER *inter_header);

void GetInterSeriesInfo(CRID_INFO *crid_info,
                              EIT_NORM_INTERMEDIATE *event,
                              EIT_INTERMEDIATE_DATA_HEADER *inter_header);

STATUS GetInterEventRepeatInfoByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, UBYTE *num_repeat_info,
                              EVENT_REPEAT_INFO *event_repeat_info,
                              USHORT event_id);

STATUS GetInterEventRecordReplayAccessInfoByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                              UBYTE *access_info,
                              UBYTE num_bytes,
                              USHORT event_id);

STATUS GetInterSeriesInfoByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                              CRID_INFO *crid_info,
                              USHORT event_id);

#ifdef EPG_INFO_BITS
 STATUS CopyEpgInformationOut(UBYTE *epg_info,UBYTE epg_info_length, USHORT event_offset,
                                EIT_NORM_DATA_HEADER *norm_data_header);
STATUS CopyInterEpgInformationOut(UBYTE *epg_info,UBYTE epg_info_length, USHORT event_offset,
                                EIT_INTERMEDIATE_DATA_HEADER *inter_header);
#endif

#ifdef OPPV_IDENTIFIER
STATUS CopyContentIdentifierOut(CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier, USHORT event_offset,
                            EIT_NORM_DATA_HEADER *norm_data_header);
STATUS CopyInterContentIdentifierOut(CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier, USHORT event_offset,
                            EIT_INTERMEDIATE_DATA_HEADER *inter_header);
#endif

#ifdef DVB_ITEM_DESC_SUPPORT
void ProcessItemDescEitAndCopy(UBYTE *item_desc, UBYTE length, UBYTE *event_extended_description,
                                USHORT *total_extend_length, UBYTE text_desc_num, USHORT max_size);
void ProcessItemDescEitPFAndCopy(UBYTE *item_desc, UBYTE length, UBYTE *event_extended_description,
                                    USHORT *total_extend_length, UBYTE text_desc_num, USHORT max_size);
UBYTE FormatItemDesc(UBYTE *item_desc, UBYTE *format_item_desc, UBYTE total_item_length, UBYTE *lang_prefix_length);
void InsertItemDescEit(UBYTE *format_item_desc, UBYTE item_length, UBYTE *event_extended_description,
                        USHORT *total_extend_length, USHORT max_size);
#endif

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
extern void UpdateSeriesLinkNameByEpisodeNo(IRDETO_SERIAL_LINK irdeto_serial_link_info,
                                            const UBYTE *event_name,
                                            UBYTE event_name_length,
                                            UBYTE *event_name_with_episode_no,
                                            USHORT* serial_link_event_cnt);

extern void ExtractIrdetoSeriesLinkDescriptor(UBYTE *section,
                                              USHORT *bits_processed,
                                              IRDETO_SERIAL_LINK *irdeto_serial_link_info,
                                              USHORT end_of_descriptor);
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */


#endif
