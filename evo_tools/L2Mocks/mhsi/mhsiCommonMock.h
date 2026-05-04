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
 * mhsiCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class header file GTest L2 Test cases
    for mhsi Interfaces it uses Unique class object to handle C to CPP call transition.
 */

#ifndef MHSI_MOCK_HEADER
#define MHSI_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* API includes */
#include "type.h"
#include "apimhsi.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class mhsiCommonMock : public EvoModuleMock
{
public:
    virtual ~mhsiCommonMock(){}

    /* Mock API for Diagnostics */
    MOCK_METHOD(MHSI_API_STATUS, MHSI_API_GetDiagnosticsInfo, (UBYTE *diaginfo_buffer, USHORT buffer_size), ());

};

#endif /* MHSI_MOCK_HEADER */
