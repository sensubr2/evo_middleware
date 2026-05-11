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
/* Helper: declare the function under test in C linkage                */
/* ------------------------------------------------------------------ */
extern "C" {
extern jint Java_com_nds_core_epg_diagnostics_HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo(
    void *env, jclass thisClass, jobject jHDMICecDiagImplObj);
}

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
