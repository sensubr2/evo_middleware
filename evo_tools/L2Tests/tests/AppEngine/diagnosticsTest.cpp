/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * diagnosticsTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2025-07-01
 *
 * @brief L2 component integration tests for AppEngine/code/diagnostics.c.
 *        Covers:
 *          - ENGAPIGetHDMICECDiagInfo
 *
 *        Only external component dependencies are mocked (Core_4_0:
 *        APIGetDiagnosticParameter).  AppEngine-internal functions run
 *        as real compiled code from src.mk and are not mocked.
 *
 * Test cases:
 *   1. ENGAPIGetHDMICECDiagInfo_NullOutputParam_ReturnsErrorTestNegative
 *   2. ENGAPIGetHDMICECDiagInfo_ApiGetDiagParamFails_ReturnsErrorTestNegative
 *   3. ENGAPIGetHDMICECDiagInfo_ApiGetDiagParamSucceeds_CopiesValuesTestPositive
 */

#include "diagnosticsTest.h"

/* ------------------------------------------------------------------ */
/* AppEngineDiagnosticsMultiMock implementation                        */
/* ------------------------------------------------------------------ */
AppEngineDiagnosticsMultiMock::AppEngineDiagnosticsMultiMock()
    : Core_4_0CommonMock() {}

AppEngineDiagnosticsMultiMock::~AppEngineDiagnosticsMultiMock() {}

/* ------------------------------------------------------------------ */
/* AppEngineDiagnosticsTest fixture implementation                     */
/* ------------------------------------------------------------------ */
void AppEngineDiagnosticsTest::SetUp() {}

void AppEngineDiagnosticsTest::TearDown() {}

Core_4_0CommonMock& AppEngineDiagnosticsTest::GetCoreMock()
{
    return GetInstance<AppEngineDiagnosticsMultiMock>();
}

/* ================================================================== */
/* Test Cases                                                          */
/* ================================================================== */

/*
 * Test Case 1:
 *   ENGAPIGetHDMICECDiagInfo_NullOutputParam_ReturnsErrorTestNegative
 *
 * Scenario:  p_diag_info is NULL.
 * Expected:  Function returns ERROR immediately.
 *            APIGetDiagnosticParameter must NOT be called.
 */
TEST_F(AppEngineDiagnosticsTest,
    ENGAPIGetHDMICECDiagInfo_NullOutputParam_ReturnsErrorTestNegative)
{
    EXPECT_CALL(GetCoreMock(), APIGetDiagnosticParameter(_, _))
        .Times(0);

    STATUS result = ENGAPIGetHDMICECDiagInfo(NULL);

    EXPECT_EQ(result, ERROR);
}

/*
 * Test Case 2:
 *   ENGAPIGetHDMICECDiagInfo_ApiGetDiagParamFails_ReturnsErrorTestNegative
 *
 * Scenario:  p_diag_info is a valid pointer but APIGetDiagnosticParameter
 *            returns ERROR.
 * Expected:  Function returns ERROR.
 *            Output struct fields remain zero (not written on failure).
 *            APIGetDiagnosticParameter is called exactly once with
 *            HDMI_CEC_DIAGNOSTICS (140).
 */
TEST_F(AppEngineDiagnosticsTest,
    ENGAPIGetHDMICECDiagInfo_ApiGetDiagParamFails_ReturnsErrorTestNegative)
{
    HDMI_CEC_DIAGS diag_info;
    memset(&diag_info, 0, sizeof(diag_info));

    EXPECT_CALL(GetCoreMock(),
        APIGetDiagnosticParameter(HDMI_CEC_DIAGNOSTICS, _))
        .Times(1)
        .WillOnce(::testing::Return(ERROR));

    STATUS result = ENGAPIGetHDMICECDiagInfo(&diag_info);

    EXPECT_EQ(result, ERROR);
    EXPECT_EQ(diag_info.cec_opcode, (ULONG)0);
    EXPECT_EQ(diag_info.cec_write_error_status, (ULONG)0);
}

/*
 * Test Case 3:
 *   ENGAPIGetHDMICECDiagInfo_ApiGetDiagParamSucceeds_CopiesValuesTestPositive
 *
 * Scenario:  p_diag_info is a valid pointer and APIGetDiagnosticParameter
 *            returns OK, populating hdmi_cec_diags with cec_opcode=0xAB
 *            and cec_write_error_status=0xCD.
 * Expected:  Function returns OK.
 *            p_diag_info->cec_opcode == 0xAB.
 *            p_diag_info->cec_write_error_status == 0xCD.
 *            APIGetDiagnosticParameter is called exactly once.
 */
TEST_F(AppEngineDiagnosticsTest,
    ENGAPIGetHDMICECDiagInfo_ApiGetDiagParamSucceeds_CopiesValuesTestPositive)
{
    HDMI_CEC_DIAGS diag_info;
    memset(&diag_info, 0, sizeof(diag_info));

    DIAGNOSTIC_PARAMETER diag_param;
    memset(&diag_param, 0, sizeof(diag_param));
    diag_param.hdmi_cec_diags.cec_opcode          = (ULONG)0xAB;
    diag_param.hdmi_cec_diags.cec_write_error_status = (ULONG)0xCD;

    EXPECT_CALL(GetCoreMock(),
        APIGetDiagnosticParameter(HDMI_CEC_DIAGNOSTICS, _))
        .Times(1)
        .WillOnce(::testing::DoAll(
            ::testing::SetArgPointee<1>(diag_param),
            ::testing::Return(OK)));

    STATUS result = ENGAPIGetHDMICECDiagInfo(&diag_info);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(diag_info.cec_opcode, (ULONG)0xAB);
    EXPECT_EQ(diag_info.cec_write_error_status, (ULONG)0xCD);
}
