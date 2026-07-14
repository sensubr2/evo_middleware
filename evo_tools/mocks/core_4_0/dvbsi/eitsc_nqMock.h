/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef EITSC_NQ_MOCK_HEADER
#define EITSC_NQ_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "device.h"
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "database.h"
#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(CDB_USED)
#include "apicdb.h"
#endif

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

class Core_4_0_Dvbsi_EitscNqMock : public EvoModuleMock
{
public:
    virtual ~Core_4_0_Dvbsi_EitscNqMock() {}

    /* Database access mocks */
    MOCK_METHOD(STATUS, OpenTable,
        (DB_ACCESS_CONTROL *access_ctrl, TABLE_TYPE table,
         USHORT timeout, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, CloseTable,
        (DB_ACCESS_CONTROL *access_ctrl), ());
    MOCK_METHOD(STATUS, LocateFirstEitScSubTable,
        (DB_ACCESS_CONTROL *access_ctrl,
         TID_EXTENSIONS *tid_extensions), ());
    MOCK_METHOD(STATUS, LocateNextEitScSubTable,
        (DB_ACCESS_CONTROL *access_ctrl,
         TID_EXTENSIONS *tid_extensions), ());
    MOCK_METHOD(STATUS, LocateEitSchedSubTable,
        (DB_ACCESS_CONTROL *access_ctrl,
         TID_EXTENSIONS *tid_extensions,
         USHORT date, EITSC_DATA_FORM data_form), ());
    MOCK_METHOD(STATUS, LockEitSubtableData,
        (DB_ACCESS_CONTROL *access_ctrl, void **norm_data_header,
         USHORT *start_date), ());
    MOCK_METHOD(void, UnlockEitSubtableData,
        (DB_ACCESS_CONTROL *access_ctrl), ());
    MOCK_METHOD(STATUS, LockEitSubtableInterData,
        (DB_ACCESS_CONTROL *access_ctrl, void **norm_inter_header,
         USHORT *start_date), ());
    MOCK_METHOD(void, UnlockEitSubtableInterData,
        (DB_ACCESS_CONTROL *access_ctrl), ());

    /* Event-by-id lookup mocks (void* for opaque data headers) */
    MOCK_METHOD(STATUS, GetEventByEventId,
        (void *norm_data_header, GENRE_SCH_GRID_EVENT *event_info,
         USHORT event_id, UBYTE max_size), ());
    MOCK_METHOD(STATUS, GetInterEventByEventId,
        (void *inter_data_header, GENRE_SCH_GRID_EVENT *event_info,
         USHORT event_id, UBYTE max_size), ());

    /* Synopsis mocks (void* for opaque data headers) */
    MOCK_METHOD(STATUS, GetSynopsis,
        (void *norm_data_header, USHORT day_offset, USHORT event_id,
         UBYTE *max_size, UBYTE *event_description), ());
    MOCK_METHOD(STATUS, GetInterSynopsis,
        (void *inter_data_header, USHORT day_offset, USHORT event_id,
         UBYTE *max_size, UBYTE *event_description), ());

    /* Extended info mocks (void* for opaque data headers) */
    MOCK_METHOD(STATUS, GetDVBExtendedInfo,
        (void *norm_data_header, USHORT day_offset, USHORT event_id,
         USHORT *max_size, UBYTE *event_description), ());
    MOCK_METHOD(STATUS, GetInterDVBExtendedInfo,
        (void *inter_data_header, USHORT day_offset, USHORT event_id,
         USHORT *max_size, UBYTE *event_description), ());
    MOCK_METHOD(STATUS, GetExtendedEventInfo,
        (void *norm_data_header, EXTENDED_EVENT_INFO *event_info,
         USHORT event_id), ());
    MOCK_METHOD(STATUS, GetInterExtendedEventInfo,
        (void *inter_data_header, EXTENDED_EVENT_INFO *event_info,
         USHORT event_id), ());

    /* Signup resource mocks */
    MOCK_METHOD(STATUS, SetJITWindow, (ULONG jit_search_window), ());
    MOCK_METHOD(STATUS, SetQuickSearchInterval,
        (ULONG search_interval), ());

    /* Descriptor retrieval mock (for EIT_PF/SDT/SDTA paths) */
    MOCK_METHOD(STATUS, APIGetDescriptor,
        (DESC_TAG desc, TABLE_TYPE table_id, ULONG priv_desc,
         DESC_INPUT_DATA desc_input,
         UBYTE *info_buffer, USHORT *info_buffer_length), ());

    /* Converted from stubs: ProcessSch* event helpers (void* for opaque headers) */
    MOCK_METHOD(STATUS, ProcessSchEventPresent,
        (void *norm_data_header, UBYTE max_size,
         GENRE_SCH_GRID_EVENT *grid_event, void *search), ());
    MOCK_METHOD(STATUS, ProcessSchEventFollowing,
        (void *norm_data_header, UBYTE max_size,
         GENRE_SCH_GRID_EVENT *grid_event, void *search,
         BOOLEAN first_event), ());
    MOCK_METHOD(STATUS, ProcessSchInterEventPresent,
        (void *inter_data_header, UBYTE max_size,
         GENRE_SCH_GRID_EVENT *grid_event, void *search), ());
    MOCK_METHOD(STATUS, ProcessSchInterEventFollowing,
        (void *inter_data_header, UBYTE max_size,
         GENRE_SCH_GRID_EVENT *grid_event, void *search,
         BOOLEAN first_event), ());
    MOCK_METHOD(STATUS, GetLastEventOfSubtable,
        (void *tid_extensions, GENRE_SCH_GRID_EVENT *last_event,
         UBYTE max_size, USHORT mjd_start_day), ());
    MOCK_METHOD(BOOLEAN, CheckIfEventInRequiredTime,
        (GENRE_SCH_GRID_EVENT *grid_event, void *event_time_date), ());

    /* NDS time helpers */
    MOCK_METHOD(STATUS, AddSecondsToNdsTime,
        (NDS_TIME *nds_time, LONG seconds), ());
    MOCK_METHOD(ULONG, ConvertNdsTimeToTimeStamp,
        (const NDS_TIME *p_ndsTime), ());

    /* EIT sub-table day query */
    MOCK_METHOD(STATUS, GetEitScSubtableDays,
        (DB_ACCESS_CONTROL *access_ctrl, USHORT *days), ());

    /* GridWindow ProcessSch* helpers (void* for opaque data headers) */
    MOCK_METHOD(STATUS, GridWindowProcessSchEventPresent,
        (void *norm_data_header, UBYTE max_size, UBYTE max_synopsis_len,
         GRID_EVENT_INFO *grid_event, void *search,
         USHORT info_req_flag), ());
    MOCK_METHOD(STATUS, GridWindowProcessSchEventFollowing,
        (void *norm_data_header, UBYTE max_size, UBYTE max_synopsis_len,
         GRID_EVENT_INFO *grid_event, void *search,
         BOOLEAN first_event, USHORT info_req_flag), ());
    MOCK_METHOD(STATUS, GridWindowProcessSchInterEventPresent,
        (void *inter_data_header, UBYTE max_size, UBYTE max_synopsis_len,
         GRID_EVENT_INFO *grid_event, void *search,
         USHORT info_req_flag), ());
    MOCK_METHOD(STATUS, GridWindowProcessSchInterEventFollowing,
        (void *inter_data_header, UBYTE max_size, UBYTE max_synopsis_len,
         GRID_EVENT_INFO *grid_event, void *search,
         BOOLEAN first_event, USHORT info_req_flag), ());

    /* Service/section DB helpers */
    MOCK_METHOD(USHORT, DBM_GetBouquetId, (), ());
    MOCK_METHOD(STATUS, InitTableAccess,
        (DB_ACCESS_CONTROL *access, UBYTE **section,
         TABLE_TYPE table, USHORT extension,
         XCONNECTION xconnection), ());
    MOCK_METHOD(USHORT, ExtractNetworkIdFromNitTable, (), ());
    MOCK_METHOD(STATUS, BatNitCountNumServices,
        (UBYTE *section, UBYTE service_type, USHORT *service_count), ());
    MOCK_METHOD(STATUS, LocateNextSection,
        (DB_ACCESS_CONTROL *access_ctrl, UBYTE **section_data), ());
    MOCK_METHOD(STATUS, BatNitServiceRef,
        (UBYTE *section, USHORT service_number, UBYTE service_type,
         SERVICE_REF *service_ref, USHORT *service_count), ());

    /* First/Next event info helpers (void* for opaque headers and event_data) */
    MOCK_METHOD(STATUS, GetNormFirstEventInfo,
        (void *norm_data_header, ULONG event_start_time,
         void *event_data, USHORT start_date), ());
    MOCK_METHOD(STATUS, GetInterFirstEventInfo,
        (void *inter_data_header, ULONG event_start_time,
         void *event_data, USHORT start_date), ());
    MOCK_METHOD(STATUS, GetNormNextEventInfo,
        (void *norm_data_header, void *event_data, USHORT start_date), ());
    MOCK_METHOD(STATUS, GetInterNextEventInfo,
        (void *inter_data_header, void *event_data, USHORT start_date), ());

    /* Extended-info name offset helper */
    MOCK_METHOD(USHORT, NameOffsetInExInfo, (UBYTE *extended_info), ());

    /* Byte-assembly utility mocks */
    MOCK_METHOD(void, GetUshortFromTwoUbytes,
        (UBYTE in_byte1, UBYTE byte2, USHORT *result), ());
    MOCK_METHOD(void, GetUlongFromFourUbytes,
        (UBYTE in_byte1, UBYTE in_byte2, UBYTE in_byte3, UBYTE in_byte4,
         ULONG *result), ());

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(CDB_USED)
    /* CDB CCI mocks used by STORE_EITSC_ONLY_IN_CDB code paths */
    MOCK_METHOD(STATUS, CDB_CCI_SchEventServiceGroup,
        (SERVICE_REF *service_reference,
         UBYTE max_event_name_length,
         GENRE_SCH_GRID_EVENT *grid_event,
         UBYTE *num_events), ());
    MOCK_METHOD(STATUS, CDB_CCI_SchEventDescription,
        (const DVB_EVENT_REF *dvb_event_ref,
         UBYTE *event_description,
         UBYTE *max_size), ());
    MOCK_METHOD(STATUS, CDB_CCI_GetExtendedEventInfo,
        (SERVICE_REF *service_reference,
         USHORT event_id,
         EXTENDED_EVENT_INFO *event_info), ());
    MOCK_METHOD(STATUS, CDB_CCI_SchGetEventInfoForEventIdList,
        (USHORT *event_id_list,
         USHORT *num_events,
         SERVICE_REF *service_ref,
         GENRE_SCH_GRID_EVENT *event_info_list,
         UBYTE max_event_name_length), ());
    MOCK_METHOD(STATUS, CDB_CCI_GetEventRepeatInfo,
        (const DVB_EVENT_REF *event_ref,
         EVENT_REPEAT_INFO *event_repeat_info), ());
    MOCK_METHOD(STATUS, CDB_CCI_SchGetEventRecordReplayAccessInfo,
        (DVB_EVENT_REF *event_ref,
         UBYTE *access_info,
         UBYTE num_bytes), ());
    MOCK_METHOD(STATUS, CDB_CCI_SchGetSeriesCridInfo,
        (DVB_EVENT_REF *event_ref,
         CRID_INFO *crid_info), ());
    MOCK_METHOD(STATUS, CDB_CCI_GetGridWindowInBandEvents,
        (UBYTE grid_flags,
         GRID_WINDOW_REQ *grid_req,
         GRID_WINDOW_RESP *grid_resp), ());
    MOCK_METHOD(STATUS, CDB_CCI_GetExtendedCRIDInfo,
        (DVB_EVENT_REF *dvb_event_ref,
         DATA_IN_EX_INFO *data_in_ex_info), ());

    /* CDB first/next event info stubs */
    MOCK_METHOD(STATUS, CDB_CCI_SchFirstEventInfo,
        (SERVICE_REF *serv_ref, ULONG event_start_time,
         void *event_data), ());
    MOCK_METHOD(STATUS, CDB_CCI_SchNextEventInfo,
        (void *event_data), ());
#endif /* STORE_EITSC_ONLY_IN_CDB && CDB_USED */

};

#endif
