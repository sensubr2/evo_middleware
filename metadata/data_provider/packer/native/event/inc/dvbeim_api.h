/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : EMD
*  Task/Module Name     : event_query_log
*  File Name            : dvbeim.h
*  Author               : Sharda B
*  Originated           : 13-Dec-2013
*
*  Description          : Event im header file
*
******************************************************************************/
#ifndef _DVB_EIM_H_
#define _DVB_EIM_H_

typedef enum _input_group_info_by_crid_type_
{
    INPUT_GROUP_INFO_BY_CRID_TYPE_UNDEF = 0,
    INPUT_GROUP_INFO_BY_CRID_TYPE_CRID_INFO,
    INPUT_GROUP_INFO_BY_CRID_TYPE_PUSH_INFO,
    INPUT_GROUP_INFO_BY_CRID_TYPE_MAX
} INPUT_GROUP_INFO_BY_CRID_TYPE;

typedef struct _input_group_info_by_crid_
{
    INPUT_GROUP_INFO_BY_CRID_TYPE   type;
    ULONG   *group_ids;
    ULONG   start_time;
    ULONG   end_time;
    USHORT  start_index;
    USHORT  num_of_events;
    USHORT  num_of_group_ids;
} INPUT_GROUP_INFO_BY_CRID;

STATUS DvbEimGetEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size);
STATUS DvbEimGetExtEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size);
STATUS DVBEIM_GetEventAllInfoFromDB(DVB_EVENT_REF *event_ref, GRID_EVENT_ALL_INFO *event_info);
STATUS DVBEIM_GetSeriesInfoFromDB(DVB_EVENT_REF event_ref, CRID_INFO *crid_info);
STATUS DVBEIM_GetSeriesExtendedInfoFromDB(GROUP_INFO *group_info);
STATUS DVBEIM_GetRecordReplayInfo(LOCATOR *evt_locator, UBYTE *record_replay_info);
STATUS DVBEIM_GetGridEventInfoFromDB(DVB_EVENT_REF *event_ref,GENRE_SCH_GRID_EVENT *    evt_grid_item);
extern void CopyStringFromSourceToDestBuffer(const UBYTE *source_string,
                                      UBYTE *destination_buffer,
                                      USHORT source_len,
                                      USHORT *dest_len);
extern STATUS getDVBExtendedEitPFInfo(
                    _in_        LOCATOR *               evt_loc,
                    _in_out_    EXTENDED_EVENT_INFO *   evt_ext_info);
STATUS DVBEIM_GetGridEventInfoFromDB(
            DVB_EVENT_REF *event_ref,
            GENRE_SCH_GRID_EVENT *    evt_grid_item);

STATUS ENGAPIDvbEimGetSeriesEventInfo(
            _in_    SERVICE_REF *   serv_ref,
            _in_    UBYTE           present_following,
             _in_   ULONG           curr_time,
            _out_   CR_EVENT_DATA*  cr_event_data);

/* To get Group information By giving the group ids/a push id */
STATUS DBE_API_GetGroupInformation(
            _in_    INPUT_GROUP_INFO_BY_CRID *info_by_crid,
            _out_   CR_EVENT_DATA_OUTPUT *output);

#endif /* _DVB_EIM_H_ */

