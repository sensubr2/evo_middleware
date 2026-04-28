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


/* -------------------------------------------------------------------------
 * CLIENT fast-load configuration
 * -----------------------------------------------------------------------*/
BOOLEAN CLIENT_IsWaitForFastLoadCompleteOnBootUp(void)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .CLIENT_IsWaitForFastLoadCompleteOnBootUp();
}

BOOLEAN CLIENT_IsNotifyFastLoadCompleteOnBootUp(void)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .CLIENT_IsNotifyFastLoadCompleteOnBootUp();
}

STATUS CLIENT_FastLoadCompleteDays(EIT_SCHED_DAYS *fast_load_days)
{
    return GetInstance<Core_4_0_Dbman_EitscTbMock>()
        .CLIENT_FastLoadCompleteDays(fast_load_days);
}

/* =========================================================================
 * Plain C stubs — simple behaviour that is sufficient for the test targets.
 * =========================================================================*/

/* -------------------------------------------------------------------------
 * SvcDb stubs (used only when EITSC_OPEN_FILTER_MONITORING is defined;
 * function-pointer addresses are taken in the file-scope initialiser of
 * f_eitsc_svc_db in eitsc_tb.c).
 * -----------------------------------------------------------------------*/
void SvcDbInit(SVC_DB *self)
{
    (void)self;
}

STATUS SvcDbAddItem(SVC_DB *self, const SERVICE_REF *service_ref,
        SVC_DATA *svc_data)
{
    (void)self;
    (void)service_ref;
    (void)svc_data;
    return (STATUS)OK;
}

STATUS SvcDbCheckAndAddItem(SVC_DB *self,
        const SERVICE_REF *service_ref,
        SVC_DATA *svc_data, SVC_DATA **svc_data_avail)
{
    (void)self;
    (void)service_ref;
    (void)svc_data;
    (void)svc_data_avail;
    return (STATUS)OK;
}

STATUS SvcDbRemoveItem(SVC_DB *self, const SERVICE_REF *service_ref,
        SVC_DATA **svc_data)
{
    (void)self;
    (void)service_ref;
    (void)svc_data;
    return (STATUS)OK;
}

STATUS SvcDbLocateItem(SVC_DB *self, const SERVICE_REF *service_ref,
        SVC_DATA **svc_data)
{
    (void)self;
    (void)service_ref;
    (void)svc_data;
    return (STATUS)NOT_OK;
}


/* -------------------------------------------------------------------------
 * SUB_TABLE_CLASS_EIT_SC vtable — minimal stubs used by tests that set up
 * a real subtable in the linked list.
 * -----------------------------------------------------------------------*/
static SUB_TABLE *stub_GetNextSubTable(SUB_TABLE *self)
{
    /* The SUB_TABLE_EIT_SC 'next' field is the first member of the struct,
     * which is also the first member of the base SUB_TABLE cast. */
    return self->next;
}

static void stub_SetNextSubTable(SUB_TABLE *self, SUB_TABLE *next)
{
    self->next = next;
}

static void stub_SetExtensions(SUB_TABLE *self,
        TID_EXTENSIONS *tid_extensions)
{
    (void)self;
    (void)tid_extensions;
}

static void stub_GetExtensions(SUB_TABLE *self,
        TID_EXTENSIONS *tid_extensions)
{
    (void)self;
    (void)tid_extensions;
}

static void stub_SetPriority(SUB_TABLE *self, UBYTE priority)
{
    self->priority = priority;
}

static UBYTE stub_GetPriority(SUB_TABLE *self)
{
    return self->priority;
}

static void stub_SetXconnection(SUB_TABLE *self, XCONNECTION xconn)
{
    self->xconnection = xconn;
}

static XCONNECTION stub_GetXconnection(SUB_TABLE *self)
{
    return self->xconnection;
}

static SUB_TABLE *stub_GetNextXlink(SUB_TABLE *self)
{
    (void)self;
    return NULL;
}

static BOOLEAN stub_Lock(SUB_TABLE *self, USHORT wait_time)
{
    (void)self;
    (void)wait_time;
    return (BOOLEAN)TRUE;
}

static BOOLEAN stub_Unlock(SUB_TABLE *self)
{
    (void)self;
    return (BOOLEAN)TRUE;
}

static void stub_AllocationState(SUB_TABLE *self, UBYTE state)
{
    (void)self;
    (void)state;
}

static void stub_SubTableParams(SUB_TABLE *self,
        SUB_TABLE_PARAMS *params)
{
    (void)self;
    (void)params;
}

static void stub_AcquisitionParams(SUB_TABLE *self,
        ACQUISITION_PARAMETERS *params, USHORT *timeout)
{
    (void)self;
    (void)params;
    (void)timeout;
}

static void stub_SectionAcquired(SUB_TABLE *self,
        BOOLEAN new_version, SECTION *section,
        XCONNECTION xconnection)
{
    (void)self;
    (void)new_version;
    (void)section;
    (void)xconnection;
}

static BOOLEAN stub_Status(SUB_TABLE *self, STATUS field)
{
    return (BOOLEAN)((self->status & field) != 0);
}

static void stub_FreeSections(SUB_TABLE *self)
{
    (void)self;
}

static SECTION *stub_GetFirstSection(SUB_TABLE *self)
{
    (void)self;
    return NULL;
}

static USHORT stub_GetDaySegmentOffset(SUB_TABLE *self,
        USHORT date, EITSC_DATA_FORM data_form)
{
    (void)self;
    (void)date;
    (void)data_form;
    return 0U;
}

static EIT_SCHED_DAYS stub_GetDays(SUB_TABLE *self)
{
    return ((SUB_TABLE_EIT_SC *)self)->days;
}

const SUB_TABLE_CLASS_EIT_SC sub_table_class_eit_sc = {
    stub_Lock,
    stub_Unlock,
    stub_SetNextSubTable,
    stub_GetNextSubTable,
    stub_SetExtensions,
    stub_GetExtensions,
    stub_AllocationState,
    stub_SubTableParams,
    stub_AcquisitionParams,
    stub_SectionAcquired,
    stub_Status,
    stub_FreeSections,
    stub_GetFirstSection,
    stub_SetPriority,
    stub_GetPriority,
    stub_SetXconnection,
    stub_GetXconnection,
    stub_GetNextXlink,
    stub_GetDaySegmentOffset,
    stub_GetDays
};

/* -------------------------------------------------------------------------
 * SCHEDULER vtable and global instance required by table_eit_sc.
 * -----------------------------------------------------------------------*/
static STATUS stub_SchedulerScheduleSubTable(SUB_TABLE *sub_table,
        SCH_PRIORITY priority)
{
    (void)sub_table;
    (void)priority;
    return (STATUS)OK;
}

static STATUS stub_SchedulerDescheduleSubTable(SUB_TABLE *sub_table)
{
    (void)sub_table;
    return (STATUS)OK;
}

static void stub_AllocationGranted(SUB_TABLE *sub_table,
        SCH_PRIORITY priority)
{
    (void)sub_table;
    (void)priority;
}

static void stub_AllocationSuspended(SUB_TABLE *sub_table,
        SCH_PRIORITY priority)
{
    (void)sub_table;
    (void)priority;
}

static void stub_AllocationComplete(SUB_TABLE *sub_table,
        SCH_PRIORITY priority, TABLE *table)
{
    (void)sub_table;
    (void)priority;
    (void)table;
}

static STATUS stub_DescheduleAllSubTables(XCONNECTION xconnection)
{
    (void)xconnection;
    return (STATUS)OK;
}

static const SCHEDULER_CLASS stub_scheduler_class = {
    stub_SchedulerScheduleSubTable,
    stub_SchedulerDescheduleSubTable,
    stub_AllocationGranted,
    stub_AllocationSuspended,
    stub_AllocationComplete,
    stub_DescheduleAllSubTables
};

SCHEDULER scheduler = {
    &stub_scheduler_class,
    (BOOLEAN)FALSE,
    NULL,
    NULL
};

/* -------------------------------------------------------------------------
 * Free-list stubs: Pop always returns NULL (no subtable available),
 * Push discards the item.  This keeps tests simple — no memory pools are
 * exercised, and EitscAddOpenFilterSubtable gracefully handles a NULL pop.
 * -----------------------------------------------------------------------*/
static void stub_FreeListPush(FREE_LIST *self, void *linkable)
{
    (void)self;
    (void)linkable;
}

static void *stub_FreeListPop(FREE_LIST *self)
{
    (void)self;
    return NULL;
}

FREE_LIST free_eit_sc_sub_tables = {
    stub_FreeListPush,
    stub_FreeListPop,
    NULL,
    0U
};

FREE_LIST free_eit_global_sub_tables = {
    stub_FreeListPush,
    stub_FreeListPop,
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
static void stub_TsDbInit(TS_DB *self)
{
    (void)self;
}

static STATUS stub_TsDbAddItem(TS_DB *self, const TS_REF *ts_ref,
        USHORT *db_idx)
{
    (void)self;
    (void)ts_ref;
    (void)db_idx;
    return (STATUS)OK;
}

static STATUS stub_TsDbRemoveItem(TS_DB *self, const TS_REF *ts_ref,
        USHORT *db_idx)
{
    (void)self;
    (void)ts_ref;
    (void)db_idx;
    return (STATUS)OK;
}

static STATUS stub_TsDbLocateItem(TS_DB *self, const TS_REF *ts_ref,
        USHORT *db_idx)
{
    (void)self;
    (void)ts_ref;
    (void)db_idx;
    return (STATUS)NOT_OK;
}

static STATUS stub_TsDbRegisterCallback(TS_DB *self, TsDbChangedCb cb)
{
    (void)self;
    (void)cb;
    return (STATUS)OK;
}

TS_DB f_eit_ts_db = {
    NULL, NULL, NULL, NULL, NULL,
    0U, 0U, 0U, 0U, 0U,
    stub_TsDbInit,
    stub_TsDbAddItem,
    stub_TsDbRemoveItem,
    stub_TsDbLocateItem,
    stub_TsDbRegisterCallback
};


/* -------------------------------------------------------------------------
 * Stub functions from other dbman source files that are referenced but not
 * compiled into this test target.
 * -----------------------------------------------------------------------*/

/* InitialiseTable: called via class_eit_sc.Initialise in table_eit_sc init;
 * no-op is sufficient for unit tests. */
void InitialiseTable(TABLE *self)
{
    (void)self;
}

/* XconnectionCreated / XconnectionDestroyed: vtable slots in TABLE_CLASS_EIT_SC */
void XconnectionCreated(TABLE *self, XCONNECTION xconnection)
{
    (void)self;
    (void)xconnection;
}

void XconnectionDestroyed(TABLE *self, XCONNECTION xconnection)
{
    (void)self;
    (void)xconnection;
}

/* GetFirstSubTable: returns NULL (no subtables in test) */
SUB_TABLE *GetFirstSubTable(TABLE *self, XCONNECTION xconnection)
{
    (void)self;
    (void)xconnection;
    return NULL;
}

/* GetPid: returns 0 (default PID) */
USHORT GetPid(SUB_TABLE *sub_table)
{
    (void)sub_table;
    return 0U;
}

/* -------------------------------------------------------------------------
 * Stubs for functions called from within eitsc_tb.c static functions.
 * These must be present at link time but are never called in the test
 * scenarios (tests only exercise public functions with empty subtable lists
 * or minimal setup).
 * -----------------------------------------------------------------------*/

/* From eitscan.h */
BOOLEAN EitscScan_IsRunning(void)
{
    return (BOOLEAN)FALSE;
}

#ifdef STORE_EITSC_ONLY_IN_CDB
/* CDB_CCI_SubtableTimeout: called from static SubTableCompleteEITSC when
 * STORE_EITSC_ONLY_IN_CDB is defined.  No test exercises this path so a
 * simple NOT_OK stub is sufficient. */
STATUS CDB_CCI_SubtableTimeout(SERVICE_REF *serv_ref,
        EIT_SCHED_DAYS subtable_days, USHORT start_date)
{
    (void)serv_ref;
    (void)subtable_days;
    (void)start_date;
    return (STATUS)NOT_OK;
}
#endif /* STORE_EITSC_ONLY_IN_CDB */

/* From table.h */
STATUS ActionStopSIAcquire(TABLE *self, TRANSPORT_REF *transport_ref)
{
    (void)self;
    (void)transport_ref;
    return (STATUS)OK;
}

/* From xconn.h */
STATUS XCGetCurrentTransportRef(XCONNECTION xconnection,
        TRANSPORT_REF *transport_ref)
{
    (void)xconnection;
    (void)transport_ref;
    return (STATUS)NOT_OK;
}

/* From xconn.c (declared in eitsc_tb.c with extern) */
BOOLEAN XCIsIPMEProducer(XCONNECTION xconn)
{
    (void)xconn;
    return (BOOLEAN)FALSE;
}

/* From eitdata.h */
STATUS EitInter2Comp(SUB_TABLE *subtable)
{
    (void)subtable;
    return (STATUS)OK;
}

void EitReleaseData(SUB_TABLE *subtable)
{
    (void)subtable;
}

void EitReleaseInter(SUB_TABLE *subtable)
{
    (void)subtable;
}

/* From dbman.h */
void NewEitSc(TID_EXTENSIONS *eit_sc, EIT_SCHED_DAYS days)
{
    (void)eit_sc;
    (void)days;
}

/* From huffman.h */
USHORT GetHuffmanState(void)
{
    return 0U;
}

void InvalidateHuffman(void)
{
}


/* Huffman global variables (declared as extern in eitsc_tb.c) */
#include "hufevent.h"

HUFF_PL_COMPRESS_SUBTABLE
    huff_man_subtable[NUM_OF_EIT_SC_SUB_TABLES];
int  huff_man_subtable_index = 0;
OS_EVENT *huff_sync_sem = NULL;

} /* extern "C" */
