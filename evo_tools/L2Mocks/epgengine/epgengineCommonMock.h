/*
 * Copyright (c) Synamedia Limited 2026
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
#include "jni.h"
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "locator.h"
#ifndef _in_
#define _in_
#endif
#ifndef _in_out_
#define _in_out_
#endif
#include "natlocator.h"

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

    /* Mock APIs for NATLOCATOR Operations (used by epgengine natvideoguard.c) */
    MOCK_METHOD(STATUS, NATLOCATOR_DeSerialiseLocatorArray, (NatEnv *env, jobjectArray jObjectArray, LOCATOR *loc_array, USHORT nb_loc), ());
    MOCK_METHOD(STATUS, NATLOCATOR_DeSerialiseLocatorToEngineLocator, (NatEnv *env, jobject jObjLocator, LOCATOR *loc), ());
    MOCK_METHOD(STATUS, NATLOCATOR_SerialiseLocatorFromEngineLocator, (NatEnv *env, jobject jObjLocator, LOCATOR *loc), ());

    /* JavaByteArrayFromCDataArray, JavaByteArrayFromCByteArray,
     * JavaShortArrayFromCUByteArray, JavaByteArrayToCUBYTEArray,
     * JavaIntArrayFromCShortArray, JavaStringFromCByteArray,
     * JavaStringFromCDataArray, and JavaStringToCUBYTEArray are
     * intentionally NOT mocked here anymore. They are real epgengine
     * component functions defined in natutil.c (in-scope, not an
     * external dependency), which is compiled as real code for the L2
     * tests (see src.mk / natutil_stub.h). Mocking them here would
     * violate the L2 rule against mocking same-component code
     * (PR #1784 review). */

    /* APIMalloc/APIFree (used by mostvieweduserdata.c) are intentionally
     * NOT mocked here. epgengineMultiMock (see epgengineTest.h) also
     * inherits Core_4_0CommonMock, which provides these via
     * core_4_0CommonMock.cpp's bridge functions -- both Evo_epgengine_Test
     * and Evo_AppEngine_Test now resolve APIMalloc/APIFree to that single
     * definition at link time (see PR #1784 review). */

    /* Mock APIs for delivery-descriptor serialisation (used by natdiagnostics.c) */
    MOCK_METHOD(STATUS, SerialiseSatelliteDelivery,
        (NatEnv *env, jobject jobj, SATELLITE_DELIVERY *p_sat), ());
    MOCK_METHOD(STATUS, SerialiseCableDelivery,
        (NatEnv *env, jobject jobj, CABLE_DELIVERY *p_cab), ());
    MOCK_METHOD(STATUS, SerialiseIPDeliveryFromIPDelObj,
        (NatEnv *env, jobject jobj, IP_DELIVERY *p_ip), ());
    MOCK_METHOD(STATUS, SerialiseTerrestrialDelivery,
        (NatEnv *env, jobject jobj, TERRESTRIAL_DELIVERY *p_ter), ());
    MOCK_METHOD(STATUS, SerialiseTerrestrial2Delivery,
        (NatEnv *env, jobject jobj, T2_TERRESTRIAL_DELIVERY *p_t2), ());
};

#endif /* EPGENGINE_MOCK_HEADER */
