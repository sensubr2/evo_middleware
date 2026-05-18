/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef EITSC_TB_MOCK_HEADER
#define EITSC_TB_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* -----------------------------------------------------------------------
 * First extern-C block: standard and API headers that do NOT use 'class'
 * or 'operator' as struct-field names.
 * Include order matters: device.h before apisvm.h.
 * hdishim_demux.h must come before subtable.h (provides SECTION_FILTER_PARAMS).
 * api_cmm.h / eitsc.h must come before eitsc_st.h (provides MEMORY_TAG /
 * EIT_INTERMEDIATE_DATA_HEADER).
 * -----------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "hditype.h"
#include "device.h"        /* SCART_PIN8_LEVELS – must come before apisvm.h */
#include "hdisectn.h"      /* ACQUISITION_PARAMS, SUB_TABLE_PARAMS */
#ifdef CDI
#include "hdishim_demux.h" /* SECTION_FILTER_PARAMS (CDI build) */
#endif
#include "apitype.h"
#include "api_cmm.h"       /* MEMORY_TAG – must come before eitsc.h */
#include "apidbm.h"        /* EIT_SCHED_DAYS typedef */
#include "apisienq.h"
#include "apisvm.h"
#include "database.h"      /* XCONNECTION, TRANSPORT_REF, etc. */
#include "coretask.h"      /* APP_EV_QUEUE extern */
#include "dbconfig.h"      /* NUM_OF_EIT_SC_SUB_TABLES, etc. */
#include "ts_db.h"         /* TS_DB – must come before svc_db.h */
#include "svc_db.h"        /* SVC_DB, SVC_DATA */
#include "eit_db.h"        /* extern TS_DB f_eit_ts_db */
#include "eitsc.h"         /* EIT_INTERMEDIATE_DATA_HEADER, EIGHT_DAY_SECONDS */
#include "eitscfl.h"       /* SVC_LIST, EITSC_OPEN_FILTER_SUBTABLE_CNT */

#ifdef __cplusplus
}
#endif

/* -----------------------------------------------------------------------
 * Second extern-C block: internal dbman headers that DO use 'class' and
 * 'operator' as struct-field names.  Wrap with the temporary macro trick.
 * -----------------------------------------------------------------------*/
#ifdef __cplusplus
#define class    c_struct_class_member
#define operator c_struct_operator_member
#endif

extern "C" {

#include "section.h"       /* SECTION type */
#include "subtable.h"      /* SUB_TABLE, ACQUISITION_PARAMETERS */
#include "table.h"         /* TABLE, TABLE_CLASS */
#include "schduler.h"      /* SCHEDULER, SCHEDULER_CLASS */
#include "freelist.h"      /* FREE_LIST */
#include "eitsc_st.h"      /* SUB_TABLE_EIT_SC, etc. */
#include "eitsc_tb.h"      /* TABLE_EIT_SC, public API */

} /* extern "C" */

#ifdef __cplusplus
#undef class
#undef operator
#endif

#include "EvoMockBase.h"

/*
 * Mock class for external functions called by eitsc_tb.c
 */
class Core_4_0_Dbman_EitscTbMock : public EvoModuleMock
{
public:
    virtual ~Core_4_0_Dbman_EitscTbMock() {}

    /* LockTable / UnlockTable */
    MOCK_METHOD(BOOLEAN, LockTable, (TABLE *self, USHORT wait_time), ());
    MOCK_METHOD(BOOLEAN, UnlockTable, (TABLE *self), ());

    /* Transport reference helpers */
    MOCK_METHOD(BOOLEAN, CurrentTransportReference,
        (TRANSPORT_REF *transport_ref, XCONNECTION xconnection), ());

    /* EIT fast-load timer */
    MOCK_METHOD(void, SetEITFastLoadTimer, (), ());

    /* EIT subtable schedule/deschedule */
    MOCK_METHOD(STATUS, EitscScheduleSubTable,
        (SUB_TABLE_EIT_SC *self), ());
    MOCK_METHOD(STATUS, EitscDescheduleSubTable,
        (SUB_TABLE_EIT_SC *self), ());

    /* -----------------------------------------------------------------------
     * SvcDb — service database helpers (Group 1)
     * --------------------------------------------------------------------- */
    MOCK_METHOD(void, SvcDbInit, (SVC_DB *self), ());
    MOCK_METHOD(STATUS, SvcDbAddItem,
        (SVC_DB *self, const SERVICE_REF *service_ref,
         SVC_DATA *svc_data), ());
    MOCK_METHOD(STATUS, SvcDbCheckAndAddItem,
        (SVC_DB *self, const SERVICE_REF *service_ref,
         SVC_DATA *svc_data, SVC_DATA **svc_data_avail), ());
    MOCK_METHOD(STATUS, SvcDbRemoveItem,
        (SVC_DB *self, const SERVICE_REF *service_ref,
         SVC_DATA **svc_data), ());
    MOCK_METHOD(STATUS, SvcDbLocateItem,
        (SVC_DB *self, const SERVICE_REF *service_ref,
         SVC_DATA **svc_data), ());

    /* -----------------------------------------------------------------------
     * SUB_TABLE_CLASS_EIT_SC vtable methods (Group 2)
     * Static wrappers in the .cpp delegate to these.
     * --------------------------------------------------------------------- */
    MOCK_METHOD(SUB_TABLE *, GetNextSubTable, (SUB_TABLE *self), ());
    MOCK_METHOD(void, SetNextSubTable,
        (SUB_TABLE *self, SUB_TABLE *next), ());
    MOCK_METHOD(void, SetExtensions,
        (SUB_TABLE *self, TID_EXTENSIONS *tid_extensions), ());
    MOCK_METHOD(void, GetExtensions,
        (SUB_TABLE *self, TID_EXTENSIONS *tid_extensions), ());
    MOCK_METHOD(void, SetPriority, (SUB_TABLE *self, UBYTE priority), ());
    MOCK_METHOD(UBYTE, GetPriority, (SUB_TABLE *self), ());
    MOCK_METHOD(void, SetXconnection,
        (SUB_TABLE *self, XCONNECTION xconnection), ());
    MOCK_METHOD(XCONNECTION, GetXconnection, (SUB_TABLE *self), ());
    MOCK_METHOD(SUB_TABLE *, GetNextXlink, (SUB_TABLE *self), ());
    MOCK_METHOD(BOOLEAN, Lock, (SUB_TABLE *self, USHORT wait_time), ());
    MOCK_METHOD(BOOLEAN, Unlock, (SUB_TABLE *self), ());
    MOCK_METHOD(void, AllocationState,
        (SUB_TABLE *self, UBYTE state), ());
    MOCK_METHOD(void, SubTableParams,
        (SUB_TABLE *self, SUB_TABLE_PARAMS *params), ());
    MOCK_METHOD(void, AcquisitionParams,
        (SUB_TABLE *self, ACQUISITION_PARAMETERS *params,
         USHORT *timeout), ());
    MOCK_METHOD(void, SectionAcquired,
        (SUB_TABLE *self, BOOLEAN new_version, SECTION *section,
         XCONNECTION xconnection), ());
    MOCK_METHOD(BOOLEAN, Status, (SUB_TABLE *self, STATUS field), ());
    MOCK_METHOD(void, FreeSections, (SUB_TABLE *self), ());
    MOCK_METHOD(SECTION *, GetFirstSection, (SUB_TABLE *self), ());
    MOCK_METHOD(USHORT, GetDaySegmentOffset,
        (SUB_TABLE *self, USHORT date, EITSC_DATA_FORM data_form), ());
    MOCK_METHOD(EIT_SCHED_DAYS, GetDays, (SUB_TABLE *self), ());

    /* -----------------------------------------------------------------------
     * SCHEDULER vtable methods (Group 3)
     * --------------------------------------------------------------------- */
    MOCK_METHOD(STATUS, SchedulerScheduleSubTable,
        (SUB_TABLE *sub_table, SCH_PRIORITY priority), ());
    MOCK_METHOD(STATUS, SchedulerDescheduleSubTable,
        (SUB_TABLE *sub_table), ());
    MOCK_METHOD(void, AllocationGranted,
        (SUB_TABLE *sub_table, SCH_PRIORITY priority), ());
    MOCK_METHOD(void, AllocationSuspended,
        (SUB_TABLE *sub_table, SCH_PRIORITY priority), ());
    MOCK_METHOD(void, AllocationComplete,
        (SUB_TABLE *sub_table, SCH_PRIORITY priority,
         TABLE *table), ());
    MOCK_METHOD(STATUS, DescheduleAllSubTables,
        (XCONNECTION xconnection), ());

    /* -----------------------------------------------------------------------
     * FREE_LIST vtable methods (Group 4)
     * --------------------------------------------------------------------- */
    MOCK_METHOD(void, FreeListPush,
        (FREE_LIST *self, void *linkable), ());
    MOCK_METHOD(void *, FreeListPop, (FREE_LIST *self), ());

    /* -----------------------------------------------------------------------
     * TS_DB vtable methods (Group 5)
     * --------------------------------------------------------------------- */
    MOCK_METHOD(void, TsDbInit, (TS_DB *self), ());
    MOCK_METHOD(STATUS, TsDbAddItem,
        (TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx), ());
    MOCK_METHOD(STATUS, TsDbRemoveItem,
        (TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx), ());
    MOCK_METHOD(STATUS, TsDbLocateItem,
        (TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx), ());
    MOCK_METHOD(STATUS, TsDbRegisterCallback,
        (TS_DB *self, TsDbChangedCb cb), ());

    /* -----------------------------------------------------------------------
     * Other extern "C" stubs (Group 6)
     * --------------------------------------------------------------------- */
    MOCK_METHOD(void, InitialiseTable, (TABLE *self), ());
    MOCK_METHOD(void, XconnectionCreated,
        (TABLE *self, XCONNECTION xconnection), ());
    MOCK_METHOD(void, XconnectionDestroyed,
        (TABLE *self, XCONNECTION xconnection), ());
    MOCK_METHOD(SUB_TABLE *, GetFirstSubTable,
        (TABLE *self, XCONNECTION xconnection), ());
    MOCK_METHOD(USHORT, GetPid, (SUB_TABLE *sub_table), ());
    MOCK_METHOD(BOOLEAN, EitscScan_IsRunning, (), ());
#ifdef STORE_EITSC_ONLY_IN_CDB
    MOCK_METHOD(STATUS, CDB_CCI_SubtableTimeout,
        (SERVICE_REF *serv_ref, EIT_SCHED_DAYS subtable_days,
         USHORT start_date), ());
#endif /* STORE_EITSC_ONLY_IN_CDB */
    MOCK_METHOD(STATUS, ActionStopSIAcquire,
        (TABLE *self, TRANSPORT_REF *transport_ref), ());
    MOCK_METHOD(STATUS, XCGetCurrentTransportRef,
        (XCONNECTION xconnection, TRANSPORT_REF *transport_ref), ());
    MOCK_METHOD(BOOLEAN, XCIsIPMEProducer, (XCONNECTION xconn), ());
    MOCK_METHOD(STATUS, EitInter2Comp, (SUB_TABLE *subtable), ());
    MOCK_METHOD(void, EitReleaseData, (SUB_TABLE *subtable), ());
    MOCK_METHOD(void, EitReleaseInter, (SUB_TABLE *subtable), ());
    MOCK_METHOD(void, NewEitSc,
        (TID_EXTENSIONS *eit_sc, EIT_SCHED_DAYS days), ());
    MOCK_METHOD(USHORT, GetHuffmanState, (), ());
    MOCK_METHOD(void, InvalidateHuffman, (), ());
};

#endif /* EITSC_TB_MOCK_HEADER */
