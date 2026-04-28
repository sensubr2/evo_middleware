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

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(CDB_USED)
    /* Flash state query mock (STORE_EITSC_ONLY_IN_CDB path) */
    MOCK_METHOD(EITSC_FLASH_ACCESS, EitScGetFlashState, (), ());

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
    MOCK_METHOD(STATUS, CDB_CCI_GetGridWindowInBandEvents,
        (UBYTE grid_flags,
         GRID_WINDOW_REQ *grid_req,
         GRID_WINDOW_RESP *grid_resp), ());
    MOCK_METHOD(STATUS, CDB_CCI_GetExtendedCRIDInfo,
        (DVB_EVENT_REF *dvb_event_ref,
         DATA_IN_EX_INFO *data_in_ex_info), ());
#endif /* STORE_EITSC_ONLY_IN_CDB && CDB_USED */
};

#endif
