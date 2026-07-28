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

/* Mock Function Implementations - JNI Java/C array and string utilities */

jbyteArray JavaByteArrayFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len)
{
    return GetInstance<epgengineCommonMock>().JavaByteArrayFromCDataArray(env, in_array, len);
}

jbyteArray JavaByteArrayFromCByteArray(NatEnv *env, UBYTE *in_array)
{
    return GetInstance<epgengineCommonMock>().JavaByteArrayFromCByteArray(env, in_array);
}

jshortArray JavaShortArrayFromCUByteArray(NatEnv *env, UBYTE *in_array, USHORT len)
{
    return GetInstance<epgengineCommonMock>().JavaShortArrayFromCUByteArray(env, in_array, len);
}

void JavaByteArrayToCUBYTEArray(NatEnv *env, jbyteArray javaByteArray, UBYTE *cPtr, USHORT max_len)
{
    GetInstance<epgengineCommonMock>().JavaByteArrayToCUBYTEArray(env, javaByteArray, cPtr, max_len);
}

jintArray JavaIntArrayFromCShortArray(NatEnv *env, USHORT *in_array, USHORT len)
{
    return GetInstance<epgengineCommonMock>().JavaIntArrayFromCShortArray(env, in_array, len);
}

jstring JavaStringFromCByteArray(NatEnv *env, UBYTE *in_array)
{
    return GetInstance<epgengineCommonMock>().JavaStringFromCByteArray(env, in_array);
}

jstring JavaStringFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len)
{
    return GetInstance<epgengineCommonMock>().JavaStringFromCDataArray(env, in_array, len);
}

void JavaStringToCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len)
{
    GetInstance<epgengineCommonMock>().JavaStringToCUBYTEArray(env, javaString, cPtr, max_len);
}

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
