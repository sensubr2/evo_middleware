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

    /* CLIENT fast-load configuration */
    MOCK_METHOD(BOOLEAN, CLIENT_IsWaitForFastLoadCompleteOnBootUp, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsNotifyFastLoadCompleteOnBootUp, (), ());
    MOCK_METHOD(STATUS, CLIENT_FastLoadCompleteDays,
        (EIT_SCHED_DAYS *fast_load_days), ());
};

#endif /* EITSC_TB_MOCK_HEADER */
