/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "eitsc_nqMock.h"

extern "C" {

STATUS OpenTable(DB_ACCESS_CONTROL *access_ctrl, TABLE_TYPE table,
        USHORT timeout, XCONNECTION xconnection)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .OpenTable(access_ctrl, table, timeout, xconnection);
}

STATUS CloseTable(DB_ACCESS_CONTROL *access_ctrl)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CloseTable(access_ctrl);
}

STATUS LocateFirstEitScSubTable(DB_ACCESS_CONTROL *access_ctrl,
        TID_EXTENSIONS *tid_extensions)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .LocateFirstEitScSubTable(access_ctrl, tid_extensions);
}

STATUS LocateNextEitScSubTable(DB_ACCESS_CONTROL *access_ctrl,
        TID_EXTENSIONS *tid_extensions)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .LocateNextEitScSubTable(access_ctrl, tid_extensions);
}

STATUS LocateEitSchedSubTable(DB_ACCESS_CONTROL *access_ctrl,
        TID_EXTENSIONS *tid_extensions, USHORT date,
        EITSC_DATA_FORM data_form)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .LocateEitSchedSubTable(access_ctrl, tid_extensions,
                date, data_form);
}

STATUS LockEitSubtableData(DB_ACCESS_CONTROL *access_ctrl,
        void **norm_data_header, USHORT *start_date)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .LockEitSubtableData(access_ctrl, norm_data_header, start_date);
}

void UnlockEitSubtableData(DB_ACCESS_CONTROL *access_ctrl)
{
    GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .UnlockEitSubtableData(access_ctrl);
}

STATUS LockEitSubtableInterData(DB_ACCESS_CONTROL *access_ctrl,
        void **norm_inter_header, USHORT *start_date)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .LockEitSubtableInterData(access_ctrl, norm_inter_header,
                start_date);
}

void UnlockEitSubtableInterData(DB_ACCESS_CONTROL *access_ctrl)
{
    GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .UnlockEitSubtableInterData(access_ctrl);
}

/*
 * Note: GetEventByEventId, GetInterEventByEventId and the related functions
 * below use void* for the opaque EIT data-header pointers to avoid pulling
 * in the eitsc.h header chain.  The linker matches these by symbol name and
 * the actual caller (eitsc_nq.c) uses the correctly-typed structs.
 */
STATUS GetEventByEventId(void *norm_data_header,
        GENRE_SCH_GRID_EVENT *event_info, USHORT event_id,
        UBYTE max_size)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetEventByEventId(norm_data_header, event_info,
                event_id, max_size);
}

STATUS GetInterEventByEventId(void *inter_data_header,
        GENRE_SCH_GRID_EVENT *event_info, USHORT event_id,
        UBYTE max_size)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetInterEventByEventId(inter_data_header, event_info,
                event_id, max_size);
}

STATUS GetSynopsis(void *norm_data_header, USHORT day_offset,
        USHORT event_id, UBYTE *max_size, UBYTE *event_description)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetSynopsis(norm_data_header, day_offset, event_id,
                max_size, event_description);
}

STATUS GetInterSynopsis(void *inter_data_header, USHORT day_offset,
        USHORT event_id, UBYTE *max_size, UBYTE *event_description)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetInterSynopsis(inter_data_header, day_offset, event_id,
                max_size, event_description);
}

STATUS GetDVBExtendedInfo(void *norm_data_header, USHORT day_offset,
        USHORT event_id, USHORT *max_size, UBYTE *event_description)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetDVBExtendedInfo(norm_data_header, day_offset, event_id,
                max_size, event_description);
}

STATUS GetInterDVBExtendedInfo(void *inter_data_header,
        USHORT day_offset, USHORT event_id,
        USHORT *max_size, UBYTE *event_description)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetInterDVBExtendedInfo(inter_data_header, day_offset,
                event_id, max_size, event_description);
}

STATUS GetExtendedEventInfo(void *norm_data_header,
        EXTENDED_EVENT_INFO *event_info, USHORT event_id)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetExtendedEventInfo(norm_data_header, event_info, event_id);
}

STATUS GetInterExtendedEventInfo(void *inter_data_header,
        EXTENDED_EVENT_INFO *event_info, USHORT event_id)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetInterExtendedEventInfo(inter_data_header, event_info,
                event_id);
}

STATUS SetJITWindow(ULONG jit_search_window)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .SetJITWindow(jit_search_window);
}

STATUS SetQuickSearchInterval(ULONG search_interval)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .SetQuickSearchInterval(search_interval);
}

/* ---------------------------------------------------------------------------
 * Simple utility implementations – pure arithmetic helpers.
 * --------------------------------------------------------------------------*/
void GetUshortFromTwoUbytes(UBYTE in_byte1, UBYTE byte2,
        USHORT *result)
{
    *result = (USHORT)(((USHORT)in_byte1 << 8U) | (USHORT)byte2);
}

void GetUlongFromFourUbytes(UBYTE in_byte1, UBYTE in_byte2,
        UBYTE in_byte3, UBYTE in_byte4, ULONG *result)
{
    *result = ((ULONG)in_byte1 << 24U) | ((ULONG)in_byte2 << 16U)
            | ((ULONG)in_byte3 << 8U) | (ULONG)in_byte4;
}

USHORT NameOffsetInExInfo(UBYTE *extended_info)
{
    (void)extended_info;
    return 0U;
}

/* ---------------------------------------------------------------------------
 * Stubs required when DVBSI_SchEventServiceGroup / GetInBandEvent sections
 * become live (e.g. when tests call DVBSI_SchEventServiceGroup directly).
 * These functions live in other source files not compiled in this test
 * target.  All pointer parameters that would be opaque struct types are
 * declared as void* – calling convention is identical on all supported
 * platforms.
 * --------------------------------------------------------------------------*/

/* ProcessSchEventPresent / ProcessSchEventFollowing are defined in
 * eitsc_event.c (or similar).  Stub returns NOT_OK so that GetInBandEvent
 * falls through to the inter-data path or exits without side-effects. */
STATUS ProcessSchEventPresent(void *norm_data_header, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event, void *search)
{
    (void)norm_data_header;
    (void)max_size;
    (void)grid_event;
    (void)search;
    return NOT_OK;
}

STATUS ProcessSchEventFollowing(void *norm_data_header, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event, void *search,
        BOOLEAN first_event)
{
    (void)norm_data_header;
    (void)max_size;
    (void)grid_event;
    (void)search;
    (void)first_event;
    return NOT_OK;
}

STATUS ProcessSchInterEventPresent(void *inter_data_header, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event, void *search)
{
    (void)inter_data_header;
    (void)max_size;
    (void)grid_event;
    (void)search;
    return NOT_OK;
}

STATUS ProcessSchInterEventFollowing(void *inter_data_header, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event, void *search,
        BOOLEAN first_event)
{
    (void)inter_data_header;
    (void)max_size;
    (void)grid_event;
    (void)search;
    (void)first_event;
    return NOT_OK;
}

/* GetLastEventOfSubtable: stub always returns NOT_OK so
 * GetInBandEvent does not invoke CheckIfEventInRequiredTime. */
STATUS GetLastEventOfSubtable(void *tid_extensions,
        GENRE_SCH_GRID_EVENT *last_event,
        UBYTE max_size, USHORT mjd_start_day)
{
    (void)tid_extensions;
    (void)last_event;
    (void)max_size;
    (void)mjd_start_day;
    return NOT_OK;
}

/* CheckIfEventInRequiredTime: stub returns FALSE (event not found). */
BOOLEAN CheckIfEventInRequiredTime(GENRE_SCH_GRID_EVENT *grid_event,
        void *event_time_date)
{
    (void)grid_event;
    (void)event_time_date;
    return (BOOLEAN)FALSE;
}

/* AddSecondsToNdsTime: stub does nothing (no-op). */
STATUS AddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
    (void)nds_time;
    (void)seconds;
    return OK;
}

/* ConvertNdsTimeToTimeStamp: stub returns 0. */
ULONG ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
    (void)p_ndsTime;
    return 0UL;
}

/* APIGetDescriptor: delegates to mock so individual tests can control
 * the return value for the EIT_PF / SDT / SDTA paths. */
STATUS APIGetDescriptor(ULONG desc, TABLE_TYPE table_id, ULONG priv_desc,
        DESC_INPUT_DATA desc_input,
        UBYTE *info_buffer, USHORT *info_buffer_length)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .APIGetDescriptor(desc, table_id, priv_desc, desc_input,
                info_buffer, info_buffer_length);
}

/* GetEitScSubtableDays: stub returns NOT_OK so grid-window sub-table day
 * queries fail gracefully without side-effects. */
STATUS GetEitScSubtableDays(DB_ACCESS_CONTROL *access_ctrl, USHORT *days)
{
    (void)access_ctrl;
    (void)days;
    return NOT_OK;
}

/* GridWindowProcessSchEventPresent: stub returns NOT_OK.
 * Uses void* for the opaque EIT_NORM_DATA_HEADER and DIS_SEARCH_TIMES
 * parameters, matching calling convention. */
STATUS GridWindowProcessSchEventPresent(void *norm_data_header,
        UBYTE max_size, UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        void *search, USHORT info_req_flag)
{
    (void)norm_data_header;
    (void)max_size;
    (void)max_synopsis_len;
    (void)grid_event;
    (void)search;
    (void)info_req_flag;
    return NOT_OK;
}

/* GridWindowProcessSchEventFollowing: stub returns NOT_OK. */
STATUS GridWindowProcessSchEventFollowing(void *norm_data_header,
        UBYTE max_size, UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        void *search, BOOLEAN first_event, USHORT info_req_flag)
{
    (void)norm_data_header;
    (void)max_size;
    (void)max_synopsis_len;
    (void)grid_event;
    (void)search;
    (void)first_event;
    (void)info_req_flag;
    return NOT_OK;
}

/* GridWindowProcessSchInterEventPresent: stub returns NOT_OK. */
STATUS GridWindowProcessSchInterEventPresent(void *inter_data_header,
        UBYTE max_size, UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        void *search, USHORT info_req_flag)
{
    (void)inter_data_header;
    (void)max_size;
    (void)max_synopsis_len;
    (void)grid_event;
    (void)search;
    (void)info_req_flag;
    return NOT_OK;
}

/* GridWindowProcessSchInterEventFollowing: stub returns NOT_OK. */
STATUS GridWindowProcessSchInterEventFollowing(void *inter_data_header,
        UBYTE max_size, UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        void *search, BOOLEAN first_event, USHORT info_req_flag)
{
    (void)inter_data_header;
    (void)max_size;
    (void)max_synopsis_len;
    (void)grid_event;
    (void)search;
    (void)first_event;
    (void)info_req_flag;
    return NOT_OK;
}

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(CDB_USED)
/* ---------------------------------------------------------------------------
 * CDB path stubs – compiled only when STORE_EITSC_ONLY_IN_CDB + CDB_USED are
 * both defined (i.e. the Evo_core_4_0_Dvbsi_EitscNq_CDB_Test target).
 * Each function delegates to the mock so individual tests can control the
 * return value for each CDB-path scenario.
 * --------------------------------------------------------------------------*/

EITSC_FLASH_ACCESS EitScGetFlashState(void)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .EitScGetFlashState();
}

STATUS CDB_CCI_SchEventServiceGroup(
        SERVICE_REF *service_reference,
        UBYTE max_event_name_length,
        GENRE_SCH_GRID_EVENT *grid_event,
        UBYTE *num_events)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_SchEventServiceGroup(service_reference,
                max_event_name_length, grid_event, num_events);
}

STATUS CDB_CCI_SchEventDescription(
        const DVB_EVENT_REF *dvb_event_ref,
        UBYTE *event_description,
        UBYTE *max_size)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_SchEventDescription(dvb_event_ref,
                event_description, max_size);
}

STATUS CDB_CCI_GetExtendedEventInfo(
        SERVICE_REF *service_reference,
        USHORT event_id,
        EXTENDED_EVENT_INFO *event_info)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_GetExtendedEventInfo(service_reference,
                event_id, event_info);
}

STATUS CDB_CCI_SchGetEventInfoForEventIdList(
        USHORT *event_id_list,
        USHORT *num_events,
        SERVICE_REF *service_ref,
        GENRE_SCH_GRID_EVENT *event_info_list,
        UBYTE max_event_name_length)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_SchGetEventInfoForEventIdList(event_id_list,
                num_events, service_ref, event_info_list,
                max_event_name_length);
}

STATUS CDB_CCI_GetEventRepeatInfo(
        const DVB_EVENT_REF *event_ref,
        EVENT_REPEAT_INFO *event_repeat_info)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_GetEventRepeatInfo(event_ref, event_repeat_info);
}

STATUS CDB_CCI_SchGetEventRecordReplayAccessInfo(
        DVB_EVENT_REF *event_ref,
        UBYTE *access_info,
        UBYTE num_bytes)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_SchGetEventRecordReplayAccessInfo(event_ref,
                access_info, num_bytes);
}

STATUS CDB_CCI_GetGridWindowInBandEvents(
        UBYTE grid_flags,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_GetGridWindowInBandEvents(grid_flags,
                grid_req, grid_resp);
}

STATUS CDB_CCI_GetExtendedCRIDInfo(
        DVB_EVENT_REF *dvb_event_ref,
        DATA_IN_EX_INFO *data_in_ex_info)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_GetExtendedCRIDInfo(dvb_event_ref,
                data_in_ex_info);
}

/* CDB_CCI_SchFirstEventInfo / CDB_CCI_SchNextEventInfo:
 * Called by the static helpers ProcessSchFirstEventInfo /
 * ProcessSchNextEventInfo (which back DBM_Get_First_Event_Info and
 * DBM_Get_Next_Event_Info).  No test exercises these paths directly so
 * simple NOT_OK stubs are sufficient.
 * CR_EVENT_DATA* is declared as void* here to avoid pulling in the full
 * crcommon.h header chain – calling convention is identical on all
 * supported platforms. */
STATUS CDB_CCI_SchFirstEventInfo(SERVICE_REF *serv_ref,
        ULONG event_start_time, void *event_data)
{
    (void)serv_ref;
    (void)event_start_time;
    (void)event_data;
    return NOT_OK;
}

STATUS CDB_CCI_SchNextEventInfo(void *event_data)
{
    (void)event_data;
    return NOT_OK;
}

#endif /* STORE_EITSC_ONLY_IN_CDB && CDB_USED */

/* ---------------------------------------------------------------------------
 * Stubs for functions from other dbman/dvbsi modules that are referenced by
 * eitsc_nq.c code paths not exercised via the separate test executable's
 * --gc-sections pruning.  These are required by the merged executable that
 * links all source files without dead-code removal.
 * --------------------------------------------------------------------------*/

/* DBM_GetBouquetId: stub returns 0 (no bouquet). */
USHORT DBM_GetBouquetId(void)
{
    return 0U;
}

/* InitTableAccess: stub returns NOT_OK (table not accessible). */
STATUS InitTableAccess(DB_ACCESS_CONTROL *access, UBYTE **section,
        TABLE_TYPE table, USHORT extension, XCONNECTION xconnection)
{
    (void)access;
    (void)section;
    (void)table;
    (void)extension;
    (void)xconnection;
    return NOT_OK;
}

/* ExtractNetworkIdFromNitTable: stub returns 0. */
USHORT ExtractNetworkIdFromNitTable(void)
{
    return 0U;
}

/* BatNitCountNumServices: stub sets count to 0 and returns NOT_OK. */
STATUS BatNitCountNumServices(UBYTE *section, UBYTE service_type,
        USHORT *service_count)
{
    (void)section;
    (void)service_type;
    if (service_count != NULL) { *service_count = 0U; }
    return NOT_OK;
}

/* LocateNextSection: stub returns NOT_OK (no more sections). */
STATUS LocateNextSection(DB_ACCESS_CONTROL *access_ctrl,
        UBYTE **section_data)
{
    (void)access_ctrl;
    (void)section_data;
    return NOT_OK;
}

/* BatNitServiceRef: stub returns NOT_OK. */
STATUS BatNitServiceRef(UBYTE *section, USHORT service_number,
        UBYTE service_type, SERVICE_REF *service_ref,
        USHORT *service_count)
{
    (void)section;
    (void)service_number;
    (void)service_type;
    (void)service_ref;
    (void)service_count;
    return NOT_OK;
}

/* GetNormFirstEventInfo / GetInterFirstEventInfo: stubs return NOT_OK.
 * Opaque EIT data-header pointers are declared as void* to avoid pulling
 * in the full eitsc.h header chain.  Calling convention is identical. */
STATUS GetNormFirstEventInfo(void *norm_data_header,
        ULONG event_start_time, void *event_data, USHORT start_date)
{
    (void)norm_data_header;
    (void)event_start_time;
    (void)event_data;
    (void)start_date;
    return NOT_OK;
}

STATUS GetInterFirstEventInfo(void *inter_data_header,
        ULONG event_start_time, void *event_data, USHORT start_date)
{
    (void)inter_data_header;
    (void)event_start_time;
    (void)event_data;
    (void)start_date;
    return NOT_OK;
}

/* GetNormNextEventInfo / GetInterNextEventInfo: stubs return NOT_OK. */
STATUS GetNormNextEventInfo(void *norm_data_header,
        void *event_data, USHORT start_date)
{
    (void)norm_data_header;
    (void)event_data;
    (void)start_date;
    return NOT_OK;
}

STATUS GetInterNextEventInfo(void *inter_data_header,
        void *event_data, USHORT start_date)
{
    (void)inter_data_header;
    (void)event_data;
    (void)start_date;
    return NOT_OK;
}

}  /* extern "C" */

