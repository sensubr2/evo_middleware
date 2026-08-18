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
 * epgengineCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
 * for epgengine. It uses Unique class object to handle C to CPP call transition.
 */

#include "epgengineCommonMock.h"

extern "C" {

/* Mock Function Implementation for OFS Callback Operations */
void OFSFunction_Callback(ULONG event, void* payload, UBYTE payload_size)
{
    GetInstance<epgengineCommonMock>().OFSFunction_Callback(event, payload, payload_size);
}

/* Mock Function Implementation for Unicode Operations */
UBYTE determineUnicodePageEx(UBYTE *string)
{
    return (GetInstance<epgengineCommonMock>().determineUnicodePageEx(string));
}

/* Mock Function Implementation for Platform Shutdown */
void EPG_Platform_shutdown()
{
    GetInstance<epgengineCommonMock>().EPG_Platform_shutdown();
}

/* Mock Function Implementations - NATLOCATOR Operations */

STATUS NATLOCATOR_DeSerialiseLocatorArray(NatEnv *env, jobjectArray jObjectArray, LOCATOR *loc_array, USHORT nb_loc)
{
    return GetInstance<epgengineCommonMock>().NATLOCATOR_DeSerialiseLocatorArray(env, jObjectArray, loc_array, nb_loc);
}

STATUS NATLOCATOR_DeSerialiseLocatorToEngineLocator(NatEnv *env, jobject jObjLocator, LOCATOR *loc)
{
    return GetInstance<epgengineCommonMock>().NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator, loc);
}

STATUS NATLOCATOR_SerialiseLocatorFromEngineLocator(NatEnv *env, jobject jObjLocator, LOCATOR *loc)
{
    return GetInstance<epgengineCommonMock>().NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjLocator, loc);
}

/* JavaByteArrayFromCDataArray, JavaByteArrayFromCByteArray,
 * JavaShortArrayFromCUByteArray, JavaByteArrayToCUBYTEArray,
 * JavaIntArrayFromCShortArray, JavaStringFromCByteArray,
 * JavaStringFromCDataArray, and JavaStringToCUBYTEArray are
 * intentionally NOT mocked/defined here. They are real epgengine
 * component functions defined in natutil.c (in-scope, not an external
 * dependency), which is now compiled as real code for the L2 tests
 * (see src.mk / natutil_stub.h). Mocking them here would violate the
 * L2 rule against mocking same-component code (PR #1784 review). */

/* APIMalloc/APIFree are intentionally NOT defined here. They are
 * defined (non-weak) in core_4_0CommonMock.cpp, which is now linked
 * together with this file by Evo_epgengine_Test as well as
 * Evo_AppEngine_Test (see tests/epgengine/CMakeLists.txt MOCK_FILES),
 * so both test targets resolve APIMalloc/APIFree to that single
 * definition at link time -- avoiding the "multiple definition" error
 * without needing a weak-attribute workaround. */

/* Delivery-descriptor serialisation bridges (used by natdiagnostics.c) */
STATUS SerialiseSatelliteDelivery(NatEnv *env, jobject jobj, SATELLITE_DELIVERY *p_sat)
{
    return GetInstance<epgengineCommonMock>().SerialiseSatelliteDelivery(env, jobj, p_sat);
}

STATUS SerialiseCableDelivery(NatEnv *env, jobject jobj, CABLE_DELIVERY *p_cab)
{
    return GetInstance<epgengineCommonMock>().SerialiseCableDelivery(env, jobj, p_cab);
}

STATUS SerialiseIPDeliveryFromIPDelObj(NatEnv *env, jobject jobj, IP_DELIVERY *p_ip)
{
    return GetInstance<epgengineCommonMock>().SerialiseIPDeliveryFromIPDelObj(env, jobj, p_ip);
}

STATUS SerialiseTerrestrialDelivery(NatEnv *env, jobject jobj, TERRESTRIAL_DELIVERY *p_ter)
{
    return GetInstance<epgengineCommonMock>().SerialiseTerrestrialDelivery(env, jobj, p_ter);
}

STATUS SerialiseTerrestrial2Delivery(NatEnv *env, jobject jobj, T2_TERRESTRIAL_DELIVERY *p_t2)
{
    return GetInstance<epgengineCommonMock>().SerialiseTerrestrial2Delivery(env, jobj, p_t2);
}

}
