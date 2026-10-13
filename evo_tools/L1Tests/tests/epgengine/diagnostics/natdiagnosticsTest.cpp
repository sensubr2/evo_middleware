/*
 * Copyright (c) Synamedia Limited 2025
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * L1 unit tests for NATDIAGNOSTICS_natGetHDMICECDiagInfo
 * (expands to Java_com_nds_core_epg_diagnostics_
 *  HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo).
 *
 * Source file under test:
 *   engine/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c
 */

#include "natdiagnosticsMock.h"

/* ------------------------------------------------------------------ */
/* NiceMock wrapper                                                    */
/* Wrapping the mock in NiceMock<> silently absorbs calls to any of   */
/* the 56 mocked functions that have no matching EXPECT_CALL, which   */
/* avoids spurious "uninteresting call" warnings for the ~53          */
/* dependency functions that are never reached by the CEC-diag path.  */
/* ------------------------------------------------------------------ */
namespace {
class NatdiagnosticsMock
    : public ::testing::NiceMock<epgEngine_natdiagnosticsMock>
{
};
} /* namespace */

/* ------------------------------------------------------------------ */
/* Test fixture                                                        */
/* ------------------------------------------------------------------ */
class epgEngine_natdiagnosticsTest
    : public EvoBaseFixture<NatdiagnosticsMock>
{
protected:
    static const void    *VALID_ENV;
    static const jobject  VALID_JOBJ;
    static const void    *VALID_OBJREF;
};

/* Non-NULL sentinel values used across tests */
const void    *epgEngine_natdiagnosticsTest::VALID_ENV    =
    reinterpret_cast<void *>(0xDEADBEEF);
const jobject  epgEngine_natdiagnosticsTest::VALID_JOBJ   = 0x1;
const void    *epgEngine_natdiagnosticsTest::VALID_OBJREF =
    reinterpret_cast<void *>(0xCAFEBABE);

/* ------------------------------------------------------------------ */
/* Test cases                                                          */
/* ------------------------------------------------------------------ */

/**
 * @Test Case Number: 1
 * @brief:   NULL env returns JNI_ERROR immediately
 * @details: When env is NULL the function must return JNI_ERROR without
 *           calling ENGAPIGetHDMICECDiagInfo or any NAT helper.
 * @param[in]  env = NULL, thisClass = 0, jHDMICecDiagImplObj = valid
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetHDMICECDiagInfo_NullEnv_TestNegative)
{
    /* No mock expectations — none of the mocked calls should fire */
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIGetHDMICECDiagInfo(::testing::_)).Times(0);
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatSetLongFromCInt(::testing::_, ::testing::_,
                                   ::testing::_, ::testing::_)).Times(0);

    jint result =
        Java_com_nds_core_epg_diagnostics_HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo(
            NULL, (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 2
 * @brief:   Zero jobject returns JNI_ERROR immediately
 * @details: When env is valid but jHDMICecDiagImplObj is 0 (null Java
 *           object), the function must return JNI_ERROR without calling
 *           ENGAPIGetHDMICECDiagInfo.
 * @param[in]  env = valid, thisClass = 0, jHDMICecDiagImplObj = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetHDMICECDiagInfo_NullJavaObj_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIGetHDMICECDiagInfo(::testing::_)).Times(0);
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatSetLongFromCInt(::testing::_, ::testing::_,
                                   ::testing::_, ::testing::_)).Times(0);

    jint result =
        Java_com_nds_core_epg_diagnostics_HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, (jobject)0);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 3
 * @brief:   ENGAPIGetHDMICECDiagInfo returning ERROR causes JNI_ERROR
 * @details: Valid env and jobject but ENGAPIGetHDMICECDiagInfo returns
 *           ERROR.  NatGetObjRef must not be called and the function
 *           must return JNI_ERROR.
 * @param[in]  env = valid, thisClass = 0, jHDMICecDiagImplObj = valid
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetHDMICECDiagInfo_EngApiReturnsError_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIGetHDMICECDiagInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(ERROR));

    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatSetLongFromCInt(::testing::_, ::testing::_,
                                   ::testing::_, ::testing::_)).Times(0);

    jint result =
        Java_com_nds_core_epg_diagnostics_HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 4
 * @brief:   NatGetObjRef returning NULL causes JNI_ERROR
 * @details: ENGAPIGetHDMICECDiagInfo succeeds (returns OK) but
 *           NatGetObjRef returns NULL.  NatSetLongFromCInt must not
 *           be called and the function must return JNI_ERROR.
 * @param[in]  env = valid, thisClass = 0, jHDMICecDiagImplObj = valid
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetHDMICECDiagInfo_NullObjRef_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIGetHDMICECDiagInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return((void *)NULL));

    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatSetLongFromCInt(::testing::_, ::testing::_,
                                   ::testing::_, ::testing::_)).Times(0);

    jint result =
        Java_com_nds_core_epg_diagnostics_HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 5
 * @brief:   Full success path returns JNI_OK
 * @details: All dependencies succeed.  ENGAPIGetHDMICECDiagInfo returns
 *           OK and populates cec_opcode=0xAA and cec_write_error_status=0xBB.
 *           NatGetObjRef returns a valid reference.  NatSetLongFromCInt
 *           must be called exactly twice — once with field name
 *           "hdmiCecOpcode" and once with "hdmiCecWriteErrorStatus".
 *           The function must return JNI_OK.
 * @param[in]  env = valid, thisClass = 0, jHDMICecDiagImplObj = valid
 * @return  JNI_OK (0)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetHDMICECDiagInfo_SuccessPath_TestPositive)
{
    const ULONG OPCODE       = 0xAAU;
    const ULONG WRITE_ERROR  = 0xBBU;

    /* ENGAPIGetHDMICECDiagInfo fills the struct and returns OK */
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIGetHDMICECDiagInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [&](HDMI_CEC_DIAGS *p) -> STATUS {
                p->cec_opcode            = OPCODE;
                p->cec_write_error_status = WRITE_ERROR;
                return OK;
            }));

    /* NatGetObjRef returns a non-NULL reference */
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(const_cast<void *>(VALID_OBJREF)));

    /* NatSetLongFromCInt called twice — field names checked */
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatSetLongFromCInt(::testing::_,
                                   const_cast<void *>(VALID_OBJREF),
                                   ::testing::StrEq("hdmiCecOpcode"),
                                   (jlong)OPCODE))
        .Times(1);

    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatSetLongFromCInt(::testing::_,
                                   const_cast<void *>(VALID_OBJREF),
                                   ::testing::StrEq("hdmiCecWriteErrorStatus"),
                                   (jlong)WRITE_ERROR))
        .Times(1);

    jint result =
        Java_com_nds_core_epg_diagnostics_HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_OK, result);
}

/* ===================================================================== */
/* FP Monitor Diagnostics Test Cases                                     */
/* ===================================================================== */

#ifdef FEATURE_FP_MONITORING
/**
 * @Test Case Number: 6
 * @brief:   NULL env returns JNI_ERROR immediately
 * @details: When env is NULL the function must return JNI_ERROR without
 *           calling ENGAPIDiagnosticsGetFPMonitorDiagInfo or any NAT helper.
 * @param[in]  env = NULL, thisClass = 0, jFPMonitorDiagImplObj = valid
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetFPMonitorDiagInfo_NullEnv_TestNegative)
{
    /* No mock expectations — none of the mocked calls should fire */
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIDiagnosticsGetFPMonitorDiagInfo(::testing::_)).Times(0);
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_)).Times(0);

    jint result = Java_com_nds_core_epg_diagnostics_FPMonitoringDiagnosticsInfoImpl_natGetFPMonitorDiagInfo(
        NULL, (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 7
 * @brief:   Zero jobject returns JNI_ERROR immediately
 * @details: When env is valid but jFPMonitorDiagImplObj is 0 (null Java
 *           object), the function must return JNI_ERROR without calling
 *           ENGAPIDiagnosticsGetFPMonitorDiagInfo.
 * @param[in]  env = valid, thisClass = 0, jFPMonitorDiagImplObj = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetFPMonitorDiagInfo_NullJavaObj_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIDiagnosticsGetFPMonitorDiagInfo(::testing::_)).Times(0);
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_)).Times(0);

    jint result = Java_com_nds_core_epg_diagnostics_FPMonitoringDiagnosticsInfoImpl_natGetFPMonitorDiagInfo(
        const_cast<void *>(VALID_ENV), (jclass)0, (jobject)0);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 8
 * @brief:   ENGAPIDiagnosticsGetFPMonitorDiagInfo returning ERROR causes JNI_ERROR
 * @details: Valid env and jobject but ENGAPIDiagnosticsGetFPMonitorDiagInfo returns
 *           ERROR.  SerializeFPMonitorDiagnostics must not be called (NatGetObjRef
 *           must not fire) and the function must return JNI_ERROR.
 * @param[in]  env = valid, thisClass = 0, jFPMonitorDiagImplObj = valid
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetFPMonitorDiagInfo_EngApiReturnsError_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIDiagnosticsGetFPMonitorDiagInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(ERROR));

    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_)).Times(0);

    jint result = Java_com_nds_core_epg_diagnostics_FPMonitoringDiagnosticsInfoImpl_natGetFPMonitorDiagInfo(
        const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 9
 * @brief:   NatGetObjRef returning NULL causes JNI_ERROR
 * @details: ENGAPIDiagnosticsGetFPMonitorDiagInfo succeeds (returns OK) but
 *           NatGetObjRef returns NULL.  NAT_SET_* macros are no-ops in the
 *           stub environment, so SerializeFPMonitorDiagnostics returns ERROR
 *           and the function must return JNI_ERROR.
 * @param[in]  env = valid, thisClass = 0, jFPMonitorDiagImplObj = valid
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetFPMonitorDiagInfo_NullObjRef_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIDiagnosticsGetFPMonitorDiagInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(OK));

    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return((void *)NULL));

    jint result = Java_com_nds_core_epg_diagnostics_FPMonitoringDiagnosticsInfoImpl_natGetFPMonitorDiagInfo(
        const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 10
 * @brief:   Full success path returns JNI_OK
 * @details: All dependencies succeed.  ENGAPIDiagnosticsGetFPMonitorDiagInfo returns
 *           OK and populates the FP monitor diagnostics structure:
 *           - fp_monitor_control = TRUE
 *           - min_overt_fp_reception_time = 60 minutes
 *           - threshold_time = 300 seconds
 *           - auto_tune_time = 120 seconds
 *           - last_sanction_ansi_time = 1640000000
 *           NatGetObjRef returns a valid reference.  NAT_SET_BOOLEAN and NAT_SET_INT
 *           are no-ops in the test stub but SerializeFPMonitorDiagnostics succeeds.
 *           The function must return JNI_OK.
 * @param[in]  env = valid, thisClass = 0, jFPMonitorDiagImplObj = valid
 * @return  JNI_OK (0)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetFPMonitorDiagInfo_SuccessPath_TestPositive)
{
    const BOOLEAN FP_CONTROL = BTRUE;
    const USHORT  MIN_OVERT  = 60U;
    const USHORT  THRESHOLD  = 300U;
    const USHORT  AUTO_TUNE  = 120U;
    const ULONG   SANCTION_TIME = 1640000000UL;

    /* ENGAPIDiagnosticsGetFPMonitorDiagInfo fills the struct and returns OK */
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                ENGAPIDiagnosticsGetFPMonitorDiagInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [&](void *p) -> STATUS {
                FP_MONITOR_DIAGNOSTICS_INFO *fp = (FP_MONITOR_DIAGNOSTICS_INFO *)p;
                fp->fp_monitor_control           = FP_CONTROL;
                fp->min_overt_fp_reception_time  = MIN_OVERT;
                fp->threshold_time               = THRESHOLD;
                fp->auto_tune_time               = AUTO_TUNE;
                fp->last_sanction_ansi_time      = SANCTION_TIME;
                return OK;
            }));

    /* NatGetObjRef returns a non-NULL reference */
    EXPECT_CALL(GetInstance<epgEngine_natdiagnosticsMock>(),
                NatGetObjRef(::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(const_cast<void *>(VALID_OBJREF)));

    jint result = Java_com_nds_core_epg_diagnostics_FPMonitoringDiagnosticsInfoImpl_natGetFPMonitorDiagInfo(
        const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_OK, result);
}
#endif /* FEATURE_FP_MONITORING */

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
/**
 * @Test Case Number: 11
 * @brief:   Null env returns JNI_ERROR without report retrieval
 * @details: A null JNI environment is rejected before querying subscriber
 *           report data, converting strings, looking up the Java object, or
 *           writing fields.
 * @param[in]  env = NULL, thisClass = 0, jNetworkStatus = valid
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_NullEnv_TestNegative)
{
    epgEngine_natdiagnosticsMock& mock =
        GetInstance<epgEngine_natdiagnosticsMock>();

    EXPECT_CALL(mock, ENGAPISubscrMgmtGetReportNetworkStatusResult(
                          ::testing::_)).Times(0);
    EXPECT_CALL(mock, JavaStringFromCDataArray(
                          ::testing::_, ::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatSetPersistObject(
                          ::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatGetObjRef(
                          ::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatSetLongFromCInt(
                          ::testing::_, ::testing::_, ::testing::_,
                          ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatSetInt(
                          ::testing::_, ::testing::_, ::testing::_,
                          ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatSetObject(
                          ::testing::_, ::testing::_, ::testing::_,
                          ::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatClearPersistObject(
                          ::testing::_, ::testing::_)).Times(0);

    jint result =
        Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus(
            NULL, (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 12
 * @brief:   Null Java object returns JNI_ERROR without report retrieval
 * @details: A valid JNI environment with a null Java result object is
 *           rejected before querying report data or invoking JNI helpers.
 * @param[in]  env = valid, thisClass = 0, jNetworkStatus = NULL
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_NullJavaObj_TestNegative)
{
    epgEngine_natdiagnosticsMock& mock =
        GetInstance<epgEngine_natdiagnosticsMock>();

    EXPECT_CALL(mock, ENGAPISubscrMgmtGetReportNetworkStatusResult(
                          ::testing::_)).Times(0);
    EXPECT_CALL(mock, JavaStringFromCDataArray(
                          ::testing::_, ::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatSetPersistObject(
                          ::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatGetObjRef(
                          ::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatSetLongFromCInt(
                          ::testing::_, ::testing::_, ::testing::_,
                          ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatSetInt(
                          ::testing::_, ::testing::_, ::testing::_,
                          ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatSetObject(
                          ::testing::_, ::testing::_, ::testing::_,
                          ::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mock, NatClearPersistObject(
                          ::testing::_, ::testing::_)).Times(0);

    jint result =
        Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus(
            const_cast<void *>(VALID_ENV), (jclass)0, (jobject)0);

    EXPECT_EQ(JNI_ERROR, result);
}

/**
 * @Test Case Number: 13
 * @brief:   Null native object reference returns JNI_ERROR and clears string
 * @details: The report API succeeds and string conversion returns a valid
 *           handle, but NatGetObjRef returns NULL. The persistent string must
 *           be cleared and no result fields may be written.
 * @param[in]  env = valid, thisClass = 0, jNetworkStatus = valid
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_NullObjRef_TestNegative)
{
    const jstring ERROR_CODE = static_cast<jstring>(0x2);
    epgEngine_natdiagnosticsMock& mock =
        GetInstance<epgEngine_natdiagnosticsMock>();
    ::testing::Sequence sequence;

    EXPECT_CALL(mock, ENGAPISubscrMgmtGetReportNetworkStatusResult(
                          ::testing::_))
        .Times(1)
        .InSequence(sequence)
        .WillOnce(::testing::Invoke(
            [](REPORT_NETWORK_STATUS_RESULT *result) {
                result->timestamp = 1720000100UL;
                result->status = SBS_STATUS_FAILED;
                result->error_code[0] = '5';
                result->error_code[1] = '0';
                result->error_code[2] = '0';
                result->error_code[3] = '\0';
            }));

    EXPECT_CALL(mock, JavaStringFromCDataArray(
                          const_cast<void *>(VALID_ENV), ::testing::_,
                          static_cast<ULONG>(RENEWAL_ERROR_CODE_LEN)))
        .Times(1)
        .InSequence(sequence)
        .WillOnce(::testing::Return(ERROR_CODE));

    EXPECT_CALL(mock, NatSetPersistObject(
                          const_cast<void *>(VALID_ENV),
                          static_cast<jobject>(ERROR_CODE)))
        .Times(1)
        .InSequence(sequence);

    EXPECT_CALL(mock, NatGetObjRef(
                          const_cast<void *>(VALID_ENV), VALID_JOBJ))
        .Times(1)
        .InSequence(sequence)
        .WillOnce(::testing::Return(static_cast<void *>(NULL)));

    EXPECT_CALL(mock, NatClearPersistObject(
                          const_cast<void *>(VALID_ENV),
                          static_cast<jobject>(ERROR_CODE)))
        .Times(1)
        .InSequence(sequence);

    EXPECT_CALL(mock, NatSetLongFromCInt(::testing::_, ::testing::_,
                                         ::testing::_, ::testing::_))
        .Times(0);
    EXPECT_CALL(mock, NatSetInt(::testing::_, ::testing::_,
                                ::testing::_, ::testing::_))
        .Times(0);
    EXPECT_CALL(mock, NatSetObject(::testing::_, ::testing::_,
                                   ::testing::_, ::testing::_,
                                   ::testing::_))
        .Times(0);

    jint result =
        Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus(
            const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_ERROR, result);
}

static void ExpectSubscriberNetworkStatusResult(
    epgEngine_natdiagnosticsMock& mock, void *env,
    jobject java_status_object, void *object_ref, ULONG timestamp,
    SBS_STATUS status, const char *error_code, jstring java_error_code)
{
    const ULONG error_code_buffer_size =
        sizeof(((REPORT_NETWORK_STATUS_RESULT *)0)->error_code);
    ::testing::Sequence sequence;

    EXPECT_CALL(mock, ENGAPISubscrMgmtGetReportNetworkStatusResult(
                          ::testing::_))
        .Times(1)
        .InSequence(sequence)
        .WillOnce(::testing::Invoke(
            [=](REPORT_NETWORK_STATUS_RESULT *result) {
                result->timestamp = timestamp;
                result->status = status;
                for (ULONG index = 0; ; ++index)
                {
                    result->error_code[index] =
                        static_cast<UBYTE>(error_code[index]);
                    if (error_code[index] == '\0')
                    {
                        break;
                    }
                }
            }));

    EXPECT_CALL(mock, JavaStringFromCDataArray(
                          env, ::testing::_, error_code_buffer_size))
        .Times(1)
        .InSequence(sequence)
        .WillOnce(::testing::Invoke(
            [=](void *, UBYTE *buffer, ULONG length) -> jstring {
                EXPECT_STREQ(error_code,
                             reinterpret_cast<const char *>(buffer));
                EXPECT_EQ(error_code_buffer_size, length);
                return java_error_code;
            }));

    EXPECT_CALL(mock, NatSetPersistObject(
                          env, static_cast<jobject>(java_error_code)))
        .Times(1)
        .InSequence(sequence);

    EXPECT_CALL(mock, NatGetObjRef(
                          env, java_status_object))
        .Times(1)
        .InSequence(sequence)
        .WillOnce(::testing::Return(object_ref));

    EXPECT_CALL(mock, NatSetLongFromCInt(
                          env, object_ref,
                          ::testing::StrEq("timestamp"),
                          static_cast<jlong>(timestamp)))
        .Times(1)
        .InSequence(sequence);

    EXPECT_CALL(mock, NatSetInt(
                          env, object_ref,
                          ::testing::StrEq("status"),
                          static_cast<jint>(status)))
        .Times(1)
        .InSequence(sequence);

    EXPECT_CALL(mock, NatSetObject(
                          env, object_ref,
                          ::testing::StrEq("errorCode"),
                          ::testing::StrEq("Ljava/lang/String;"),
                          static_cast<jobject>(java_error_code)))
        .Times(1)
        .InSequence(sequence);

    EXPECT_CALL(mock, NatClearPersistObject(
                          env, static_cast<jobject>(java_error_code)))
        .Times(1)
        .InSequence(sequence);
}

/**
 * @Test Case Number: 14
 * @brief:   Not-available result is copied into the Java status object
 * @details: The initial report state has timestamp zero, invalid status, and
 *           an empty error code. All fields are written and the string is
 *           cleared after population.
 * @param[in]  env = valid, thisClass = 0, jNetworkStatus = valid
 * @return  JNI_OK (0)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_NotAvailable_TestPositive)
{
    epgEngine_natdiagnosticsMock& mock =
        GetInstance<epgEngine_natdiagnosticsMock>();
    const jstring ERROR_CODE = static_cast<jstring>(0x3);

    ExpectSubscriberNetworkStatusResult(
        mock, const_cast<void *>(VALID_ENV), VALID_JOBJ,
        const_cast<void *>(VALID_OBJREF), 0, SBS_STATUS_INVALID,
        "", ERROR_CODE);

    jint result =
        Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus(
            const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_OK, result);
}

/**
 * @Test Case Number: 15
 * @brief:   Successful report result is copied into the Java status object
 * @details: The timestamp, successful status, and HTTP response code are
 *           written to their corresponding fields before string cleanup.
 * @param[in]  env = valid, thisClass = 0, jNetworkStatus = valid
 * @return  JNI_OK (0)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_Success_TestPositive)
{
    epgEngine_natdiagnosticsMock& mock =
        GetInstance<epgEngine_natdiagnosticsMock>();
    const jstring ERROR_CODE = static_cast<jstring>(0x4);

    ExpectSubscriberNetworkStatusResult(
        mock, const_cast<void *>(VALID_ENV), VALID_JOBJ,
        const_cast<void *>(VALID_OBJREF), 1720000000UL,
        SBS_STATUS_SUCCESS, "200", ERROR_CODE);

    jint result =
        Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus(
            const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_OK, result);
}

/**
 * @Test Case Number: 16
 * @brief:   Failed report result is copied into the Java status object
 * @details: The failed status, failure timestamp, and HTTP response code are
 *           propagated; a failed report still returns JNI_OK when copying
 *           its result succeeds.
 * @param[in]  env = valid, thisClass = 0, jNetworkStatus = valid
 * @return  JNI_OK (0)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_Failure_TestPositive)
{
    epgEngine_natdiagnosticsMock& mock =
        GetInstance<epgEngine_natdiagnosticsMock>();
    const jstring ERROR_CODE = static_cast<jstring>(0x5);

    ExpectSubscriberNetworkStatusResult(
        mock, const_cast<void *>(VALID_ENV), VALID_JOBJ,
        const_cast<void *>(VALID_OBJREF), 1720000100UL,
        SBS_STATUS_FAILED, "500", ERROR_CODE);

    jint result =
        Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus(
            const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_OK, result);
}

/**
 * @Test Case Number: 17
 * @brief:   Maximum contract timestamp and error code are propagated
 * @details: Uses the 32-bit ULONG contract maximum independently of the host
 *           unsigned long width, and a maximum-length null-terminated error
 *           code that fits the native buffer. Setter assertions check bridge
 *           arguments, not actual JVM field conversion.
 * @param[in]  env = valid, thisClass = 0, jNetworkStatus = valid
 * @return  JNI_OK (0)
 */
TEST_F(epgEngine_natdiagnosticsTest,
       NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_BoundaryValues_TestPositive)
{
    epgEngine_natdiagnosticsMock& mock =
        GetInstance<epgEngine_natdiagnosticsMock>();
    const ULONG MAX_CONTRACT_TIMESTAMP = static_cast<ULONG>(0xFFFFFFFFUL);
    char error_code[RENEWAL_ERROR_CODE_LEN];
    const jstring ERROR_CODE = static_cast<jstring>(0x6);

    for (ULONG index = 0;
         index < static_cast<ULONG>(RENEWAL_ERROR_CODE_LEN - 1); ++index)
    {
        error_code[index] = '9';
    }
    error_code[RENEWAL_ERROR_CODE_LEN - 1] = '\0';

    ExpectSubscriberNetworkStatusResult(
        mock, const_cast<void *>(VALID_ENV), VALID_JOBJ,
        const_cast<void *>(VALID_OBJREF), MAX_CONTRACT_TIMESTAMP,
        SBS_STATUS_FAILED, error_code, ERROR_CODE);

    jint result =
        Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus(
            const_cast<void *>(VALID_ENV), (jclass)0, VALID_JOBJ);

    EXPECT_EQ(JNI_OK, result);
}
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */
