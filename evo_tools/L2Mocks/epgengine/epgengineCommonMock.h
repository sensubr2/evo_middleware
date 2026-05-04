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
 * epgengineCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
 * for epgengine. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef EPGENGINE_MOCK_HEADER
#define EPGENGINE_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original epgengine files
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"
#include "apitype.h"
#include "apiofs.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class epgengineCommonMock
 * @brief Mock class for all public APIs in epgengine
 */
class epgengineCommonMock : public EvoModuleMock
{
public:
    virtual ~epgengineCommonMock(){}

    /* Mock APIs for OFS Callback Operations */
    MOCK_METHOD(void, OFSFunction_Callback, (ULONG event, void* payload, UBYTE payload_size), ());
    
    /* Mock APIs for Unicode Operations */
    MOCK_METHOD(UBYTE, determineUnicodePageEx, (UBYTE *string), ());
    
    /* Mock APIs for Platform Shutdown */
    MOCK_METHOD(void, EPG_Platform_shutdown, (), ());
};

#endif /* EPGENGINE_MOCK_HEADER */
