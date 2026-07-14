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
    GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetUshortFromTwoUbytes(in_byte1, byte2, result);
}

void GetUlongFromFourUbytes(UBYTE in_byte1, UBYTE in_byte2,
        UBYTE in_byte3, UBYTE in_byte4, ULONG *result)
{
    GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetUlongFromFourUbytes(in_byte1, in_byte2, in_byte3,
                in_byte4, result);
}

USHORT NameOffsetInExInfo(UBYTE *extended_info)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .NameOffsetInExInfo(extended_info);
}

/* ---------------------------------------------------------------------------
 * Mock delegates — each function below routes through the active mock
 * instance so individual tests can control return values via EXPECT_CALL.
 * All pointer parameters that would be opaque struct types are declared
 * as void* – calling convention is identical on all supported platforms.
 * --------------------------------------------------------------------------*/

STATUS ProcessSchEventPresent(void *norm_data_header, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event, void *search)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .ProcessSchEventPresent(norm_data_header, max_size,
                grid_event, search);
}

STATUS ProcessSchEventFollowing(void *norm_data_header, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event, void *search,
        BOOLEAN first_event)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .ProcessSchEventFollowing(norm_data_header, max_size,
                grid_event, search, first_event);
}

STATUS ProcessSchInterEventPresent(void *inter_data_header, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event, void *search)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .ProcessSchInterEventPresent(inter_data_header, max_size,
                grid_event, search);
}

STATUS ProcessSchInterEventFollowing(void *inter_data_header, UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event, void *search,
        BOOLEAN first_event)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .ProcessSchInterEventFollowing(inter_data_header, max_size,
                grid_event, search, first_event);
}

/* GetLastEventOfSubtable: delegates to mock so tests can control the
 * return value (default NOT_OK). */
STATUS GetLastEventOfSubtable(void *tid_extensions,
        GENRE_SCH_GRID_EVENT *last_event,
        UBYTE max_size, USHORT mjd_start_day)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetLastEventOfSubtable(tid_extensions, last_event,
                max_size, mjd_start_day);
}

/* CheckIfEventInRequiredTime: delegates to mock (default FALSE). */
BOOLEAN CheckIfEventInRequiredTime(GENRE_SCH_GRID_EVENT *grid_event,
        void *event_time_date)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CheckIfEventInRequiredTime(grid_event, event_time_date);
}

/* AddSecondsToNdsTime: delegates to mock (default OK). */
STATUS AddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .AddSecondsToNdsTime(nds_time, seconds);
}

/* ConvertNdsTimeToTimeStamp: delegates to mock (default 0). */
ULONG ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .ConvertNdsTimeToTimeStamp(p_ndsTime);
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

/* GetEitScSubtableDays: delegates to mock (default NOT_OK). */
STATUS GetEitScSubtableDays(DB_ACCESS_CONTROL *access_ctrl, USHORT *days)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetEitScSubtableDays(access_ctrl, days);
}

/* GridWindowProcessSchEventPresent: delegates to mock (default NOT_OK). */
STATUS GridWindowProcessSchEventPresent(void *norm_data_header,
        UBYTE max_size, UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        void *search, USHORT info_req_flag)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GridWindowProcessSchEventPresent(norm_data_header,
                max_size, max_synopsis_len,
                grid_event, search, info_req_flag);
}

/* GridWindowProcessSchEventFollowing: delegates to mock (default NOT_OK). */
STATUS GridWindowProcessSchEventFollowing(void *norm_data_header,
        UBYTE max_size, UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        void *search, BOOLEAN first_event, USHORT info_req_flag)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GridWindowProcessSchEventFollowing(norm_data_header,
                max_size, max_synopsis_len,
                grid_event, search, first_event, info_req_flag);
}

/* GridWindowProcessSchInterEventPresent: delegates to mock (default NOT_OK). */
STATUS GridWindowProcessSchInterEventPresent(void *inter_data_header,
        UBYTE max_size, UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        void *search, USHORT info_req_flag)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GridWindowProcessSchInterEventPresent(inter_data_header,
                max_size, max_synopsis_len,
                grid_event, search, info_req_flag);
}

/* GridWindowProcessSchInterEventFollowing: delegates to mock (default NOT_OK). */
STATUS GridWindowProcessSchInterEventFollowing(void *inter_data_header,
        UBYTE max_size, UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        void *search, BOOLEAN first_event, USHORT info_req_flag)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GridWindowProcessSchInterEventFollowing(inter_data_header,
                max_size, max_synopsis_len,
                grid_event, search, first_event, info_req_flag);
}

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(CDB_USED)
/* ---------------------------------------------------------------------------
 * CDB path stubs – compiled only when STORE_EITSC_ONLY_IN_CDB + CDB_USED are
 * both defined (i.e. the Evo_core_4_0_Dvbsi_EitscNq_CDB_Test target).
 * Each function delegates to the mock so individual tests can control the
 * return value for each CDB-path scenario.
 * --------------------------------------------------------------------------*/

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

STATUS CDB_CCI_SchGetSeriesCridInfo(
        DVB_EVENT_REF *event_ref,
        CRID_INFO *crid_info)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_SchGetSeriesCridInfo(event_ref, crid_info);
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

/* CDB_CCI_SchFirstEventInfo / CDB_CCI_SchNextEventInfo: delegate to mock
 * (default NOT_OK). CR_EVENT_DATA* is declared as void* here to avoid
 * pulling in the full crcommon.h header chain – calling convention is
 * identical on all supported platforms. */
STATUS CDB_CCI_SchFirstEventInfo(SERVICE_REF *serv_ref,
        ULONG event_start_time, void *event_data)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_SchFirstEventInfo(serv_ref, event_start_time, event_data);
}

STATUS CDB_CCI_SchNextEventInfo(void *event_data)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .CDB_CCI_SchNextEventInfo(event_data);
}

#endif /* STORE_EITSC_ONLY_IN_CDB && CDB_USED */

/* ---------------------------------------------------------------------------
 * Stubs for functions from other dbman/dvbsi modules that are referenced by
 * eitsc_nq.c code paths not exercised via the separate test executable's
 * --gc-sections pruning.  These are required by the merged executable that
 * links all source files without dead-code removal.
 * --------------------------------------------------------------------------*/

/* DBM_GetBouquetId: delegates to mock (default 0). */
USHORT DBM_GetBouquetId(void)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .DBM_GetBouquetId();
}

/* InitTableAccess: delegates to mock (default NOT_OK). */
STATUS InitTableAccess(DB_ACCESS_CONTROL *access, UBYTE **section,
        TABLE_TYPE table, USHORT extension, XCONNECTION xconnection)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .InitTableAccess(access, section, table, extension, xconnection);
}

/* ExtractNetworkIdFromNitTable: delegates to mock (default 0). */
USHORT ExtractNetworkIdFromNitTable(void)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .ExtractNetworkIdFromNitTable();
}

/* BatNitCountNumServices: delegates to mock (default NOT_OK). */
STATUS BatNitCountNumServices(UBYTE *section, UBYTE service_type,
        USHORT *service_count)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .BatNitCountNumServices(section, service_type, service_count);
}

/* LocateNextSection: delegates to mock (default NOT_OK). */
STATUS LocateNextSection(DB_ACCESS_CONTROL *access_ctrl,
        UBYTE **section_data)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .LocateNextSection(access_ctrl, section_data);
}

/* BatNitServiceRef: delegates to mock (default NOT_OK). */
STATUS BatNitServiceRef(UBYTE *section, USHORT service_number,
        UBYTE service_type, SERVICE_REF *service_ref,
        USHORT *service_count)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .BatNitServiceRef(section, service_number, service_type,
                service_ref, service_count);
}

/* GetNormFirstEventInfo / GetInterFirstEventInfo: delegate to mock (default NOT_OK).
 * Opaque EIT data-header pointers are declared as void* to avoid pulling
 * in the full eitsc.h header chain.  Calling convention is identical. */
STATUS GetNormFirstEventInfo(void *norm_data_header,
        ULONG event_start_time, void *event_data, USHORT start_date)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetNormFirstEventInfo(norm_data_header, event_start_time,
                event_data, start_date);
}

STATUS GetInterFirstEventInfo(void *inter_data_header,
        ULONG event_start_time, void *event_data, USHORT start_date)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetInterFirstEventInfo(inter_data_header, event_start_time,
                event_data, start_date);
}

/* GetNormNextEventInfo / GetInterNextEventInfo: delegate to mock (default NOT_OK). */
STATUS GetNormNextEventInfo(void *norm_data_header,
        void *event_data, USHORT start_date)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetNormNextEventInfo(norm_data_header, event_data, start_date);
}

STATUS GetInterNextEventInfo(void *inter_data_header,
        void *event_data, USHORT start_date)
{
    return GetInstance<Core_4_0_Dvbsi_EitscNqMock>()
        .GetInterNextEventInfo(inter_data_header, event_data, start_date);
}

}  /* extern "C" */
