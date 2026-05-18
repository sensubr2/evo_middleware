/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "eitsc_tbMock.h"

/* =========================================================================
 * C-linkage wrappers — each one delegates to the active mock instance so
 * individual tests can control return values via EXPECT_CALL.
 * =========================================================================*/
extern "C" {

/* -------------------------------------------------------------------------
 * Table locking
 * -----------------------------------------------------------------------*/
BOOLEAN LockTable(TABLE *self, USHORT wait_time)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .LockTable(self, wait_time);
}

BOOLEAN UnlockTable(TABLE *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .UnlockTable(self);
}

/* -------------------------------------------------------------------------
 * Transport reference helpers
 * -----------------------------------------------------------------------*/
BOOLEAN CurrentTransportReference(TRANSPORT_REF *transport_ref,
        XCONNECTION xconnection)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .CurrentTransportReference(transport_ref, xconnection);
}

/* -------------------------------------------------------------------------
 * EIT fast-load timer
 * -----------------------------------------------------------------------*/
void SetEITFastLoadTimer(void)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SetEITFastLoadTimer();
}

/* -------------------------------------------------------------------------
 * EITSC subtable schedule / deschedule
 * -----------------------------------------------------------------------*/
STATUS EitscScheduleSubTable(SUB_TABLE_EIT_SC *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .EitscScheduleSubTable(self);
}

STATUS EitscDescheduleSubTable(SUB_TABLE_EIT_SC *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .EitscDescheduleSubTable(self);
}


/* =========================================================================
 * Converted mock delegates — each function now routes through the active
 * mock instance so individual tests can control behaviour via EXPECT_CALL.
 * =========================================================================*/

/* -------------------------------------------------------------------------
 * SvcDb — service database helpers (Group 1)
 * -----------------------------------------------------------------------*/
void SvcDbInit(SVC_DB *self)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SvcDbInit(self);
}

STATUS SvcDbAddItem(SVC_DB *self, const SERVICE_REF *service_ref,
        SVC_DATA *svc_data)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SvcDbAddItem(self, service_ref, svc_data);
}

STATUS SvcDbCheckAndAddItem(SVC_DB *self,
        const SERVICE_REF *service_ref,
        SVC_DATA *svc_data, SVC_DATA **svc_data_avail)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SvcDbCheckAndAddItem(self, service_ref, svc_data, svc_data_avail);
}

STATUS SvcDbRemoveItem(SVC_DB *self, const SERVICE_REF *service_ref,
        SVC_DATA **svc_data)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SvcDbRemoveItem(self, service_ref, svc_data);
}

STATUS SvcDbLocateItem(SVC_DB *self, const SERVICE_REF *service_ref,
        SVC_DATA **svc_data)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SvcDbLocateItem(self, service_ref, svc_data);
}


/* -------------------------------------------------------------------------
 * SUB_TABLE_CLASS_EIT_SC vtable — static wrappers that delegate to the mock.
 * The vtable struct below still points at these static functions so that
 * production code calling through the vtable reaches the mock.
 * -----------------------------------------------------------------------*/
SUB_TABLE *GetNextSubTable(SUB_TABLE *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetNextSubTable(self);
}

void SetNextSubTable(SUB_TABLE *self, SUB_TABLE *next)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SetNextSubTable(self, next);
}

void SetExtensions(SUB_TABLE *self,
        TID_EXTENSIONS *tid_extensions)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SetExtensions(self, tid_extensions);
}

void GetExtensions(SUB_TABLE *self,
        TID_EXTENSIONS *tid_extensions)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetExtensions(self, tid_extensions);
}

void SetPriority(SUB_TABLE *self, UBYTE priority)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SetPriority(self, priority);
}

UBYTE GetPriority(SUB_TABLE *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetPriority(self);
}

static void SetXconnection(SUB_TABLE *self, XCONNECTION xconn)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SetXconnection(self, xconn);
}

static XCONNECTION GetXconnection(SUB_TABLE *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetXconnection(self);
}

SUB_TABLE *GetNextXlink(SUB_TABLE *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetNextXlink(self);
}

static BOOLEAN Lock(SUB_TABLE *self, USHORT wait_time)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .Lock(self, wait_time);
}

static BOOLEAN Unlock(SUB_TABLE *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .Unlock(self);
}

void AllocationState(SUB_TABLE *self, UBYTE state)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .AllocationState(self, state);
}

void SubTableParams(SUB_TABLE *self,
        SUB_TABLE_PARAMS *params)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SubTableParams(self, params);
}

void AcquisitionParams(SUB_TABLE *self,
        ACQUISITION_PARAMETERS *params, USHORT *timeout)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .AcquisitionParams(self, params, timeout);
}

static void SectionAcquired(SUB_TABLE *self,
        BOOLEAN new_version, SECTION *section,
        XCONNECTION xconnection)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SectionAcquired(self, new_version, section, xconnection);
}

static BOOLEAN Status(SUB_TABLE *self, STATUS field)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .Status(self, field);
}

void FreeSections(SUB_TABLE *self)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .FreeSections(self);
}

SECTION *GetFirstSection(SUB_TABLE *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetFirstSection(self);
}

static USHORT GetDaySegmentOffset(SUB_TABLE *self,
        USHORT date, EITSC_DATA_FORM data_form)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetDaySegmentOffset(self, date, data_form);
}

static EIT_SCHED_DAYS GetDays(SUB_TABLE *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetDays(self);
}

const SUB_TABLE_CLASS_EIT_SC sub_table_class_eit_sc = {
    Lock,
    Unlock,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParams,
    SectionAcquired,
    Status,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnection,
    GetXconnection,
    GetNextXlink,
    GetDaySegmentOffset,
    GetDays
};

/* -------------------------------------------------------------------------
 * SCHEDULER vtable — static wrappers that delegate to the mock (Group 3).
 * -----------------------------------------------------------------------*/
static STATUS SchedulerScheduleSubTable(SUB_TABLE *sub_table,
        SCH_PRIORITY priority)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SchedulerScheduleSubTable(sub_table, priority);
}

static STATUS SchedulerDescheduleSubTable(SUB_TABLE *sub_table)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .SchedulerDescheduleSubTable(sub_table);
}

static void AllocationGranted(SUB_TABLE *sub_table,
        SCH_PRIORITY priority)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .AllocationGranted(sub_table, priority);
}

static void AllocationSuspended(SUB_TABLE *sub_table,
        SCH_PRIORITY priority)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .AllocationSuspended(sub_table, priority);
}

static void AllocationComplete(SUB_TABLE *sub_table,
        SCH_PRIORITY priority, TABLE *table)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .AllocationComplete(sub_table, priority, table);
}

static STATUS DescheduleAllSubTables(XCONNECTION xconnection)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .DescheduleAllSubTables(xconnection);
}

static const SCHEDULER_CLASS scheduler_class = {
    SchedulerScheduleSubTable,
    SchedulerDescheduleSubTable,
    AllocationGranted,
    AllocationSuspended,
    AllocationComplete,
    DescheduleAllSubTables
};

SCHEDULER scheduler = {
    &scheduler_class,
    (BOOLEAN)FALSE,
    NULL,
    NULL
};

/* -------------------------------------------------------------------------
 * Free-list vtable — static wrappers that delegate to the mock (Group 4).
 * -----------------------------------------------------------------------*/
static void FreeListPush(FREE_LIST *self, void *linkable)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .FreeListPush(self, linkable);
}

static void *FreeListPop(FREE_LIST *self)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .FreeListPop(self);
}

FREE_LIST free_eit_sc_sub_tables = {
    FreeListPush,
    FreeListPop,
    NULL,
    0U
};

FREE_LIST free_eit_global_sub_tables = {
    FreeListPush,
    FreeListPop,
    NULL,
    0U
};

/* -------------------------------------------------------------------------
 * Miscellaneous global variables expected by eitsc_tb.c
 * -----------------------------------------------------------------------*/

/* From apidbm.c: service list used by GlobalSubTableCompleteEITSC */
SVC_LIST svc_list_head[MAX_NUM_SERVICES];
SVC_LIST *svc_list_head_ptr = NULL;
USHORT g_svc_count = 0U;

/* From eitsc_st.c: fast-load bookkeeping */
USHORT g_svc_count_tbl[EITSC_OPEN_FILTER_SUBTABLE_CNT];
UBYTE g_eitsc_days_acquired = 0U;
ULONG eitsc_start_time = 0UL;

/* From apidbm.c: EIT schedule sub-table count */
ULONG g_number_eit_sched_sub_tables = 0UL;

/* From eit_db.c / ts_db.c: transport-stream database instance.
 * The TS_DB function pointers must be valid (non-NULL) because
 * FlushEitscDbData calls f_eit_ts_db.Init(&f_eit_ts_db). */
void TsDbInit(TS_DB *self)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .TsDbInit(self);
}

STATUS TsDbAddItem(TS_DB *self, const TS_REF *ts_ref,
        USHORT *db_idx)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .TsDbAddItem(self, ts_ref, db_idx);
}

STATUS TsDbRemoveItem(TS_DB *self, const TS_REF *ts_ref,
        USHORT *db_idx)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .TsDbRemoveItem(self, ts_ref, db_idx);
}

STATUS TsDbLocateItem(TS_DB *self, const TS_REF *ts_ref,
        USHORT *db_idx)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .TsDbLocateItem(self, ts_ref, db_idx);
}

STATUS TsDbRegisterCallback(TS_DB *self, TsDbChangedCb cb)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .TsDbRegisterCallback(self, cb);
}

TS_DB f_eit_ts_db = {
    NULL, NULL, NULL, NULL, NULL,
    0U, 0U, 0U, 0U, 0U,
    TsDbInit,
    TsDbAddItem,
    TsDbRemoveItem,
    TsDbLocateItem,
    TsDbRegisterCallback
};


/* -------------------------------------------------------------------------
 * Other extern "C" functions — delegate to the mock (Group 6).
 * -----------------------------------------------------------------------*/

/* InitialiseTable: called via class_eit_sc.Initialise in table_eit_sc init */
void InitialiseTable(TABLE *self)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .InitialiseTable(self);
}

/* XconnectionCreated / XconnectionDestroyed: vtable slots in TABLE_CLASS_EIT_SC */
void XconnectionCreated(TABLE *self, XCONNECTION xconnection)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .XconnectionCreated(self, xconnection);
}

void XconnectionDestroyed(TABLE *self, XCONNECTION xconnection)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .XconnectionDestroyed(self, xconnection);
}

/* GetFirstSubTable: returns NULL (no subtables in test) by default */
SUB_TABLE *GetFirstSubTable(TABLE *self, XCONNECTION xconnection)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetFirstSubTable(self, xconnection);
}

/* GetPid: returns 0 (default PID) by default */
USHORT GetPid(SUB_TABLE *sub_table)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetPid(sub_table);
}

/* From eitscan.h */
BOOLEAN EitscScan_IsRunning(void)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .EitscScan_IsRunning();
}

#ifdef STORE_EITSC_ONLY_IN_CDB
/* CDB_CCI_SubtableTimeout: called from static SubTableCompleteEITSC when
 * STORE_EITSC_ONLY_IN_CDB is defined. */
STATUS CDB_CCI_SubtableTimeout(SERVICE_REF *serv_ref,
        EIT_SCHED_DAYS subtable_days, USHORT start_date)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .CDB_CCI_SubtableTimeout(serv_ref, subtable_days, start_date);
}
#endif /* STORE_EITSC_ONLY_IN_CDB */

/* From table.h */
STATUS ActionStopSIAcquire(TABLE *self, TRANSPORT_REF *transport_ref)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .ActionStopSIAcquire(self, transport_ref);
}

/* From xconn.h */
STATUS XCGetCurrentTransportRef(XCONNECTION xconnection,
        TRANSPORT_REF *transport_ref)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .XCGetCurrentTransportRef(xconnection, transport_ref);
}

/* From xconn.c (declared in eitsc_tb.c with extern) */
BOOLEAN XCIsIPMEProducer(XCONNECTION xconn)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .XCIsIPMEProducer(xconn);
}

/* From eitdata.h */
STATUS EitInter2Comp(SUB_TABLE *subtable)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .EitInter2Comp(subtable);
}

void EitReleaseData(SUB_TABLE *subtable)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .EitReleaseData(subtable);
}

void EitReleaseInter(SUB_TABLE *subtable)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .EitReleaseInter(subtable);
}

/* From dbman.h */
void NewEitSc(TID_EXTENSIONS *eit_sc, EIT_SCHED_DAYS days)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .NewEitSc(eit_sc, days);
}

/* From huffman.h */
USHORT GetHuffmanState(void)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .GetHuffmanState();
}

void InvalidateHuffman(void)
{
    GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .InvalidateHuffman();
}


/* Huffman global variables (declared as extern in eitsc_tb.c) */
#include "hufevent.h"

HUFF_PL_COMPRESS_SUBTABLE
    huff_man_subtable[NUM_OF_EIT_SC_SUB_TABLES];
int  huff_man_subtable_index = 0;
OS_EVENT *huff_sync_sem = NULL;

} /* extern "C" */
